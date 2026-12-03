#include "Widget/LawnDialog.hpp"

#include <algorithm>
#include <memory>
#include <string>

#include "Common/ConstEnums.hpp"
#include "Common/LawnCommon.hpp"
#include "Common/Resources.hpp"
#include "Gameplay/Board.hpp"
#include "LawnApp.hpp"
#include "SexyAppFramework/Dialog.hpp"
#include "SexyAppFramework/ImageFont.hpp"
#include "SexyAppFramework/KeyCodes.hpp"
#include "SexyAppFramework/Point.hpp"
#include "SexyAppFramework/Rect.hpp"
#include "SexyAppFramework/SexyAppBase.hpp"
#include "TodLib/EffectSystem.hpp"
#include "TodLib/Reanimator.hpp"
#include "TodLib/TodDebug.hpp"
#include "TodLib/TodStringFile.hpp"
#include "Widget/ChallengeScreen.hpp"
#include "Widget/GameButton.hpp"

using namespace Sexy;

LawnDialog::LawnDialog(LawnApp *theApp,
                       int theId,
                       bool theIsModal,
                       const std::string &theDialogHeader,
                       const std::string &theDialogLines,
                       const std::string &theDialogFooter,
                       int theButtonMode)
    : Dialog(nullptr, nullptr, theId, theIsModal, theDialogHeader, theDialogLines, "", BUTTONS_NONE), mApp(theApp) {
  mReanimation = std::make_unique<ReanimationWidget>();
  mReanimation->mLawnDialog = this;
  mDialogHeader = TodStringTranslate(theDialogHeader);
  mDialogLines = TodStringTranslate(theDialogLines);
  SetColor(0, {0xE0, 0xBB, 0x62});
  SetColor(1, {0xE0, 0xBB, 0x62});
  SetHeaderFont(Sexy::FONT_DWARVENTODCRAFT24);
  SetLinesFont(Sexy::FONT_DWARVENTODCRAFT15);
  mContentInsets = Insets(36, 35, 46, 36);

  if (theButtonMode == 1) {
    mLawnYesButton = MakeButton(ID_YES, this, "[BUTTON_YES]");
    mLawnNoButton = MakeButton(ID_NO, this, "[BUTTON_NO]");
  } else if (theButtonMode == 2) {
    mLawnYesButton = MakeButton(ID_OK, this, "[BUTTON_OK]");
    mLawnNoButton = MakeButton(ID_CANCEL, this, "[BUTTON_CANCEL]");
  } else if (theButtonMode == 3) {
    mLawnYesButton = MakeButton(ID_OK, this, theDialogFooter);
    mLawnNoButton = nullptr;
  } else {
    mLawnYesButton = nullptr;
    mLawnNoButton = nullptr;
  }

  mApp->SetCursor(CURSOR_POINTER);
  const auto [aWidth, aHeight] = CalcRequiredSize(0, 0);
  LawnDialog::Resize(mX, mY, aWidth, aHeight);
}

LawnDialog::~LawnDialog() = default;

int LawnDialog::GetLeft() {
  return mContentInsets.mLeft + mBackgroundInsets.mLeft;
}

int LawnDialog::GetWidth() {
  return mWidth - mContentInsets.mLeft - mContentInsets.mRight - mBackgroundInsets.mLeft - mBackgroundInsets.mRight;
}

int LawnDialog::GetTop() {
  return mContentInsets.mTop + mBackgroundInsets.mTop + 99;
}

