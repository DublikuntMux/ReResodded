#include "Objects/Plants/Lobbers.hpp"

#include <algorithm>

#include "Common/ConstEnums.hpp"
#include "Gameplay/Board.hpp"
#include "LawnApp.hpp"
#include "Objects/Plant.hpp"
#include "Objects/PlantDefinition.hpp"
#include "Objects/PlantType.hpp"
#include "Objects/Projectile.hpp"
#include "Objects/ProjectileType.hpp"
#include "Objects/Projectiles/LobbedProjectiles.hpp"
#include "Objects/Zombie.hpp"
#include "Objects/Zombies/AllZombies.hpp"
#include "SexyAppFramework/Color.hpp"
#include "SexyAppFramework/Common.hpp"
#include "SexyAppFramework/Point.hpp"
#include "SexyAppFramework/Rect.hpp"
#include "TodLib/Reanimator.hpp"
#include "TodLib/TodCommon.hpp"
#include "TodLib/TodDebug.hpp"
#include "TodLib/TodFoley.hpp"

using namespace Sexy;

namespace Plants {
void Lobber::LaunchProjectile(Projectile &theProjectile, Point theOrigin, Zombie *theTargetZombie, int /*theRow*/, PlantWeapon /*thePlantWeapon*/) {
  float aRangeX = 0.0f;
  float aRangeY = 0.0f;
  if (theTargetZombie) {
    Rect const aZombieRect = theTargetZombie->GetZombieRect();
    aRangeX = theTargetZombie->ZombieTargetLeadX(50.0f) - theOrigin.mX - 30.0f;
    aRangeY = aZombieRect.mY - theOrigin.mY;

    if (theTargetZombie->mZombiePhase == ZombiePhase::PHASE_DOLPHIN_RIDING) {
      aRangeX -= 60.0f;
    }
    if (theTargetZombie->Is<Zombies::Pogo>() && theTargetZombie->mHasObject) {
      aRangeX -= 60.0f;
    }
    if (theTargetZombie->mZombiePhase == ZombiePhase::PHASE_SNORKEL_WALKING_IN_POOL) {
      aRangeX -= 40.0f;
    }
    if (theTargetZombie->Is<Zombies::Boss>()) {
      aRangeY = mBoard->mGrid.GridToPixelY(8, mRow) - theOrigin.mY;
    }
  } else {
    aRangeX = 700.0f - theOrigin.mX;
    aRangeY = 0.0f;
  }
  aRangeX = std::max(aRangeX, 40.0f);

  theProjectile.mMotionType = ProjectileMotion::MOTION_LOBBED;
  theProjectile.mVelX = aRangeX / 120.0f;
  theProjectile.mVelY = 0.0f;
  theProjectile.mVelZ = aRangeY / 120.0f - 7.0f;
  theProjectile.mAccZ = 0.115f;
}

constinit const PlantDefinition CabbagePult::DEFINITION = {
    .mReanimationType = ReanimationType::REANIM_CABBAGEPULT,
    .mPacketIndex = 13,
    .mSeedCost = 100,
    .mRefreshTime = 750,
    .mIsShooter = true,
    .mLaunchRate = 300,
    .mPlantName = "CABBAGE_PULT",
    .mShotTiming = {.mBodyCounter = 32},
    .mDamageRanges = DAMAGES_LOBBED_AT,
    .mShot = PlantShot{ProjectileType::Of<Projectiles::Cabbage>(), 5, -12},
    .mShadow = {.mOffsetY = 47.0f},
    .mPotOffset = {.mScaleFix = -8.0f},
    .mPacketLayout = {0.4f, 15.0f, 14.0f},
    .mPacketPicture = 8,
};

constinit const PlantDefinition MelonPult::DEFINITION = {
    .mReanimationType = ReanimationType::REANIM_MELONPULT,
    .mPacketIndex = 14,
    .mSeedCost = 300,
    .mRefreshTime = 750,
    .mIsShooter = true,
    .mLaunchRate = 300,
    .mPlantName = "MELON_PULT",
    .mShotTiming = {.mBodyCounter = 36},
    .mDamageRanges = DAMAGES_LOBBED_AT,
    .mShot = PlantShot{ProjectileType::Of<Projectiles::Melon>(), 25, -46},
    .mShadow = {.mOffsetY = 47.0f},
    .mPotOffset = {.mScaleFix = -8.0f},
    .mPacketLayout = {0.35f, 18.0f, 19.0f},
    .mPacketPicture = 10,
};

constinit const PlantDefinition WinterMelon::DEFINITION = {
    .mReanimationType = ReanimationType::REANIM_WINTER_MELON,
    .mPacketIndex = 27,
    .mSeedCost = 200,
    .mRefreshTime = 5000,
    .mIsShooter = true,
    .mLaunchRate = 300,
    .mPlantName = "WINTER_MELON",
    .mTraits = PlantTraits::UPGRADE,
    .mUpgrade = PlantUpgrade{
        .mBase = SeedType::Of<MelonPult>(),
        .mWarning = "[REQUIRES_MELONPULT]",
        .mNeedsAdvice = AdviceType::ADVICE_PLANT_NEEDS_MELONPULT,
        .mNeedsText = "[ADVICE_PLANT_NEEDS_MELONPULT]",
        .mOnlyOnAdvice = AdviceType::ADVICE_PLANT_ONLY_ON_MELONPULT,
        .mOnlyOnText = "[ADVICE_ONLY_ON_MELONPULT]",
    },
    .mShotTiming = {.mBodyCounter = 36},
    .mDamageRanges = DAMAGES_LOBBED_AT,
    .mShot = PlantShot{ProjectileType::Of<Projectiles::WinterMelon>(), 25, -46, false, FoleyType::FOLEY_SNOW_PEA_SPARKLES},
    .mShadow = {.mOffsetY = 47.0f},
    .mPacketLayout = {0.35f, 18.0f, 19.0f},
    .mPacketPicture = 11,
};

constinit const PlantDefinition KernelPult::DEFINITION = {
    .mReanimationType = ReanimationType::REANIM_KERNELPULT,
    .mPacketIndex = 13,
    .mSeedCost = 100,
    .mRefreshTime = 750,
    .mIsShooter = true,
    .mLaunchRate = 300,
    .mPlantName = "KERNEL_PULT",
    .mShotTiming = {.mBodyCounter = 30},
    .mDamageRanges = DAMAGES_LOBBED_AT,
    .mShot = PlantShot{ProjectileType::Of<Projectiles::Kernel>(), 19, -37},
    .mSecondaryShot = PlantShot{ProjectileType::Of<Projectiles::Butter>(), 12, -56},
    .mShadow = {.mOffsetX = 0.0f, .mOffsetY = 47.0f},
    .mPacketLayout = {0.4f, 13.0f, 14.0f},
    .mPacketPicture = 9,
};

void KernelPult::Setup(Reanimation *theBodyReanim) {
  TOD_ASSERT(theBodyReanim);
  theBodyReanim->AssignRenderGroupToPrefix("Cornpult_butter", RENDER_GROUP_HIDDEN);
}

constinit const PlantDefinition CobCannon::DEFINITION = {
    .mReanimationType = ReanimationType::REANIM_COBCANNON,
    .mPacketIndex = 16,
    .mSeedCost = 900,
    .mRefreshTime = 5000,
    .mLaunchRate = 600,
    .mPlantName = "COB_CANNON",
    .mTraits = PlantTraits::UPGRADE | PlantTraits::BUNGEE_CANNOT_STEAL | PlantTraits::OCCUPIES_TWO_COLUMNS,
    .mCollision = {.mX = 0, .mFixedWidth = 140, .mFixedHeight = 80},
    .mUpgrade = PlantUpgrade{
        .mBase = SeedType::Of<KernelPult>(),
        .mWarning = "[REQUIRES_KERNELPULTS]",
        .mNeedsAdvice = AdviceType::ADVICE_PLANT_NEEDS_KERNELPULT,
        .mNeedsText = "[ADVICE_PLANT_NEEDS_KERNELPULT]",
        .mOnlyOnAdvice = AdviceType::ADVICE_PLANT_ONLY_ON_KERNELPULT,
        .mOnlyOnText = "[ADVICE_ONLY_ON_KERNELPULT]",
    },
    .mDamageRanges = DAMAGES_ALL_AROUND,
    .mShot = PlantShot{ProjectileType::Of<Projectiles::Cob>(), -44, -184},
    .mShadow = {.mVisible = false},
    .mPacketLayout = {0.26f, 6.0f, 22.0f},
    .mPacketPicture = 7,
};

void CobCannon::Setup(Reanimation *theBodyReanim) {
  if (IsInPlay()) {
    mState = PlantState::STATE_COBCANNON_ARMING;
    mStateCountdown = 500;

    TOD_ASSERT(theBodyReanim);
    theBodyReanim->SetFramesForLayer("anim_unarmed_idle");
  }
}

void CobCannon::UpdateBehavior() {
  if (mState == PlantState::STATE_COBCANNON_ARMING) {
    if (mStateCountdown == 0) {
      mState = PlantState::STATE_COBCANNON_LOADING;
      PlayBodyReanim("anim_charge", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 20, 12.0f);
    }
  } else if (mState == PlantState::STATE_COBCANNON_LOADING) {
    const Reanimation *aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
    if (aBodyReanim->ShouldTriggerTimedEvent(0.5f)) {
      mApp->PlayFoley(FoleyType::FOLEY_SHOOP);
    }
    if (aBodyReanim->mLoopCount > 0) {
      mState = PlantState::STATE_COBCANNON_READY;
      PlayIdleAnim(12.0f);
    }
  } else if (mState == PlantState::STATE_COBCANNON_READY) {
    Reanimation *aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
    ReanimatorTrackInstance *aCobTrack = aBodyReanim->GetTrackInstanceByName("CobCannon_cob");
    aCobTrack->mTrackColor = GetFlashingColor(mBoard->mMainCounter, 75);
  } else if (mState == PlantState::STATE_COBCANNON_FIRING) {
    const Reanimation *aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
    if (aBodyReanim->ShouldTriggerTimedEvent(0.48f)) {
      mApp->PlayFoley(FoleyType::FOLEY_COB_LAUNCH);
    }
  }
}

void CobCannon::FireAt(int theTargetX, int theTargetY) {
  TOD_ASSERT(mState == PlantState::STATE_COBCANNON_READY);

  mState = PlantState::STATE_COBCANNON_FIRING;
  mShootingCounter = 206;
  PlayBodyReanim("anim_shooting", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 20, 12.0f);

  mTargetX = static_cast<int>(theTargetX - 47.0f);
  mTargetY = theTargetY;

  Reanimation *aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
  ReanimatorTrackInstance *aTrackInstance = aBodyReanim->GetTrackInstanceByName("CobCannon_Cob");
  aTrackInstance->mTrackColor = Color::WHITE;
}

void Lobber::FireAtEndOfAnimation() {
  FireAtTarget(PlantWeapon::WEAPON_PRIMARY);
}

void Lobber::FireAtTarget(PlantWeapon thePlantWeapon) {
  Fire(FindTargetZombie(mRow, thePlantWeapon), mRow, thePlantWeapon);
}

bool KernelPult::StartShooting(PlantWeapon thePlantWeapon) {
  if (!Plant::StartShooting(thePlantWeapon)) {
    return false;
  }

  if (Rand(4) == 0) {
    Reanimation *aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
    aBodyReanim->AssignRenderGroupToPrefix("Cornpult_butter", RENDER_GROUP_NORMAL);
    aBodyReanim->AssignRenderGroupToPrefix("Cornpult_kernal", RENDER_GROUP_HIDDEN);
    mState = PlantState::STATE_KERNELPULT_BUTTER;
  }
  return true;
}

void KernelPult::FireAtEndOfAnimation() {
  if (mState != PlantState::STATE_KERNELPULT_BUTTER) {
    FireAtTarget(PlantWeapon::WEAPON_PRIMARY);
    return;
  }

  Reanimation *aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
  aBodyReanim->AssignRenderGroupToPrefix("Cornpult_butter", RENDER_GROUP_HIDDEN);
  aBodyReanim->AssignRenderGroupToPrefix("Cornpult_kernal", RENDER_GROUP_NORMAL);
  mState = PlantState::STATE_NOTREADY;
  FireAtTarget(PlantWeapon::WEAPON_SECONDARY);
}

bool CobCannon::ReturnToIdleAfterShooting() {
  Reanimation const *aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID);
  if (aBodyReanim == nullptr || aBodyReanim->mLoopCount <= 0) {
    return false;
  }

  mState = PlantState::STATE_COBCANNON_ARMING;
  mStateCountdown = 3000;
  PlayBodyReanim("anim_unarmed_idle", ReanimLoopType::REANIM_LOOP, 20, aBodyReanim->mDefinition->mFPS);
  return true;
}

void CobCannon::LaunchProjectile(Projectile &theProjectile, Point /*theOrigin*/, Zombie * /*theTargetZombie*/, int /*theRow*/, PlantWeapon /*thePlantWeapon*/) {
  theProjectile.mVelX = 0.001f;
  theProjectile.mDamageRangeFlags = GetDamageRangeFlags(PlantWeapon::WEAPON_PRIMARY);
  theProjectile.mMotionType = ProjectileMotion::MOTION_LOBBED;
  theProjectile.mVelY = 0.0f;
  theProjectile.mAccZ = 0.0f;
  theProjectile.mVelZ = -8.0f;

  auto &aCob = static_cast<Projectiles::Cob &>(theProjectile);
  aCob.mTargetX = mTargetX - 40;
  aCob.mTargetRow = mBoard->mGrid.PixelToGridYKeepOnBoard(mTargetX, mTargetY);
}
} // namespace Plants
