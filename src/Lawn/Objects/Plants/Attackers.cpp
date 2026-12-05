#include "Objects/Plants/Attackers.hpp"

#include <cmath>
#include <cstdlib>

#include "Common/ConstEnums.hpp"
#include "Common/GameConstants.hpp"
#include "Common/Resources.hpp"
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
#include "Objects/Zombies/AllZombies.hpp"
#include "SexyAppFramework/Point.hpp"
#include "SexyAppFramework/Rect.hpp"
#include "TodLib/Reanimator.hpp"
#include "TodLib/TodCommon.hpp"
#include "TodLib/TodDebug.hpp"
#include "TodLib/TodFoley.hpp"

using namespace Sexy;

namespace Plants {
constinit const PlantDefinition Cactus::DEFINITION = {
    .mReanimationType = ReanimationType::REANIM_CACTUS,
    .mPacketIndex = 15,
    .mSeedCost = 125,
    .mRefreshTime = 750,
    .mIsShooter = true,
    .mLaunchRate = 150,
    .mPlantName = "CACTUS",
    .mTraits = PlantTraits::SHOOTS_THROUGH_PORTALS,
    .mShotTiming = {.mBodyCounter = 35},
    .mDamageRanges = GetBit(DamageRangeFlags::DAMAGES_FLYING),
    .mShot = PlantShot{ProjectileType::Of<Projectiles::Spike>(), 93, -50},
    .mSecondaryShot = PlantShot{ProjectileType::Of<Projectiles::Spike>(), 70, 23},
    .mShadow = {.mOffsetX = -8.0f, .mOffsetY = 50.0f},
    .mPacketLayout = {0.5f, 9.0f, 13.0f},
};

void Cactus::Setup(Reanimation * /*theBodyReanim*/) {
  mState = PlantState::STATE_CACTUS_LOW;
}

void Cactus::UpdateBehavior() {
  if (mShootingCounter > 0) {
    return;
  }

  Reanimation *aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
  if (mState == PlantState::STATE_CACTUS_RISING) {
    if (aBodyReanim->mLoopCount > 0) {
      mState = PlantState::STATE_CACTUS_HIGH;
      PlayBodyReanim("anim_idlehigh", ReanimLoopType::REANIM_LOOP, 20, 0.0f);
      if (mApp->IsIZombieLevel()) {
        aBodyReanim->mAnimRate = 0;
      }

      mLaunchCounter = 1;
    }
  } else if (mState == PlantState::STATE_CACTUS_HIGH) {
    if (FindTargetZombie(mRow, PlantWeapon::WEAPON_PRIMARY) == nullptr) {
      mState = PlantState::STATE_CACTUS_LOWERING;
      PlayBodyReanim("anim_lower", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 20, aBodyReanim->mDefinition->mFPS);
    }
  } else if (mState == PlantState::STATE_CACTUS_LOWERING) {
    if (aBodyReanim->mLoopCount > 0) {
      mState = PlantState::STATE_CACTUS_LOW;
      PlayIdleAnim(0.0f);
    }
  } else if (FindTargetZombie(mRow, PlantWeapon::WEAPON_PRIMARY)) {
    mState = PlantState::STATE_CACTUS_RISING;
    PlayBodyReanim("anim_rise", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 20, aBodyReanim->mDefinition->mFPS);
    mApp->PlayFoley(FoleyType::FOLEY_PLANTGROW);
  }
}

void Cactus::Launch() {
  if (mState == PlantState::STATE_CACTUS_HIGH) {
    FindTargetAndFire(mRow, PlantWeapon::WEAPON_PRIMARY);
  } else if (mState == PlantState::STATE_CACTUS_LOW) {
    FindTargetAndFire(mRow, PlantWeapon::WEAPON_SECONDARY);
  }
}

constinit const PlantDefinition Cattail::DEFINITION = {
    .mReanimationType = ReanimationType::REANIM_CATTAIL,
    .mPacketIndex = 27,
    .mSeedCost = 225,
    .mRefreshTime = 5000,
    .mIsShooter = true,
    .mLaunchRate = 150,
    .mPlantName = "CATTAIL",
    .mTraits = PlantTraits::AQUATIC | PlantTraits::UPGRADE | PlantTraits::TARGETS_ANY_ROW | PlantTraits::KEEPS_PUMPKIN_AFLOAT,
    .mUpgrade = PlantUpgrade{
        .mBase = SeedType::Of<LilyPad>(),
        .mWarning = "[REQUIRES_LILY_PAD]",
        .mNeedsAdvice = AdviceType::ADVICE_PLANT_NEEDS_LILYPAD,
        .mNeedsText = "[ADVICE_PLANT_NEEDS_LILYPAD]",
        .mOnlyOnAdvice = AdviceType::ADVICE_PLANT_ONLY_ON_LILYPAD,
        .mOnlyOnText = "[ADVICE_ONLY_ON_LILYPAD]",
    },
    .mShotTiming = {.mBodyRate = 30.0f, .mBodyCounter = 50, .mAlwaysAnimateBody = true, .mRepeatCounter = 50, .mFireCounters = {19}, .mRetarget = true},
    .mDamageRanges = GetBit(DamageRangeFlags::DAMAGES_GROUND) | GetBit(DamageRangeFlags::DAMAGES_FLYING) | GetBit(DamageRangeFlags::DAMAGES_DOG),
    .mAttackArea = {.mX = -BOARD_WIDTH, .mY = -BOARD_HEIGHT, .mWidth = BOARD_WIDTH * 2, .mHeight = BOARD_HEIGHT * 2, .mAbsolute = true},
    .mShot = PlantShot{ProjectileType::Of<Projectiles::Spike>(), 20, -3},
    .mShadow = {.mVisible = false},
    .mPacketLayout = {0.45f, 8.0f, 13.0f},
};

constinit const PlantDefinition Starfruit::DEFINITION = {
    .mReanimationType = ReanimationType::REANIM_STARFRUIT,
    .mPacketIndex = 30,
    .mSeedCost = 125,
    .mRefreshTime = 750,
    .mIsShooter = true,
    .mLaunchRate = 150,
    .mPlantName = "STARFRUIT",
    .mShadow = {.mVisible = false},
    .mHeightOffset = 10.0f,
    .mPacketLayout = {0.5f, 6.0f, 8.0f},
};

bool Starfruit::FindTarget() {
  if (mRecentlyEatenCountdown > 0) {
    return true;
  }

  unsigned int const aDamageRangeFlags = GetDamageRangeFlags(PlantWeapon::WEAPON_PRIMARY);
  int const aCenterStarX = mX + 40;
  int const aCenterStarY = mY + 40;

  for (Zombie *aZombie : mBoard->Zombies()) {
    Rect aZombieRect = aZombie->GetZombieRect();
    if (aZombie->EffectedByDamage(aDamageRangeFlags)) {
      if (aZombie->Is<Zombies::Boss>() && mPlantCol >= 5) {
        return true;
      }

      if (aZombie->mRow == mRow) {
        if (aZombieRect.mX + aZombieRect.mWidth < aCenterStarX) {
          return true;
        }
      } else {
        if (aZombie->Is<Zombies::Digger>()) {
          aZombieRect.mX += 10;
        }

        const int aHalfWidth = aZombieRect.mWidth / 2;
        const int aCenterZombieY = aZombieRect.mY + aZombieRect.mHeight / 2;
        const float aProjectileTime = Distance2D(aCenterStarX, aCenterStarY, aZombieRect.mX + aHalfWidth, aCenterZombieY) / 3.33f;
        const int aZombieHitX = static_cast<int>(aZombie->ZombieTargetLeadX(aProjectileTime) - aHalfWidth);
        if ((aZombieHitX + aZombieRect.mWidth > aCenterStarX) && (aZombieHitX < aCenterStarX)) {
          return true;
        }

        const int aCenterZombieX = aZombieHitX + aHalfWidth;
        const float aAngle = static_cast<float>(RadiansToDegrees(std::atan2(aCenterZombieY - aCenterStarY, aCenterZombieX - aCenterStarX)));
        if (abs(aZombie->mRow - mRow) < 2) {
          if ((aAngle > 20.0f && aAngle < 40.0f) || (aAngle < -25.0f && aAngle > -45.0f)) {
            return true;
          }
        } else {
          if ((aAngle > 25.0f && aAngle < 35.0f) || (aAngle < -28.0f && aAngle > -38.0f)) {
            return true;
          }
        }
      }
    }
  }

  return false;
}

void Starfruit::Launch() {
  if (FindTarget()) {
    PlayBodyReanim("anim_shoot", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 20, 28.0f);
    mShootingCounter = 40;
  }
}

void Starfruit::Fire(Zombie * /*theTargetZombie*/, int /*theRow*/, PlantWeapon /*thePlantWeapon*/) {
  mApp->PlayFoley(FoleyType::FOLEY_THROW);

  float const aShootAngleX = std::cos(DegreesToRadians(30.0f)) * 3.33f;
  float const aShootAngleY = std::sin(DegreesToRadians(30.0f)) * 3.33f;
  for (int i = 0; i < 5; i++) {
    Projectile *aProjectile =
        mBoard->AddProjectile(mX + 25, mY + 25, mRenderOrder - 1, mRow, ProjectileType::Of<Projectiles::Star>());
    aProjectile->mDamageRangeFlags = GetDamageRangeFlags(PlantWeapon::WEAPON_PRIMARY);
    aProjectile->mMotionType = ProjectileMotion::MOTION_STAR;

    switch (i) {
    case 0:
      aProjectile->mVelX = -3.33f;
      aProjectile->mVelY = 0.0f;
      break;
    case 1:
      aProjectile->mVelX = 0.0f;
      aProjectile->mVelY = 3.33f;
      break;
    case 2:
      aProjectile->mVelX = 0.0f;
      aProjectile->mVelY = -3.33f;
      break;
    case 3:
      aProjectile->mVelX = aShootAngleX;
      aProjectile->mVelY = aShootAngleY;
      break;
    case 4:
      aProjectile->mVelX = aShootAngleX;
      aProjectile->mVelY = -aShootAngleY;
      break;
    default:
      TOD_ASSERT(false);
      break;
    }
  }
}

void SpikePlant::UpdateBehavior() {
  Reanimation const *aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
  if (mState == PlantState::STATE_SPIKEWEED_ATTACKING) {
    if (mStateCountdown == 0) {
      mState = PlantState::STATE_NOTREADY;
    } else if (IsAttackFrame()) {
      DoRowAreaDamage(20, GetBit(DamageFlags::DAMAGE_BYPASSES_SHIELD) | GetBit(DamageFlags::DAMAGE_SPIKE));
    }

    if (aBodyReanim->mLoopCount > 0) {
      PlayIdleAnim(RandRangeFloat(12.0f, 15.0f));
    }
  } else if (FindTargetZombie(mRow, PlantWeapon::WEAPON_PRIMARY)) {
    Attack();
  }
}

void SpikePlant::Attack() {
  TOD_ASSERT(IsSpiky());

  if (mState != PlantState::STATE_SPIKEWEED_ATTACKING) {
    PlayBodyReanim("anim_attack", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 20, 18.0f);
    mApp->PlaySample(SOUND_THROW);

    mState = PlantState::STATE_SPIKEWEED_ATTACKING;
    mStateCountdown = 100;
  }
}

constinit const PlantDefinition Spikeweed::DEFINITION = {
    .mReanimationType = ReanimationType::REANIM_SPIKEWEED,
    .mPacketIndex = 22,
    .mSeedCost = 100,
    .mRefreshTime = 750,
    .mPlantName = "SPIKEWEED",
    .mTraits = PlantTraits::SPIKY | PlantTraits::SKIPS_ZOMBIE_PEA_COLLISION,
    .mAttackArea = {.mX = 20, .mWidth = -50, .mUsePlantWidth = true},
    .mShadow = {.mVisible = false},
    .mPotOffset = {.mScaleFix = -8.0f},
    .mPacketLayout = {0.4f, 8.0f, 12.0f},
};

constinit const PlantDefinition Spikerock::DEFINITION = {
    .mReanimationType = ReanimationType::REANIM_SPIKEROCK,
    .mPacketIndex = 27,
    .mSeedCost = 125,
    .mRefreshTime = 5000,
    .mPlantName = "SPIKEROCK",
    .mTraits = PlantTraits::UPGRADE | PlantTraits::SPIKY | PlantTraits::SKIPS_ZOMBIE_PEA_COLLISION | PlantTraits::SURVIVES_CRUSHING,
    .mHealth = 450,
    .mUpgrade = PlantUpgrade{
        .mBase = SeedType::Of<Spikeweed>(),
        .mWarning = "[REQUIRES_SPIKEWEED]",
        .mNeedsAdvice = AdviceType::ADVICE_PLANT_NEEDS_SPIKEWEED,
        .mNeedsText = "[ADVICE_PLANT_NEEDS_SPIKEWEED]",
        .mOnlyOnAdvice = AdviceType::ADVICE_PLANT_ONLY_ON_SPIKEWEED,
        .mOnlyOnText = "[ADVICE_ONLY_ON_SPIKEWEED]",
    },
    .mAttackArea = {.mX = 20, .mWidth = -50, .mUsePlantWidth = true},
    .mShadow = {.mVisible = false},
    .mHeightOffset = 6.0f,
    .mPacketLayout = {0.4f, 8.0f, 12.0f},
    .mPacketPicture = 12,
};

void Spikerock::TakeSpikeDamage() {
  Reanimation *aBodyReanim = mApp->ReanimationGet(mBodyReanimID);

  Attack();

  mPlantHealth -= 50;
  if (mPlantHealth <= 300) {
    aBodyReanim->AssignRenderGroupToTrack("bigspike3", RENDER_GROUP_HIDDEN);
  }
  if (mPlantHealth <= 150) {
    aBodyReanim->AssignRenderGroupToTrack("bigspike2", RENDER_GROUP_HIDDEN);
  }
  if (mPlantHealth <= 0) {
    mApp->PlayFoley(FoleyType::FOLEY_SQUISH);
    Die();
  }
}

constinit const PlantDefinition Chomper::DEFINITION = {
    .mReanimationType = ReanimationType::REANIM_CHOMPER,
    .mPacketIndex = 31,
    .mSeedCost = 150,
    .mRefreshTime = 750,
    .mPlantName = "CHOMPER",
    .mTraits = PlantTraits::TARGETS_LIVE_UNGRABBED_ZOMBIES,
    .mDamageRanges = GetBit(DamageRangeFlags::DAMAGES_GROUND) | GetBit(DamageRangeFlags::DAMAGES_DOG),
    .mAttackArea = {.mX = 80, .mWidth = 40},
    .mShadow = {.mOffsetX = -21.0f, .mOffsetY = 57.0f},
    .mPotOffset = {.mY = -5.0f},
    .mPacketLayout = {0.4f, 8.0f, 12.0f},
    .mPacketPicture = 1,
};

void Chomper::UpdateBehavior() {
  Reanimation *aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID);
  if (aBodyReanim == nullptr) {
    return;
  }
  if (mState == PlantState::STATE_READY) {
    if (FindTargetZombie(mRow, PlantWeapon::WEAPON_PRIMARY)) {
      PlayBodyReanim("anim_bite", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 20, 24.0f);
      mState = PlantState::STATE_CHOMPER_BITING;
      mStateCountdown = 70;
    }
  } else if (mState == PlantState::STATE_CHOMPER_BITING) {
    if (mStateCountdown == 0) {
      mApp->PlayFoley(FoleyType::FOLEY_BIGCHOMP);

      Zombie *aZombie = FindTargetZombie(mRow, PlantWeapon::WEAPON_PRIMARY);
      bool const aDoBite = aZombie != nullptr && aZombie->HasTrait(ZombieTraits::CHOMPER_ONLY_BITES);
      bool const aDoMiss = aZombie == nullptr ||
                           (!aZombie->mStatus.IsImmobilized() &&
                            (aZombie->IsBouncing() || aZombie->mZombiePhase == ZombiePhase::PHASE_POLEVAULTER_IN_VAULT ||
                             aZombie->mZombiePhase == ZombiePhase::PHASE_POLEVAULTER_PRE_VAULT));
      if (aDoBite) {
        mApp->PlayFoley(FoleyType::FOLEY_SPLAT);
        aZombie->TakeDamage(40, 0U);
      }
      if (aDoBite || aDoMiss) {
        mState = PlantState::STATE_CHOMPER_BITING_MISSED;
      } else {
        aZombie->DieWithLoot();
        mState = PlantState::STATE_CHOMPER_BITING_GOT_ONE;
      }
    }
  } else if (mState == PlantState::STATE_CHOMPER_BITING_GOT_ONE) {
    if (aBodyReanim->mLoopCount > 0) {
      PlayBodyReanim("anim_chew", ReanimLoopType::REANIM_LOOP, 0, 15.0f);
      if (mApp->IsIZombieLevel()) {
        aBodyReanim->mAnimRate = 0;
      }

      mState = PlantState::STATE_CHOMPER_DIGESTING;
      mStateCountdown = 4000;
    }
  } else if (mState == PlantState::STATE_CHOMPER_DIGESTING) {
    if (mStateCountdown == 0) {
      PlayBodyReanim("anim_swallow", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 20, 12.0f);
      mState = PlantState::STATE_CHOMPER_SWALLOWING;
    }
  } else if ((mState == PlantState::STATE_CHOMPER_SWALLOWING || mState == PlantState::STATE_CHOMPER_BITING_MISSED) &&
             aBodyReanim->mLoopCount > 0) {
    PlayIdleAnim(aBodyReanim->mDefinition->mFPS);
    mState = PlantState::STATE_READY;
  }
}

