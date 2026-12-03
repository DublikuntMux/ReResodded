#include "Widget/TitleScreen.hpp"

#include <algorithm>
#include <array>
#include <atomic>
#include <cstdlib>
#include <memory>
#include <numbers>

#include "Common/ConstEnums.hpp"
#include "Common/Resources.hpp"
#include "LawnApp.hpp"
#include "SexyAppFramework/Common.hpp"
#include "SexyAppFramework/HyperlinkWidget.hpp"
#include "SexyAppFramework/KeyCodes.hpp"
#include "SexyAppFramework/Rect.hpp"
#include "SexyAppFramework/SexyMatrix.hpp"
#include "SexyAppFramework/WidgetManager.hpp"
#include "System/Music.hpp"
#include "TodLib/DataArray.hpp"
#include "TodLib/EffectSystem.hpp"
#include "TodLib/Reanimator.hpp"
#include "TodLib/TodCommon.hpp"
#include "TodLib/TodDebug.hpp"
#include "TodLib/TodStringFile.hpp"

using namespace Sexy;

TitleScreen::TitleScreen(LawnApp *theApp) : mApp(theApp) {
  mDisplayPartnerLogo = mApp->mProperties.GetBoolean("DisplayPartnerLogo", false);

  mStartButton = std::make_unique<Sexy::HyperlinkWidget>(0, this);
  mStartButton->mColor = Sexy::Color(218, 184, 33);
  mStartButton->mOverColor = Sexy::Color(250, 90, 15);
  mStartButton->mUnderlineSize = 0;
  mStartButton->mDisabled = true;
  mStartButton->mVisible = false;
}

TitleScreen::~TitleScreen() = default;

void TitleScreen::DrawToPreload(Graphics *g) {
  g->DrawImageF(IMAGE_PLANTSHADOW, 1000.0f, 0.0f);
}

void TitleScreen::Draw(Graphics *g) {
  switch (mTitleState) {
  case TitleState::TITLESTATE_WAITING_FOR_FIRST_DRAW:
    DrawBlackScreen(g);
    if (!mDrawnYet) {
      TodTraceAndLog("[LawnProject] - First Draw Time: {} ms\n", GetTicks() - mApp->mTimeLoaded);
      mDrawnYet = true;
    }
    break;
  case TitleState::TITLESTATE_POPCAP_LOGO:
    DrawPopcapLogo(g);
    break;
  case TitleState::TITLESTATE_PARTNER_LOGO:
    DrawPartnerLogo(g);
    break;
  case TitleState::TITLESTATE_SCREEN:
    DrawLoadingScreen(g);
    break;
  }
}

void TitleScreen::DrawBlackScreen(Graphics *g) {
  mApp->DrawSideBars(g);
  g->SetColor(Color::BLACK);
  g->FillRect(0, 0, mWidth, mHeight);
}

void TitleScreen::DrawCenteredLogo(Graphics *g, Image *theLogo, int theAlpha) {
  g->SetColorizeImages(true);
  g->SetColor(Color(255, 255, 255, theAlpha));
  g->DrawImage(theLogo, (mWidth - theLogo->mWidth) / 2, (mHeight - theLogo->mHeight) / 2);
  g->SetColorizeImages(false);
}

void TitleScreen::DrawPopcapLogo(Graphics *g) {
  DrawBlackScreen(g);

  int anAlpha = 255;
  if (mTitleStateCounter < mTitleStateDuration - 50) {
    if (!mDisplayPartnerLogo) {
      anAlpha = TodAnimateCurve(50, 0, mTitleStateCounter, 255, 0, TodCurves::CURVE_LINEAR);
    }
  } else {
    anAlpha = TodAnimateCurve(
        mTitleStateDuration, mTitleStateDuration - 50, mTitleStateCounter, 0, 255, TodCurves::CURVE_LINEAR);
  }
  DrawCenteredLogo(g, IMAGE_POPCAP_LOGO, anAlpha);
}

