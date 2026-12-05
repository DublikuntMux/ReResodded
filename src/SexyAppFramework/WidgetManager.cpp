#include "WidgetManager.hpp"

#include <algorithm>
#include <array>
#include <cstdint>
#include <utility>

#include "Common.hpp"
#include "Debug.hpp"
#include "Flags.hpp"
#include "Graphics.hpp"
#include "Image.hpp"
#include "KeyCodes.hpp"
#include "PerfTimer.hpp"
#include "Point.hpp"
#include "Rect.hpp"
#include "SexyAppBase.hpp"
#include "Widget.hpp"

using namespace Sexy;

WidgetManager::WidgetManager(SexyAppBase *theApp) : mApp(theApp) {

  mWidgetManager = this;
  mDefaultBelowModalFlagsMod.mRemoveFlags = WIDGETFLAGS_ALLOW_MOUSE | WIDGETFLAGS_ALLOW_FOCUS;
  mWidth = 0;
  mHeight = 0;
  mUpdateCnt = 0;
}

WidgetManager::~WidgetManager() {
  FreeResources();
}

void WidgetManager::FreeResources() {
}

void WidgetManager::DisableWidget(Widget *theWidget) {
  if (mOverWidget == theWidget) {
    Widget *aOverWidget = mOverWidget;
    mOverWidget = nullptr;
    MouseLeave(aOverWidget);
  }

  if (mLastDownWidget == theWidget) {
    Widget *aLastDownWidget = mLastDownWidget;
    mLastDownWidget = nullptr;
    DoMouseUps(aLastDownWidget, mDownButtons);
    mDownButtons = 0;
  }

  if (mFocusWidget == theWidget) {
    Widget *aFocusWidget = mFocusWidget;
    mFocusWidget = nullptr;
    aFocusWidget->LostFocus();
  }

  if (mBaseModalWidget == theWidget) {
    mBaseModalWidget = nullptr;
  }
}

unsigned int WidgetManager::GetWidgetFlags() const {
  return mHasFocus ? mWidgetFlags : GetModFlags(mWidgetFlags, mLostFocusFlagsMod);
}

Widget *WidgetManager::GetAnyWidgetAt(int x, int y, int *theWidgetX, int *theWidgetY) {
  bool aFound = false;
  return GetWidgetAtHelper(x, y, GetWidgetFlags(), &aFound, theWidgetX, theWidgetY);
}

Widget *WidgetManager::GetWidgetAt(int x, int y, int *theWidgetX, int *theWidgetY) {
  Widget *aWidget = GetAnyWidgetAt(x, y, theWidgetX, theWidgetY);
  if ((aWidget != nullptr) && aWidget->mDisabled) {
    aWidget = nullptr;
  }
  return aWidget;
}

bool WidgetManager::IsLeftButtonDown() const {
  return (mActualDownButtons & 1u) != 0;
}

bool WidgetManager::IsMiddleButtonDown() const {
  return (mActualDownButtons & 4u) != 0;
}

bool WidgetManager::IsRightButtonDown() const {
  return (mActualDownButtons & 2u) != 0;
}

void WidgetManager::DoMouseUps() {
  if (mLastDownWidget != nullptr && mDownButtons != 0) {
    DoMouseUps(mLastDownWidget, mDownButtons);
    mDownButtons = 0;
    mLastDownWidget = nullptr;
  }
}

void WidgetManager::DeferOverlay(Widget *theWidget, int thePriority) {
  mDeferredOverlayWidgets.emplace_back(theWidget, thePriority);
  mMinDeferredOverlayPriority = std::min(thePriority, mMinDeferredOverlayPriority);
}

