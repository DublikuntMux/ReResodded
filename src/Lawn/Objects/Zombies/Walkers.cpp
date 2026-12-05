#include "Objects/Zombies/Walkers.hpp"

#include <algorithm>
#include <array>

#include "Common/ConstEnums.hpp"
#include "Common/GameConstants.hpp"
#include "Common/Resources.hpp"
#include "Gameplay/Board.hpp"
#include "Gameplay/Challenge.hpp"
#include "LawnApp.hpp"
#include "Objects/CoinType.hpp"
#include "Objects/Plant.hpp"
#include "Objects/Zombie.hpp"
#include "Objects/ZombieDefinition.hpp"
#include "Objects/ZombieSetup.hpp"
#include "Save/PlayerInfo.hpp"
#include "SexyAppFramework/Common.hpp"
#include "SexyAppFramework/Rect.hpp"
#include "System/Achievements.hpp"
#include "TodLib/Attachment.hpp"
#include "TodLib/Reanimator.hpp"
#include "TodLib/TodCommon.hpp"
#include "TodLib/TodFoley.hpp"
#include "TodLib/TodParticle.hpp"

using namespace Sexy;

namespace Zombies {
constinit const ZombieDefinition Normal::DEFINITION = {
    .mReanimationType = ReanimationType::REANIM_ZOMBIE,
    .mZombieValue = 1,
    .mFirstAllowedWave = 1,
    .mPickWeight = 4000,
    .mZombieName = "ZOMBIE",
    .mTraits = ZombieTraits::CAN_ENTER_POOL | ZombieTraits::HAS_YUCKY_FACE |
               ZombieTraits::CAN_DANCE_IN_DANCE_MODE,
    .mDeathFallTime = 0.77f,
    .mDeath2FallTime = 0.71f,
    .mSuperlongDeathFallTime = 0.788f,
    .mPacketCost = 50,
    .mPacketLayout = {0.35f, -3.0f, -7.0f},
};

void Normal::Setup(ZombieSetup & /*theSetup*/) {
  LoadPlainZombieReanim();
}

constinit const ZombieDefinition DuckyTube::DEFINITION = {
    .mReanimationType = ReanimationType::REANIM_ZOMBIE,
    .mZombieValue = 1,
    .mFirstAllowedWave = 5,
    .mPickWeight = 0,
    .mZombieName = "DUCKY_TUBE_ZOMBIE",
    .mTraits = ZombieTraits::HAS_YUCKY_FACE,
    .mLayerChanges = std::array<ZombieLayerChange, 3>{ZombieLayerChange{.mTrack = "Zombie_duckytube", .mGroup = RENDER_GROUP_NORMAL}},
    .mDeathFallTime = 0.77f,
    .mDeath2FallTime = 0.71f,
    .mSuperlongDeathFallTime = 0.788f,
};

constinit const ZombieDefinition Conehead::DEFINITION = {
    .mReanimationType = ReanimationType::REANIM_ZOMBIE,
    .mZombieValue = 2,
    .mFirstAllowedWave = 1,
    .mPickWeight = 4000,
    .mZombieName = "CONEHEAD_ZOMBIE",
    .mTraits = ZombieTraits::CAN_ENTER_POOL | ZombieTraits::HAS_YUCKY_FACE |
               ZombieTraits::CAN_DANCE_IN_DANCE_MODE,
    .mSeaweedHeadTrack = "anim_cone",
    .mLayerChanges = std::array<ZombieLayerChange, 3>{
        ZombieLayerChange{.mTrack = "anim_cone", .mGroup = RENDER_GROUP_NORMAL},
        ZombieLayerChange{.mTrack = "anim_hair"},
    },
    .mSeaweedHeadX = 37.0f,
    .mHelmHealth = 370,
    .mDeathFallTime = 0.77f,
    .mDeath2FallTime = 0.71f,
    .mSuperlongDeathFallTime = 0.788f,
    .mAlmanacWindowOffset = std::array{0, 12},
    .mPacketCost = 75,
    .mPacketLayout = {0.35f, -3.0f, -7.0f},
};

void Conehead::Setup(ZombieSetup & /*theSetup*/) {
  LoadPlainZombieReanim();
  ReanimShowPrefix("anim_cone", RENDER_GROUP_NORMAL);
  ReanimShowPrefix("anim_hair", RENDER_GROUP_HIDDEN);
  mArmor.mHelmType = HelmType::HELMTYPE_TRAFFIC_CONE;
  mArmor.mHelmHealth = GetDefinition().mHelmHealth;
}

constinit const ZombieDefinition Buckethead::DEFINITION = {
    .mReanimationType = ReanimationType::REANIM_ZOMBIE,
    .mZombieValue = 4,
    .mFirstAllowedWave = 1,
    .mPickWeight = 3000,
    .mZombieName = "BUCKETHEAD_ZOMBIE",
    .mTraits = ZombieTraits::CAN_ENTER_POOL | ZombieTraits::HAS_YUCKY_FACE |
               ZombieTraits::CAN_DANCE_IN_DANCE_MODE,
    .mSeaweedHeadTrack = "anim_bucket",
    .mLayerChanges = std::array<ZombieLayerChange, 3>{
        ZombieLayerChange{.mTrack = "anim_bucket", .mGroup = RENDER_GROUP_NORMAL},
        ZombieLayerChange{.mTrack = "anim_hair"},
    },
    .mSeaweedHeadX = 37.0f,
    .mHelmHealth = 1100,
    .mDeathFallTime = 0.77f,
    .mDeath2FallTime = 0.71f,
    .mSuperlongDeathFallTime = 0.788f,
    .mAlmanacWindowOffset = std::array{0, 9},
    .mPacketCost = 125,
    .mPacketLayout = {0.35f, -3.0f, -7.0f},
};

void Buckethead::Setup(ZombieSetup & /*theSetup*/) {
  LoadPlainZombieReanim();
  ReanimShowPrefix("anim_bucket", RENDER_GROUP_NORMAL);
  ReanimShowPrefix("anim_hair", RENDER_GROUP_HIDDEN);
  mArmor.mHelmType = HelmType::HELMTYPE_PAIL;
  mArmor.mHelmHealth = GetDefinition().mHelmHealth;
}

constinit const ZombieDefinition ScreenDoor::DEFINITION = {
    .mReanimationType = ReanimationType::REANIM_ZOMBIE,
    .mZombieValue = 4,
    .mFirstAllowedWave = 5,
    .mPickWeight = 3500,
    .mZombieName = "SCREEN_DOOR_ZOMBIE",
    .mTraits = ZombieTraits::HAS_YUCKY_FACE,
    .mShieldHealth = 1100,
    .mDeathFallTime = 0.77f,
    .mDeath2FallTime = 0.71f,
    .mSuperlongDeathFallTime = 0.788f,
    .mPacketCost = 100,
    .mPacketLayout = {0.35f, -3.0f, -10.0f},
    .mHasDoorArms = true,
};

void ScreenDoor::Setup(ZombieSetup & /*theSetup*/) {
  mArmor.mShieldType = ShieldType::SHIELDTYPE_DOOR;
  mArmor.mShieldHealth = GetDefinition().mShieldHealth;
  LoadPlainZombieReanim();
  mArmor.AttachShield(*this);
}

constinit const ZombieDefinition Flag::DEFINITION = {
    .mReanimationType = ReanimationType::REANIM_ZOMBIE,
    .mZombieValue = 1,
    .mFirstAllowedWave = 1,
    .mPickWeight = 0,
    .mZombieName = "FLAG_ZOMBIE",
    .mTraits = ZombieTraits::CAN_ENTER_POOL | ZombieTraits::HAS_YUCKY_FACE |
               ZombieTraits::USES_FIRST_WALK_ANIMATION,
    .mLayerChanges = std::array<ZombieLayerChange, 3>{
        ZombieLayerChange{.mTrack = "anim_innerarm"},
        ZombieLayerChange{.mTrack = "Zombie_flaghand", .mGroup = RENDER_GROUP_NORMAL, .mIsPrefix = false},
        ZombieLayerChange{.mTrack = "Zombie_innerarm_screendoor", .mGroup = RENDER_GROUP_NORMAL, .mIsPrefix = false},
    },
    .mFixedWalkSpeed = 0.45f,
    .mDeathFallTime = 0.77f,
    .mDeath2FallTime = 0.71f,
    .mSuperlongDeathFallTime = 0.788f,
    .mAlmanacWindowOffset = std::array{2, 10},
};

void Flag::Setup(ZombieSetup & /*theSetup*/) {
  mHasObject = true;
  LoadPlainZombieReanim();

  Reanimation *aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
  Reanimation *aFlagReanim = mApp->AddReanimation(0.0f, 0.0f, 0, ReanimationType::REANIM_FLAG);
  aFlagReanim->PlayReanim("Zombie_flag", ReanimLoopType::REANIM_LOOP, 0, 15.0f);
  mSpecialHeadReanimID = mApp->ReanimationGetID(aFlagReanim);
  ReanimatorTrackInstance *aTrackInstance = aBodyReanim->GetTrackInstanceByName("Zombie_flaghand");
  AttachReanim(aTrackInstance->mAttachmentID, aFlagReanim, 0.0f, 0.0f);
  aBodyReanim->mFrameBasePose = 0;

  if (mApp->mPlayerInfo != nullptr && mApp->mPlayerInfo->mNumZombatars > 0 &&
      mApp->mPlayerInfo->mZombatarIndex > -1 &&
      mApp->mPlayerInfo->mZombatarIndex < std::min(mApp->mPlayerInfo->mNumZombatars, MAX_NUM_ZOMBATARS)) {
    mCosmetics.SetupZombatar(*this);
    mCosmetics.UpdateZombatar(*this, mApp->mPlayerInfo->mZombatars[mApp->mPlayerInfo->mZombatarIndex]);
  }

  mPosX = WIDE_BOARD_WIDTH;
}

void Flag::DropFlag() {
  if (!mHasObject) {
    return;
  }

  mApp->RemoveReanimation(mSpecialHeadReanimID);
  ReanimShowPrefix("anim_innerarm", RENDER_GROUP_NORMAL);
  ReanimShowTrack("Zombie_flaghand", RENDER_GROUP_HIDDEN);
  ReanimShowTrack("Zombie_innerarm_screendoor", RENDER_GROUP_HIDDEN);
  mHasObject = false;

  float aFlagPosX = 0.0f;
  float aFlagPosY = 0.0f;
  GetTrackPosition("Zombie_flaghand", aFlagPosX, aFlagPosY);
  TodParticleSystem *aParticle = mApp->AddTodParticle(aFlagPosX + 6.0f, aFlagPosY - 45.0f, mRenderOrder + 1,
                                                      ParticleEffect::PARTICLE_ZOMBIE_FLAG);
  OverrideParticleColor(aParticle);
  OverrideParticleScale(aParticle);
}

void Flag::OnArmDamage(Reanimation * /*theBodyReanim*/) {
  Reanimation *aFlagReanim = mApp->ReanimationTryToGet(mSpecialHeadReanimID);
  if (aFlagReanim) {
    aFlagReanim->SetImageOverride("Zombie_flag", IMAGE_REANIM_ZOMBIE_FLAG3);
  }
}

constinit const ZombieDefinition Newspaper::DEFINITION = {
    .mReanimationType = ReanimationType::REANIM_ZOMBIE_NEWSPAPER,
    .mZombieValue = 2,
    .mFirstAllowedWave = 1,
    .mPickWeight = 1000,
    .mZombieName = "NEWSPAPER_ZOMBIE",
    .mTraits = ZombieTraits::HAS_YUCKY_FACE,
    .mLayerChanges = std::array<ZombieLayerChange, 3>{ZombieLayerChange{.mTrack = "Zombie_paper_paper"}},
    .mLostArm = {
        .mHiddenTracks = {"Zombie_paper_hands", "Zombie_paper_leftarm_lower"},
        .mHiddenByPrefix = false,
        .mPositionTrack = "Zombie_paper_leftarm_lower",
        .mStumpTrack = "Zombie_paper_leftarm_upper",
        .mStumpImage = &IMAGE_REANIM_ZOMBIE_PAPER_LEFTARM_UPPER2,
        .mDroppedImage = &IMAGE_REANIM_ZOMBIE_PAPER_LEFTARM_LOWER,
    },
    .mShieldHealth = 150,
    .mAttackRect = Rect(20, 0, 50, 115),
    .mChewEvents = std::array{0.42f, 0.42f},
    .mHeadParticle = ParticleEffect::PARTICLE_ZOMBIE_NEWSPAPER_HEAD,
    .mDeathFallTime = 0.63f,
    .mShadow = ZombieShadow{29.0f, 5.0f, 4.0f},
};

void Newspaper::Setup(ZombieSetup & /*theSetup*/) {
  mZombieAttackRect = GetDefinition().mAttackRect;
  mZombiePhase = ZombiePhase::PHASE_NEWSPAPER_READING;
  mArmor.mShieldType = ShieldType::SHIELDTYPE_NEWSPAPER;
  mArmor.mShieldHealth = GetDefinition().mShieldHealth;
  mVariant = false;
  mArmor.AttachShield(*this);
}

void Newspaper::UpdateBehavior() {
  if (mZombiePhase == ZombiePhase::PHASE_NEWSPAPER_MADDENING) {
    Reanimation *aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
    if (aBodyReanim->mLoopCount > 0) {
      mZombiePhase = ZombiePhase::PHASE_NEWSPAPER_MAD;
      if (mBoard->CountZombiesOnScreen() <= 10 && mHasHead) {
        mApp->PlayFoley(FoleyType::FOLEY_NEWSPAPER_RARRGH);
      }

      StartWalkAnim(20);
      aBodyReanim->SetImageOverride("anim_head1", IMAGE_REANIM_ZOMBIE_PAPER_MADHEAD);
    }
  }
}

constinit const ZombieDefinition Football::DEFINITION = {
    .mReanimationType = ReanimationType::REANIM_ZOMBIE_FOOTBALL,
    .mZombieValue = 7,
    .mFirstAllowedWave = 5,
    .mPickWeight = 2000,
    .mZombieName = "FOOTBALL_ZOMBIE",
    .mTraits = ZombieTraits::SQUASH_EXTRA_TARGET_RANGE,
    .mLostArm = {
        .mHiddenTracks = {"Zombie_football_leftarm_lower", "Zombie_football_leftarm_hand"},
        .mPositionTrack = "Zombie_football_leftarm_hand",
        .mStumpTrack = "Zombie_football_leftarm_upper",
        .mStumpImage = &IMAGE_REANIM_ZOMBIE_FOOTBALL_LEFTARM_UPPER2,
        .mDroppedImage = &IMAGE_REANIM_ZOMBIE_FOOTBALL_LEFTARM_HAND,
    },
    .mDroppedHeadImage = &IMAGE_ZOMBIEFOOTBALLHEAD,
    .mBoardEdgeX = -175,
    .mFastWalkSpeed = std::array{0.66f, 0.68f},
    .mDaisiesOffset = std::array{180.0f, 100.0f},
    .mSquashMinOverlap = -20,
    .mHelmHealth = 1400,
    .mBodyRect = Rect(50, 0, 57, 115),
    .mDeathAnimRate = 24.0f,
    .mDeathFallTime = 0.52f,
    .mPoolHouseBacktrack = 10.0f,
    .mRoofHouseOffset = std::array{-14.0f, 0.0f},
    .mMiniatureReanimOffsetY = 20.0f,
    .mImageOffset = std::array{0, -16},
    .mPotAppearance = {.mOffsetX = 1.0f, .mOffsetY = 16.0f},
    .mAlmanacWindowOffset = std::array{-15, -1},
    .mAlmanacPortraitOffset = std::array{-10, 0},
    .mPacketCost = 175,
    .mPacketLayout = {0.33f, -7.0f, -9.0f},
};

void Football::Setup(ZombieSetup & /*theSetup*/) {
  mZombieRect = GetDefinition().mBodyRect;
  ReanimShowPrefix("anim_hair", RENDER_GROUP_HIDDEN);
  mArmor.mHelmType = HelmType::HELMTYPE_FOOTBALL;
  mArmor.mHelmHealth = GetDefinition().mHelmHealth;
  mAnimTicksPerFrame = 6;
  mVariant = false;
}

constinit const ZombieDefinition Yeti::DEFINITION = {
    .mReanimationType = ReanimationType::REANIM_YETI,
    .mZombieValue = 4,
    .mFirstAllowedWave = 1,
    .mPickWeight = 1,
    .mZombieName = "ZOMBIE_YETI",
    .mTraits = ZombieTraits::MOWER_LEAVES_NO_BODY | ZombieTraits::BURNS_IN_PLACE,
    .mLostArm = {
        .mPositionTrack = "Zombie_outerarm_hand",
        .mStumpTrack = "Zombie_yeti_outerarm_upper",
        .mStumpImage = &IMAGE_REANIM_ZOMBIE_YETI_OUTERARM_UPPER2,
        .mDroppedImage = &IMAGE_REANIM_ZOMBIE_YETI_OUTERARM_HAND,
    },
    .mDroppedHeadImage = &IMAGE_ZOMBIEYETIHEAD,
    .mFixedWalkSpeed = 0.4f,
    .mDyingDamage = 10,
    .mEatAnimRate = 20.0f,
    .mBodyHealth = 1350,
    .mAttackRect = Rect(20, 0, 50, 115),
    .mDeathAnimRate = 14.0f,
    .mDeathFallTime = 0.68f,
    .mImageOffset = std::array{0, -20},
    .mShadow = ZombieShadow{3.0f, 20.0f, 20.0f},
    .mAlmanacWindowOffset = std::array{0, 4},
};

void Yeti::Setup(ZombieSetup & /*theSetup*/) {
  mBodyHealth = GetDefinition().mBodyHealth;
  mPhaseCounter = RandRangeInt(1500, 2000);
  mHasObject = true;
  mZombieAttackRect = GetDefinition().mAttackRect;
}

void Yeti::UpdateBehavior() {
  if (mStatus.mMindControlled || !mHasHead || IsDeadOrDying()) {
    return;
  }

  if (mZombiePhase == ZombiePhase::PHASE_ZOMBIE_NORMAL && mPhaseCounter == 0) {
    mZombiePhase = ZombiePhase::PHASE_YETI_RUNNING;
    mHasObject = false;
    PickRandomSpeed();
  }
}

bool Yeti::WalksBackwards() const {
  return !mHasObject;
}

constinit const ZombieDefinition Ladder::DEFINITION = {
    .mReanimationType = ReanimationType::REANIM_LADDER,
    .mZombieValue = 4,
    .mFirstAllowedWave = 10,
    .mPickWeight = 1000,
    .mZombieName = "LADDER_ZOMBIE",
    .mLostArm = {
        .mPositionTrack = "Zombie_outerarm_hand",
        .mStumpTrack = "Zombie_ladder_outerarm_upper",
        .mStumpImage = &IMAGE_REANIM_ZOMBIE_LADDER_OUTERARM_UPPER2,
        .mDroppedImage = &IMAGE_REANIM_ZOMBIE_OUTERARM_HAND,
    },
    .mDroppedHeadImage = &IMAGE_ZOMBIELADDERHEAD,
    .mBodyHealth = 500,
    .mShieldHealth = 500,
    .mAttackRect = Rect(10, 0, 50, 115),
    .mChewEvents = std::array{0.42f, 0.42f},
    .mDeathFallTime = 0.62f,
    .mAlmanacWindowOffset = std::array{0, -3},
    .mPacketCost = 150,
    .mPacketLayout = {0.35f, -3.0f, -10.0f},
};

void Ladder::Setup(ZombieSetup & /*theSetup*/) {
  mBodyHealth = GetDefinition().mBodyHealth;
  mArmor.mShieldHealth = GetDefinition().mShieldHealth;
  mArmor.mShieldType = ShieldType::SHIELDTYPE_LADDER;
  mZombieAttackRect = GetDefinition().mAttackRect;
  if (IsOnBoard()) {
    mZombiePhase = ZombiePhase::PHASE_LADDER_CARRYING;
    StartWalkAnim(0);
  }
  mArmor.AttachShield(*this);
}

void Ladder::UpdateBehavior() {
  if (mStatus.mMindControlled || !mHasHead || IsDeadOrDying()) {
    return;
  }

  if (mZombiePhase == ZombiePhase::PHASE_LADDER_CARRYING && mZombieHeight == ZombieHeight::HEIGHT_ZOMBIE_NORMAL) {
    if (FindPlantTarget(ZombieAttackType::ATTACKTYPE_LADDER)) {
      StopEating();
      mZombiePhase = ZombiePhase::PHASE_LADDER_PLACING;
      PlayZombieReanim("anim_placeladder", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 10, 24.0f);
    }
  } else if (mZombiePhase == ZombiePhase::PHASE_LADDER_PLACING) {
    Reanimation const *aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID);
    if (aBodyReanim->mLoopCount > 0) {
      Plant const *aPlant = FindPlantTarget(ZombieAttackType::ATTACKTYPE_LADDER);
      if (aPlant) {
        mBoard->mGrid.AddALadder(aPlant->mPlantCol, aPlant->mRow);
        mApp->PlaySample(SOUND_LADDER_ZOMBIE);
        mZombieHeight = ZombieHeight::HEIGHT_UP_LADDER;
        mUseLadderCol = aPlant->mPlantCol;
        mArmor.DetachShield(*this);
      } else {
        mZombiePhase = ZombiePhase::PHASE_LADDER_CARRYING;
        StartWalkAnim(0);
      }
    }
  }
}

