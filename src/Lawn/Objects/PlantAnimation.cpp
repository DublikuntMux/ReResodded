#include <array>
#include <format>

#include "Common/ConstEnums.hpp"
#include "Gameplay/Board.hpp"
#include "Gameplay/Challenge.hpp"
#include "Gameplay/CursorObject.hpp"
#include "Gameplay/Cutscene.hpp"
#include "Gameplay/ZenGarden.hpp"
#include "Graphics/ReanimationLawn.hpp"
#include "LawnApp.hpp"
#include "Objects/GridItem.hpp"
#include "Objects/Plant.hpp"
#include "Objects/PlantDefinition.hpp"
#include "Objects/PlantType.hpp"
#include "Objects/Plants/AllPlants.hpp"
#include "Objects/Projectile.hpp"
#include "Objects/Zombie.hpp"
#include "Save/PlayerInfo.hpp"
#include "SexyAppFramework/Color.hpp"
#include "SexyAppFramework/Common.hpp"
#include "System/Achievements.hpp"
#include "TodLib/Attachment.hpp"
#include "TodLib/EffectSystem.hpp"
#include "TodLib/Reanimator.hpp"
#include "TodLib/TodCommon.hpp"
#include "TodLib/TodDebug.hpp"
#include "TodLib/TodParticle.hpp"

using namespace Sexy;

TodParticleSystem *Plant::AddAttachedParticle(int thePosX, int thePosY, int theRenderPosition, ParticleEffect theEffect) {
  TodParticleSystem *aParticle = mApp->ParticleTryToGet(mParticleID);
  if (aParticle) {
    aParticle->ParticleSystemDie();
  }

  TodParticleSystem *aNewParticle = mApp->AddTodParticle(thePosX, thePosY, theRenderPosition, theEffect);
  if (aNewParticle) {
    mParticleID = mApp->ParticleGetID(aNewParticle);
  }

  return aNewParticle;
}

void Plant::PlayBodyReanim(const char *theTrackName, ReanimLoopType theLoopType, int theBlendTime, float theAnimRate) {
  Reanimation *aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID);
  if (aBodyReanim == nullptr) {
    return;
  }

  if (theBlendTime > 0) {
    aBodyReanim->StartBlend(theBlendTime);
  }
  if (theAnimRate > 0.0f) {
    aBodyReanim->mAnimRate = theAnimRate;
  }

  aBodyReanim->mLoopType = theLoopType;
  aBodyReanim->mLoopCount = 0;
  aBodyReanim->SetFramesForLayer(theTrackName);
}

void Plant::UpdateReanimColor() {
  if (!IsOnBoard()) {
    return;
  }

  Reanimation *aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID);
  if (aBodyReanim == nullptr) {
    return;
  }

  SeedType const aSeedType = mBoard->mTools.GetSeedTypeInCursor();
  Color aColorOverride;

  bool aIsOnGlove = false;
  if (mBoard->mTools.mCursorObject->mCursorType == CursorType::CURSOR_TYPE_PLANT_FROM_GLOVE) {
    Plant const *aPlant = mBoard->mPlants.TryGet(static_cast<PlantID>(static_cast<unsigned int>(mBoard->mTools.mCursorObject->mGlovePlantID)));
    if (aPlant && aPlant->mPlantCol == mPlantCol && aPlant->mRow == mRow) {
      aIsOnGlove = true;
    }
  }

  if (aIsOnGlove) {
    aColorOverride = Color(128, 128, 128);
  } else if ((IsPartOfUpgradableTo(aSeedType) && mBoard->mGrid.CanPlantAt(mPlantCol, mRow, aSeedType) == PlantingReason::PLANTING_OK) ||
             (aSeedType == SeedType::Of<Plants::CobCannon>() && Is<Plants::KernelPult>() &&
              mBoard->mGrid.CanPlantAt(mPlantCol - 1, mRow, aSeedType) == PlantingReason::PLANTING_OK)) {
    aColorOverride = GetFlashingColor(mBoard->mMainCounter, 90);
  } else {
    aColorOverride = GetBodyColor();
  }

  aBodyReanim->mColorOverride = aColorOverride;

  if (mHighlighted) {
    aBodyReanim->mExtraAdditiveColor = Color(255, 255, 255, 196);
    aBodyReanim->mEnableExtraAdditiveDraw = true;
    if (mImitaterType == SeedType::Of<Plants::Imitater>()) {
      aBodyReanim->mExtraAdditiveColor = Color(255, 255, 255, 92);
    }
  } else if (mBeghouledFlashCountdown > 0) {
    int const anAlpha = TodAnimateCurve(50, 0, mBeghouledFlashCountdown % 50, 0, 128, TodCurves::CURVE_BOUNCE);
    aBodyReanim->mExtraAdditiveColor = Color(255, 255, 255, anAlpha);
    aBodyReanim->mEnableExtraAdditiveDraw = true;
  } else if (mEatenFlashCountdown > 0) {
    int const aGrayness = ClampInt(mEatenFlashCountdown * 3, 0, mImitaterType == SeedType::Of<Plants::Imitater>() ? 128 : 255);
    aBodyReanim->mExtraAdditiveColor = Color(aGrayness, aGrayness, aGrayness);
    aBodyReanim->mEnableExtraAdditiveDraw = true;
  } else {
    aBodyReanim->mEnableExtraAdditiveDraw = false;
  }

  if (mBeghouledFlashCountdown > 0) {
    int const anAlpha = TodAnimateCurve(50, 0, mBeghouledFlashCountdown % 50, 0, 128, TodCurves::CURVE_BOUNCE);
    aBodyReanim->mExtraOverlayColor = Color(255, 255, 255, anAlpha);
    aBodyReanim->mEnableExtraOverlayDraw = true;
  } else {
    aBodyReanim->mEnableExtraOverlayDraw = false;
  }

  aBodyReanim->PropogateColorToAttachments();
}

