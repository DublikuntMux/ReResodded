#include "Objects/Zombies/Swimmers.hpp"

#include <array>

#include "Common/ConstEnums.hpp"
#include "Common/Resources.hpp"
#include "Gameplay/Board.hpp"
#include "LawnApp.hpp"
#include "Objects/Plant.hpp"
#include "Objects/PlantDefinition.hpp"
#include "Objects/Zombie.hpp"
#include "Objects/ZombieDefinition.hpp"
#include "Objects/ZombieRenderer.hpp"
#include "Objects/ZombieSetup.hpp"
#include "SexyAppFramework/Rect.hpp"
#include "TodLib/Reanimator.hpp"
#include "TodLib/TodCommon.hpp"
#include "TodLib/TodFoley.hpp"

using namespace Sexy;

namespace Zombies {
constinit const ZombieDefinition Snorkel::DEFINITION = {
    .mReanimationType = ReanimationType::REANIM_SNORKEL,
    .mZombieValue = 3,
    .mFirstAllowedWave = 10,
    .mPickWeight = 2000,
    .mZombieName = "SNORKEL_ZOMBIE",
    .mTraits = ZombieTraits::POOL_ONLY | ZombieTraits::AQUATIC | ZombieTraits::CAN_ENTER_POOL |
               ZombieTraits::USES_PHASE_EATING_ANIM | ZombieTraits::EXTRA_POOL_RISE_STEP,
    .mLostArm = {
        .mStumpTrack = "Zombie_snorkle_outerarm_upper",
        .mStumpImage = &IMAGE_REANIM_ZOMBIE_SNORKLE_OUTERARM_UPPER2,
    },
    .mDroppedHeadImage = &IMAGE_REANIM_ZOMBIE_SNORKLE_HEAD,
    .mBoardEdgeX = -130,
    .mFastWalkSpeed = std::array{0.66f, 0.68f},
    .mEatAnimRate = 20.0f,
    .mBodyRect = Rect(12, 0, 62, 115),
    .mAttackRect = Rect(-5, 0, 55, 115),
    .mChewParticleOffset = std::array{-7.0f, 70.0f},
    .mDeathAnimRate = 14.0f,
    .mShadow = ZombieShadow{35.0f, -2.0f, 5.0f},
    .mAlmanacWindowOffset = std::array{-10, 0},
};

void Snorkel::Setup(ZombieSetup & /*theSetup*/) {
  mZombieRect = GetDefinition().mBodyRect;
  mZombieAttackRect = GetDefinition().mAttackRect;
  SetupWaterTrack("Zombie_snorkle_whitewater");
  SetupWaterTrack("Zombie_snorkle_whitewater2");
  mVariant = false;
  mZombiePhase = ZombiePhase::PHASE_SNORKEL_WALKING;
}

void Snorkel::UpdateBehavior() {
  bool const aBackwards = IsWalkingBackwards();
  if (mZombiePhase == ZombiePhase::PHASE_SNORKEL_WALKING && !aBackwards) {
    if (mX > 700 && mX <= 720) {
      mVelX = 0.2f;
      mZombiePhase = ZombiePhase::PHASE_SNORKEL_INTO_POOL;
      PlayZombieReanim("anim_jumpinpool", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 20, 16.0f);
    }
  } else if (mZombiePhase == ZombiePhase::PHASE_SNORKEL_INTO_POOL) {
    Reanimation const *aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
    const int anAnimMillis = static_cast<int>(aBodyReanim->mAnimTime * 1000.0f);
    mAltitude = TodAnimateCurveFloat(0, 1000, anAnimMillis, 0.0f, 10.0f, TodCurves::CURVE_LINEAR);

    if (aBodyReanim->ShouldTriggerTimedEvent(0.83f)) {
      Reanimation *aSplashReanim =
          mApp->AddReanimation(mX - 47, mY + 73, mRenderOrder + 1, ReanimationType::REANIM_SPLASH);
      aSplashReanim->OverrideScale(1.2f, 0.8f);
      mApp->AddTodParticle(mX - 10, mY + 115, mRenderOrder + 1, ParticleEffect::PARTICLE_PLANTING_POOL);
      mApp->PlayFoley(FoleyType::FOLEY_ZOMBIE_ENTERING_WATER);
    }

    if (aBodyReanim->mLoopCount > 0) {
      mZombiePhase = ZombiePhase::PHASE_SNORKEL_WALKING_IN_POOL;
      mInPool = true;
      PlayZombieReanim("anim_swim", ReanimLoopType::REANIM_LOOP_FULL_LAST_FRAME, 0, 12.0f);
    }
  } else if (mZombiePhase == ZombiePhase::PHASE_SNORKEL_WALKING_IN_POOL) {
    if (!mHasHead) {
      TakeDamage(1800,
                 GetBit(DamageFlags::DAMAGE_BYPASSES_SHIELD) | GetBit(DamageFlags::DAMAGE_DOESNT_CAUSE_FLASH));
    } else if (mX <= 25 && !aBackwards) {
      mAltitude = -90.0f;
      mPosX -= 15.0f;
      mZombiePhase = ZombiePhase::PHASE_SNORKEL_WALKING;
      mZombieHeight = ZombieHeight::HEIGHT_OUT_OF_POOL;

      PoolSplash(false);
      StartWalkAnim(0);
    } else if (mX > 640 && aBackwards) {
      mAltitude = -90.0f;
      mPosX += 15.0f;
      mZombiePhase = ZombiePhase::PHASE_SNORKEL_WALKING;
      mZombieHeight = ZombieHeight::HEIGHT_OUT_OF_POOL;

      PoolSplash(false);
      StartWalkAnim(0);
    } else if (mIsEating) {
      mZombiePhase = ZombiePhase::PHASE_SNORKEL_UP_TO_EAT;
      PlayZombieReanim("anim_uptoeat", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 0, 24.0f);
    }
  } else if (mZombiePhase == ZombiePhase::PHASE_SNORKEL_UP_TO_EAT) {
    Reanimation const *aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
    if (!mIsEating) {
      mZombiePhase = ZombiePhase::PHASE_SNORKEL_DOWN_FROM_EAT;
      PlayZombieReanim("anim_uptoeat", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 0, -24.0f);
    } else if (aBodyReanim->mLoopCount > 0) {
      mZombiePhase = ZombiePhase::PHASE_SNORKEL_EATING_IN_POOL;
      PlayZombieReanim("anim_eat", ReanimLoopType::REANIM_LOOP, 0, 0.0f);
    }
  } else if (mZombiePhase == ZombiePhase::PHASE_SNORKEL_EATING_IN_POOL) {
    if (!mIsEating) {
      mZombiePhase = ZombiePhase::PHASE_SNORKEL_DOWN_FROM_EAT;
      PlayZombieReanim("anim_uptoeat", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 0, -24.0f);
    }
  } else if (mZombiePhase == ZombiePhase::PHASE_SNORKEL_DOWN_FROM_EAT) {
    Reanimation const *aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
    if (aBodyReanim->mLoopCount > 0) {
      mZombiePhase = ZombiePhase::PHASE_SNORKEL_WALKING_IN_POOL;
      PlayZombieReanim("anim_swim", ReanimLoopType::REANIM_LOOP_FULL_LAST_FRAME, 0, 12.0f);
      PickRandomSpeed();
    }
  }
}

bool Snorkel::AdjustDrawPos(ZombieDrawPosition &theDrawPos) {
  if (mZombiePhase == ZombiePhase::PHASE_SNORKEL_INTO_POOL) {
    Reanimation const *aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
    if (aBodyReanim->mAnimTime >= 0.8f) {
      theDrawPos.mClipHeight = -10.0f;
    }
  } else if (mInPool) {
    theDrawPos.mClipHeight = -mAltitude - 5.0f;
    theDrawPos.mClipHeight += 20.0f - 20.0f * mScaleZombie;
  }
  return true;
}

constinit const ZombieDefinition DolphinRider::DEFINITION = {
    .mReanimationType = ReanimationType::REANIM_ZOMBIE_DOLPHINRIDER,
    .mZombieValue = 3,
    .mFirstAllowedWave = 10,
    .mPickWeight = 1500,
    .mZombieName = "DOLPHIN_RIDER_ZOMBIE",
    .mTraits = ZombieTraits::POOL_ONLY | ZombieTraits::AQUATIC | ZombieTraits::CAN_ENTER_POOL |
               ZombieTraits::CONTINUOUS_SPRITE_WALK | ZombieTraits::MOWER_LEAVES_NO_BODY,
    .mLostArm = {
        .mStumpTrack = "Zombie_dolphinrider_outerarm_upper",
        .mStumpImage = &IMAGE_REANIM_ZOMBIE_DOLPHINRIDER_OUTERARM_UPPER2,
        .mDroppedImage = &IMAGE_REANIM_ZOMBIE_OUTERARM_HAND,
    },
    .mDroppedHeadImage = &IMAGE_ZOMBIEDOLPHINRIDERHEAD,
    .mAppearSound = FoleyType::FOLEY_DOLPHIN_APPEARS,
    .mBodyHealth = 500,
    .mChewParticleOffset = std::array{-7.0f, 70.0f},
    .mShadow = ZombieShadow{19.0f, 15.0f, 11.0f},
    .mAlmanacWindowOffset = std::array{-2, -10},
};

void DolphinRider::Setup(ZombieSetup & /*theSetup*/) {
  mBodyHealth = GetDefinition().mBodyHealth;
  mAnimTicksPerFrame = 6;
  mZombiePhase = ZombiePhase::PHASE_DOLPHIN_WALKING;
  mVariant = false;
  if (IsOnBoard()) {
    PlayZombieReanim("anim_walkdolphin", ReanimLoopType::REANIM_LOOP, 0, 0.0f);
    PickRandomSpeed();
  }
  SetupWaterTrack("zombie_dolphinrider_whitewater");
  SetupWaterTrack("zombie_dolphinrider_dolphininwater");
}

void DolphinRider::UpdateBehavior() {
  if (IsTangleKelpTarget()) {
    return;
  }

  bool const aBackwards = IsWalkingBackwards();
  if (mZombiePhase == ZombiePhase::PHASE_DOLPHIN_WALKING && !aBackwards) {
    if (mX > 700 && mX <= 720) {
      mZombiePhase = ZombiePhase::PHASE_DOLPHIN_INTO_POOL;
      PlayZombieReanim("anim_jumpinpool", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 20, 16.0f);
    }
  } else if (mZombiePhase == ZombiePhase::PHASE_DOLPHIN_INTO_POOL) {
    Reanimation const *aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
    if (aBodyReanim->ShouldTriggerTimedEvent(0.56f)) {
      AddDolphinSplash(mX - 83);
    }

    if (aBodyReanim->mLoopCount > 0) {
      mPosX -= 70.0f;
      mZombiePhase = ZombiePhase::PHASE_DOLPHIN_RIDING;
      mInPool = true;
      mZombieAttackRect = Rect(-29, 0, 70, 115);
      PlayZombieReanim("anim_ride", ReanimLoopType::REANIM_LOOP_FULL_LAST_FRAME, 0, 12.0f);
    }
  } else if (mZombiePhase == ZombiePhase::PHASE_DOLPHIN_RIDING) {
    if (mX <= 10) {
      mAltitude = -40.0f;
      mZombieHeight = ZombieHeight::HEIGHT_OUT_OF_POOL;
      mZombiePhase = ZombiePhase::PHASE_DOLPHIN_WALKING;

      PoolSplash(false);
      PlayZombieReanim("anim_walkdolphin", ReanimLoopType::REANIM_LOOP, 0, 0.0f);
      PickRandomSpeed();
      return;
    }

    if (mHasHead && !IsGrabbedByTangleKelp()) {
      Plant const *aPlant = FindPlantTarget(ZombieAttackType::ATTACKTYPE_VAULT);
      if (aPlant) {
        mApp->PlayFoley(FoleyType::FOLEY_DOLPHIN_BEFORE_JUMPING);
        mApp->PlayFoley(FoleyType::FOLEY_PLANT_WATER);

        mVelX = 0.5f;
        mZombiePhase = ZombiePhase::PHASE_DOLPHIN_IN_JUMP;
        mPhaseCounter = DOLPHIN_JUMP_TIME;
        PlayZombieReanim("anim_dolphinjump", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 0, 10.0f);
      }
    }
  } else if (mZombiePhase == ZombiePhase::PHASE_DOLPHIN_IN_JUMP) {
    Reanimation const *aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
    mAltitude = TodAnimateCurveFloat(DOLPHIN_JUMP_TIME, 0, mPhaseCounter, 0.0f, 10.0f, TodCurves::CURVE_LINEAR);

    bool aJumpEnds = false;
    if (aBodyReanim->ShouldTriggerTimedEvent(0.3f)) {
      Plant const *aPlant = FindPlantTarget(ZombieAttackType::ATTACKTYPE_VAULT);
      if (aPlant && aPlant->HasTrait(PlantTraits::BLOCKS_VAULT)) {
        mApp->PlayFoley(FoleyType::FOLEY_BONK);
        aJumpEnds = true;
        mApp->AddTodParticle(aPlant->mX + 60, aPlant->mY - 20, mRenderOrder + 1,
                             ParticleEffect::PARTICLE_TALL_NUT_BLOCK);

        mZombieHeight = ZombieHeight::HEIGHT_FALLING;
        mPosX = aPlant->mX + 25.0f;
        mAltitude = 30.0f;
      }
    } else if (aBodyReanim->ShouldTriggerTimedEvent(0.49f)) {
      AddDolphinSplash(mX - 63);
      mVelX = 0.0f;
    } else if (aBodyReanim->mLoopCount > 0) {
      aJumpEnds = true;
      mPosX -= 94.0f;
      mAltitude = 0.0f;
    }

    if (aJumpEnds) {
      mZombieAttackRect = Rect(30, 0, 30, 115);
      mZombieRect = Rect(20, 0, 42, 115);
      mZombiePhase = ZombiePhase::PHASE_DOLPHIN_WALKING_IN_POOL;
      StartWalkAnim(0);
    }
  } else if ((mZombiePhase == ZombiePhase::PHASE_DOLPHIN_WALKING_IN_POOL) && ((mX <= 10 && !aBackwards) || (mX > 680 && aBackwards))) {
    mAltitude = -40.0f;
    mZombieHeight = ZombieHeight::HEIGHT_OUT_OF_POOL;
    mZombiePhase = ZombiePhase::PHASE_DOLPHIN_WALKING_WITHOUT_DOLPHIN;

    PoolSplash(false);
    PlayZombieReanim("anim_walk", ReanimLoopType::REANIM_LOOP, 0, 0.0f);
    PickRandomSpeed();
  }
}

void DolphinRider::AddDolphinSplash(int theX) {
  Reanimation *aSplashReanim =
      mApp->AddReanimation(theX, mY + 73, mRenderOrder + 1, ReanimationType::REANIM_SPLASH);
  aSplashReanim->OverrideScale(1.2f, 0.8f);
  mApp->AddTodParticle(theX + 37, mY + 115, mRenderOrder + 1, ParticleEffect::PARTICLE_PLANTING_POOL);
  mApp->PlayFoley(FoleyType::FOLEY_ZOMBIE_ENTERING_WATER);
}

bool DolphinRider::AdjustDrawPos(ZombieDrawPosition &theDrawPos) {
  bool const aIsDraggedUnder = mZombieHeight == ZombieHeight::HEIGHT_DRAGGED_UNDER;
  switch (mZombiePhase) {
  case ZombiePhase::PHASE_DOLPHIN_INTO_POOL: {
    Reanimation const *aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
    if (aBodyReanim->mAnimTime >= 0.56f && aBodyReanim->mAnimTime <= 0.65f) {
      theDrawPos.mClipHeight = 0.0f;
    } else if (aBodyReanim->mAnimTime >= 0.75f) {
      theDrawPos.mClipHeight = -mAltitude - 10.0f;
    }
    break;
  }

  case ZombiePhase::PHASE_DOLPHIN_RIDING:
    theDrawPos.mImageOffsetX += 70.0f;
    theDrawPos.mClipHeight = -mAltitude - (aIsDraggedUnder ? 15.0f : 10.0f);
    break;

  case ZombiePhase::PHASE_DOLPHIN_IN_JUMP: {
    theDrawPos.mImageOffsetX += 70.0f + mAltitude;

    Reanimation const *aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
    if (aBodyReanim->mAnimTime <= 0.06f) {
      theDrawPos.mClipHeight = -mAltitude - 10.0f;
    } else if (aBodyReanim->mAnimTime >= 0.5f && aBodyReanim->mAnimTime <= 0.76f) {
      theDrawPos.mClipHeight = -13.0f;
    }
    break;
  }

  case ZombiePhase::PHASE_ZOMBIE_DYING:
    theDrawPos.mImageOffsetY += 50.0f;
    theDrawPos.mClipHeight = -mAltitude + 44.0f;
    break;

  case ZombiePhase::PHASE_DOLPHIN_WALKING_IN_POOL:
    theDrawPos.mImageOffsetY += 50.0f;
    if (aIsDraggedUnder) {
      theDrawPos.mClipHeight = -mAltitude + 36.0f;
    }
    break;

  case ZombiePhase::PHASE_DOLPHIN_WALKING:
  case ZombiePhase::PHASE_DOLPHIN_WALKING_WITHOUT_DOLPHIN:
    if (mZombieHeight == ZombieHeight::HEIGHT_OUT_OF_POOL) {
      theDrawPos.mClipHeight = -mAltitude;
    }
    break;

  default:
    break;
  }
  return true;
}

bool Snorkel::IsSubmerged() const {
  return mInPool && !mIsEating;
}

bool Snorkel::LeavesBody() const {
  return mZombiePhase != ZombiePhase::PHASE_SNORKEL_INTO_POOL && mZombiePhase != ZombiePhase::PHASE_SNORKEL_WALKING;
}

bool DolphinRider::LeavesBody() const {
  return mZombiePhase == ZombiePhase::PHASE_DOLPHIN_WALKING_IN_POOL;
}
} // namespace Zombies
