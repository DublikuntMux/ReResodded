#include "Widget/GameButton.hpp"

#include <algorithm>
#include <array>
#include <memory>
#include <string>

#include "Common/Resources.hpp"
#include "LawnApp.hpp"
#include "SexyAppFramework/ButtonListener.hpp"
#include "SexyAppFramework/Color.hpp"
#include "SexyAppFramework/DialogButton.hpp"
#include "SexyAppFramework/Font.hpp"
#include "SexyAppFramework/Graphics.hpp"
#include "SexyAppFramework/Point.hpp"
#include "SexyAppFramework/Rect.hpp"
#include "SexyAppFramework/SexyAppBase.hpp"
#include "SexyAppFramework/SysFont.hpp"
#include "SexyAppFramework/WidgetManager.hpp"
#include "TodLib/TodCommon.hpp"
#include "TodLib/TodStringFile.hpp"

using namespace Sexy;

namespace {
constexpr std::array<Color, 6> GAME_BUTTON_COLORS = {
    Color(0, 0, 0),
    Color(0, 0, 0),
    Color(0, 0, 0),
    Color(255, 255, 255),
    Color(132, 132, 132),
    Color(212, 212, 212),
};

} // namespace

void DrawStoneButton(
    Graphics *g, int x, int y, int theWidth, int theHeight, bool theIsDown, bool theIsHighLighted, const std::string &theLabel) {
  Image *aLeftImage = Sexy::IMAGE_BUTTON_LEFT;
  Image *aMiddleImage = Sexy::IMAGE_BUTTON_MIDDLE;
  Image *aRightImage = Sexy::IMAGE_BUTTON_RIGHT;
  int aFontX = x;
  int aFontY = y;
  int aImageX = x;
  if (theIsDown) {
    aLeftImage = Sexy::IMAGE_BUTTON_DOWN_LEFT;
    aMiddleImage = Sexy::IMAGE_BUTTON_DOWN_MIDDLE;
    aRightImage = Sexy::IMAGE_BUTTON_DOWN_RIGHT;
    aFontX++;
    aFontY++;
    aImageX++;
  }

  g->DrawImage(aLeftImage, aImageX, y);
  aImageX += aLeftImage->mWidth;
  int const aRightImageDstX = x + theWidth - aRightImage->mWidth;
  while (aImageX < aRightImageDstX && aMiddleImage->mWidth > 0) {
    int const aMiddleWidth = std::min(aRightImageDstX - aImageX, aMiddleImage->mWidth);
    g->DrawImage(aMiddleImage, aImageX, y, {0, 0, aMiddleWidth, aMiddleImage->mHeight});
    aImageX += aMiddleWidth;
  }
  g->DrawImage(aRightImage, aRightImageDstX, y);

  auto *aFont = theIsHighLighted ? Sexy::FONT_DWARVENTODCRAFT18BRIGHTGREENINSET : Sexy::FONT_DWARVENTODCRAFT18GREENINSET;

  g->SetFont(aFont);
  aFontX += (theWidth - aFont->StringWidth(theLabel)) / 2 + 1;
  int const aAscent = aFont->GetAscent();
  aFontY += (theHeight - aAscent / 6 - 1 + aAscent) / 2 - 4;
  g->SetColor(Color::WHITE);
  g->DrawString(theLabel, aFontX, aFontY);
}

GameButton::GameButton(int theId) : mApp(static_cast<LawnApp *>(gSexyAppBase)), mId(theId) {
  mNormalRect = mOverRect = mDownRect = mDisabledRect = Rect();
  mOverAlpha = mOverAlphaSpeed = mOverAlphaFadeInSpeed = 0;
  mButtonImage = mOverImage = mDownImage = mDisabledImage = mOverOverlayImage = nullptr;
  mInverted = mBtnNoDraw = mFrameNoDraw = false;
  mIsOver = mIsDown = mDisabled = false;
  mX = mY = mWidth = mHeight = 0;
  mTextOffsetX = mTextOffsetY = mButtonOffsetX = mButtonOffsetY = 0;
  for (int i = 0; i < 6; i++) {
    mColors[i] = GAME_BUTTON_COLORS[i];
  }
}

bool GameButton::HaveButtonImage(Image *theImage, Rect &theRect) {
  return theImage != nullptr || theRect.mWidth != 0;
}

