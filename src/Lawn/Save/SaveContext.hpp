#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <format>
#include <limits>
#include <list>
#include <memory>
#include <stdexcept>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>

#include <glm/fwd.hpp>
#include <rapidjson/document.h>
#include <rapidjson/rapidjson.h>

#include "Common/ObjectType.hpp"
#include "SexyAppFramework/Rect.hpp"
#include "TodLib/DataArray.hpp"
#include "TodLib/ObjectPool.hpp"

namespace Sexy {
class Color;
class Image;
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
  SaveContext(LawnApp &theApp, rapidjson::Document theRoot) : mApp(theApp), mRoot(std::move(theRoot)), mReading(true) {
  }

  LawnApp &GetApp() const {
    return mApp;
  }

  bool IsReading() const {
    return mReading;
  }
  const rapidjson::Value &GetRoot() const {
    return mRoot;
  }

  template <typename T>
  void Sync(std::string_view theName, T &theValue) {
    auto &aValue = mReading ? ReadMember(*mNode, theName) : WriteMember(*mNode, theName);
    Enter(aValue, theValue);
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

  static rapidjson::Value &ReadMember(rapidjson::Value &theObject, std::string_view theName) {
    if (!theObject.IsObject()) {
      throw std::runtime_error(std::format("Expected object when reading: {}", theName));
    }
    const rapidjson::Value aName(rapidjson::StringRef(theName.data(), static_cast<rapidjson::SizeType>(theName.size())));
    const auto aMember = theObject.FindMember(aName);
    if (aMember == theObject.MemberEnd()) {
      throw std::runtime_error(std::format("Missing value: {}", theName));
    }
    return aMember->value;
  }

  rapidjson::Value WriteString(std::string_view theValue) {
    return rapidjson::Value(theValue.empty() ? "" : theValue.data(), static_cast<rapidjson::SizeType>(theValue.size()),
                            mRoot.GetAllocator());
  }

  rapidjson::Value &WriteMember(rapidjson::Value &theObject, std::string_view theName, rapidjson::Value theValue = {}) {
    if (theObject.IsNull()) {
      theObject.SetObject();
    }
    auto aName = WriteString(theName);
    const auto aMember = theObject.FindMember(aName);
    if (aMember != theObject.MemberEnd()) {
      return aMember->value = std::move(theValue);
    }
    theObject.AddMember(aName, theValue, mRoot.GetAllocator());
    return (theObject.MemberEnd() - 1)->value;
  }

  rapidjson::Value &AppendElement(rapidjson::Value &theArray) {
    theArray.PushBack(rapidjson::Value(), mRoot.GetAllocator());
    return theArray[theArray.Size() - 1];
  }

  static std::string_view ReadString(const rapidjson::Value &theNode) {
    if (!theNode.IsString()) {
      throw std::runtime_error("Expected string in save");
    }
    return {theNode.GetString(), theNode.GetStringLength()};
  }

  template <typename T>
  static T ReadNumber(const rapidjson::Value &theNode) {
    if constexpr (std::is_same_v<T, bool>) {
      if (theNode.IsBool()) {
        return theNode.GetBool();
      }
    } else if constexpr (std::is_floating_point_v<T>) {
      if (theNode.IsNumber()) {
        return static_cast<T>(theNode.GetDouble());
      }
    } else if constexpr (std::is_signed_v<T>) {
      if (theNode.IsInt64() && theNode.GetInt64() >= std::numeric_limits<T>::min() &&
          theNode.GetInt64() <= std::numeric_limits<T>::max()) {
        return static_cast<T>(theNode.GetInt64());
      }
    } else {
      if (theNode.IsUint64() && theNode.GetUint64() <= std::numeric_limits<T>::max()) {
        return static_cast<T>(theNode.GetUint64());
      }
    }
    throw std::runtime_error("Invalid number in save");
  }

  template <typename T>
  void WriteNumber(T theValue) {
    if constexpr (std::is_same_v<T, bool>) {
      mNode->SetBool(theValue);
    } else if constexpr (std::is_floating_point_v<T>) {
      mNode->SetDouble(static_cast<double>(theValue));
    } else if constexpr (std::is_signed_v<T>) {
      mNode->SetInt64(theValue);
    } else {
      mNode->SetUint64(theValue);
    }
  }

  // Syncs theValue with theNode as the current node.
  template <typename T>
  void Enter(rapidjson::Value &theNode, T &theValue) {
    rapidjson::Value *aParent = std::exchange(mNode, &theNode);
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
    } else if constexpr (std::is_arithmetic_v<T>) {
      if (mReading) {
        theValue = ReadNumber<T>(*mNode);
      } else {
        WriteNumber(theValue);
      }
    } else if constexpr (std::is_same_v<T, std::string>) {
      if (mReading) {
        theValue = ReadString(*mNode);
      } else {
        *mNode = WriteString(theValue);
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
        *mNode = WriteString(theValue.GetName());
      }
    } else {
      SyncValue(theValue);
    }
  }