constinit const ZombieDefinition JackInTheBox::DEFINITION = {
    .mReanimationType = ReanimationType::REANIM_JACKINTHEBOX,
    .mZombieValue = 3,
    .mFirstAllowedWave = 10,
    .mPickWeight = 1000,
    .mZombieName = "JACK_IN_THE_BOX_ZOMBIE",
    .mLostArm = {
        .mPositionTrack = "Zombie_jackbox_outerarm_lower",
        .mStumpTrack = "Zombie_jackbox_outerarm_lower",
        .mStumpImage = &IMAGE_REANIM_ZOMBIE_JACKBOX_OUTERARM_LOWER2,
        .mDroppedImage = &IMAGE_ZOMBIEJACKBOXARM,
    },
    .mFastWalkSpeed = std::array{0.66f, 0.68f},
    .mLoopSound = FoleyType::FOLEY_JACKINTHEBOX,
    .mEatAnimRate = 20.0f,
    .mBodyHealth = 500,
    .mAttackRect = Rect(20, 0, 50, 115),
    .mChewEvents = std::array{0.53f, 0.53f},
    .mDeathFallTime = 0.64f,
};

void JackInTheBox::Setup(ZombieSetup & /*theSetup*/) {
  mBodyHealth = GetDefinition().mBodyHealth;
  mAnimTicksPerFrame = 6;

  int aDistance = 450 + Rand(300);
  if (Rand(20) == 0) {
    aDistance /= 3;
  }
  mPhaseCounter = static_cast<int>(aDistance / mVelX) * ZOMBIE_LIMP_SPEED_FACTOR;
  mZombieAttackRect = GetDefinition().mAttackRect;

  if (mApp->IsScaryPotterLevel()) {
    mPhaseCounter = 10;
  }
  if (IsOnBoard()) {
    mZombiePhase = ZombiePhase::PHASE_JACK_IN_THE_BOX_RUNNING;
  }
}

