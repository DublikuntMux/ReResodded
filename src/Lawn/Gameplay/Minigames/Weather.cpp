#include "Gameplay/Minigames/Weather.hpp"

#include <cstdint>

#include "Common/ConstEnums.hpp"
#include "Common/GameConstants.hpp"
#include "Common/LawnCommon.hpp"
#include "Common/Resources.hpp"
#include "Gameplay/Board.hpp"
#include "Gameplay/Challenge.hpp"
#include "Gameplay/Cutscene.hpp"
#include "Gameplay/GameModes.hpp"
#include "Gameplay/MessageWidget.hpp"
#include "Gameplay/ToolTipWidget.hpp"
#include "Gameplay/ZenGarden.hpp"
#include "LawnApp.hpp"
#include "Objects/Coin.hpp"
#include "Objects/Coins/UsableSeedPacket.hpp"
#include "Objects/GridItem.hpp"
#include "Objects/LawnMower.hpp"
#include "Objects/Plant.hpp"
#include "Objects/PlantType.hpp"
#include "Objects/Projectile.hpp"
#include "Objects/Zombie.hpp"
#include "Objects/ZombieType.hpp"
#include "SexyAppFramework/Common.hpp"
#include "SexyAppFramework/Font.hpp"
#include "SexyAppFramework/WidgetManager.hpp"
#include "System/Achievements.hpp"
#include "System/Music.hpp"
#include "TodLib/Reanimator.hpp"
#include "TodLib/TodCommon.hpp"
#include "TodLib/TodFoley.hpp"
#include "TodLib/TodParticle.hpp"
#include "Widget/GameButton.hpp"
#include "Widget/StoreScreen.hpp"

using namespace Sexy;

namespace {
// lowbias32 integer hash (Chris Wellons).
uint32_t HashFrame(uint32_t theValue) {
  theValue ^= theValue >> 16U;
  theValue *= 0x7feb352dU;
  theValue ^= theValue >> 15U;
  theValue *= 0x846ca68bU;
  theValue ^= theValue >> 16U;
  return theValue;
}
} // namespace

void Weather::Update() {
  if (mApp->mGameMode != GameMode::GAMEMODE_CHALLENGE_RAINING_SEEDS) {
    return;
  }

  if (mBoard->mCompletion.HasLevelAwardDropped() || --mChallenge->mChallengeStateCounter != 0) {
    return;
  }

  mChallenge->mChallengeStateCounter = RandRangeInt(500, 999);

  auto *aCoin = mBoard->AddCoin<Coins::UsableSeedPacket>(RandRangeInt(100, 649), 60, CoinMotion::COIN_MOTION_FROM_SKY_SLOW);
  if (aCoin == nullptr) {
    return;
  }

  SeedType aSeedType;
  do {
    aSeedType = SeedType::FromIndex(Rand(mApp->GetSeedsAvailable()));
  } while ((mBoard->SeedNotRecommendedForLevel(aSeedType) != 0u) || !mApp->SeedTypeAvailable(aSeedType) ||
           Plant::IsUpgrade(aSeedType) || aSeedType == SeedType::Of<Plants::Sunflower>() || aSeedType == SeedType::Of<Plants::TwinSunflower>() ||
           aSeedType == SeedType::Of<Plants::CoffeeBean>() || aSeedType == SeedType::Of<Plants::UmbrellaLeaf>() || aSeedType == SeedType::Of<Plants::SunShroom>() ||
           aSeedType == SeedType::Of<Plants::Imitater>());
  if (Rand(100) < TodAnimateCurve(0, 18, mBoard->CountPlantByType(SeedType::Of<Plants::LilyPad>()), 30, 1, TodCurves::CURVE_LINEAR)) {
    aSeedType = SeedType::Of<Plants::LilyPad>();
  }

  aCoin->mUsableSeedType = aSeedType;
}

