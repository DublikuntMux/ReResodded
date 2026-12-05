#include <algorithm>
#include <array>

#include "Common/ConstEnums.hpp"
#include "Common/Resources.hpp"
#include "Gameplay/Board.hpp"
#include "Gameplay/Challenge.hpp"
#include "Gameplay/Cutscene.hpp"
#include "Gameplay/LawnGridSize.hpp"
#include "LawnApp.hpp"
#include "Objects/GridItem.hpp"
#include "Objects/LawnMower.hpp"
#include "Objects/Plant.hpp"
#include "Objects/PlantDefinition.hpp"
#include "Objects/Plants/AllPlants.hpp"
#include "Objects/Projectile.hpp"
#include "Objects/Zombie.hpp"
#include "Objects/ZombieDefinition.hpp"
#include "Objects/ZombieRenderer.hpp"
#include "Objects/ZombieType.hpp"
#include "Objects/Zombies/AllZombies.hpp"
#include "SexyAppFramework/Color.hpp"
#include "SexyAppFramework/Common.hpp"
#include "SexyAppFramework/Rect.hpp"
#include "StringCompare.hpp"
#include "System/Achievements.hpp"
#include "System/Music.hpp"
#include "TodLib/Attachment.hpp"
#include "TodLib/Reanimator.hpp"
#include "TodLib/TodCommon.hpp"
#include "TodLib/TodDebug.hpp"
#include "TodLib/TodFoley.hpp"
#include "TodLib/TodParticle.hpp"
#include "Widget/AlmanacDialog.hpp"
#include "Widget/ZombatarWidget.hpp"

using namespace Sexy;

void Zombie::SetupDoorArms(Reanimation *theReanim, bool theShow) {
  int aArmGroup = RENDER_GROUP_NORMAL;
  int aDoorGroup = RENDER_GROUP_HIDDEN;
  if (theShow) {
    aArmGroup = RENDER_GROUP_HIDDEN;
    aDoorGroup = RENDER_GROUP_NORMAL;
  }

  theReanim->AssignRenderGroupToPrefix("Zombie_outerarm_hand", aArmGroup);
  theReanim->AssignRenderGroupToPrefix("Zombie_outerarm_lower", aArmGroup);
  theReanim->AssignRenderGroupToPrefix("Zombie_outerarm_upper", aArmGroup);
  theReanim->AssignRenderGroupToPrefix("anim_innerarm", aArmGroup);
  theReanim->AssignRenderGroupToPrefix("Zombie_outerarm_screendoor",
                                       theShow ? RENDER_GROUP_OVER_SHIELD : RENDER_GROUP_HIDDEN);
  theReanim->AssignRenderGroupToPrefix("Zombie_innerarm_screendoor", aDoorGroup);
  theReanim->AssignRenderGroupToPrefix("Zombie_innerarm_screendoor_hand", aDoorGroup);
}

void Zombie::SetupReanimLayers(Reanimation *theReanim, ZombieType theZombieType) {
  theReanim->AssignRenderGroupToPrefix("anim_cone", RENDER_GROUP_HIDDEN);
  theReanim->AssignRenderGroupToPrefix("anim_bucket", RENDER_GROUP_HIDDEN);
  theReanim->AssignRenderGroupToPrefix("anim_screendoor", RENDER_GROUP_HIDDEN);
  theReanim->AssignRenderGroupToPrefix("Zombie_flaghand", RENDER_GROUP_HIDDEN);
  theReanim->AssignRenderGroupToPrefix("Zombie_duckytube", RENDER_GROUP_HIDDEN);
  theReanim->AssignRenderGroupToPrefix("anim_tongue", RENDER_GROUP_HIDDEN);
  theReanim->AssignRenderGroupToPrefix("Zombie_mustache", RENDER_GROUP_HIDDEN);
  SetupDoorArms(theReanim, false);

  if (!theZombieType) {
    return;
  }
  if (theZombieType->mHasDoorArms) {
    SetupDoorArms(theReanim, true);
  }
  for (const auto &aChange : theZombieType->mLayerChanges) {
    if (!aChange.mTrack) {
      break;
    }
    if (aChange.mIsPrefix) {
      theReanim->AssignRenderGroupToPrefix(aChange.mTrack, aChange.mGroup);
    } else {
      theReanim->AssignRenderGroupToTrack(aChange.mTrack, aChange.mGroup);
    }
  }
}

void Zombie::ReanimIgnoreClipRect(const char *theTrackName, bool theIgnoreClipRect) {
  Reanimation *aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
  if (aBodyReanim == nullptr) {
    return;
  }

  for (int i = 0; i < aBodyReanim->mDefinition->mTrackCount; i++) {
    if (CompareNoCase(aBodyReanim->mDefinition->mTracks[i].mName, theTrackName) == 0) {
      aBodyReanim->mTrackInstances[i].mIgnoreClipRect = theIgnoreClipRect;
    }
  }
}