void JackInTheBox::UpdateBehavior() {
  if (mZombiePhase == ZombiePhase::PHASE_JACK_IN_THE_BOX_RUNNING) {
    if (mPhaseCounter <= 0 && mHasHead) {
      mPhaseCounter = 110;
      mZombiePhase = ZombiePhase::PHASE_JACK_IN_THE_BOX_POPPING;

      StopZombieSound();
      mApp->PlaySample(SOUND_BOING);
      PlayZombieReanim("anim_pop", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 20, 28.0f);
    }
  } else if (mZombiePhase == ZombiePhase::PHASE_JACK_IN_THE_BOX_POPPING) {
    if (mPhaseCounter == 80) {
      mApp->PlayFoley(FoleyType::FOLEY_JACK_SURPRISE);
    }

    if (mPhaseCounter <= 0) {
      mApp->PlayFoley(FoleyType::FOLEY_EXPLOSION);

      int const aPosX = mX + mWidth / 2;
      int const aPosY = mY + mHeight / 2;
      if (mStatus.mMindControlled) {
        mBoard->KillAllZombiesInRadius(
            mRow, aPosX, aPosY, JACK_IN_THE_BOX_ZOMBIE_RADIUS, 1, true,
            GetBit(DamageRangeFlags::DAMAGES_GROUND) | GetBit(DamageRangeFlags::DAMAGES_SUBMERGED) |
                GetBit(DamageRangeFlags::DAMAGES_FLYING) | GetBit(DamageRangeFlags::DAMAGES_DOG) |
                GetBit(DamageRangeFlags::DAMAGES_OFF_GROUND) | GetBit(DamageRangeFlags::DAMAGES_DYING) |
                GetBit(DamageRangeFlags::DAMAGES_UNDERGROUND));
      } else {
        mBoard->KillAllZombiesInRadius(mRow, aPosX, aPosY, JACK_IN_THE_BOX_ZOMBIE_RADIUS, 1, true,
                                       GetBit(DamageRangeFlags::DAMAGES_MINDCONTROLLED));
        mBoard->KillAllPlantsInRadius(aPosX, aPosY, JACK_IN_THE_BOX_PLANT_RADIUS);
      }

      mApp->AddTodParticle(aPosX, aPosY, Board::MakeRenderOrder(RenderLayer::RENDER_LAYER_TOP, 0, 0),
                           ParticleEffect::PARTICLE_JACKEXPLODE);
      mBoard->ShakeBoard(4, -6);
      DieNoLoot();

      if (mApp->IsScaryPotterLevel()) {
        mBoard->mChallenge->mScaryPotter.JackExplode(aPosX, aPosY);
      }
    }
  }
}