void WidgetManager::FlushDeferredOverlayWidgets(int theMaxPriority) {
  for (;;) {
    int aNextMinPriority = 0x7FFFFFFF;

    for (auto &aDeferredOverlayWidget : mDeferredOverlayWidgets) {
      Widget *aWidget = aDeferredOverlayWidget.first;
      if (aWidget != nullptr) {
        int const aPriority = aDeferredOverlayWidget.second;

        if (aPriority == mMinDeferredOverlayPriority) {
          // Overlays don't get clipped
          Graphics g(*mCurG);
          g.Translate(-mMouseDestRect.mX, -mMouseDestRect.mY);
          g.Translate(aWidget->mX, aWidget->mY);

          aWidget->DrawOverlay(&g, aPriority);
          aDeferredOverlayWidget.first = nullptr;
        } else {
          aNextMinPriority = std::min(aPriority, aNextMinPriority);
        }
      }
    }

    mMinDeferredOverlayPriority = aNextMinPriority;
    if (aNextMinPriority == 0x7FFFFFFF) {
      // No more widgets lined up for overlays, clear our vector
      mDeferredOverlayWidgets.resize(0);
      break;
    }

    // Lowest overlay priority is higher or equal to our current widget,
    //  so continue deferring
    if (aNextMinPriority >= theMaxPriority) {
      break;
    }
  }
}

void WidgetManager::DoMouseUps(Widget *theWidget, uint32_t theDownCode) const {
  std::array<int, 3> aClickCountTable = {1, -1, 3};
  for (int i = 0; i < 3; i++) {
    if ((theDownCode & (1u << static_cast<unsigned int>(i))) != 0) {
      theWidget->mIsDown = false;
      theWidget->MouseUp(mLastMouseX - theWidget->mX, mLastMouseY - theWidget->mY, aClickCountTable[i]);
    }
  }
}

void WidgetManager::RemapMouse(int &theX, int &theY) const {
  if (mMouseSourceRect.mWidth > 0) {
    theX = (theX - mMouseSourceRect.mX) * mMouseDestRect.mWidth / mMouseSourceRect.mWidth + mMouseDestRect.mX;
  }
  if (mMouseSourceRect.mHeight > 0) {
    theY = (theY - mMouseSourceRect.mY) * mMouseDestRect.mHeight / mMouseSourceRect.mHeight + mMouseDestRect.mY;
  }
}

void WidgetManager::MouseEnter(Widget *theWidget) {
  theWidget->mIsOver = true;

  theWidget->MouseEnter();
  if (theWidget->mDoFinger) {
    theWidget->ShowFinger(true);
  }
}

void WidgetManager::MouseLeave(Widget *theWidget) {
  theWidget->mIsOver = false;

  theWidget->MouseLeave();
  if (theWidget->mDoFinger) {
    theWidget->ShowFinger(false);
  }
}

void WidgetManager::SetBaseModal(Widget *theWidget, const FlagsMod &theBelowFlagsMod) {
  mBaseModalWidget = theWidget;
  mBelowModalFlagsMod = theBelowFlagsMod;

  if ((mOverWidget != nullptr) && (mBelowModalFlagsMod.mRemoveFlags & WIDGETFLAGS_ALLOW_MOUSE) != 0 &&
      IsBelow(mOverWidget, mBaseModalWidget)) {
    Widget *aWidget = mOverWidget;
    mOverWidget = nullptr;
    MouseLeave(aWidget);
  }

  if ((mLastDownWidget != nullptr) && (mBelowModalFlagsMod.mRemoveFlags & WIDGETFLAGS_ALLOW_MOUSE) != 0 &&
      IsBelow(mLastDownWidget, mBaseModalWidget)) {
    Widget *aWidget = mLastDownWidget;
    uint32_t const aDownButtons = mDownButtons;
    mDownButtons = 0;
    mLastDownWidget = nullptr;
    DoMouseUps(aWidget, aDownButtons);
  }

  if ((mFocusWidget != nullptr) && (mBelowModalFlagsMod.mRemoveFlags & WIDGETFLAGS_ALLOW_FOCUS) != 0 &&
      IsBelow(mFocusWidget, mBaseModalWidget)) {
    Widget *aWidget = mFocusWidget;
    mFocusWidget = nullptr;
    aWidget->LostFocus();
  }
}