Point LawnDialog::CalcRequiredSize(int theExtraX, int theExtraY) {
  int aWidth =
      mBackgroundInsets.mLeft + mBackgroundInsets.mRight + mContentInsets.mLeft + mContentInsets.mRight + theExtraX;
  if (!mDialogHeader.empty()) {
    aWidth += mHeaderFont->StringWidth(mDialogHeader);
  }
  int const aTopMidWidth = Sexy::IMAGE_DIALOG_TOPMIDDLE->mWidth;
  int const aImageWidth = Sexy::IMAGE_DIALOG_TOPLEFT->mWidth + Sexy::IMAGE_DIALOG_TOPRIGHT->mWidth + aTopMidWidth;
  if (aWidth <= aImageWidth) {
    aWidth = aImageWidth;
  } else if (aTopMidWidth > 0) {
    int const anExtraWidth = (aWidth - aImageWidth) % aTopMidWidth;
    if (anExtraWidth != 0) {
      aWidth += aTopMidWidth - anExtraWidth;
    }
  }

  int aHeight = mBackgroundInsets.mTop + mBackgroundInsets.mBottom + mContentInsets.mTop + mContentInsets.mBottom +
                theExtraY + DIALOG_HEADER_OFFSET;
  if (!mDialogHeader.empty()) {
    aHeight += -mHeaderFont->GetAscentPadding() + mHeaderFont->GetHeight() + mSpaceAfterHeader;
  }
  if (!mDialogLines.empty()) {
    aWidth += aTopMidWidth;
    Graphics g;
    g.SetFont(mLinesFont.get());
    int const aBasicWidth = aWidth - mBackgroundInsets.mLeft - mBackgroundInsets.mRight - mContentInsets.mLeft -
                            mContentInsets.mRight - 4;
    aHeight +=
        GetWordWrappedHeight(&g, aBasicWidth, mDialogLines, mLinesFont->GetLineSpacing() + mLineSpacingOffset) + 30;
  }
  aHeight += mButtonHeight;
  int const aBottomHeight = (mTallBottom ? Sexy::IMAGE_DIALOG_BIGBOTTOMLEFT : Sexy::IMAGE_DIALOG_BOTTOMLEFT)->mHeight;
  int const aImageHeight = Sexy::IMAGE_DIALOG_TOPLEFT->mHeight + aBottomHeight + DIALOG_HEADER_OFFSET;
  if (aHeight < aImageHeight) {
    aHeight = aImageHeight;
  } else {
    int const aCenterHeight = Sexy::IMAGE_DIALOG_CENTERLEFT->mHeight;
    if (aCenterHeight > 0) {
      int const anExtraHeight = (aHeight - aImageHeight) % aCenterHeight;
      if (anExtraHeight != 0) {
        aHeight += aCenterHeight - anExtraHeight;
      }
    }
  }

  return {aWidth, aHeight};
}

void LawnDialog::CalcSize(int theExtraX, int theExtraY) {
  const auto [aWidth, aHeight] = CalcRequiredSize(theExtraX, theExtraY);
  Resize(mX, mY, aWidth, aHeight);
}

void LawnDialog::AddedToManager(WidgetManager *theWidgetManager) {
  Dialog::AddedToManager(theWidgetManager);
  AddWidget(mReanimation.get());
  if (mLawnYesButton) {
    AddWidget(mLawnYesButton.get());
  }
  if (mLawnNoButton) {
    AddWidget(mLawnNoButton.get());
  }
}

void LawnDialog::RemovedFromManager(WidgetManager *theWidgetManager) {
  Dialog::RemovedFromManager(theWidgetManager);
  if (mLawnYesButton) {
    RemoveWidget(mLawnYesButton.get());
  }
  if (mLawnNoButton) {
    RemoveWidget(mLawnNoButton.get());
  }
  RemoveWidget(mReanimation.get());

  if (mReanimation->mReanim) {
    mApp->mEffectSystem->mReanimationHolder->mReanimations.DataArrayFree(mReanimation->mReanim);
    mReanimation->mReanim = nullptr;
  }
}

void LawnDialog::SetButtonDelay(int theDelay) {
  mButtonDelay = theDelay;
  if (mLawnYesButton) {
    mLawnYesButton->SetDisabled(true);
  }
  if (mLawnNoButton) {
    mLawnNoButton->SetDisabled(true);
  }
}

void LawnDialog::Update() {
  Dialog::Update();
  if (mButtonDelay == 0) {
    if (mLawnYesButton) {
      mLawnYesButton->SetDisabled(false);
    }
    if (mLawnNoButton) {
      mLawnNoButton->SetDisabled(false);
    }
  }
  MarkDirty();
}

void LawnDialog::ButtonPress(int /*theId*/) {
  mApp->PlaySample(Sexy::SOUND_GRAVEBUTTON);
}

void LawnDialog::ButtonDepress(int theId) {
  if (mUpdateCnt > mButtonDelay) {
    Dialog::ButtonDepress(theId);
  }
}

void LawnDialog::CheckboxChecked(int /*theId*/, bool /*theChecked*/) {
  mApp->PlaySample(Sexy::SOUND_BUTTONCLICK);
}

