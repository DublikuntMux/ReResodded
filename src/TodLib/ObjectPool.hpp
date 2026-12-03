#pragma once

#include <cstddef>
#include <iterator>
#include <memory>
#include <utility>
#include <vector>

#include "TodLib/DataArray.hpp"
#include "TodLib/TodDebug.hpp"

// A pool of objects of classes that derive from T, with a fixed capacity and generation-checked IDs like those of a DataArray.
// Live objects are visited in slot order; objects added while iterating are visited too.
// T has a member mPoolId for its ID.
template <typename T, typename IdType = unsigned int>
class ObjectPool {
public:
  using ValueType = T;

  struct Slot {
    std::unique_ptr<T> mObject;
    unsigned int mId = 0; // of a free slot, the index of the next free one
  };

  class iterator {
  public:
    using iterator_category = std::forward_iterator_tag;
    using value_type = T;
    using difference_type = std::ptrdiff_t;
    using pointer = T *;
    using reference = T &;

    iterator() = default;
    explicit iterator(const ObjectPool *thePool) : mPool(thePool) {
      SkipFree();
    }

    reference operator*() const {
      return *mPool->mSlots[mIndex].mObject;
    }
    pointer operator->() const {
      return mPool->mSlots[mIndex].mObject.get();
    }
    iterator &operator++() {
      ++mIndex;
      SkipFree();
      return *this;
    }
    iterator operator++(int) {
      iterator aCopy = *this;
      ++*this;
      return aCopy;
    }
    bool operator==(const iterator &theOther) const {
      return AtEnd() ? theOther.AtEnd() : mIndex == theOther.mIndex;
    }
    // The end moves as objects are added.
    bool operator==(std::default_sentinel_t /*unused*/) const {
      return AtEnd();
    }

  private:
    const ObjectPool *mPool = nullptr;
    size_t mIndex = 0;

    bool AtEnd() const {
      return mPool == nullptr || mIndex >= mPool->mSlots.size();
    }
    void SkipFree() {
      while (!AtEnd() && mPool->mSlots[mIndex].mObject == nullptr) {
        ++mIndex;
      }
    }
  };

  ObjectPool(unsigned int theCapacity, const char *theName) : mCapacity(theCapacity), mName(theName) {
    TOD_ASSERT(theCapacity <= DATA_ARRAY_MAX_SIZE);
  }
  ObjectPool(const ObjectPool &) = delete;
  ObjectPool &operator=(const ObjectPool &) = delete;

  ~ObjectPool() {
    Clear();
  }

  unsigned int GetSize() const {
    return mSize;
  }

  unsigned int GetCapacity() const {
    return mCapacity;
  }

  bool IsFull() const {
    return mSize >= mCapacity;
  }

  // Returns null if the pool is full.
  T *Add(std::unique_ptr<T> theObject) {
    TOD_ASSERT(!IsFull(), "Pool full: {}", mName);
    if (IsFull()) {
      return nullptr;
    }

    unsigned int const anIndex = mFreeListHead;
    if (anIndex == mSlots.size()) {
      mSlots.emplace_back();
      mFreeListHead++;
    } else {
      mFreeListHead = mSlots[anIndex].mId;
    }

    const unsigned int anId = mNextKey++ << DATA_ARRAY_KEY_SHIFT | anIndex;
    if (mNextKey == DATA_ARRAY_MAX_SIZE) {
      mNextKey = 1;
    }
    mSize++;
    return &Put(anIndex, anId, std::move(theObject));
  }

  // Puts another object in the place of an object, which keeps its ID. The old object lives until ReleaseReplaced.
  T &Replace(T &theObject, std::unique_ptr<T> theNewObject) {
    const unsigned int anId = theObject.mPoolId;
    const unsigned int anIndex = anId & DATA_ARRAY_INDEX_MASK;
    TOD_ASSERT(TryGet(static_cast<IdType>(anId)) == &theObject);
    mReplaced.push_back(std::move(mSlots[anIndex].mObject));
    return Put(anIndex, anId, std::move(theNewObject));
  }

  void ReleaseReplaced() {
    mReplaced.clear();
  }