void WidgetManager::AddBaseModal(Widget *theWidget, const FlagsMod &theBelowFlagsMod) {
  PreModalInfo aPreModalInfo;
  aPreModalInfo.mBaseModalWidget = theWidget;
  aPreModalInfo.mPrevBaseModalWidget = mBaseModalWidget;
  aPreModalInfo.mPrevFocusWidget = mFocusWidget;
  aPreModalInfo.mPrevBelowModalFlagsMod = mBelowModalFlagsMod;
  mPreModalInfoList.push_back(aPreModalInfo);

  SetBaseModal(theWidget, theBelowFlagsMod);
}

void WidgetManager::AddBaseModal(Widget *theWidget) {
  AddBaseModal(theWidget, mDefaultBelowModalFlagsMod);
}

void WidgetManager::RemoveBaseModal(Widget *theWidget) {
  DebugAssert([&] { return !mPreModalInfoList.empty(); });

  bool aFirst = true;

  while (!mPreModalInfoList.empty()) {
    PreModalInfo const *aPreModalInfo = &mPreModalInfoList.back();

    if (aFirst && (aPreModalInfo->mBaseModalWidget != theWidget)) {
      // We don't remove it yet, because we want to restore
      //  its keyboard focused widget and crap later
      return;
    }

    // If we removed a widget's self from pre-modal info before
    //  then that means the dialog got removed out-of-order but we
    //  deferred setting the state back until now
    bool const aDone = (aPreModalInfo->mPrevBaseModalWidget != nullptr) || (mPreModalInfoList.size() == 1);

    SetBaseModal(aPreModalInfo->mPrevBaseModalWidget, aPreModalInfo->mPrevBelowModalFlagsMod);

    if (mFocusWidget == nullptr) {
      mFocusWidget = aPreModalInfo->mPrevFocusWidget;
      if (mFocusWidget != nullptr) {
        mFocusWidget->GotFocus();
      }
    }

    mPreModalInfoList.pop_back();

    if (aDone) {
      break;
    }

    aFirst = false;
  }
}

void WidgetManager::Resize(const Rect &theMouseDestRect, const Rect &theMouseSourceRect) {
  mWidth = theMouseDestRect.mWidth + 2 * theMouseDestRect.mX;
  mHeight = theMouseDestRect.mHeight + 2 * theMouseDestRect.mY;
  mMouseDestRect = theMouseDestRect;
  mMouseSourceRect = theMouseSourceRect;
}

void WidgetManager::SetFocus(Widget *theWidget) {
  if (theWidget == mFocusWidget) {
    return;
  }

  if (mFocusWidget != nullptr) {
    mFocusWidget->LostFocus();
  }

  if ((theWidget != nullptr) && (theWidget->mWidgetManager == this)) {
    mFocusWidget = theWidget;

    if (mHasFocus && (mFocusWidget != nullptr)) {
      mFocusWidget->GotFocus();
    }
  } else {
    mFocusWidget = nullptr;
  }
}

void WidgetManager::GotFocus() {
  if (!mHasFocus) {
    mHasFocus = true;

    if (mFocusWidget != nullptr) {
      mFocusWidget->GotFocus();
    }
  }
}

void WidgetManager::LostFocus() {
  if (mHasFocus) {
    mActualDownButtons = 0;
    for (int aKeyNum = 0; aKeyNum < 0xFF; aKeyNum++) {
      if (mKeyDown[aKeyNum]) {
        KeyUp(static_cast<KeyCode>(aKeyNum));
      }
    }

    mHasFocus = false;

    if (mFocusWidget != nullptr) {
      mFocusWidget->LostFocus();
    }
  }
}

