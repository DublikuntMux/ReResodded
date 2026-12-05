#pragma once

#include <array>
#include <memory>
#include <string>

#include <glm/vec2.hpp>

#include "SexyAppFramework/ButtonListener.hpp"
#include "SexyAppFramework/Color.hpp"
#include "SexyAppFramework/DialogButton.hpp"
#include "SexyAppFramework/Graphics.hpp"
#include "SexyAppFramework/Image.hpp"
#include "SexyAppFramework/Rect.hpp"
#include "SexyAppFramework/Widget.hpp"

class LawnApp;

/// @brief Top edge of the in-level stone "Menu" button, low enough that its frame is not clipped by the screen edge
constexpr int MENU_BUTTON_Y = 0;

class GameButton {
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

  LawnApp *mApp;
  Sexy::Widget *mParentWidget = nullptr;
  int mX;
  int mY;
  int mWidth;
  int mHeight;
  bool mIsOver;
  bool mIsDown;
  bool mDisabled;
  std::array<Sexy::Color, 6> mColors;
  int mId;
  std::string mLabel;
  int mLabelJustify = 0;
  std::unique_ptr<Sexy::Font> mFont;
  Sexy::Image *mButtonImage;
  Sexy::Image *mOverImage;
  Sexy::Image *mDownImage;
  Sexy::Image *mDisabledImage;
  Sexy::Image *mOverOverlayImage;
  Sexy::Rect mNormalRect;
  Sexy::Rect mOverRect;
  Sexy::Rect mDownRect;
  Sexy::Rect mDisabledRect;
  bool mInverted;
  bool mBtnNoDraw;
  bool mFrameNoDraw;
  double mOverAlpha;
  double mOverAlphaSpeed;
  double mOverAlphaFadeInSpeed;
  bool mDrawStoneButton = false;
  int mTextOffsetX;
  int mTextOffsetY;
  int mButtonOffsetX;
  int mButtonOffsetY;

  explicit GameButton(int theId);

  static bool HaveButtonImage(Sexy::Image *theImage, Sexy::Rect &theRect);
  void DrawButtonImage(Sexy::Graphics *g, Sexy::Image *theImage, Sexy::Rect &theRect, int theX, int theY) const;
  void SetFont(Sexy::Font *theFont);
  bool IsButtonDown() const;
  void Draw(Sexy::Graphics *g);
  void SetDisabled(bool theDisabled);
  void Hide();
  bool IsMouseOver() const;
  void Update();
  void Resize(int theX, int theY, int theWidth, int theHeight);
  void SetLabel(const std::string &theLabel);
};

class LawnStoneButton : public Sexy::DialogButton {
public:
  LawnStoneButton(Sexy::Image *theComponentImage, int theId, Sexy::ButtonListener *theListener)
      : Sexy::DialogButton(theComponentImage, theId, theListener) {
  }

  void Draw(Sexy::Graphics *g) override;
  void SetLabel(const std::string &theLabel);
};

class NewLawnButton : public Sexy::DialogButton {
public:
  Sexy::Font *mHiliteFont = nullptr;
  int mTextDownOffsetX = 0;
  int mTextDownOffsetY = 0;
  int mButtonOffsetX = 0;
  int mButtonOffsetY = 0;
  bool mUsePolygonShape = false;
  std::array<glm::vec2, 4> mPolygonShape{};

  NewLawnButton(Sexy::Image *theComponentImage, int theId, Sexy::ButtonListener *theListener);

  void Draw(Sexy::Graphics *g) override;
  bool IsPointVisible(int x, int y) override;
  void SetLabel(const std::string &theLabel);
};

std::unique_ptr<LawnStoneButton> MakeButton(int theId, Sexy::ButtonListener *theListener, const std::string &theText);
std::unique_ptr<NewLawnButton> MakeNewButton(int theId,
                                             Sexy::ButtonListener *theListener,
                                             const std::string &theText,
                                             Sexy::Font *theFont,
                                             Sexy::Image *theImageNormal,
                                             Sexy::Image *theImageOver,
                                             Sexy::Image *theImageDown);
void DrawStoneButton(Sexy::Graphics *g,
                     int x,
                     int y,
                     int theWidth,
                     int theHeight,
                     bool theIsDown,
                     bool theIsHighLighted,
                     const std::string &theLabel);