void LawnDialog::KeyDown(KeyCode theKey) {
  if (mId == static_cast<int>(Dialogs::DIALOG_PAUSED) && mApp->mBoard) {
    mApp->mBoard->mDebug.DoTypingCheck(theKey);
  }

  if (mId != static_cast<int>(Dialogs::DIALOG_ALMANAC)) {
    if (theKey == KeyCode::KEYCODE_SPACE || theKey == KeyCode::KEYCODE_RETURN || static_cast<int>(theKey) == 'y' || static_cast<int>(theKey) == 'Y') {
      Dialog::ButtonDepress(Dialog::ID_YES);
    } else if ((theKey == KeyCode::KEYCODE_ESCAPE || static_cast<int>(theKey) == 'n' || static_cast<int>(theKey) == 'N') && mLawnNoButton) {
      Dialog::ButtonDepress(Dialog::ID_NO);
    }
  }
}

void LawnDialog::Resize(int theX, int theY, int theWidth, int theHeight) {
  Dialog::Resize(theX, theY, theWidth, theHeight);

  int const aButtonAreaX = mContentInsets.mLeft + mBackgroundInsets.mLeft - 5;
  int aButtonAreaY = mHeight - mContentInsets.mBottom - mBackgroundInsets.mBottom - IMAGE_BUTTON_LEFT->mHeight + 2;
  int const aButtonAreaWidth =
      mWidth - mContentInsets.mRight - mBackgroundInsets.mRight - mBackgroundInsets.mLeft - mContentInsets.mLeft + 8;
  int const aButtonMinWidth = IMAGE_BUTTON_LEFT->mWidth + IMAGE_BUTTON_RIGHT->mWidth;
  int const aBtnMidWidth = IMAGE_BUTTON_MIDDLE->mWidth;
  int aButtonExtraWidth = (aButtonAreaWidth - 10) / 2 - aBtnMidWidth - aButtonMinWidth + 1;
  if (aButtonExtraWidth <= 0) {
    aButtonExtraWidth = 0;
  } else if (aBtnMidWidth > 0) {
    int const anExtraWidth = aButtonExtraWidth % aBtnMidWidth;
    if (anExtraWidth != 0) {
      aButtonExtraWidth += aBtnMidWidth - anExtraWidth;
    }
  }
  int const aButtonWidth = aButtonMinWidth + aButtonExtraWidth;

  if (mTallBottom) {
    aButtonAreaY += 5;
  }

  if (mLawnYesButton && mLawnNoButton) {
    mLawnYesButton->Resize(aButtonAreaX, aButtonAreaY, aButtonWidth, IMAGE_BUTTON_LEFT->mHeight);
    mLawnNoButton->Resize(
        aButtonAreaWidth - aButtonWidth + aButtonAreaX, aButtonAreaY, aButtonWidth, IMAGE_BUTTON_LEFT->mHeight);
  } else if (mLawnYesButton) {
    aButtonExtraWidth = aButtonAreaWidth - aBtnMidWidth - aButtonMinWidth + 1;
    if (aButtonExtraWidth <= 0) {
      aButtonExtraWidth = 0;
    } else if (aBtnMidWidth > 0) {
      int const anExtraWidth = aButtonExtraWidth % aBtnMidWidth;
      if (anExtraWidth != 0) {
        aButtonExtraWidth += aBtnMidWidth - anExtraWidth;
      }
    }
    int const aButtonWidth = aButtonMinWidth + aButtonExtraWidth;

    mLawnYesButton->Resize(aButtonAreaX + (aButtonAreaWidth - aButtonWidth) / 2,
                           aButtonAreaY,
                           aButtonWidth,
                           IMAGE_BUTTON_LEFT->mHeight);
  }

  if (mReanimation->mReanim) {
    mReanimation->Resize(static_cast<int>(mReanimation->mPosX),
                         static_cast<int>(mReanimation->mPosY + DIALOG_HEADER_OFFSET),
                         mReanimation->mWidth,
                         mReanimation->mHeight);
  }
}