void GameButton::DrawButtonImage(Graphics *g, Image *theImage, Rect &theRect, int theX, int theY) const {
  int const aPosX = theX + mButtonOffsetX;
  int const aPosY = theY + mButtonOffsetY;
  if (theRect.mWidth != 0) {
    g->DrawImage(mButtonImage, aPosX, aPosY, theRect);
  } else {
    g->DrawImage(theImage, aPosX, aPosY);
  }
}

void GameButton::SetDisabled(bool theDisabled) {
  mDisabled = theDisabled;
}

void GameButton::Hide() {
  mBtnNoDraw = true;
  mDisabled = true;
}

void GameButton::SetFont(Font *theFont) {
  mFont.reset();

  mFont = theFont->Duplicate();
}

bool GameButton::IsButtonDown() const {
  return mIsDown && mIsOver && !mDisabled && !mBtnNoDraw;
}

void GameButton::Draw(Graphics *g) {
  if (mBtnNoDraw) {
    return;
  }

  bool const aIsDown = IsButtonDown() ^ mInverted;
  bool const aIsHighLighted = IsMouseOver();
  if (mDrawStoneButton) {
    DrawStoneButton(g, mX, mY, mWidth, mHeight, aIsDown, aIsHighLighted, mLabel);
    return;
  }

  g->mTransX += mX;
  g->mTransY += mY;
  if (!mFont && !mLabel.empty()) {
    mFont = std::make_unique<SysFont>(mApp, "Arial Unicode MS", 10);
  }

  int aFontX = mTextOffsetX;
  int aFontY = mTextOffsetY;
  if (mFont) {
    if (mLabelJustify == GameButton::BUTTON_LABEL_CENTER) {
      aFontX += (mWidth - mFont->StringWidth(mLabel)) / 2;
    } else if (mLabelJustify == GameButton::BUTTON_LABEL_RIGHT) {
      aFontX += mWidth - mFont->StringWidth(mLabel);
    }

    aFontY += (mHeight - mFont->GetAscent() / 6 + mFont->GetAscent() - 1) / 2;
  }
  g->SetFont(mFont.get());

  if (!aIsDown) {
    if (mDisabled && HaveButtonImage(mDisabledImage, mDisabledRect)) {
      DrawButtonImage(g, mDisabledImage, mDisabledRect, 0, 0);
    } else if (mOverAlpha > 0.0f && HaveButtonImage(mOverImage, mOverRect)) {
      if (HaveButtonImage(mButtonImage, mNormalRect) && mOverAlpha < 1.0f) {
        DrawButtonImage(g, mButtonImage, mNormalRect, 0, 0);
      }

      g->SetColorizeImages(true);
      g->SetColor(Color(255, 255, 255, static_cast<int>(mOverAlpha * 255)));
      DrawButtonImage(g, mOverImage, mOverRect, 0, 0);
      g->SetColorizeImages(false);
    } else if (aIsHighLighted && HaveButtonImage(mOverImage, mOverRect)) {
      DrawButtonImage(g, mOverImage, mOverRect, 0, 0);
    } else if (HaveButtonImage(mButtonImage, mNormalRect)) {
      DrawButtonImage(g, mButtonImage, mNormalRect, 0, 0);
    }

    g->SetColor(mColors[aIsHighLighted ? GameButton::COLOR_LABEL_HILITE : GameButton::COLOR_LABEL]);
    g->DrawString(mLabel, aFontX, aFontY);

    if (aIsHighLighted && mOverOverlayImage) {
      g->SetDrawMode(Graphics::DRAWMODE_ADDITIVE);
      DrawButtonImage(g, mOverOverlayImage, mNormalRect, 0, 0);
      g->SetDrawMode(Graphics::DRAWMODE_NORMAL);
    }
  } else {
    if (HaveButtonImage(mDownImage, mDownRect)) {
      DrawButtonImage(g, mDownImage, mDownRect, 0, 0);
    } else if (HaveButtonImage(mOverImage, mOverRect)) {
      DrawButtonImage(g, mOverImage, mOverRect, 1, 1);
    } else {
      DrawButtonImage(g, mButtonImage, mNormalRect, 1, 1);
    }

    g->SetColor(mColors[GameButton::COLOR_LABEL_HILITE]);
    g->DrawString(mLabel, aFontX + 1, aFontY + 1);

    if (aIsHighLighted && mOverOverlayImage) {
      g->SetDrawMode(Graphics::DRAWMODE_ADDITIVE);
      DrawButtonImage(g, mOverOverlayImage, mNormalRect, 0, 0);
      g->SetDrawMode(Graphics::DRAWMODE_NORMAL);
    }
  }

  g->Translate(-mX, -mY);
}