  template <typename T>
  static T ReadObjectType(const rapidjson::Value &theNode) {
    const auto aName = ReadString(theNode);
    const T aType = T::FromName(aName);
    if (!aType && !aName.empty()) {
      throw std::runtime_error(std::format("Unknown class: {}", aName));
    }
    return aType;
  }

  void SyncValue(Sexy::Color &theColor);
  void SyncValue(glm::vec2 &theVector);
  void SyncValue(glm::mat3 &theMatrix);

  template <typename T>
  void SyncArray(T &theArray) {
    if (mReading && (!mNode->IsArray() || mNode->Size() != theArray.size())) {
      throw std::runtime_error("Wrong array size");
    }
    if (!mReading) {
      mNode->SetArray().Reserve(static_cast<rapidjson::SizeType>(theArray.size()), mRoot.GetAllocator());
    }
    for (std::size_t i = 0; i < theArray.size(); i++) {
      auto &aNode = mReading ? (*mNode)[static_cast<rapidjson::SizeType>(i)] : AppendElement(*mNode);
      Enter(aNode, theArray.data()[i]);
    }
  }

  template <typename T>
  void SyncList(std::list<T> &theList) {
    if (mReading) {
      if (!mNode->IsArray()) {
        throw std::runtime_error("Expected array in save");
      }
      theList.clear();
      for (auto &aNode : mNode->GetArray()) {
        Enter(aNode, theList.emplace_back());
      }
    } else {
      mNode->SetArray().Reserve(static_cast<rapidjson::SizeType>(theList.size()), mRoot.GetAllocator());
      for (T &aValue : theList) {
        Enter(AppendElement(*mNode), aValue);
      }
    }
  }

  template <typename T, typename IdType>
  void WritePool(std::string_view theName, DataArray<T, IdType> &theArray) {
    auto &aPool = WriteMember(*mNode, theName, rapidjson::Value(rapidjson::kObjectType));
    WriteMember(aPool, "nextKey", rapidjson::Value(theArray.mNextKey));
    WriteMember(aPool, "freeList", rapidjson::Value(theArray.mFreeListHead));
    auto &aSlots = WriteMember(aPool, "slots", rapidjson::Value(rapidjson::kArrayType));
    aSlots.Reserve(theArray.mMaxUsedCount, mRoot.GetAllocator());
    for (unsigned int i = 0; i < theArray.mMaxUsedCount; i++) {
      auto &aSlot = theArray.mBlock[i];
      auto &aNode = AppendElement(aSlots);
      WriteMember(aNode, "id", rapidjson::Value(aSlot.mID));
      if ((aSlot.mID & DATA_ARRAY_KEY_MASK) != 0) {
        Enter(WriteMember(aNode, "object"), aSlot.mItem);
      }
    }
  }