void Weather::UpdateStorm() {
  if (mBoard->mPaused) {
    if (mChallenge->mChallengeStateCounter == 1) {
      return;
    }

    if (mChallenge->mChallengeStateCounter == 150 && mChallenge->mChallengeState == ChallengeState::STATECHALLENGE_STORM_FLASH_1) {
      mChallenge->mChallengeStateCounter = 1;
      return;
    }
  }

  mChallenge->mChallengeStateCounter--;
  if ((mChallenge->mChallengeStateCounter == 300 &&
       (mChallenge->mChallengeState == ChallengeState::STATECHALLENGE_STORM_FLASH_1 || mChallenge->mChallengeState == ChallengeState::STATECHALLENGE_STORM_FLASH_2)) ||
      (mChallenge->mChallengeStateCounter == 150 &&
       (mChallenge->mChallengeState == ChallengeState::STATECHALLENGE_STORM_FLASH_1 || mChallenge->mChallengeState == ChallengeState::STATECHALLENGE_STORM_FLASH_3))) {
    mApp->PlayFoley(FoleyType::FOLEY_THUNDER);
  }
  if (mChallenge->mChallengeStateCounter > 0) {
    return;
  }

  if (mApp->mGameScene == GameScenes::SCENE_ZOMBIES_WON) {
    mChallenge->mChallengeStateCounter = STORM_FLASH_TIME + RandRangeInt(-50, 50);
    mChallenge->mChallengeState = ChallengeState::STATECHALLENGE_STORM_FLASH_3;
    return;
  }
  if (mApp->mGameScene != GameScenes::SCENE_PLAYING) {
    mChallenge->mChallengeState = ChallengeState::STATECHALLENGE_NORMAL;
    mChallenge->mChallengeStateCounter = 0;
    return;
  }

  // 判断是否存在雪人僵尸，存在则状态倒计时从 350~450 随机
  if (mBoard->CountZombieByType(ZombieType::Of<Zombies::Yeti>()) != 0) {
    mChallenge->mChallengeStateCounter = STORM_FLASH_TIME + RandRangeInt(200, 300);
  } else {
    int const aMaxDur = (Sexy::Rand(2) != 0) ? 400 : 750;
    mChallenge->mChallengeStateCounter = STORM_FLASH_TIME + RandRangeInt(300, aMaxDur);
  }

  mChallenge->mChallengeState =
      static_cast<ChallengeState>(RandRangeInt(static_cast<int>(ChallengeState::STATECHALLENGE_STORM_FLASH_1), static_cast<int>(ChallengeState::STATECHALLENGE_STORM_FLASH_3)));
}

void Weather::DrawStormFlash(Graphics *g, int theTime, int theMaxAmount) {
  // Flicker changes every 6 frames. A stateless hash avoids seeding a whole Mersenne Twister per frame.
  int const aFlicker = static_cast<int>(HashFrame(static_cast<uint32_t>(mBoard->mMainCounter / 6)) % 64) - 32;
  int const aDarkness = TodAnimateCurve(150, 0, theTime, 255 - theMaxAmount, 255, TodCurves::CURVE_LINEAR) + aFlicker;
  g->SetColor(Color(0, 0, 0, ClampInt(aDarkness, 0, 255)));
  g->FillRect(-1000, -1000, 2800, 2600);

  g->SetColor(Color(255, 255, 255, TodAnimateCurve(150, 75, theTime, theMaxAmount, 0, TodCurves::CURVE_LINEAR)));
  g->FillRect(-1000, -1000, 2800, 2600);
}

void Weather::Draw(Graphics *g) {
  if (mApp->HasTrait(GameModeTraits::RAIN)) {
    DrawRain(g);
  }

  if (mApp->IsStormyNightLevel()) {
    DrawStorm(g);
  }
}

void Weather::DrawRain(Graphics *g) {
  if (mBoard->mCutScene->IsBeforePreloading()) {
    return;
  }

  int const aBoardOffsetX = (mBoard->mX > 0) ? ((mBoard->mX + 100) / 100 * -100) : (mBoard->mX / 100 * -100);
  const int aRainW = Sexy::IMAGE_RAIN->GetWidth();
  const int aRainH = Sexy::IMAGE_RAIN->GetHeight();
  const int aVisLeft = mApp->mScreenBounds.mX - mBoard->mX;
  const int aVisRight = aVisLeft + mApp->mScreenBounds.mWidth;
  const int aSideTiles = (mApp->mSideWidth + 99) / 100;

  int const aTime = mBoard->mEffectCounter;
  int const aTimeOffsetXEst = TodAnimateCurve(0, 100, aTime % 100, 0, -100, TodCurves::CURVE_LINEAR);
  int const aTimeOffsetYEst = TodAnimateCurve(0, 20, aTime % 20, -100, 0, TodCurves::CURVE_LINEAR);
  for (int aHorCnt = 9 + aSideTiles; aHorCnt > -aSideTiles; aHorCnt--) {
    int const aImageX = aTimeOffsetXEst + 100 * aHorCnt + aBoardOffsetX;
    if (aImageX + aRainW <= aVisLeft || aImageX >= aVisRight) {
      continue;
    }
    for (int aVerCnt = 7; aVerCnt > 0; aVerCnt--) {
      int const aImageY = aTimeOffsetYEst + 100 * aVerCnt;
      if (aImageY + aRainH <= 0 || aImageY >= BOARD_HEIGHT) {
        continue;
      }
      g->DrawImage(Sexy::IMAGE_RAIN, aImageX, aImageY);
    }
  }

  constexpr float RAIN_SCALE_CLS = 1.5f;
  const float aScaledW = aRainW * RAIN_SCALE_CLS;
  const float aScaledH = aRainH * RAIN_SCALE_CLS;
  auto const aTimeOffsetXCls = static_cast<float>(TodAnimateCurve(0, 161, aTime % 161, 0, -100, TodCurves::CURVE_LINEAR));
  auto const aTimeOffsetYCls = static_cast<float>(TodAnimateCurve(0, 33, aTime % 33, -100, 0, TodCurves::CURVE_LINEAR));
  for (int aHorCnt = -aSideTiles; aHorCnt < 9 + aSideTiles; aHorCnt++) {
    float const aImageClsX = (aHorCnt * 100 + aTimeOffsetXCls) * RAIN_SCALE_CLS + aBoardOffsetX;
    if (aImageClsX + aScaledW <= aVisLeft || aImageClsX >= aVisRight) {
      continue;
    }
    for (int aVerCnt = 0; aVerCnt < 7; aVerCnt++) {
      float const aImageClsY = (aVerCnt * 100 + aTimeOffsetYCls) * RAIN_SCALE_CLS;
      if (aImageClsY + aScaledH <= 0.0f || aImageClsY >= static_cast<float>(BOARD_HEIGHT)) {
        continue;
      }
      TodDrawImageScaledF(g, Sexy::IMAGE_RAIN, aImageClsX, aImageClsY, RAIN_SCALE_CLS, RAIN_SCALE_CLS);
    }
  }
}