bool Chomper::AdjustReach(Zombie *theZombie, Rect &theAttackRect, int &theExtraRange) {
  if (theZombie->mZombiePhase == ZombiePhase::PHASE_DIGGER_WALKING) {
    theAttackRect.mX += 20;
    theAttackRect.mWidth -= 20;
  }

  const auto *aBungee = theZombie->As<Zombies::Bungee>();
  if (theZombie->mZombiePhase == ZombiePhase::PHASE_POGO_BOUNCING || (aBungee && aBungee->mTargetCol == mPlantCol)) {
    return false;
  }

  if (theZombie->mIsEating || mState == PlantState::STATE_CHOMPER_BITING) {
    theExtraRange = 60;
  }

  return true;
}

// A zombie it can eat is targeted over one it can only bite, then the one worth the most points, then the leftmost one.
int Chomper::GetTargetWeight(Zombie *theZombie) {
  int const aEdibleWeight = theZombie->HasTrait(ZombieTraits::CHOMPER_ONLY_BITES) ? 0 : 1000000;
  return aEdibleWeight + theZombie->GetDefinition().mZombieValue * 10000 + Plant::GetTargetWeight(theZombie);
}

constinit const PlantDefinition TangleKelp::DEFINITION = {
    .mReanimationType = ReanimationType::REANIM_TANGLEKELP,
    .mPacketIndex = 17,
    .mSeedCost = 25,
    .mRefreshTime = 3000,
    .mPlantName = "TANGLE_KELP",
    .mTraits = PlantTraits::AQUATIC | PlantTraits::TARGETS_LIVE_UNGRABBED_ZOMBIES | PlantTraits::CANNOT_BE_ZOMBIE_TARGET,
    .mDamageRanges = GetBit(DamageRangeFlags::DAMAGES_GROUND) | GetBit(DamageRangeFlags::DAMAGES_SUBMERGED),
    .mAttackArea = {.mX = 0, .mWidth = 0, .mUsePlantWidth = true},
    .mShadow = {.mVisible = false},
    .mHeightOffset = 24.0f,
    .mPotOffset = {.mScaleFix = -8.0f},
    .mPacketLayout = {0.4f, 8.0f, 12.0f},
};

