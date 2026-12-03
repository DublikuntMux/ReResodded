#pragma once

#include <array>
#include <cstddef>
#include <format>
#include <list>
#include <memory>
#include <stdexcept>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>

#include <nlohmann/json.hpp>

#include "Common/ObjectType.hpp"
#include "SexyAppFramework/Rect.hpp"
#include "TodLib/DataArray.hpp"
#include "TodLib/ObjectPool.hpp"

namespace Sexy {
class Color;
class Image;
class SexyMatrix3;
class SexyVector2;
} // namespace Sexy

// Reads or writes a saved game. Values are stored by name, so the file does not depend on class layout.
// A class takes part by having a Sync(SaveContext &) member that lists its fields.
class LawnApp;

class SaveContext {
public:
  // Starts writing an empty save.
  explicit SaveContext(LawnApp &theApp) : mApp(theApp) {
  }
  // Starts reading a save.
  SaveContext(LawnApp &theApp, nlohmann::json theRoot) : mApp(theApp), mRoot(std::move(theRoot)), mReading(true) {
  }

  LawnApp &GetApp() const {
    return mApp;
  }

  bool IsReading() const {
    return mReading;
  }
  const nlohmann::json &GetRoot() const {
    return mRoot;
  }

  template <typename T>
  void Sync(std::string_view theName, T &theValue) {
    if (mReading) {
      auto const aValue = mNode->find(theName);
      if (aValue == mNode->end()) {
        throw std::runtime_error(std::format("Missing value: {}", theName));
      }
      Enter(*aValue, theValue);
    } else {
      Enter((*mNode)[std::string(theName)], theValue);
    }
  }

  // All objects of a pool, with the IDs they are referenced by.
  template <typename T, typename IdType>
  void SyncPool(std::string_view theName, DataArray<T, IdType> &theArray) {
    if (mReading) {
      ReadPool(theName, theArray);
    } else {
      WritePool(theName, theArray);
    }
  }

  // The objects also by the names of their classes
  template <typename T, typename IdType>
  void SyncPool(std::string_view theName, ObjectPool<T, IdType> &thePool) {
    if (mReading) {
      ReadPool(theName, thePool);
    } else {
      WritePool(theName, thePool);
    }
  }

private:
  // std::array itself, or EnumArray which derives from it
  template <typename T>
  static constexpr bool IS_ARRAY = requires(T &theValue) { []<typename E, std::size_t N>(std::array<E, N> &) {}(theValue); };
  template <typename T>
  static constexpr bool IS_LIST = requires(T &theValue) { []<typename E>(std::list<E> &) {}(theValue); };
  template <typename T>
  static constexpr bool IS_OBJECT_TYPE = requires(T &theValue) { []<typename Base>(ObjectType<Base> &) {}(theValue); };

  // Syncs theValue with theNode as the current node.
  template <typename T>
  void Enter(nlohmann::json &theNode, T &theValue) {
    nlohmann::json *aParent = std::exchange(mNode, &theNode);
    SyncNode(theValue);
    mNode = aParent;
  }

  template <typename T>
  void SyncNode(T &theValue) {
    if constexpr (requires { theValue.Sync(*this); }) {
      theValue.Sync(*this);
    } else if constexpr (std::is_enum_v<T>) {
      auto aNumber = std::to_underlying(theValue);
      SyncNode(aNumber);
      theValue = static_cast<T>(aNumber);
    } else if constexpr (std::is_arithmetic_v<T> || std::is_same_v<T, std::string>) {
      if (mReading) {
        mNode->get_to(theValue);
      } else {
        *mNode = theValue;
      }
    } else if constexpr (IS_ARRAY<T>) {
      SyncArray(theValue);
    } else if constexpr (std::is_same_v<T, Sexy::Rect>) {
      Sync("x", theValue.mX);
      Sync("y", theValue.mY);
      Sync("width", theValue.mWidth);
      Sync("height", theValue.mHeight);
    } else if constexpr (IS_LIST<T>) {
      SyncList(theValue);
    } else if constexpr (IS_OBJECT_TYPE<T>) {
      if (mReading) {
        theValue = ReadObjectType<T>(*mNode);
      } else {
        *mNode = theValue.GetName();
      }
    } else {
      SyncValue(theValue);
    }
  }

  template <typename T>
  static T ReadObjectType(const nlohmann::json &theNode) {
    const auto aName = theNode.get<std::string>();
    const T aType = T::FromName(aName);
    if (!aType && !aName.empty()) {
      throw std::runtime_error(std::format("Unknown class: {}", aName));
    }
    return aType;
  }

  void SyncValue(Sexy::Color &theColor);
  void SyncValue(Sexy::SexyVector2 &theVector);
  void SyncValue(Sexy::SexyMatrix3 &theMatrix);

  template <typename T>
  void SyncArray(T &theArray) {
    if (mReading && (!mNode->is_array() || mNode->size() != theArray.size())) {
      throw std::runtime_error("Wrong array size");
    }
    if (!mReading) {
      *mNode = nlohmann::json::array();
    }
    for (std::size_t i = 0; i < theArray.size(); i++) {
      if (!mReading) {
        mNode->emplace_back();
      }
      Enter((*mNode)[i], theArray.data()[i]);
    }
  }

