#include "Objects/Plants/Explosives.hpp"

#include <algorithm>
#include <array>
#include <vector>

#include "Common/ConstEnums.hpp"
#include "Common/Resources.hpp"
#include "Gameplay/Board.hpp"
#include "Gameplay/LawnGridSize.hpp"
#include "LawnApp.hpp"
#include "Objects/GridItem.hpp"
#include "Objects/Plant.hpp"
#include "Objects/PlantDefinition.hpp"
#include "Objects/ZombieDefinition.hpp"
#include "Objects/Zombies/AllZombies.hpp"
#include "SexyAppFramework/Common.hpp"
#include "SexyAppFramework/Rect.hpp"
#include "System/Achievements.hpp"
#include "TodLib/Reanimator.hpp"
#include "TodLib/TodCommon.hpp"
#include "TodLib/TodDebug.hpp"
#include "TodLib/TodFoley.hpp"
#include "TodLib/TodParticle.hpp"

using namespace Sexy;

namespace Plants {
void InstantExplosive::Setup(Reanimation *theBodyReanim) {
  TOD_ASSERT(theBodyReanim);

  if (IsInPlay()) {
    mDoSpecialCountdown = 100;

    theBodyReanim->SetFramesForLayer("anim_explode");
    theBodyReanim->mLoopType = ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD;

    mApp->PlayFoley(FoleyType::FOLEY_REVERSE_EXPLOSION);
  }
}

constinit const PlantDefinition CherryBomb::DEFINITION = {
    .mReanimationType = ReanimationType::REANIM_CHERRYBOMB,
    .mPacketIndex = 3,
    .mSeedCost = 150,
    .mRefreshTime = 5000,
    .mPlantName = "CHERRY_BOMB",
    .mTraits = PlantTraits::SPECIAL_WHEN_SQUISHED | PlantTraits::SHAKES_BEFORE_SPECIAL | PlantTraits::DRIVE_OVER_IGNORED | PlantTraits::CHEW_IMMUNE_WHEN_AWAKE,
    .mDamageRanges = DAMAGES_ALL_AROUND,
    .mExtraReanims = std::array{ReanimationType::REANIM_ZOMBIE_CHARRED, ReanimationType::REANIM_NONE},
};

constinit const PlantDefinition Jalapeno::DEFINITION = {
    .mReanimationType = ReanimationType::REANIM_JALAPENO,
    .mPacketIndex = 11,
    .mSeedCost = 125,
    .mRefreshTime = 5000,
    .mPlantName = "JALAPENO",
    .mTraits = PlantTraits::SPECIAL_WHEN_SQUISHED | PlantTraits::SHAKES_BEFORE_SPECIAL | PlantTraits::DRIVE_OVER_IGNORED | PlantTraits::CHEW_IMMUNE_WHEN_AWAKE,
    .mDamageRanges = DAMAGES_ALL_AROUND,
    .mExtraReanims = std::array{ReanimationType::REANIM_JALAPENO_FIRE, ReanimationType::REANIM_NONE},
};

void Jalapeno::BurnRow(int theRow) {
  unsigned int const aDamageRangeFlags = GetDamageRangeFlags(PlantWeapon::WEAPON_PRIMARY);

  for (Zombie *aZombie : mBoard->Zombies()) {
    if ((aZombie->HasTrait(ZombieTraits::TARGETABLE_IN_ANY_ROW) || aZombie->mRow == theRow) &&
        aZombie->EffectedByDamage(aDamageRangeFlags)) {
      aZombie->mStatus.RemoveColdEffects(*aZombie);
      aZombie->ApplyBurn();
    }
  }

  for (GridItem *aGridItem : mBoard->GridItems()) {
    if (aGridItem->mGridY == theRow && aGridItem->mGridItemType == GridItemType::GRIDITEM_LADDER) {
      aGridItem->GridItemDie();
    }
  }

  Zombies::Boss *aBossZombie = mBoard->GetBossZombie();
  if (aBossZombie && aBossZombie->mFireballRow == theRow) {
    aBossZombie->DestroyIceballInRow(theRow);
  }
}

constinit const PlantDefinition PotatoMine::DEFINITION = {
    .mReanimationType = ReanimationType::REANIM_POTATOMINE,
    .mPacketIndex = 37,
    .mSeedCost = 25,
    .mRefreshTime = 3000,
    .mPlantName = "POTATO_MINE",
    .mTraits = PlantTraits::TARGETS_LIVE_UNGRABBED_ZOMBIES | PlantTraits::SKIPS_ZOMBIE_PEA_COLLISION | PlantTraits::IMITATED_LESS_WASHED_OUT,
    .mBodyTransform = {.mScale = 0.8f, .mX = 12.0f, .mY = 12.0f},
    .mDamageRanges = GetBit(DamageRangeFlags::DAMAGES_GROUND) | GetBit(DamageRangeFlags::DAMAGES_SUBMERGED) | GetBit(DamageRangeFlags::DAMAGES_DOG) | GetBit(DamageRangeFlags::DAMAGES_UNDERGROUND),
    .mAttackArea = {.mX = 0, .mWidth = -25, .mUsePlantWidth = true},
    .mPotOffset = {.mScaleFix = -4.0f},
    .mPacketLayout = {0.4f, 8.0f, 12.0f},
    .mPacketPicture = 0,
};

void PotatoMine::Setup(Reanimation *theBodyReanim) {
  TOD_ASSERT(theBodyReanim);

  theBodyReanim->mAnimRate = 12.0f;

  if (IsInPlay()) {
    theBodyReanim->AssignRenderGroupToTrack("anim_glow", RENDER_GROUP_HIDDEN);
    mStateCountdown = 1500;
  } else {
    theBodyReanim->SetFramesForLayer("anim_armed");
    mState = PlantState::STATE_POTATO_ARMED;
  }
}

void PotatoMine::UpdateBehavior() {
  Reanimation *aBodyReanim = mApp->ReanimationGet(mBodyReanimID);

  if (mState == PlantState::STATE_NOTREADY) {
    if (mStateCountdown == 0) {
      mApp->AddTodParticle(mX + mWidth / 2.0f, mY + mHeight / 2.0f, mRenderOrder,
                           ParticleEffect::PARTICLE_POTATO_MINE_RISE);
      PlayBodyReanim("anim_rise", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 20, 18.0f);
      mState = PlantState::STATE_POTATO_RISING;
      mApp->PlayFoley(FoleyType::FOLEY_DIRT_RISE);
    }
  } else if (mState == PlantState::STATE_POTATO_RISING) {
    if (aBodyReanim->mLoopCount > 0) {
      float const aRate = RandRangeFloat(12.0f, 15.0f);
      PlayBodyReanim("anim_armed", ReanimLoopType::REANIM_LOOP, 0, aRate);

      Reanimation *aLightReanim =
          mApp->AddReanimation(0.0f, 0.0f, mRenderOrder + 2, GetDefinition().mReanimationType);
      aLightReanim->mLoopType = ReanimLoopType::REANIM_LOOP;
      aLightReanim->mAnimRate = aRate - 2.0f;
      aLightReanim->SetFramesForLayer("anim_glow");
      aLightReanim->mFrameCount = 10;
      aLightReanim->ShowOnlyTrack("anim_glow");
      aLightReanim->SetTruncateDisappearingFrames("anim_glow", false);
      mLightReanimID = mApp->ReanimationGetID(aLightReanim);
      aLightReanim->AttachToAnotherReanimation(aBodyReanim, "anim_light");

      mState = PlantState::STATE_POTATO_ARMED;
      mBlinkCountdown = 400 + Sexy::Rand(4000);
    }
  } else if (mState == PlantState::STATE_POTATO_ARMED) {
    if (FindTargetZombie(mRow, PlantWeapon::WEAPON_PRIMARY)) {
      DoSpecial();
    } else {
      Reanimation *aLightReanim = mApp->ReanimationTryToGet(mLightReanimID);
      if (aLightReanim) {
        aLightReanim->mFrameCount =
            TodAnimateCurve(200, 50, DistanceToClosestZombie(), 10, 3, TodCurves::CURVE_LINEAR);
      }
    }
  }
}

bool PotatoMine::AdjustReach(Zombie *theZombie, Rect &theAttackRect, int &theExtraRange) {
  if ((theZombie->Is<Zombies::Pogo>() && theZombie->mHasObject) ||
      theZombie->mZombiePhase == ZombiePhase::PHASE_POLEVAULTER_IN_VAULT ||
      theZombie->mZombiePhase == ZombiePhase::PHASE_POLEVAULTER_PRE_VAULT) {
    return false;
  }

  if (theZombie->Is<Zombies::PoleVaulter>()) {
    theAttackRect.mX += 40;
    theAttackRect.mWidth -= 40;
  }

  const auto *aBungee = theZombie->As<Zombies::Bungee>();
  if (aBungee && aBungee->mTargetCol != mPlantCol) {
    return false;
  }

  if (theZombie->mIsEating) {
    theExtraRange = 30;
  }

  return true;
}

int PotatoMine::DistanceToClosestZombie() {
  unsigned int const aDamageRangeFlags = GetDamageRangeFlags(PlantWeapon::WEAPON_PRIMARY);
  Rect const aAttackRect = GetPlantAttackRect(PlantWeapon::WEAPON_PRIMARY);
  int aClosestDistance = 1000;

  for (Zombie *aZombie : mBoard->Zombies()) {
    if (aZombie->mRow == mRow && aZombie->EffectedByDamage(aDamageRangeFlags)) {
      Rect const aZombieRect = aZombie->GetZombieRect();
      int const aDistance = -GetRectOverlap(aAttackRect, aZombieRect);
      if (aDistance < aClosestDistance) {
        aClosestDistance = std::max(aDistance, 0);
      }
    }
  }

  return aClosestDistance;
}

constinit const PlantDefinition IceShroom::DEFINITION = {
    .mReanimationType = ReanimationType::REANIM_ICESHROOM,
    .mPacketIndex = 36,
    .mSeedCost = 100,
    .mRefreshTime = 5000,
    .mPlantName = "ICE_SHROOM",
    .mTraits = PlantTraits::NOCTURNAL | PlantTraits::SPECIAL_WHEN_SQUISHED | PlantTraits::DRIVE_OVER_ONLY_ASLEEP | PlantTraits::CHEW_IMMUNE_WHEN_AWAKE,
};

void IceShroom::UpdateBehavior() {
  if (!mIsAsleep && mState != PlantState::STATE_DOINGSPECIAL) {
    mState = PlantState::STATE_DOINGSPECIAL;
    mDoSpecialCountdown = 100;
  }
}

void IceShroom::IceZombies() {
  for (Zombie *aZombie : mBoard->Zombies()) {
    aZombie->mStatus.HitIceTrap(*aZombie);
  }

  mBoard->mIce.mIceTrapCounter = 300;
  TodParticleSystem *aPoolSparklyParticle = mApp->ParticleTryToGet(mBoard->mScenery.mPoolSparklyParticleID);
  if (aPoolSparklyParticle) {
    aPoolSparklyParticle->mDontUpdate = false;
  }

  Zombies::Boss *aBossZombie = mBoard->GetBossZombie();
  if (aBossZombie) {
    aBossZombie->DestroyFireball();
  }
}

constinit const PlantDefinition DoomShroom::DEFINITION = {
    .mReanimationType = ReanimationType::REANIM_DOOMSHROOM,
    .mPacketIndex = 20,
    .mSeedCost = 325,
    .mRefreshTime = 5000,
    .mPlantName = "DOOM_SHROOM",
    .mTraits = PlantTraits::NOCTURNAL | PlantTraits::SPECIAL_WHEN_SQUISHED | PlantTraits::DRIVE_OVER_ONLY_ASLEEP | PlantTraits::CHEW_IMMUNE_WHEN_AWAKE,
    .mDamageRanges = DAMAGES_ALL_AROUND,
    .mPacketLayout = {0.4f, 8.0f, 12.0f},
};

void DoomShroom::UpdateBehavior() {
  if (mIsAsleep || mState == PlantState::STATE_DOINGSPECIAL) {
    return;
  }

  mState = PlantState::STATE_DOINGSPECIAL;
  mDoSpecialCountdown = 100;

  Reanimation *aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID);
  TOD_ASSERT(aBodyReanim);
  if (aBodyReanim == nullptr) {
    return;
  }

