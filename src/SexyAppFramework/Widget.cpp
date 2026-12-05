#include "Widget.hpp"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <span>
#include <string>

#include "Color.hpp"
#include "Common.hpp"
#include "EnumUtils.hpp"
#include "Font.hpp"
#include "Graphics.hpp"
#include "Image.hpp"
#include "KeyCodes.hpp"
#include "Point.hpp"
#include "Rect.hpp"
#include "SexyAppBase.hpp"
#include "WidgetContainer.hpp"
#include "WidgetManager.hpp"

using namespace Sexy;

bool Widget::gWriteColoredString = true;

Widget::Widget() {
  mWidgetManager = nullptr;
}

void Widget::WidgetRemovedHelper() {
  if (mWidgetManager == nullptr) {
    return;
  }

  // Call RemovedFromManager on all child widgets and disable them and stuff like that
  for (auto *aWidget : mWidgets) {
    aWidget->WidgetRemovedHelper();
  }

  mWidgetManager->DisableWidget(this);

  auto anItr = mWidgetManager->mPreModalInfoList.begin();
  while (anItr != mWidgetManager->mPreModalInfoList.end()) {
    PreModalInfo *aPreModalInfo = &(*anItr);
    if (aPreModalInfo->mPrevBaseModalWidget == this) {
      aPreModalInfo->mPrevBaseModalWidget = nullptr;
    }
    if (aPreModalInfo->mPrevFocusWidget == this) {
      aPreModalInfo->mPrevFocusWidget = nullptr;
    }
    ++anItr;
  }

  RemovedFromManager(mWidgetManager);
  MarkDirtyFull(this);

  mWidgetManager = nullptr;
}

void Widget::OrderInManagerChanged() {
}

bool Widget::IsPointVisible(int /*x*/, int /*y*/) {
  return true;
}

void Widget::SetVisible(bool theIsVisible) {
  if (mVisible == theIsVisible) {
    return;
  }

  mVisible = theIsVisible;

  if (mVisible) {
    MarkDirty();
  } else {
    MarkDirtyFull();
  }

  if (mWidgetManager != nullptr) {
    mWidgetManager->RehupMouse();
  }
}

void Widget::Draw(Graphics *g) // Already translated
{
}

void Widget::DrawOverlay(Graphics *g) {
}

void Widget::DrawOverlay(Graphics *g, int /*thePriority*/) {
  DrawOverlay(g);
}

void Widget::SetColors(std::span<const std::array<int, 3>> theColors) {
  mColors.clear();

  for (size_t i = 0; i < theColors.size(); i++) {
    SetColor(static_cast<int>(i), Color(theColors[i][0], theColors[i][1], theColors[i][2]));
  }
  MarkDirty();
}

void Widget::SetColors(std::span<const std::array<int, 4>> theColors) {
  mColors.clear();

  for (size_t i = 0; i < theColors.size(); i++) {
    SetColor(static_cast<int>(i), Color(theColors[i][0], theColors[i][1], theColors[i][2], theColors[i][3]));
  }

  MarkDirty();
}

void Widget::SetColor(int theIdx, const Color &theColor) {
  if (theIdx < 0) {
    return;
  }
  if (theIdx >= static_cast<int>(mColors.size())) {
    mColors.resize(theIdx + 1);
  }

  mColors[theIdx] = theColor;
  MarkDirty();
}

const Color &Widget::GetColor(int theIdx) {
  static Color const A_COLOR;
  if (theIdx >= 0 && theIdx < static_cast<int>(mColors.size())) {
    return mColors[theIdx];
  }
  return A_COLOR;
}

Color Widget::GetColor(int theIdx, const Color &theDefaultColor) {
  if (theIdx >= 0 && theIdx < static_cast<int>(mColors.size())) {
    return mColors[theIdx];
  }
  return theDefaultColor;
}

void Widget::Resize(int theX, int theY, int theWidth, int theHeight) {
  if ((mX == theX) && (mY == theY) && (mWidth == theWidth) && (mHeight == theHeight)) {
    return;
  }

  // Mark everything dirty that is over or under the old position
  MarkDirtyFull();

  mX = theX;
  mY = theY;
  mWidth = theWidth;
  mHeight = theHeight;

  // Mark things dirty that are over the new position
  MarkDirty();

  if (mWidgetManager != nullptr) {
    mWidgetManager->RehupMouse();
  }
}

