#include "Common/LawnCommon.hpp"

#include <algorithm>
#include <array>
#include <cctype>
#include <cstdlib>
#include <ctime>
#include <format>
#include <memory>
#include <string>

#include "Common/ConstEnums.hpp"
#include "Common/Resources.hpp"
#include "Gameplay/Board.hpp"
#include "LawnApp.hpp"
#include "SexyAppFramework/Checkbox.hpp"
#include "SexyAppFramework/Color.hpp"
#include "SexyAppFramework/Common.hpp"
#include "SexyAppFramework/Dialog.hpp"
#include "SexyAppFramework/EditWidget.hpp"
#include "SexyAppFramework/Font.hpp"
#include "SexyAppFramework/KeyCodes.hpp"
#include "SexyAppFramework/Point.hpp"
#include "SexyAppFramework/Rect.hpp"
#include "SexyAppFramework/WidgetManager.hpp"
#include "TodLib/TodCommon.hpp"

using namespace Sexy;

constexpr auto LAWN_EDIT_WIDGET_COLORS = std::to_array<std::array<int, 4>>({
    {0, 0, 0, 0},
    {0, 0, 0, 0},
    {240, 240, 255, 255},
    {255, 255, 255, 255},
    {0, 0, 0, 255},
});

bool ModInRange(int theNumber, int theMod, int theRange) {
  if (theMod == 0) {
    return false;
  }

  theRange = abs(theRange);
  for (int i = theNumber - theRange; i <= theNumber + theRange; i++) {
    if (i % theMod == 0) {
      return true;
    }
  }
  return false;
}

bool GridInRange(int x1, int y1, int x2, int y2, int theRangeX, int theRangeY) {
  return x1 >= x2 - theRangeX && x1 <= x2 + theRangeX && y1 >= y2 - theRangeY && y1 <= y2 + theRangeY;
}

void TileImageHorizontally(Graphics *g, Image *theImage, int theX, int theY, int theWidth) {
  while (theWidth > 0) {
    int const aImageWidth = std::min(theWidth, theImage->GetWidth());
    g->DrawImage(theImage, theX, theY, Rect(0, 0, aImageWidth, theImage->GetHeight()));
    theX += aImageWidth;
    theWidth -= aImageWidth;
  }
}

void TileImageVertically(Graphics *g, Image *theImage, int theX, int theY, int theHeight) {
  while (theHeight > 0) {
    int const aImageHeight = std::min(theHeight, theImage->GetHeight());
    g->DrawImage(theImage, theX, theY, Rect(0, 0, theImage->GetWidth(), aImageHeight));
    theY += aImageHeight;
    theHeight -= aImageHeight;
  }
}

LawnEditWidget::LawnEditWidget(int theId, EditListener *theListener, Dialog *theDialog) : EditWidget(theId, theListener), mDialog(theDialog) {
}

void LawnEditWidget::KeyDown(KeyCode theKey) {
  EditWidget::KeyDown(theKey);
  if (theKey == KeyCode::KEYCODE_ESCAPE) {
    mDialog->KeyDown(KeyCode::KEYCODE_ESCAPE);
  }
}

void LawnEditWidget::KeyChar(SexyChar theChar) {
  if (mAutoCapFirstLetter && (isalpha(static_cast<unsigned char>(theChar)) != 0)) {
    theChar = static_cast<SexyChar>(toupper(static_cast<unsigned char>(theChar)));
    mAutoCapFirstLetter = false;
  }

  EditWidget::KeyChar(theChar);
}

std::unique_ptr<LawnEditWidget> CreateEditWidget(int theId, EditListener *theListener, Dialog *theDialog) {
  auto aEditWidget = std::make_unique<LawnEditWidget>(theId, theListener, theDialog);
  aEditWidget->SetFont(Sexy::FONT_BRIANNETOD16, nullptr);
  aEditWidget->SetColors(LAWN_EDIT_WIDGET_COLORS);
  aEditWidget->mBlinkDelay = 14;

  return aEditWidget;
}

void DrawEditBox(Graphics *g, EditWidget const *theWidget) {
  Rect const aDest(theWidget->mX - 8, theWidget->mY - 4, theWidget->mWidth + 16, theWidget->mHeight + 8);
  g->DrawImageBox(aDest, IMAGE_EDITBOX);
}

std::unique_ptr<Checkbox> MakeNewCheckbox(int theId, CheckboxListener *theListener, bool theDefault) {
  auto aCheckbox =
      std::make_unique<Checkbox>(Sexy::IMAGE_OPTIONS_CHECKBOX0, Sexy::IMAGE_OPTIONS_CHECKBOX1, theId, theListener);
  aCheckbox->mChecked = theDefault;
  aCheckbox->mHasAlpha = true;
  aCheckbox->mHasTransparencies = true;

  return aCheckbox;
}