  template <typename T>
  void SyncList(std::list<T> &theList) {
    if (mReading) {
      theList.clear();
      for (nlohmann::json &aNode : *mNode) {
        Enter(aNode, theList.emplace_back());
      }
    } else {
      *mNode = nlohmann::json::array();
      for (T &aValue : theList) {
        Enter(mNode->emplace_back(), aValue);
      }
    }
  }

  template <typename T, typename IdType>
  void WritePool(std::string_view theName, DataArray<T, IdType> &theArray) {
    nlohmann::json &aPool = (*mNode)[std::string(theName)];
    aPool["nextKey"] = theArray.mNextKey;
    aPool["freeList"] = theArray.mFreeListHead;
    nlohmann::json &aSlots = aPool["slots"] = nlohmann::json::array();
    for (unsigned int i = 0; i < theArray.mMaxUsedCount; i++) {
      auto &aSlot = theArray.mBlock[i];
      nlohmann::json &aNode = aSlots.emplace_back();
      aNode["id"] = aSlot.mID;
      if ((aSlot.mID & DATA_ARRAY_KEY_MASK) != 0) {
        Enter(aNode["object"], aSlot.mItem);
      }
    }
  }

  template <typename T, typename IdType>
  void ReadPool(std::string_view theName, DataArray<T, IdType> &theArray) {
    theArray.DataArrayFreeAll();

    nlohmann::json &aPool = mNode->at(std::string(theName));
    nlohmann::json &aSlots = aPool.at("slots");
    unsigned int const aFreeList = aPool.at("freeList");
    if (aSlots.size() > theArray.mMaxSize || aFreeList > aSlots.size()) {
      throw std::runtime_error(std::format("Pool does not fit: {}", theName));
    }

    for (nlohmann::json &aNode : aSlots) {
      unsigned int const anId = aNode.at("id");
      unsigned int const anIndex = anId & DATA_ARRAY_INDEX_MASK;
      bool const aLive = (anId & DATA_ARRAY_KEY_MASK) != 0;
      // A live slot carries its own index, a free one links to the next free slot.
      if (aLive ? anIndex != theArray.mMaxUsedCount : anId > aSlots.size()) {
        throw std::runtime_error(std::format("Bad slot in pool: {}", theName));
      }

      auto &aSlot = theArray.mBlock[theArray.mMaxUsedCount];
      if (aLive) {
        std::construct_at(&aSlot.mItem);
        aSlot.mItem.mPoolId = anId;
        theArray.mSize++;
      }
      aSlot.mID = anId;
      theArray.mMaxUsedCount++;
      if (aLive) {
        Enter(aNode.at("object"), aSlot.mItem);
      }
    }
    theArray.mFreeListHead = aFreeList;
    theArray.mNextKey = aPool.at("nextKey");
  }

  template <typename T, typename IdType>
  void WritePool(std::string_view theName, ObjectPool<T, IdType> &thePool) {
    nlohmann::json &aPool = (*mNode)[std::string(theName)];
    aPool["nextKey"] = thePool.GetNextKey();
    aPool["freeList"] = thePool.GetFreeListHead();
    nlohmann::json &aSlots = aPool["slots"] = nlohmann::json::array();
    for (const auto &aSlot : thePool.GetSlots()) {
      nlohmann::json &aNode = aSlots.emplace_back();
      aNode["id"] = aSlot.mId;
      if (aSlot.mObject) {
        aNode["class"] = aSlot.mObject->GetType().GetName();
        Enter(aNode["object"], *aSlot.mObject);
      }
    }
  }

  template <typename T, typename IdType>
  void ReadPool(std::string_view theName, ObjectPool<T, IdType> &thePool) {
    thePool.Clear();

    nlohmann::json &aPool = mNode->at(std::string(theName));
    nlohmann::json &aSlots = aPool.at("slots");
    unsigned int const aFreeList = aPool.at("freeList");
    if (aSlots.size() > thePool.GetCapacity() || aFreeList > aSlots.size()) {
      throw std::runtime_error(std::format("Pool does not fit: {}", theName));
    }

    for (nlohmann::json &aNode : aSlots) {
      unsigned int const anId = aNode.at("id");
      bool const aLive = (anId & DATA_ARRAY_KEY_MASK) != 0;
      // A live slot carries its own index, a free one links to the next free slot.
      if (aLive ? (anId & DATA_ARRAY_INDEX_MASK) != thePool.GetSlots().size() : anId > aSlots.size()) {
        throw std::runtime_error(std::format("Bad slot in pool: {}", theName));
      }

      if (!aLive) {
        thePool.RestoreFreeSlot(anId);
        continue;
      }

      auto anObject = ReadObjectType<ObjectType<T>>(aNode.at("class")).Create();
      if (anObject == nullptr) {
        throw std::runtime_error(std::format("Object without a class in pool: {}", theName));
      }
      Enter(aNode.at("object"), thePool.RestoreSlot(anId, std::move(anObject)));
    }
    thePool.RestoreKeys(aFreeList, aPool.at("nextKey"));
  }

  LawnApp &mApp;
  nlohmann::json mRoot = nlohmann::json::object();
  nlohmann::json *mNode = &mRoot;
  bool mReading = false;
};

// Names a field after its member: SYNC(mPosX);
#define SYNC(theField) theContext.Sync(#theField, theField)