void Widget::Resize(const Rect &theRect) {
  Resize(theRect.mX, theRect.mY, theRect.mWidth, theRect.mHeight);
}

void Widget::Move(int theNewX, int theNewY) {
  Resize(theNewX, theNewY, mWidth, mHeight);
}

bool Widget::WantsFocus() {
  return mWantsFocus;
}

void Widget::SetDisabled(bool theIsDisabled) {
  if (mDisabled == theIsDisabled) {
    return;
  }

  mDisabled = theIsDisabled;

  if (theIsDisabled && (mWidgetManager != nullptr)) {
    mWidgetManager->DisableWidget(this);
  }

  MarkDirty();

  // Incase a widget is enabled right under our cursor
  if ((!theIsDisabled) && (mWidgetManager != nullptr) &&
      Contains(mWidgetManager->mLastMouseX, mWidgetManager->mLastMouseY)) {
    mWidgetManager->MousePosition(mWidgetManager->mLastMouseX, mWidgetManager->mLastMouseY);
  }
}

void Widget::GotFocus() {
  mHasFocus = true;
}

void Widget::LostFocus() {
  mHasFocus = false;
}

void Widget::Update() {
  WidgetContainer::Update();
}

void Widget::UpdateF(float theFrac) {
}

void Widget::KeyChar(SexyChar theChar) {
}

void Widget::KeyDown(KeyCode theKey) {
  if (theKey == KeyCode::KEYCODE_TAB) {
    if (mWidgetManager->mKeyDown[static_cast<int>(KeyCode::KEYCODE_SHIFT)]) {
      if (mTabPrev != nullptr) {
        mWidgetManager->SetFocus(mTabPrev);
      }
    } else {
      if (mTabNext != nullptr) {
        mWidgetManager->SetFocus(mTabNext);
      }
    }
  }
}

void Widget::KeyUp(KeyCode theKey) {
}

void Widget::ShowFinger(bool on) {
  if (mWidgetManager == nullptr) {
    return;
  }

  if (on) {
    mWidgetManager->mApp->SetCursor(CURSOR_HAND);
  } else {
    mWidgetManager->mApp->SetCursor(CURSOR_POINTER);
  }
}

void Widget::MouseEnter() {
}

void Widget::MouseLeave() {
}

void Widget::MouseMove(int x, int y) {
}

void Widget::MouseDown(int x, int y, int theClickCount) {
  if (theClickCount == 3) {
    MouseDown(x, y, 2, 1);
  } else if (theClickCount >= 0) {
    MouseDown(x, y, 0, theClickCount);
  } else {
    MouseDown(x, y, 1, -theClickCount);
  }
}

void Widget::MouseDown(int x, int y, int theBtnNum, int theClickCount) {
}

void Widget::MouseUp(int x, int y) {
}

void Widget::MouseUp(int x, int y, int theLastDownButtonId) {
  MouseUp(x, y);

  if (theLastDownButtonId == 3) {
    MouseUp(x, y, 2, 1);
  } else if (theLastDownButtonId >= 0) {
    MouseUp(x, y, 0, theLastDownButtonId);
  } else {
    MouseUp(x, y, 1, -theLastDownButtonId);
  }
}

void Widget::MouseUp(int x, int y, int theBtnNum, int theClickCount) {
}

void Widget::MouseDrag(int x, int y) {
}

void Widget::MouseWheel(int theDelta) {
}

//////// Helper functions

Rect Widget::WriteCenteredLine(Graphics *g, int theOffset, const std::string &theLine) {
  Font *aFont = g->GetFont();
  int const aWidth = aFont->StringWidth(theLine);
  int const aX = (mWidth - aWidth) / 2;

  g->DrawString(theLine, aX, theOffset);

  return {aX, theOffset - aFont->GetAscent(), aWidth, aFont->GetHeight()};
}

