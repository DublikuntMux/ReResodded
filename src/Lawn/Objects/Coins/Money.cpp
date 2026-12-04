#include "Objects/Coins/Money.hpp"

#include "Common/ConstEnums.hpp"
#include "Common/ObjectType.hpp"
#include "Common/Resources.hpp"
#include "Gameplay/Board.hpp"
#include "Gameplay/MessageWidget.hpp"
#include "LawnApp.hpp"
#include "Objects/Coin.hpp"
#include "Save/PlayerInfo.hpp"
#include "SexyAppFramework/Point.hpp"
#include "System/Achievements.hpp"
#include "TodLib/Attachment.hpp"
#include "TodLib/Reanimator.hpp"
#include "TodLib/TodCommon.hpp"
#include "Widget/StoreScreen.hpp"

using namespace Sexy;

namespace Coins {
bool Money::IsOfClass(ClassId theClass) const {
  return theClass == GetClassId<Money>() || Coin::IsOfClass(theClass);
}

void Money::ScoreCoin() {
  Coin::ScoreCoin();

  int const aCoinValue = GetDefinition().mMoneyValue;
  mApp->mPlayerInfo->AddCoins(aCoinValue);
  if (mBoard) {
    mBoard->mStats.mCoinsCollected += aCoinValue;
  }
}

Color Money::GetColor() {
  return mIsBeingCollected ? GetCollectedFadeColor() : Coin::GetColor();
}

void Money::OnFadeComplete() {
  if (mBoard) {
    mBoard->mStats.mPennyPincherStreak = 0;
  }
}

Point Money::GetCollectDestination() const {
  if (mApp->GetDialog(StoreScreen::KEY)) {
    return {662, 546};
  }

  if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_ZEN_GARDEN ||
      mApp->mCrazyDaveState != CrazyDaveState::CRAZY_DAVE_OFF) {
    return {442, 558};
  }

  int const aBoardX = mBoard ? mBoard->mX : 0;
  return {39 - mApp->mSideWidth - aBoardX, 558};
}

void Money::UpdateCollected() {
  FlyTowards(GetCollectDestination());
  if (mCollectionDistance < 12.0f) {
    ScoreCoin();
  }

  mScale = ClampFloat(mCollectionDistance * 0.05f, 0.5f, 1.0f);
}

bool Money::CanAutoCollectAfterLevelAward() const {
  return mCoinMotion != CoinMotion::COIN_MOTION_FROM_PRESENT;
}

void Money::OnCollect() {
  if (mBoard) {
    mBoard->mStats.mPennyPincherStreak++;
    if (mBoard->mStats.mPennyPincherStreak >= 30) {
      mApp->mAchievements->GiveAchievement(AchievementID::ACHIEVEMENT_PENNY_PINCHER);
    }
    mBoard->mBank.ShowCoinBank();
  }

  mFadeCount = 0;
  AttachmentDetachCrossFadeParticleType(mAttachmentID, ParticleEffect::PARTICLE_COIN_PICKUP_ARROW, nullptr);
}

void MetalCoin::SetupReanim() {
  mPosX -= 10.0f;
  mPosY -= 8.0f;

  Reanimation *aCoinReanim = AttachLoopingReanim(GetReanimType(), 9.0f, 9.0f);
  aCoinReanim->mAnimTime = RandRangeFloat(0.0f, 0.99f);
  aCoinReanim->mAnimRate *= RandRangeFloat(0.6f, 1.0f);
}

void MetalCoin::UpdateAttachment() {
  Coin::UpdateAttachment();
  if (!mHitGround || mIsBeingCollected) {
    AttachmentOverrideColor(mAttachmentID, Color(0, 0, 0, 0));
  }
}

void MetalCoin::DrawContent(Graphics *g) {
  if (mHitGround && !mIsBeingCollected) {
    return;
  }

  g->SetColorizeImages(true);
  TodDrawImageCenterScaledF(g, IMAGE_REANIM_COINGLOW, mPosX - 14.0f, mPosY - 12.0f, mScale, mScale);
  g->SetColorizeImages(false);
  DrawCoinImage(g);
}

