#pragma once

#include <algorithm>
#include <array>

#include "Color.hpp"
#include "Rect.hpp"

namespace Sexy {

class Image;

class RenderCommand {
public:
  Image *mImage{};
  int mDestX = 0;
  int mDestY = 0;
  Rect mSrc;
  int mMode = -1;
  Color mColor;
  RenderCommand *mNext{};
};

class RenderCommandList {
  static constexpr int LIST_SIZE = 256;

  class List {
  public:
    RenderCommand *mHead{};
    RenderCommand *mTail{};
  };
  using ListArray = std::array<RenderCommandList::List, LIST_SIZE>;

  class iterator {
    friend class RenderCommandList;

  public:
    RenderCommand &operator*() const {
      return *mCurrent;
    }
    RenderCommand *operator->() const {
      return mCurrent;
    }
    // pre increment
    iterator &operator++() {
      if (mOrder >= LIST_SIZE) {
        return *this; // reached end
      }
      if (mCurrent) {
        mCurrent = mCurrent->mNext;
      }
      while (!mCurrent) {
        if (mOrder < LIST_SIZE) {
          ++mOrder;
        }
        if (mOrder >= LIST_SIZE) {
          return *this; // reached end
        }
        mCurrent = mLists[mOrder].mHead;
      }
      return *this;
    }
    // post increment
    iterator operator++(int) {
      iterator old = *this;
      ++(*this);
      return old;
    }
    friend bool operator==(const iterator &a, const iterator &b) {
      return a.mOrder == b.mOrder && a.mCurrent == b.mCurrent;
    }
    friend bool operator!=(const iterator &a, const iterator &b) {
      return !(a == b);
    }

  private:
    iterator(ListArray &theLists, int theOrder) : mLists(theLists), mOrder(theOrder) {
      if (theOrder >= 0 && theOrder < LIST_SIZE) {
        mCurrent = mLists[theOrder].mHead;
      } else {
        mCurrent = nullptr;
      }
    }
    ListArray &mLists;
    int mOrder;
    RenderCommand *mCurrent;
  };

public:
  void Clear() {
    mLists = {};
    mBufferNextIdx = 0;
  }
  RenderCommand *PushWithOrder(int theOrder) {
    auto *aCommand = Allocate();
    if (aCommand) {
      int const aOrderIdx = std::min(std::max(theOrder + 128, 0), 255);
      auto &aList = mLists[aOrderIdx];
      if (aList.mTail) {
        aList.mTail->mNext = aCommand;
        aList.mTail = aCommand;
      } else {
        aList.mHead = aCommand;
        aList.mTail = aCommand;
      }
    }
    return aCommand;
  }
  iterator begin() {
    iterator it(mLists, -1);
    ++it; // advance to first element
    return it;
  }
  iterator end() {
    return {mLists, LIST_SIZE};
  }

private:
  RenderCommand *Allocate() {
    if (mBufferNextIdx >= static_cast<int>(mBuffer.size())) {
      return nullptr;
    }
    auto *aCommand = &mBuffer[mBufferNextIdx++];
    new (aCommand) RenderCommand;
    return aCommand;
  }
  std::array<RenderCommand, 4096> mBuffer{};
  int mBufferNextIdx{};
  ListArray mLists{};
};

} // namespace Sexy
