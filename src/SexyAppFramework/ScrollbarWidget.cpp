#include "ScrollbarWidget.hpp"

#include <algorithm>
#include <cmath>
#include <memory>

#include "Color.hpp"
#include "ScrollListener.hpp"
#include "ScrollbuttonWidget.hpp"
#include "WidgetManager.hpp"

using namespace Sexy;

ScrollbarWidget::ScrollbarWidget(int theId, ScrollListener *theScrollListener)
    : mId(theId), mScrollListener(theScrollListener) {
  SetDisabled(true);

  mUpButton = std::make_unique<ScrollbuttonWidget>(0, this);
  mUpButton->SetDisabled(true);

  mDownButton = std::make_unique<ScrollbuttonWidget>(1, this);
  mDownButton->SetDisabled(true);

  AddWidget(mUpButton.get());
  AddWidget(mDownButton.get());
}

ScrollbarWidget::~ScrollbarWidget() {
  RemoveAllWidgets();
}

void ScrollbarWidget::SetInvisIfNoScroll(bool theInvisIfNoScroll) {
  mInvisIfNoScroll = theInvisIfNoScroll;

  if (mInvisIfNoScroll) {
    SetVisible(false);
    mDownButton->SetVisible(false);
    mUpButton->SetVisible(false);
  }
}

void ScrollbarWidget::SetHorizontal(bool theIsHorizontal) {
  mHorizontal = theIsHorizontal;
  mDownButton->mHorizontal = mHorizontal;
  mUpButton->mHorizontal = mHorizontal;
}

void ScrollbarWidget::ResizeScrollbar(int theX, int theY, int theWidth, int theHeight) {
  Resize(theX, theY, theWidth, theHeight);
  if (mHorizontal) {
    theX = theY = 0; // Use New Container Stuff
    mUpButton->Resize(theX, theY, theHeight, theHeight);
    mDownButton->Resize(theX + theWidth - theHeight, theY, theHeight, theHeight);
  } else {
    theX = theY = 0; // Use New Container Stuff
    mUpButton->Resize(theX, theY, theWidth, theWidth);
    mDownButton->Resize(theX, theY + theHeight - theWidth, theWidth, theWidth);
  }
}

void ScrollbarWidget::SetMaxValue(double theNewMaxValue) {
  mMaxValue = theNewMaxValue;
  ClampValue();
  MarkDirty();
}

void ScrollbarWidget::SetPageSize(double theNewPageSize) {
  mPageSize = theNewPageSize;
  ClampValue();
  MarkDirty();
}

void ScrollbarWidget::SetValue(double theNewValue) {
  mValue = theNewValue;
  ClampValue();
  mScrollListener->ScrollPosition(mId, mValue);
  MarkDirty();
}

bool ScrollbarWidget::AtBottom() {
  return mMaxValue - mPageSize - mValue <= 1.0;
}

void ScrollbarWidget::GoToBottom() {
  mValue = mMaxValue - mPageSize;
  ClampValue();
  SetValue(mValue);
}

void ScrollbarWidget::DrawThumb(Graphics *g, int theX, int theY, int theWidth, int theHeight) {
  g->SetColor(Color(212, 212, 212));
  g->FillRect(theX, theY, theWidth, theHeight);

  g->SetColor(Color(255, 255, 255));
  g->FillRect(theX + 1, theY + 1, theWidth - 2, 1);
  g->FillRect(theX + 1, theY + 1, 1, theHeight - 2);

  g->SetColor(Color::BLACK);
  g->FillRect(theX, theY + theHeight - 1, theWidth, 1);
  g->FillRect(theX + theWidth - 1, theY, 1, theHeight);

  g->SetColor(Color(132, 132, 132));
  g->FillRect(theX + 1, theY + theHeight - 2, theWidth - 2, 1);
  g->FillRect(theX + theWidth - 2, theY + 1, 1, theHeight - 2);
}

int ScrollbarWidget::GetTrackSize() {
  if (mHorizontal) {
    return mWidth - 2 * mUpButton->mWidth;
  }
  return mHeight - 2 * mUpButton->mWidth;
}

int ScrollbarWidget::GetThumbSize() {
  if (mPageSize > mMaxValue || mMaxValue <= 0.0) {
    return 0;
  }

  int const aThumbSize = static_cast<int>(std::lround(GetTrackSize() * mPageSize / mMaxValue));
  return std::max(8, aThumbSize);
}

int ScrollbarWidget::GetThumbPosition() {
  if (mPageSize >= mMaxValue) {
    return mUpButton->mWidth;
  }
  return static_cast<int>(std::lround(mValue * (GetTrackSize() - GetThumbSize()) / (mMaxValue - mPageSize))) +
         mUpButton->mWidth;
}