void Zombie::ReanimReenableClipping() {
  Reanimation *aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
  if (aBodyReanim == nullptr) {
    return;
  }

  for (int i = 0; i < aBodyReanim->mDefinition->mTrackCount; i++) {
    aBodyReanim->mTrackInstances[i].mIgnoreClipRect = false;
  }
}

void Zombie::LoadPlainZombieReanim(bool theWithDuckyTube) {
  mZombieAttackRect = Rect(20, 0, 50, 115);
  Reanimation *aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
  if (aBodyReanim == nullptr) {
    return;
  }

  SetupReanimLayers(aBodyReanim, GetType());
  if (mBoard) {
    EnableMustache(mBoard->mDebug.mMustacheMode);
    EnableFuture(mBoard->mDebug.mFutureMode);
  }

  if ((mBoard && mRow >= 0 && mRow < MAX_GRID_SIZE_Y &&
       mBoard->mGrid.mPlantRow[mRow] == PlantRowType::PLANTROW_POOL) ||
      theWithDuckyTube) {
    ReanimShowPrefix("zombie_duckytube", RENDER_GROUP_NORMAL);
    ReanimIgnoreClipRect("Zombie_duckytube", true);
    ReanimIgnoreClipRect("Zombie_outerarm_hand", true);
    ReanimIgnoreClipRect("Zombie_innerarm3", true);
    SetupWaterTrack("Zombie_whitewater");
    SetupWaterTrack("Zombie_whitewater2");
  }
}

Reanimation *Zombie::LoadReanim(ReanimationType theReanimationType) {
  Reanimation *aBodyReanim = mApp->AddReanimation(0.0f, 0.0f, 0, theReanimationType);
  mBodyReanimID = mApp->ReanimationGetID(aBodyReanim);
  aBodyReanim->mLoopType = ReanimLoopType::REANIM_LOOP;
  aBodyReanim->mIsAttachment = true;

  if (!IsOnBoard()) {
    if (Rand(4) > 0 && aBodyReanim->TrackExists("anim_idle2")) {
      float const aRanimRate = RandRangeFloat(12.0f, 24.0f);
      PlayZombieReanim("anim_idle2", ReanimLoopType::REANIM_LOOP, 0, aRanimRate);
    } else if (aBodyReanim->TrackExists("anim_idle")) {
      float const aRanimRate = RandRangeFloat(12.0f, 18.0f);
      PlayZombieReanim("anim_idle", ReanimLoopType::REANIM_LOOP, 0, aRanimRate);
    }

    aBodyReanim->mAnimTime = RandRangeFloat(0.0f, 0.99f);
  } else {
    StartWalkAnim(0);
  }

  return aBodyReanim;
}

void Zombie::PlayZombieReanim(const char *theTrackName, ReanimLoopType theLoopType, int theBlendTime, float theAnimRate) {
  Reanimation *aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID);
  if (aBodyReanim == nullptr) {
    return;
  }

  aBodyReanim->PlayReanim(theTrackName, theLoopType, theBlendTime, theAnimRate);
  if (theAnimRate != 0.0f) {
    mOriginalAnimRate = theAnimRate;
  }
  UpdateAnimSpeed();
}

void Zombie::OverrideParticleScale(TodParticleSystem *theParticle) const {
  if (theParticle) {
    theParticle->OverrideScale(nullptr, mScaleZombie);
  }
}

void Zombie::OverrideParticleColor(TodParticleSystem *theParticle) const {
  if (theParticle) {
    if (mStatus.mMindControlled) {
      theParticle->OverrideColor(nullptr, ZOMBIE_MINDCONTROLLED_COLOR);
      theParticle->OverrideExtraAdditiveDraw(nullptr, true);
    } else if (mStatus.mChilledCounter > 0 || mStatus.mIceTrapCounter > 0) {
      theParticle->OverrideColor(nullptr, Color(75, 75, 255, 255));
      theParticle->OverrideExtraAdditiveDraw(nullptr, true);
    }
  }
}

void Zombie::SetupReanimForLostHead() {
  ReanimShowPrefix("anim_head", RENDER_GROUP_HIDDEN);
  ReanimShowPrefix("anim_hair", RENDER_GROUP_HIDDEN);
  ReanimShowPrefix("anim_tongue", RENDER_GROUP_HIDDEN);
}

