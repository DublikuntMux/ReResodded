#include "Objects/Zombies/Vehicles.hpp"

#include <algorithm>
#include <array>
#include <climits>
#include <optional>

#include "Common/ConstEnums.hpp"
#include "Common/GameConstants.hpp"
#include "Common/Resources.hpp"
#include "Gameplay/Board.hpp"
#include "Gameplay/LawnGridSize.hpp"
#include "LawnApp.hpp"
#include "Objects/Plant.hpp"
#include "Objects/ProjectileType.hpp"
#include "Objects/ZombieDefinition.hpp"
#include "Objects/ZombieSetup.hpp"
#include "Save/SaveContext.hpp"
#include "SexyAppFramework/Common.hpp"
#include "SexyAppFramework/Rect.hpp"
#include "TodLib/Reanimator.hpp"
#include "TodLib/TodCommon.hpp"
#include "TodLib/TodFoley.hpp"
#include "TodLib/TodParticle.hpp"

using namespace Sexy;

namespace Zombies {
void Vehicle::Explode(ParticleEffect theEffect) {
  mApp->AddTodParticle(mPosX + 80.0f, mPosY + 60.0f, mRenderOrder + 1, theEffect);
  DieWithLoot();
  mApp->PlayFoley(FoleyType::FOLEY_EXPLOSION);
}

void Vehicle::Sync(SaveContext &theContext) {
  Zombie::Sync(theContext);
  SYNC(mFlatTires);
}

constinit const ZombieDefinition Zamboni::DEFINITION = {
    .mReanimationType = ReanimationType::REANIM_ZOMBIE_ZAMBONI,
    .mZombieValue = 7,
    .mFirstAllowedWave = 10,
    .mPickWeight = 2000,
    .mZombieName = "ZOMBONI",
    .mTraits = ZombieTraits::VEHICLE | ZombieTraits::STAYS_OFF_HIGH_GROUND |
               ZombieTraits::TARGETS_SPIKY_PLANTS | ZombieTraits::DOES_NOT_EAT |
               ZombieTraits::KEEPS_BODY_PARTS | ZombieTraits::NO_DAISIES |
               ZombieTraits::NO_BUTTER | ZombieTraits::NO_SHADOW |
               ZombieTraits::WALKS_WITHOUT_CHILL_SLOWDOWN | ZombieTraits::NO_CHILL,
    .mBoardEdgeX = -175,
    .mAppearSound = FoleyType::FOLEY_ZAMBONI,
    .mBodyHealth = 1350,
    .mBodyRect = Rect(0, -13, 153, 140),
    .mAttackRect = Rect(10, -13, 133, 140),
    .mMowerExplosion = ParticleEffect::PARTICLE_ZAMBONI_EXPLOSION,
    .mLawnHouseYOffset = 15.0f,
    .mRoofHouseOffset = std::array{-28.0f, 0.0f},
    .mSpriteOffsetY = 19.0f,
    .mCharredType = ReanimationType::REANIM_ZOMBIE_CHARRED_ZAMBONI,
    .mCharredOffset = std::array{61.0f, -16.0f},
    .mImageOffset = std::array{68, -23},
    .mExtraReanims = std::array{ReanimationType::REANIM_IMP, ReanimationType::REANIM_ZOMBIE_CHARRED_ZAMBONI, ReanimationType::REANIM_NONE},
    .mAlmanacWindowOffset = std::array{0, 3},
    .mAlmanacPortraitOffset = std::array{-30, 5},
    .mPacketCost = 175,
    .mPacketLayout = {0.23f, 12.0f, 3.0f},
};

void Zamboni::Setup(ZombieSetup &theSetup) {
  mBodyHealth = GetDefinition().mBodyHealth;
  mAnimFrames = 2;
  mAnimTicksPerFrame = 8;
  mPosX = WIDE_BOARD_WIDTH + Rand(10);
  theSetup.mRenderOffset = 8;
  PlayZombieReanim("anim_drive", ReanimLoopType::REANIM_LOOP, 0, 12.0f);
  mZombieRect = GetDefinition().mBodyRect;
  mZombieAttackRect = GetDefinition().mAttackRect;
  mVariant = false;
}

void Zamboni::UpdateBehavior() {
  if (mPosX > 400.0f && !mFlatTires) {
    mVelX = TodAnimateCurveFloat(700, 300, static_cast<int>(mPosX), 0.25f, 0.05f, TodCurves::CURVE_LINEAR);
  } else if (mFlatTires && mVelX > 0.0005f) {
    mVelX -= 0.0005f;
  }

  int anIceX = static_cast<int>(mPosX + 118);
  if (mBoard->mScenery.StageHasRoof()) {
    anIceX = std::max(anIceX, 500);
  } else {
    anIceX = std::max(anIceX, 25);
  }
  if (mRow >= 0 && mRow < MAX_GRID_SIZE_Y) {
    mBoard->mIce.mIceMinX[mRow] = std::min(anIceX, mBoard->mIce.mIceMinX[mRow]);
    if (anIceX < 800) {
      mBoard->mIce.mIceTimer[mRow] = 3000;
      if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_BOBSLED_BONANZA) {
        mBoard->mIce.mIceTimer[mRow] = INT_MAX;
      }
    }
  }
}

