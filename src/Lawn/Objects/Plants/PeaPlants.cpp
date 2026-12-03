#include "Objects/Plants/PeaPlants.hpp"

#include "Common/ConstEnums.hpp"
#include "Gameplay/Board.hpp"
#include "LawnApp.hpp"
#include "Objects/Plant.hpp"
#include "Objects/PlantDefinition.hpp"
#include "Objects/PlantType.hpp"
#include "Objects/Projectile.hpp"
#include "Objects/ProjectileType.hpp"
#include "Objects/Projectiles/Peas.hpp"
#include "Objects/Zombie.hpp"
#include "SexyAppFramework/Common.hpp"
#include "SexyAppFramework/Point.hpp"
#include "SexyAppFramework/Rect.hpp"
#include "TodLib/Attachment.hpp"
#include "TodLib/Reanimator.hpp"
#include "TodLib/TodCommon.hpp"
#include "TodLib/TodDebug.hpp"
#include "TodLib/TodFoley.hpp"

using namespace Sexy;

namespace Plants {
namespace {
Reanimation *FindTrackAttachment(Reanimation *theReanim, const char *theTrackName) {
  return FindReanimAttachment(theReanim->GetTrackInstanceByName(theTrackName)->mAttachmentID);
}
} // namespace

void PeaPlant::Setup(Reanimation *theBodyReanim) {
  if (theBodyReanim) {
    theBodyReanim->mAnimRate = RandRangeFloat(15.0f, 20.0f);
    const char *aAttachTrack = nullptr;
    if (theBodyReanim->TrackExists("anim_stem")) {
      aAttachTrack = "anim_stem";
    } else if (theBodyReanim->TrackExists("anim_idle")) {
      aAttachTrack = "anim_idle";
    }
    mHeadReanimID = AddHeadReanim(theBodyReanim, "anim_head_idle", aAttachTrack);
  }
}

constinit const PlantDefinition Peashooter::DEFINITION = {
    .mReanimationType = ReanimationType::REANIM_PEASHOOTER,
    .mPacketIndex = 0,
    .mSeedCost = 100,
    .mRefreshTime = 750,
    .mIsShooter = true,
    .mLaunchRate = 150,
    .mPlantName = "PEASHOOTER",
    .mTraits = PlantTraits::SHOOTS_THROUGH_PORTALS | PlantTraits::FAST_GARDEN_IDLE,
    .mShot = PlantShot{ProjectileType::Of<Projectiles::Pea>(), 24, -33, true},
    .mPotOffset = {.mScaleFix = -8.0f},
};

constinit const PlantDefinition SnowPea::DEFINITION = {
    .mReanimationType = ReanimationType::REANIM_SNOWPEA,
    .mPacketIndex = 4,
    .mSeedCost = 175,
    .mRefreshTime = 750,
    .mIsShooter = true,
    .mLaunchRate = 150,
    .mPlantName = "SNOW_PEA",
    .mTraits = PlantTraits::FAST_GARDEN_IDLE,
    .mShot = PlantShot{ProjectileType::Of<Projectiles::SnowPea>(), 24, -33, true, FoleyType::FOLEY_SNOW_PEA_SPARKLES},
    .mMuzzle = PlantMuzzle{ParticleEffect::PARTICLE_SNOWPEA_PUFF, 8},
    .mPotOffset = {.mScaleFix = -8.0f},
};

constinit const PlantDefinition Repeater::DEFINITION = {
    .mReanimationType = ReanimationType::REANIM_REPEATER,
    .mPacketIndex = 5,
    .mSeedCost = 200,
    .mRefreshTime = 750,
    .mIsShooter = true,
    .mLaunchRate = 150,
    .mPlantName = "REPEATER",
    .mTraits = PlantTraits::SHOOTS_THROUGH_PORTALS | PlantTraits::FAST_GARDEN_IDLE,
    .mShotTiming = {.mHeadRate = 45.0f, .mHeadCounter = 26, .mRepeatCounter = 25},
    .mShot = PlantShot{ProjectileType::Of<Projectiles::Pea>(), 24, -33, true},
    .mPotOffset = {.mScaleFix = -8.0f},
    .mBeghouledCost = 1000,
    .mBeghouledLabel = "[BEGHOULED_REPEATER_UPGRADE_TOOLTIP]",
};

constinit const PlantDefinition GatlingPea::DEFINITION = {
    .mReanimationType = ReanimationType::REANIM_GATLINGPEA,
    .mPacketIndex = 5,
    .mSeedCost = 250,
    .mRefreshTime = 5000,
    .mIsShooter = true,
    .mLaunchRate = 150,
    .mPlantName = "GATLING_PEA",
    .mTraits = PlantTraits::UPGRADE | PlantTraits::FAST_GARDEN_IDLE,
    .mUpgrade = PlantUpgrade{
        .mBase = SeedType::Of<Repeater>(),
        .mWarning = "[REQUIRES_REPEATER]",
        .mNeedsAdvice = AdviceType::ADVICE_PLANT_NEEDS_REPEATER,
        .mNeedsText = "[ADVICE_PLANT_NEEDS_REPEATER]",
        .mOnlyOnAdvice = AdviceType::ADVICE_PLANT_ONLY_ON_REPEATERS,
        .mOnlyOnText = "[ADVICE_ONLY_ON_REPEATERS]",
    },
    .mShotTiming = {.mHeadRate = 38.0f, .mHeadCounter = 100, .mFireCounters = {18, 35, 51, 68}},
    .mShot = PlantShot{ProjectileType::Of<Projectiles::Pea>(), 34, -33, true},
    .mPacketLayout = {0.5f, 2.0f, 8.0f},
};

constinit const PlantDefinition LeftPeater::DEFINITION = {
    .mReanimationType = ReanimationType::REANIM_REPEATER,
    .mPacketIndex = 5,
    .mSeedCost = 200,
    .mRefreshTime = 750,
    .mIsShooter = true,
    .mLaunchRate = 150,
    .mPlantName = "REPEATER",
    .mTraits = PlantTraits::FAST_GARDEN_IDLE | PlantTraits::FACES_LEFT,
    .mShotTiming = {.mHeadRate = 45.0f, .mHeadCounter = 26, .mRepeatCounter = 25},
    .mAttackArea = {.mX = 0, .mWidth = 0, .mBehind = true},
    .mShot = PlantShot{ProjectileType::Of<Projectiles::Pea>(), 27, -33, true},
    .mPotOffset = {.mScaleFix = -8.0f},
};

constinit const PlantDefinition SplitPea::DEFINITION = {
    .mReanimationType = ReanimationType::REANIM_SPLITPEA,
    .mPacketIndex = 32,
    .mSeedCost = 125,
    .mRefreshTime = 750,
    .mIsShooter = true,
    .mLaunchRate = 150,
    .mPlantName = "SPLIT_PEA",
    .mTraits = PlantTraits::FAST_GARDEN_IDLE,
    .mShotTiming = {.mHeadRate = 45.0f, .mHeadCounter = 26, .mRepeatCounter = 25, .mRepeatRearShot = true},
    .mShot = PlantShot{ProjectileType::Of<Projectiles::Pea>(), 24, -33, true},
    .mSecondaryShot = PlantShot{ProjectileType::Of<Projectiles::Pea>(), -64, -33, true},
    .mPacketLayout = {0.45f, 12.0f, 12.0f},
};

void SplitPea::Setup(Reanimation *theBodyReanim) {
  TOD_ASSERT(theBodyReanim);

  theBodyReanim->mAnimRate = RandRangeFloat(15.0f, 20.0f);
  mHeadReanimID = AddHeadReanim(theBodyReanim, "anim_head_idle", "anim_idle");
  mHeadReanimID2 = AddHeadReanim(theBodyReanim, "anim_splitpea_idle", "anim_idle");
}

void SplitPea::Launch() {
  FindTargetAndFire(mRow, PlantWeapon::WEAPON_SECONDARY);
}

void SplitPea::FireAtEndOfAnimation() {
  Reanimation const *aHeadBackReanim = mApp->ReanimationTryToGet(mHeadReanimID2);
  Reanimation const *aHeadFrontReanim = mApp->ReanimationTryToGet(mHeadReanimID);
  if (aHeadBackReanim == nullptr || aHeadFrontReanim == nullptr) {
    return;
  }

  if (aHeadFrontReanim->mLoopType == ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD && mLaunchCounter <= 1) {
    Fire(nullptr, mRow, PlantWeapon::WEAPON_PRIMARY);
  }
  if (aHeadBackReanim->mLoopType == ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD) {
    Fire(nullptr, mRow, PlantWeapon::WEAPON_SECONDARY);
  }
}

bool SplitPea::ReturnToIdleAfterShooting() {
  Reanimation const *aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID);
  Reanimation *aHeadReanim = mApp->ReanimationTryToGet(mHeadReanimID);
  Reanimation *aHeadReanim2 = mApp->ReanimationGet(mHeadReanimID2);
  if (aHeadReanim->mLoopCount > 0) {
    PlayHeadIdle(aHeadReanim, aBodyReanim, "anim_head_idle");
  }
  if (aHeadReanim2->mLoopCount > 0) {
    PlayHeadIdle(aHeadReanim2, aBodyReanim, "anim_splitpea_idle");
  }
  return true;
}