void TangleKelp::UpdateBehavior() {
  if (mState != PlantState::STATE_TANGLEKELP_GRABBING) {
    Zombie *aZombie = FindTargetZombie(mRow, PlantWeapon::WEAPON_PRIMARY);
    if (aZombie) {
      mApp->PlayFoley(FoleyType::FOLEY_FLOOP);
      mState = PlantState::STATE_TANGLEKELP_GRABBING;
      mStateCountdown = 100;
      aZombie->PoolSplash(false);

      float aVinesPosX = -13.0f;
      float aVinesPosY = 15.0f;
      if (aZombie->Is<Zombies::Snorkel>()) {
        aVinesPosX = -43.0f;
        aVinesPosY = 55.0f;
      }
      if (aZombie->mZombiePhase == ZombiePhase::PHASE_DOLPHIN_RIDING) {
        aVinesPosX = -20.0f;
        aVinesPosY = 37.0f;
      }
      Reanimation *aGrabReanim =
          aZombie->AddAttachedReanim(static_cast<int>(aVinesPosX), static_cast<int>(aVinesPosY), ReanimationType::REANIM_TANGLEKELP);
      if (aGrabReanim) {
        aGrabReanim->SetFramesForLayer("anim_grab");
        aGrabReanim->mAnimRate = 24.0f;
        aGrabReanim->mLoopType = ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD;
      }

      mTargetZombieID = mBoard->ZombieGetID(aZombie);
      mBoard->mMayHaveTangleKelpTargets = true;
    }
  } else {
    if (mStateCountdown == 50) {
      Zombie *aZombie = mBoard->ZombieTryToGet(mTargetZombieID);
      if (aZombie) {
        aZombie->DragUnder();
        aZombie->PoolSplash(false);
      }
    }

    if (mStateCountdown == 20) {
      int const aRenderPosition = Board::MakeRenderOrder(RenderLayer::RENDER_LAYER_PARTICLE, mRow, 0);
      Reanimation *aSplashReanim =
          mApp->AddReanimation(mX - 23, mY + 7, aRenderPosition, ReanimationType::REANIM_SPLASH);
      aSplashReanim->OverrideScale(1.3f, 1.3f);

      mApp->AddTodParticle(mX + 31, mY + 64, aRenderPosition, ParticleEffect::PARTICLE_PLANTING_POOL);
      mApp->PlayFoley(FoleyType::FOLEY_ZOMBIE_ENTERING_WATER);
    }

    if (mStateCountdown == 0) {
      Die();

      Zombie *aZombie = mBoard->ZombieTryToGet(mTargetZombieID);
      if (aZombie) {
        aZombie->DieWithLoot();
      }
    }
  }
}