Rect Widget::WriteCenteredLine(Graphics *g,
                               int theOffset,
                               const std::string &theLine,
                               Color theColor1,
                               Color theColor2,
                               const Point &theShadowOffset) {
  Font *aFont = g->GetFont();
  int const aWidth = aFont->StringWidth(theLine);
  int const aX = (mWidth - aWidth) / 2;

  g->SetColor(theColor2);
  g->DrawString(theLine, (mWidth - aWidth) / 2 + theShadowOffset.mX, theOffset + theShadowOffset.mY);

  g->SetColor(theColor1);
  g->DrawString(theLine, (mWidth - aWidth) / 2, theOffset);

  // account for shadow in position and size
  return {aX + std::min(0, theShadowOffset.mX),
          theOffset - aFont->GetAscent() + std::min(0, theShadowOffset.mY),
          aWidth + abs(theShadowOffset.mX),
          aFont->GetHeight() + abs(theShadowOffset.mY)};
}

int Widget::WriteString(Graphics *g,
                        const std::string &theString,
                        int theX,
                        int theY,
                        int theWidth,
                        int theJustification,
                        bool theDrawString,
                        int theOffset,
                        int theLength) {
  bool const aOldColored = g->mWriteColoredString;
  g->mWriteColoredString = gWriteColoredString;
  int const aXOffset = g->WriteString(theString, theX, theY, theWidth, theJustification, theDrawString, theOffset, theLength);
  g->mWriteColoredString = aOldColored;

  return aXOffset;
}

int Widget::WriteWordWrapped(
    Graphics *g, const Rect &theRect, const std::string &theLine, int theLineSpacing, int theJustification) {
  bool const aOldColored = g->mWriteColoredString;
  g->mWriteColoredString = gWriteColoredString;
  int const aReturn = g->WriteWordWrapped(theRect, theLine, theLineSpacing, theJustification);
  g->mWriteColoredString = aOldColored;

  return aReturn;
}

int Widget::GetWordWrappedHeight(Graphics *g, int theWidth, const std::string &theLine, int theLineSpacing) {
  return g->GetWordWrappedHeight(theWidth, theLine, theLineSpacing);
}

int Widget::GetNumDigits(int theNumber) {
  int64_t aDivisor = 10;
  int aNumDigits = 1;
  while (theNumber >= aDivisor) {
    aNumDigits++;
    aDivisor *= 10;
  }

  return aNumDigits;
}

void Widget::WriteNumberFromStrip(Graphics *g, int theNumber, int theX, int theY, Image *theNumberStrip, int theSpacing) {
  int64_t aDivisor = 10;
  int aNumDigits = 1;
  while (theNumber >= aDivisor) {
    aNumDigits++;
    aDivisor *= 10;
  }
  if (theNumber == 0) {
    aDivisor = 10;
  }

  int const aDigitLen = theNumberStrip->GetWidth() / 10;

  for (int aDigitIdx = 0; aDigitIdx < aNumDigits; aDigitIdx++) {
    aDivisor /= 10;
    int const aDigit = static_cast<int>((theNumber / aDivisor) % 10);

    Graphics aClipG(*g);
    aClipG.ClipRect(theX + aDigitIdx * (aDigitLen + theSpacing), theY, aDigitLen, theNumberStrip->GetHeight());
    aClipG.DrawImage(theNumberStrip, theX + aDigitIdx * (aDigitLen + theSpacing) - aDigit * aDigitLen, theY);
  }
}

bool Widget::Contains(int theX, int theY) {
  return ((theX >= mX) && (theX < mX + mWidth) && (theY >= mY) && (theY < mY + mHeight));
}

Rect Widget::GetInsetRect() {
  return {mX + mMouseInsets.mLeft,
          mY + mMouseInsets.mTop,
          mWidth - mMouseInsets.mLeft - mMouseInsets.mRight,
          mHeight - mMouseInsets.mTop - mMouseInsets.mBottom};
}

void Widget::DeferOverlay(int thePriority) {
  mWidgetManager->DeferOverlay(this, thePriority);
}