  template <typename T, typename IdType>
  void ReadPool(std::string_view theName, DataArray<T, IdType> &theArray) {
    theArray.DataArrayFreeAll();

    auto &aPool = ReadMember(*mNode, theName);
    auto &aSlots = ReadMember(aPool, "slots");
    const auto aFreeList = ReadNumber<unsigned int>(ReadMember(aPool, "freeList"));
    if (!aSlots.IsArray() || aSlots.Size() > theArray.mMaxSize || aFreeList > aSlots.Size()) {
      throw std::runtime_error(std::format("Pool does not fit: {}", theName));
    }

    for (auto &aNode : aSlots.GetArray()) {
      const auto anId = ReadNumber<unsigned int>(ReadMember(aNode, "id"));
      unsigned int const anIndex = anId & DATA_ARRAY_INDEX_MASK;
      bool const aLive = (anId & DATA_ARRAY_KEY_MASK) != 0;
      // A live slot carries its own index, a free one links to the next free slot.
      if (aLive ? anIndex != theArray.mMaxUsedCount : anId > aSlots.Size()) {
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
        Enter(ReadMember(aNode, "object"), aSlot.mItem);
      }
    }
    theArray.mFreeListHead = aFreeList;
    theArray.mNextKey = ReadNumber<unsigned int>(ReadMember(aPool, "nextKey"));
  }

  template <typename T, typename IdType>
  void WritePool(std::string_view theName, ObjectPool<T, IdType> &thePool) {
    auto &aPool = WriteMember(*mNode, theName, rapidjson::Value(rapidjson::kObjectType));
    WriteMember(aPool, "nextKey", rapidjson::Value(thePool.GetNextKey()));
    WriteMember(aPool, "freeList", rapidjson::Value(thePool.GetFreeListHead()));
    auto &aSlots = WriteMember(aPool, "slots", rapidjson::Value(rapidjson::kArrayType));
    aSlots.Reserve(static_cast<rapidjson::SizeType>(thePool.GetSlots().size()), mRoot.GetAllocator());
    for (const auto &aSlot : thePool.GetSlots()) {
      auto &aNode = AppendElement(aSlots);
      WriteMember(aNode, "id", rapidjson::Value(aSlot.mId));
      if (aSlot.mObject) {
        WriteMember(aNode, "class", WriteString(aSlot.mObject->GetType().GetName()));
        Enter(WriteMember(aNode, "object"), *aSlot.mObject);
      }
    }
  }

  template <typename T, typename IdType>
  void ReadPool(std::string_view theName, ObjectPool<T, IdType> &thePool) {
    thePool.Clear();

    auto &aPool = ReadMember(*mNode, theName);
    auto &aSlots = ReadMember(aPool, "slots");
    const auto aFreeList = ReadNumber<unsigned int>(ReadMember(aPool, "freeList"));
    if (!aSlots.IsArray() || aSlots.Size() > thePool.GetCapacity() || aFreeList > aSlots.Size()) {
      throw std::runtime_error(std::format("Pool does not fit: {}", theName));
    }

    for (auto &aNode : aSlots.GetArray()) {
      const auto anId = ReadNumber<unsigned int>(ReadMember(aNode, "id"));
      bool const aLive = (anId & DATA_ARRAY_KEY_MASK) != 0;
      // A live slot carries its own index, a free one links to the next free slot.
      if (aLive ? (anId & DATA_ARRAY_INDEX_MASK) != thePool.GetSlots().size() : anId > aSlots.Size()) {
        throw std::runtime_error(std::format("Bad slot in pool: {}", theName));
      }

      if (!aLive) {
        thePool.RestoreFreeSlot(anId);
        continue;
      }

      auto anObject = ReadObjectType<ObjectType<T>>(ReadMember(aNode, "class")).Create();
      if (anObject == nullptr) {
        throw std::runtime_error(std::format("Object without a class in pool: {}", theName));
      }
      Enter(ReadMember(aNode, "object"), thePool.RestoreSlot(anId, std::move(anObject)));
    }
    thePool.RestoreKeys(aFreeList, ReadNumber<unsigned int>(ReadMember(aPool, "nextKey")));
  }

  LawnApp &mApp;
  rapidjson::Document mRoot{rapidjson::kObjectType};
  rapidjson::Value *mNode = &mRoot;
  bool mReading = false;
};

// Names a field after its member: SYNC(mPosX);
#define SYNC(theField) theContext.Sync(#theField, theField)