void TitleScreen::DrawPartnerLogo(Graphics *g) {
  DrawBlackScreen(g);

  int anAlpha = 255;
  if (mTitleStateCounter >= mTitleStateDuration - 35) {
    anAlpha = TodAnimateCurve(
        mTitleStateDuration, mTitleStateDuration - 35, mTitleStateCounter, 0, 255, TodCurves::CURVE_LINEAR);
    DrawCenteredLogo(g, IMAGE_POPCAP_LOGO, 255 - anAlpha);
  } else {
    anAlpha = TodAnimateCurve(35, 0, mTitleStateCounter, 255, 0, TodCurves::CURVE_LINEAR);
  }
  DrawCenteredLogo(g, IMAGE_PARTNER_LOGO, anAlpha);
}

void TitleScreen::DrawLoadingScreen(Graphics *g) {
  if (!mApp->mLoaderScreenIsLoaded.load(std::memory_order_acquire)) {
    DrawBlackScreen(g);
    return;
  }

  mApp->DrawBackground(g, IMAGE_TITLESCREEN);
  if (mNeedToInit) {
    return;
  }

  const int aLogoY = mTitleStateCounter > 60
                         ? TodAnimateCurve(100, 60, mTitleStateCounter, -150, 10, TodCurves::CURVE_EASE_IN)
                         : TodAnimateCurve(60, 50, mTitleStateCounter, 10, 15, TodCurves::CURVE_BOUNCE);
  g->DrawImage(IMAGE_PVZ_LOGO, mWidth / 2 - IMAGE_PVZ_LOGO->mWidth / 2, aLogoY);

  DrawLoadingBar(g);

  for (Reanimation *aReanim : DataArrayObjects(mApp->mEffectSystem->mReanimationHolder->mReanimations)) {
    aReanim->Draw(g);
  }
}

void TitleScreen::DrawLoadingBar(Graphics *g) const {
  int const aGrassX = mStartButton->mX;
  int const aGrassY = mStartButton->mY - 17;
  g->DrawImage(IMAGE_LOADBAR_DIRT, aGrassX, aGrassY + 18);

  if (mCurBarWidth >= mTotalBarWidth) {
    g->DrawImage(IMAGE_LOADBAR_GRASS, aGrassX, aGrassY);

    if (mLoadingThreadComplete) {
      DrawToPreload(g);
    }
  } else {
    Graphics aClipG(*g);
    aClipG.ClipRect(240, aGrassY, static_cast<int>(mCurBarWidth), IMAGE_LOADBAR_GRASS->mHeight);
    aClipG.DrawImage(IMAGE_LOADBAR_GRASS, aGrassX, aGrassY);

    float const aRollLen = mCurBarWidth * 0.94f;
    float const aRotation = -aRollLen / 180.0f * std::numbers::pi_v<float> * 2.0f;
    float const aScale = TodAnimateCurveFloatTime(0, mTotalBarWidth, mCurBarWidth, 1, 0.5f, TodCurves::CURVE_LINEAR);
    SexyTransform2D aTransform;
    TodScaleRotateTransformMatrix(
        aTransform, aGrassX + 11.0f + aRollLen + g->mTransX, aGrassY - 3.0f - 35.0f * aScale + 35.0f + g->mTransY, aRotation, aScale, aScale);
    Rect const aSrcRect(0, 0, IMAGE_REANIM_SODROLLCAP->mWidth, IMAGE_REANIM_SODROLLCAP->mHeight);
    TodBltMatrix(g, IMAGE_REANIM_SODROLLCAP, aTransform, g->mClipRect, Color::WHITE, g->mDrawMode, aSrcRect);
  }
}

