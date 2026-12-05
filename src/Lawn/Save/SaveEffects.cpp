// What animations, particles, trails and attachments store in a saved game.
#include <array>
#include <cstddef>
#include <format>
#include <memory>
#include <stdexcept>
#include <string_view>
#include <vector>

#include <glm/mat3x3.hpp>
#include <glm/vec2.hpp>

#include "Common/ConstEnums.hpp"
#include "Common/Resources.hpp"
#include "LawnApp.hpp"
#include "Save/SaveContext.hpp"
#include "SexyAppFramework/Color.hpp"
#include "TodLib/Attachment.hpp"
#include "TodLib/EffectSystem.hpp"
#include "TodLib/Reanimator.hpp"
#include "TodLib/TodParticle.hpp"
#include "TodLib/Trail.hpp"

using namespace Sexy;

void SaveContext::SyncValue(Color &theColor) {
  Sync("red", theColor.mRed);
  Sync("green", theColor.mGreen);
  Sync("blue", theColor.mBlue);
  Sync("alpha", theColor.mAlpha);
}

void SaveContext::SyncValue(glm::vec2 &theVector) {
  Sync("x", theVector.x);
  Sync("y", theVector.y);
}

void SaveContext::SyncValue(glm::mat3 &theMatrix) {
  // Saves store rows, while GLM indexes columns first.
  std::array<std::array<float, 3>, 3> aRows{};
  if (!mReading) {
    for (glm::length_t aRow = 0; aRow < theMatrix.length(); ++aRow) {
      aRows[aRow] = {theMatrix[0][aRow], theMatrix[1][aRow], theMatrix[2][aRow]};
    }
  }
  SyncArray(aRows);
  if (mReading) {
    theMatrix = glm::mat3({aRows[0][0], aRows[1][0], aRows[2][0]},
                          {aRows[0][1], aRows[1][1], aRows[2][1]},
                          {aRows[0][2], aRows[1][2], aRows[2][2]});
  }
}

namespace {
// Definitions are shared tables; objects refer to them by index, -1 for none.
template <typename T>
int IndexOf(const T *theDefinition, const std::vector<T> &theTable) {
  for (std::size_t i = 0; i < theTable.size(); i++) {
    if (theDefinition == &theTable[i]) {
      return static_cast<int>(i);
    }
  }
  return -1;
}

template <typename T>
void SyncDefinition(SaveContext &theContext, std::string_view theName, T *&theDefinition, std::vector<T> &theTable) {
  int anIndex = theContext.IsReading() ? -1 : IndexOf(theDefinition, theTable);
  theContext.Sync(theName, anIndex);
  if (!theContext.IsReading()) {
    return;
  }
  if (anIndex < -1 || anIndex >= static_cast<int>(theTable.size())) {
    throw std::runtime_error(std::format("Invalid definition: {}", anIndex));
  }
  theDefinition = anIndex == -1 ? nullptr : &theTable[anIndex];
}

void SyncImage(SaveContext &theContext, std::string_view theName, Image *&theImage) {
  ResourceId aResourceID = theContext.IsReading() || theImage == nullptr ? ResourceId::RESOURCE_ID_MAX : GetIdByImage(theImage);
  theContext.Sync(theName, aResourceID);
  if (!theContext.IsReading()) {
    return;
  }
  theImage = nullptr;
  if (static_cast<int>(aResourceID) >= 0 && aResourceID < ResourceId::RESOURCE_ID_MAX) {
    // The image may not be loaded in this session yet.
    LoadImageById(theContext.GetApp().mResourceManager.get(), aResourceID);
    theImage = GetImageById(aResourceID);
  }
}

} // namespace

void TodParticleSystem::Sync(SaveContext &theContext) {
  SyncDefinition(theContext, "definition", mParticleDef, gParticleDefArray);
  mParticleHolder = gEffectSystem->mParticleHolder.get();
  SYNC(mEffectType);
  SYNC(mEmitterList);
  SYNC(mDead);
  SYNC(mIsAttachment);
  SYNC(mRenderOrder);
  SYNC(mDontUpdate);
}

