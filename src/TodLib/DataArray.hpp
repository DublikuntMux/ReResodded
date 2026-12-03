#pragma once

#include <algorithm>
#include <cstddef>
#include <iterator>
#include <memory>
#include <type_traits>
#include <vector>

#include "TodLib/TodDebug.hpp"

// IDs pack a generation key in the high 16 bits and the slot index in the low 16 bits, so a stale ID
// to a recycled slot never matches.
inline constexpr unsigned int DATA_ARRAY_INDEX_MASK = 0xFFFFU;
inline constexpr unsigned int DATA_ARRAY_KEY_MASK = 0xFFFF0000U;
inline constexpr unsigned int DATA_ARRAY_KEY_SHIFT = 16;
inline constexpr unsigned int DATA_ARRAY_MAX_SIZE = 65536;
inline constexpr unsigned int DATA_ARRAY_KEY_FIRST = 1001;

// Fixed-capacity object pool with stable addresses and generation-checked IDs.
// Live objects are visited in slot order; objects allocated while iterating are visited too.
// T stores its packed ID in mPoolId.
// IdType is the strongly typed handle handed out for objects (an enum class over unsigned int, or unsigned int).
template <typename T, typename IdType = unsigned int>
class DataArray {
public:
  using ValueType = T;
  using IdTypeT = IdType;

  // Slot storage: the object lives in an anonymous union so slots are not constructed up front.
  class DataArrayItem {
  public:
    union {
      T mItem;
    };
    unsigned int mID = 0;

    DataArrayItem() {
    }
    DataArrayItem(const DataArrayItem &) = delete;
    DataArrayItem &operator=(const DataArrayItem &) = delete;
    DataArrayItem(DataArrayItem &&) = delete;
    DataArrayItem &operator=(DataArrayItem &&) = delete;

    ~DataArrayItem() {
    }
  };

  template <typename ValueType>
  class BasicIterator {
  public:
    using iterator_category = std::forward_iterator_tag;
    using value_type = std::remove_const_t<ValueType>;
    using difference_type = std::ptrdiff_t;
    using pointer = ValueType *;
    using reference = ValueType &;

    BasicIterator() = default;
    BasicIterator(const DataArray *theArray, unsigned int theIndex) : mArray(theArray), mIndex(theIndex) {
      SkipFree();
    }

    reference operator*() const {
      return mArray->mBlock[mIndex].mItem;
    }
    pointer operator->() const {
      return &mArray->mBlock[mIndex].mItem;
    }
    BasicIterator &operator++() {
      ++mIndex;
      SkipFree();
      return *this;
    }
    BasicIterator operator++(int) {
      BasicIterator aCopy = *this;
      ++*this;
      return aCopy;
    }
    bool operator==(const BasicIterator &theOther) const {
      return AtEnd() ? theOther.AtEnd() : mIndex == theOther.mIndex;
    }
    bool operator==(std::default_sentinel_t /*unused*/) const {
      return AtEnd();
    }

  private:
    // The end is re-evaluated on every step so slots allocated during iteration are still visited.
    bool AtEnd() const {
      return mArray == nullptr || mIndex >= mArray->mMaxUsedCount;
    }
    void SkipFree() {
      while (!AtEnd() && (mArray->mBlock[mIndex].mID & DATA_ARRAY_KEY_MASK) == 0) {
        ++mIndex;
      }
    }

    const DataArray *mArray = nullptr;
    unsigned int mIndex = 0;
  };

  using iterator = BasicIterator<T>;
  using const_iterator = BasicIterator<const T>;

  // A const pool still provides mutable objects through its handles.
  mutable std::vector<DataArrayItem> mBlock;
  unsigned int mMaxUsedCount = 0;
  unsigned int mMaxSize = 0;
  unsigned int mFreeListHead = 0;
  unsigned int mSize = 0;
  unsigned int mNextKey = 1;
  const char *mName = nullptr;

  DataArray() = default;
  DataArray(const DataArray &) = delete;
  DataArray &operator=(const DataArray &) = delete;

  ~DataArray() {
    DataArrayDispose();
  }

  void DataArrayInitialize(unsigned int theMaxSize, const char *theName) {
    TOD_ASSERT(mBlock.empty());
    TOD_ASSERT(theMaxSize <= DATA_ARRAY_MAX_SIZE);
    theMaxSize = std::min(theMaxSize, DATA_ARRAY_MAX_SIZE);
    mBlock = std::vector<DataArrayItem>(theMaxSize);
    mMaxSize = theMaxSize;
    mNextKey = DATA_ARRAY_KEY_FIRST;
    mName = theName;
  }

  void DataArrayDispose() {
    DataArrayFreeAll();
    mBlock = std::vector<DataArrayItem>();
    mMaxSize = 0;
    mName = nullptr;
  }

  void DataArrayFree(T *theItem) {
    if (theItem == nullptr) {
      return;
    }
    const unsigned int anId = theItem->mPoolId;
    if (TryToGetRaw(anId) != theItem) {
      TOD_ASSERT(false, "Failed: DataArrayFree({}) in {}", static_cast<void *>(theItem), mName);
      return;
    }
    std::destroy_at(theItem);
    const unsigned int anIndex = anId & DATA_ARRAY_INDEX_MASK;
    mBlock[anIndex].mID = mFreeListHead;
    mFreeListHead = anIndex;
    mSize--;
  }