constinit const PlantDefinition Threepeater::DEFINITION = {
    .mReanimationType = ReanimationType::REANIM_THREEPEATER,
    .mPacketIndex = 12,
    .mSeedCost = 325,
    .mRefreshTime = 750,
    .mIsShooter = true,
    .mLaunchRate = 150,
    .mPlantName = "THREEPEATER",
    .mTraits = PlantTraits::FAST_GARDEN_IDLE,
    .mShot = PlantShot{ProjectileType::Of<Projectiles::Pea>(), 45, 10},
    .mPotOffset = {.mScaleFix = -8.0f},
    .mPacketLayout = {0.5f, 5.0f, 10.0f},
};

void Threepeater::Setup(Reanimation *theBodyReanim) {
  TOD_ASSERT(theBodyReanim);

  theBodyReanim->mAnimRate = RandRangeFloat(15.0f, 20.0f);
  mHeadReanimID = AddHeadReanim(theBodyReanim, "anim_head_idle1", "anim_head1");
  mHeadReanimID2 = AddHeadReanim(theBodyReanim, "anim_head_idle2", "anim_head2");
  mHeadReanimID3 = AddHeadReanim(theBodyReanim, "anim_head_idle3", "anim_head3");
}

void Threepeater::Launch() {
  int const aRowAbove = mRow - 1;
  int const aRowBelow = mRow + 1;

  if (FindTargetZombie(mRow, PlantWeapon::WEAPON_PRIMARY) ||
      (mBoard->mGrid.RowCanHaveZombies(aRowAbove) && FindTargetZombie(aRowAbove, PlantWeapon::WEAPON_PRIMARY)) ||
      (mBoard->mGrid.RowCanHaveZombies(aRowBelow) && FindTargetZombie(aRowBelow, PlantWeapon::WEAPON_PRIMARY))) {
    Reanimation *aHeadReanim1 = mApp->ReanimationGet(mHeadReanimID);
    Reanimation *aHeadReanim2 = mApp->ReanimationGet(mHeadReanimID2);
    Reanimation *aHeadReanim3 = mApp->ReanimationGet(mHeadReanimID3);

    if (mBoard->mGrid.RowCanHaveZombies(aRowBelow)) {
      aHeadReanim1->StartBlend(10);
      aHeadReanim1->mLoopType = ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD;
      aHeadReanim1->mAnimRate = 20.0f;
      aHeadReanim1->SetFramesForLayer("anim_shooting1");
    }

    aHeadReanim2->StartBlend(10);
    aHeadReanim2->mLoopType = ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD;
    aHeadReanim2->mAnimRate = 20.0f;
    aHeadReanim2->SetFramesForLayer("anim_shooting2");

    if (mBoard->mGrid.RowCanHaveZombies(aRowAbove)) {
      aHeadReanim3->StartBlend(10);
      aHeadReanim3->mLoopType = ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD;
      aHeadReanim3->mAnimRate = 20.0f;
      aHeadReanim3->SetFramesForLayer("anim_shooting3");
    }

    mShootingCounter = 35;
  }
}