void TitleScreen::Update() {
  Widget::Update();
  if (mApp->mShutdown) {
    return;
  }

  MarkDirty();
  if (!mDrawnYet) {
    return;
  }

  if (mTitleState == TitleState::TITLESTATE_WAITING_FOR_FIRST_DRAW) {
    StartLoading();
  }

  if (mQuickLoadKey != KeyCode::KEYCODE_UNKNOWN && mTitleState != TitleState::TITLESTATE_SCREEN) {
    mTitleState = TitleState::TITLESTATE_SCREEN;
    mTitleStateDuration = 0;
    mTitleStateCounter = 100;
  }

  mTitleAge++;
  if (mTitleStateCounter > 0) {
    mTitleStateCounter--;
  }

  if (mTitleState != TitleState::TITLESTATE_SCREEN) {
    if (mTitleStateCounter == 0) {
      bool const aIsSecondLogo = mTitleState == TitleState::TITLESTATE_POPCAP_LOGO && mDisplayPartnerLogo;
      ChangeState(TitleState::TITLESTATE_SCREEN, aIsSecondLogo ? 200 : 100);
    }

    return;
  }

  if (!mApp->mLoaderScreenIsLoaded.load(std::memory_order_acquire)) {
    return;
  }

  float const aCurrentProgress = mApp->GetLoadingThreadProgress();
  if (mNeedToInit) {
    InitLoadingBar(aCurrentProgress);
  }

  UpdateStartButtonPosition();
  if (mTitleStateCounter > 0) {
    return;
  }

  mApp->mEffectSystem->Update();

  float const aPrevWidth = mCurBarWidth;
  UpdateBarWidth();
  UpdateBarVelocity((aCurrentProgress - mBarStartProgress) / (1 - mBarStartProgress));
  UpdateLoadingThread();
  AddSprouts(aPrevWidth);
}

void TitleScreen::ChangeState(TitleState theState, int theDuration) {
  mTitleState = theState;
  mTitleStateDuration = theDuration;
  mTitleStateCounter = theDuration;
}

void TitleScreen::StartLoading() {
  mApp->mMusic->MusicTitleScreenInit();
  mApp->StartLoadingThread();

  if (mDisplayPartnerLogo) {
    ChangeState(TitleState::TITLESTATE_PARTNER_LOGO, 150);
  } else {
    ChangeState(TitleState::TITLESTATE_POPCAP_LOGO, 200);
  }
}

void TitleScreen::InitLoadingBar(float theCurrentProgress) {
  mNeedToInit = false;

  mStartButton->mLabel = TodStringTranslate("[LOADING]");
  mStartButton->SetFont(FONT_BRIANNETOD16);
  mStartButton->Resize(mWidth / 2 - IMAGE_LOADBAR_DIRT->mWidth / 2, 650, static_cast<int>(mTotalBarWidth), 50);
  mStartButton->mVisible = true;

  const float aEstimatedTotalLoadTime = theCurrentProgress > 0.000001f ? mTitleAge / theCurrentProgress : 3000.0f;

  float aLoadTime = aEstimatedTotalLoadTime * (1 - theCurrentProgress);
  aLoadTime = ClampFloat(aLoadTime, 100, 3000);
  mBarVel = mTotalBarWidth / aLoadTime;
  mBarStartProgress = std::min(theCurrentProgress, 0.9f);
}

void TitleScreen::UpdateStartButtonPosition() const {
  const int aButtonY = mTitleStateCounter > 10
                           ? TodAnimateCurve(60, 10, mTitleStateCounter, 650, 534, TodCurves::CURVE_EASE_IN)
                           : TodAnimateCurve(10, 0, mTitleStateCounter, 534, 529, TodCurves::CURVE_BOUNCE);
  mStartButton->Resize(mStartButton->mX, aButtonY, static_cast<int>(mTotalBarWidth), mStartButton->mHeight);
}

