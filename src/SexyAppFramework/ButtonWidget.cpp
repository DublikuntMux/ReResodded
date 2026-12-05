#include "ButtonWidget.hpp"

#include <algorithm>
#include <array>
#include <memory>

#include "ButtonListener.hpp"
#include "Color.hpp"
#include "Font.hpp"
#include "Image.hpp"
#include "Rect.hpp"
#include "SysFont.hpp"
#include "WidgetManager.hpp"

using namespace Sexy;

static constexpr auto BUTTON_WIDGET_COLORS = std::to_array<std::array<int, 3>>({
    {0, 0, 0},
    {0, 0, 0},
    {0, 0, 0},
    {255, 255, 255},
    {132, 132, 132},
    {212, 212, 212},
});

ButtonWidget::ButtonWidget(int theId, ButtonListener *theButtonListener) : mId(theId), mButtonListener(theButtonListener) {
  mHasAlpha = true;

  SetColors(BUTTON_WIDGET_COLORS);
}

ButtonWidget::~ButtonWidget() = default;

void ButtonWidget::SetFont(Font *theFont) {
  mFont.reset();
  mFont = theFont->Duplicate();
}

bool ButtonWidget::IsButtonDown() {
  return mIsDown && mIsOver && !mDisabled;
}

bool ButtonWidget::HaveButtonImage(Image *theImage, const Rect &theRect) {
  return (theImage != nullptr || theRect.mWidth != 0);
}

void ButtonWidget::DrawButtonImage(Graphics *g, Image *theImage, const Rect &theRect, int x, int y) {
  if (theRect.mWidth != 0) {
    g->DrawImage(mButtonImage, x, y, theRect);
  } else {
    g->DrawImage(theImage, x, y);
  }
}

void ButtonWidget::Draw(Graphics *g) {
  if (mBtnNoDraw) {
    return;
  }

  if ((mFont == nullptr) && (!mLabel.empty())) {
    mFont = std::make_unique<SysFont>(mWidgetManager->mApp, "Arial Unicode MS", 10);
  }

  const bool aIsDown = (mIsDown && mIsOver && !mDisabled) != mInverted;

  int aFontX = 0; // BUTTON_LABEL_LEFT
  int aFontY = 0;

  if (mFont != nullptr) {
    if (mLabelJustify == BUTTON_LABEL_CENTER) {
      aFontX = (mWidth - mFont->StringWidth(mLabel)) / 2;
    } else if (mLabelJustify == BUTTON_LABEL_RIGHT) {
      aFontX = mWidth - mFont->StringWidth(mLabel);
    }
    aFontY = (mHeight + mFont->GetAscent() - mFont->GetAscent() / 6 - 1) / 2;
  }

  g->SetFont(mFont.get());

  const int aLabelOffset = aIsDown ? 1 : 0;
  const bool aHasImages = mButtonImage != nullptr || mDownImage != nullptr;
  if (!aHasImages) {
    if (!mFrameNoDraw) {
      g->SetColor(mColors[COLOR_BKG]);
      g->FillRect(0, 0, mWidth, mHeight);

      g->SetColor(mColors[aIsDown ? COLOR_DARK_OUTLINE : COLOR_LIGHT_OUTLINE]);
      g->FillRect(0, 0, mWidth - 1, 1);
      g->FillRect(0, 0, 1, mHeight - 1);
      g->SetColor(mColors[aIsDown ? COLOR_LIGHT_OUTLINE : COLOR_DARK_OUTLINE]);
      g->FillRect(0, mHeight - 1, mWidth, 1);
      g->FillRect(mWidth - 1, 0, 1, mHeight);

      g->SetColor(mColors[COLOR_MEDIUM_OUTLINE]);
      if (aIsDown) {
        g->FillRect(1, 1, mWidth - 3, 1);
        g->FillRect(1, 1, 1, mHeight - 3);
      } else {
        g->FillRect(1, mHeight - 2, mWidth - 2, 1);
        g->FillRect(mWidth - 2, 1, 1, mHeight - 2);
      }
    }
  } else if (aIsDown) {
    if (HaveButtonImage(mDownImage, mDownRect)) {
      DrawButtonImage(g, mDownImage, mDownRect, 0, 0);
    } else if (HaveButtonImage(mOverImage, mOverRect)) {
      DrawButtonImage(g, mOverImage, mOverRect, 1, 1);
    } else {
      DrawButtonImage(g, mButtonImage, mNormalRect, 1, 1);
    }
  } else if (mDisabled && HaveButtonImage(mDisabledImage, mDisabledRect)) {
    DrawButtonImage(g, mDisabledImage, mDisabledRect, 0, 0);
  } else if (mOverAlpha > 0 && HaveButtonImage(mOverImage, mOverRect)) {
    if (HaveButtonImage(mButtonImage, mNormalRect) && mOverAlpha < 1) {
      DrawButtonImage(g, mButtonImage, mNormalRect, 0, 0);
    }
    g->SetColorizeImages(true);
    g->SetColor(Color(255, 255, 255, static_cast<int>(mOverAlpha * 255)));
    DrawButtonImage(g, mOverImage, mOverRect, 0, 0);
    g->SetColorizeImages(false);
  } else if ((mIsOver || mIsDown) && HaveButtonImage(mOverImage, mOverRect)) {
    DrawButtonImage(g, mOverImage, mOverRect, 0, 0);
  } else if (HaveButtonImage(mButtonImage, mNormalRect)) {
    DrawButtonImage(g, mButtonImage, mNormalRect, 0, 0);
  }

  g->SetColor(mColors[(mIsOver || (aHasImages && aIsDown)) ? COLOR_LABEL_HILITE : COLOR_LABEL]);
  g->DrawString(mLabel, aFontX + aLabelOffset, aFontY + aLabelOffset);
}