unsigned int Cactus::GetDamageRangeFlags(PlantWeapon thePlantWeapon) {
  return thePlantWeapon == PlantWeapon::WEAPON_SECONDARY ? GetBit(DamageRangeFlags::DAMAGES_GROUND) : Plant::GetDamageRangeFlags(thePlantWeapon);
}

bool Cactus::StartShooting(PlantWeapon thePlantWeapon) {
  if (mState != PlantState::STATE_CACTUS_HIGH) {
    return Plant::StartShooting(thePlantWeapon);
  }

  PlayBodyReanim("anim_shootinghigh", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 20, 35.0f);
  mShootingCounter = 23;
  return true;
}

void Cactus::FireAtEndOfAnimation() {
  Fire(nullptr, mRow, mState == PlantState::STATE_CACTUS_LOW ? PlantWeapon::WEAPON_SECONDARY : PlantWeapon::WEAPON_PRIMARY);
}

bool Cactus::ReturnToIdleAfterShooting() {
  if (mState != PlantState::STATE_CACTUS_HIGH) {
    return Plant::ReturnToIdleAfterShooting();
  }

  Reanimation *aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID);
  if (aBodyReanim == nullptr || aBodyReanim->mLoopCount <= 0) {
    return false;
  }

  PlayBodyReanim("anim_idlehigh", ReanimLoopType::REANIM_LOOP, 20, 0.0f);
  aBodyReanim->mAnimRate = mApp->IsIZombieLevel() ? 0.0f : aBodyReanim->mDefinition->mFPS;
  return true;
}