void Plant::UpdateReanim() {
  Reanimation *aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID);
  if (aBodyReanim == nullptr) {
    return;
  }

  UpdateReanimColor();

  float aOffsetX = mShakeOffsetX;
  float aOffsetY = PlantDrawHeightOffset(mBoard, this, GetType(), mPlantCol, mRow) + mShakeOffsetY;
  float aScaleX = 1.0f;
  float aScaleY = 1.0f;
  if ((mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_BIG_TIME) &&
      HasTrait(PlantTraits::BIG_TIME_GROWTH)) {
    aScaleX = 1.5f;
    aScaleY = 1.5f;
    aOffsetX -= 20.0f;
    aOffsetY -= 40.0f;
  }
  const auto &aTransform = GetDefinition().mBodyTransform;
  if (aTransform.mScale != 1.0f) {
    aScaleX = aTransform.mScale;
    aScaleY = aTransform.mScale;
    aOffsetX += aTransform.mX;
    aOffsetY += aTransform.mY;
  }
  if (mState == PlantState::STATE_GRAVEBUSTER_EATING) {
    aOffsetY += TodAnimateCurveFloat(400, 0, mStateCountdown, 0.0f, 30.0f, TodCurves::CURVE_LINEAR);
  }
  if (mWakeUpCounter > 0) {
    float const aScaleFactor = TodAnimateCurveFloat(70, 0, mWakeUpCounter, 1.0f, 0.8f, TodCurves::CURVE_EASE_SIN_WAVE);
    aScaleY *= aScaleFactor;
    aOffsetY += 80.0f - 80.0f * aScaleFactor;
  }

  aBodyReanim->Update();

  if (HasTrait(PlantTraits::FACES_LEFT)) {
    aOffsetX += 80.0f * aScaleX;
    aScaleX *= -1.0f;
  }

  if (mPottedPlantIndex >= 0 && mPottedPlantIndex < MAX_POTTED_PLANTS) {
    PottedPlant *aPottedPlant = &mApp->mPlayerInfo->mPottedPlant[mPottedPlantIndex];

    if (aPottedPlant->mFacing == PottedPlant::FacingDirection::FACING_LEFT) {
      aOffsetX += 80.0f * aScaleX;
      aScaleX *= -1.0f;
    }

    float aOffsetXStart = 0.0f;
    float aOffsetXEnd = 0.0f;
    float aOffsetYStart = 0.0f;
    float aOffsetYEnd = 0.0f;
    float aScaleStart = 0.0f;
    float aScaleEnd = 0.0f;
    if (aPottedPlant->mPlantAge == PottedPlantAge::PLANTAGE_SMALL) {
      aOffsetXStart = 20.0f;
      aOffsetXEnd = 20.0f;
      aOffsetYStart = 40.0f;
      aOffsetYEnd = 40.0f;
      aScaleStart = 0.5f;
      aScaleEnd = 0.5f;
    } else if (aPottedPlant->mPlantAge == PottedPlantAge::PLANTAGE_MEDIUM) {
      aOffsetXStart = 20.0f;
      aOffsetXEnd = 10.0f;
      aOffsetYStart = 40.0f;
      aOffsetYEnd = 20.0f;
      aScaleStart = 0.5f;
      aScaleEnd = 0.75f;
    } else {
      aOffsetXStart = 10.0f;
      aOffsetXEnd = 0.0f;
      aOffsetYStart = 20.0f;
      aOffsetYEnd = 0.0f;
      aScaleStart = 0.75f;
      aScaleEnd = 1.0f;
    }

    float const aAnimatedOffsetX =
        TodAnimateCurveFloat(100, 0, mStateCountdown, aOffsetXStart, aOffsetXEnd, TodCurves::CURVE_LINEAR);
    float const aAnimatedOffsetY =
        TodAnimateCurveFloat(100, 0, mStateCountdown, aOffsetYStart, aOffsetYEnd, TodCurves::CURVE_LINEAR);
    float const aAnimatedScale =
        TodAnimateCurveFloat(100, 0, mStateCountdown, aScaleStart, aScaleEnd, TodCurves::CURVE_LINEAR);

    aOffsetX += aAnimatedOffsetX * aScaleX;
    aOffsetY += aAnimatedOffsetY * aScaleY;
    aScaleX *= aAnimatedScale;
    aScaleY *= aAnimatedScale;
    aOffsetX += ZenGarden::ZenPlantOffsetX(aPottedPlant);
    aOffsetY += ZenGarden::PlantPottedDrawHeightOffset(GetType(), aScaleY);
  }

  aBodyReanim->SetPosition(aOffsetX, aOffsetY);
  aBodyReanim->OverrideScale(aScaleX, aScaleY);
}