void Zamboni::StartDeath(unsigned int theDamageFlags) {
  if (TestBit(theDamageFlags, DamageFlags::DAMAGE_SPIKE)) {
    mFlatTires = true;
    mApp->PlayFoley(FoleyType::FOLEY_TIRE_POP);
    mZombiePhase = ZombiePhase::PHASE_ZOMBIE_DYING;
    mApp->AddTodParticle(mPosX + 29.0f, mPosY + 114.0f, mRenderOrder + 1, ParticleEffect::PARTICLE_ZAMBONI_TIRE);
    mVelX = 0.0f;

    if (Rand(4) == 0 && mPosX < 600.0f) {
      PlayZombieReanim("anim_wheelie2", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 10, 10.0f);
      mPhaseCounter = 280;
    } else {
      Reanimation *aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID);
      if (aBodyReanim) {
        TodParticleSystem *aParticle =
            mApp->AddTodParticle(0.0f, 0.0f, 0, ParticleEffect::PARTICLE_ZAMBONI_SMOKE);
        if (aParticle) {
          aBodyReanim->AttachParticleToTrack("zombie_zamboni_1", aParticle, 35.0f, 85.0f);
        }
      }

      mPhaseCounter = 280;
      PlayZombieReanim("anim_wheelie1", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 10, 12.0f);
    }
  } else {
    mApp->AddTodParticle(mPosX + 80.0f, mPosY + 60.0f, mRenderOrder + 1,
                         ParticleEffect::PARTICLE_ZAMBONI_EXPLOSION);
    DieWithLoot();
    mApp->PlayFoley(FoleyType::FOLEY_EXPLOSION);
  }
}

void Zamboni::OnBodyDamage(unsigned int theDamageFlags, std::optional<int> theNewDamageIndex, int /*theHealthBeforeDamage*/) {
  Reanimation *aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
  if (!TestBit(theDamageFlags, static_cast<int>(DamageFlags::DAMAGE_DOESNT_CAUSE_FLASH))) {
    mApp->PlayFoley(FoleyType::FOLEY_SHIELD_HIT);
  }

  if (TestBit(theDamageFlags, static_cast<int>(DamageFlags::DAMAGE_SPIKE))) {
    aBodyReanim->SetImageOverride("Zombie_zamboni_1", IMAGE_REANIM_ZOMBIE_ZAMBONI_1_DAMAGE2);
    aBodyReanim->SetImageOverride("Zombie_zamboni_2", IMAGE_REANIM_ZOMBIE_ZAMBONI_2_DAMAGE2);
    StartDeath(theDamageFlags);
  } else if (mBodyHealth <= 0) {
    StartDeath(theDamageFlags);
  } else if (theNewDamageIndex == 1) {
    aBodyReanim->SetImageOverride("Zombie_zamboni_1", IMAGE_REANIM_ZOMBIE_ZAMBONI_1_DAMAGE1);
    aBodyReanim->SetImageOverride("Zombie_zamboni_2", IMAGE_REANIM_ZOMBIE_ZAMBONI_2_DAMAGE1);
  } else if (theNewDamageIndex == 2) {
    aBodyReanim->SetImageOverride("Zombie_zamboni_1", IMAGE_REANIM_ZOMBIE_ZAMBONI_1_DAMAGE2);
    aBodyReanim->SetImageOverride("Zombie_zamboni_2", IMAGE_REANIM_ZOMBIE_ZAMBONI_2_DAMAGE2);
    AddAttachedParticle(27, 72, ParticleEffect::PARTICLE_ZAMBONI_SMOKE);
  }
}