  aBodyReanim->SetFramesForLayer("anim_explode");
  aBodyReanim->mAnimRate = 23.0f;
  aBodyReanim->mLoopType = ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD;
  aBodyReanim->SetShakeOverride("DoomShroom_head1", 1.0f);
  aBodyReanim->SetShakeOverride("DoomShroom_head2", 2.0f);
  aBodyReanim->SetShakeOverride("DoomShroom_head3", 2.0f);
  mApp->PlayFoley(FoleyType::FOLEY_REVERSE_EXPLOSION);
}

void DoomShroom::KillAllPlantsNearDoom() {
  for (Plant *aPlant : mBoard->Plants()) {
    if (aPlant->mRow == mRow && aPlant->mPlantCol == mPlantCol) {
      aPlant->Die();
    }
  }
}

constinit const PlantDefinition Squash::DEFINITION = {
    .mReanimationType = ReanimationType::REANIM_SQUASH,
    .mPacketIndex = 21,
    .mSeedCost = 75,
    .mRefreshTime = 3000,
    .mPlantName = "SQUASH",
    .mTraits = PlantTraits::DRIVE_OVER_IGNORED | PlantTraits::IMITATED_LESS_WASHED_OUT,
    .mDamageRanges = DAMAGES_LOBBED_AT,
    .mAttackArea = {.mX = 20, .mWidth = -35, .mUsePlantWidth = true},
    .mShadow = {.mOffsetY = 56.0f},
    .mPacketLayout = {0.4f, 8.0f, 12.0f},
};