void Widget::Layout(
    LayoutFlags theLayoutFlags, Widget *theRelativeWidget, int theLeftPad, int theTopPad, int theWidthPad, int theHeightPad) {
  int aRelLeft = theRelativeWidget->Left();
  int aRelTop = theRelativeWidget->Top();
  if (theRelativeWidget == mParent) {
    aRelLeft = 0;
    aRelTop = 0;
  }

  int const aRelWidth = theRelativeWidget->Width();
  int const aRelHeight = theRelativeWidget->Height();
  int const aRelRight = aRelLeft + aRelWidth;
  int const aRelBottom = aRelTop + aRelHeight;

  int aLeft = Left();
  int aTop = Top();
  int aWidth = Width();
  int aHeight = Height();

  if (HasFlag(theLayoutFlags, LayoutFlags::LAY_SAME_WIDTH)) {
    aWidth = aRelWidth + theWidthPad;
  }
  if (HasFlag(theLayoutFlags, LayoutFlags::LAY_SAME_HEIGHT)) {
    aHeight = aRelHeight + theHeightPad;
  }
  if (HasFlag(theLayoutFlags, LayoutFlags::LAY_SET_LEFT)) {
    aLeft = theLeftPad;
  }
  if (HasFlag(theLayoutFlags, LayoutFlags::LAY_SET_TOP)) {
    aTop = theTopPad;
  }
  if (HasFlag(theLayoutFlags, LayoutFlags::LAY_SET_WIDTH)) {
    aWidth = theWidthPad;
  }
  if (HasFlag(theLayoutFlags, LayoutFlags::LAY_SET_HEIGHT)) {
    aHeight = theHeightPad;
  }
  if (HasFlag(theLayoutFlags, LayoutFlags::LAY_ABOVE)) {
    aTop = aRelTop - aHeight + theTopPad;
  }
  if (HasFlag(theLayoutFlags, LayoutFlags::LAY_BELOW)) {
    aTop = aRelBottom + theTopPad;
  }
  if (HasFlag(theLayoutFlags, LayoutFlags::LAY_RIGHT)) {
    aLeft = aRelRight + theLeftPad;
  }
  if (HasFlag(theLayoutFlags, LayoutFlags::LAY_LEFT)) {
    aLeft = aRelLeft - aWidth + theLeftPad;
  }
  if (HasFlag(theLayoutFlags, LayoutFlags::LAY_SAME_LEFT)) {
    aLeft = aRelLeft + theLeftPad;
  }
  if (HasFlag(theLayoutFlags, LayoutFlags::LAY_SAME_RIGHT)) {
    aLeft = aRelRight - aWidth + theLeftPad;
  }
  if (HasFlag(theLayoutFlags, LayoutFlags::LAY_SAME_TOP)) {
    aTop = aRelTop + theTopPad;
  }
  if (HasFlag(theLayoutFlags, LayoutFlags::LAY_SAME_BOTTOM)) {
    aTop = aRelBottom - aHeight + theTopPad;
  }
  if (HasFlag(theLayoutFlags, LayoutFlags::LAY_GROW_TO_RIGHT)) {
    aWidth = aRelRight - aLeft + theWidthPad;
  }
  if (HasFlag(theLayoutFlags, LayoutFlags::LAY_GROW_TO_LEFT)) {
    aWidth = aRelLeft - aLeft + theWidthPad;
  }
  if (HasFlag(theLayoutFlags, LayoutFlags::LAY_GROW_TO_TOP)) {
    aHeight = aRelTop - aTop + theHeightPad;
  }
  if (HasFlag(theLayoutFlags, LayoutFlags::LAY_GROW_TO_BOTTOM)) {
    aHeight = aRelBottom - aTop + theHeightPad;
  }
  if (HasFlag(theLayoutFlags, LayoutFlags::LAY_H_CENTER)) {
    aLeft = aRelLeft + (aRelWidth - aWidth) / 2 + theLeftPad;
  }
  if (HasFlag(theLayoutFlags, LayoutFlags::LAY_V_CENTER)) {
    aTop = aRelTop + (aRelHeight - aHeight) / 2 + theTopPad;
  }

  Resize(aLeft, aTop, aWidth, aHeight);
}