void TitleScreen::UpdateBarWidth() {
  mCurBarWidth += mBarVel;
  if (!mLoadingThreadComplete) {
    mCurBarWidth = std::min(mCurBarWidth, mTotalBarWidth * 0.99f);
  } else if (mCurBarWidth > mTotalBarWidth) {
    mStartButton->mLabel = TodStringTranslate("[CLICK_TO_START]");
    mCurBarWidth = mTotalBarWidth;
  }
}

void TitleScreen::UpdateBarVelocity(float theLoadingPercent) {
  if (theLoadingPercent <= mPrevLoadingPercent + 0.01f && !mLoadingThreadComplete) {
    return;
  }

  float const aBarWidth = TodAnimateCurveFloatTime(0, 1, theLoadingPercent, 0, mTotalBarWidth, TodCurves::CURVE_EASE_IN);
  float const aDiff = aBarWidth - mCurBarWidth;
  float aAcceleration =
      TodAnimateCurveFloatTime(0, 1, theLoadingPercent, 0.0001f, 0.00001f, TodCurves::CURVE_LINEAR);
  if (mLoadingThreadComplete) {
    aAcceleration = 0.0001f;
  }
  mBarVel += aDiff * abs(aDiff) * aAcceleration;

  float aMinVelocity = TodAnimateCurveFloatTime(0, 1, theLoadingPercent, 0.2f, 0.01f, TodCurves::CURVE_LINEAR);
  float aMaxVelocity = 2;
  if (mApp->mTodCheatKeys) {
    aMinVelocity = 0;
    aMaxVelocity = 100;
  }

  if (mBarVel < aMinVelocity) {
    mBarVel = aMinVelocity;
  } else if (mBarVel > aMaxVelocity) {
    mBarVel = aMaxVelocity;
  }

  mPrevLoadingPercent = theLoadingPercent;
}

void TitleScreen::UpdateLoadingThread() {
  if (mLoadingThreadComplete || !mApp->mLoadingThreadCompleted) {
    return;
  }

  mLoadingThreadComplete = true;
  mStartButton->SetDisabled(false);

  if (!QuickLoad()) {
    mStartButton->SetVisible(true);
  }
}

// Goes straight to the screen of the cheat key that was pressed while loading
bool TitleScreen::QuickLoad() {
  if (mQuickLoadKey == KeyCode::KEYCODE_ASCIIEND) {
    mApp->FastLoad(GameMode::GAMEMODE_CHALLENGE_ZEN_GARDEN);
    return true;
  }

  switch (static_cast<int>(mQuickLoadKey)) {
  case 'M':
    mApp->LoadingCompleted();
    return true;
  case 'S':
    LoadPastGameSelector();
    mApp->ShowChallengeScreen(ChallengePage::CHALLENGE_PAGE_SURVIVAL);
    return true;
  case 'C':
    LoadPastGameSelector();
    mApp->ShowChallengeScreen(ChallengePage::CHALLENGE_PAGE_CHALLENGE);
    return true;
  case 'U':
    LoadPastGameSelector();
    mApp->PreNewGame(GameMode::GAMEMODE_UPSELL, false);
    return true;
  case 'I':
    LoadPastGameSelector();
    mApp->PreNewGame(GameMode::GAMEMODE_INTRO, false);
    return true;
  case 'P':
    LoadPastGameSelector();
    mApp->ShowChallengeScreen(ChallengePage::CHALLENGE_PAGE_PUZZLE);
    return true;
  case 'R':
    LoadPastGameSelector();
    mApp->ShowCreditScreen();
    return true;
  case 'T':
    if (!mApp->mTodCheatKeys || !mApp->mPlayerInfo) {
      return false;
    }
    mApp->FastLoad(GameMode::GAMEMODE_ADVENTURE);
    return true;
  }
  return false;
}

void TitleScreen::LoadPastGameSelector() const {
  mApp->LoadingCompleted();
  mApp->KillGameSelector();
}