void Threepeater::FireAtEndOfAnimation() {
  int const aRowAbove = mRow - 1;
  int const aRowBelow = mRow + 1;
  Reanimation const *aHeadReanim2 = mApp->ReanimationTryToGet(mHeadReanimID2);
  Reanimation const *aHeadReanim3 = mApp->ReanimationTryToGet(mHeadReanimID3);
  Reanimation const *aHeadReanim1 = mApp->ReanimationTryToGet(mHeadReanimID);

  if (aHeadReanim1 && aHeadReanim1->mLoopType == ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD) {
    Fire(nullptr, aRowBelow, PlantWeapon::WEAPON_PRIMARY);
  }
  if (aHeadReanim2 && aHeadReanim2->mLoopType == ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD) {
    Fire(nullptr, mRow, PlantWeapon::WEAPON_PRIMARY);
  }
  if (aHeadReanim3 && aHeadReanim3->mLoopType == ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD) {
    Fire(nullptr, aRowAbove, PlantWeapon::WEAPON_PRIMARY);
  }
}

bool Threepeater::ReturnToIdleAfterShooting() {
  Reanimation const *aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID);
  Reanimation *aHeadReanim = mApp->ReanimationTryToGet(mHeadReanimID);
  Reanimation *aHeadReanim2 = mApp->ReanimationGet(mHeadReanimID2);
  Reanimation *aHeadReanim3 = mApp->ReanimationGet(mHeadReanimID3);
  if (aHeadReanim2->mLoopCount <= 0) {
    return false;
  }

  if (aHeadReanim->mLoopType == ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD) {
    PlayHeadIdle(aHeadReanim, aBodyReanim, "anim_head_idle1");
  }
  PlayHeadIdle(aHeadReanim2, aBodyReanim, "anim_head_idle2");
  if (aHeadReanim3->mLoopType == ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD) {
    PlayHeadIdle(aHeadReanim3, aBodyReanim, "anim_head_idle3");
  }
  return true;
}