void WidgetManager::InitModalFlags(ModalFlags *theModalFlags) {
  theModalFlags->mIsOver = mBaseModalWidget == nullptr;
  theModalFlags->mOverFlags = GetWidgetFlags();
  theModalFlags->mUnderFlags = GetModFlags(theModalFlags->mOverFlags, mBelowModalFlagsMod);
}

void WidgetManager::DrawWidgetsTo(Graphics *g) {
  mCurG = g;

  ModalFlags aModalFlags{};
  InitModalFlags(&aModalFlags);

  auto anItr = mWidgets.begin();
  while (anItr != mWidgets.end()) {
    Widget *aWidget = *anItr;

    if (aWidget->mVisible) {
      Graphics aClipG(*g);
      aClipG.Translate(aWidget->mX, aWidget->mY);
      aWidget->DrawAll(&aModalFlags, &aClipG);
    }

    ++anItr;
  }

  mCurG = nullptr;
}

bool WidgetManager::DrawScreen() {
  SEXY_AUTO_PERF("WidgetManager::DrawScreen");

  ModalFlags aModalFlags{};
  InitModalFlags(&aModalFlags);

  bool aDrewStuff = false;

  int aDirtyCount = 0;

  // Survey
  auto anItr = mWidgets.begin();
  while (anItr != mWidgets.end()) {
    Widget const *aWidget = *anItr;
    if (aWidget->mDirty) {
      aDirtyCount++;
    }
    ++anItr;
  }

  mMinDeferredOverlayPriority = 0x7FFFFFFF;
  mDeferredOverlayWidgets.resize(0);

  Graphics aScrG(mImage);
  mCurG = &aScrG;

  if (aDirtyCount > 0) {
    Graphics g(aScrG);
    g.Translate(-mMouseDestRect.mX, -mMouseDestRect.mY);

    auto anItr = mWidgets.begin();
    while (anItr != mWidgets.end()) {
      Widget *aWidget = *anItr;

      if (aWidget == mWidgetManager->mBaseModalWidget) {
        aModalFlags.mIsOver = true;
      }

      if (aWidget->mDirty && aWidget->mVisible) {
        Graphics aClipG(g);
        aClipG.Translate(aWidget->mX, aWidget->mY);
        aWidget->DrawAll(&aModalFlags, &aClipG);

        aDirtyCount++;
        aDrewStuff = true;
        aWidget->mDirty = false;
      }

      ++anItr;
    }
  }

  FlushDeferredOverlayWidgets(0x7FFFFFFF);

  mCurG = nullptr;

  return aDrewStuff;
}

bool WidgetManager::UpdateFrame() {
  SEXY_AUTO_PERF("WidgetManager::UpdateFrame");

  ModalFlags aModalFlags{};
  InitModalFlags(&aModalFlags);

  // Keep us from having mLastWMUpdateCount interfere with our own updating
  mUpdateCnt++;
  mLastWMUpdateCount = mUpdateCnt;
  UpdateAll(&aModalFlags);

  return mDirty;
}

bool WidgetManager::UpdateFrameF(float theFrac) {
  SEXY_AUTO_PERF("WidgetManager::UpdateFrame");

  ModalFlags aModalFlags{};
  InitModalFlags(&aModalFlags);

  UpdateFAll(&aModalFlags, theFrac);
  return mDirty;
}

void WidgetManager::SetPopupCommandWidget(Widget *theList) {
  mPopupCommandWidget = theList;
  AddWidget(mPopupCommandWidget);
}

void WidgetManager::RemovePopupCommandWidget() {
  if (mPopupCommandWidget != nullptr) {
    Widget *aWidget = mPopupCommandWidget;
    mPopupCommandWidget = nullptr;
    RemoveWidget(aWidget);
  }
}

