#include "Objects/Coin.hpp"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <numbers>

#include "Common/ConstEnums.hpp"
#include "Common/GameConstants.hpp"
#include "Common/Resources.hpp"
#include "Gameplay/Board.hpp"
#include "Gameplay/Challenge.hpp"
#include "Gameplay/CursorObject.hpp"
#include "Gameplay/GameModes.hpp"
#include "Gameplay/MessageWidget.hpp"
#include "LawnApp.hpp"
#include "Objects/CoinType.hpp"
#include "SexyAppFramework/Common.hpp"
#include "SexyAppFramework/Point.hpp"
#include "TodLib/Attachment.hpp"
#include "TodLib/Reanimator.hpp"
#include "TodLib/TodCommon.hpp"
#include "TodLib/TodDebug.hpp"
#include "TodLib/TodFoley.hpp"

using namespace Sexy;

Coin::~Coin() {
  AttachmentDie(mAttachmentID);
}

const CoinDefinition &Coin::GetDefinition() const {
  return *GetType();
}

void Coin::CoinInitialize(int theX, int theY, CoinMotion theCoinMotion) {
  mPosX = theX;
  mPosY = theY;
  mWidth = 60;
  mHeight = 60;
  mCoinMotion = theCoinMotion;
  mRenderOrder = Board::MakeRenderOrder(RenderLayer::RENDER_LAYER_COIN_BANK, 0, 1);

  SetupReanim();
  SetupSizeAndRenderOrder();
  Setup();
  SetupMotion();
  mScale *= GetSunScale();

  if (CoinGetsBouncyArrow()) {
    mNeedsBouncyArrow = true;
  }

  if (mCoinMotion != CoinMotion::COIN_MOTION_FROM_PRESENT) {
    PlayLaunchSound();
  }
}

void Coin::SetupReanim() {
}

Reanimation *Coin::AttachLoopingReanim(ReanimationType theReanimationType, float theOffsetX, float theOffsetY) {
  Reanimation *aReanim = mApp->AddReanimation(0.0f, 0.0f, 0, theReanimationType);
  aReanim->SetPosition(mPosX + theOffsetX, mPosY + theOffsetY);
  aReanim->mLoopType = ReanimLoopType::REANIM_LOOP;
  AttachReanim(mAttachmentID, aReanim, theOffsetX, theOffsetY);
  return aReanim;
}

void Coin::SetupSizeAndRenderOrder() {
  if (mApp->IsStormyNightLevel()) {
    mRenderOrder = Board::MakeRenderOrder(RenderLayer::RENDER_LAYER_ABOVE_UI, 0, 0);
  }

  const CoinDefinition &aArt = GetDefinition();
  if (aArt.mSizeImage != nullptr) {
    mWidth = (*aArt.mSizeImage)->GetCelWidth();
    mHeight = (*aArt.mSizeImage)->GetCelHeight();
  }
  if (aArt.mAboveUI) {
    mRenderOrder = Board::MakeRenderOrder(RenderLayer::RENDER_LAYER_ABOVE_UI, 0, 0);
  }
}

void Coin::Setup() {
}