void LawnDialog::Draw(Graphics *g) {
  if (!mDrawStandardBack) {
    return;
  }

  Image *aBottomLeftImage = IMAGE_DIALOG_BOTTOMLEFT;
  Image *aBottomMiddleImage = IMAGE_DIALOG_BOTTOMMIDDLE;
  Image *aBottomRightImage = IMAGE_DIALOG_BOTTOMRIGHT;
  if (mTallBottom) {
    aBottomLeftImage = IMAGE_DIALOG_BIGBOTTOMLEFT;
    aBottomMiddleImage = IMAGE_DIALOG_BIGBOTTOMMIDDLE;
    aBottomRightImage = IMAGE_DIALOG_BIGBOTTOMRIGHT;
  }

  int aRepeatX = (mWidth - IMAGE_DIALOG_TOPLEFT->mWidth - IMAGE_DIALOG_TOPRIGHT->mWidth) /
                 std::max(IMAGE_DIALOG_TOPMIDDLE->mWidth, 1);
  aRepeatX = std::clamp(aRepeatX, 0, 100); // Safety limit

  int aRepeatY = (mHeight - IMAGE_DIALOG_TOPLEFT->mHeight - aBottomLeftImage->mHeight - DIALOG_HEADER_OFFSET) /
                 std::max(IMAGE_DIALOG_CENTERLEFT->mHeight, 1);
  aRepeatY = std::clamp(aRepeatY, 0, 100); // Safety limit

  int aPosX = 0;
  int aPosY = DIALOG_HEADER_OFFSET;
  g->DrawImage(IMAGE_DIALOG_TOPLEFT, aPosX, aPosY);
  aPosX += IMAGE_DIALOG_TOPLEFT->mWidth;
  for (int i = 0; i < aRepeatX; i++) {
    g->DrawImage(IMAGE_DIALOG_TOPMIDDLE, aPosX, aPosY);
    aPosX += IMAGE_DIALOG_TOPMIDDLE->mWidth;
  }
  g->DrawImage(IMAGE_DIALOG_TOPRIGHT, aPosX, aPosY);

  aPosY += IMAGE_DIALOG_TOPRIGHT->mHeight;
  for (int y = 0; y < aRepeatY; y++) {
    aPosX = 0;

    g->DrawImage(IMAGE_DIALOG_CENTERLEFT, aPosX, aPosY);
    aPosX += IMAGE_DIALOG_CENTERLEFT->mWidth;

    for (int x = 0; x < aRepeatX; x++) {
      g->DrawImage(IMAGE_DIALOG_CENTERMIDDLE, aPosX, aPosY);
      aPosX += IMAGE_DIALOG_CENTERMIDDLE->mWidth;
    }

    g->DrawImage(IMAGE_DIALOG_CENTERRIGHT, aPosX, aPosY);
    aPosY += IMAGE_DIALOG_CENTERLEFT->mHeight;
  }

  aPosX = 0;
  g->DrawImage(aBottomLeftImage, aPosX, aPosY);
  aPosX += aBottomLeftImage->mWidth;
  for (int i = 0; i < aRepeatX; i++) {
    g->DrawImage(aBottomMiddleImage, aPosX, aPosY);
    aPosX += aBottomMiddleImage->mWidth;
  }
  g->DrawImage(aBottomRightImage, aPosX, aPosY);
  g->DrawImage(IMAGE_DIALOG_HEADER, (mWidth - IMAGE_DIALOG_HEADER->mWidth) / 2 - 5, 0);

  int aFontY = mContentInsets.mTop + mBackgroundInsets.mTop + DIALOG_HEADER_OFFSET;
  if (!mDialogHeader.empty()) {
    int const aOffsetY = aFontY - mHeaderFont->GetAscentPadding() + mHeaderFont->GetAscent();
    g->SetFont(mHeaderFont.get());
    g->SetColor(mColors[Dialog::COLOR_HEADER]);
    WriteCenteredLine(g, aOffsetY, mDialogHeader);
    aFontY = aOffsetY - mHeaderFont->GetAscent() + mHeaderFont->GetHeight() + mSpaceAfterHeader;
  }

  g->SetFont(mLinesFont.get());
  g->SetColor(mColors[Dialog::COLOR_LINES]);
  int const aLinesAreaWidth =
      mWidth - mContentInsets.mLeft - mContentInsets.mRight - mBackgroundInsets.mLeft - mBackgroundInsets.mRight - 4;
  Rect aRect(mBackgroundInsets.mLeft + mContentInsets.mLeft + 2, aFontY, aLinesAreaWidth, 0);
  if (mVerticalCenterText) {
    int const aLinesHeight =
        GetWordWrappedHeight(g, aLinesAreaWidth, mDialogLines, mLinesFont->GetLineSpacing() + mLineSpacingOffset);
    int aLinesAreaHeight =
        mHeight - mContentInsets.mBottom - mBackgroundInsets.mBottom - mButtonHeight - aFontY - 55;
    if (mTallBottom) {
      aLinesAreaHeight -= 36;
    }
    aRect.mY += (aLinesAreaHeight - aLinesHeight) / 2;
  }
  WriteWordWrapped(g, aRect, mDialogLines, mLinesFont->GetLineSpacing() + mLineSpacingOffset, mTextAlign);
}