void DuckyTube::Setup(ZombieSetup & /*theSetup*/) {
  LoadPlainZombieReanim(true);
}

void Flag::OnDropHead(unsigned int /*theDamageFlags*/) {
  DropFlag();
}

void Flag::OnMowered() {
  DropFlag();
}

void Newspaper::OnMowered() {
  DropHead(0U);
}

// The feet raise dust.
void Football::OnWalk(Reanimation *theBodyReanim) {
  if (mFromWave == ZOMBIE_WAVE_WINNER) {
    return;
  }

  if (theBodyReanim->ShouldTriggerTimedEvent(0.03f)) {
    mApp->AddTodParticle(mX + 81, mY + 106, mRenderOrder - 1, ParticleEffect::PARTICLE_DUST_FOOT);
  }
  if (theBodyReanim->ShouldTriggerTimedEvent(0.61f)) {
    mApp->AddTodParticle(mX + 87, mY + 110, mRenderOrder - 1, ParticleEffect::PARTICLE_DUST_FOOT);
  }
}

ZombieShadow Football::GetShadow() {
  return {20.0f + 21.0f * mScaleZombie, -11.0f * mScaleZombie, 16.0f};
}

void Yeti::OnAddedToBoard() {
  mApp->mAchievements->GiveAchievement(AchievementID::ACHIEVEMENT_ZOMBOLOGIST);
}

void Yeti::DropLoot() {
  if (IsOnBoard()) {
    mBoard->mStats.mKilledYeti = true;
  }

  Zombie::DropLoot();
}

void Yeti::DropCoins(int theX, int theY) {
  mApp->PlayFoley(FoleyType::FOLEY_SPAWN_SUN);
  for (int const anOffset : {20, 30, 40, 50}) {
    mBoard->AddCoin(theX - anOffset, theY, CoinType::Of<Coins::Diamond>(), CoinMotion::COIN_MOTION_COIN);
  }
}
} // namespace Zombies