Plant::BlinkAnim Plant::PickBlinkAnim(Reanimation *theReanimBody) {
  return {"anim_blink", nullptr, theReanimBody};
}

bool Plant::CanBlink() {
  return true;
}

Color Plant::GetBodyColor() const {
  return {255, 255, 255};
}

void Plant::AnimateDamage() {
}

// Creates a looping head in sync with the body and attaches it to the given body track.
ReanimationID Plant::AddHeadReanim(Reanimation *theBodyReanim, const char *theHeadTrack, const char *theAttachTrack) {
  Reanimation *aHeadReanim = mApp->AddReanimation(0.0f, 0.0f, mRenderOrder + 2, GetDefinition().mReanimationType);
  aHeadReanim->mLoopType = ReanimLoopType::REANIM_LOOP;
  aHeadReanim->mAnimRate = theBodyReanim->mAnimRate;
  aHeadReanim->SetFramesForLayer(theHeadTrack);
  if (theAttachTrack != nullptr) {
    aHeadReanim->AttachToAnotherReanimation(theBodyReanim, theAttachTrack);
  }
  return mApp->ReanimationGetID(aHeadReanim);
}

Reanimation *Plant::AttachBlinkAnim(Reanimation *theReanimBody) {
  BlinkAnim const aBlink = PickBlinkAnim(theReanimBody);
  if (aBlink.mReanimToAttach == nullptr) {
    TodTrace("[LawnProject] - Missing head anim");
    return nullptr;
  }

  if (!theReanimBody->TrackExists(aBlink.mTrackToPlay)) {
    return nullptr;
  }

  Reanimation *aBlinkReanim = mApp->mEffectSystem->mReanimationHolder->AllocReanimation(
      0.0f, 0.0f, 0, GetDefinition().mReanimationType);
  aBlinkReanim->SetFramesForLayer(aBlink.mTrackToPlay);
  aBlinkReanim->mLoopType = ReanimLoopType::REANIM_PLAY_ONCE_FULL_LAST_FRAME_AND_HOLD;
  aBlinkReanim->mAnimRate = 15.0f;
  aBlinkReanim->mColorOverride = theReanimBody->mColorOverride;

  if (aBlink.mTrackToAttach && aBlink.mReanimToAttach->TrackExists(aBlink.mTrackToAttach)) {
    aBlinkReanim->AttachToAnotherReanimation(aBlink.mReanimToAttach, aBlink.mTrackToAttach);
  } else if (aBlink.mReanimToAttach->TrackExists("anim_face")) {
    aBlinkReanim->AttachToAnotherReanimation(aBlink.mReanimToAttach, "anim_face");
  } else if (aBlink.mReanimToAttach->TrackExists("anim_idle")) {
    aBlinkReanim->AttachToAnotherReanimation(aBlink.mReanimToAttach, "anim_idle");
  } else {
    TodTrace("[LawnProject] - Missing anim_idle for blink");
  }

  aBlinkReanim->mFilterEffect = theReanimBody->mFilterEffect;
  return aBlinkReanim;
}

