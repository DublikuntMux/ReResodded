#pragma once

#include <memory>
#include <string>

#include "Graphics.hpp"
#include "Rect.hpp"
#include "Widget.hpp"

namespace Sexy {

class Image;
class ButtonListener;

class ButtonWidget : public Widget {
public:
  static constexpr int BUTTON_LABEL_LEFT = -1;
  static constexpr int BUTTON_LABEL_CENTER = 0;
  static constexpr int BUTTON_LABEL_RIGHT = 1;
  static constexpr int COLOR_LABEL = 0;
  static constexpr int COLOR_LABEL_HILITE = 1;
  static constexpr int COLOR_DARK_OUTLINE = 2;
  static constexpr int COLOR_LIGHT_OUTLINE = 3;
  static constexpr int COLOR_MEDIUM_OUTLINE = 4;
  static constexpr int COLOR_BKG = 5;
  static constexpr int NUM_COLORS = 6;

  int mId;
  std::string mLabel;
  int mLabelJustify = BUTTON_LABEL_CENTER;
  std::unique_ptr<Font> mFont;
  Image *mButtonImage = nullptr;
  Image *mOverImage = nullptr;
  Image *mDownImage = nullptr;
  Image *mDisabledImage = nullptr;
  Rect mNormalRect;
  Rect mOverRect;
  Rect mDownRect;
  Rect mDisabledRect;

  bool mInverted = false;
  bool mBtnNoDraw = false;
  bool mFrameNoDraw = false;
  ButtonListener *mButtonListener;

  double mOverAlpha = 0;
  double mOverAlphaSpeed = 0;
  double mOverAlphaFadeInSpeed = 0;

  static bool HaveButtonImage(Image *theImage, const Rect &theRect);
  virtual void DrawButtonImage(Graphics *g, Image *theImage, const Rect &theRect, int x, int y);

  ButtonWidget(int theId, ButtonListener *theButtonListener);
  ~ButtonWidget() override;

  virtual void SetFont(Font *theFont);
  virtual bool IsButtonDown();
  void Draw(Graphics *g) override;
  void SetDisabled(bool theIsDisabled) override;
  void MouseEnter() override;
  void MouseLeave() override;
  void MouseMove(int theX, int theY) override;
  void MouseDown(int theX, int theY, int theClickCount) override {
    Widget::MouseDown(theX, theY, theClickCount);
  }
  void MouseDown(int theX, int theY, int theBtnNum, int theClickCount) override;
  void MouseUp(int theX, int theY) override {
    Widget::MouseUp(theX, theY);
  }
  void MouseUp(int theX, int theY, int theClickCount) override {
    Widget::MouseUp(theX, theY, theClickCount);
  }
  void MouseUp(int theX, int theY, int theBtnNum, int theClickCount) override;
  void Update() override;
};

} // namespace Sexy