void TodParticleEmitter::Sync(SaveContext &theContext) {
  auto const &aSystems = gEffectSystem->mParticleHolder->mParticleSystems;
  ParticleSystemID aSystemID = theContext.IsReading() ? ParticleSystemID{} : aSystems.DataArrayGetID(mParticleSystem);
  int aDefinitionIndex = theContext.IsReading() ? 0 : static_cast<int>(mEmitterDef - mParticleSystem->mParticleDef->mEmitterDefs);
  theContext.Sync("system", aSystemID);
  theContext.Sync("definition", aDefinitionIndex);
  if (theContext.IsReading()) {
    mParticleSystem = aSystems.DataArrayTryToGet(aSystemID);
    if (mParticleSystem == nullptr || mParticleSystem->mParticleDef == nullptr || aDefinitionIndex < 0 ||
        aDefinitionIndex >= mParticleSystem->mParticleDef->mEmitterDefCount) {
      throw std::runtime_error("Particle emitter without a definition");
    }
    mEmitterDef = &mParticleSystem->mParticleDef->mEmitterDefs[aDefinitionIndex];
  }
  SyncImage(theContext, "imageOverride", mImageOverride);
  SYNC(mParticleList);
  SYNC(mSpawnAccum);
  SYNC(mSystemCenter);
  SYNC(mParticlesSpawned);
  SYNC(mSystemAge);
  SYNC(mSystemDuration);
  SYNC(mSystemTimeValue);
  SYNC(mSystemLastTimeValue);
  SYNC(mDead);
  SYNC(mColorOverride);
  SYNC(mExtraAdditiveDrawOverride);
  SYNC(mScaleOverride);
  SYNC(mCrossFadeEmitterID);
  SYNC(mEmitterCrossFadeCountDown);
  SYNC(mFrameOverride);
  SYNC(mTrackInterp);
  SYNC(mSystemFieldInterp);
}

void TodParticle::Sync(SaveContext &theContext) {
  auto const &anEmitters = gEffectSystem->mParticleHolder->mEmitters;
  ParticleEmitterID anEmitterID = theContext.IsReading() ? ParticleEmitterID{} : anEmitters.DataArrayGetID(mParticleEmitter);
  theContext.Sync("emitter", anEmitterID);
  if (theContext.IsReading()) {
    mParticleEmitter = anEmitters.DataArrayTryToGet(anEmitterID);
    if (mParticleEmitter == nullptr) {
      throw std::runtime_error("Particle without an emitter");
    }
  }
  SYNC(mParticleDuration);
  SYNC(mParticleAge);
  SYNC(mParticleTimeValue);
  SYNC(mParticleLastTimeValue);
  SYNC(mAnimationTimeValue);
  SYNC(mVelocity);
  SYNC(mPosition);
  SYNC(mImageFrame);
  SYNC(mSpinPosition);
  SYNC(mSpinVelocity);
  SYNC(mCrossFadeParticleID);
  SYNC(mCrossFadeDuration);
  SYNC(mParticleInterp);
  SYNC(mParticleFieldInterp);
}

void ReanimatorTransform::Sync(SaveContext &theContext) {
  SYNC(mTransX);
  SYNC(mTransY);
  SYNC(mSkewX);
  SYNC(mSkewY);
  SYNC(mScaleX);
  SYNC(mScaleY);
  SYNC(mFrame);
  SYNC(mAlpha);
}

void ReanimatorTrackInstance::Sync(SaveContext &theContext) {
  SyncImage(theContext, "imageOverride", mImageOverride);
  SYNC(mBlendCounter);
  SYNC(mBlendTime);
  SYNC(mBlendTransform);
  SYNC(mShakeOverride);
  SYNC(mShakeX);
  SYNC(mShakeY);
  SYNC(mAttachmentID);
  SYNC(mRenderGroup);
  SYNC(mTrackColor);
  SYNC(mIgnoreClipRect);
  SYNC(mTruncateDisappearingFrames);
  SYNC(mIgnoreColorOverride);
  SYNC(mIgnoreExtraAdditiveColor);
}