void Zombie::SetupReanimForLostArm(unsigned int theDamageFlags) {
  const ZombieLostArm &aLostArm = GetDefinition().mLostArm;
  for (const char *aTrackName : aLostArm.mHiddenTracks) {
    if (aLostArm.mHiddenByPrefix) {
      ReanimShowPrefix(aTrackName, RENDER_GROUP_HIDDEN);
    } else {
      ReanimShowTrack(aTrackName, RENDER_GROUP_HIDDEN);
    }
  }

  ZombieDrawPosition aDrawPos;
  ZombieRenderer::GetDrawPos(*this, aDrawPos);
  float aPosX = mPosX + aDrawPos.mImageOffsetX + 45.0f;
  float aPosY = mPosY + aDrawPos.mImageOffsetY + aDrawPos.mBodyY + 78.0f;
  if (IsWalkingBackwards()) {
    aPosX += 36.0f;
  }

  Reanimation *aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID);
  if (aBodyReanim) {
    GetTrackPosition(aLostArm.mPositionTrack, aPosX, aPosY);
    if (aLostArm.mStumpTrack) {
      aBodyReanim->SetImageOverride(aLostArm.mStumpTrack, *aLostArm.mStumpImage);
    }
    OnArmDamage(aBodyReanim);
  }

  if (!mInPool && !TestBit(theDamageFlags, DamageFlags::DAMAGE_DOESNT_LEAVE_BODY)) {
    ParticleEffect const aEffect = mZombiePhase == ZombiePhase::PHASE_ZOMBIE_MOWERED ? ParticleEffect::PARTICLE_MOWERED_ZOMBIE_ARM
                                                                                     : ParticleEffect::PARTICLE_ZOMBIE_ARM;
    TodParticleSystem *aParticle = mApp->AddTodParticle(aPosX, aPosY, mRenderOrder + 1, aEffect);
    OverrideParticleColor(aParticle);
    OverrideParticleScale(aParticle);

    if (aParticle) {
      OnArmDropped();
    }
    if (aParticle && aLostArm.mDroppedImage) {
      aParticle->OverrideImage(nullptr, *aLostArm.mDroppedImage);
    }
  }
}

bool Zombie::HasYuckyFaceImage() {
  if (mBoard->mDebug.mFutureMode) {
    return false;
  }

  return HasTrait(ZombieTraits::HAS_YUCKY_FACE);
}

void Zombie::ShowYuckyFace(bool theShow) {
  Reanimation *aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
  if (aBodyReanim == nullptr) {
    return;
  }

  if (HasYuckyFaceImage()) {
    if (theShow) {
      aBodyReanim->SetImageOverride("anim_head1", IMAGE_REANIM_ZOMBIE_HEAD_GROSSOUT);
      aBodyReanim->AssignRenderGroupToTrack("anim_head2", RENDER_GROUP_HIDDEN);
      aBodyReanim->AssignRenderGroupToTrack("anim_head_jaw", RENDER_GROUP_HIDDEN);
      aBodyReanim->AssignRenderGroupToTrack("anim_tongue", RENDER_GROUP_HIDDEN);
    } else if (mHasHead) {
      aBodyReanim->SetImageOverride("anim_head1", nullptr);
      aBodyReanim->AssignRenderGroupToTrack("anim_head2", RENDER_GROUP_NORMAL);
      aBodyReanim->AssignRenderGroupToTrack("anim_head_jaw", RENDER_GROUP_NORMAL);
      if (mVariant) {
        aBodyReanim->AssignRenderGroupToTrack("anim_tongue", RENDER_GROUP_NORMAL);
      }
    }
  }
}

