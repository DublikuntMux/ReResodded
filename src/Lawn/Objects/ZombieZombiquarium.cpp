#include <algorithm>
#include <cmath>
#include <numbers>

#include "Common/ConstEnums.hpp"
#include "Common/Resources.hpp"
#include "Gameplay/Board.hpp"
#include "Gameplay/Challenge.hpp"
#include "Gameplay/Cutscene.hpp"
#include "LawnApp.hpp"
#include "Objects/CoinType.hpp"
#include "Objects/GridItem.hpp"
#include "Objects/LawnMower.hpp"
#include "Objects/Plant.hpp"
#include "Objects/Projectile.hpp"
#include "Objects/Zombie.hpp"
#include "SexyAppFramework/Common.hpp"
#include "System/Achievements.hpp"
#include "System/Music.hpp"
#include "TodLib/Attachment.hpp"
#include "TodLib/Reanimator.hpp"
#include "TodLib/TodCommon.hpp"
#include "TodLib/TodFoley.hpp"
#include "Widget/AlmanacDialog.hpp"
#include "Widget/ZombatarWidget.hpp"

using namespace Sexy;

bool Zombie::ZombiquariumFindClosestBrain() {
  if (mBoard->mCompletion.HasLevelAwardDropped() || mBodyHealth > 150) {
    return false;
  }

  GridItem *aBrainClosest = nullptr;
  float aDistanceClosest = 0.0f;
  for (GridItem *aGridItem : mBoard->GridItems()) {
    if (aGridItem->mGridItemType == GridItemType::GRIDITEM_BRAIN && aGridItem->mGridItemCounter >= 15) {
      float const aDistance =
          Distance2D(aGridItem->mPosX + 15.0f, aGridItem->mPosY + 15.0f, mPosX + 50.0f, mPosY + 40.0f);
      if (aBrainClosest == nullptr || aDistance < aDistanceClosest) {
        aDistanceClosest = aDistance;
        aBrainClosest = aGridItem;
      }
    }
  }

  if (aBrainClosest) {
    if (aDistanceClosest < 50.0f) {
      aBrainClosest->GridItemDie();
      mApp->PlayFoley(FoleyType::FOLEY_SLURP);

      mBodyHealth += 200;
      mBodyHealth = std::min(mBodyHealth, mBodyMaxHealth);

      PlayZombieReanim("anim_aquarium_bite", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 10, 24.0f);
      mZombiePhase = ZombiePhase::PHASE_ZOMBIQUARIUM_BITE;
      mPhaseCounter = 200;
      return false;
    }

    float const aRangeY = aBrainClosest->mPosY + 15.0f - (mPosY + 40.0f);
    float const aRangeX = aBrainClosest->mPosX + 15.0f - (mPosX + 50.0f);
    mVelZ = std::atan2(aRangeY, aRangeX);
    if (mVelZ < 0.0f) {
      mVelZ += std::numbers::pi_v<float> * 2.0f;
    }

    mZombiePhase = ZombiePhase::PHASE_ZOMBIQUARIUM_ACCEL;
    return true;
  }

  return false;
}

void Zombie::UpdateZombiquarium() {
  if (IsDeadOrDying()) {
    return;
  }

  Reanimation *aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID);
  if (mZombiePhase == ZombiePhase::PHASE_ZOMBIQUARIUM_BITE) {
    if (aBodyReanim->mLoopCount > 0) {
      float const aAnimRate = RandRangeFloat(8.0f, 10.0f);
      PlayZombieReanim("anim_aquarium_swim", ReanimLoopType::REANIM_LOOP, 20, aAnimRate);

      mZombiePhase = ZombiePhase::PHASE_ZOMBIQUARIUM_DRIFT;
      mPhaseCounter = 100;
    }
  } else if (!ZombiquariumFindClosestBrain() && mPhaseCounter == 0) {
    int const aPhaseHit = Rand(7);
    if (aPhaseHit <= 4) {
      mZombiePhase = ZombiePhase::PHASE_ZOMBIQUARIUM_ACCEL;
      mVelZ = RandRangeFloat(0.0f, std::numbers::pi_v<float> * 2.0f);
      mPhaseCounter = RandRangeInt(300, 1000);
      aBodyReanim->mAnimRate = RandRangeFloat(15.0f, 20.0f);
    } else if (aPhaseHit == 5) {
      mZombiePhase = ZombiePhase::PHASE_ZOMBIQUARIUM_BACK_AND_FORTH;
      mVelZ = 0.0f;
      mPhaseCounter = RandRangeInt(300, 1000);
      aBodyReanim->mAnimRate = RandRangeFloat(15.0f, 20.0f);
    } else {
      mZombiePhase = ZombiePhase::PHASE_ZOMBIQUARIUM_BACK_AND_FORTH;
      mVelZ = std::numbers::pi_v<float>;
      mPhaseCounter = RandRangeInt(300, 1000);
      aBodyReanim->mAnimRate = RandRangeFloat(15.0f, 20.0f);
    }
  }

  float aVelX = std::cos(mVelZ);
  float aVelY = std::sin(mVelZ);
  bool const aIsOutOfBounds =
      (mPosX < 0.0f && aVelX < 0.0f) || (mPosX > 680.0f && aVelX > 0.0f) ||
      (mPosY < 100.0f && aVelY < 0.0f) || (mPosY > 400.0f && aVelY > 0.0f);

  float aMaxSpeed = 0.5f;
  if (aIsOutOfBounds) {
    aMaxSpeed = mVelX * 0.3f;
    mPhaseCounter = std::min(100, mPhaseCounter);
  } else if (mZombiePhase == ZombiePhase::PHASE_ZOMBIQUARIUM_ACCEL) {
    aMaxSpeed = 0.5f;
  } else if (mZombiePhase == ZombiePhase::PHASE_ZOMBIQUARIUM_BACK_AND_FORTH) {
    if (mPosX < 200.0f && aVelX < 0.0f) {
      mVelZ = 0.0f;
    }

    if (mPosX > 550.0f && aVelX > 0.0f) {
      mVelZ = std::numbers::pi_v<float>;
    }

    aMaxSpeed = 0.3f;
  } else if (mZombiePhase == ZombiePhase::PHASE_ZOMBIQUARIUM_DRIFT ||
             mZombiePhase == ZombiePhase::PHASE_ZOMBIQUARIUM_BITE) {
    aMaxSpeed = 0.05f;
  }

  mVelX = std::min(aMaxSpeed, mVelX + 0.01f);
  aVelX *= mVelX;
  aVelY *= mVelX;
  mPosX += aVelX;
  mPosY += aVelY;

  if (!mBoard->mCompletion.HasLevelAwardDropped()) {
    UpdateZombiquariumHunger();
  }
}

// Zombies in the aquarium make sun and starve unless they are fed.
void Zombie::UpdateZombiquariumHunger() {
  if (mSummonCounter > 0) {
    mSummonCounter--;
    if (mSummonCounter == 0) {
      mApp->PlayFoley(FoleyType::FOLEY_SPAWN_SUN);
      mBoard->AddCoin(mX + 50, mY + 40, CoinType::Of<Coins::Sun>(), CoinMotion::COIN_MOTION_FROM_PLANT);
      mSummonCounter = RandRangeInt(1000, 1500);
    }
  }

  if (mZombieAge % 100 == 0) {
    TakeDamage(10, GetBit(DamageFlags::DAMAGE_DOESNT_CAUSE_FLASH));
    if (IsDeadOrDying()) {
      mApp->PlaySample(SOUND_ZOMBAQUARIUM_DIE);
    }
  }
}