Plant::BlinkAnim PeaPlant::PickBlinkAnim(Reanimation *theReanimBody) {
  if (theReanimBody->TrackExists("anim_stem")) {
    return {"anim_blink", nullptr, FindTrackAttachment(theReanimBody, "anim_stem")};
  }
  if (theReanimBody->TrackExists("anim_idle")) {
    return {"anim_blink", nullptr, FindTrackAttachment(theReanimBody, "anim_idle")};
  }
  return Plant::PickBlinkAnim(theReanimBody);
}

void LeftPeater::LaunchProjectile(Projectile &theProjectile, Point /*theOrigin*/, Zombie * /*theTargetZombie*/, int /*theRow*/, PlantWeapon /*thePlantWeapon*/) {
  theProjectile.mMotionType = ProjectileMotion::MOTION_BACKWARDS;
}

Rect SplitPea::GetPlantAttackRect(PlantWeapon thePlantWeapon) {
  if (thePlantWeapon == PlantWeapon::WEAPON_SECONDARY && !mApp->IsWallnutBowlingLevel()) {
    return {0, mY, mX + 16, mHeight};
  }

  return Plant::GetPlantAttackRect(thePlantWeapon);
}

bool SplitPea::StartShooting(PlantWeapon thePlantWeapon) {
  if (thePlantWeapon != PlantWeapon::WEAPON_SECONDARY) {
    return Plant::StartShooting(thePlantWeapon);
  }

  Reanimation *aHeadReanim2 = mApp->ReanimationGet(mHeadReanimID2);
  aHeadReanim2->StartBlend(20);
  aHeadReanim2->mLoopType = ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD;
  aHeadReanim2->mAnimRate = 35.0f;
  aHeadReanim2->SetFramesForLayer("anim_splitpea_shooting");
  mShootingCounter = 26;
  return true;
}

void SplitPea::LaunchProjectile(Projectile &theProjectile, Point /*theOrigin*/, Zombie * /*theTargetZombie*/, int /*theRow*/, PlantWeapon thePlantWeapon) {
  if (thePlantWeapon == PlantWeapon::WEAPON_SECONDARY) {
    theProjectile.mMotionType = ProjectileMotion::MOTION_BACKWARDS;
  }
}

Plant::BlinkAnim SplitPea::PickBlinkAnim(Reanimation * /*theReanimBody*/) {
  if (Rand(2) == 0) {
    return {"anim_blink", "anim_face", mApp->ReanimationTryToGet(mHeadReanimID)};
  }
  return {"anim_blink2", "anim_face2", mApp->ReanimationTryToGet(mHeadReanimID2)};
}

void Threepeater::LaunchProjectile(Projectile &theProjectile, Point /*theOrigin*/, Zombie * /*theTargetZombie*/, int theRow, PlantWeapon /*thePlantWeapon*/) {
  if (theRow < mRow) {
    theProjectile.mMotionType = ProjectileMotion::MOTION_THREEPEATER;
    theProjectile.mVelY = -3.0f;
    theProjectile.mShadowY += 80.0f;
  } else if (theRow > mRow) {
    theProjectile.mMotionType = ProjectileMotion::MOTION_THREEPEATER;
    theProjectile.mVelY = 3.0f;
    theProjectile.mShadowY -= 80.0f;
  }
}

Plant::BlinkAnim Threepeater::PickBlinkAnim(Reanimation *theReanimBody) {
  switch (Rand(3)) {
  case 0:
    return {"anim_blink1", "anim_face1", FindTrackAttachment(theReanimBody, "anim_head1")};
  case 1:
    return {"anim_blink2", "anim_face2", FindTrackAttachment(theReanimBody, "anim_head2")};
  default:
    return {"anim_blink3", "anim_face3", FindTrackAttachment(theReanimBody, "anim_head3")};
  }
}
} // namespace Plants