void GameButton::Resize(int theX, int theY, int theWidth, int theHeight) {
  mX = theX;
  mY = theY;
  mWidth = theWidth;
  mHeight = theHeight;
}

bool GameButton::IsMouseOver() const {
  return mIsOver && !mDisabled && !mBtnNoDraw;
}

void GameButton::Update() {
  WidgetManager const *aManager = mApp->mWidgetManager.get();
  int aMouseX = aManager->mLastMouseX;
  int aMouseY = aManager->mLastMouseY;
  if (mParentWidget) {
    Point const anAbsPos = mParentWidget->GetAbsPos();
    aMouseX -= anAbsPos.mX;
    aMouseY -= anAbsPos.mY;
  }

  if ((aManager->mFocusWidget && aManager->mFocusWidget == mParentWidget) || mApp->GetDialogCount() <= 0) {
    mIsOver = Rect(mX, mY, mWidth, mHeight).Contains(aMouseX, aMouseY);
    mIsDown = (aManager->mDownButtons & 5u) != 0;
  } else {
    mIsOver = false;
    mIsDown = false;
  }

  if (!mIsDown && !mIsOver && mOverAlpha > 0) {
    if (mOverAlphaSpeed < 0) {
      mOverAlpha = 0;
      return;
    }
    mOverAlpha -= mOverAlphaSpeed;
    mOverAlpha = std::max<double>(mOverAlpha, 0);
  } else if (mIsOver && mOverAlphaFadeInSpeed > 0 && mOverAlpha < 1) {
    if (mOverAlphaFadeInSpeed > 0) {
      mOverAlpha += mOverAlphaFadeInSpeed;
      mOverAlpha = std::min<double>(mOverAlpha, 1);
    } else {
      mOverAlpha = 1;
    }
  }
}

void GameButton::SetLabel(const std::string &theLabel) {
  mLabel = TodStringTranslate(theLabel);
}

void NewLawnButton::SetLabel(const std::string &theLabel) {
  mLabel = TodStringTranslate(theLabel);
}

void LawnStoneButton::SetLabel(const std::string &theLabel) {
  mLabel = TodStringTranslate(theLabel);
}

void LawnStoneButton::Draw(Graphics *g) {
  if (mBtnNoDraw) {
    return;
  }

  bool const aIsDown = (mIsDown && mIsOver && !mDisabled) ^ mInverted;
  DrawStoneButton(g, 0, 0, mWidth, mHeight, aIsDown, mIsOver, mLabel);
}

std::unique_ptr<LawnStoneButton> MakeButton(int theId, ButtonListener *theListener, const std::string &theText) {
  auto aButton = std::make_unique<LawnStoneButton>(nullptr, theId, theListener);
  aButton->SetLabel(theText);

  aButton->mTranslateX = 1;
  aButton->mTranslateY = 1;
  aButton->mHasAlpha = true;
  aButton->mHasTransparencies = true;
  aButton->mHeight = 33;
  return aButton;
}

NewLawnButton::NewLawnButton(Image *theComponentImage, int theId, ButtonListener *theListener)
    : DialogButton(theComponentImage, theId, theListener) {
  SetColor(ButtonWidget::COLOR_BKG, Color::WHITE);
}