void Squash::UpdateBehavior() {
  Reanimation const *aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID);
  TOD_ASSERT(aBodyReanim);

  if (mState == PlantState::STATE_NOTREADY) {
    Zombie *aZombie = FindTarget();
    if (aZombie) {
      mTargetZombieID = mBoard->ZombieGetID(aZombie);
      mTargetX = static_cast<int>(aZombie->ZombieTargetLeadX(0.0f) - mWidth / 2.0f);
      mState = PlantState::STATE_SQUASH_LOOK;
      mStateCountdown = 80;
      PlayBodyReanim(mTargetX < mX ? "anim_lookleft" : "anim_lookright",
                     ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 10, 24.0f);
      mApp->PlayFoley(FoleyType::FOLEY_SQUASH_HMM);
    }
  } else if (mState == PlantState::STATE_SQUASH_LOOK) {
    if (mStateCountdown <= 0) {
      PlayBodyReanim("anim_jumpup", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 20, 24.0f);
      mState = PlantState::STATE_SQUASH_PRE_LAUNCH;
      mStateCountdown = 30;
    }
  } else if (mState == PlantState::STATE_SQUASH_PRE_LAUNCH) {
    if (mStateCountdown <= 0) {
      Zombie *aZombie = FindTarget();
      if (aZombie) {
        mTargetX = static_cast<int>(aZombie->ZombieTargetLeadX(30.0f) - mWidth / 2.0f);
      }

      mState = PlantState::STATE_SQUASH_RISING;
      if (mBoard) {
        mBoard->mGrid.InvalidatePlantGrid();
      }
      mStateCountdown = 50;
      mRenderOrder = Board::MakeRenderOrder(RenderLayer::RENDER_LAYER_PARTICLE, mRow, 0);
    }
  } else {
    int const aTargetCol = mBoard->mGrid.PixelToGridXKeepOnBoard(mTargetX, mY);
    int const aDestY = mBoard->mGrid.GridToPixelY(aTargetCol, mRow) + 8;

    if (mState == PlantState::STATE_SQUASH_RISING) {
      mX = TodAnimateCurve(50, 20, mStateCountdown, mBoard->mGrid.GridToPixelX(mPlantCol, mStartRow), mTargetX,
                           TodCurves::CURVE_EASE_IN_OUT);
      mY = TodAnimateCurve(50, 20, mStateCountdown, mBoard->mGrid.GridToPixelY(mPlantCol, mStartRow), aDestY - 120,
                           TodCurves::CURVE_EASE_IN_OUT);

      if (mStateCountdown == 0) {
        PlayBodyReanim("anim_jumpdown", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 0, 60.0f);
        mState = PlantState::STATE_SQUASH_FALLING;
        mStateCountdown = 10;
      }
    } else if (mState == PlantState::STATE_SQUASH_FALLING) {
      mY = TodAnimateCurve(10, 0, mStateCountdown, aDestY - 120, aDestY, TodCurves::CURVE_EASE_IN_OUT);

      if (mStateCountdown == 5) {
        DoDamage();
      }

      if (mStateCountdown == 0) {
        if (mBoard->mGrid.IsPoolSquare(aTargetCol, mRow)) {
          mApp->AddReanimation(mX - 11, mY + 20, mRenderOrder + 1, ReanimationType::REANIM_SPLASH);
          mApp->PlayFoley(FoleyType::FOLEY_SPLAT);
          mApp->PlaySample(SOUND_ZOMBIESPLASH);

          Die();
        } else {
          mState = PlantState::STATE_SQUASH_DONE_FALLING;
          mStateCountdown = 100;

          mBoard->ShakeBoard(1, 4);
          mApp->PlayFoley(FoleyType::FOLEY_THUMP);
          float const aOffsetY = mBoard->mScenery.StageHasRoof() ? 69.0f : 80.0f;
          mApp->AddTodParticle(mX + 40, mY + aOffsetY, mRenderOrder + 4,
                               ParticleEffect::PARTICLE_DUST_SQUASH);
        }
      }
    } else if ((mState == PlantState::STATE_SQUASH_DONE_FALLING) && (mStateCountdown == 0)) {
      Die();
    }
  }
}