void Coin::SetupMotion() {
  switch (mCoinMotion) {
  case CoinMotion::COIN_MOTION_FROM_SKY:
    mVelY = 0.67f;
    mVelX = 0.0f;
    mGroundY = Rand(250) + 300;
    break;

  case CoinMotion::COIN_MOTION_FROM_SKY_SLOW:
    mVelY = 0.33f;
    mVelX = 0.0f;
    mGroundY = Rand(250) + 300;
    break;

  case CoinMotion::COIN_MOTION_FROM_PLANT:
    mVelY = -1.7f - RandRangeFloat(0.0f, 1.7f);
    mVelX = -0.4f + RandRangeFloat(0.0f, 0.8f);
    mGroundY = static_cast<int>(mPosY + 15 + Rand(20));
    mScale = 0.4f;
    break;

  case CoinMotion::COIN_MOTION_COIN:
    SetupCoinToss();
    break;

  case CoinMotion::COIN_MOTION_LAWNMOWER_COIN:
    mVelY = 0.0f;
    mVelX = 0.0f;
    mGroundY = 600;
    Collect();
    break;

  case CoinMotion::COIN_MOTION_FROM_PRESENT:
    mVelY = 0.0f;
    mVelX = 0.0f;
    mGroundY = 600;
    mRenderOrder = Board::MakeRenderOrder(RenderLayer::RENDER_LAYER_ABOVE_UI, 0, 1);
    break;

  case CoinMotion::COIN_MOTION_FROM_BOSS:
    mVelY = -5.0f;
    mVelX = -3.0f;
    mPosX = 750.0f;
    mPosY = GetDefinition().mBossDropY;
    mGroundY = static_cast<int>(mPosY + 40);
    break;

  default:
    TOD_ASSERT(false);
    break;
  }
}

void Coin::SetupCoinToss() {
  mVelY = -3.0f - RandRangeFloat(0.0f, 2.0f);
  mVelX = -0.5f + RandRangeFloat(0.0f, 1.0f);
  mGroundY = static_cast<int>(mPosY + 45 + Rand(20));
  mGroundY = ClampInt(mGroundY, 80, 521);

  if (GetDefinition().mLandsHigher) {
    mGroundY -= 30;
  }
}

bool Coin::IsMoney(CoinType theType) {
  return GetCoinValue(theType) > 0;
}

bool Coin::IsMoney() const {
  return GetDefinition().mMoneyValue > 0;
}

bool Coin::IsSun() const {
  return GetDefinition().mSunValue > 0;
}

bool Coin::IsPresentWithAdvice() const {
  return false;
}

void Coin::ScoreCoin() {
  Die();
}

void Coin::StartFade() {
  mFadeCount = 15;
}

bool Coin::CanFade() const {
  return !IsLevelAward() || IsEndlessAward();
}

void Coin::OnFadeComplete() {
}

void Coin::UpdateFade() {
  if (!CanFade()) {
    return;
  }

  mFadeCount--;
  if (mFadeCount == 0) {
    OnFadeComplete();
    Die();
  }
}

bool Coin::CanDisappear() const {
  return !IsLevelAward();
}

void Coin::UpdateFall() {
  if (mCoinMotion == CoinMotion::COIN_MOTION_FROM_PRESENT) {
    UpdateFannedOut();
  } else if (mPosY + mVelY < mGroundY) {
    UpdateAirborne();
  } else {
    UpdateOnGround();
  }

  if (mCoinMotion == CoinMotion::COIN_MOTION_FROM_PLANT) {
    float const aFinalScale = GetSunScale();
    if (mScale < aFinalScale) {
      mScale += 0.02f;
    } else {
      mScale = aFinalScale;
    }
  }
}

void Coin::UpdateFannedOut() {
  mPosX += mVelX;
  mPosY += mVelY;
  mVelX *= 0.95f;
  mVelY *= 0.95f;
  if (mCoinAge >= 80) {
    Collect();
  }
}

void Coin::UpdateAirborne() {
  mPosY += mVelY;
  if (mCoinMotion == CoinMotion::COIN_MOTION_FROM_PLANT) {
    mVelY += 0.09f;
  } else if (mCoinMotion == CoinMotion::COIN_MOTION_COIN || mCoinMotion == CoinMotion::COIN_MOTION_FROM_BOSS) {
    mVelY += 0.15f;
  }

  mPosX += mVelX;
  if (mPosX > BOARD_WIDTH - mWidth && mCoinMotion != CoinMotion::COIN_MOTION_FROM_BOSS) {
    mPosX = BOARD_WIDTH - mWidth;
    mVelX = -0.4f - RandRangeFloat(0.0f, 0.4f);
  } else if (mPosX < 0.0f) {
    mPosX = 0.0f;
    mVelX = 0.4f + RandRangeFloat(0.0f, 0.4f);
  }
}

