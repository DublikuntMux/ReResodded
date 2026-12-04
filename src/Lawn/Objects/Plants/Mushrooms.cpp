#include "Objects/Plants/Mushrooms.hpp"

#include <array>

#include "Common/ConstEnums.hpp"
#include "Gameplay/Board.hpp"
#include "LawnApp.hpp"
#include "Objects/Plant.hpp"
#include "Objects/PlantDefinition.hpp"
#include "Objects/PlantType.hpp"
#include "Objects/Projectile.hpp"
#include "Objects/ProjectileType.hpp"
#include "Objects/Projectiles/Shots.hpp"
#include "Objects/Zombie.hpp"
#include "Objects/ZombieDefinition.hpp"
#include "SexyAppFramework/Common.hpp"
#include "SexyAppFramework/Point.hpp"
#include "SexyAppFramework/Rect.hpp"
#include "TodLib/Reanimator.hpp"
#include "TodLib/TodCommon.hpp"
#include "TodLib/TodFoley.hpp"

using namespace Sexy;

namespace Plants {
void SmallMushroom::Setup(Reanimation * /*theBodyReanim*/) {
  if (IsInPlay()) {
    mX += Sexy::Rand(10) - 5;
    mY += Sexy::Rand(6) - 3;
  }
}

constinit const PlantDefinition PuffShroom::DEFINITION = {
    .mReanimationType = ReanimationType::REANIM_PUFFSHROOM,
    .mPacketIndex = 6,
    .mSeedCost = 0,
    .mRefreshTime = 750,
    .mIsShooter = true,
    .mLaunchRate = 150,
    .mPlantName = "PUFF_SHROOM",
    .mTraits = PlantTraits::NOCTURNAL | PlantTraits::SKIPS_ZOMBIE_PEA_COLLISION,
    .mDamageRanges = GetBit(DamageRangeFlags::DAMAGES_GROUND) | GetBit(DamageRangeFlags::DAMAGES_DOG),
    .mAttackArea = {.mWidth = 230},
    .mShot = PlantShot{ProjectileType::Of<Projectiles::Puff>(), 40, 40, false, FoleyType::FOLEY_PUFF},
    .mMuzzle = PlantMuzzle{ParticleEffect::PARTICLE_PUFFSHROOM_MUZZLE, 18},
    .mShadow = {.mOffsetY = 42.0f, .mScale = 0.5f},
    .mHeightOffset = 5.0f,
    .mPotOffset = {.mScaleFix = -4.0f},
};

constinit const PlantDefinition SeaShroom::DEFINITION = {
    .mReanimationType = ReanimationType::REANIM_SEASHROOM,
    .mPacketIndex = 39,
    .mSeedCost = 0,
    .mRefreshTime = 1500,
    .mIsShooter = true,
    .mLaunchRate = 150,
    .mPlantName = "SEA_SHROOM",
    .mTraits = PlantTraits::NOCTURNAL | PlantTraits::AQUATIC,
    .mDamageRanges = GetBit(DamageRangeFlags::DAMAGES_GROUND) | GetBit(DamageRangeFlags::DAMAGES_DOG),
    .mAttackArea = {.mWidth = 230},
    .mShot = PlantShot{ProjectileType::Of<Projectiles::Puff>(), 45, 63, false, FoleyType::FOLEY_PUFF},
    .mShadow = {.mVisible = false},
    .mHeightOffset = 28.0f,
    .mPotOffset = {.mScaleFix = -4.0f},
};

constinit const PlantDefinition FumeShroom::DEFINITION = {
    .mReanimationType = ReanimationType::REANIM_FUMESHROOM,
    .mPacketIndex = 9,
    .mSeedCost = 125,
    .mRefreshTime = 750,
    .mIsShooter = true,
    .mLaunchRate = 150,
    .mPlantName = "FUME_SHROOM",
    .mTraits = PlantTraits::NOCTURNAL,
    .mSleepOffset = std::array{12.0f, 0.0f},
    .mShotTiming = {.mBodyCounter = 50, .mParticleCounters = {15}, .mParticle = ParticleEffect::PARTICLE_FUMECLOUD, .mParticleX = 85, .mParticleY = 31},
    .mDamageRanges = GetBit(DamageRangeFlags::DAMAGES_GROUND) | GetBit(DamageRangeFlags::DAMAGES_DOG),
    .mAttackArea = {.mWidth = 340},
    .mShadow = {.mOffsetY = 47.0f, .mScale = 1.3f},
    .mPacketLayout = {0.4f, 8.0f, 12.0f},
    .mBeghouledCost = 500,
    .mBeghouledLabel = "[BEGHOULED_FUMESHROOM_UPGRADE_TOOLTIP]",
};

constinit const PlantDefinition GloomShroom::DEFINITION = {
    .mReanimationType = ReanimationType::REANIM_GLOOMSHROOM,
    .mPacketIndex = 27,
    .mSeedCost = 350,
    .mRefreshTime = 5000,
    .mIsShooter = true,
    .mLaunchRate = 200,
    .mPlantName = "GLOOM_SHROOM",
    .mTraits = PlantTraits::NOCTURNAL | PlantTraits::UPGRADE | PlantTraits::TARGETS_ADJACENT_ROWS,
    .mSleepOffset = std::array{0.0f, -12.0f},
    .mUpgrade = PlantUpgrade{
        .mBase = SeedType::Of<FumeShroom>(),
        .mWarning = "[REQUIRES_FUMESHROOM]",
        .mNeedsAdvice = AdviceType::ADVICE_PLANT_NEEDS_FUMESHROOM,
        .mNeedsText = "[ADVICE_PLANT_NEEDS_FUMESHROOM]",
        .mOnlyOnAdvice = AdviceType::ADVICE_PLANT_ONLY_ON_FUMESHROOM,
        .mOnlyOnText = "[ADVICE_ONLY_ON_FUMESHROOM]",
    },
    .mShotTiming = {.mBodyRate = 14.0f, .mBodyCounter = 200, .mAlwaysAnimateBody = true, .mFireCounters = {126, 98, 70, 42}, .mParticleCounters = {136, 108, 80, 52}, .mParticle = ParticleEffect::PARTICLE_GLOOMCLOUD, .mParticleX = 40, .mParticleY = 40},
    .mDamageRanges = GetBit(DamageRangeFlags::DAMAGES_GROUND) | GetBit(DamageRangeFlags::DAMAGES_DOG),
    .mAttackArea = {.mX = -80, .mY = -80, .mWidth = 240, .mHeight = 240},
    .mShadow = {.mOffsetY = 47.0f, .mScale = 1.3f},
    .mPacketLayout = {0.45f, 7.0f, 14.0f},
};

constinit const PlantDefinition ScaredyShroom::DEFINITION = {
    .mReanimationType = ReanimationType::REANIM_SCRAREYSHROOM,
    .mPacketIndex = 33,
    .mSeedCost = 25,
    .mRefreshTime = 750,
    .mIsShooter = true,
    .mLaunchRate = 150,
    .mPlantName = "SCAREDY_SHROOM",
    .mTraits = PlantTraits::NOCTURNAL,
    .mSleepOffset = std::array{0.0f, -20.0f},
    .mShotTiming = {.mBodyCounter = 25},
    .mShot = PlantShot{ProjectileType::Of<Projectiles::Puff>(), 29, 21, false, FoleyType::FOLEY_PUFF},
    .mMuzzle = PlantMuzzle{ParticleEffect::PARTICLE_PUFFSHROOM_MUZZLE, 27},
    .mShadow = {.mOffsetX = -9.0f, .mOffsetY = 55.0f},
    .mHeightOffset = -14.0f,
    .mPotOffset = {.mY = 5.0f, .mScaleFix = -8.0f},
};

void ScaredyShroom::UpdateBehavior() {
  if (mShootingCounter > 0) {
    return;
  }

  bool aHasZombieNearby = false;

  for (Zombie *aZombie : mBoard->Zombies()) {
    Rect const aZombieRect = aZombie->GetZombieRect();
    int const aDiffY = aZombie->HasTrait(ZombieTraits::TARGETABLE_IN_ANY_ROW) ? 0 : (aZombie->mRow - mRow);
    if (!aZombie->mStatus.mMindControlled && !aZombie->IsDeadOrDying() && aDiffY <= 1 && aDiffY >= -1 &&
        GetCircleRectOverlap(mX, mY + 20, 120, aZombieRect)) {
      aHasZombieNearby = true;
      break;
    }
  }

  Reanimation const *aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
  if (mState == PlantState::STATE_READY) {
    if (aHasZombieNearby) {
      mState = PlantState::STATE_SCAREDYSHROOM_LOWERING;
      PlayBodyReanim("anim_scared", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 10, 10.0f);
    }
  } else if (mState == PlantState::STATE_SCAREDYSHROOM_LOWERING) {
    if (aBodyReanim->mLoopCount > 0) {
      mState = PlantState::STATE_SCAREDYSHROOM_SCARED;
      PlayBodyReanim("anim_scaredidle", ReanimLoopType::REANIM_LOOP, 10, 0.0f);
    }
  } else if (mState == PlantState::STATE_SCAREDYSHROOM_SCARED) {
    if (!aHasZombieNearby) {
      mState = PlantState::STATE_SCAREDYSHROOM_RAISING;

      float const aAnimRate = RandRangeFloat(7.0f, 12.0f);
      PlayBodyReanim("anim_grow", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 10, aAnimRate);
    }
  } else if ((mState == PlantState::STATE_SCAREDYSHROOM_RAISING) && (aBodyReanim->mLoopCount > 0)) {
    mState = PlantState::STATE_READY;

    float const aAnimRate = RandRangeFloat(10.0f, 15.0f);
    PlayIdleAnim(aAnimRate);
  }

  if (mState != PlantState::STATE_READY) {
    mLaunchCounter = mLaunchRate;
  }
}

constinit const PlantDefinition HypnoShroom::DEFINITION = {
    .mReanimationType = ReanimationType::REANIM_HYPNOSHROOM,
    .mPacketIndex = 10,
    .mSeedCost = 75,
    .mRefreshTime = 3000,
    .mPlantName = "HYPNO_SHROOM",
    .mTraits = PlantTraits::NOCTURNAL | PlantTraits::CHEW_IMMUNE_WHEN_AWAKE | PlantTraits::IMITATED_LESS_WASHED_OUT,
    .mPotOffset = {.mScaleFix = -8.0f},
    .mPacketLayout = {0.4f, 8.0f, 12.0f},
    .mPacketPicture = 2,
};

void SmallMushroom::LaunchProjectile(Projectile &theProjectile, Point /*theOrigin*/, Zombie * /*theTargetZombie*/, int /*theRow*/, PlantWeapon /*thePlantWeapon*/) {
  theProjectile.mMotionType = ProjectileMotion::MOTION_PUFF;
}

void FumeShroom::Fire(Zombie * /*theTargetZombie*/, int /*theRow*/, PlantWeapon /*thePlantWeapon*/) {
  DoRowAreaDamage(20, GetBit(DamageFlags::DAMAGE_HITS_SHIELD_AND_BODY));
  mApp->PlayFoley(FoleyType::FOLEY_FUME);
}

void GloomShroom::Fire(Zombie * /*theTargetZombie*/, int /*theRow*/, PlantWeapon /*thePlantWeapon*/) {
  DoRowAreaDamage(20, GetBit(DamageFlags::DAMAGE_HITS_SHIELD_AND_BODY));
}

void ScaredyShroom::Setup(Reanimation * /*theBodyReanim*/) {
  mState = PlantState::STATE_READY;
}
} // namespace Plants