Zombie *Squash::FindTarget() {
  unsigned int const aDamageRangeFlags = GetDamageRangeFlags(PlantWeapon::WEAPON_PRIMARY);
  Rect const aAttackRect = GetPlantAttackRect(PlantWeapon::WEAPON_PRIMARY);

  int aClosestRange = 0;
  Zombie *aClosestZombie = nullptr;

  for (Zombie *aZombie : mBoard->Zombies()) {
    if ((aZombie->mRow == mRow || aZombie->HasTrait(ZombieTraits::TARGETABLE_IN_ANY_ROW)) && aZombie->mHasHead &&
        !aZombie->IsTangleKelpTarget() && aZombie->EffectedByDamage(aDamageRangeFlags)) {
      Rect const aZombieRect = aZombie->GetZombieRect();

      if ((aZombie->mZombiePhase == ZombiePhase::PHASE_POLEVAULTER_PRE_VAULT && aZombieRect.mX < mX + 20) ||
          (aZombie->mZombiePhase != ZombiePhase::PHASE_POLEVAULTER_PRE_VAULT &&
           aZombie->mZombiePhase != ZombiePhase::PHASE_POLEVAULTER_IN_VAULT &&
           aZombie->mZombiePhase != ZombiePhase::PHASE_SNORKEL_INTO_POOL &&
           aZombie->mZombiePhase != ZombiePhase::PHASE_DOLPHIN_INTO_POOL &&
           aZombie->mZombiePhase != ZombiePhase::PHASE_DOLPHIN_RIDING &&
           aZombie->mZombiePhase != ZombiePhase::PHASE_DOLPHIN_IN_JUMP && !aZombie->IsBobsledTeamWithSled())) {
        int const aRange = -GetRectOverlap(aAttackRect, aZombieRect);
        if (aRange <= (aZombie->mIsEating ? 110 : 70)) {
          int aPlantX = aAttackRect.mX;
          if (aZombie->mZombiePhase == ZombiePhase::PHASE_POLEVAULTER_POST_VAULT ||
              aZombie->mZombiePhase == ZombiePhase::PHASE_POLEVAULTER_PRE_VAULT ||
              aZombie->mZombiePhase == ZombiePhase::PHASE_DOLPHIN_WALKING_IN_POOL ||
              aZombie->HasTrait(ZombieTraits::SQUASH_EXTRA_TARGET_RANGE) || mApp->IsScaryPotterLevel()) {
            aPlantX = aAttackRect.mX - 60;
          }

          if (aZombie->IsWalkingBackwards() || aZombieRect.mX + aZombieRect.mWidth >= aPlantX) {
            if (mBoard->ZombieGetID(aZombie) == mTargetZombieID) {
              return aZombie;
            }

            if (aClosestZombie == nullptr || aRange < aClosestRange) {
              aClosestZombie = aZombie;
              aClosestRange = aRange;
            }
          }
        }
      }
    }
  }

  return aClosestZombie;
}