void Coin::UpdateOnGround() {
  if (mNeedsBouncyArrow && !mHasBouncyArrow) {
    AddBouncyArrow();
  }

  if (!mHitGround) {
    mHitGround = true;
    PlayGroundSound();
  }

  mPosY = mGroundY;
  mPosX = FloatRoundToInt(mPosX);

  // Coins wait out the planting phase of Last Stand.
  if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_LAST_STAND && mBoard != nullptr &&
      mBoard->mChallenge->mChallengeState != ChallengeState::STATECHALLENGE_LAST_STAND_ONSLAUGHT) {
    return;
  }

  if (!CanDisappear()) {
    return;
  }

  mDisappearCounter++;
  if (mDisappearCounter >= GetDisappearTime()) {
    StartFade();
  }
}

void Coin::AddBouncyArrow() {
  float aParticleOffsetX = mWidth / 2.0f;
  float aParticleOffsetY = mHeight / 2.0f - 60;
  const auto &aDefinition = GetDefinition();
  if (aDefinition.mArrowX != 0.0f) {
    aParticleOffsetX += aDefinition.mArrowX;
  }
  if (aDefinition.mArrowY != 0.0f) {
    aParticleOffsetY += aDefinition.mArrowY;
  }

  TodParticleSystem *aParticle =
      mApp->AddTodParticle(mPosX + aParticleOffsetX, mPosY + aParticleOffsetY, 0, aDefinition.mArrowEffect);
  AttachParticle(mAttachmentID, aParticle, aParticleOffsetX, aParticleOffsetY);
  mHasBouncyArrow = true;
}

void Coin::UpdateCollected() {
}

void Coin::FlyTowards(Point theDest) {
  float const aDeltaX = abs(mPosX - theDest.mX);
  float const aDeltaY = abs(mPosY - theDest.mY);
  if (mPosX > theDest.mX) {
    mPosX -= aDeltaX / 21.0f;
  } else if (mPosX < theDest.mX) {
    mPosX += aDeltaX / 21.0f;
  }
  if (mPosY > theDest.mY) {
    mPosY -= aDeltaY / 21.0f;
  } else if (mPosY < theDest.mY) {
    mPosY += aDeltaY / 21.0f;
  }

  mCollectionDistance = std::sqrt(aDeltaY * aDeltaY + aDeltaX * aDeltaX);
}

void Coin::Update() {
  mCoinAge++;
  if (mApp->mGameScene != GameScenes::SCENE_PLAYING && mApp->mGameScene != GameScenes::SCENE_AWARD && mBoard &&
      !mApp->HasTrait(GameModeTraits::SCRIPTED_CUTSCENE)) {
    return;
  }

  if (mFadeCount != 0) {
    UpdateFade();
  } else if (!mIsBeingCollected) {
    UpdateFall();
  } else {
    UpdateCollected();
  }

  if (mAttachmentID != AttachmentID::ATTACHMENTID_NULL) {
    UpdateAttachment();
  }
}

void Coin::UpdateAttachment() {
  AttachmentUpdateAndMove(mAttachmentID, mPosX, mPosY);
  AttachmentOverrideColor(mAttachmentID, GetColor());
  AttachmentOverrideScale(mAttachmentID, mScale);
}

Color Coin::GetCollectedFadeColor() const {
  float const aAlpha = ClampFloat(mCollectionDistance * 0.035f, 0.35f, 1.0f) * 255.0f;
  return {255, 255, 255, static_cast<int>(aAlpha)};
}

Color Coin::GetColor() {
  if (mFadeCount > 0) {
    int const aAlpha = TodAnimateCurve(15, 0, mFadeCount, 255, 0, TodCurves::CURVE_LINEAR);
    return {255, 255, 255, aAlpha};
  }

  return Color::WHITE;
}

