#include "Objects/Zombies/PlantHeads.hpp"

#include <array>
#include <optional>

#include "Common/ConstEnums.hpp"
#include "Common/Resources.hpp"
#include "Gameplay/Board.hpp"
#include "LawnApp.hpp"
#include "Objects/GridItem.hpp"
#include "Objects/Plant.hpp"
#include "Objects/ProjectileType.hpp"
#include "Objects/Zombie.hpp"
#include "Objects/ZombieDefinition.hpp"
#include "Objects/ZombieSetup.hpp"
#include "Objects/Zombies/Boss.hpp"
#include "SexyAppFramework/Common.hpp"
#include "SexyAppFramework/Rect.hpp"
#include "TodLib/Attachment.hpp"
#include "TodLib/Reanimator.hpp"
#include "TodLib/TodCommon.hpp"
#include "TodLib/TodFoley.hpp"

using namespace Sexy;

namespace Zombies {
void PlantHead::SetupPlantHead() {
  LoadPlainZombieReanim();
  const auto &aPlantHead = GetDefinition().mPlantHead;
  if (!aPlantHead) {
    throw std::bad_optional_access{};
  }
  Reanimation *aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
  if (!aPlantHead->mReplacesUpperBody && IsOnBoard()) {
    aBodyReanim->SetFramesForLayer("anim_walk2");
  }
  mSpecialHeadReanimID = AttachPlant(*aBodyReanim, *mApp, *aPlantHead);
}

ReanimationID PlantHead::AttachPlant(Reanimation &theBody, LawnApp &theApp, const ZombiePlantHead &thePlantHead) {
  theBody.AssignRenderGroupToPrefix("anim_hair", RENDER_GROUP_HIDDEN);
  const char *aBodyTrack = "anim_head1";
  if (thePlantHead.mReplacesUpperBody) {
    theBody.AssignRenderGroupToPrefix("anim_head", RENDER_GROUP_HIDDEN);
    theBody.AssignRenderGroupToPrefix("Zombie_tie", RENDER_GROUP_HIDDEN);
    aBodyTrack = "Zombie_body";
  } else {
    theBody.AssignRenderGroupToPrefix("anim_head2", RENDER_GROUP_HIDDEN);
    theBody.SetImageOverride(aBodyTrack, IMAGE_BLANK);
  }

  ReanimatorTrackInstance *aTrackInstance = theBody.GetTrackInstanceByName(aBodyTrack);
  Reanimation *aPlantReanim = theApp.AddReanimation(0.0f, 0.0f, 0, thePlantHead.mReanimationType);
  aPlantReanim->PlayReanim(thePlantHead.mIdleTrack, ReanimLoopType::REANIM_LOOP, 0, 15.0f);
  AttachEffect *aAttachEffect = AttachReanim(aTrackInstance->mAttachmentID, aPlantReanim, 0.0f, 0.0f);
  theBody.mFrameBasePose = 0;
  aAttachEffect->mOffset = TodScaleRotateTransformMatrix(thePlantHead.mOffsetX, thePlantHead.mOffsetY, 0.2f,
                                                         -thePlantHead.mScale, thePlantHead.mScale);
  return theApp.ReanimationGetID(aPlantReanim);
}

constinit const ZombieDefinition PeaHead::DEFINITION = {
    .mReanimationType = ReanimationType::REANIM_ZOMBIE,
    .mZombieValue = 1,
    .mFirstAllowedWave = 1,
    .mPickWeight = 4000,
    .mZombieName = "ZOMBIE_PEASHOOTER",
    .mTraits = ZombieTraits::ZOMBOTANY | ZombieTraits::CAN_ENTER_POOL |
               ZombieTraits::USES_FIRST_WALK_ANIMATION | ZombieTraits::BURNS_IN_PLACE,
    .mPlantHead = ZombiePlantHead{ReanimationType::REANIM_PEASHOOTER, "anim_head_idle", 65.0f, -5.0f},
    .mShootingHeadAnimRate = 35.0f,
    .mDeathFallTime = 0.77f,
    .mDeath2FallTime = 0.71f,
    .mSuperlongDeathFallTime = 0.788f,
};

void PeaHead::Setup(ZombieSetup & /*theSetup*/) {
  SetupPlantHead();

  mPhaseCounter = 150;
  mVariant = false;
}

void PeaHead::UpdateBehavior() {
  if (!mHasHead) {
    return;
  }

  if (mPhaseCounter == 35) {
    Reanimation *aHeadReanim = mApp->ReanimationGet(mSpecialHeadReanimID);
    aHeadReanim->PlayReanim("anim_shooting", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 20, 35.0f);
  } else if (mPhaseCounter == 0) {
    Reanimation *aHeadReanim = mApp->ReanimationGet(mSpecialHeadReanimID);
    aHeadReanim->PlayReanim("anim_head_idle", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 20, 15.0f);
    mApp->PlayFoley(FoleyType::FOLEY_THROW);

    Reanimation *aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
    int const aTrackIndex = aBodyReanim->FindTrackIndex("anim_head1");
    ReanimatorTransform aTransform;
    aBodyReanim->GetCurrentTransform(aTrackIndex, &aTransform);

    float aOriginX = mPosX + aTransform.mTransX - 9.0f;
    float const aOriginY = mPosY + aTransform.mTransY + 6.0f - mAltitude;
    if (mStatus.mMindControlled) {
      aOriginX += 90.0f * mScaleZombie;
      Projectile *aProjectile =
          mBoard->AddProjectile(static_cast<int>(aOriginX), static_cast<int>(aOriginY), mRenderOrder, mRow, ProjectileType::Of<Projectiles::Pea>());
      aProjectile->mDamageRangeFlags = GetBit(DamageRangeFlags::DAMAGES_GROUND);
    } else {
      Projectile *aProjectile =
          mBoard->AddProjectile(static_cast<int>(aOriginX), static_cast<int>(aOriginY), mRenderOrder, mRow, ProjectileType::Of<Projectiles::ZombiePea>());
      aProjectile->mMotionType = ProjectileMotion::MOTION_BACKWARDS;
      aProjectile->mDamageRangeFlags = GetBit(DamageRangeFlags::DAMAGES_MINDCONTROLLED);
    }

    mPhaseCounter = 150;
  }
}

constinit const ZombieDefinition GatlingHead::DEFINITION = {
    .mReanimationType = ReanimationType::REANIM_ZOMBIE,
    .mZombieValue = 3,
    .mFirstAllowedWave = 10,
    .mPickWeight = 2000,
    .mZombieName = "ZOMBIE_GATLING",
    .mTraits = ZombieTraits::ZOMBOTANY | ZombieTraits::CAN_ENTER_POOL |
               ZombieTraits::BURNS_IN_PLACE,
    .mPlantHead = ZombiePlantHead{ReanimationType::REANIM_GATLINGPEA, "anim_head_idle", 65.0f, -5.0f},
    .mShootingHeadAnimRate = 38.0f,
    .mDeathFallTime = 0.77f,
    .mDeath2FallTime = 0.71f,
    .mSuperlongDeathFallTime = 0.788f,
};

void GatlingHead::Setup(ZombieSetup & /*theSetup*/) {
  SetupPlantHead();

  mPhaseCounter = 150;
  mVariant = false;
}

void GatlingHead::UpdateBehavior() {
  if (!mHasHead) {
    return;
  }

  if (mPhaseCounter == 100) {
    Reanimation *aHeadReanim = mApp->ReanimationGet(mSpecialHeadReanimID);
    aHeadReanim->PlayReanim("anim_shooting", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 20, 38.0f);
  } else if (mPhaseCounter == 18 || mPhaseCounter == 35 || mPhaseCounter == 51 || mPhaseCounter == 68) {
    mApp->PlayFoley(FoleyType::FOLEY_THROW);

    Reanimation *aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
    int const aTrackIndex = aBodyReanim->FindTrackIndex("anim_head1");
    ReanimatorTransform aTransform;
    aBodyReanim->GetCurrentTransform(aTrackIndex, &aTransform);

    float aOriginX = mPosX + aTransform.mTransX - 9.0f;
    float const aOriginY = mPosY + aTransform.mTransY + 6.0f - mAltitude;

    if (mStatus.mMindControlled) {
      aOriginX += 90.0f * mScaleZombie;
      Projectile *aProjectile =
          mBoard->AddProjectile(static_cast<int>(aOriginX), static_cast<int>(aOriginY), mRenderOrder, mRow, ProjectileType::Of<Projectiles::Pea>());
      aProjectile->mDamageRangeFlags = GetBit(DamageRangeFlags::DAMAGES_GROUND);
    } else {
      Projectile *aProjectile =
          mBoard->AddProjectile(static_cast<int>(aOriginX), static_cast<int>(aOriginY), mRenderOrder, mRow, ProjectileType::Of<Projectiles::ZombiePea>());
      aProjectile->mMotionType = ProjectileMotion::MOTION_BACKWARDS;
    }
  } else if (mPhaseCounter == 0) {
    Reanimation *aHeadReanim = mApp->ReanimationGet(mSpecialHeadReanimID);
    aHeadReanim->PlayReanim("anim_head_idle", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 20, 15.0f);
    mPhaseCounter = 150;
  }
}

constinit const ZombieDefinition WallnutHead::DEFINITION = {
    .mReanimationType = ReanimationType::REANIM_ZOMBIE,
    .mZombieValue = 4,
    .mFirstAllowedWave = 1,
    .mPickWeight = 3000,
    .mZombieName = "ZOMBIE_WALLNUT",
    .mTraits = ZombieTraits::ZOMBOTANY | ZombieTraits::CAN_ENTER_POOL |
               ZombieTraits::BURNS_IN_PLACE,
    .mPlantHead = ZombiePlantHead{ReanimationType::REANIM_WALLNUT, "anim_idle", 50.0f, 0.0f, 0.8f, true},
    .mHelmHealth = 1100,
    .mDeathFallTime = 0.77f,
    .mDeath2FallTime = 0.71f,
    .mSuperlongDeathFallTime = 0.788f,
    .mButter = ZombieOverlay{-6.0f, -1.0f, 1.0f},
};

void WallnutHead::Setup(ZombieSetup & /*theSetup*/) {
  SetupPlantHead();

  mArmor.mHelmType = HelmType::HELMTYPE_WALLNUT;
  mArmor.mHelmHealth = GetDefinition().mHelmHealth;
  mVariant = false;
}

constinit const ZombieDefinition TallnutHead::DEFINITION = {
    .mReanimationType = ReanimationType::REANIM_ZOMBIE,
    .mZombieValue = 4,
    .mFirstAllowedWave = 10,
    .mPickWeight = 2000,
    .mZombieName = "ZOMBIE_TALLNUT",
    .mTraits = ZombieTraits::ZOMBOTANY | ZombieTraits::CAN_ENTER_POOL |
               ZombieTraits::BURNS_IN_PLACE,
    .mPlantHead = ZombiePlantHead{ReanimationType::REANIM_TALLNUT, "anim_idle", 37.0f, 0.0f, 0.8f, true},
    .mHelmHealth = 2200,
    .mDeathFallTime = 0.77f,
    .mDeath2FallTime = 0.71f,
    .mSuperlongDeathFallTime = 0.788f,
    .mButter = ZombieOverlay{-24.0f, -39.0f, 1.0f},
};

void TallnutHead::Setup(ZombieSetup & /*theSetup*/) {
  SetupPlantHead();

  mArmor.mHelmType = HelmType::HELMTYPE_TALLNUT;
  mArmor.mHelmHealth = GetDefinition().mHelmHealth;
  mVariant = false;
  mPosX += 30.0f;
}

constinit const ZombieDefinition JalapenoHead::DEFINITION = {
    .mReanimationType = ReanimationType::REANIM_ZOMBIE,
    .mZombieValue = 3,
    .mFirstAllowedWave = 10,
    .mPickWeight = 1000,
    .mZombieName = "ZOMBIE_JALAPENO",
    .mTraits = ZombieTraits::ZOMBOTANY | ZombieTraits::CAN_ENTER_POOL |
               ZombieTraits::BURNS_IN_PLACE,
    .mPlantHead = ZombiePlantHead{ReanimationType::REANIM_JALAPENO, "anim_idle", 55.0f, -5.0f, 1.0f, true},
    .mBodyHealth = 500,
    .mDeathFallTime = 0.77f,
    .mDeath2FallTime = 0.71f,
    .mSuperlongDeathFallTime = 0.788f,
};

void JalapenoHead::Setup(ZombieSetup & /*theSetup*/) {
  SetupPlantHead();

  mVariant = false;
  mBodyHealth = GetDefinition().mBodyHealth;
  int const aDistance = 275 + Rand(175);
  mPhaseCounter = static_cast<int>(aDistance / mVelX) * ZOMBIE_LIMP_SPEED_FACTOR;
}

void JalapenoHead::BurnRow(int theRow) {
  for (Zombie *aZombie : mBoard->Zombies()) {
    if ((aZombie->HasTrait(ZombieTraits::TARGETABLE_IN_ANY_ROW) || aZombie->mRow == theRow) &&
        aZombie->EffectedByDamage(
            GetBit(DamageRangeFlags::DAMAGES_GROUND) | GetBit(DamageRangeFlags::DAMAGES_SUBMERGED) |
            GetBit(DamageRangeFlags::DAMAGES_FLYING) | GetBit(DamageRangeFlags::DAMAGES_DOG) |
            GetBit(DamageRangeFlags::DAMAGES_OFF_GROUND) | GetBit(DamageRangeFlags::DAMAGES_DYING) |
            GetBit(DamageRangeFlags::DAMAGES_UNDERGROUND))) {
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

void JalapenoHead::UpdateBehavior() {
  if (!mHasHead) {
    return;
  }

  if (mPhaseCounter == 0) {
    mApp->PlayFoley(FoleyType::FOLEY_JALAPENO_IGNITE);
    mApp->PlayFoley(FoleyType::FOLEY_JUICY);
    mBoard->DoFwoosh(mRow);
    mBoard->ShakeBoard(3, -4);

    if (mStatus.mMindControlled) {
      BurnRow(mRow);
    } else {
      for (Plant *aPlant : mBoard->Plants()) {
        if (aPlant->mRow == mRow && !aPlant->NotOnGround()) {
          mBoard->mStats.mPlantsEaten++;
          aPlant->Die();
        }
      }
    }
    DieNoLoot();
  }
}

constinit const ZombieDefinition SquashHead::DEFINITION = {
    .mReanimationType = ReanimationType::REANIM_ZOMBIE,
    .mZombieValue = 3,
    .mFirstAllowedWave = 10,
    .mPickWeight = 2000,
    .mZombieName = "ZOMBIE_SQUASH",
    .mTraits = ZombieTraits::ZOMBOTANY | ZombieTraits::BURNS_IN_PLACE,
    .mPlantHead = ZombiePlantHead{ReanimationType::REANIM_SQUASH, "anim_idle", 55.0f, -15.0f, 0.75f},
    .mFastWalkSpeed = std::array{0.79f, 0.81f},
    .mDeathFallTime = 0.77f,
    .mDeath2FallTime = 0.71f,
    .mSuperlongDeathFallTime = 0.788f,
    .mButter = ZombieOverlay{6.0f, -9.0f, 1.0f},
};

void SquashHead::Setup(ZombieSetup & /*theSetup*/) {
  SetupPlantHead();

  mZombiePhase = ZombiePhase::PHASE_SQUASH_PRE_LAUNCH;
  mVariant = false;
}

int SquashHead::GetDestX() {
  int aDestX = mBoard->mGrid.GridToPixelX(mBoard->mGrid.PixelToGridXKeepOnBoard(mX, mY), mRow);

  if (mStatus.mMindControlled) {
    Zombie *aZombie = FindZombieTarget();
    if (aZombie) {
      aDestX = static_cast<int>(aZombie->ZombieTargetLeadX(0.0f));
    } else {
      aDestX = static_cast<int>(aDestX + 90.0f * mScaleZombie);
    }
  }

  return aDestX;
}

void SquashHead::UpdateBehavior() {
  if (mHasHead && mIsEating && mZombiePhase == ZombiePhase::PHASE_SQUASH_PRE_LAUNCH) {
    StopEating();
    PlayZombieReanim("anim_idle", ReanimLoopType::REANIM_LOOP, 20, 12.0f);
    mHasHead = false;

    Reanimation *aHeadReanim = mApp->ReanimationGet(mSpecialHeadReanimID);
    aHeadReanim->PlayReanim("anim_jumpup", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 20, 24.0f);
    aHeadReanim->mRenderOrder = mRenderOrder + 1;
    aHeadReanim->SetPosition(mPosX + 6.0f, mPosY - 21.0f);

    Reanimation *aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
    ReanimatorTrackInstance *aTrackInstance = aBodyReanim->GetTrackInstanceByName("anim_head1");
    AttachmentDetach(aTrackInstance->mAttachmentID);
    aHeadReanim->OverrideScale(0.75f, 0.75f);
    aHeadReanim->mOverlayMatrix[0][1] = 0.0f;

    mZombiePhase = ZombiePhase::PHASE_SQUASH_RISING;
    mPhaseCounter = 95;
  }

  if (mZombiePhase == ZombiePhase::PHASE_SQUASH_RISING) {
    int const aDestX = GetDestX();

    int const aPosX = TodAnimateCurve(50, 20, mPhaseCounter, 0, static_cast<int>(aDestX - mPosX), TodCurves::CURVE_EASE_IN_OUT);
    int const aPosY = TodAnimateCurve(50, 20, mPhaseCounter, 0, -20, TodCurves::CURVE_EASE_IN_OUT);

    Reanimation *aHeadReanim = mApp->ReanimationGet(mSpecialHeadReanimID);
    aHeadReanim->SetPosition(mPosX + aPosX + 6.0f, mPosY + aPosY - 21.0f);

    if (mPhaseCounter == 0) {
      aHeadReanim = mApp->ReanimationGet(mSpecialHeadReanimID);
      aHeadReanim->PlayReanim("anim_jumpdown", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 0, 60.0f);
      mZombiePhase = ZombiePhase::PHASE_SQUASH_FALLING;
      mPhaseCounter = 10;
    }
  }

  if (mZombiePhase == ZombiePhase::PHASE_SQUASH_FALLING) {
    int const aPosY = TodAnimateCurve(10, 0, mPhaseCounter, -20, 74, TodCurves::CURVE_LINEAR);
    int const aDestX = GetDestX();

    Reanimation *aHeadReanim = mApp->ReanimationGet(mSpecialHeadReanimID);
    aHeadReanim->SetPosition(mPosX + 6.0f + aDestX - mPosX, mPosY - 21.0f + aPosY);

    if (mPhaseCounter == 2) {

      if (mStatus.mMindControlled) {
        Rect const aAttackRect(aDestX - 73, static_cast<int>(mPosY + 4), 65, 90);

        for (Zombie *aZombie : mBoard->Zombies()) {
          if ((aZombie->mRow == mRow || aZombie->HasTrait(ZombieTraits::TARGETABLE_IN_ANY_ROW)) &&
              aZombie->EffectedByDamage(GetBit(DamageRangeFlags::DAMAGES_GROUND) |
                                        GetBit(DamageRangeFlags::DAMAGES_SUBMERGED) |
                                        GetBit(DamageRangeFlags::DAMAGES_DOG))) {
            Rect const aZombieRect = aZombie->GetZombieRect();
            if (GetRectOverlap(aAttackRect, aZombieRect) >
                aZombie->GetDefinition().mSquashMinOverlap) {
              aZombie->TakeDamage(1800, GetBit(DamageFlags::DAMAGE_HITS_SHIELD_AND_BODY) |
                                            GetBit(DamageFlags::DAMAGE_DOESNT_LEAVE_BODY));
            }
          }
        }
      } else {
        SquishAllInSquare(mBoard->mGrid.PixelToGridXKeepOnBoard(mX, mY), mRow, ZombieAttackType::ATTACKTYPE_CHEW);
      }
    }

    if (mPhaseCounter == 0) {
      mZombiePhase = ZombiePhase::PHASE_SQUASH_DONE_FALLING;
      mPhaseCounter = 100;

      mBoard->ShakeBoard(1, 4);
      mApp->PlayFoley(FoleyType::FOLEY_THUMP);
    }
  }

  if (mZombiePhase == ZombiePhase::PHASE_SQUASH_DONE_FALLING && mPhaseCounter == 0) {
    Reanimation *aHeadReanim = mApp->ReanimationGet(mSpecialHeadReanimID);
    aHeadReanim->ReanimationDie();
    mSpecialHeadReanimID = ReanimationID::REANIMATIONID_NULL;

    TakeDamage(1800, GetBit(DamageFlags::DAMAGE_DOESNT_CAUSE_FLASH) | GetBit(DamageFlags::DAMAGE_BYPASSES_SHIELD));
  }
}

void PlantHead::OnButtered() {
  if (Reanimation *aHeadReanim = mApp->ReanimationTryToGet(mSpecialHeadReanimID)) {
    aHeadReanim->mAnimRate = 0.0f;
  }
}

void PlantHead::OnButterRemoved() {
  if (Reanimation *aHeadReanim = mApp->ReanimationTryToGet(mSpecialHeadReanimID)) {
    const float aShootingRate = GetDefinition().mShootingHeadAnimRate;
    aHeadReanim->mAnimRate = aShootingRate != 0.0f && aHeadReanim->IsAnimPlaying("anim_shooting") ? aShootingRate : 15.0f;
  }
}

void SquashHead::OnBurning() {
  RemoveLostHead();
}

void SquashHead::OnDying() {
  RemoveLostHead();
}

void SquashHead::RemoveLostHead() {
  if (!mHasHead) {
    mApp->RemoveReanimation(mSpecialHeadReanimID);
    mSpecialHeadReanimID = ReanimationID::REANIMATIONID_NULL;
  }
}
} // namespace Zombies
