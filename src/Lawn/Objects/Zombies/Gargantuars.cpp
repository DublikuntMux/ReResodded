#include "Objects/Zombies/Gargantuars.hpp"

#include <array>
#include <optional>

#include "Common/ConstEnums.hpp"
#include "Common/GameConstants.hpp"
#include "Common/Resources.hpp"
#include "Gameplay/Board.hpp"
#include "Gameplay/Challenge.hpp"
#include "LawnApp.hpp"
#include "Objects/GridItem.hpp"
#include "Objects/Plants/AllPlants.hpp"
#include "Objects/Zombie.hpp"
#include "Objects/ZombieDefinition.hpp"
#include "Objects/ZombieSetup.hpp"
#include "Objects/ZombieType.hpp"
#include "SexyAppFramework/Common.hpp"
#include "SexyAppFramework/Rect.hpp"
#include "TodLib/Reanimator.hpp"
#include "TodLib/TodCommon.hpp"
#include "TodLib/TodFoley.hpp"

using namespace Sexy;

namespace Zombies {
constinit const ZombieDefinition Gargantuar::DEFINITION = {
    .mReanimationType = ReanimationType::REANIM_GARGANTUAR,
    .mZombieValue = 10,
    .mFirstAllowedWave = 15,
    .mPickWeight = 1500,
    .mZombieName = "GARGANTUAR",
    .mTraits = ZombieTraits::GARGANTUAR | ZombieTraits::TARGETS_SPIKY_PLANTS |
               ZombieTraits::DOES_NOT_EAT | ZombieTraits::KEEPS_BODY_PARTS |
               ZombieTraits::MOWER_LEAVES_NO_BODY | ZombieTraits::IGNORES_NO_BODY_DAMAGE_FLAG |
               ZombieTraits::CHOMPER_ONLY_BITES,
    .mInjuredHeadImage = &IMAGE_REANIM_ZOMBIE_GARGANTUAR_HEAD2,
    .mBoardEdgeX = -150,
    .mGroanSound = FoleyType::FOLEY_LOW_GROAN,
    .mBodyHealth = 3000,
    .mBodyRect = Rect(-17, -38, 125, 154),
    .mAttackRect = Rect(-30, -38, 89, 154),
    .mDeathAnimRate = 14.0f,
    .mDeathSound = FoleyType::FOLEY_GARGANTUDEATH,
    .mDeathFallTime = 0.86f,
    .mLawnHouseYOffset = 30.0f,
    .mRoofHouseOffset = std::array{0.0f, 5.0f},
    .mCharredType = ReanimationType::REANIM_ZOMBIE_CHARRED_GARGANTUAR,
    .mCharredOffset = std::array{-15.0f, -10.0f},
    .mImageOffset = std::array{0, -8},
    .mShadow = ZombieShadow{27.0f, 27.0f, 7.0f, 1.5f},
    .mIceTrap = ZombieOverlay{26.0f, -7.0f, 1.6f},
    .mButter = ZombieOverlay{-5.0f, -15.0f, 1.2f},
    .mExtraReanims = std::array{ReanimationType::REANIM_IMP, ReanimationType::REANIM_ZOMBIE_CHARRED_IMP, ReanimationType::REANIM_ZOMBIE_CHARRED_GARGANTUAR},
    .mPotAppearance = {.mScale = 0.3f, .mOffsetX = 15.0f, .mOffsetY = 26.0f},
    .mIconY = 60.0f,
    .mAlmanacWindowOffset = std::array{15, 17},
    .mAlmanacPortraitOffset = std::array{0, 40},
    .mPacketCost = 300,
    .mPacketLayout = {0.23f, 4.0f, 3.0f},
};

void Gargantuar::Setup(ZombieSetup &theSetup) {
  mWidth = 180;
  mHeight = 180;
  mBodyHealth = GetDefinition().mBodyHealth;
  mAnimFrames = 24;
  mAnimTicksPerFrame = 8;
  mPosX = WIDE_BOARD_WIDTH + 45 + Rand(10);
  mZombieRect = GetDefinition().mBodyRect;
  mZombieAttackRect = GetDefinition().mAttackRect;
  mVariant = false;
  theSetup.mRenderOffset = 8;
  mHasObject = true;

  int const aPoleHit = Rand(100);
  int aPoleVariant = 0;
  if (IsOnBoard() && mBoard->mLevel != 48) {
    if (aPoleHit < 10) {
      aPoleVariant = 2;
    } else if (aPoleHit < 35) {
      aPoleVariant = 1;
    }
  }

  Reanimation *aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
  if (aPoleVariant == 2) {
    aBodyReanim->SetImageOverride("Zombie_gargantuar_telephonepole", IMAGE_REANIM_ZOMBIE_GARGANTUAR_ZOMBIE);
  } else if (aPoleVariant == 1) {
    aBodyReanim->SetImageOverride("Zombie_gargantuar_telephonepole", IMAGE_REANIM_ZOMBIE_GARGANTUAR_DUCKXING);
  }

  if (GetDefinition().mHeadImage) {
    aBodyReanim->SetImageOverride("anim_head1", *GetDefinition().mHeadImage);
  }
}

void Gargantuar::OnBodyDamage(unsigned int /*theDamageFlags*/, std::optional<int> theNewDamageIndex, int /*theHealthBeforeDamage*/) {
  Reanimation *aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
  if (theNewDamageIndex == 1) {
    aBodyReanim->SetImageOverride("Zombie_gargantua_body1", IMAGE_REANIM_ZOMBIE_GARGANTUAR_BODY1_2);
    aBodyReanim->SetImageOverride("Zombie_gargantuar_outerarm_lower", IMAGE_REANIM_ZOMBIE_GARGANTUAR_OUTERARM_LOWER2);
  } else if (theNewDamageIndex == 2) {
    aBodyReanim->SetImageOverride("Zombie_gargantua_body1", IMAGE_REANIM_ZOMBIE_GARGANTUAR_BODY1_3);
    aBodyReanim->SetImageOverride("Zombie_gargantuar_outerleg_foot", IMAGE_REANIM_ZOMBIE_GARGANTUAR_FOOT2);
    aBodyReanim->SetImageOverride("Zombie_gargantuar_outerarm_lower", IMAGE_REANIM_ZOMBIE_GARGANTUAR_OUTERARM_LOWER2);
    aBodyReanim->SetImageOverride("anim_head1", *GetDefinition().mInjuredHeadImage);
  }
}

void Gargantuar::UpdateBehavior() {
  if (mZombiePhase == ZombiePhase::PHASE_GARGANTUAR_SMASHING) {
    UpdateSmashing();
    return;
  }

  if (mZombiePhase == ZombiePhase::PHASE_GARGANTUAR_THROWING) {
    UpdateThrowing();
    return;
  }

  if (mStatus.IsImmobilized() || !mHasHead) {
    return;
  }

  float const aThrowingDistance = mPosX - 360.0f;
  if (mHasObject && mBodyHealth < mBodyMaxHealth / 2 && aThrowingDistance > 40.0f) {
    mZombiePhase = ZombiePhase::PHASE_GARGANTUAR_THROWING;
    PlayZombieReanim("anim_throw", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 20, 24.0f);
    return;
  }

  if (HasSmashTarget()) {
    mZombiePhase = ZombiePhase::PHASE_GARGANTUAR_SMASHING;
    mApp->PlayFoley(FoleyType::FOLEY_LOW_GROAN);
    PlayZombieReanim("anim_smash", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 20, 16.0f);
  }
}

bool Gargantuar::HasSmashTarget() {
  if (FindPlantTarget(ZombieAttackType::ATTACKTYPE_CHEW)) {
    return true;
  }
  if (mApp->IsScaryPotterLevel()) {
    int const aGridX = mBoard->mGrid.PixelToGridX(static_cast<int>(mPosX), static_cast<int>(mPosY));
    return mBoard->mGrid.GetScaryPotAt(aGridX, mRow) != nullptr;
  }
  if (mApp->IsIZombieLevel()) {
    return mBoard->mChallenge->mIZombie.GetBrainTarget(this) != nullptr;
  }
  return FindZombieTarget() != nullptr;
}

void Gargantuar::UpdateSmashing() {
  const Reanimation *aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
  if (aBodyReanim->ShouldTriggerTimedEvent(0.64f)) {
    Smash();
    mApp->PlayFoley(FoleyType::FOLEY_THUMP);
    mBoard->ShakeBoard(0, 3);
  }

  if (aBodyReanim->mLoopCount > 0) {
    mZombiePhase = ZombiePhase::PHASE_ZOMBIE_NORMAL;
    StartWalkAnim(20);
  }
}

void Gargantuar::Smash() {
  Plant *aPlant = mStatus.mMindControlled ? nullptr : FindPlantTarget(ZombieAttackType::ATTACKTYPE_CHEW);
  if (aPlant) {
    auto *aSpikerock = aPlant->As<Plants::Spikerock>();
    if (aSpikerock) {
      TakeDamage(20, GetBit(DamageFlags::DAMAGE_SPIKE));
      aSpikerock->TakeSpikeDamage();
    }
    if (!aSpikerock || aPlant->mPlantHealth <= 0) {
      SquishAllInSquare(aPlant->mPlantCol, aPlant->mRow, ZombieAttackType::ATTACKTYPE_CHEW);
    }
  }

  Zombie *aZombie = FindZombieTarget();
  if (aZombie) {
    aZombie->TakeDamage(1500, 0U);
  }

  if (mStatus.mMindControlled) {
    return;
  }

  if (mApp->IsScaryPotterLevel()) {
    int const aGridX = mBoard->mGrid.PixelToGridX(static_cast<int>(mPosX), static_cast<int>(mPosY));
    GridItem *aScaryPot = mBoard->mGrid.GetScaryPotAt(aGridX, mRow);
    if (aScaryPot) {
      mBoard->mChallenge->mScaryPotter.OpenPot(aScaryPot);
    }
  }

  if (mApp->IsIZombieLevel()) {
    GridItem *aBrain = mBoard->mChallenge->mIZombie.GetBrainTarget(this);
    if (aBrain) {
      mBoard->mChallenge->mIZombie.SquishBrain(aBrain);
    }
  }
}

void Gargantuar::UpdateThrowing() {
  const Reanimation *aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
  if (aBodyReanim->ShouldTriggerTimedEvent(0.74f)) {
    mHasObject = false;
    ReanimShowPrefix("Zombie_imp", RENDER_GROUP_HIDDEN);
    ReanimShowTrack("Zombie_gargantuar_whiterope", RENDER_GROUP_HIDDEN);
    mApp->PlayFoley(FoleyType::FOLEY_SWING);

    Zombie *aZombieImp = mBoard->mWaves.AddZombie(ZombieType::Of<Imp>(), mFromWave);
    if (aZombieImp == nullptr) {
      return;
    }

    ThrowImp(aZombieImp);
  }

  if (aBodyReanim->mLoopCount > 0) {
    mZombiePhase = ZombiePhase::PHASE_ZOMBIE_NORMAL;
    StartWalkAnim(20);
  }
}

void Gargantuar::ThrowImp(Zombie *theZombieImp) {
  float aThrowingDistance = mPosX - 360.0f;
  float aMinThrowDistance = 40.0f;
  if (mBoard->mScenery.StageHasRoof()) {
    aThrowingDistance -= 180.0f;
    aMinThrowDistance = -140.0f;
  }
  if (aThrowingDistance < aMinThrowDistance) {
    aThrowingDistance = aMinThrowDistance;
  } else if (aThrowingDistance > 140.0f) {
    aThrowingDistance -= RandRangeFloat(0.0f, 100.0f);
  }

  theZombieImp->mPosX = mPosX - 133.0f;
  theZombieImp->mPosY = GetPosYBasedOnRow(mRow);
  theZombieImp->SetRow(mRow);
  theZombieImp->mVariant = false;
  theZombieImp->mAltitude = 88.0f;
  theZombieImp->mRenderOrder = mRenderOrder + 1;
  theZombieImp->mZombiePhase = ZombiePhase::PHASE_IMP_GETTING_THROWN;

  theZombieImp->mScaleZombie = mScaleZombie;
  theZombieImp->mBodyHealth = static_cast<int>(theZombieImp->mBodyHealth * (mScaleZombie * mScaleZombie));
  theZombieImp->mBodyMaxHealth = static_cast<int>(theZombieImp->mBodyMaxHealth * (mScaleZombie * mScaleZombie));

  if (mStatus.mMindControlled) {
    theZombieImp->mPosX = mPosX + mWidth;
    theZombieImp->mStatus.StartMindControlled(*theZombieImp);
    theZombieImp->mVelX = -3.0f;
  } else {
    theZombieImp->mVelX = 3.0f;
  }

  theZombieImp->mStatus.mChilledCounter = mStatus.mChilledCounter;
  theZombieImp->mVelZ = 0.5f * (aThrowingDistance / theZombieImp->mVelX) * THOWN_ZOMBIE_GRAVITY;
  theZombieImp->PlayZombieReanim("anim_thrown", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 0, 18.0f);
  theZombieImp->UpdateReanim();
  mApp->PlayFoley(FoleyType::FOLEY_IMP);
}

constinit const ZombieDefinition RedeyeGargantuar::DEFINITION = {
    .mReanimationType = ReanimationType::REANIM_GARGANTUAR,
    .mZombieValue = 10,
    .mFirstAllowedWave = 15,
    .mPickWeight = 1000,
    .mZombieName = "REDEYED_GARGANTUAR",
    .mTraits = ZombieTraits::GARGANTUAR | ZombieTraits::TARGETS_SPIKY_PLANTS |
               ZombieTraits::DOES_NOT_EAT | ZombieTraits::KEEPS_BODY_PARTS |
               ZombieTraits::MOWER_LEAVES_NO_BODY | ZombieTraits::IGNORES_NO_BODY_DAMAGE_FLAG |
               ZombieTraits::CHOMPER_ONLY_BITES,
    .mHeadImage = &IMAGE_REANIM_ZOMBIE_GARGANTUAR_HEAD_REDEYE,
    .mInjuredHeadImage = &IMAGE_REANIM_ZOMBIE_GARGANTUAR_HEAD2_REDEYE,
    .mBoardEdgeX = -150,
    .mGroanSound = FoleyType::FOLEY_LOW_GROAN,
    .mBodyHealth = 6000,
    .mBodyRect = Rect(-17, -38, 125, 154),
    .mAttackRect = Rect(-30, -38, 89, 154),
    .mDeathAnimRate = 14.0f,
    .mDeathSound = FoleyType::FOLEY_GARGANTUDEATH,
    .mDeathFallTime = 0.86f,
    .mLawnHouseYOffset = 30.0f,
    .mRoofHouseOffset = std::array{0.0f, 5.0f},
    .mCharredType = ReanimationType::REANIM_ZOMBIE_CHARRED_GARGANTUAR,
    .mCharredOffset = std::array{-15.0f, -10.0f},
    .mImageOffset = std::array{0, -8},
    .mShadow = ZombieShadow{27.0f, 27.0f, 7.0f, 1.5f},
    .mIceTrap = ZombieOverlay{26.0f, -7.0f, 1.6f},
    .mButter = ZombieOverlay{-5.0f, -15.0f, 1.2f},
    .mExtraReanims = std::array{ReanimationType::REANIM_IMP, ReanimationType::REANIM_ZOMBIE_CHARRED_IMP, ReanimationType::REANIM_ZOMBIE_CHARRED_GARGANTUAR},
    .mIconY = 60.0f,
    .mAlmanacWindowOffset = std::array{15, 17},
    .mAlmanacPortraitOffset = std::array{0, 40},
};

constinit const ZombieDefinition Imp::DEFINITION = {
    .mReanimationType = ReanimationType::REANIM_IMP,
    .mZombieValue = 10,
    .mFirstAllowedWave = 1,
    .mPickWeight = 0,
    .mZombieName = "IMP",
    .mTraits = ZombieTraits::SPAWNED_ONLY | ZombieTraits::MOWER_LEAVES_NO_BODY | ZombieTraits::SQUASH_EXTRA_TARGET_RANGE,
    .mLostArm = {
        .mStumpTrack = "Zombie_imp_outerarm_upper",
        .mStumpImage = &IMAGE_REANIM_ZOMBIE_IMP_ARM1_BONE,
        .mDroppedImage = &IMAGE_REANIM_ZOMBIE_IMP_ARM2,
    },
    .mDroppedHeadImage = &IMAGE_ZOMBIEIMPHEAD,
    .mIZombieWalkSpeed = 0.9f,
    .mEatAnimRate = 20.0f,
    .mChewEvents = std::array{0.33f, 0.79f},
    .mChewParticleOffset = std::array{24.0f, 40.0f},
    .mCharredType = ReanimationType::REANIM_ZOMBIE_CHARRED_IMP,
    .mCharredOffset = std::array{-6.0f, 0.0f},
    .mShadow = ZombieShadow{25.0f, 13.0f, 7.0f, 0.6f},
    .mAlmanacWindowOffset = std::array{-8, -7},
    .mPacketCost = 50,
    .mPacketLayout = {0.4f, -12.0f, -17.0f},
};

void Imp::Setup(ZombieSetup & /*theSetup*/) {
  if (!IsOnBoard()) {
    PlayZombieReanim("anim_walk", ReanimLoopType::REANIM_LOOP, 0, 12.0f);
  }
  if (mApp->IsIZombieLevel()) {
    mBodyHealth = 70;
  }
}

void Imp::UpdateBehavior() {
  if (mZombiePhase == ZombiePhase::PHASE_IMP_GETTING_THROWN) {
    mVelZ -= THOWN_ZOMBIE_GRAVITY;
    mAltitude += mVelZ;
    mPosX -= mVelX;

    float const aDiffY = GetPosYBasedOnRow(mRow) - mPosY;
    mPosY += aDiffY;
    mAltitude += aDiffY;
    if (mAltitude <= 0.0f) {
      mAltitude = 0.0f;
      mZombiePhase = ZombiePhase::PHASE_IMP_LANDING;
      PlayZombieReanim("anim_land", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 0, 24.0f);
    }
  } else if (mZombiePhase == ZombiePhase::PHASE_IMP_LANDING) {
    Reanimation const *aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
    if (aBodyReanim->mLoopCount > 0) {
      mZombiePhase = ZombiePhase::PHASE_ZOMBIE_NORMAL;
      StartWalkAnim(0);
    }
  }
}
} // namespace Zombies