void Zombie::UpdateYuckyFace() {
  mYuckyFaceCounter++;
  if (mYuckyFaceCounter > 20 && mYuckyFaceCounter < 170 && !HasYuckyFaceImage()) {
    StopEating();
    mYuckyFaceCounter = 170;
    int const aZombiesOnScreen = mBoard->CountZombiesOnScreen();
    if (mHasHead && (aZombiesOnScreen <= 5 || (aZombiesOnScreen <= 10 && Rand(2) == 0))) {
      mApp->PlayFoley(FoleyType::FOLEY_YUCK);
    }
  }

  if (mYuckyFaceCounter > 270) {
    ShowYuckyFace(false);
    mYuckyFace = false;
    mYuckyFaceCounter = 0;
    return;
  }

  if (mYuckyFaceCounter == 70) {
    StopEating();
    ShowYuckyFace(true);
    int const aZombiesOnScreen = mBoard->CountZombiesOnScreen();
    if (mHasHead && (aZombiesOnScreen <= 5 || (aZombiesOnScreen <= 10 && Rand(2) == 0))) {
      mApp->PlayFoley(FoleyType::FOLEY_YUCK);
    }
  }
  if (mYuckyFaceCounter == 170) {
    StartWalkAnim(20);

    bool const aIsPool = mRow >= 0 && mRow < MAX_GRID_SIZE_Y &&
                         mBoard->mGrid.mPlantRow[mRow] == PlantRowType::PLANTROW_POOL;
    const auto aCanGoToRow = [&](int theRow) {
      return mBoard->mGrid.RowCanHaveZombies(theRow) &&
             (mBoard->mGrid.mPlantRow[theRow] == PlantRowType::PLANTROW_POOL) == aIsPool;
    };
    bool const aCanGoUp = aCanGoToRow(mRow - 1);
    bool const aCanGoDown = aCanGoToRow(mRow + 1);

    if (aCanGoDown && !aCanGoUp) {
      SetRow(mRow + 1);
    } else if (!aCanGoDown && aCanGoUp) {
      SetRow(mRow - 1);
    } else if (aCanGoDown && aCanGoUp) {
      SetRow((Rand(2) == 0) ? (mRow + 1) : (mRow - 1));
    } else {
      TOD_ASSERT(false);
    }
  }
}

void Zombie::AnimateChewSound() {
  if (mZombiePhase == ZombiePhase::PHASE_SNORKEL_UP_TO_EAT) {
    return;
  }

  Plant *aPlant = FindPlantTarget(ZombieAttackType::ATTACKTYPE_CHEW);
  if (aPlant) {
    if (aPlant->Is<Plants::HypnoShroom>() && !aPlant->mIsAsleep) {
      mApp->PlayFoley(FoleyType::FOLEY_FLOOP);
      aPlant->Die();

      mStatus.StartMindControlled(*this);
      mApp->AddTodParticle(mPosX + 60.0f, mPosY + 40.0f, mRenderOrder + 1, ParticleEffect::PARTICLE_MIND_CONTROL);
      TrySpawnLevelAward();

      mVelX = 0.17f;
      mAnimTicksPerFrame = 18;
      UpdateAnimSpeed();
    } else if (aPlant->Is<Plants::Garlic>()) {
      if (!mYuckyFace) {
        mYuckyFace = true;
        mYuckyFaceCounter = 0;
        UpdateAnimSpeed();
        mApp->PlayFoley(FoleyType::FOLEY_CHOMP);
      }
    } else {
      if (aPlant->HasTrait(PlantTraits::TOUGH_DEFENSE)) {
        mApp->PlayFoley(FoleyType::FOLEY_CHOMP_SOFT);
      } else {
        mApp->PlayFoley(FoleyType::FOLEY_CHOMP);
      }
    }
  } else {
    if (mStatus.mMindControlled) {
      mApp->PlayFoley(FoleyType::FOLEY_CHOMP_SOFT);
    } else {
      mApp->PlayFoley(FoleyType::FOLEY_CHOMP);
    }
  }
}

void Zombie::AnimateChewEffect() {
  if (mZombiePhase == ZombiePhase::PHASE_SNORKEL_UP_TO_EAT) {
    return;
  }

  if (mApp->IsIZombieLevel()) {
    GridItem *aBrain = mBoard->mChallenge->mIZombie.GetBrainTarget(this);
    if (aBrain) {
      aBrain->mTransparentCounter = std::max(aBrain->mTransparentCounter, 25);
      return;
    }
  }

  Plant *aPlant = FindPlantTarget(ZombieAttackType::ATTACKTYPE_CHEW);
  if (aPlant) {
    if (aPlant->Is<Plants::Wallnut>() || aPlant->Is<Plants::TallNut>()) {
      int const aRenderOrder = Board::MakeRenderOrder(RenderLayer::RENDER_LAYER_PROJECTILE, mRow, 0);
      ZombieDrawPosition aDrawPos;
      ZombieRenderer::GetDrawPos(*this, aDrawPos);

      float aPosX = mPosX + 37.0f;
      float aPosY = mPosY + 40.0f + aDrawPos.mBodyY;
      if (!HasTrait(ZombieTraits::AQUATIC) && IsWalkingBackwards()) {
        aPosX += 47.0f;
      } else {
        auto [aOffsetX, aOffsetY] = GetDefinition().mChewParticleOffset;
        if (aOffsetX != 0.0f) {
          aPosX += aOffsetX;
        }
        if (aOffsetY != 0.0f) {
          aPosY += aOffsetY;
        }
      }

      mApp->AddTodParticle(aPosX, aPosY, aRenderOrder, ParticleEffect::PARTICLE_WALLNUT_EAT_SMALL);
    }

    aPlant->mEatenFlashCountdown = std::max(aPlant->mEatenFlashCountdown, 25);
  }
}