void ScrollbarWidget::Draw(Graphics *g) {
  int const aThumbSize = GetThumbSize();
  int const aThumbPosition = GetThumbPosition();

  if (mHorizontal) {
    if (mUpdateMode == UPDATE_MODE_PGUP) {
      g->SetColor(Color(48, 48, 48));
    } else {
      g->SetColor(Color(232, 232, 232));
    }
    g->FillRect(0, 0, aThumbPosition, mHeight);

    if (aThumbSize > 0) {
      DrawThumb(g, aThumbPosition, 0, aThumbSize, mHeight);
    }

    if (mUpdateMode == UPDATE_MODE_PGDN) {
      g->SetColor(Color(48, 48, 48));
    } else {
      g->SetColor(Color(232, 232, 232));
    }
    g->FillRect(aThumbPosition + aThumbSize, 0, mWidth - aThumbPosition - aThumbSize, mHeight);
  } else {
    if (mUpdateMode == UPDATE_MODE_PGUP) {
      g->SetColor(Color(48, 48, 48));
    } else {
      g->SetColor(Color(232, 232, 232));
    }
    g->FillRect(0, 0, mWidth, aThumbPosition);

    if (aThumbSize > 0) {
      DrawThumb(g, 0, aThumbPosition, mWidth, aThumbSize);
    }

    if (mUpdateMode == UPDATE_MODE_PGDN) {
      g->SetColor(Color(48, 48, 48));
    } else {
      g->SetColor(Color(232, 232, 232));
    }
    g->FillRect(0, aThumbPosition + aThumbSize, mWidth, mHeight - aThumbPosition - aThumbSize);
  }
}

void ScrollbarWidget::ClampValue() {
  double const anOldValue = mValue;

  mValue = std::min(mValue, mMaxValue - mPageSize);
  mValue = std::max(mValue, 0.0);

  bool const aCanScroll = mPageSize < mMaxValue;

  SetDisabled(!aCanScroll);
  mUpButton->SetDisabled(!aCanScroll);
  mDownButton->SetDisabled(!aCanScroll);

  if (mInvisIfNoScroll) {
    SetVisible(aCanScroll);
    mDownButton->SetVisible(aCanScroll);
    mUpButton->SetVisible(aCanScroll);
  }

  if (mValue != anOldValue) {
    mScrollListener->ScrollPosition(mId, mValue);
  }
}

void ScrollbarWidget::SetThumbPosition(int thePosition) {
  int const aRange = GetTrackSize() - GetThumbSize();
  if (aRange <= 0) {
    return;
  }
  SetValue(((thePosition - mUpButton->mWidth) * (mMaxValue - mPageSize)) / aRange);
}

void ScrollbarWidget::ButtonPress(int theId) {
  mButtonAcc = 0;

  if (theId == 0) {
    SetValue(mValue - 1);
  } else {
    SetValue(mValue + 1);
  }
}

void ScrollbarWidget::ButtonDepress(int theId) {
}

void ScrollbarWidget::ButtonDownTick(int theId) {
  if (theId == 0) {
    if (++mButtonAcc >= 25) {
      SetValue(mValue - 1);
      mButtonAcc = 24;
    }
  } else {
    if (++mButtonAcc >= 25) {
      SetValue(mValue + 1);
      mButtonAcc = 24;
    }
  }
}

void ScrollbarWidget::Update() {
  Widget::Update();

  switch (mUpdateMode) {
  case UPDATE_MODE_PGUP:
    if (ThumbCompare(mLastMouseX, mLastMouseY) != -1) {
      mUpdateMode = UPDATE_MODE_IDLE;
      MarkDirty();
    } else if (++mUpdateAcc >= 25) {
      SetValue(mValue - mPageSize);
      mUpdateAcc = 20;
    }
    break;
  case UPDATE_MODE_PGDN:
    if (ThumbCompare(mLastMouseX, mLastMouseY) != 1) {
      mUpdateMode = UPDATE_MODE_IDLE;
      MarkDirty();
    } else if (++mUpdateAcc >= 25) {
      SetValue(mValue + mPageSize);
      mUpdateAcc = 20;
    }
    break;
  }
}

int ScrollbarWidget::ThumbCompare(int x, int y) {
  int aTrackPosition = 0;

  if (mHorizontal) {
    aTrackPosition = x;
  } else {
    aTrackPosition = y;
  }

  if (aTrackPosition < GetThumbPosition()) {
    return -1;
  }

  if (aTrackPosition >= GetThumbPosition() + GetThumbSize()) {
    return 1;
  }

  return 0;
}

void ScrollbarWidget::MouseDown(int x, int y, int theBtnNum, int theClickCount) {
  Widget::MouseDown(x, y, theBtnNum, theClickCount);

  if (!mDisabled) {
    switch (ThumbCompare(x, y)) {
    case -1:
      SetValue(mValue - mPageSize);
      mUpdateMode = UPDATE_MODE_PGUP;
      mUpdateAcc = 0;
      break;
    case 0:
      mPressedOnThumb = true;
      mMouseDownThumbPos = GetThumbPosition();
      mMouseDownX = x;
      mMouseDownY = y;
      break;
    case 1:
      SetValue(mValue + mPageSize);
      mUpdateMode = UPDATE_MODE_PGDN;
      mUpdateAcc = 0;
      break;
    }
  }

  mLastMouseX = x;
  mLastMouseY = y;
}

void ScrollbarWidget::MouseUp(int x, int y, int theBtnNum, int theClickCount) {
  Widget::MouseUp(x, y, theBtnNum, theClickCount);

  mUpdateMode = 0;
  mPressedOnThumb = false;
  MarkDirty();
}

void ScrollbarWidget::MouseDrag(int x, int y) {
  Widget::MouseDrag(x, y);

  if (mPressedOnThumb) {
    if (mHorizontal) {
      SetThumbPosition(mMouseDownThumbPos + x - mMouseDownX);
    } else {
      SetThumbPosition(mMouseDownThumbPos + y - mMouseDownY);
    }
  }

  mLastMouseX = x;
  mLastMouseY = y;
}