void WidgetManager::MousePosition(int x, int y) {
  int const aLastMouseX = mLastMouseX;
  int const aLastMouseY = mLastMouseY;

  mLastMouseX = x;
  mLastMouseY = y;

  int aWidgetX = 0;
  int aWidgetY = 0;
  Widget *aWidget = GetWidgetAt(x, y, &aWidgetX, &aWidgetY);

  if (aWidget != mOverWidget) {
    Widget *aLastOverWidget = mOverWidget;
    mOverWidget = nullptr;

    if (aLastOverWidget != nullptr) {
      MouseLeave(aLastOverWidget);
    }

    mOverWidget = aWidget;
    if (aWidget != nullptr) {
      MouseEnter(aWidget);
      aWidget->MouseMove(aWidgetX, aWidgetY);
    }
  } else if ((aLastMouseX != x || aLastMouseY != y) && aWidget != nullptr) {
    aWidget->MouseMove(aWidgetX, aWidgetY);
  }
}

void WidgetManager::RehupMouse() {
  if (mLastDownWidget != nullptr) {
    if (mOverWidget != nullptr) {
      Widget const *aWidgetOver = GetWidgetAt(mLastMouseX, mLastMouseY, nullptr, nullptr);

      if (aWidgetOver != mLastDownWidget) {
        Widget *anOverWidget = mOverWidget;
        mOverWidget = nullptr;
        MouseLeave(anOverWidget);
      }
    }
  } else if (mMouseIn) {
    MousePosition(mLastMouseX, mLastMouseY);
  }
}

bool WidgetManager::MouseUp(int x, int y, int theClickCount) {
  mLastInputUpdateCnt = mUpdateCnt;

  uint32_t aMask = 0;

  if (theClickCount < 0) {
    aMask = 0x02;
  } else if (theClickCount == 3) {
    aMask = 0x04;
  } else {
    aMask = 0x01;
  }

  // Make sure that we thought this button was down anyway - possibly not, if we
  //  disabled the widget already or something
  mActualDownButtons &= ~aMask;
  if ((mLastDownWidget != nullptr) && ((mDownButtons & aMask) != 0)) {
    Widget *aLastDownWidget = mLastDownWidget;

    mDownButtons &= ~aMask;
    if (mDownButtons == 0) {
      mLastDownWidget = nullptr;
    }

    aLastDownWidget->mIsDown = false;
    aLastDownWidget->MouseUp(x - aLastDownWidget->mX, y - aLastDownWidget->mY, theClickCount);
  } else {
    mDownButtons &= ~aMask;
  }

  MousePosition(x, y);

  return true;
}

bool WidgetManager::MouseDown(int x, int y, int theClickCount) {
  mLastInputUpdateCnt = mUpdateCnt;

  if (theClickCount < 0) {
    mActualDownButtons |= 0x02u;
  } else if (theClickCount == 3) {
    mActualDownButtons |= 0x04u;
  } else {
    mActualDownButtons |= 0x01u;
  }

  MousePosition(x, y);

  if ((mPopupCommandWidget != nullptr) && (!mPopupCommandWidget->Contains(x, y))) {
    RemovePopupCommandWidget();
  }

  int aWidgetX = 0;
  int aWidgetY = 0;
  Widget *aWidget = nullptr;
  if (mLastDownWidget != nullptr) {
    aWidget = mLastDownWidget;
    Point const anAbsPos = aWidget->GetAbsPos();
    aWidgetX = x - anAbsPos.mX;
    aWidgetY = y - anAbsPos.mY;
  } else {
    aWidget = GetWidgetAt(x, y, &aWidgetX, &aWidgetY);
  }

  if (theClickCount < 0) {
    mLastDownButtonId = -1;
    mDownButtons |= 0x02u;
  } else if (theClickCount == 3) {
    mLastDownButtonId = 2;
    mDownButtons |= 0x04u;
  } else {
    mLastDownButtonId = 1;
    mDownButtons |= 0x01u;
  }

  mLastDownWidget = aWidget;
  if (aWidget != nullptr) {
    if (aWidget->WantsFocus()) {
      SetFocus(aWidget);
    }

    aWidget->mIsDown = true;
    aWidget->MouseDown(aWidgetX, aWidgetY, theClickCount);
  }

  return true;
}