void Cattail::LaunchProjectile(Projectile &theProjectile, Point /*theOrigin*/, Zombie *theTargetZombie, int /*theRow*/, PlantWeapon /*thePlantWeapon*/) {
  theProjectile.mVelX = 2.0f;
  theProjectile.mMotionType = ProjectileMotion::MOTION_HOMING;
  theProjectile.mTargetZombieID = mBoard->ZombieGetID(theTargetZombie);
}

bool Spikeweed::IsAttackFrame() const {
  return mStateCountdown == 75;
}

bool Spikerock::IsAttackFrame() const {
  return mStateCountdown == 69 || mStateCountdown == 33;
}

void Spikerock::OnVehicleHit() {
  TakeSpikeDamage();
}

void Chomper::Setup(Reanimation * /*theBodyReanim*/) {
  mState = PlantState::STATE_READY;
}

void TangleKelp::Setup(Reanimation *theBodyReanim) {
  theBodyReanim->SetTruncateDisappearingFrames();
}

bool TangleKelp::AdjustReach(Zombie *theZombie, Rect & /*theAttackRect*/, int & /*theExtraRange*/) {
  return theZombie->mInPool;
}

void TangleKelp::Die() {
  if (IsOnBoard()) {
    if (Zombie *aZombie = mBoard->ZombieTryToGet(mTargetZombieID)) {
      aZombie->DieWithLoot();
    }
  }

  Plant::Die();
}
} // namespace Plants