void NewLawnButton::Draw(Graphics *g) {
  if (mBtnNoDraw) {
    return;
  }

  bool const aIsDown = (mIsDown && mIsOver && !mDisabled) ^ mInverted;
  int aFontX = mTextOffsetX + mTranslateX;
  int aFontY = mTextOffsetY + mTranslateY;
  if (mFont) {
    if (mLabelJustify == ButtonWidget::BUTTON_LABEL_CENTER) {
      aFontX += (mWidth - mFont->StringWidth(mLabel)) / 2;
    } else if (mLabelJustify == ButtonWidget::BUTTON_LABEL_RIGHT) {
      aFontX += mWidth - mFont->StringWidth(mLabel);
    }

    aFontY += (mHeight - mFont->GetAscent() / 6 + mFont->GetAscent() - 1) / 2;
  }

  g->SetColorizeImages(true);
  if (!aIsDown) {
    g->SetColor(mColors[ButtonWidget::COLOR_BKG]);
    if (mDisabled && HaveButtonImage(mDisabledImage, mDisabledRect)) {
      DrawButtonImage(g, mDisabledImage, mDisabledRect, mButtonOffsetX, mButtonOffsetY);
    } else if (mOverAlpha > 0.0f && HaveButtonImage(mOverImage, mOverRect)) {
      if (HaveButtonImage(mButtonImage, mNormalRect) && mOverAlpha < 1.0f) {
        DrawButtonImage(g, mButtonImage, mNormalRect, mButtonOffsetX, mButtonOffsetY);
      }

      g->mColor.mAlpha = static_cast<int>(mOverAlpha * 255);
      DrawButtonImage(g, mOverImage, mOverRect, mButtonOffsetX, mButtonOffsetY);
    } else if ((mIsOver || mIsDown) && HaveButtonImage(mOverImage, mOverRect)) {
      DrawButtonImage(g, mOverImage, mOverRect, mButtonOffsetX, mButtonOffsetY);
    } else if (HaveButtonImage(mButtonImage, mNormalRect)) {
      DrawButtonImage(g, mButtonImage, mNormalRect, mButtonOffsetX, mButtonOffsetY);
    }

    g->SetColorizeImages(false);
    if (mIsOver) {
      g->SetFont(mHiliteFont ? mHiliteFont : mFont.get());
      g->SetColor(mColors[ButtonWidget::COLOR_LABEL_HILITE]);
    } else {
      g->SetFont(mFont.get());
      g->SetColor(mColors[ButtonWidget::COLOR_LABEL]);
    }
    g->DrawString(mLabel, aFontX, aFontY);
  } else {
    g->SetColor(mColors[ButtonWidget::COLOR_BKG]);
    if (HaveButtonImage(mDownImage, mDownRect)) {
      DrawButtonImage(g, mDownImage, mDownRect, mButtonOffsetX + mTranslateX, mButtonOffsetY + mTranslateY);
    } else if (HaveButtonImage(mOverImage, mOverRect)) {
      DrawButtonImage(g, mOverImage, mOverRect, mButtonOffsetX + mTranslateX, mButtonOffsetY + mTranslateY);
    } else if (mButtonImage != nullptr) {
      DrawButtonImage(g, mButtonImage, mNormalRect, mButtonOffsetX + mTranslateX, mButtonOffsetY + mTranslateY);
    }

    g->SetColorizeImages(false);
    g->SetFont(mHiliteFont ? mHiliteFont : mFont.get());
    g->SetColor(mColors[ButtonWidget::COLOR_LABEL_HILITE]);
    g->DrawString(mLabel, aFontX + mTextDownOffsetX, aFontY + mTextDownOffsetY);
  }
}

bool NewLawnButton::IsPointVisible(int x, int y) {
  if (!mUsePolygonShape) {
    return DialogButton::IsPointVisible(x, y);
  }

  return TodIsPointInPolygon(mPolygonShape.data(), 4, glm::vec2(x, y));
}

std::unique_ptr<NewLawnButton> MakeNewButton(int theId,
                                             ButtonListener *theListener,
                                             const std::string &theText,
                                             Font *theFont,
                                             Image *theImageNormal,
                                             Image *theImageOver,
                                             Image *theImageDown) {
  auto aButton = std::make_unique<NewLawnButton>(nullptr, theId, theListener);
  aButton->SetFont(theFont == nullptr ? Sexy::FONT_BRIANNETOD12 : theFont);
  aButton->SetLabel(theText);

  if (theImageNormal != nullptr) {
    aButton->mWidth = theImageNormal->mWidth;
    aButton->mHeight = theImageNormal->mHeight;
  } else // Let the user set them
  {
    aButton->mWidth = 0;
    aButton->mHeight = 0;
  }

  aButton->mButtonImage = theImageNormal;
  aButton->mDownImage = theImageDown;
  aButton->mOverImage = theImageOver;
  aButton->mHasAlpha = true;
  aButton->mHasTransparencies = true;
  aButton->mTranslateX = 1;
  aButton->mTranslateY = 1;

  return aButton;
}