bool MetalCoin::CoinGetsBouncyArrow() {
  return mApp->IsFirstTimeAdventureMode() && (mBoard != nullptr) && mBoard->mLevel == 11 && !mBoard->mBank.mDroppedFirstCoin;
}

void MetalCoin::OnCollect() {
  Money::OnCollect();

  if (mApp->IsFirstTimeAdventureMode() && mBoard && mBoard->mLevel == 11) {
    mBoard->mTutorial.DisplayAdvice("[ADVICE_CLICKED_ON_COIN]", MessageStyle::MESSAGE_STYLE_HINT_FAST,
                                    AdviceType::ADVICE_CLICKED_ON_COIN);
  }
}

constinit const CoinDefinition Silver::DEFINITION = {
    .mDrawImage = &IMAGE_REANIM_COIN_SILVER_DOLLAR,
    .mDrawOffsetX = 8.0f,
    .mDrawOffsetY = 10.0f,
    .mMoneyValue = 1,
    .mArrowX = 12.0f,
    .mArrowY = 21.0f,
    .mArrowEffect = ParticleEffect::PARTICLE_COIN_PICKUP_ARROW,
    .mCollectFoley = FoleyType::FOLEY_COIN,
};

ReanimationType Silver::GetReanimType() const {
  return ReanimationType::REANIM_COIN_SILVER;
}

constinit const CoinDefinition Gold::DEFINITION = {
    .mDrawImage = &IMAGE_REANIM_COIN_GOLD_DOLLAR,
    .mDrawOffsetX = 8.0f,
    .mDrawOffsetY = 10.0f,
    .mMoneyValue = 5,
    .mArrowX = 12.0f,
    .mArrowY = 21.0f,
    .mArrowEffect = ParticleEffect::PARTICLE_COIN_PICKUP_ARROW,
    .mGroundSound = FoleyType::FOLEY_MONEYFALLS,
    .mCollectFoley = FoleyType::FOLEY_COIN,
};

ReanimationType Gold::GetReanimType() const {
  return ReanimationType::REANIM_COIN_GOLD;
}

constinit const CoinDefinition Diamond::DEFINITION = {
    .mMoneyValue = 100,
    .mDisappearTime = 1500,
    .mArrowX = 12.0f,
    .mArrowY = 21.0f,
    .mArrowEffect = ParticleEffect::PARTICLE_COIN_PICKUP_ARROW,
    .mGlowX = -56.0f,
    .mGlowY = -66.0f,
    .mChimesOnLaunch = true,
    .mCollectSample = &SOUND_DIAMOND,
};

void Diamond::SetupReanim() {
  mPosX -= 15.0f;
  mPosY -= 15.0f;

  Reanimation *aCoinReanim = AttachLoopingReanim(ReanimationType::REANIM_DIAMOND, -3.0f, 4.0f);
  aCoinReanim->mAnimTime = RandRangeFloat(0.0f, 0.99f);
  aCoinReanim->mAnimRate = RandRangeFloat(50.0f, 80.0f);
}

void Diamond::UpdateAttachment() {
  float const aOffsetX = 18.0f - 18.0f * mScale;
  float const aOffsetY = 13.0f - 13.0f * mScale;

  AttachmentUpdateAndMove(mAttachmentID, mPosX + aOffsetX, mPosY + aOffsetY);
  AttachmentOverrideColor(mAttachmentID, GetColor());
  AttachmentOverrideScale(mAttachmentID, mScale);
}

void Diamond::DrawContent(Graphics * /*g*/) {
}

void Diamond::ScoreCoin() {
  Money::ScoreCoin();

  if (mBoard) {
    mBoard->mStats.mDiamondsCollected++;
  }
}
} // namespace Coins