void Zombie::Animate() {
  mPrevFrame = mFrame;
  if (mZombiePhase == ZombiePhase::PHASE_JACK_IN_THE_BOX_POPPING ||
      mZombiePhase == ZombiePhase::PHASE_NEWSPAPER_MADDENING || mZombiePhase == ZombiePhase::PHASE_DIGGER_RISING ||
      mZombiePhase == ZombiePhase::PHASE_DIGGER_TUNNELING_PAUSE_WITHOUT_AXE ||
      mZombiePhase == ZombiePhase::PHASE_DIGGER_RISE_WITHOUT_AXE ||
      mZombiePhase == ZombiePhase::PHASE_DIGGER_STUNNED || mStatus.IsImmobilized()) {
    return;
  }

  mAnimCounter++;
  if (mYuckyFace) {
    UpdateYuckyFace();
  }

  if (mIsEating && mHasHead) {
    int aFrameLength = 6;
    if (mStatus.mChilledCounter > 0) {
      aFrameLength = 12;
    }
    if (mAnimCounter >= mAnimFrames * aFrameLength) {
      mAnimCounter = aFrameLength;
    }
    mFrame = mAnimCounter / aFrameLength;

    Reanimation const *aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
    if (aBodyReanim) {
      auto [aLeftHandTime, aRightHandTime] = GetDefinition().mChewEvents;

      if (aBodyReanim->ShouldTriggerTimedEvent(aLeftHandTime) ||
          aBodyReanim->ShouldTriggerTimedEvent(aRightHandTime)) {
        AnimateChewSound();
        AnimateChewEffect();
      }
    } else {
      if (mAnimCounter == 4 * aFrameLength) {
        AnimateChewSound();
      }
      if (mAnimCounter == 7 * aFrameLength && !mStatus.mMindControlled) {
        AnimateChewEffect();
      }
    }
  } else {
    if (mAnimCounter >= mAnimFrames * mAnimTicksPerFrame) {
      mAnimCounter = 0;
    }
    mFrame = mAnimCounter / mAnimTicksPerFrame;
  }
}

void Zombie::UpdateReanim() {
  Reanimation *aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID);
  if (aBodyReanim == nullptr || aBodyReanim->mDead) {
    return;
  }

  UpdateBodyReanim(aBodyReanim);

  ZombieDrawPosition aDrawPos;
  ZombieRenderer::GetDrawPos(*this, aDrawPos);
  float anOffsetX = aDrawPos.mImageOffsetX + 15.0f;
  float anOffsetY = aDrawPos.mImageOffsetY + aDrawPos.mBodyY - 28.0f + 20.0f;
  if (IsVehicle() &&
      mZombiePhase != ZombiePhase::PHASE_ZOMBIE_BURNED) {
    if (mZombiePhase == ZombiePhase::PHASE_ZOMBIE_DYING) {
      float const aShakeRange =
          TodAnimateCurveFloatTime(0.7f, 1.0f, aBodyReanim->mAnimTime, 0.0f, 1.0f, TodCurves::CURVE_EASE_OUT);
      anOffsetX += RandRangeFloat(-aShakeRange, aShakeRange);
      anOffsetY += RandRangeFloat(-aShakeRange, aShakeRange);
    } else if (mBodyHealth < 200) {
      anOffsetX += RandRangeFloat(-1.0f, 1.0f);
      anOffsetY += RandRangeFloat(-1.0f, 1.0f);
    }
  }
  float const aMiniatureOffsetY = GetDefinition().mMiniatureReanimOffsetY;
  if (aMiniatureOffsetY != 0.0f && mScaleZombie < 1.0f) {
    anOffsetY += aMiniatureOffsetY - mScaleZombie * aMiniatureOffsetY;
  }

  bool anOpposite = false;
  if (IsWalkingBackwards()) {
    anOpposite = true;
  }
  if (Is<Zombies::DanceGroup>()) {
    anOpposite = false;

    if ((mZombiePhase == ZombiePhase::PHASE_DANCER_DANCING_IN ||
         mZombiePhase == ZombiePhase::PHASE_DANCER_RAISE_RIGHT_1 ||
         mZombiePhase == ZombiePhase::PHASE_DANCER_RAISE_RIGHT_2) &&
        (!mIsEating)) {
      anOpposite = true;
    }

    if (mStatus.mMindControlled) {
      anOpposite = !anOpposite;
    }
  }
  if (anOpposite) {
    anOffsetX += 90.0f * mScaleZombie;
  }

  aBodyReanim->mOverlayMatrix[0][1] = 0.0f;
  aBodyReanim->mOverlayMatrix[0][2] = 0.0f;
  aBodyReanim->mOverlayMatrix[1][1] = 0.0f;
  aBodyReanim->mOverlayMatrix[1][2] = 0.0f;
  aBodyReanim->OverrideScale(mScaleZombie, mScaleZombie);
  aBodyReanim->SetPosition(anOffsetX + 30.0f - mScaleZombie * 30.0f, anOffsetY + 120.0f - mScaleZombie * 120.0f);
  if (anOpposite) {
    aBodyReanim->mOverlayMatrix[0][0] = -mScaleZombie;
  }

  Reanimation *aMoweredReanim = mApp->ReanimationTryToGet(mRenderer.mMoweredReanimID);
  if (aMoweredReanim) {
    aMoweredReanim->Update();

    glm::mat3 aOverlayMatrix;
    aMoweredReanim->GetAttachmentOverlayMatrix(0, aOverlayMatrix);
    aOverlayMatrix[0][0] *= aBodyReanim->mOverlayMatrix[0][0];
    aOverlayMatrix[0][1] *= aBodyReanim->mOverlayMatrix[0][0];
    aOverlayMatrix[1][0] *= aBodyReanim->mOverlayMatrix[1][1];
    aOverlayMatrix[1][1] *= aBodyReanim->mOverlayMatrix[1][1];
    aOverlayMatrix[2][0] *= aBodyReanim->mOverlayMatrix[0][0];
    aOverlayMatrix[2][1] *= aBodyReanim->mOverlayMatrix[1][1];
    aOverlayMatrix[2][0] += aBodyReanim->mOverlayMatrix[1][1];
    aOverlayMatrix[2][1] += aBodyReanim->mOverlayMatrix[2][1];
    aBodyReanim->mOverlayMatrix = aOverlayMatrix;
  }

  aBodyReanim->Update();
  aBodyReanim->PropogateColorToAttachments();
}

