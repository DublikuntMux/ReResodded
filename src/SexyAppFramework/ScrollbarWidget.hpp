// ScrollbarWidget.h: interface for the ScrollbarWidget class.
//
//////////////////////////////////////////////////////////////////////

#pragma once

#include <memory>

#include "ButtonListenerWidget.hpp"
#include "Graphics.hpp"
#include "Widget.hpp"

namespace Sexy {

class ScrollListener;
class ScrollbuttonWidget;

class ScrollbarWidget : public ButtonListenerWidget {
public:
  static constexpr int UPDATE_MODE_IDLE = 0;
  static constexpr int UPDATE_MODE_PGUP = 1;
  static constexpr int UPDATE_MODE_PGDN = 2;

  std::unique_ptr<ScrollbuttonWidget> mUpButton;
  std::unique_ptr<ScrollbuttonWidget> mDownButton;

  bool mInvisIfNoScroll = false;

  int mId;

  double mValue = 0;
  double mMaxValue = 0;
  double mPageSize = 0;
  bool mHorizontal = false;

  bool mPressedOnThumb = false;
  int mMouseDownThumbPos = 0;
  int mMouseDownX = 0;
  int mMouseDownY = 0;

  int mUpdateMode = 0;
  int mUpdateAcc = 0;
  int mButtonAcc = 0;
  int mLastMouseX = 0;
  int mLastMouseY = 0;
  ScrollListener *mScrollListener;

  ScrollbarWidget(int theId, ScrollListener *theScrollListener);
  ~ScrollbarWidget() override;

  virtual void SetInvisIfNoScroll(bool theInvisIfNoScroll);
  virtual void SetMaxValue(double theNewMaxValue);
  virtual void SetPageSize(double theNewPageSize);
  virtual void SetValue(double theNewValue);
  virtual void SetHorizontal(bool theIsHorizontal);

  virtual void ResizeScrollbar(int theX, int theY, int theWidth, int theHeight);
  virtual bool AtBottom();
  virtual void GoToBottom();
  virtual void DrawThumb(Graphics *g, int theX, int theY, int theWidth, int theHeight);
  virtual int GetTrackSize();
  virtual int GetThumbSize();
  virtual int GetThumbPosition();
  void Draw(Graphics *g) override;
  virtual void ClampValue();
  virtual void SetThumbPosition(int thePosition);
  void ButtonPress(int theId) override;
  void ButtonDepress(int theId) override;
  void ButtonDownTick(int theId) override;
  void Update() override;
  virtual int ThumbCompare(int x, int y);
  void MouseDown(int x, int y, int theClickCount) override {
    Widget::MouseDown(x, y, theClickCount);
  }
  void MouseDown(int x, int y, int theBtnNum, int theClickCount) override;
  void MouseUp(int x, int y) override {
    Widget::MouseUp(x, y);
  }
  void MouseUp(int x, int y, int theBtnNum, int theClickCount) override;
  void MouseDrag(int x, int y) override;
};

} // namespace Sexy