void Coin::Draw(Graphics *g) {
  g->SetColor(GetColor());
  DrawPickupGlow(g);

  if (mAttachmentID != AttachmentID::ATTACHMENTID_NULL) {
    Graphics aAttachmentGraphics(*g);
    MakeParentGraphicsFrame(&aAttachmentGraphics);
    AttachmentDraw(mAttachmentID, &aAttachmentGraphics, false);
  }

  if (IsLevelAward() && !mIsBeingCollected) {
    Color const aFlashingColor = GetFlashingColor(mCoinAge, 75);
    g->SetColor(aFlashingColor);
  }

  DrawContent(g);
}

void Coin::DrawContent(Graphics *g) {
  DrawCoinImage(g);
}

void Coin::DrawPickupGlow(Graphics *g) const {
  const auto &aDefinition = GetDefinition();
  if (aDefinition.mGlowX == 0.0f || (aDefinition.mGlowOnlyWhenCollected && !mIsBeingCollected)) {
    return;
  }

  g->SetColorizeImages(true);
  g->DrawImage(IMAGE_AWARDPICKUPGLOW, static_cast<int>(mPosX + aDefinition.mGlowX), static_cast<int>(mPosY + aDefinition.mGlowY));
  g->SetColorizeImages(false);
}

void Coin::DrawCoinImage(Graphics *g) {
  const CoinDefinition &aArt = GetDefinition();
  TOD_ASSERT(aArt.mDrawImage != nullptr);
  if (aArt.mDrawImage == nullptr) {
    return;
  }

  Image *aImage = *aArt.mDrawImage;
  float aOffsetX = aArt.mDrawOffsetX;
  float aOffsetY = aArt.mDrawOffsetY;
  if (aArt.mDrawCentered) {
    aOffsetX -= mWidth / 2.0f;
    aOffsetY -= mHeight / 2.0f;
  }
  if (aImage == nullptr) {
    return;
  }

  float const aDrawScale = mScale * aArt.mDrawScale;
  g->SetColorizeImages(true);
  TodDrawImageCelCenterScaledF(g, aImage, mPosX + aOffsetX, mPosY + aOffsetY, aArt.mDrawCelCol, 0, aDrawScale,
                               aDrawScale);
  g->SetColorizeImages(false);
}

void Coin::FanOutCoins(CoinType theCoinType, int theNumCoins) {
  TOD_ASSERT(mBoard);

  for (int i = 0; i < theNumCoins; i++) {
    float const aAngle = std::numbers::pi_v<float> / 2.0f + std::numbers::pi_v<float> * (i + 1) / (theNumCoins + 1);
    float const aPosX = mPosX + 20.0f;
    float const aPosY = mPosY;
    Coin *aCoin = mBoard->AddCoin(static_cast<int>(aPosX), static_cast<int>(aPosY), theCoinType, CoinMotion::COIN_MOTION_FROM_PRESENT);
    aCoin->mVelX = 5.0f * std::sin(aAngle);
    aCoin->mVelY = 5.0f * std::cos(aAngle);
  }
}

bool Coin::CanAutoCollectAfterLevelAward() const {
  return false;
}

void Coin::TryAutoCollectAfterLevelAward() {
  if (CanAutoCollectAfterLevelAward()) {
    PlayCollectSound();
    Collect();
  }
}

void Coin::Collect() {
  if (mDead) {
    return;
  }

  mCollectX = mPosX;
  mCollectY = mPosY;
  mIsBeingCollected = true;
  OnCollect();
}

void Coin::OnCollect() {
}

bool Coin::IsEndlessAward() const {
  return (LawnApp::IsEndlessIZombie(mApp->mGameMode) || LawnApp::IsEndlessScaryPotter(mApp->mGameMode)) && IsLevelAward();
}

void Coin::FinishEndlessAward() {
  if (IsEndlessAward()) {
    AttachmentDetachCrossFadeParticleType(mAttachmentID, ParticleEffect::PARTICLE_AWARD_PICKUP_ARROW, nullptr);
    mBoard->mCompletion.FadeOutLevel();
  }
}