bool WidgetManager::MouseMove(int x, int y) {
  mLastInputUpdateCnt = mUpdateCnt;

  if (mDownButtons != 0) {
    return MouseDrag(x, y);
  }

  mMouseIn = true;
  MousePosition(x, y);

  return true;
}

bool WidgetManager::MouseDrag(int x, int y) {
  mLastInputUpdateCnt = mUpdateCnt;

  mMouseIn = true;
  mLastMouseX = x;
  mLastMouseY = y;

  if ((mOverWidget != nullptr) && (mOverWidget != mLastDownWidget)) {
    Widget *anOverWidget = mOverWidget;
    mOverWidget = nullptr;
    MouseLeave(anOverWidget);
  }

  if (mLastDownWidget != nullptr) {
    Point const anAbsPos = mLastDownWidget->GetAbsPos();

    int const aWidgetX = x - anAbsPos.mX;
    int const aWidgetY = y - anAbsPos.mY;
    mLastDownWidget->MouseDrag(aWidgetX, aWidgetY);

    Widget const *aWidgetOver = GetWidgetAt(x, y, nullptr, nullptr);

    if ((aWidgetOver == mLastDownWidget) && (aWidgetOver != nullptr)) {
      if (mOverWidget == nullptr) {
        mOverWidget = mLastDownWidget;
        MouseEnter(mOverWidget);
      }
    } else {
      if (mOverWidget != nullptr) {
        Widget *anOverWidget = mOverWidget;
        mOverWidget = nullptr;
        MouseLeave(anOverWidget);
      }
    }
  }

  return true;
}

bool WidgetManager::MouseExit(int /*x*/, int /*y*/) {
  mLastInputUpdateCnt = mUpdateCnt;

  mMouseIn = false;

  if (mOverWidget != nullptr) {
    MouseLeave(mOverWidget);
    mOverWidget = nullptr;
  }

  return true;
}

void WidgetManager::MouseWheel(int theDelta) {
  mLastInputUpdateCnt = mUpdateCnt;

  if (mFocusWidget != nullptr) {
    mFocusWidget->MouseWheel(theDelta);
  }
}

bool WidgetManager::KeyChar(SexyChar theChar) {
  mLastInputUpdateCnt = mUpdateCnt;

  if (theChar == static_cast<SexyChar>(KeyCode::KEYCODE_TAB) && mKeyDown[static_cast<int>(KeyCode::KEYCODE_CONTROL)]) {
    if (mDefaultTab != nullptr) {
      mDefaultTab->KeyChar(theChar);
    }

    return true;
  }

  if (mFocusWidget != nullptr) {
    mFocusWidget->KeyChar(theChar);
  }

  return true;
}

bool WidgetManager::KeyDown(KeyCode theKey) {
  mLastInputUpdateCnt = mUpdateCnt;

  if ((static_cast<int>(theKey) >= 0) && (static_cast<int>(theKey) < 0xFF)) {
    mKeyDown[static_cast<int>(theKey)] = true;
  }

  if (mFocusWidget != nullptr) {
    mFocusWidget->KeyDown(theKey);
  }

  return true;
}

bool WidgetManager::KeyUp(KeyCode theKey) {
  mLastInputUpdateCnt = mUpdateCnt;

  if ((static_cast<int>(theKey) >= 0) && (static_cast<int>(theKey) < 0xFF)) {
    mKeyDown[static_cast<int>(theKey)] = false;
  }

  if ((theKey == KeyCode::KEYCODE_TAB) && mKeyDown[static_cast<int>(KeyCode::KEYCODE_CONTROL)]) {
    return true;
  }

  if (mFocusWidget != nullptr) {
    mFocusWidget->KeyUp(theKey);
  }

  return true;
}