void Squash::DoDamage() {
  unsigned int const aDamageRangeFlags = GetDamageRangeFlags(PlantWeapon::WEAPON_PRIMARY);
  Rect const aAttackRect = GetPlantAttackRect(PlantWeapon::WEAPON_PRIMARY);

  for (Zombie *aZombie : mBoard->Zombies()) {
    if ((aZombie->mRow == mRow || aZombie->HasTrait(ZombieTraits::TARGETABLE_IN_ANY_ROW)) &&
        aZombie->EffectedByDamage(aDamageRangeFlags)) {
      Rect const aZombieRect = aZombie->GetZombieRect();
      if (GetRectOverlap(aAttackRect, aZombieRect) >
          aZombie->GetDefinition().mSquashMinOverlap) {
        aZombie->TakeDamage(1800, GetBit(DamageFlags::DAMAGE_HITS_SHIELD_AND_BODY) |
                                      GetBit(DamageFlags::DAMAGE_DOESNT_LEAVE_BODY));
      }
    }
  }
}

void CherryBomb::DoSpecial() {
  int const aPosX = mX + mWidth / 2;
  int const aPosY = mY + mHeight / 2;
  unsigned int const aDamageRangeFlags = GetDamageRangeFlags(PlantWeapon::WEAPON_PRIMARY);

  mApp->PlayFoley(FoleyType::FOLEY_CHERRYBOMB);
  mApp->PlayFoley(FoleyType::FOLEY_JUICY);

  std::vector<Zombie *> const aZombiesInRange =
      mBoard->GetZombiesInRadius(mRow, aPosX, aPosY, 250, 3, aDamageRangeFlags);
  if (aZombiesInRange.size() > 10) {
    mApp->mAchievements->GiveAchievement(AchievementID::ACHIEVEMENT_EXPLODONATOR);
  }
  mBoard->KillAllZombiesInRadius(mRow, aPosX, aPosY, 115, 1, true, aDamageRangeFlags);

  mApp->AddTodParticle(aPosX, aPosY, static_cast<int>(RenderLayer::RENDER_LAYER_TOP), ParticleEffect::PARTICLE_POWIE);
  mBoard->ShakeBoard(3, -4);

  Die();
}