ReanimationWidget::ReanimationWidget() : mApp(static_cast<LawnApp *>(gSexyAppBase)) {
  mMouseVisible = false;
  mClip = false;
  mHasAlpha = true;
}

ReanimationWidget::~ReanimationWidget() {
  Dispose();
}

void ReanimationWidget::Dispose() {
  if (mReanim) {
    mApp->mEffectSystem->mReanimationHolder->mReanimations.DataArrayFree(mReanim);
    mReanim = nullptr;
  }
}

void ReanimationWidget::AddReanimation(float x, float y, ReanimationType theReanimationType) {
  TOD_ASSERT(mReanim == nullptr);

  mPosX = x;
  mPosY = y;
  mReanim = mApp->mEffectSystem->mReanimationHolder->AllocReanimation(x, y, 0, theReanimationType);
  mReanim->mLoopType = ReanimLoopType::REANIM_LOOP;
  mReanim->mIsAttachment = true;
  if (mReanim->TrackExists("anim_idle")) {
    mReanim->SetFramesForLayer("anim_idle");
  }

  Resize(static_cast<int>(x), static_cast<int>(y), 10, 10);
}

void ReanimationWidget::Draw(Graphics *g) {
  if (mReanim) {
    mReanim->Draw(g);
  }
}

void ReanimationWidget::Update() {
  if (mReanim) {
    mReanim->Update();
    MarkDirty();
  }
}

GameOverDialog::GameOverDialog(LawnApp *theApp, const std::string &theMessage, bool theShowChallengeName)
    : LawnDialog(
          theApp, static_cast<int>(Dialogs::DIALOG_GAME_OVER), true, "[GAME_OVER]", theMessage, "", Dialog::BUTTONS_FOOTER) {
  mLawnYesButton->SetLabel("[TRY_AGAIN]");
  if (theShowChallengeName) {
    mDialogHeader = TodStringTranslate(mApp->GetCurrentChallengeDef().mChallengeName);
  }

  if (theMessage.empty()) {
    mContentInsets.mTop += 15;
  }
  CalcSize(0, 0);
  LawnApp::CenterDialog(this, mWidth, mHeight);
  mClip = false;

  mMenuButton = MakeButton(1, this, "[MAIN_MENU_BUTTON]");
  mMenuButton->Resize(635 - mX, -10 - mY, 163, 46);

  mApp->mBoard->mTools.mShowShovel = false;
  mApp->mBoard->mMenuButton->mBtnNoDraw = true;
}

GameOverDialog::~GameOverDialog() = default;

void GameOverDialog::ButtonDepress(int theId) {
  if (theId == 1) {
    mApp->KillDialog(static_cast<int>(Dialogs::DIALOG_GAME_OVER));
    mApp->KillBoard();
    if (mApp->IsSurvivalMode()) {
      mApp->ShowChallengeScreen(ChallengePage::CHALLENGE_PAGE_SURVIVAL);
    } else if (mApp->IsPuzzleMode()) {
      mApp->ShowChallengeScreen(ChallengePage::CHALLENGE_PAGE_PUZZLE);
    } else if (mApp->IsAdventureMode()) {
      mApp->ShowGameSelector();
    } else {
      mApp->ShowChallengeScreen(ChallengePage::CHALLENGE_PAGE_CHALLENGE);
    }
  } else if (theId == Dialog::ID_FOOTER) {
    mApp->KillDialog(static_cast<int>(Dialogs::DIALOG_GAME_OVER));
    mApp->EndLevel();
  }
}

void GameOverDialog::AddedToManager(WidgetManager *theWidgetManager) {
  LawnDialog::AddedToManager(theWidgetManager);
  if (mMenuButton) {
    AddWidget(mMenuButton.get());
  }
}

void GameOverDialog::RemovedFromManager(WidgetManager *theWidgetManager) {
  LawnDialog::RemovedFromManager(theWidgetManager);
  if (mMenuButton) {
    RemoveWidget(mMenuButton.get());
  }
}

void GameOverDialog::MouseDrag(int x, int y) {
  LawnDialog::MouseDrag(x, y);
  if (mMenuButton) {
    mMenuButton->Resize(635 - mX, -10 - mY, 163, 46);
  }
}
