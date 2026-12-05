#include "Objects/Zombies/Riders.hpp"

#include <array>

#include "Common/ConstEnums.hpp"
#include "Common/GameConstants.hpp"
#include "Common/Resources.hpp"
#include "Gameplay/Board.hpp"
#include "Gameplay/Challenge.hpp"
#include "Gameplay/LawnGridSize.hpp"
#include "LawnApp.hpp"
#include "Objects/Plant.hpp"
#include "Objects/PlantDefinition.hpp"
#include "Objects/Zombie.hpp"
#include "Objects/ZombieDefinition.hpp"
#include "Objects/ZombieSetup.hpp"
#include "SexyAppFramework/Common.hpp"
#include "SexyAppFramework/Rect.hpp"
#include "TodLib/Attachment.hpp"
#include "TodLib/Reanimator.hpp"
#include "TodLib/TodCommon.hpp"
#include "TodLib/TodDebug.hpp"
#include "TodLib/TodFoley.hpp"
#include "TodLib/TodParticle.hpp"

using namespace Sexy;

namespace Zombies {
constinit const ZombieDefinition PoleVaulter::DEFINITION = {
    .mReanimationType = ReanimationType::REANIM_POLEVAULTER,
    .mZombieValue = 2,
    .mFirstAllowedWave = 5,
    .mPickWeight = 2000,
    .mZombieName = "POLE_VAULTING_ZOMBIE",
    .mTraits = ZombieTraits::HAS_YUCKY_FACE,
    .mLostArm = {
        .mHiddenTracks = {"Zombie_polevaulter_outerarm_lower", "Zombie_outerarm_hand"},
        .mHiddenByPrefix = false,
        .mPositionTrack = "Zombie_polevaulter_outerarm_lower",
        .mStumpTrack = "Zombie_polevaulter_outerarm_upper",
        .mStumpImage = &IMAGE_REANIM_ZOMBIE_POLEVAULTER_OUTERARM_UPPER2,
        .mDroppedImage = &IMAGE_REANIM_ZOMBIE_OUTERARM_HAND,
    },
    .mDroppedHeadImage = &IMAGE_ZOMBIEPOLEVAULTERHEAD,
    .mIconTrack = "anim_walk",
    .mAlmanacIconTrack = "anim_idle",
    .mBoardEdgeX = -150,
    .mEatAnimRate = 20.0f,
    .mBodyHealth = 500,
    .mChewEvents = std::array{0.38f, 0.8f},
    .mDeathFallTime = 0.68f,
    .mImageOffset = std::array{-6, -11},
    .mShadow = ZombieShadow{36.0f, -5.0f, 11.0f},
    .mAlmanacWindowOffset = std::array{2, -3},
    .mPacketCost = 75,
    .mPacketLayout = {0.35f, -8.0f, -12.0f},
    .mIdlesInChimney = false,
};

void PoleVaulter::Setup(ZombieSetup & /*theSetup*/) {
  mBodyHealth = GetDefinition().mBodyHealth;
  mAnimTicksPerFrame = 6;
  mZombiePhase = ZombiePhase::PHASE_POLEVAULTER_PRE_VAULT;
  mHasObject = true;
  mVariant = false;
  mPosX = WIDE_BOARD_WIDTH + 70 + Rand(10);
  if (IsOnBoard()) {
    PlayZombieReanim("anim_run", ReanimLoopType::REANIM_LOOP, 0, 0.0f);
    PickRandomSpeed();
  }
  if (mApp->IsWallnutBowlingLevel()) {
    mZombieAttackRect = Rect(-229, 0, 270, 115);
  } else {
    mZombieAttackRect = Rect(-29, 0, 70, 115);
  }
}

void PoleVaulter::UpdateBehavior() {
  if (mZombiePhase == ZombiePhase::PHASE_POLEVAULTER_PRE_VAULT && mHasHead &&
      mZombieHeight == ZombieHeight::HEIGHT_ZOMBIE_NORMAL) {
    Plant const *aPlant = FindPlantTarget(ZombieAttackType::ATTACKTYPE_VAULT);
    if (aPlant) {
      if (mBoard->mGrid.GetLadderAt(aPlant->mPlantCol, aPlant->mRow)) {
        float const aPlantX = mBoard->mGrid.GridToPixelX(aPlant->mPlantCol, aPlant->mRow) + 40;
        if (aPlantX > mPosX && mZombieHeight == ZombieHeight::HEIGHT_ZOMBIE_NORMAL &&
            mUseLadderCol != aPlant->mPlantCol) {
          mZombieHeight = ZombieHeight::HEIGHT_UP_LADDER;
          mUseLadderCol = aPlant->mPlantCol;
        }
        return;
      }

      mZombiePhase = ZombiePhase::PHASE_POLEVAULTER_IN_VAULT;
      PlayZombieReanim("anim_jump", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 20, 24.0f);

      Reanimation const *aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
      float const aAnimDuration = aBodyReanim->mFrameCount / aBodyReanim->mAnimRate * 100.0f;
      int aJumpDistance = mX - aPlant->mX - 80;
      if (mApp->IsWallnutBowlingLevel()) {
        aJumpDistance = 0;
      }
      mVelX = aJumpDistance / aAnimDuration;
      mHasObject = false;
    }

    if (mApp->IsIZombieLevel() && mBoard->mChallenge->mIZombie.GetBrainTarget(this)) {
      mZombiePhase = ZombiePhase::PHASE_POLEVAULTER_POST_VAULT;
      StartWalkAnim(0);
    }
  } else if (mZombiePhase == ZombiePhase::PHASE_POLEVAULTER_IN_VAULT) {
    Reanimation const *aBodyReanim = mApp->ReanimationGet(mBodyReanimID);

    bool aJumpEnds = false;
    if (aBodyReanim->mAnimTime > 0.6f && aBodyReanim->mAnimTime <= 0.7f) {
      Plant const *aPlant = FindPlantTarget(ZombieAttackType::ATTACKTYPE_VAULT);
      if (aPlant && aPlant->HasTrait(PlantTraits::BLOCKS_VAULT)) {
        mApp->PlayFoley(FoleyType::FOLEY_BONK);
        aJumpEnds = true;
        mApp->AddTodParticle(aPlant->mX + 60, aPlant->mY - 20, mRenderOrder + 1,
                             ParticleEffect::PARTICLE_TALL_NUT_BLOCK);

        mZombieHeight = ZombieHeight::HEIGHT_FALLING;
        mPosX = aPlant->mX;
        mPosY -= 30.0f;
      }
    }

    if (aBodyReanim->mLoopCount > 0) {
      aJumpEnds = true;
      mPosX -= 150.0f;
    }
    if (aBodyReanim->ShouldTriggerTimedEvent(0.2f)) {
      mApp->PlayFoley(FoleyType::FOLEY_GRASSSTEP);
    }
    if (aBodyReanim->ShouldTriggerTimedEvent(0.4f)) {
      mApp->PlayFoley(FoleyType::FOLEY_POLEVAULT);
    }

    if (aJumpEnds) {
      mX = static_cast<int>(mPosX);
      mZombiePhase = ZombiePhase::PHASE_POLEVAULTER_POST_VAULT;
      mZombieAttackRect = Rect(50, 0, 20, 115);

      StartWalkAnim(0);
    } else {
      float const aOldPosX = mPosX;
      mPosX -= 150.0f * aBodyReanim->mAnimTime;
      mPosY = GetPosYBasedOnRow(mRow);
      mPosX = aOldPosX;
    }
  }
}

void PoleVaulter::DropPole() {
  ReanimShowPrefix("Zombie_polevaulter_innerarm", RENDER_GROUP_HIDDEN);
  ReanimShowPrefix("Zombie_polevaulter_innerhand", RENDER_GROUP_HIDDEN);
  ReanimShowPrefix("Zombie_polevaulter_pole", RENDER_GROUP_HIDDEN);
}

void PoleVaulter::OnDropHead(unsigned int /*theDamageFlags*/) {
  DropPole();
}

constinit const ZombieDefinition Digger::DEFINITION = {
    .mReanimationType = ReanimationType::REANIM_DIGGER,
    .mZombieValue = 4,
    .mFirstAllowedWave = 10,
    .mPickWeight = 1000,
    .mZombieName = "DIGGER_ZOMBIE",
    .mTraits = ZombieTraits::IGNORES_LADDERS | ZombieTraits::MOWER_LEAVES_NO_BODY,
    .mCharredTrack = "anim_crumble",
    .mLostArm = {
        .mStumpTrack = "Zombie_digger_outerarm_upper",
        .mStumpImage = &IMAGE_REANIM_ZOMBIE_DIGGER_OUTERARM_UPPER2,
        .mDroppedImage = &IMAGE_ZOMBIEDIGGERARM,
    },
    .mDroppedHeadImage = &IMAGE_ZOMBIEDIGGERHEAD,
    .mLoopSound = FoleyType::FOLEY_DIGGER,
    .mEatAnimRate = 20.0f,
    .mHelmHealth = 100,
    .mBodyRect = Rect(50, 0, 28, 115),
    .mDeathAnimRate = 18.0f,
    .mDeathFallTime = 0.85f,
    .mCharredType = ReanimationType::REANIM_ZOMBIE_CHARRED_DIGGER,
    .mBackwardsCharredOffsetX = 14.0f,
    .mShadow = ZombieShadow{17.0f, 14.0f, 5.0f},
    .mIceTrap = ZombieOverlay{19.0f, 0.0f, 1.0f},
    .mExtraReanims = std::array{ReanimationType::REANIM_DIGGER_DIRT, ReanimationType::REANIM_ZOMBIE_CHARRED_DIGGER, ReanimationType::REANIM_NONE},
    .mPacketCost = 125,
    .mPacketLayout = {0.35f, -3.0f, -10.0f},
};

void Digger::Setup(ZombieSetup &theSetup) {
  mArmor.mHelmType = HelmType::HELMTYPE_DIGGER;
  mArmor.mHelmHealth = GetDefinition().mHelmHealth;
  mVariant = false;
  mHasObject = true;
  mZombieRect = GetDefinition().mBodyRect;

  Reanimation *aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
  aBodyReanim->SetTruncateDisappearingFrames(nullptr, false);

  if (!IsOnBoard()) {
    mZombiePhase = ZombiePhase::PHASE_DIGGER_CUTSCENE;
  } else {
    mZombiePhase = ZombiePhase::PHASE_DIGGER_TUNNELING;
    AddAttachedParticle(60, 100, ParticleEffect::PARTICLE_DIGGER_TUNNEL);
    theSetup.mRenderOffset = 7;
    PlayZombieReanim("anim_dig", ReanimLoopType::REANIM_LOOP_FULL_LAST_FRAME, 0, 12.0f);
    PickRandomSpeed();
  }
}

void Digger::LoseAxe() {
  if (mZombiePhase == ZombiePhase::PHASE_DIGGER_TUNNELING) {
    mZombiePhase = ZombiePhase::PHASE_DIGGER_TUNNELING_PAUSE_WITHOUT_AXE;
    mPhaseCounter = 200;
    SetAnimRate(0.0f);
    UpdateAnimSpeed();
    AttachmentDetachCrossFadeParticleType(mAttachmentID, ParticleEffect::PARTICLE_DIGGER_TUNNEL, nullptr);
    StopZombieSound();
  }

  mHasObject = false;
  ReanimShowTrack("Zombie_digger_pickaxe", RENDER_GROUP_HIDDEN);
  ReanimShowTrack("Zombie_digger_dirt", RENDER_GROUP_HIDDEN);
}

void Digger::UpdateBehavior() {
  if (mZombiePhase == ZombiePhase::PHASE_DIGGER_TUNNELING) {
    if (mPosX < 10.0f) {
      mAltitude = -120.0f;
      mZombiePhase = ZombiePhase::PHASE_DIGGER_RISING;
      mPhaseCounter = 130;
      PlayZombieReanim("anim_drill", ReanimLoopType::REANIM_LOOP, 0, 20.0f);

      mApp->PlayFoley(FoleyType::FOLEY_DIRT_RISE);
      mApp->PlayFoley(FoleyType::FOLEY_WAKEUP);
      AttachmentDetachCrossFadeParticleType(mAttachmentID, ParticleEffect::PARTICLE_DIGGER_TUNNEL, nullptr);
      StopZombieSound();

      mApp->AddTodParticle(mPosX + 60.0f, mPosY + 118.0f, mRenderOrder + 1, ParticleEffect::PARTICLE_DIGGER_RISE);
      Reanimation *aDirtReanim = mApp->AddReanimation(mPosX + 13.0f, mPosY + 97.0f, mRenderOrder + 1,
                                                      ReanimationType::REANIM_DIGGER_DIRT);
      aDirtReanim->mAnimRate = 24.0f;
    }
  } else if (mZombiePhase == ZombiePhase::PHASE_DIGGER_RISING) {
    if (mPhaseCounter > 40) {
      mAltitude = TodAnimateCurve(130, 40, mPhaseCounter, -120, 20, TodCurves::CURVE_EASE_OUT);
    } else {
      mAltitude = TodAnimateCurve(30, 0, mPhaseCounter, 20, 0, TodCurves::CURVE_EASE_IN);
    }

    if (mPhaseCounter == 30) {
      PlayZombieReanim("anim_landing", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 0, 12.0f);
    }

    if (mPhaseCounter == 0) {
      mAltitude = 0.0f;
      mZombiePhase = ZombiePhase::PHASE_DIGGER_STUNNED;
      PlayZombieReanim("anim_dizzy", ReanimLoopType::REANIM_LOOP, 10, 12.0f);
    }
  } else if (mZombiePhase == ZombiePhase::PHASE_DIGGER_TUNNELING_PAUSE_WITHOUT_AXE) {
    if (mPhaseCounter == 150) {
      AddAttachedReanim(23, 93, ReanimationType::REANIM_ZOMBIE_SURPRISE);
    }

    if (mPhaseCounter == 0) {
      mAltitude = -120.f;
      mZombiePhase = ZombiePhase::PHASE_DIGGER_RISE_WITHOUT_AXE;
      mPhaseCounter = 130;
      PlayZombieReanim("anim_landing", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 0, 0.0f);

      mApp->PlayFoley(FoleyType::FOLEY_DIRT_RISE);
      mApp->AddTodParticle(mPosX + 60.0f, mPosY + 118.0f, mRenderOrder + 1, ParticleEffect::PARTICLE_DIGGER_RISE);
      Reanimation *aDirtReanim = mApp->AddReanimation(mPosX + 13.0f, mPosY + 97.0f, mRenderOrder + 1,
                                                      ReanimationType::REANIM_DIGGER_DIRT);
      aDirtReanim->mAnimRate = 24.0f;
    }
  } else if (mZombiePhase == ZombiePhase::PHASE_DIGGER_RISE_WITHOUT_AXE) {
    if (mPhaseCounter > 40) {
      mAltitude = TodAnimateCurve(130, 40, mPhaseCounter, -120, 20, TodCurves::CURVE_EASE_OUT);
    } else {
      mAltitude = TodAnimateCurve(30, 0, mPhaseCounter, 20, 0, TodCurves::CURVE_EASE_IN);
    }

    if (mPhaseCounter == 30) {
      PlayZombieReanim("anim_landing", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 20, 12.0f);
    }

    if (mPhaseCounter == 0) {
      mAltitude = 0.0f;
      mZombiePhase = ZombiePhase::PHASE_DIGGER_WALKING_WITHOUT_AXE;
      StartWalkAnim(20);
    }
  } else if (mZombiePhase == ZombiePhase::PHASE_DIGGER_STUNNED) {
    Reanimation const *aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
    if (aBodyReanim->mLoopCount > 1) {
      mZombiePhase = ZombiePhase::PHASE_DIGGER_WALKING;
      StartWalkAnim(20);
    }
  }
}

bool Digger::WalksBackwards() const {
  if (mZombiePhase == ZombiePhase::PHASE_DIGGER_RISING || mZombiePhase == ZombiePhase::PHASE_DIGGER_STUNNED ||
      mZombiePhase == ZombiePhase::PHASE_DIGGER_WALKING) {
    return true;
  }
  return (mZombiePhase == ZombiePhase::PHASE_ZOMBIE_DYING || mZombiePhase == ZombiePhase::PHASE_ZOMBIE_BURNED ||
          mZombiePhase == ZombiePhase::PHASE_ZOMBIE_MOWERED) &&
         mHasObject;
}

constinit const ZombieDefinition Pogo::DEFINITION = {
    .mReanimationType = ReanimationType::REANIM_POGO,
    .mZombieValue = 4,
    .mFirstAllowedWave = 10,
    .mPickWeight = 1000,
    .mZombieName = "POGO_ZOMBIE",
    .mTraits = ZombieTraits::CONTINUOUS_SPRITE_WALK,
    .mLostArm = {
        .mStumpImage = &IMAGE_REANIM_ZOMBIE_POGO_OUTERARM_UPPER2,
        .mDroppedImage = &IMAGE_REANIM_ZOMBIE_OUTERARM_HAND,
    },
    .mIconTrack = "anim_pogo",
    .mFixedWalkSpeed = 0.45f,
    .mRowOffsetY = 16.0f,
    .mDaisiesOffset = std::array{20.0f, 220.0f},
    .mBodyHealth = 500,
    .mAttackRect = Rect(10, 0, 30, 115),
    .mHeadParticle = ParticleEffect::PARTICLE_ZOMBIE_POGO_HEAD,
    .mDeathFallTime = 0.84f,
    .mImageOffset = std::array{0, 16},
    .mIceTrap = ZombieOverlay{36.0f, 20.0f, 1.0f},
    .mButter = ZombieOverlay{0.0f, -5.0f, 1.0f},
    .mAlmanacWindowOffset = std::array{0, -3},
    .mPacketCost = 200,
    .mPacketLayout = {0.35f, -3.0f, -10.0f},
};

void Pogo::Setup(ZombieSetup & /*theSetup*/) {
  mVariant = false;
  mZombiePhase = ZombiePhase::PHASE_POGO_BOUNCING;
  mPhaseCounter = Rand(POGO_BOUNCE_TIME) + 1;
  mHasObject = true;
  mBodyHealth = GetDefinition().mBodyHealth;
  mZombieAttackRect = GetDefinition().mAttackRect;
  PlayZombieReanim("anim_pogo", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 0, 40.0f);
  mApp->ReanimationGet(mBodyReanimID)->mAnimTime = 1.0f;
}

void Pogo::Break(unsigned int theDamageFlags) {
  if (!mHasObject) {
    return;
  }

  if (!TestBit(theDamageFlags, static_cast<int>(DamageFlags::DAMAGE_DOESNT_LEAVE_BODY))) {

    float aPosX = 0.0f;
    float aPosY = 0.0f;
    GetTrackPosition("Zombie_pogo_stick", aPosX, aPosY);
    TodParticleSystem *aParticle =
        mApp->AddTodParticle(aPosX, aPosY + 30.0f, mRenderOrder + 1, ParticleEffect::PARTICLE_ZOMBIE_POGO);
    OverrideParticleScale(aParticle);
  }

  TOD_ASSERT(mZombiePhase != ZombiePhase::PHASE_ZOMBIE_DYING && mZombiePhase != ZombiePhase::PHASE_ZOMBIE_BURNED &&
             !mDead);

  mZombieHeight = ZombieHeight::HEIGHT_FALLING;
  mZombiePhase = ZombiePhase::PHASE_ZOMBIE_NORMAL;
  StartWalkAnim(0);
  mZombieRect = Rect(36, 17, 42, 115);
  mZombieAttackRect = Rect(20, 17, 50, 115);
  mArmor.mShieldHealth = 0;
  mArmor.mShieldType = ShieldType::SHIELDTYPE_NONE;
  mHasObject = false;
}

bool Pogo::IsBouncing() const {
  return mZombiePhase >= ZombiePhase::PHASE_POGO_BOUNCING && mZombiePhase <= ZombiePhase::PHASE_POGO_FORWARD_BOUNCE_7;
}

void Pogo::UpdateEveryFrame() {
  if (IsDeadOrDying() || mStatus.IsImmobilized() || !IsBouncing() || mZombieHeight == ZombieHeight::HEIGHT_IN_TO_CHIMNEY) {
    return;
  }

  float aHeight = 40.0f;
  if (mZombiePhase >= ZombiePhase::PHASE_POGO_HIGH_BOUNCE_1 && mZombiePhase <= ZombiePhase::PHASE_POGO_HIGH_BOUNCE_6) {
    aHeight = 50.0f + 20.0f * (static_cast<int>(mZombiePhase) - static_cast<int>(ZombiePhase::PHASE_POGO_HIGH_BOUNCE_1));
  } else if (mZombiePhase == ZombiePhase::PHASE_POGO_FORWARD_BOUNCE_2) {
    aHeight = 90.0f;
  } else if (mZombiePhase == ZombiePhase::PHASE_POGO_FORWARD_BOUNCE_7) {
    aHeight = 170.0f;
  }
  mAltitude = TodAnimateCurveFloat(POGO_BOUNCE_TIME, 0, mPhaseCounter, 9.0f, aHeight + 9.0f,
                                   TodCurves::CURVE_BOUNCE_SLOW_MIDDLE);
  mFrame = ClampInt(static_cast<int>(3 - mAltitude / 3), 0, 3);

  if (mPhaseCounter == 7) {
    Reanimation *aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
    aBodyReanim->mAnimTime = 0.0f;
    aBodyReanim->mLoopType = ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD;
  }
  if (IsOnBoard() && mPhaseCounter == 5) {
    mApp->PlayFoley(FoleyType::FOLEY_POGO_ZOMBIE);
  }

  if (mZombieHeight == ZombieHeight::HEIGHT_UP_TO_HIGH_GROUND) {
    mAltitude += HIGH_GROUND_HEIGHT;
    mZombieHeight = ZombieHeight::HEIGHT_ZOMBIE_NORMAL;
  } else if (mZombieHeight == ZombieHeight::HEIGHT_DOWN_OFF_HIGH_GROUND) {
    mOnHighGround = false;
    mZombieHeight = ZombieHeight::HEIGHT_ZOMBIE_NORMAL;
  } else if (mOnHighGround) {
    mAltitude += HIGH_GROUND_HEIGHT;
  }

  if (mZombiePhase == ZombiePhase::PHASE_POGO_FORWARD_BOUNCE_2 && mPhaseCounter == 70) {
    Plant const *aPlant = FindPlantTarget(ZombieAttackType::ATTACKTYPE_VAULT);
    if (aPlant && aPlant->HasTrait(PlantTraits::BLOCKS_VAULT)) {
      mApp->PlayFoley(FoleyType::FOLEY_BONK);
      mApp->AddTodParticle(aPlant->mX + 60, aPlant->mY - 20, mRenderOrder + 1,
                           ParticleEffect::PARTICLE_TALL_NUT_BLOCK);

      mArmor.mShieldType = ShieldType::SHIELDTYPE_NONE;
      Break(0U);
      return;
    }
  }

  if (mPhaseCounter != 0) {
    return;
  }

  Plant const *aPlant = nullptr;
  if (IsOnBoard()) {
    aPlant = FindPlantTarget(ZombieAttackType::ATTACKTYPE_VAULT);
  }
  if (aPlant == nullptr) {
    mZombiePhase = ZombiePhase::PHASE_POGO_BOUNCING;

    PickRandomSpeed();
    mPhaseCounter = POGO_BOUNCE_TIME;
    return;
  }

  if (mZombiePhase == ZombiePhase::PHASE_POGO_HIGH_BOUNCE_1) {
    mZombiePhase = ZombiePhase::PHASE_POGO_FORWARD_BOUNCE_2;
    mVelX = (mX - aPlant->mX + 60) / static_cast<float>(POGO_BOUNCE_TIME);
    mPhaseCounter = POGO_BOUNCE_TIME;
  } else {
    mZombiePhase = ZombiePhase::PHASE_POGO_HIGH_BOUNCE_1;
    mVelX = 0.0f;
    mPhaseCounter = POGO_BOUNCE_TIME;
  }
}

void Pogo::OnMowered() {
  DropHead(0U);
  mAltitude = 0.0f;
}

void Pogo::OnArmDamage(Reanimation *theBodyReanim) {
  theBodyReanim->SetImageOverride("Zombie_pogo_stickhands", IMAGE_REANIM_ZOMBIE_POGO_STICKHANDS2);
  theBodyReanim->SetImageOverride("Zombie_pogo_stick", IMAGE_REANIM_ZOMBIE_POGO_STICKDAMAGE2);
  theBodyReanim->SetImageOverride("Zombie_pogo_stick2", IMAGE_REANIM_ZOMBIE_POGO_STICK2DAMAGE2);
}

constinit const ZombieDefinition Balloon::DEFINITION = {
    .mReanimationType = ReanimationType::REANIM_BALLOON,
    .mZombieValue = 2,
    .mFirstAllowedWave = 10,
    .mPickWeight = 2000,
    .mZombieName = "BALLOON_ZOMBIE",
    .mTraits = ZombieTraits::CONTINUOUS_SPRITE_WALK,
    .mLostArm = {
        .mStumpImage = &IMAGE_REANIM_ZOMBIE_BALLOON_OUTERARM_UPPER2,
        .mDroppedImage = &IMAGE_REANIM_ZOMBIE_OUTERARM_HAND,
    },
    .mAppearSound = FoleyType::FOLEY_BALLOONINFLATE,
    .mRowOffsetY = 30.0f,
    .mEatAnimRate = 20.0f,
    .mDaisiesOffset = std::array{130.0f, 130.0f},
    .mMowerMinOverlap = 20,
    .mFlyingHealth = 20,
    .mBodyRect = Rect(36, 30, 42, 115),
    .mAttackRect = Rect(20, 30, 50, 115),
    .mChewParticleOffset = std::array{0.0f, 47.0f},
    .mHeadParticle = ParticleEffect::PARTICLE_ZOMBIE_BALLOON_HEAD,
    .mDeathFallTime = 0.68f,
    .mShadowOffsetY = 13.0f,
    .mCharredOffset = std::array{0.0f, 31.0f},
    .mImageOffset = std::array{0, 17},
    .mIceTrap = ZombieOverlay{37.0f, 27.0f, 1.0f},
    .mAlmanacPortraitOffset = std::array{0, -20},
    .mPacketCost = 150,
    .mPacketLayout = {0.35f, -3.0f, -5.0f},
};

void Balloon::Setup(ZombieSetup & /*theSetup*/) {
  Reanimation *aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
  aBodyReanim->SetTruncateDisappearingFrames(nullptr, false);

  if (IsOnBoard()) {
    mAltitude = 25.0f;
    mZombiePhase = ZombiePhase::PHASE_BALLOON_FLYING;
    PlayZombieReanim("anim_idle", ReanimLoopType::REANIM_LOOP, 0, aBodyReanim->mAnimRate);
  } else {
    float const aAnimRate = RandRangeFloat(8.0f, 10.0f);
    SetAnimRate(aAnimRate);
  }

  Reanimation *aPropellerReanim = mApp->AddReanimation(0.0f, 0.0f, 0, GetDefinition().mReanimationType);
  aPropellerReanim->SetFramesForLayer("Propeller");
  aPropellerReanim->mLoopType = ReanimLoopType::REANIM_LOOP_FULL_LAST_FRAME;
  aPropellerReanim->AttachToAnotherReanimation(aBodyReanim, "hat");

  mArmor.mFlyingHealth = GetDefinition().mFlyingHealth;
  mZombieRect = GetDefinition().mBodyRect;
  mZombieAttackRect = GetDefinition().mAttackRect;
  mVariant = false;
}

void Balloon::LandFlyer(unsigned int theDamageFlags) {
  if (!TestBit(theDamageFlags, static_cast<int>(DamageFlags::DAMAGE_DOESNT_LEAVE_BODY)) &&
      mZombiePhase == ZombiePhase::PHASE_BALLOON_FLYING) {
    mApp->PlaySample(SOUND_BALLOON_POP);
    mZombiePhase = ZombiePhase::PHASE_BALLOON_POPPING;
    PlayZombieReanim("anim_pop", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 20, 24.0f);
  }

  if (mBoard && mRow >= 0 && mRow < MAX_GRID_SIZE_Y &&
      mBoard->mGrid.mPlantRow[mRow] == PlantRowType::PLANTROW_POOL) {
    DieWithLoot();
  } else {
    mZombieHeight = ZombieHeight::HEIGHT_FALLING;
  }
}

void Balloon::UpdateBehavior() {
  if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_HIGH_GRAVITY && mPosX < 720.0f) {
    mAltitude -= 0.1f;
    if (mAltitude < -35.0f) {
      LandFlyer(0U);
    }
  }