void Weather::DrawStorm(Graphics *g) {
  if (mChallenge->mChallengeState == ChallengeState::STATECHALLENGE_STORM_FLASH_1 && mChallenge->mChallengeStateCounter < 300) {
    if (mChallenge->mChallengeStateCounter > STORM_FLASH_TIME) {
      DrawStormFlash(g, mChallenge->mChallengeStateCounter - STORM_FLASH_TIME, 255);
    } else {
      DrawStormFlash(g, mChallenge->mChallengeStateCounter, 92);
    }
  } else if (mChallenge->mChallengeState == ChallengeState::STATECHALLENGE_STORM_FLASH_2 && mChallenge->mChallengeStateCounter < 300) {
    DrawStormFlash(g, mChallenge->mChallengeStateCounter / 2, 255);
  } else if (mChallenge->mChallengeState == ChallengeState::STATECHALLENGE_STORM_FLASH_3 && mChallenge->mChallengeStateCounter < 150) {
    DrawStormFlash(g, mChallenge->mChallengeStateCounter, 255);
  } else {
    g->SetColor(Color::BLACK);
    g->FillRect(-1000, -1000, BOARD_WIDTH + 2000, BOARD_HEIGHT + 2000);
  }
}

void Weather::UpdateRain() {
  mRainCounter--;
  if (mRainCounter < 0 && !mBoard->mCutScene->IsBeforePreloading()) {
    float aPosX = RandRangeFloat(40.0f, 740.0f);
    float aPosY = RandRangeFloat(90.0f, 240.0f);
    Reanimation *aSplashReanim = mApp->AddReanimation(aPosX, aPosY, static_cast<int>(RenderLayer::RENDER_LAYER_GROUND), ReanimationType::REANIM_RAIN_SPLASH);
    aSplashReanim->mColorOverride = Color(255, 255, 255, RandRangeInt(100, 200));
    float aScale = RandRangeFloat(0.7f, 1.2f);
    aSplashReanim->OverrideScale(aScale, aScale);

    aPosX = RandRangeFloat(40.0f, 740.0f);
    aPosY = RandRangeFloat(290.0f, 410.0f);
    mApp->AddReanimation(aPosX, aPosY, static_cast<int>(RenderLayer::RENDER_LAYER_GROUND), ReanimationType::REANIM_RAIN_CIRCLE);
    aSplashReanim->mColorOverride = Color(255, 255, 255, RandRangeInt(50, 150));
    aScale = RandRangeFloat(0.7f, 1.1f);
    aSplashReanim->OverrideScale(aScale, aScale);

    aPosX = RandRangeFloat(40.0f, 740.0f);
    aPosY = RandRangeFloat(450.0f, 580.0f);
    mApp->AddReanimation(aPosX, aPosY, static_cast<int>(RenderLayer::RENDER_LAYER_GROUND), ReanimationType::REANIM_RAIN_SPLASH);
    aSplashReanim->mColorOverride = Color(255, 255, 255, RandRangeInt(100, 200));
    aScale = RandRangeFloat(0.7f, 1.2f);
    aSplashReanim->OverrideScale(aScale, aScale);

    mRainCounter = RandRangeInt(10, 20);
  }
}

void Weather::InitLevel() {
  mChallenge->mChallengeStateCounter = 100;
  mApp->PlayFoley(FoleyType::FOLEY_RAIN);
  if (mApp->IsStormyNightLevel()) {
    mChallenge->mChallengeState = ChallengeState::STATECHALLENGE_STORM_FLASH_2;
  }
}

void Weather::StartLevel() {
  if (mApp->IsStormyNightLevel()) {
    mChallenge->mChallengeState = ChallengeState::STATECHALLENGE_STORM_FLASH_1;
    mChallenge->mChallengeStateCounter = 400;
  }
}