bool Zamboni::UpdateDying(Reanimation *theBodyReanim) {
  if (mPhaseCounter <= 0) {
    return false;
  }

  mPhaseCounter--;
  if (mPhaseCounter == 0) {
    bool const aIsWheelie2 = theBodyReanim->IsTrackShowing("anim_wheelie2");
    Explode(aIsWheelie2 ? ParticleEffect::PARTICLE_ZAMBONI_EXPLOSION2
                        : ParticleEffect::PARTICLE_ZAMBONI_EXPLOSION);
  }
  return true;
}

constinit const ZombieDefinition Catapult::DEFINITION = {
    .mReanimationType = ReanimationType::REANIM_CATAPULT,
    .mZombieValue = 5,
    .mFirstAllowedWave = 10,
    .mPickWeight = 1500,
    .mZombieName = "CATAPULT_ZOMBIE",
    .mTraits = ZombieTraits::VEHICLE | ZombieTraits::DOES_NOT_EAT |
               ZombieTraits::KEEPS_BODY_PARTS | ZombieTraits::NO_DAISIES |
               ZombieTraits::NO_SHADOW | ZombieTraits::FIXED_MOVE_ANIM_RATE,
    .mHeadTrack = "Zombie_catapult_driver_head",
    .mBoardEdgeX = -175,
    .mBodyHealth = 850,
    .mBodyRect = Rect(0, -13, 153, 140),
    .mAttackRect = Rect(10, -13, 133, 140),
    .mMowerExplosion = ParticleEffect::PARTICLE_CATAPULT_EXPLOSION,
    .mCharredType = ReanimationType::REANIM_ZOMBIE_CHARRED_CATAPULT,
    .mCharredOffset = std::array{-36.0f, -20.0f},
    .mImageOffset = std::array{-25, -18},
    .mIceTrap = ZombieOverlay{78.0f, 0.0f, 1.0f},
    .mExtraReanims = std::array{ReanimationType::REANIM_ZOMBIE_CHARRED_CATAPULT, ReanimationType::REANIM_NONE, ReanimationType::REANIM_NONE},
    .mAlmanacWindowOffset = std::array{-24, -1},
    .mAlmanacPortraitOffset = std::array{-10, 0},
};

void Catapult::Setup(ZombieSetup & /*theSetup*/) {
  mBodyHealth = GetDefinition().mBodyHealth;
  mPosX = WIDE_BOARD_WIDTH + 25 + Rand(10);
  mSummonCounter = 20;
  if (IsOnBoard()) {
    PlayZombieReanim("anim_walk", ReanimLoopType::REANIM_LOOP, 0, 5.5f);
  } else {
    PlayZombieReanim("anim_idle", ReanimLoopType::REANIM_LOOP, 0, 8.0f);
  }
  mZombieRect = GetDefinition().mBodyRect;
  mZombieAttackRect = GetDefinition().mAttackRect;
  mVariant = false;
}