void Coin::AddPickupParticle(ParticleEffect theEffect) {
  mApp->AddTodParticle(mPosX + 30.0f, mPosY + 30.0f, mRenderOrder + 1, theEffect);
}

float Coin::GetSunScale() const {
  return GetDefinition().mSunScale;
}

int Coin::GetSunValue() const {
  return GetDefinition().mSunValue;
}

int Coin::GetCoinValue(CoinType theCoinType) {
  return theCoinType ? theCoinType->mMoneyValue : 0;
}

void Coin::PlayLaunchSound() {
  if (GetDefinition().mChimesOnLaunch) {
    mApp->PlayFoley(FoleyType::FOLEY_CHIME);
  }
}

void Coin::PlayGroundSound() {
  if (const auto &aSound = GetDefinition().mGroundSound) {
    mApp->PlayFoley(*aSound);
  }
}

void Coin::PlayCollectSound() {
  const auto &aDefinition = GetDefinition();
  if (aDefinition.mCollectSample) {
    mApp->PlaySample(*aDefinition.mCollectSample);
  } else if (aDefinition.mCollectFoley) {
    mApp->PlayFoley(*aDefinition.mCollectFoley);
  }
}

void Coin::MouseDown(int /*x*/, int /*y*/, int theClickCount) {
  if (mBoard == nullptr || mBoard->mPaused || mApp->mGameScene != GameScenes::SCENE_PLAYING || mDead) {
    return;
  }

  if (theClickCount >= 0 && !mIsBeingCollected) {
    PlayCollectSound();
    Collect();

    if (mApp->IsFirstTimeAdventureMode() && mBoard->mLevel == 1) {
      mBoard->mTutorial.DisplayAdvice("[ADVICE_CLICKED_ON_SUN]", MessageStyle::MESSAGE_STYLE_TUTORIAL_LEVEL1_STAY,
                                      AdviceType::ADVICE_CLICKED_ON_SUN);
    }
  }
}

void Coin::Die() {
  TOD_ASSERT(!mBoard || mBoard->mCoins.TryGet(mBoard->mTools.mCursorObject->mCoinID) != this);

  mDead = true;
  AttachmentDie(mAttachmentID);
}

bool Coin::CanBeClicked() const {
  return !mDead && !mIsBeingCollected;
}

bool Coin::MouseHitTest(int theX, int theY, HitResult *theHitResult) {
  const auto &aDefinition = GetDefinition();
  int const aOffsetY = aDefinition.mClickOffsetY;

  int aExtraClickSize = 0;
  int aExtraClickHeight = 0;
  if (mApp->IsWhackAZombieLevel()) {
    aExtraClickHeight = 30;
    aExtraClickSize = 15;
  }
  aExtraClickSize = std::max(aExtraClickSize, aDefinition.mMinimumClickMargin);

  if (CanBeClicked() && theX >= mPosX - aExtraClickSize && theX < mPosX + mWidth + aExtraClickSize &&
      theY >= mPosY + aOffsetY - aExtraClickSize &&
      theY < mPosY + mHeight + aOffsetY + aExtraClickSize + aExtraClickHeight) {
    theHitResult->mObject = this;
    theHitResult->mObjectType = GameObjectType::OBJECT_TYPE_COIN;
    return true;
  }

  theHitResult->mObject = nullptr;
  theHitResult->mObjectType = GameObjectType::OBJECT_TYPE_NONE;
  return false;
}

bool Coin::IsLevelAward() const {
  return GetDefinition().mLevelAward;
}

bool Coin::CoinGetsBouncyArrow() {
  return IsLevelAward();
}

int Coin::GetDisappearTime() const {
  int aTime = mHasBouncyArrow ? 1500 : GetDefinition().mDisappearTime;

  if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_ZEN_GARDEN) {
    aTime = 6000;
  }

  return aTime;
}