void Zombie::SetAnimRate(float theAnimRate) {
  mOriginalAnimRate = theAnimRate;
  ApplyAnimRate(theAnimRate);
}

void Zombie::ApplyAnimRate(float theAnimRate) {
  Reanimation *aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID);
  if (aBodyReanim) {
    aBodyReanim->mAnimRate = mStatus.IsMovingAtChilledSpeed(*this) ? theAnimRate * 0.5f : theAnimRate;
  }
}

void Zombie::UpdateAnimSpeed() {
  if (!IsOnBoard()) {
    return;
  }

  Reanimation const *aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID);
  if (aBodyReanim == nullptr) {
    return;
  }

  if (mStatus.IsImmobilized() || (mYuckyFace && mYuckyFaceCounter < 170)) {
    ApplyAnimRate(0.0f);
    return;
  }

  if (mZombiePhase == ZombiePhase::PHASE_SNORKEL_UP_TO_EAT ||
      mZombiePhase == ZombiePhase::PHASE_SNORKEL_DOWN_FROM_EAT || IsDeadOrDying()) {
    ApplyAnimRate(mOriginalAnimRate);
    return;
  }

  if (mIsEating) {
    ApplyAnimRate(GetDefinition().mEatAnimRate);
  } else {
    if (ZombieNotWalking() || IsBobsledTeamWithSled() || HasTrait(ZombieTraits::FIXED_MOVE_ANIM_RATE) ||
        mZombiePhase == ZombiePhase::PHASE_DOLPHIN_RIDING ||
        mZombiePhase == ZombiePhase::PHASE_SNORKEL_WALKING_IN_POOL) {
      ApplyAnimRate(mOriginalAnimRate);
    } else if (aBodyReanim->TrackExists("_ground")) {
      ReanimatorTrack const *aTrack = &aBodyReanim->mDefinition->mTracks[aBodyReanim->FindTrackIndex("_ground")];
      if (aBodyReanim->mFrameStart < 0 || aBodyReanim->mFrameCount <= 0 ||
          aBodyReanim->mFrameStart + aBodyReanim->mFrameCount > aTrack->mTransformCount) {
        return;
      }
      float const aDistance = aTrack->mTransforms[aBodyReanim->mFrameStart + aBodyReanim->mFrameCount - 1].mTransX -
                              aTrack->mTransforms[aBodyReanim->mFrameStart].mTransX;
      if (aDistance >= 1e-6f) {
        float const aOneOverSpeed = aBodyReanim->mFrameCount / aDistance;
        float const aAnimRate = mVelX * aOneOverSpeed * 47.0f / mScaleZombie;
        ApplyAnimRate(aAnimRate);
      }
    }
  }
}