std::string GetSavedGameName(GameMode theGameMode, unsigned long theProfileId) {
  return GetAppDataFolder() + std::format("savefiles/{}/game{}", theProfileId, static_cast<int>(theGameMode));
}

int GetCurrentDaysSince2000() {
  time_t const aNow = std::time(nullptr);
  tm const aNowTM = *std::localtime(&aNow);

  int const dy = aNowTM.tm_year - 100;
  return dy * 365 + (dy - 1) / 400 - (dy - 1) / 100 + (dy - 1) / 4 + aNowTM.tm_yday + 1;
}

LawnScrollbar::LawnScrollbar(LawnApp *theApp) : mApp(theApp) {
  mAllowedMouseZone = Rect(0, 0, mApp->mWidth, mApp->mHeight);
}

void LawnScrollbar::Update() {
  if (mDisabled) {
    return;
  }

  int aMouseX = mApp->mWidgetManager->mLastMouseX;
  int aMouseY = mApp->mWidgetManager->mLastMouseY;
  if (mParent) {
    Point const anAbsPos = mParent->GetAbsPos();
    aMouseX -= anAbsPos.mX;
    aMouseY -= anAbsPos.mY;
  }
  aMouseX -= mX;
  aMouseY -= mY;
  mIsOver = mThumbRect.Contains(aMouseX, aMouseY);
  mIsDown = (mApp->mWidgetManager->mDownButtons & 5U) != 0;

  if (IsThumbDown()) {
    if (mIsHorizontal) {
      int const aThumbWidth = static_cast<int>(mSliderHeightPercent * mWidth);
      int const aTrackRange = mWidth - aThumbWidth;
      if (mInitiallyOver && aTrackRange > 0) {
        mValue = std::clamp((aMouseX - mGrabOffsetX) / static_cast<float>(aTrackRange) * mMaxValue, 0.0f, mMaxValue);
      }
      float const aNormalized = (mMaxValue > 0.0f) ? mValue / mMaxValue : 0.0f;
      mThumbRect = Rect(static_cast<int>(aNormalized * aTrackRange), 0, aThumbWidth, mHeight);
    } else {
      int const aThumbHeight = static_cast<int>(mSliderHeightPercent * mHeight);
      int const aTrackRange = mHeight - aThumbHeight;
      if (mInitiallyOver && aTrackRange > 0) {
        mValue = std::clamp((aMouseY - mGrabOffsetY) / static_cast<float>(aTrackRange) * mMaxValue, 0.0f, mMaxValue);
      }
      float const aNormalized = (mMaxValue > 0.0f) ? mValue / mMaxValue : 0.0f;
      mThumbRect = Rect(0, static_cast<int>(aNormalized * aTrackRange), mWidth, aThumbHeight);
    }
  }
}

bool LawnScrollbar::IsThumbOver() {
  return !mDisabled && mIsOver;
}
bool LawnScrollbar::IsThumbDown() {
  return !mDisabled && mIsDown;
}

void LawnScrollbar::MouseDown(int x, int y, int theClickCount) {
  Widget::MouseDown(x, y, theClickCount);
  if (mThumbRect.Contains(x, y)) {
    mInitiallyOver = true;
    mGrabOffsetX = x - mThumbRect.mX;
    mGrabOffsetY = y - mThumbRect.mY;
  } else if (Rect(0, 0, mWidth, mHeight).Contains(x, y)) {
    mInitiallyOver = true;
    mGrabOffsetX = mThumbRect.mWidth / 2.0f;
    mGrabOffsetY = mThumbRect.mHeight / 2.0f;
  }
}

void LawnScrollbar::MouseUp(int x, int y, int theClickCount) {
  Widget::MouseUp(x, y, theClickCount);
  mInitiallyOver = false;
}

void LawnScrollbar::MouseWheel(int theDelta) {
  Widget::MouseWheel(theDelta);

  if (!mAllowedMouseZone.Contains(mApp->mWidgetManager->mLastMouseX, mApp->mWidgetManager->mLastMouseY) || mDisabled) {
    return;
  }

  float const aStep = mMaxValue * 0.1f;
  mValue = std::clamp(mValue - theDelta * aStep, 0.0f, mMaxValue);
  float const aNormalized = (mMaxValue > 0.0f) ? mValue / mMaxValue : 0.0f;
  if (mIsHorizontal) {
    int const aThumbWidth = static_cast<int>(mSliderHeightPercent * mWidth);
    mThumbRect = Rect(static_cast<int>(aNormalized * (mWidth - aThumbWidth)), 0, aThumbWidth, mHeight);
  } else {
    int const aThumbHeight = static_cast<int>(mSliderHeightPercent * mHeight);
    mThumbRect = Rect(0, static_cast<int>(aNormalized * (mHeight - aThumbHeight)), mWidth, aThumbHeight);
  }
}