void ButtonWidget::SetDisabled(bool theIsDisabled) {
  Widget::SetDisabled(theIsDisabled);

  if (HaveButtonImage(mDisabledImage, mDisabledRect)) {
    MarkDirty();
  }
}

void ButtonWidget::MouseEnter() {
  Widget::MouseEnter();

  if (mOverAlphaFadeInSpeed == 0 && mOverAlpha > 0) {
    mOverAlpha = 0;
  }

  if (mIsDown || HaveButtonImage(mOverImage, mOverRect) || (mColors[COLOR_LABEL_HILITE] != mColors[COLOR_LABEL])) {
    MarkDirty();
  }

  mButtonListener->ButtonMouseEnter(mId);
}

void ButtonWidget::MouseLeave() {
  Widget::MouseLeave();

  if (mOverAlphaSpeed == 0 && mOverAlpha > 0) {
    mOverAlpha = 0;
  } else if (mOverAlphaSpeed > 0 && mOverAlpha == 0) {
    mOverAlpha = 1;
  }

  if (mIsDown || HaveButtonImage(mOverImage, mOverRect) || (mColors[COLOR_LABEL_HILITE] != mColors[COLOR_LABEL])) {
    MarkDirty();
  }

  mButtonListener->ButtonMouseLeave(mId);
}

void ButtonWidget::MouseMove(int theX, int theY) {
  Widget::MouseMove(theX, theY);

  mButtonListener->ButtonMouseMove(mId, theX, theY);
}

void ButtonWidget::MouseDown(int theX, int theY, int theBtnNum, int theClickCount) {
  Widget::MouseDown(theX, theY, theBtnNum, theClickCount);

  mButtonListener->ButtonPress(mId, theClickCount);

  MarkDirty();
}

void ButtonWidget::MouseUp(int theX, int theY, int theBtnNum, int theClickCount) {
  Widget::MouseUp(theX, theY, theBtnNum, theClickCount);

  if (mIsOver && mWidgetManager->mHasFocus) {
    mButtonListener->ButtonDepress(mId);
  }

  MarkDirty();
}

void ButtonWidget::Update() {
  Widget::Update();

  if (mIsDown && mIsOver) {
    mButtonListener->ButtonDownTick(mId);
  }

  if (!mIsDown && !mIsOver && (mOverAlpha > 0)) {
    if (mOverAlphaSpeed > 0) {
      mOverAlpha -= mOverAlphaSpeed;
      mOverAlpha = std::max<double>(mOverAlpha, 0);
    } else {
      mOverAlpha = 0;
    }

    MarkDirty();
  } else if (mIsOver && mOverAlphaFadeInSpeed > 0 && mOverAlpha < 1) {
    mOverAlpha += mOverAlphaFadeInSpeed;
    mOverAlpha = std::min<double>(mOverAlpha, 1);
    MarkDirty();
  }
}