void Plant::DoBlink() {
  mBlinkCountdown = 400 + Rand(400);

  if (NotOnGround() || mShootingCounter != 0) {
    return;
  }

  if (!CanBlink()) {
    return;
  }

  if (mState == PlantState::STATE_CACTUS_RISING || mState == PlantState::STATE_CACTUS_HIGH ||
      mState == PlantState::STATE_CACTUS_LOWERING || mState == PlantState::STATE_MAGNETSHROOM_SUCKING ||
      mState == PlantState::STATE_MAGNETSHROOM_CHARGING) {
    return;
  }

  EndBlink();
  Reanimation *aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID);
  if (aBodyReanim == nullptr) {
    return;
  }

  const auto &aBlinkBlock = GetDefinition().mBlinkBlock;
  if (aBlinkBlock && aBodyReanim->GetImageOverride(aBlinkBlock->mTrack) == *aBlinkBlock->mImage) {
    return;
  }

  if (HasTrait(PlantTraits::SLOW_BLINK)) {
    mBlinkCountdown = 1000 + Rand(1000);
  }

  Reanimation *aBlinkReanim = AttachBlinkAnim(aBodyReanim);
  if (aBlinkReanim) {
    mBlinkReanimID = mApp->ReanimationGetID(aBlinkReanim);
  }
  aBodyReanim->AssignRenderGroupToPrefix("anim_eye", RENDER_GROUP_HIDDEN);
}

void Plant::EndBlink() {
  if (mBlinkReanimID != ReanimationID::REANIMATIONID_NULL) {
    mApp->RemoveReanimation(mBlinkReanimID);
    mBlinkReanimID = ReanimationID::REANIMATIONID_NULL;

    Reanimation *aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID);
    if (aBodyReanim) {
      aBodyReanim->AssignRenderGroupToPrefix("anim_eye", RENDER_GROUP_NORMAL);
    }
  }
}

void Plant::UpdateBlink() {
  if (mBlinkReanimID != ReanimationID::REANIMATIONID_NULL) {
    Reanimation const *aBlinkReanim = mApp->ReanimationTryToGet(mBlinkReanimID);
    if (aBlinkReanim == nullptr || aBlinkReanim->mLoopCount > 0) {
      EndBlink();
    }
  }

  if (mIsAsleep) {
    return;
  }

  if (mBlinkCountdown > 0) {
    mBlinkCountdown--;
    if (mBlinkCountdown == 0) {
      DoBlink();
    }
  }
}

void Plant::Animate() {
  if (HasTrait(PlantTraits::SHAKES_BEFORE_SPECIAL) &&
      mApp->mGameMode != GameMode::GAMEMODE_CHALLENGE_ZEN_GARDEN) {
    mShakeOffsetX = RandRangeFloat(-1.0f, 1.0f);
    mShakeOffsetY = RandRangeFloat(-1.0f, 1.0f);
  }

  if (mRecentlyEatenCountdown > 0) {
    mRecentlyEatenCountdown--;
  }
  if (mEatenFlashCountdown > 0) {
    mEatenFlashCountdown--;
  }
  if (mBeghouledFlashCountdown > 0) {
    mBeghouledFlashCountdown--;
  }

  if (mSquished) {
    mFrame = 0;
    return;
  }

  AnimateDamage();

  UpdateBlink();

  if (mAnimPing) {
    if (mAnimCounter < mFrameLength * mNumFrames - 1) {
      mAnimCounter++;
    } else {
      mAnimPing = false;
      mAnimCounter -= mFrameLength;
    }
  } else if (mAnimCounter > 0) {
    mAnimCounter--;
  } else {
    mAnimPing = true;
    mAnimCounter += mFrameLength;
  }
  mFrame = mAnimCounter / mFrameLength;
}

void Plant::PlayIdleAnim(float theRate) {
  Reanimation *aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID);
  if (aBodyReanim) {
    PlayBodyReanim("anim_idle", ReanimLoopType::REANIM_LOOP, 20, theRate);
    if (mApp->IsIZombieLevel()) {
      aBodyReanim->mAnimRate = 0.0f;
    }
  }
}