void Jalapeno::DoSpecial() {
  mApp->PlayFoley(FoleyType::FOLEY_JALAPENO_IGNITE);
  mApp->PlayFoley(FoleyType::FOLEY_JUICY);

  mBoard->DoFwoosh(mRow);
  mBoard->ShakeBoard(3, -4);

  BurnRow(mRow);
  if (mRow >= 0 && mRow < MAX_GRID_SIZE_Y) {
    mBoard->mIce.mIceTimer[mRow] = 20;
  }

  Die();
}

void PotatoMine::DoSpecial() {
  unsigned int const aDamageRangeFlags = GetDamageRangeFlags(PlantWeapon::WEAPON_PRIMARY);

  int const aPosX = mX + mWidth / 2 - 20;
  int const aPosY = mY + mHeight / 2;

  mApp->PlaySample(SOUND_POTATO_MINE);
  mBoard->KillAllZombiesInRadius(mRow, aPosX, aPosY, 60, 0, false, aDamageRangeFlags);
  if (!mApp->IsIZombieLevel()) {
    mApp->mAchievements->GiveAchievement(AchievementID::ACHIEVEMENT_SPUDOW);
  }

  int const aRenderPosition = Board::MakeRenderOrder(RenderLayer::RENDER_LAYER_PARTICLE, mRow, 0);
  mApp->AddTodParticle(aPosX + 20.0f, aPosY, aRenderPosition, ParticleEffect::PARTICLE_POTATO_MINE);
  mBoard->ShakeBoard(3, -4);

  Die();
}