namespace {

// Something that pops out of the loading bar when it reaches mBarFraction of its width
struct LoadBarSprout {
  float mBarFraction;
  ReanimationType mReanimType = ReanimationType::REANIM_LOADBAR_SPROUT;
  float mOffsetX = 0.0f;
  float mOffsetY = 0.0f;
  float mScaleX = 1.0f;
  float mScaleY = 1.0f;
};

constexpr auto LOADBAR_SPROUTS = std::to_array<LoadBarSprout>({
    {.mBarFraction = 0.11f},
    {.mBarFraction = 0.32f, .mScaleX = -1.0f},
    {.mBarFraction = 0.54f, .mOffsetY = -5.0f, .mScaleX = 1.1f, .mScaleY = 1.3f},
    {.mBarFraction = 0.72f, .mScaleX = -1.0f},
    {.mBarFraction = 0.91f, .mReanimType = ReanimationType::REANIM_LOADBAR_ZOMBIEHEAD, .mOffsetX = -20.0f},
});

} // namespace

void TitleScreen::AddSprouts(float thePrevWidth) const {
  for (const LoadBarSprout &aSprout : LOADBAR_SPROUTS) {
    float const aTriggerPoint = mTotalBarWidth * aSprout.mBarFraction;
    if (thePrevWidth >= aTriggerPoint || mCurBarWidth < aTriggerPoint) {
      continue;
    }

    float const aPosX = aTriggerPoint + 225.0f + aSprout.mOffsetX;
    float const aPosY = 511.0f + aSprout.mOffsetY;
    Reanimation *aSproutReanim = mApp->AddReanimation(aPosX, aPosY, 0, aSprout.mReanimType);
    aSproutReanim->mAnimRate = 18.0f;
    aSproutReanim->mLoopType = ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD;
    aSproutReanim->OverrideScale(aSprout.mScaleX, aSprout.mScaleY);

    mApp->PlaySample(SOUND_LOADINGBAR_FLOWER);
    if (aSprout.mReanimType == ReanimationType::REANIM_LOADBAR_ZOMBIEHEAD) {
      mApp->PlaySample(SOUND_LOADINGBAR_ZOMBIE);
    }
  }
}

void TitleScreen::Resize(int theX, int theY, int theWidth, int theHeight) {
  Widget::Resize(theX, theY, theWidth, theHeight);
}

void TitleScreen::AddedToManager(Sexy::WidgetManager *theWidgetManager) {
  Widget::AddedToManager(theWidgetManager);
  theWidgetManager->AddWidget(mStartButton.get());
}

void TitleScreen::RemovedFromManager(Sexy::WidgetManager *theWidgetManager) {
  Widget::RemovedFromManager(theWidgetManager);
  theWidgetManager->RemoveWidget(mStartButton.get());
}

void TitleScreen::ButtonPress(int /*theId*/) {
  mApp->PlaySample(Sexy::SOUND_BUTTONCLICK);
}

void TitleScreen::ButtonDepress(int theId) {
  switch (theId) {
  case TitleScreen::TITLE_SCREEN_START:
    mApp->LoadingCompleted();
    break;

  case TitleScreen::TITLE_SCREEN_REGISTER:
    mRegisterClicked = true;
    break;
  default:
    break;
  }
}

void TitleScreen::MouseDown(int /*x*/, int /*y*/, int /*theClickCount*/) {
  if (mLoadingThreadComplete) {
    mApp->PlaySample(Sexy::SOUND_BUTTONCLICK);
    mApp->LoadingCompleted();
  }
}

void TitleScreen::KeyDown(KeyCode theKey) {
  if (mLoadingThreadComplete) {
    mApp->PlaySample(Sexy::SOUND_BUTTONCLICK);
    mApp->LoadingCompleted();
  }

  if (mApp->mTodCheatKeys && mApp->mPlayerInfo) {
    mQuickLoadKey = theKey;
    mApp->mQuickLoadRequested.store(theKey != KeyCode::KEYCODE_UNKNOWN, std::memory_order_relaxed);
  }
}