  void Remove(T *theObject) {
    if (theObject == nullptr) {
      return;
    }
    if (TryGet(static_cast<IdType>(theObject->mPoolId)) != theObject) {
      TOD_ASSERT(false, "Failed: Remove({}) in {}", static_cast<void *>(theObject), mName);
      return;
    }

    const unsigned int anIndex = theObject->mPoolId & DATA_ARRAY_INDEX_MASK;
    const std::unique_ptr<T> anObject = std::exchange(mSlots[anIndex].mObject, nullptr);
    mSlots[anIndex].mId = mFreeListHead;
    mFreeListHead = anIndex;
    mSize--;
  }

  void Clear() {
    for (T &anObject : *this) {
      Remove(&anObject);
    }

    mReplaced.clear();
    mSlots.clear();
    mFreeListHead = 0;
  }

  IdType GetId(const T *theObject) const {
    TOD_ASSERT(TryGet(static_cast<IdType>(theObject->mPoolId)) == theObject, "Failed: GetId({}) for {}", static_cast<const void *>(theObject), mName);
    return static_cast<IdType>(theObject->mPoolId);
  }

  T *TryGet(IdType theId) const {
    const auto anId = static_cast<unsigned int>(theId);
    const unsigned int anIndex = anId & DATA_ARRAY_INDEX_MASK;
    if (anId == 0 || anIndex >= mSlots.size()) {
      return nullptr;
    }
    return mSlots[anIndex].mId == anId ? mSlots[anIndex].mObject.get() : nullptr;
  }

  T *Get(IdType theId) const {
    T *anObject = TryGet(theId);
    TOD_ASSERT(anObject != nullptr, "Failed: Get(0x{:x}) for {}", static_cast<unsigned int>(theId), mName);
    return anObject;
  }

  iterator begin() const {
    return iterator(this);
  }

  std::default_sentinel_t end() const {
    return std::default_sentinel;
  }

  // For saved games: the slots with the IDs they had.
  const std::vector<Slot> &GetSlots() const {
    return mSlots;
  }
  unsigned int GetFreeListHead() const {
    return mFreeListHead;
  }
  unsigned int GetNextKey() const {
    return mNextKey;
  }
  T &RestoreSlot(unsigned int theId, std::unique_ptr<T> theObject) {
    const auto anIndex = static_cast<unsigned int>(mSlots.size());
    mSlots.emplace_back();
    mSize++;
    return Put(anIndex, theId, std::move(theObject));
  }
  void RestoreFreeSlot(unsigned int theNextFree) {
    mSlots.emplace_back().mId = theNextFree;
  }
  void RestoreKeys(unsigned int theFreeListHead, unsigned int theNextKey) {
    mFreeListHead = theFreeListHead;
    mNextKey = theNextKey;
  }

private:
  std::vector<Slot> mSlots;
  std::vector<std::unique_ptr<T>> mReplaced;
  unsigned int mCapacity;
  unsigned int mFreeListHead = 0;
  unsigned int mSize = 0;
  unsigned int mNextKey = DATA_ARRAY_KEY_FIRST;
  const char *mName;

  T &Put(unsigned int theIndex, unsigned int theId, std::unique_ptr<T> theObject) {
    Slot &aSlot = mSlots[theIndex];
    aSlot.mId = theId;
    aSlot.mObject = std::move(theObject);
    aSlot.mObject->mPoolId = theId;
    return *aSlot.mObject;
  }
};

// All objects of a pool, as pointers.
template <typename T, typename IdType>
DataArrayPointerRange<ObjectPool<T, IdType>, false> PoolObjects(ObjectPool<T, IdType> &thePool) {
  return DataArrayPointerRange<ObjectPool<T, IdType>, false>(thePool);
}

// The objects of a pool that are not flagged mDead, as pointers.
template <typename T, typename IdType>
DataArrayPointerRange<ObjectPool<T, IdType>, true> LivePoolObjects(ObjectPool<T, IdType> &thePool) {
  return DataArrayPointerRange<ObjectPool<T, IdType>, true>(thePool);
}