void Reanimation::Sync(SaveContext &theContext) {
  int aDefinitionIndex = theContext.IsReading() ? -1 : IndexOf(mDefinition, gReanimatorDefArray);
  theContext.Sync("definition", aDefinitionIndex);
  if (theContext.IsReading()) {
    mReanimationHolder = gEffectSystem->mReanimationHolder.get();
    SetDefinition(nullptr);
    if (aDefinitionIndex >= 0 && aDefinitionIndex < static_cast<int>(gReanimatorDefArray.size())) {
      ReanimatorEnsureDefinitionLoaded(static_cast<ReanimationType>(aDefinitionIndex), true);
      SetDefinition(&gReanimatorDefArray[aDefinitionIndex]);
    } else if (aDefinitionIndex != -1) {
      throw std::runtime_error(std::format("Invalid reanimation type: {}", aDefinitionIndex));
    }
  }
  SYNC(mReanimationType);
  SYNC(mAnimTime);
  SYNC(mAnimRate);
  SYNC(mLoopType);
  SYNC(mDead);
  SYNC(mFrameStart);
  SYNC(mFrameCount);
  SYNC(mFrameBasePose);
  SYNC(mOverlayMatrix);
  SYNC(mColorOverride);
  SYNC(mLoopCount);
  SYNC(mIsAttachment);
  SYNC(mRenderOrder);
  SYNC(mExtraAdditiveColor);
  SYNC(mEnableExtraAdditiveDraw);
  SYNC(mExtraOverlayColor);
  SYNC(mEnableExtraOverlayDraw);
  SYNC(mLastFrameTime);
  SYNC(mFilterEffect);

  int const aTrackCount = mDefinition != nullptr ? mDefinition->mTrackCount : 0;
  if (theContext.IsReading() && aTrackCount > 0) {
    mTrackInstances = std::vector<ReanimatorTrackInstance>(aTrackCount);
  }
  for (int i = 0; i < aTrackCount; i++) {
    theContext.Sync(std::format("track{}", i), mTrackInstances[i]);
  }
}

void AttachEffect::Sync(SaveContext &theContext) {
  SYNC(mEffectID);
  SYNC(mEffectType);
  SYNC(mOffset);
  SYNC(mDontDrawIfParentHidden);
  SYNC(mDontPropogateColor);
}

void Attachment::Sync(SaveContext &theContext) {
  SYNC(mEffectArray);
  SYNC(mNumEffects);
  SYNC(mDead);
}

void TrailPoint::Sync(SaveContext &theContext) {
  SYNC(mPos);
}

void Trail::Sync(SaveContext &theContext) {
  SyncDefinition(theContext, "definition", mDefinition, gTrailDefArray);
  mTrailHolder = gEffectSystem->mTrailHolder.get();
  SYNC(mTrailPoints);
  SYNC(mNumTrailPoints);
  SYNC(mDead);
  SYNC(mRenderOrder);
  SYNC(mTrailAge);
  SYNC(mTrailDuration);
  SYNC(mTrailInterp);
  SYNC(mTrailCenter);
  SYNC(mIsAttachment);
  SYNC(mColorOverride);
}

void EffectSystem::Sync(SaveContext &theContext) const {
  // Emitters look up their system and particles their emitter, so this order matters when reading.
  theContext.SyncPool("particleSystems", mParticleHolder->mParticleSystems);
  theContext.SyncPool("emitters", mParticleHolder->mEmitters);
  theContext.SyncPool("particles", mParticleHolder->mParticles);
  theContext.SyncPool("reanimations", mReanimationHolder->mReanimations);
  theContext.SyncPool("trails", mTrailHolder->mTrails);
  theContext.SyncPool("attachments", mAttachmentHolder->mAttachments);
}