void Zombie::StartWalkAnim(int theBlendTime) {
  Reanimation const *aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID);
  if (aBodyReanim == nullptr) {
    return;
  }

  PickRandomSpeed();
  if (mZombiePhase == ZombiePhase::PHASE_LADDER_CARRYING) {
    PlayZombieReanim("anim_ladderwalk", ReanimLoopType::REANIM_LOOP, theBlendTime, 0.0f);
  } else if (mZombiePhase == ZombiePhase::PHASE_NEWSPAPER_MAD) {
    PlayZombieReanim("anim_walk_nopaper", ReanimLoopType::REANIM_LOOP, theBlendTime, 0.0f);
  } else if (mInPool && mZombieHeight != ZombieHeight::HEIGHT_IN_TO_POOL &&
             mZombieHeight != ZombieHeight::HEIGHT_OUT_OF_POOL && aBodyReanim->TrackExists("anim_swim")) {
    PlayZombieReanim("anim_swim", ReanimLoopType::REANIM_LOOP, theBlendTime, 0.0f);
  } else if (HasTrait(ZombieTraits::CAN_DANCE_IN_DANCE_MODE) &&
             mBoard->mDebug.mDanceMode) {
    PlayZombieReanim("anim_dance", ReanimLoopType::REANIM_LOOP, theBlendTime, 0.0f);
  } else {
    int aWalkAnimVariant = Rand(2);
    if (HasTrait(ZombieTraits::USES_FIRST_WALK_ANIMATION)) {
      aWalkAnimVariant = 0;
    }

    if (aWalkAnimVariant == 0 && aBodyReanim->TrackExists("anim_walk2")) {
      PlayZombieReanim("anim_walk2", ReanimLoopType::REANIM_LOOP, theBlendTime, 0.0f);
    } else if (aBodyReanim->TrackExists("anim_walk")) {
      PlayZombieReanim("anim_walk", ReanimLoopType::REANIM_LOOP, theBlendTime, 0.0f);
    }
  }
}

TodParticleSystem *Zombie::AddAttachedParticle(int thePosX, int thePosY, ParticleEffect theEffect) {
  if (mDead) {
    return nullptr;
  }

  if (IsFullOfAttachments(mAttachmentID)) {
    return nullptr;
  }

  TodParticleSystem *aParticle = mApp->AddTodParticle(mX + thePosX, mY + thePosY, 0, theEffect);
  if (aParticle) {
    AttachParticle(mAttachmentID, aParticle, thePosX, thePosY);
  }

  return aParticle;
}

Reanimation *Zombie::AddAttachedReanim(int thePosX, int thePosY, ReanimationType theReanimType) {
  if (mDead) {
    return nullptr;
  }

  Reanimation *aReanim = mApp->AddReanimation(mX + thePosX, mY + thePosY, 0, theReanimType);
  if (aReanim) {
    AttachReanim(mAttachmentID, aReanim, thePosX, thePosY);
  }

  return aReanim;
}

void Zombie::ReanimShowPrefix(const char *theTrackPrefix, int theRenderGroup) {
  Reanimation *aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID);
  if (aBodyReanim) {
    aBodyReanim->AssignRenderGroupToPrefix(theTrackPrefix, theRenderGroup);
  }
}

void Zombie::ReanimShowTrack(const char *theTrackName, int theRenderGroup) {
  Reanimation *aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID);
  if (aBodyReanim) {
    aBodyReanim->AssignRenderGroupToTrack(theTrackName, theRenderGroup);
  }
}

void Zombie::DoDaisies() {
  if (mBoard == nullptr || IsWalkingBackwards()) {
    return;
  }

  if (mRow >= 0 && mRow < MAX_GRID_SIZE_Y &&
      mBoard->mGrid.mPlantRow[mRow] == PlantRowType::PLANTROW_POOL) {
    return;
  }

  if (HasTrait(ZombieTraits::NO_DAISIES)) {
    return;
  }

  if (mBoard->mScenery.StageHasRoof()) {
    return;
  }

  auto [aOffsetX, aOffsetY] = GetDefinition().mDaisiesOffset;
  if (mBoard->mScenery.StageHasGraveStones()) {
    aOffsetY += 15.0f;
  }

  int const aRenderPosition = Board::MakeRenderOrder(RenderLayer::RENDER_LAYER_GRAVE_STONE, mRow, 5);
  mApp->AddTodParticle(mX + aOffsetX, mY + aOffsetY, aRenderPosition, ParticleEffect::PARTICLE_ZOMBIE_DAISIES);
}