void IceShroom::DoSpecial() {
  int const aPosX = mX + mWidth / 2;
  int const aPosY = mY + mHeight / 2;

  mApp->PlayFoley(FoleyType::FOLEY_FROZEN);
  IceZombies();
  mApp->AddTodParticle(aPosX, aPosY, static_cast<int>(RenderLayer::RENDER_LAYER_TOP), ParticleEffect::PARTICLE_ICE_TRAP);

  Die();
}

void DoomShroom::DoSpecial() {
  int const aPosX = mX + mWidth / 2;
  int const aPosY = mY + mHeight / 2;
  unsigned int const aDamageRangeFlags = GetDamageRangeFlags(PlantWeapon::WEAPON_PRIMARY);

  mApp->PlaySample(SOUND_DOOMSHROOM);

  mBoard->KillAllZombiesInRadius(mRow, aPosX, aPosY, 250, 3, true, aDamageRangeFlags);
  KillAllPlantsNearDoom();

  mApp->AddTodParticle(aPosX, aPosY, static_cast<int>(RenderLayer::RENDER_LAYER_TOP), ParticleEffect::PARTICLE_DOOM);
  if (GridItem *aCrater = mBoard->mGrid.AddACrater(mPlantCol, mRow)) {
    aCrater->mGridItemCounter = 30000;
  }
  mBoard->ShakeBoard(3, -4);

  Die();
}

bool PotatoMine::SpecialWhenSquished() const {
  return mState != PlantState::STATE_NOTREADY;
}

bool PotatoMine::CanBlink() {
  return mState == PlantState::STATE_POTATO_ARMED;
}

bool Squash::NotOnGround() {
  return mState == PlantState::STATE_SQUASH_RISING || mState == PlantState::STATE_SQUASH_FALLING || mState == PlantState::STATE_SQUASH_DONE_FALLING ||
         Plant::NotOnGround();
}

bool Squash::CanBeSquished() const {
  return mState == PlantState::STATE_NOTREADY;
}

// The shadow stays on the ground as it jumps.
PlantShadow Squash::GetShadow() {
  PlantShadow aShadow = Plant::GetShadow();
  if (mBoard) {
    aShadow.mOffsetY += mBoard->mGrid.GridToPixelY(mPlantCol, mRow) - mY;
  }
  return aShadow;
}
} // namespace Plants
