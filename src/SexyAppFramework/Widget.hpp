#pragma once

#include <array>
#include <span>
#include <string>
#include <vector>

#include "Color.hpp"
#include "Common.hpp"
#include "EnumUtils.hpp"
#include "Graphics.hpp"
#include "Image.hpp"
#include "Insets.hpp"
#include "KeyCodes.hpp"
#include "Point.hpp"
#include "Rect.hpp"
#include "WidgetContainer.hpp"

namespace Sexy {

class WidgetManager;

using ColorVector = std::vector<Color>;

enum class LayoutFlags : unsigned int;

class Widget : public WidgetContainer {
public:
  bool mVisible = true;
  bool mMouseVisible = true;
  bool mDisabled = false;
  bool mHasFocus = false;
  bool mIsDown = false;
  bool mIsOver = false;
  bool mHasTransparencies = false;
  ColorVector mColors;
  Insets mMouseInsets;
  bool mDoFinger = false;
  bool mWantsFocus = false;

  Widget *mTabPrev = nullptr;
  Widget *mTabNext = nullptr;

  static bool gWriteColoredString; // controls whether ^color^ works in calls to WriteString

  void WidgetRemovedHelper();

  Widget();

  virtual void OrderInManagerChanged();
  virtual void SetVisible(bool theIsVisible);

  virtual void SetColors(std::span<const std::array<int, 3>> theColors);
  virtual void SetColors(std::span<const std::array<int, 4>> theColors);
  virtual void SetColor(int theIdx, const Color &theColor);
  virtual const Color &GetColor(int theIdx);
  virtual Color GetColor(int theIdx, const Color &theDefaultColor);

  virtual void SetDisabled(bool theIsDisabled);
  virtual void ShowFinger(bool on);

  virtual void Resize(int theX, int theY, int theWidth, int theHeight);
  virtual void Resize(const Rect &theRect);
  virtual void Move(int theNewX, int theNewY);
  virtual bool WantsFocus();
  void Draw(Graphics *g) override; // Already translated
  virtual void DrawOverlay(Graphics *g);
  virtual void DrawOverlay(Graphics *g, int thePriority);
  void Update() override;
  void UpdateF(float theFrac) override;
  virtual void GotFocus();
  virtual void LostFocus();
  virtual void KeyChar(SexyChar theChar);
  virtual void KeyDown(KeyCode theKey);
  virtual void KeyUp(KeyCode theKey);
  virtual void MouseEnter();
  virtual void MouseLeave();
  virtual void MouseMove(int x, int y);
  virtual void MouseDown(int x, int y, int theClickCount);
  virtual void MouseDown(int x, int y, int theBtnNum, int theClickCount);
  virtual void MouseUp(int x, int y);
  virtual void MouseUp(int x, int y, int theLastDownButtonId);
  virtual void MouseUp(int x, int y, int theBtnNum, int theClickCount);
  virtual void MouseDrag(int x, int y);
  virtual void MouseWheel(int theDelta);
  virtual bool IsPointVisible(int x, int y);

  //////// Helper functions

  virtual Rect WriteCenteredLine(Graphics *g, int theOffset, const std::string &theLine);
  virtual Rect WriteCenteredLine(Graphics *g,
                                 int theOffset,
                                 const std::string &theLine,
                                 Color theColor1,
                                 Color theColor2,
                                 const Point &theShadowOffset);

  virtual int WriteString(Graphics *g,
                          const std::string &theString,
                          int theX,
                          int theY,
                          int theWidth,
                          int theJustification,
                          bool theDrawString,
                          int theOffset,
                          int theLength);
  virtual int WriteWordWrapped(
      Graphics *g, const Rect &theRect, const std::string &theLine, int theLineSpacing, int theJustification);
  virtual int GetWordWrappedHeight(Graphics *g, int theWidth, const std::string &theLine, int theLineSpacing);
  virtual int GetNumDigits(int theNumber);
  virtual void WriteNumberFromStrip(
      Graphics *g, int theNumber, int theX, int theY, Image *theNumberStrip, int theSpacing);
  virtual bool Contains(int theX, int theY);
  virtual Rect GetInsetRect();
  void DeferOverlay(int thePriority = 0);

  //////// Layout functions
  int Left() {
    return mX;
  }
  int Top() {
    return mY;
  }
  int Right() {
    return mX + mWidth;
  }
  int Bottom() {
    return mY + mHeight;
  }
  int Width() {
    return mWidth;
  }
  int Height() {
    return mHeight;
  }

  void Layout(LayoutFlags theLayoutFlags,
              Widget *theRelativeWidget,
              int theLeftPad = 0,
              int theTopPad = 0,
              int theWidthPad = 0,
              int theHeightPad = 0);
};

/////// Layout flags used in Widget::Layout method
enum class
#ifdef __clang__
    [[clang::flag_enum]]
#endif
    LayoutFlags : unsigned int {
      LAY_SAME_WIDTH = 0x0001,
      LAY_SAME_HEIGHT = 0x0002,

      LAY_SET_LEFT = 0x0010,
      LAY_SET_TOP = 0x0020,
      LAY_SET_WIDTH = 0x0040,
      LAY_SET_HEIGHT = 0x0080,

      LAY_ABOVE = 0x0100,
      LAY_BELOW = 0x0200,
      LAY_RIGHT = 0x0400,
      LAY_LEFT = 0x0800,

      LAY_SAME_LEFT = 0x1000,
      LAY_SAME_RIGHT = 0x2000,
      LAY_SAME_TOP = 0x4000,
      LAY_SAME_BOTTOM = 0x8000,

      LAY_GROW_TO_RIGHT = 0x10000,
      LAY_GROW_TO_LEFT = 0x20000,
      LAY_GROW_TO_TOP = 0x40000,
      LAY_GROW_TO_BOTTOM = 0x80000,

      LAY_H_CENTER = 0x100000,
      LAY_V_CENTER = 0x200000,
      LAY_MAX = 0x400000,

      LAY_SAME_SIZE = LAY_SAME_WIDTH | LAY_SAME_HEIGHT,
      LAY_SAME_CORNER = LAY_SAME_LEFT | LAY_SAME_TOP,
      LAY_SET_POS = LAY_SET_LEFT | LAY_SET_TOP,
      LAY_SET_SIZE = LAY_SET_WIDTH | LAY_SET_HEIGHT,
    };

template <>
inline constexpr bool ENABLE_BITMASK_OPERATORS<LayoutFlags> = true;

} // namespace Sexy
