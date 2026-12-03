#include "Objects/Plants/Producers.hpp"

#include <algorithm>

#include "Common/ConstEnums.hpp"
#include "Gameplay/Board.hpp"
#include "Gameplay/Challenge.hpp"
#include "Gameplay/GameModes.hpp"
#include "LawnApp.hpp"
#include "Objects/CoinType.hpp"
#include "Objects/Plant.hpp"
#include "Objects/PlantDefinition.hpp"
#include "Objects/PlantType.hpp"
#include "SexyAppFramework/Common.hpp"
#include "TodLib/Reanimator.hpp"
#include "TodLib/TodCommon.hpp"
#include "TodLib/TodDebug.hpp"
#include "TodLib/TodFoley.hpp"

using namespace Sexy;

namespace Plants {
void Producer::UpdateBehavior() {
  if (!IsInPlay() || mApp->HasTrait(GameModeTraits::I_ZOMBIE | GameModeTraits::SCRIPTED_CUTSCENE)) {
    return;
  }

  if (mBoard->mCompletion.HasLevelAwardDropped()) {
    return;
  }

  const auto &aProduction = GetDefinition().mProduction;
  if (aProduction.mProducesCoins && mBoard->mWaves.mCurrentWave == mBoard->mWaves.mNumWaves) {
    if (mState != PlantState::STATE_MARIGOLD_ENDING) {
      mState = PlantState::STATE_MARIGOLD_ENDING;
      mStateCountdown = 6000;
    } else if (mStateCountdown <= 0) {
      return;
    }
  }

  if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_LAST_STAND &&
      mBoard->mChallenge->mChallengeState != ChallengeState::STATECHALLENGE_LAST_STAND_ONSLAUGHT) {
    return;
  }

  mLaunchCounter--;
  if (mLaunchCounter <= 100) {
    int const aFlashCountdown = TodAnimateCurve(100, 0, mLaunchCounter, 0, 100, TodCurves::CURVE_LINEAR);
    mEatenFlashCountdown = std::max(mEatenFlashCountdown, aFlashCountdown);
  }
  if (mLaunchCounter <= 0) {
    mLaunchCounter = RandRangeInt(mLaunchRate - 150, mLaunchRate);
    mApp->PlayFoley(FoleyType::FOLEY_SPAWN_SUN);

    for (int i = 0; i < aProduction.mSunCount; i++) {
      mBoard->AddCoin(mX, mY, GetSunType(), CoinMotion::COIN_MOTION_FROM_PLANT);
    }
    if (aProduction.mProducesCoins) {
      mBoard->AddCoin(mX, mY, (Sexy::Rand(100) < 10) ? CoinType::Of<Coins::Gold>() : CoinType::Of<Coins::Silver>(),
                      CoinMotion::COIN_MOTION_COIN);
    }
    if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_BIG_TIME && aProduction.mBigTimeBonus) {
      CoinMotion const aMotion = aProduction.mProducesCoins ? CoinMotion::COIN_MOTION_COIN : CoinMotion::COIN_MOTION_FROM_PLANT;
      mBoard->AddCoin(mX, mY, aProduction.mBigTimeBonus, aMotion);
    }
  }
}

constinit const PlantDefinition Sunflower::DEFINITION = {
    .mReanimationType = ReanimationType::REANIM_SUNFLOWER,
    .mPacketIndex = 1,
    .mSeedCost = 50,
    .mRefreshTime = 750,
    .mLaunchRate = 2500,
    .mPlantName = "SUNFLOWER",
    .mTraits = PlantTraits::BIG_TIME_GROWTH,
    .mProduction = {.mSunCount = 1, .mBigTimeBonus = CoinType::Of<Coins::Sun>(), .mIZombieSunHealthStep = 40},
    .mPotOffset = {.mScaleFix = -8.0f},
};

constinit const PlantDefinition TwinSunflower::DEFINITION = {
    .mReanimationType = ReanimationType::REANIM_TWIN_SUNFLOWER,
    .mPacketIndex = 1,
    .mSeedCost = 150,
    .mRefreshTime = 5000,
    .mLaunchRate = 2500,
    .mPlantName = "TWIN_SUNFLOWER",
    .mTraits = PlantTraits::UPGRADE,
    .mUpgrade = PlantUpgrade{
        .mBase = SeedType::Of<Sunflower>(),
        .mWarning = "[REQUIRES_SUNFLOWER]",
        .mNeedsAdvice = AdviceType::ADVICE_PLANT_NEEDS_SUNFLOWER,
        .mNeedsText = "[ADVICE_PLANT_NEEDS_SUNFLOWER]",
        .mOnlyOnAdvice = AdviceType::ADVICE_PLANT_ONLY_ON_SUNFLOWER,
        .mOnlyOnText = "[ADVICE_ONLY_ON_SUNFLOWER]",
    },
    .mProduction = {.mSunCount = 2},
    .mPacketLayout = {0.45f, 7.0f, 14.0f},
    .mPacketPicture = 6,
};

