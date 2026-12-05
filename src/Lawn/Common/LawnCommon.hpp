#pragma once

#include <memory>
#include <string>

#include "Common/ConstEnums.hpp"
#include "SexyAppFramework/Color.hpp"
#include "SexyAppFramework/Common.hpp"
#include "SexyAppFramework/EditWidget.hpp"
#include "SexyAppFramework/Graphics.hpp"
#include "SexyAppFramework/Image.hpp"
#include "SexyAppFramework/KeyCodes.hpp"
#include "SexyAppFramework/Rect.hpp"
#include "SexyAppFramework/Widget.hpp"

class LawnApp;
class Board;
class LawnStoneButton;
class NewLawnButton;

namespace Sexy {
class Dialog;
class Checkbox;
class DialogButton;
class CheckboxListener;
} // namespace Sexy

class LawnEditWidget : public Sexy::EditWidget {
public:
  Sexy::Dialog *mDialog;
  bool mAutoCapFirstLetter = true;

  LawnEditWidget(int theId, Sexy::EditListener *theListener, Sexy::Dialog *theDialog);

  void KeyDown(Sexy::KeyCode theKey) override;
  void KeyChar(SexyChar theChar) override;
};

class LawnScrollbar : public Sexy::Widget {
public:
  LawnApp *mApp;
  float mValue = 0.0f;
  float mMaxValue = 0.0f;
  float mSliderHeightPercent = 1.0f;
  int mScrollbarMode = 0;

  bool mIsDown = false;
  bool mIsOver = false;
  bool mInitiallyOver = false;

  Sexy::Rect mAllowedMouseZone;
  Sexy::Color mThumbColor{63, 64, 86};
  Sexy::Color mBaseColor{152, 149, 188};
  Sexy::Rect mThumbRect{0, 0, 0, 0};
  bool mIsHorizontal = false;
  float mGrabOffsetX = 0.0f;
  float mGrabOffsetY = 0.0f;

  explicit LawnScrollbar(LawnApp *theApp);

  void Update() override;
  void MouseWheel(int theDelta) override;
  void MouseDown(int x, int y, int theClickCount) override;
  void MouseUp(int x, int y, int theClickCount) override;
  void Draw(Sexy::Graphics *g) override;
  void Resize(int theX, int theY, int theWidth, int theHeight) override;
  virtual void DrawScrollThumb(Sexy::Graphics *g);
  bool IsThumbOver();
  bool IsThumbDown();
  float GetValue() const;
  void SetValue(float theValue);
  void SetMaxValue(float theMaxValue);
};

bool ModInRange(int theNumber, int theMod, int theRange = 0);
bool GridInRange(int x1, int y1, int x2, int y2, int theRangeX = 1, int theRangeY = 1);

void TileImageHorizontally(Sexy::Graphics *g, Sexy::Image *theImage, int theX, int theY, int theWidth);
void TileImageVertically(Sexy::Graphics *g, Sexy::Image *theImage, int theX, int theY, int theHeight);

std::unique_ptr<Sexy::Checkbox> MakeNewCheckbox(int theId, Sexy::CheckboxListener *theListener, bool theDefault);
std::unique_ptr<LawnEditWidget> CreateEditWidget(int theId, Sexy::EditListener *theListener, Sexy::Dialog *theDialog);
void DrawEditBox(Sexy::Graphics *g, Sexy::EditWidget const *theWidget);

std::string GetSavedGameName(GameMode theGameMode, unsigned long theProfileId);
int GetCurrentDaysSince2000();
