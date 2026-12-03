
#include "Common/ConstEnums.hpp"
#include "Common/Resources.hpp"
#include "Gameplay/Board.hpp"
#include "Gameplay/Challenge.hpp"
#include "Gameplay/Cutscene.hpp"
#include "Gameplay/LawnGridSize.hpp"
#include "Gameplay/ZenGarden.hpp"
#include "Graphics/ReanimationLawn.hpp"
#include "LawnApp.hpp"
#include "Objects/Coin.hpp"
#include "Objects/CoinType.hpp"
#include "Objects/GridItem.hpp"
#include "Objects/Plant.hpp"
#include "Objects/PlantDefinition.hpp"
#include "Objects/Plants/AllPlants.hpp"
#include "Objects/Projectile.hpp"
#include "Objects/Zombie.hpp"
#include "Save/PlayerInfo.hpp"
#include "SexyAppFramework/Common.hpp"
#include "System/Achievements.hpp"
#include "TodLib/Attachment.hpp"
#include "TodLib/EffectSystem.hpp"
#include "TodLib/Reanimator.hpp"
#include "TodLib/TodCommon.hpp"
#include "TodLib/TodFoley.hpp"

using namespace Sexy;

int Plant::GetIZombieSunHealthStep() const {
  return GetDefinition().mProduction.mIZombieSunHealthStep;
}

bool Plant::MakesSun() const {
  return GetDefinition().mProduction.mSunCount > 0;
}

void Plant::UpdateBowling() {
  Reanimation const *aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID);
  if (aBodyReanim && aBodyReanim->TrackExists("_ground")) {
    float aSpeed = aBodyReanim->GetTrackVelocity("_ground");
    if (HasTrait(PlantTraits::GIANT_BOWLING)) {
      aSpeed *= 2;
    }

    mX = static_cast<int>(mX - aSpeed);
    if (mX > 800) {
      Die();
    }
  }

  if (mState == PlantState::STATE_BOWLING_UP) {
    mY -= 2;
  } else if (mState == PlantState::STATE_BOWLING_DOWN) {
    mY += 2;
  }
  int const aDistToGrid = mBoard->mGrid.GridToPixelY(0, mRow) - mY;
  if (aDistToGrid < -2 || aDistToGrid > 2) {
    return;
  }

  PlantState aNewState = mState;
  if (mState == PlantState::STATE_BOWLING_UP && mRow <= 0) {
    aNewState = PlantState::STATE_BOWLING_DOWN;
  } else if (mState == PlantState::STATE_BOWLING_DOWN && mRow >= 4) {
    aNewState = PlantState::STATE_BOWLING_UP;
  }

  Zombie *aZombie = FindTargetZombie(mRow, PlantWeapon::WEAPON_PRIMARY);
  if (aZombie) {
    if (HasTrait(PlantTraits::EXPLOSIVE_BOWLING)) {
      ExplodeBowlingNut();
      return;
    }

    BowlOverZombie(aZombie);
    AwardBowlingCoins();
    if (!HasTrait(PlantTraits::GIANT_BOWLING)) {
      aNewState = PickBowlingBounce();
    }
  }

  if (aNewState == PlantState::STATE_BOWLING_UP && mRow > 0) {
    mRow--;
    mState = PlantState::STATE_BOWLING_UP;
    mRenderOrder = CalcRenderOrder();
  } else if (aNewState == PlantState::STATE_BOWLING_DOWN && mRow < MAX_GRID_SIZE_Y - 1) {
    mState = PlantState::STATE_BOWLING_DOWN;
    mRenderOrder = CalcRenderOrder();
    mRow++;
  }
}