  if (mZombiePhase == ZombiePhase::PHASE_BALLOON_POPPING) {
    Reanimation const *aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
    if (aBodyReanim->mLoopCount > 0) {
      mZombiePhase = ZombiePhase::PHASE_BALLOON_WALKING;
      StartWalkAnim(0);
    }
  }

  if (mApp->IsIZombieLevel() && mZombiePhase == ZombiePhase::PHASE_BALLOON_FLYING &&
      mBoard->mChallenge->mIZombie.GetBrainTarget(this)) {
    LandFlyer(0U);
  }
}

void Balloon::OnDropHead(unsigned int /*theDamageFlags*/) {
  ReanimShowPrefix("anim_hat", RENDER_GROUP_HIDDEN);
  ReanimShowPrefix("hat", RENDER_GROUP_HIDDEN);
}

void Balloon::SpinPropeller(bool theSpinning) {
  Reanimation *aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
  ReanimatorTrackInstance const *aHatTrackInstance = aBodyReanim->GetTrackInstanceByName("hat");
  Reanimation *aPropellerReanim = FindReanimAttachment(aHatTrackInstance->mAttachmentID);
  if (aPropellerReanim) {
    if (theSpinning) {
      aPropellerReanim->mAnimRate = aPropellerReanim->mDefinition->mFPS;
    } else {
      aPropellerReanim->mAnimRate = 0.0f;
    }
  }
}

void PoleVaulter::OnMowered() {
  DropPole();
}

bool Pogo::CanBeFrozen() const {
  return !IsBouncing();
}

// Its bouncing takes the height of the ground into account.
void Pogo::UpdateZombieHighGround() {
}

void Pogo::OnDropHead(unsigned int theDamageFlags) {
  Break(theDamageFlags);
}

void Pogo::OnButtered() {
  mAltitude = 0.0f;
  if (mOnHighGround) {
    mAltitude += HIGH_GROUND_HEIGHT;
  }
}

void Pogo::OnDying() {
  mAltitude = 0.0f;
}

void Balloon::OnMowered() {
  DropHead(0U);
}

void Balloon::OnFrozen() {
  SpinPropeller(false);
}

void Balloon::OnThawed() {
  SpinPropeller(true);
}

void Balloon::OnButtered() {
  SpinPropeller(false);
}

void Balloon::OnButterRemoved() {
  SpinPropeller(true);
}

void Balloon::OnBurnInPlace() {
  SpinPropeller(false);
}
} // namespace Zombies