void Catapult::Fire(Plant *thePlant) {
  float const aOriginX = mPosX + 113.0f;
  float const aOriginY = mPosY - 44.0f;
  int aTargetX = 0;
  int aTargetY = 0;
  if (thePlant) {
    aTargetX = thePlant->mX;
    aTargetY = thePlant->mY;
  } else {
    aTargetX = static_cast<int>(mPosX - 300.0f);
    aTargetY = 0.0f;
  }

  mApp->PlayFoley(FoleyType::FOLEY_BASKETBALL);

  Projectile *aProjectile =
      mBoard->AddProjectile(static_cast<int>(aOriginX), static_cast<int>(aOriginY), mRenderOrder, mRow, ProjectileType::Of<Projectiles::Basketball>());
  float aRangeX = aOriginX - aTargetX - 20.0f;
  float const aRangeY = aTargetY - aOriginY;
  aRangeX = std::max(aRangeX, 40.0f);
  aProjectile->mMotionType = ProjectileMotion::MOTION_LOBBED;
  aProjectile->mVelX = -aRangeX / 120.0f;
  aProjectile->mVelY = 0.0f;
  aProjectile->mVelZ = aRangeY / 120.0f - 7.0f;
  aProjectile->mAccZ = 0.115f;
}

Plant *Catapult::FindTarget() {
  Plant *aTarget = nullptr;

  for (Plant *aPlant : mBoard->Plants()) {
    if ((aPlant->mRow == mRow && mX >= aPlant->mX + 100 && !aPlant->NotOnGround() && !aPlant->IsSpiky()) && (aTarget == nullptr || aPlant->mPlantCol < aTarget->mPlantCol)) {
      aTarget =
          mBoard->mGrid.GetTopPlantAt(aPlant->mPlantCol, aPlant->mRow, PlantPriority::TOPPLANT_CATAPULT_ORDER);
    }
  }

  return aTarget;
}

void Catapult::UpdateBehavior() {
  if (mZombiePhase == ZombiePhase::PHASE_ZOMBIE_NORMAL) {
    if (mPosX <= 650 && FindTarget() && mSummonCounter > 0) {
      mZombiePhase = ZombiePhase::PHASE_CATAPULT_LAUNCHING;
      mPhaseCounter = 300;
      PlayZombieReanim("anim_shoot", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 0, 24.0f);
    }
  } else if (mZombiePhase == ZombiePhase::PHASE_CATAPULT_LAUNCHING) {
    Reanimation const *aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
    if (aBodyReanim->ShouldTriggerTimedEvent(0.545f)) {
      Plant *aPlant = FindTarget();
      Fire(aPlant);
    }
    if (aBodyReanim->mLoopCount > 0) {
      mSummonCounter--;
      if (mSummonCounter == 4) {
        ReanimShowTrack("Zombie_catapult_basketball", RENDER_GROUP_HIDDEN);
      } else if (mSummonCounter == 3) {
        ReanimShowTrack("Zombie_catapult_basketball2", RENDER_GROUP_HIDDEN);
      } else if (mSummonCounter == 2) {
        ReanimShowTrack("Zombie_catapult_basketball3", RENDER_GROUP_HIDDEN);
      } else if (mSummonCounter == 1) {
        ReanimShowTrack("Zombie_catapult_basketball4", RENDER_GROUP_HIDDEN);
      }

      if (mSummonCounter == 0) {
        PlayZombieReanim("anim_walk", ReanimLoopType::REANIM_LOOP, 20, 6.0f);
        mZombiePhase = ZombiePhase::PHASE_ZOMBIE_NORMAL;
      } else {
        PlayZombieReanim("anim_idle", ReanimLoopType::REANIM_LOOP, 20, 12.0f);
        mZombiePhase = ZombiePhase::PHASE_CATAPULT_RELOADING;
      }
    }
  } else if (mZombiePhase == ZombiePhase::PHASE_CATAPULT_RELOADING && mPhaseCounter == 0) {
    Plant const *aPlant = FindTarget();
    if (aPlant) {
      mZombiePhase = ZombiePhase::PHASE_CATAPULT_LAUNCHING;
      mPhaseCounter = 300;
      PlayZombieReanim("anim_shoot", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 20, 24.0f);
    } else {
      PlayZombieReanim("anim_walk", ReanimLoopType::REANIM_LOOP, 20, 6.0f);
      mZombiePhase = ZombiePhase::PHASE_ZOMBIE_NORMAL;
    }
  }
}