void Plant::ExplodeBowlingNut() {
  int const aPosX = mX + mWidth / 2;
  int const aPosY = mY + mHeight / 2;
  mApp->PlayFoley(FoleyType::FOLEY_CHERRYBOMB);
  mApp->PlaySample(SOUND_BOWLINGIMPACT2);

  unsigned int const aDamageRangeFlags = GetDamageRangeFlags(PlantWeapon::WEAPON_PRIMARY) | GetBit(DamageRangeFlags::DAMAGES_DYING);
  mBoard->KillAllZombiesInRadius(mRow, aPosX, aPosY, 90, 1, true, aDamageRangeFlags);
  mApp->AddTodParticle(aPosX, aPosY, static_cast<int>(RenderLayer::RENDER_LAYER_TOP), ParticleEffect::PARTICLE_POWIE);
  mBoard->ShakeBoard(3, -4);

  Die();
}

void Plant::BowlOverZombie(Zombie *theZombie) {
  mApp->PlayFoley(FoleyType::FOLEY_BOWLINGIMPACT);
  mBoard->ShakeBoard(1, -2);

  if (HasTrait(PlantTraits::GIANT_BOWLING)) {
    theZombie->TakeDamage(1800, 0U);
    return;
  }

  mBowlingHits++;
  if (mBowlingHits >= 5) {
    mApp->mAchievements->GiveAchievement(AchievementID::ACHIEVEMENT_ROLL_SOME_HEADS);
  }

  if (theZombie->mArmor.mShieldType == ShieldType::SHIELDTYPE_DOOR && mState != PlantState::STATE_NOTREADY) {
    theZombie->TakeDamage(1800, 0U);
    return;
  }
  if (theZombie->mArmor.mShieldType != ShieldType::SHIELDTYPE_NONE) {
    theZombie->mArmor.TakeShieldDamage(*theZombie, 400, 0U);
  } else if (theZombie->mArmor.mHelmType != HelmType::HELMTYPE_NONE) {
    if (theZombie->mArmor.mHelmType == HelmType::HELMTYPE_PAIL) {
      mApp->PlayFoley(FoleyType::FOLEY_SHIELD_HIT);
    } else if (theZombie->mArmor.mHelmType == HelmType::HELMTYPE_TRAFFIC_CONE) {
      mApp->PlayFoley(FoleyType::FOLEY_PLASTIC_HIT);
    }

    theZombie->mArmor.TakeHelmDamage(*theZombie, 900, 0U);
  } else {
    theZombie->TakeDamage(1800, 0U);
  }
}

// Wall-nuts earn more the more zombies they hit; mLaunchCounter counts the hits.
void Plant::AwardBowlingCoins() {
  if ((mApp->IsFirstTimeAdventureMode() && mApp->mPlayerInfo->GetLevel() <= 10) || !Is<Plants::Wallnut>()) {
    return;
  }

  mLaunchCounter++;
  if (mLaunchCounter < 2) {
    return;
  }

  int const aPosX = mX + mWidth / 2;
  int const aPosY = mY + mHeight / 2;
  mApp->PlayFoley(FoleyType::FOLEY_SPAWN_SUN);
  if (mLaunchCounter >= 5) {
    mBoard->AddCoin(aPosX, aPosY, CoinType::Of<Coins::Gold>(), CoinMotion::COIN_MOTION_COIN);
    return;
  }

  int const aNumCoins = mLaunchCounter - 1;
  for (int i = 0; i < aNumCoins; i++) {
    mBoard->AddCoin(aPosX - 5 * (aNumCoins - 1) + 10 * i, aPosY, CoinType::Of<Coins::Silver>(), CoinMotion::COIN_MOTION_COIN);
  }
}

PlantState Plant::PickBowlingBounce() {
  if (mRow == 4 || mState == PlantState::STATE_BOWLING_DOWN) {
    return PlantState::STATE_BOWLING_UP;
  }
  if (mRow == 0 || mState == PlantState::STATE_BOWLING_UP) {
    return PlantState::STATE_BOWLING_DOWN;
  }
  return (Sexy::Rand(2) != 0) ? PlantState::STATE_BOWLING_UP : PlantState::STATE_BOWLING_DOWN;
}