void Zombie::GetTrackPosition(const char *theTrackName, float &thePosX, float &thePosY) {
  Reanimation *aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID);
  if (aBodyReanim == nullptr) {
    thePosX = mPosX;
    thePosY = mPosY;
    return;
  }

  int const aTrackIndex = aBodyReanim->FindTrackIndex(theTrackName);
  glm::mat3 aMatrix;
  aBodyReanim->GetTrackMatrix(aTrackIndex, aMatrix);
  thePosX = aMatrix[2][0] + mPosX;
  thePosY = aMatrix[2][1] + mPosY;
}

void Zombie::PreloadZombieResources(ZombieType theZombieType) {
  ReanimatorEnsureDefinitionLoaded(theZombieType->mReanimationType, true);

  for (auto const aReanim : theZombieType->mExtraReanims) {
    if (aReanim == ReanimationType::REANIM_NONE) {
      break;
    }
    ReanimatorEnsureDefinitionLoaded(aReanim, true);
  }

  if (theZombieType == ZombieType::Of<Zombies::Boss>()) {
    for (auto const aBossZombie : Zombies::BOSS_ZOMBIE_LIST) {
      ReanimatorEnsureDefinitionLoaded(aBossZombie->mReanimationType, true);
    }
  }

  ReanimatorEnsureDefinitionLoaded(ReanimationType::REANIM_PUFF, true);
  ReanimatorEnsureDefinitionLoaded(ReanimationType::REANIM_ZOMBIE_CHARRED, true);
  ReanimatorEnsureDefinitionLoaded(ReanimationType::REANIM_LAWN_MOWERED_ZOMBIE, true);
}

void Zombie::EnableMustache(bool theEnableMustache) {
  if (mFromWave == Zombie::ZOMBIE_WAVE_UI) {
    return;
  }

  if (!mHasHead || IsZombotany()) {
    return;
  }

  Reanimation *aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID);
  if (aBodyReanim == nullptr || !aBodyReanim->TrackExists("Zombie_mustache")) {
    return;
  }

  if (theEnableMustache) {
    aBodyReanim->AssignRenderGroupToPrefix("Zombie_mustache", RENDER_GROUP_NORMAL);

    switch (RandRangeInt(1, 3)) {
    case 1:
      aBodyReanim->SetImageOverride("Zombie_mustache", nullptr);
      break;
    case 2:
      aBodyReanim->SetImageOverride("Zombie_mustache", IMAGE_REANIM_ZOMBIE_MUSTACHE2);
      break;
    case 3:
      aBodyReanim->SetImageOverride("Zombie_mustache", IMAGE_REANIM_ZOMBIE_MUSTACHE3);
      break;
    }
  } else {
    aBodyReanim->AssignRenderGroupToPrefix("Zombie_mustache", RENDER_GROUP_HIDDEN);
  }
}

void Zombie::EnableFuture(bool theEnableFuture) {
  if (mFromWave == Zombie::ZOMBIE_WAVE_UI || IsZombotany()) {
    return;
  }

  Reanimation *aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID);
  if (aBodyReanim == nullptr || aBodyReanim->mReanimationType != ReanimationType::REANIM_ZOMBIE) {
    return;
  }

  if (theEnableFuture) {
    Image *aImage = nullptr;
    switch (static_cast<unsigned int>(mBoard->ZombieGetID(this)) % 4) {
    case 0:
      aImage = IMAGE_REANIM_ZOMBIE_HEAD_SUNGLASSES1;
      break;
    case 1:
      aImage = IMAGE_REANIM_ZOMBIE_HEAD_SUNGLASSES2;
      break;
    case 2:
      aImage = IMAGE_REANIM_ZOMBIE_HEAD_SUNGLASSES3;
      break;
    case 3:
      aImage = IMAGE_REANIM_ZOMBIE_HEAD_SUNGLASSES4;
      break;
    default:
      TOD_ASSERT(false);
      break;
    }
    aBodyReanim->SetImageOverride("anim_head1", aImage);
  } else {
    aBodyReanim->SetImageOverride("anim_head1", nullptr);
  }
}

void Zombie::EnableDance(bool /*theEnableDance*/) {
  if (!IsOnBoard()) {
    return;
  }

  if (ZombieNotWalking() || IsDeadOrDying()) {
    return;
  }

  if (HasTrait(ZombieTraits::CAN_DANCE_IN_DANCE_MODE)) {
    StartWalkAnim(0);
  }
}

void Zombie::SetupWaterTrack(const char *theTrackName) {
  Reanimation *aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
  ReanimatorTrackInstance *aTrackInstance = aBodyReanim->GetTrackInstanceByName(theTrackName);
  aTrackInstance->mIgnoreExtraAdditiveColor = true;
  aTrackInstance->mIgnoreColorOverride = true;
  aTrackInstance->mIgnoreClipRect = true;
}
