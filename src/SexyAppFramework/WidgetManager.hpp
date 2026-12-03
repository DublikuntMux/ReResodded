#pragma once

#include <array>
#include <cstdint>
#include <list>
#include <utility>
#include <vector>

#include "Common.hpp"
#include "Flags.hpp"
#include "KeyCodes.hpp"
#include "Rect.hpp"
#include "WidgetContainer.hpp"

namespace Sexy {

class Widget;
class Image;
class SexyAppBase;
class Graphics;

using WidgetList = std::list<Widget *>;

inline constexpr unsigned int WIDGETFLAGS_UPDATE = 1u;
inline constexpr unsigned int WIDGETFLAGS_MARK_DIRTY = 2u;
inline constexpr unsigned int WIDGETFLAGS_DRAW = 4u;
inline constexpr unsigned int WIDGETFLAGS_CLIP = 8u;
inline constexpr unsigned int WIDGETFLAGS_ALLOW_MOUSE = 16u;
inline constexpr unsigned int WIDGETFLAGS_ALLOW_FOCUS = 32u;

class PreModalInfo {
public:
  Widget *mBaseModalWidget = nullptr;
  Widget *mPrevBaseModalWidget = nullptr;
  Widget *mPrevFocusWidget = nullptr;
  FlagsMod mPrevBelowModalFlagsMod;
};

using PreModalInfoList = std::list<PreModalInfo>;

using DeferredOverlayVector = std::vector<std::pair<Widget *, int>>;

class WidgetManager : public WidgetContainer {
public:
  Widget *mDefaultTab = nullptr;

  Graphics *mCurG = nullptr;
  SexyAppBase *mApp;
  Image *mImage = nullptr;
  Image *mTransientImage = nullptr;
  bool mLastHadTransients = false;
  Widget *mPopupCommandWidget = nullptr;
  DeferredOverlayVector mDeferredOverlayWidgets;
  int mMinDeferredOverlayPriority = 0x7FFFFFFF;

  bool mHasFocus = true;
  Widget *mFocusWidget = nullptr;
  Widget *mLastDownWidget = nullptr;
  Widget *mOverWidget = nullptr;
  Widget *mBaseModalWidget = nullptr;
  FlagsMod mLostFocusFlagsMod;
  FlagsMod mBelowModalFlagsMod;
  FlagsMod mDefaultBelowModalFlagsMod;
  PreModalInfoList mPreModalInfoList;
  Rect mMouseDestRect;
  Rect mMouseSourceRect;
  bool mMouseIn = false;
  int mLastMouseX = 0;
  int mLastMouseY = 0;
  uint32_t mDownButtons = 0;
  uint32_t mActualDownButtons = 0;
  int mLastInputUpdateCnt = 0;

  std::array<bool, 0xFF> mKeyDown{};
  int mLastDownButtonId = 0;

  unsigned int mWidgetFlags = WIDGETFLAGS_UPDATE | WIDGETFLAGS_DRAW | WIDGETFLAGS_CLIP | WIDGETFLAGS_ALLOW_MOUSE | WIDGETFLAGS_ALLOW_FOCUS;

protected:
  unsigned int GetWidgetFlags() const;
  static void MouseEnter(Widget *theWidget);
  static void MouseLeave(Widget *theWidget);

  void SetBaseModal(Widget *theWidget, const FlagsMod &theBelowFlagsMod);

public:
  explicit WidgetManager(SexyAppBase *theApp);
  ~WidgetManager() override;
  WidgetManager(const WidgetManager &) = delete;
  WidgetManager &operator=(const WidgetManager &) = delete;

  void FreeResources();
  void AddBaseModal(Widget *theWidget, const FlagsMod &theBelowFlagsMod);
  void AddBaseModal(Widget *theWidget);
  void RemoveBaseModal(Widget *theWidget);
  void Resize(const Rect &theMouseDestRect, const Rect &theMouseSourceRect);
  void DisableWidget(Widget *theWidget) override;
  Widget *GetAnyWidgetAt(int x, int y, int *theWidgetX, int *theWidgetY);
  Widget *GetWidgetAt(int x, int y, int *theWidgetX, int *theWidgetY);
  void SetFocus(Widget *theWidget) override;
  void GotFocus();
  void LostFocus();
  void InitModalFlags(ModalFlags *theModalFlags);
  void DrawWidgetsTo(Graphics *g);
  void DoMouseUps(Widget *theWidget, uint32_t theDownCode) const;
  void DoMouseUps();
  void DeferOverlay(Widget *theWidget, int thePriority);
  void FlushDeferredOverlayWidgets(int theMaxPriority);

  bool DrawScreen();
  bool UpdateFrame();
  bool UpdateFrameF(float theFrac);
  void SetPopupCommandWidget(Widget *theList);
  void RemovePopupCommandWidget();
  void MousePosition(int x, int y);
  void RehupMouse();
  void RemapMouse(int &theX, int &theY) const;
  bool MouseUp(int x, int y, int theClickCount);
  bool MouseDown(int x, int y, int theClickCount);
  bool MouseMove(int x, int y);
  bool MouseDrag(int x, int y);
  bool MouseExit(int x, int y);
  void MouseWheel(int theDelta);
  bool KeyChar(SexyChar theChar);
  bool KeyDown(KeyCode theKey);
  bool KeyUp(KeyCode theKey);

  bool IsLeftButtonDown() const;
  bool IsMiddleButtonDown() const;
  bool IsRightButtonDown() const;
};

} // namespace Sexy