void LawnScrollbar::SetValue(float theValue) {
  mValue = std::clamp(theValue, 0.0f, std::max(0.0f, mMaxValue));
  float const aNormalized = (mMaxValue > 0.0f) ? mValue / mMaxValue : 0.0f;
  if (mIsHorizontal) {
    int const aThumbWidth = static_cast<int>(mSliderHeightPercent * mWidth);
    mThumbRect = Rect(static_cast<int>(aNormalized * (mWidth - aThumbWidth)), 0, aThumbWidth, mHeight);
  } else {
    int const aThumbHeight = static_cast<int>(mSliderHeightPercent * mHeight);
    mThumbRect = Rect(0, static_cast<int>(aNormalized * (mHeight - aThumbHeight)), mWidth, aThumbHeight);
  }
}

void LawnScrollbar::SetMaxValue(float theMaxValue) {
  mMaxValue = theMaxValue;
  if (mValue > mMaxValue) {
    mValue = std::max(0.0f, mMaxValue);
  }
  float const aNormalized = (mMaxValue > 0.0f) ? mValue / mMaxValue : 0.0f;
  if (mIsHorizontal) {
    int const aThumbWidth = static_cast<int>(mSliderHeightPercent * mWidth);
    mThumbRect = Rect(static_cast<int>(aNormalized * (mWidth - aThumbWidth)), 0, aThumbWidth, mHeight);
  } else {
    int const aThumbHeight = static_cast<int>(mSliderHeightPercent * mHeight);
    mThumbRect = Rect(0, static_cast<int>(aNormalized * (mHeight - aThumbHeight)), mWidth, aThumbHeight);
  }
}

float LawnScrollbar::GetValue() const {
  return mValue;
}

namespace {
Color DeriveLawnSliderColor(Color theColor, int r, int g, int b) {
  return {std::clamp(theColor.mRed + r, 0, 255), std::clamp(theColor.mGreen + g, 0, 255),
          std::clamp(theColor.mBlue + b, 0, 255)};
}
} // namespace

void LawnScrollbar::Resize(int theX, int theY, int theWidth, int theHeight) {
  Widget::Resize(theX, theY, theWidth, theHeight);
  float const aNormalized = (mMaxValue > 0.0f) ? mValue / mMaxValue : 0.0f;
  if (mIsHorizontal) {
    int const aThumbWidth = static_cast<int>(mSliderHeightPercent * mWidth);
    mThumbRect = Rect(static_cast<int>(aNormalized * (mWidth - aThumbWidth)), 0, aThumbWidth, mHeight);
  } else {
    int const aThumbHeight = static_cast<int>(mSliderHeightPercent * mHeight);
    mThumbRect = Rect(0, static_cast<int>(aNormalized * (mHeight - aThumbHeight)), mWidth, aThumbHeight);
  }
}

void LawnScrollbar::DrawScrollThumb(Graphics *g) {
  g->PushState();

  g->Translate(mIsHorizontal ? mThumbRect.mX : 0, !mIsHorizontal ? mThumbRect.mY : 0);

  const int aWidth = mIsHorizontal ? mThumbRect.mWidth : mWidth;

  const int aHeight = !mIsHorizontal ? mThumbRect.mHeight : mHeight;

  // Base
  g->SetColor(mThumbColor);
  g->FillRect(0, 0, aWidth, aHeight);

  g->SetColor(DeriveLawnSliderColor(mThumbColor, 17, 17, 22));
  if (mIsHorizontal) {
    g->FillRect(1, 1, 1, aHeight - 2);
    g->FillRect(1, 1, aWidth - 2, 1);
  } else {
    g->FillRect(1, 1, 6, 1);
    g->FillRect(1, 1, 1, aHeight - 2);
  }

  g->SetColor(DeriveLawnSliderColor(mThumbColor, 21, 22, 27));
  g->FillRect(1, 1, 1, 1);

  // Outer border
  g->SetColor(DeriveLawnSliderColor(mThumbColor, -33, -36, -52));
  g->FillRect(aWidth - 1, 0, 1, aHeight);
  g->FillRect(0, aHeight - 1, aWidth, 1);

  // Inner border
  g->FillRect(aWidth - 2, 1, 1, aHeight - 2);
  g->FillRect(2, aHeight - 2, aWidth - 2, 1);

  g->SetColor(DeriveLawnSliderColor(mThumbColor, -41, -45, -65));
  g->FillRect(aWidth - 1, aHeight - 1, 1, 1);

  g->PopState();
}

void LawnScrollbar::Draw(Graphics *g) {
  if (!mVisible) {
    return;
  }
  g->PushState();

  g->SetColor(mBaseColor);
  g->FillRect(0, 0, mWidth, mHeight);

  DrawScrollThumb(g);

  g->PopState();
}