void Catapult::StartDeath(unsigned int theDamageFlags) {
  if (TestBit(theDamageFlags, DamageFlags::DAMAGE_SPIKE)) {
    mApp->PlayFoley(FoleyType::FOLEY_TIRE_POP);
    mZombiePhase = ZombiePhase::PHASE_ZOMBIE_DYING;
    mApp->AddTodParticle(mPosX + 29.0f, mPosY + 114.0f, mRenderOrder + 1, ParticleEffect::PARTICLE_ZAMBONI_TIRE);
    mVelX = 0.0f;

    AddAttachedParticle(47, 77, ParticleEffect::PARTICLE_ZAMBONI_SMOKE);
    mPhaseCounter = 280;
    PlayZombieReanim("anim_bounce", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 10, 12.0f);
  } else {
    mApp->AddTodParticle(mPosX + 80.0f, mPosY + 60.0f, mRenderOrder + 1,
                         ParticleEffect::PARTICLE_CATAPULT_EXPLOSION);
    DieWithLoot();
    mApp->PlayFoley(FoleyType::FOLEY_EXPLOSION);
  }
}

void Catapult::OnBodyDamage(unsigned int theDamageFlags, std::optional<int> theNewDamageIndex, int /*theHealthBeforeDamage*/) {
  Reanimation *aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
  if (TestBit(theDamageFlags, static_cast<int>(DamageFlags::DAMAGE_SPIKE)) || mBodyHealth <= 0) {
    aBodyReanim->SetImageOverride("Zombie_catapult_siding", IMAGE_REANIM_ZOMBIE_CATAPULT_SIDING_DAMAGE);
    StartDeath(theDamageFlags);
  } else if (theNewDamageIndex == 1) {
    aBodyReanim->SetImageOverride("Zombie_catapult_siding", IMAGE_REANIM_ZOMBIE_CATAPULT_SIDING_DAMAGE);
  } else if (theNewDamageIndex == 2) {
    AddAttachedParticle(47, 77, ParticleEffect::PARTICLE_ZAMBONI_SMOKE);
  }
}

bool Catapult::UpdateDying(Reanimation * /*theBodyReanim*/) {
  mPhaseCounter--;
  if (mPhaseCounter == 0) {
    Explode(ParticleEffect::PARTICLE_CATAPULT_EXPLOSION);
  }
  return true;
}

void Catapult::UpdateBodyReanim(Reanimation *theBodyReanim) {
  if (GetBodyDamageIndex() == 2 || mZombiePhase == ZombiePhase::PHASE_ZOMBIE_DYING) {
    Reanimation *aReanim = mApp->ReanimationGet(mBodyReanimID);
    Image const *aPoleImage = aReanim->GetCurrentTrackImage("Zombie_catapult_pole");
    if (aPoleImage == IMAGE_REANIM_ZOMBIE_CATAPULT_POLE_WITHBALL && mSummonCounter != 0) {
      aReanim->SetImageOverride("Zombie_catapult_pole", IMAGE_REANIM_ZOMBIE_CATAPULT_POLE_DAMAGE_WITHBALL);
    } else {
      aReanim->SetImageOverride("Zombie_catapult_pole", IMAGE_REANIM_ZOMBIE_CATAPULT_POLE_DAMAGE);
    }
  } else if (mSummonCounter == 0) {
    theBodyReanim->SetImageOverride("Zombie_catapult_pole", IMAGE_REANIM_ZOMBIE_CATAPULT_POLE);
  }
}

bool Vehicle::SquishesPlants() const {
  return !mFlatTires;
}
} // namespace Zombies