  void DataArrayFreeAll() {
    for (T &anItem : *this) {
      DataArrayFree(&anItem);
    }

    mFreeListHead = 0;
    mMaxUsedCount = 0;
  }

  IdType DataArrayGetID(const T *theItem) const {
    const unsigned int anId = theItem->mPoolId;
    TOD_ASSERT(TryToGetRaw(anId) == theItem, "Failed: DataArrayGetID({}) for {}",
               static_cast<const void *>(theItem), mName);
    return static_cast<IdType>(anId);
  }

  T *DataArrayAlloc() {
    TOD_ASSERT(!mBlock.empty(), "Data array not initialized: {}", mName);
    TOD_ASSERT(mSize < mMaxSize, "Data array full: {}", mName);
    TOD_ASSERT(mFreeListHead <= mMaxUsedCount, "DataArrayAlloc error in {}", mName);
    if (mBlock.empty() || mSize >= mMaxSize || mFreeListHead > mMaxUsedCount || mFreeListHead >= mMaxSize) {
      return nullptr;
    }

    const unsigned int aNext = mFreeListHead;
    DataArrayItem &aSlot = mBlock[aNext];
    T *anItem = std::construct_at(&aSlot.mItem);

    if (mFreeListHead == mMaxUsedCount) {
      mFreeListHead = ++mMaxUsedCount;
    } else {
      mFreeListHead = aSlot.mID;
    }

    aSlot.mID = (mNextKey++ << DATA_ARRAY_KEY_SHIFT) | aNext;
    anItem->mPoolId = aSlot.mID;
    if (mNextKey == DATA_ARRAY_MAX_SIZE) {
      mNextKey = 1;
    }
    mSize++;

    return anItem;
  }

  T *DataArrayTryToGet(IdType theId) const {
    return TryToGetRaw(static_cast<unsigned int>(theId));
  }

  T *DataArrayGet(IdType theId) const {
    T *anItem = DataArrayTryToGet(theId);
    TOD_ASSERT(anItem != nullptr, "Failed: DataArrayGet(0x{:x}) for {}", static_cast<unsigned int>(theId), mName);
    return anItem;
  }

  iterator begin() {
    return iterator(this, 0);
  }
  std::default_sentinel_t end() {
    return std::default_sentinel;
  }
  const_iterator begin() const {
    return const_iterator(this, 0);
  }
  std::default_sentinel_t end() const {
    return std::default_sentinel;
  }

private:
  T *TryToGetRaw(unsigned int theId) const {
    if ((theId & DATA_ARRAY_KEY_MASK) == 0 || (theId & DATA_ARRAY_INDEX_MASK) >= mMaxUsedCount) {
      return nullptr;
    }

    DataArrayItem &aSlot = mBlock[theId & DATA_ARRAY_INDEX_MASK];
    return aSlot.mID == theId ? &aSlot.mItem : nullptr;
  }
};

// Range over a DataArray that yields object pointers, optionally skipping objects flagged mDead.
// Used where game code works with object pointers: for (Zombie *aZombie : mBoard->Zombies()).
template <typename ArrayType, bool SkipDeadObjects>
class DataArrayPointerRange {
  using T = ArrayType::ValueType;

public:
  class Iterator {
  public:
    using difference_type = std::ptrdiff_t;
    using value_type = T *;

    Iterator() = default;
    explicit Iterator(ArrayType::iterator theIterator) : mIterator(theIterator) {
      SkipDead();
    }

    T *operator*() const {
      return &*mIterator;
    }
    Iterator &operator++() {
      ++mIterator;
      SkipDead();
      return *this;
    }
    void operator++(int) {
      ++*this;
    }
    bool operator==(std::default_sentinel_t theEnd) const {
      return mIterator == theEnd;
    }

  private:
    void SkipDead() {
      if constexpr (SkipDeadObjects) {
        while (!(mIterator == std::default_sentinel) && mIterator->mDead) {
          ++mIterator;
        }
      }
    }

    ArrayType::iterator mIterator;
  };

  explicit DataArrayPointerRange(ArrayType &theArray) : mArray(&theArray) {
  }
  Iterator begin() const {
    return Iterator(mArray->begin());
  }
  std::default_sentinel_t end() const {
    return std::default_sentinel;
  }

private:
  ArrayType *mArray;
};

// All allocated objects of a pool, as pointers.
template <typename T, typename IdType>
DataArrayPointerRange<DataArray<T, IdType>, false> DataArrayObjects(DataArray<T, IdType> &theArray) {
  return DataArrayPointerRange<DataArray<T, IdType>, false>(theArray);
}

// Allocated objects of a pool that are not flagged mDead, as pointers.
template <typename T, typename IdType>
DataArrayPointerRange<DataArray<T, IdType>, true> DataArrayLiveObjects(DataArray<T, IdType> &theArray) {
  return DataArrayPointerRange<DataArray<T, IdType>, true>(theArray);
}