constinit const PlantDefinition SunShroom::DEFINITION = {
    .mReanimationType = ReanimationType::REANIM_SUNSHROOM,
    .mPacketIndex = 7,
    .mSeedCost = 25,
    .mRefreshTime = 750,
    .mLaunchRate = 2500,
    .mPlantName = "SUN_SHROOM",
    .mTraits = PlantTraits::NOCTURNAL | PlantTraits::SKIPS_ZOMBIE_PEA_COLLISION | PlantTraits::BIG_SLEEP_PREVIEW,
    .mProduction = {.mSunCount = 1},
    .mShadow = {.mOffsetY = 42.0f},
    .mPotOffset = {.mScaleFix = -4.0f},
};

void SunShroom::Setup(Reanimation *theBodyReanim) {
  TOD_ASSERT(theBodyReanim);

  theBodyReanim->mFrameBasePose = 6;

  if (IsInPlay()) {
    mX += Sexy::Rand(10) - 5;
    mY += Sexy::Rand(10) - 5;
  } else if (mIsAsleep) {
    theBodyReanim->SetFramesForLayer("anim_bigsleep");
  } else {
    theBodyReanim->SetFramesForLayer("anim_bigidle");
  }

  mState = PlantState::STATE_SUNSHROOM_SMALL;
  mStateCountdown = 12000;
}

void SunShroom::UpdateBehavior() {
  Reanimation const *aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
  if (mState == PlantState::STATE_SUNSHROOM_SMALL) {
    if (mStateCountdown == 0) {
      PlayBodyReanim("anim_grow", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 10, 12.0f);
      mState = PlantState::STATE_SUNSHROOM_GROWING;
      mApp->PlayFoley(FoleyType::FOLEY_PLANTGROW);
    }

    Producer::UpdateBehavior();
  } else if (mState == PlantState::STATE_SUNSHROOM_GROWING) {
    if (aBodyReanim->mLoopCount > 0) {
      PlayBodyReanim("anim_bigidle", ReanimLoopType::REANIM_LOOP, 10, RandRangeFloat(12.0f, 15.0f));
      mState = PlantState::STATE_SUNSHROOM_BIG;
    }
  } else {
    Producer::UpdateBehavior();
  }
}

constinit const PlantDefinition Marigold::DEFINITION = {
    .mReanimationType = ReanimationType::REANIM_MARIGOLD,
    .mPacketIndex = 24,
    .mSeedCost = 50,
    .mRefreshTime = 3000,
    .mLaunchRate = 2500,
    .mPlantName = "MARIGOLD",
    .mTraits = PlantTraits::BIG_TIME_GROWTH | PlantTraits::FAST_GARDEN_IDLE,
    .mProduction = {.mProducesCoins = true, .mBigTimeBonus = CoinType::Of<Coins::Silver>()},
    .mPotOffset = {.mScaleFix = -8.0f},
};

void Marigold::Setup(Reanimation *theBodyReanim) {
  TOD_ASSERT(theBodyReanim);
  theBodyReanim->mAnimRate = RandRangeFloat(15.0f, 20.0f);
}

CoinType Producer::GetSunType() const {
  return CoinType::Of<Coins::Sun>();
}

Plant::BlinkAnim TwinSunflower::PickBlinkAnim(Reanimation *theReanimBody) {
  if (Rand(2) == 0) {
    return {"anim_blink", "anim_face", theReanimBody};
  }
  return {"anim_blink2", "anim_face2", theReanimBody};
}

CoinType SunShroom::GetSunType() const {
  return mState == PlantState::STATE_SUNSHROOM_SMALL ? CoinType::Of<Coins::SmallSun>() : CoinType::Of<Coins::Sun>();
}

PlantShadow SunShroom::GetShadow() {
  PlantShadow aShadow = Plant::GetShadow();
  if (mState == PlantState::STATE_SUNSHROOM_SMALL) {
    aShadow.mScale = 0.5f;
  } else if (mState == PlantState::STATE_SUNSHROOM_GROWING) {
    aShadow.mScale = 0.5f + 0.5f * mApp->ReanimationGet(mBodyReanimID)->mAnimTime;
  }
  return aShadow;
}
} // namespace Plants
