#include "TodLib/Attachment.hpp"

#include <algorithm>
#include <cstring>

#include "Common/ConstEnums.hpp"
#include "SexyAppFramework/Color.hpp"
#include "SexyAppFramework/Graphics.hpp"
#include "SexyAppFramework/SexyMatrix.hpp"
#include "SexyAppFramework/SexyVector.hpp"
#include "TodLib/EffectSystem.hpp"
#include "TodLib/Reanimator.hpp"
#include "TodLib/TodDebug.hpp"
#include "TodLib/TodParticle.hpp"
#include "TodLib/Trail.hpp"

using namespace Sexy;

Attachment::~Attachment() {
  AttachmentDie();
}

void Attachment::Update() {
  if (gEffectSystem == nullptr) {
    return;
  }

  int const aNumEffects = std::clamp(mNumEffects, 0, MAX_EFFECTS_PER_ATTACHMENT);
  mNumEffects = aNumEffects;

  for (int i = 0; i < mNumEffects; i++) {
    AttachEffect *aAttachEffect = &mEffectArray[i];
    bool aIsEmpty = true;
    switch (aAttachEffect->mEffectType) {
    case EffectType::EFFECT_PARTICLE: {
      TodParticleSystem *aParticleSystem =
          gEffectSystem->mParticleHolder
              ? gEffectSystem->mParticleHolder->mParticleSystems.DataArrayTryToGet(static_cast<ParticleSystemID>(aAttachEffect->mEffectID))
              : nullptr;
      if (aParticleSystem && !aParticleSystem->mDead) {
        aParticleSystem->Update();
        aIsEmpty = false;
      }
      break;
    }

    case EffectType::EFFECT_TRAIL: {
      Trail *aTrail = gEffectSystem->mTrailHolder
                          ? gEffectSystem->mTrailHolder->mTrails.DataArrayTryToGet(aAttachEffect->mEffectID)
                          : nullptr;
      if (aTrail && !aTrail->mDead) {
        aTrail->Update();
        aIsEmpty = false;
      }
      break;
    }

    case EffectType::EFFECT_REANIM: {
      Reanimation *aReanimation =
          gEffectSystem->mReanimationHolder
              ? gEffectSystem->mReanimationHolder->mReanimations.DataArrayTryToGet(static_cast<ReanimationID>(aAttachEffect->mEffectID))
              : nullptr;
      if (aReanimation && !aReanimation->mDead) {
        aReanimation->Update();
        aIsEmpty = false;
      }
      break;
    }

    case EffectType::EFFECT_ATTACHMENT: {
      Attachment *aAttachment =
          gEffectSystem->mAttachmentHolder
              ? gEffectSystem->mAttachmentHolder->mAttachments.DataArrayTryToGet(static_cast<AttachmentID>(aAttachEffect->mEffectID))
              : nullptr;
      if (aAttachment && !aAttachment->mDead) {
        aAttachment->Update();
        aIsEmpty = false;
      }
      break;
    }

    default:
      TOD_ASSERT(false);
      break;
    }

    if (aIsEmpty) {
      int const aNumEffectsRemaining = mNumEffects - i - 1;
      if (aNumEffectsRemaining > 0) {
        memmove(aAttachEffect, aAttachEffect + 1, aNumEffectsRemaining * sizeof(AttachEffect));
        --i;
      }
      mNumEffects--;
    }
  }

  if (mNumEffects == 0) {
    mDead = true;
  }
}

void Attachment::SetPosition(const SexyVector2 &thePosition) {
  if (gEffectSystem == nullptr) {
    return;
  }

  int const aNumEffects = std::clamp(mNumEffects, 0, MAX_EFFECTS_PER_ATTACHMENT);
  for (int i = 0; i < aNumEffects; i++) {
    AttachEffect const *aAttachEffect = &mEffectArray[i];
    SexyVector2 const aNewPos = aAttachEffect->mOffset * thePosition;

    switch (aAttachEffect->mEffectType) {
    case EffectType::EFFECT_PARTICLE: {
      TodParticleSystem *aParticleSystem =
          gEffectSystem->mParticleHolder
              ? gEffectSystem->mParticleHolder->mParticleSystems.DataArrayTryToGet(static_cast<ParticleSystemID>(aAttachEffect->mEffectID))
              : nullptr;
      if (aParticleSystem) {
        aParticleSystem->SystemMove(aNewPos.x, aNewPos.y);
      }
      break;
    }

    case EffectType::EFFECT_TRAIL: {
      Trail *aTrail = gEffectSystem->mTrailHolder
                          ? gEffectSystem->mTrailHolder->mTrails.DataArrayTryToGet(aAttachEffect->mEffectID)
                          : nullptr;
      if (aTrail) {
        aTrail->AddPoint(aNewPos.x, aNewPos.y);
      }
      break;
    }

    case EffectType::EFFECT_REANIM: {
      Reanimation *aReanimation =
          gEffectSystem->mReanimationHolder
              ? gEffectSystem->mReanimationHolder->mReanimations.DataArrayTryToGet(static_cast<ReanimationID>(aAttachEffect->mEffectID))
              : nullptr;
      if (aReanimation) {
        aReanimation->SetPosition(aNewPos.x, aNewPos.y);
      }
      break;
    }

    case EffectType::EFFECT_ATTACHMENT: {
      Attachment *aAttachment =
          gEffectSystem->mAttachmentHolder
              ? gEffectSystem->mAttachmentHolder->mAttachments.DataArrayTryToGet(static_cast<AttachmentID>(aAttachEffect->mEffectID))
              : nullptr;
      if (aAttachment) {
        aAttachment->SetPosition(aNewPos);
      }
      break;
    }
    default:
      break;
    }
  }
}

void Attachment::OverrideColor(const Color &theColor) {
  if (gEffectSystem == nullptr) {
    return;
  }

  int const aNumEffects = std::clamp(mNumEffects, 0, MAX_EFFECTS_PER_ATTACHMENT);
  for (int i = 0; i < aNumEffects; i++) {
    AttachEffect const *aAttachEffect = &mEffectArray[i];
    switch (aAttachEffect->mEffectType) {
    case EffectType::EFFECT_PARTICLE: {
      TodParticleSystem *aParticleSystem =
          gEffectSystem->mParticleHolder
              ? gEffectSystem->mParticleHolder->mParticleSystems.DataArrayTryToGet(static_cast<ParticleSystemID>(aAttachEffect->mEffectID))
              : nullptr;
      if (aParticleSystem) {
        aParticleSystem->OverrideColor(nullptr, theColor);
      }
      break;
    }

    case EffectType::EFFECT_REANIM: {
      Reanimation *aReanimation =
          gEffectSystem->mReanimationHolder
              ? gEffectSystem->mReanimationHolder->mReanimations.DataArrayTryToGet(static_cast<ReanimationID>(aAttachEffect->mEffectID))
              : nullptr;
      if (aReanimation) {
        aReanimation->mColorOverride = theColor;
      }
      break;
    }

    case EffectType::EFFECT_ATTACHMENT: {
      Attachment *aAttachment =
          gEffectSystem->mAttachmentHolder
              ? gEffectSystem->mAttachmentHolder->mAttachments.DataArrayTryToGet(static_cast<AttachmentID>(aAttachEffect->mEffectID))
              : nullptr;
      if (aAttachment) {
        aAttachment->OverrideColor(theColor);
      }
      break;
    }
    default:
      break;
    }
  }
}

void Attachment::PropogateColor(const Color &theColor, bool theEnableAdditiveColor, const Color &theAdditiveColor,
                                bool theEnableOverlayColor, const Color &theOverlayColor) {
  if (gEffectSystem == nullptr) {
    return;
  }

  int const aNumEffects = std::clamp(mNumEffects, 0, MAX_EFFECTS_PER_ATTACHMENT);
  for (int i = 0; i < aNumEffects; i++) {
    AttachEffect const *aAttachEffect = &mEffectArray[i];
    if (aAttachEffect->mDontPropogateColor) {
      continue;
    }

    switch (aAttachEffect->mEffectType) {
    case EffectType::EFFECT_PARTICLE: {
      TodParticleSystem *aParticleSystem =
          gEffectSystem->mParticleHolder
              ? gEffectSystem->mParticleHolder->mParticleSystems.DataArrayTryToGet(static_cast<ParticleSystemID>(aAttachEffect->mEffectID))
              : nullptr;
      if (aParticleSystem) {
        aParticleSystem->OverrideColor(nullptr, theColor);
        aParticleSystem->OverrideExtraAdditiveDraw(nullptr, theEnableAdditiveColor);
      }
      break;
    }

    case EffectType::EFFECT_REANIM: {
      Reanimation *aReanimation =
          gEffectSystem->mReanimationHolder
              ? gEffectSystem->mReanimationHolder->mReanimations.DataArrayTryToGet(static_cast<ReanimationID>(aAttachEffect->mEffectID))
              : nullptr;
      if (aReanimation) {
        aReanimation->mColorOverride = theColor;
        aReanimation->mExtraAdditiveColor = theAdditiveColor;
        aReanimation->mEnableExtraAdditiveDraw = theEnableAdditiveColor;
        aReanimation->mExtraOverlayColor = theOverlayColor;
        aReanimation->mEnableExtraOverlayDraw = theEnableOverlayColor;
        aReanimation->PropogateColorToAttachments();
      }
      break;
    }

    case EffectType::EFFECT_ATTACHMENT: {
      Attachment *aAttachment =
          gEffectSystem->mAttachmentHolder
              ? gEffectSystem->mAttachmentHolder->mAttachments.DataArrayTryToGet(static_cast<AttachmentID>(aAttachEffect->mEffectID))
              : nullptr;
      if (aAttachment) {
        aAttachment->PropogateColor(theColor, theEnableAdditiveColor, theAdditiveColor, theEnableOverlayColor,
                                    theOverlayColor);
      }
      break;
    }
    default:
      break;
    }
  }
}

void Attachment::OverrideScale(float theScale) {
  if (gEffectSystem == nullptr) {
    return;
  }

  int const aNumEffects = std::clamp(mNumEffects, 0, MAX_EFFECTS_PER_ATTACHMENT);
  for (int i = 0; i < aNumEffects; i++) {
    AttachEffect const *aAttachEffect = &mEffectArray[i];
    switch (aAttachEffect->mEffectType) {
    case EffectType::EFFECT_PARTICLE: {
      TodParticleSystem *aParticleSystem =
          gEffectSystem->mParticleHolder
              ? gEffectSystem->mParticleHolder->mParticleSystems.DataArrayTryToGet(static_cast<ParticleSystemID>(aAttachEffect->mEffectID))
              : nullptr;
      if (aParticleSystem) {
        aParticleSystem->OverrideScale(nullptr, theScale);
      }
      break;
    }

    case EffectType::EFFECT_REANIM: {
      Reanimation *aReanimation =
          gEffectSystem->mReanimationHolder
              ? gEffectSystem->mReanimationHolder->mReanimations.DataArrayTryToGet(static_cast<ReanimationID>(aAttachEffect->mEffectID))
              : nullptr;
      if (aReanimation) {
        aReanimation->OverrideScale(theScale, theScale);
      }
      break;
    }

    case EffectType::EFFECT_ATTACHMENT: {
      Attachment *aAttachment =
          gEffectSystem->mAttachmentHolder
              ? gEffectSystem->mAttachmentHolder->mAttachments.DataArrayTryToGet(static_cast<AttachmentID>(aAttachEffect->mEffectID))
              : nullptr;
      if (aAttachment) {
        aAttachment->OverrideScale(theScale);
      }
      break;
    }
    default:
      break;
    }
  }
}

void Attachment::CrossFade(const char *theCrossFadeName) {
  if (gEffectSystem == nullptr || gEffectSystem->mParticleHolder == nullptr) {
    return;
  }

  int const aNumEffects = std::clamp(mNumEffects, 0, MAX_EFFECTS_PER_ATTACHMENT);
  for (int i = 0; i < aNumEffects; i++) {
    AttachEffect const *aAttachEffect = &mEffectArray[i];
    if (aAttachEffect->mEffectType == EffectType::EFFECT_PARTICLE) {
      TodParticleSystem *aParticleSystem =
          gEffectSystem->mParticleHolder->mParticleSystems.DataArrayTryToGet(static_cast<ParticleSystemID>(aAttachEffect->mEffectID));
      if (aParticleSystem) {
        aParticleSystem->CrossFade(theCrossFadeName);
      }
    }
  }
}

void Attachment::SetMatrix(const SexyTransform2D &theMatrix) {
  if (gEffectSystem == nullptr) {
    return;
  }

  int const aNumEffects = std::clamp(mNumEffects, 0, MAX_EFFECTS_PER_ATTACHMENT);
  for (int i = 0; i < aNumEffects; i++) {
    AttachEffect const *aAttachEffect = &mEffectArray[i];
    const SexyTransform2D aPosition(theMatrix * aAttachEffect->mOffset);

    switch (aAttachEffect->mEffectType) {
    case EffectType::EFFECT_PARTICLE: {
      TodParticleSystem *aParticleSystem =
          gEffectSystem->mParticleHolder
              ? gEffectSystem->mParticleHolder->mParticleSystems.DataArrayTryToGet(static_cast<ParticleSystemID>(aAttachEffect->mEffectID))
              : nullptr;
      if (aParticleSystem) {
        aParticleSystem->SystemMove(aPosition.m02, aPosition.m12);
      }
      break;
    }

    case EffectType::EFFECT_TRAIL: {
      Trail *aTrail = gEffectSystem->mTrailHolder
                          ? gEffectSystem->mTrailHolder->mTrails.DataArrayTryToGet(aAttachEffect->mEffectID)
                          : nullptr;
      if (aTrail) {
        aTrail->mTrailCenter = SexyVector2(aPosition.m02, aPosition.m12);
      }
      break;
    }

    case EffectType::EFFECT_REANIM: {
      Reanimation *aReanimation =
          gEffectSystem->mReanimationHolder
              ? gEffectSystem->mReanimationHolder->mReanimations.DataArrayTryToGet(static_cast<ReanimationID>(aAttachEffect->mEffectID))
              : nullptr;
      if (aReanimation) {
        aReanimation->mOverlayMatrix = aPosition;
      }
      break;
    }

    case EffectType::EFFECT_ATTACHMENT: {
      Attachment *aAttachment =
          gEffectSystem->mAttachmentHolder
              ? gEffectSystem->mAttachmentHolder->mAttachments.DataArrayTryToGet(static_cast<AttachmentID>(aAttachEffect->mEffectID))
              : nullptr;
      if (aAttachment) {
        aAttachment->SetMatrix(aPosition);
      }
      break;
    }
    default:
      break;
    }
  }
}

void Attachment::Draw(Graphics *g, bool theParentHidden) {
  if (gEffectSystem == nullptr) {
    return;
  }

  int const aNumEffects = std::clamp(mNumEffects, 0, MAX_EFFECTS_PER_ATTACHMENT);
  for (int i = 0; i < aNumEffects; i++) {
    AttachEffect const *aAttachEffect = &mEffectArray[i];
    if (theParentHidden && aAttachEffect->mDontDrawIfParentHidden) {
      continue;
    }

    switch (aAttachEffect->mEffectType) {
    case EffectType::EFFECT_PARTICLE: {
      TodParticleSystem *aParticleSystem =
          gEffectSystem->mParticleHolder
              ? gEffectSystem->mParticleHolder->mParticleSystems.DataArrayTryToGet(static_cast<ParticleSystemID>(aAttachEffect->mEffectID))
              : nullptr;
      if (aParticleSystem) {
        aParticleSystem->Draw(g);
      }
      break;
    }

    case EffectType::EFFECT_TRAIL: {
      Trail *aTrail = gEffectSystem->mTrailHolder
                          ? gEffectSystem->mTrailHolder->mTrails.DataArrayTryToGet(aAttachEffect->mEffectID)
                          : nullptr;
      if (aTrail) {
        aTrail->Draw(g);
      }
      break;
    }

    case EffectType::EFFECT_REANIM: {
      Reanimation *aReanimation =
          gEffectSystem->mReanimationHolder
              ? gEffectSystem->mReanimationHolder->mReanimations.DataArrayTryToGet(static_cast<ReanimationID>(aAttachEffect->mEffectID))
              : nullptr;
      if (aReanimation) {
        aReanimation->Draw(g);
      }
      break;
    }

    case EffectType::EFFECT_ATTACHMENT: {
      Attachment *aAttachment =
          gEffectSystem->mAttachmentHolder
              ? gEffectSystem->mAttachmentHolder->mAttachments.DataArrayTryToGet(static_cast<AttachmentID>(aAttachEffect->mEffectID))
              : nullptr;
      if (aAttachment) {
        aAttachment->Draw(g, theParentHidden);
      }
      break;
    }
    default:
      break;
    }
  }
}

void Attachment::Detach() {
  if (gEffectSystem == nullptr) {
    mNumEffects = 0;
    mDead = true;
    return;
  }

  int const aNumEffects = std::clamp(mNumEffects, 0, MAX_EFFECTS_PER_ATTACHMENT);
  for (int i = 0; i < aNumEffects; i++) {
    AttachEffect *aAttachEffect = &mEffectArray[i];
    EffectType const aEffectType = aAttachEffect->mEffectType;
    unsigned int const aEffectID = aAttachEffect->mEffectID;
    aAttachEffect->mEffectID = 0U;

    switch (aEffectType) {
    case EffectType::EFFECT_PARTICLE: {
      TodParticleSystem *aParticleSystem =
          gEffectSystem->mParticleHolder
              ? gEffectSystem->mParticleHolder->mParticleSystems.DataArrayTryToGet(static_cast<ParticleSystemID>(aEffectID))
              : nullptr;
      if (aParticleSystem) {
        TOD_ASSERT(aParticleSystem->mIsAttachment);
        aParticleSystem->mIsAttachment = false;
      }
      break;
    }

    case EffectType::EFFECT_TRAIL: {
      Trail *aTrail =
          gEffectSystem->mTrailHolder ? gEffectSystem->mTrailHolder->mTrails.DataArrayTryToGet(aEffectID) : nullptr;
      if (aTrail) {
        TOD_ASSERT(aTrail->mIsAttachment);
        aTrail->mIsAttachment = false;
      }
      break;
    }

    case EffectType::EFFECT_REANIM: {
      Reanimation *aReanimation =
          gEffectSystem->mReanimationHolder
              ? gEffectSystem->mReanimationHolder->mReanimations.DataArrayTryToGet(static_cast<ReanimationID>(aEffectID))
              : nullptr;
      if (aReanimation) {
        TOD_ASSERT(aReanimation->mIsAttachment);
        aReanimation->mIsAttachment = false;
      }
      break;
    }

    case EffectType::EFFECT_ATTACHMENT: {
      Attachment *aAttachment =
          gEffectSystem->mAttachmentHolder
              ? gEffectSystem->mAttachmentHolder->mAttachments.DataArrayTryToGet(static_cast<AttachmentID>(aEffectID))
              : nullptr;
      if (aAttachment) {
        aAttachment->Detach();
      }
      break;
    }
    default:
      break;
    }
  }

  mNumEffects = 0;
  mDead = true;
}

void Attachment::AttachmentDie() {
  if (gEffectSystem == nullptr) {
    mNumEffects = 0;
    mDead = true;
    return;
  }

  int const aNumEffects = std::clamp(mNumEffects, 0, MAX_EFFECTS_PER_ATTACHMENT);
  mNumEffects = 0;
  mDead = true;

  for (int i = 0; i < aNumEffects; i++) {
    AttachEffect *aAttachEffect = &mEffectArray[i];
    EffectType const aEffectType = aAttachEffect->mEffectType;
    unsigned int const aEffectID = aAttachEffect->mEffectID;
    aAttachEffect->mEffectID = 0U;

    switch (aEffectType) {
    case EffectType::EFFECT_PARTICLE: {
      TodParticleSystem *aParticleSystem =
          gEffectSystem->mParticleHolder
              ? gEffectSystem->mParticleHolder->mParticleSystems.DataArrayTryToGet(static_cast<ParticleSystemID>(aEffectID))
              : nullptr;
      if (aParticleSystem) {
        aParticleSystem->ParticleSystemDie();
      }
      break;
    }

    case EffectType::EFFECT_TRAIL: {
      Trail *aTrail =
          gEffectSystem->mTrailHolder ? gEffectSystem->mTrailHolder->mTrails.DataArrayTryToGet(aEffectID) : nullptr;
      if (aTrail) {
        aTrail->mDead = true;
      }
      break;
    }

    case EffectType::EFFECT_REANIM: {
      Reanimation *aReanimation =
          gEffectSystem->mReanimationHolder
              ? gEffectSystem->mReanimationHolder->mReanimations.DataArrayTryToGet(static_cast<ReanimationID>(aEffectID))
              : nullptr;
      if (aReanimation) {
        aReanimation->ReanimationDie();
      }
      break;
    }

    case EffectType::EFFECT_ATTACHMENT: {
      Attachment *aAttachment =
          gEffectSystem->mAttachmentHolder
              ? gEffectSystem->mAttachmentHolder->mAttachments.DataArrayTryToGet(static_cast<AttachmentID>(aEffectID))
              : nullptr;
      if (aAttachment) {
        aAttachment->AttachmentDie();
      }
      break;
    }
    default:
      break;
    }
  }
}

void AttachmentHolder::InitializeHolder() {
  mAttachments.DataArrayInitialize(MAX_ATTACHMENTS, "attachments");
}

Attachment *AttachmentHolder::AllocAttachment() {
  return mAttachments.DataArrayAlloc();
}

void AttachmentUpdateAndSetMatrix(AttachmentID &theAttachmentID, SexyTransform2D const &theMatrix) {
  if (theAttachmentID == AttachmentID::ATTACHMENTID_NULL) {
    return;
  }

  if (gEffectSystem == nullptr || gEffectSystem->mAttachmentHolder == nullptr) {
    theAttachmentID = AttachmentID::ATTACHMENTID_NULL;
    return;
  }

  Attachment *aAttachment =
      gEffectSystem->mAttachmentHolder->mAttachments.DataArrayTryToGet(static_cast<AttachmentID>(static_cast<unsigned int>(theAttachmentID)));
  if (aAttachment) {
    aAttachment->Update();
    aAttachment->SetMatrix(theMatrix);
  } else {
    theAttachmentID = AttachmentID::ATTACHMENTID_NULL;
  }
}

void AttachmentUpdateAndMove(AttachmentID &theAttachmentID, float theX, float theY) {
  if (theAttachmentID == AttachmentID::ATTACHMENTID_NULL) {
    return;
  }

  if (gEffectSystem == nullptr || gEffectSystem->mAttachmentHolder == nullptr) {
    theAttachmentID = AttachmentID::ATTACHMENTID_NULL;
    return;
  }

  Attachment *aAttachment =
      gEffectSystem->mAttachmentHolder->mAttachments.DataArrayTryToGet(static_cast<AttachmentID>(static_cast<unsigned int>(theAttachmentID)));
  if (aAttachment) {
    aAttachment->Update();
    aAttachment->SetPosition(SexyVector2(theX, theY));
  } else {
    theAttachmentID = AttachmentID::ATTACHMENTID_NULL;
  }
}

void AttachmentOverrideColor(AttachmentID const &theAttachmentID, const Color &theColor) {
  if (theAttachmentID == AttachmentID::ATTACHMENTID_NULL || gEffectSystem == nullptr ||
      gEffectSystem->mAttachmentHolder == nullptr) {
    return;
  }

  Attachment *aAttachment =
      gEffectSystem->mAttachmentHolder->mAttachments.DataArrayTryToGet(static_cast<AttachmentID>(static_cast<unsigned int>(theAttachmentID)));
  if (aAttachment) {
    aAttachment->OverrideColor(theColor);
  }
}

void AttachmentOverrideScale(AttachmentID const &theAttachmentID, float theScale) {
  if (theAttachmentID == AttachmentID::ATTACHMENTID_NULL || gEffectSystem == nullptr ||
      gEffectSystem->mAttachmentHolder == nullptr) {
    return;
  }

  Attachment *aAttachment =
      gEffectSystem->mAttachmentHolder->mAttachments.DataArrayTryToGet(static_cast<AttachmentID>(static_cast<unsigned int>(theAttachmentID)));
  if (aAttachment) {
    aAttachment->OverrideScale(theScale);
  }
}

void AttachmentReanimTypeDie(AttachmentID const &theAttachmentID, ReanimationType theReanimType) {
  if (theAttachmentID == AttachmentID::ATTACHMENTID_NULL || gEffectSystem == nullptr ||
      gEffectSystem->mAttachmentHolder == nullptr || gEffectSystem->mReanimationHolder == nullptr) {
    return;
  }

  Attachment *aAttachment =
      gEffectSystem->mAttachmentHolder->mAttachments.DataArrayTryToGet(static_cast<AttachmentID>(static_cast<unsigned int>(theAttachmentID)));
  if (aAttachment == nullptr) {
    return;
  }

  int const aNumEffects = std::clamp(aAttachment->mNumEffects, 0, MAX_EFFECTS_PER_ATTACHMENT);
  for (int i = 0; i < aNumEffects; i++) {
    AttachEffect const *aAttachEffect = &aAttachment->mEffectArray[i];
    if (aAttachEffect->mEffectType == EffectType::EFFECT_REANIM) {
      Reanimation *aReanimation =
          gEffectSystem->mReanimationHolder->mReanimations.DataArrayTryToGet(static_cast<ReanimationID>(aAttachEffect->mEffectID));
      if (aReanimation && aReanimation->mReanimationType == theReanimType) {
        aReanimation->ReanimationDie();
      }
    }
  }
}

void AttachmentDetachCrossFadeParticleType(AttachmentID &theAttachmentID, ParticleEffect theParticleEffect,
                                           const char *theCrossFadeName) {
  if (theAttachmentID == AttachmentID::ATTACHMENTID_NULL || gEffectSystem == nullptr ||
      gEffectSystem->mAttachmentHolder == nullptr || gEffectSystem->mParticleHolder == nullptr) {
    return;
  }

  Attachment *aAttachment =
      gEffectSystem->mAttachmentHolder->mAttachments.DataArrayTryToGet(static_cast<AttachmentID>(static_cast<unsigned int>(theAttachmentID)));
  if (aAttachment == nullptr) {
    return;
  }

  TOD_ASSERT(static_cast<int>(theParticleEffect) >= 0 && static_cast<int>(theParticleEffect) < static_cast<int>(gParticleDefArray.size()));
  if (gParticleDefArray.empty() || static_cast<int>(theParticleEffect) < 0 || static_cast<int>(theParticleEffect) >= static_cast<int>(gParticleDefArray.size())) {
    return;
  }

  TodParticleDefinition const *aDefinition = &gParticleDefArray[static_cast<int>(theParticleEffect)];

  int const aNumEffects = std::clamp(aAttachment->mNumEffects, 0, MAX_EFFECTS_PER_ATTACHMENT);
  for (int i = 0; i < aNumEffects; i++) {
    AttachEffect const *aAttachEffect = &aAttachment->mEffectArray[i];
    if (aAttachEffect->mEffectType == EffectType::EFFECT_PARTICLE) {
      TodParticleSystem *aParticleSystem =
          gEffectSystem->mParticleHolder->mParticleSystems.DataArrayTryToGet(static_cast<ParticleSystemID>(aAttachEffect->mEffectID));
      if (aParticleSystem && aParticleSystem->mParticleDef == aDefinition) {
        if (theCrossFadeName) {
          aParticleSystem->mIsAttachment = false;
          aParticleSystem->CrossFade(theCrossFadeName);
        } else {
          aParticleSystem->ParticleSystemDie();
        }
        theAttachmentID = AttachmentID::ATTACHMENTID_NULL;
      }
    }
  }
}

void AttachmentPropogateColor(AttachmentID const &theAttachmentID, const Color &theColor, bool theEnableAdditiveColor,
                              const Color &theAdditiveColor, bool theEnableOverlayColor, const Color &theOverlayColor) {
  if (theAttachmentID == AttachmentID::ATTACHMENTID_NULL || gEffectSystem == nullptr ||
      gEffectSystem->mAttachmentHolder == nullptr) {
    return;
  }

  Attachment *aAttachment =
      gEffectSystem->mAttachmentHolder->mAttachments.DataArrayTryToGet(static_cast<AttachmentID>(static_cast<unsigned int>(theAttachmentID)));
  if (aAttachment) {
    aAttachment->PropogateColor(theColor, theEnableAdditiveColor, theAdditiveColor, theEnableOverlayColor,
                                theOverlayColor);
  }
}

void AttachmentCrossFade(AttachmentID const &theAttachmentID, const char *theCrossFadeName) {
  if (theAttachmentID == AttachmentID::ATTACHMENTID_NULL || gEffectSystem == nullptr ||
      gEffectSystem->mAttachmentHolder == nullptr) {
    return;
  }

  Attachment *aAttachment =
      gEffectSystem->mAttachmentHolder->mAttachments.DataArrayTryToGet(static_cast<AttachmentID>(static_cast<unsigned int>(theAttachmentID)));
  if (aAttachment) {
    aAttachment->CrossFade(theCrossFadeName);
  }
}

void AttachmentDraw(AttachmentID const &theAttachmentID, Graphics *g, bool theParentHidden) {
  if (theAttachmentID == AttachmentID::ATTACHMENTID_NULL || gEffectSystem == nullptr ||
      gEffectSystem->mAttachmentHolder == nullptr) {
    return;
  }

  Attachment *aAttachment =
      gEffectSystem->mAttachmentHolder->mAttachments.DataArrayTryToGet(static_cast<AttachmentID>(static_cast<unsigned int>(theAttachmentID)));
  if (aAttachment) {
    aAttachment->Draw(g, theParentHidden);
  }
}

void AttachmentDie(AttachmentID &theAttachmentID) {
  if (theAttachmentID == AttachmentID::ATTACHMENTID_NULL) {
    return;
  }

  if (gEffectSystem == nullptr || gEffectSystem->mAttachmentHolder == nullptr) {
    theAttachmentID = AttachmentID::ATTACHMENTID_NULL;
    return;
  }

  Attachment *aAttachment =
      gEffectSystem->mAttachmentHolder->mAttachments.DataArrayTryToGet(static_cast<AttachmentID>(static_cast<unsigned int>(theAttachmentID)));
  theAttachmentID = AttachmentID::ATTACHMENTID_NULL;
  if (aAttachment) {
    aAttachment->AttachmentDie();
  }
}

void AttachmentDetach(AttachmentID &theAttachmentID) {
  if (theAttachmentID == AttachmentID::ATTACHMENTID_NULL) {
    return;
  }

  if (gEffectSystem == nullptr || gEffectSystem->mAttachmentHolder == nullptr) {
    theAttachmentID = AttachmentID::ATTACHMENTID_NULL;
    return;
  }

  Attachment *aAttachment =
      gEffectSystem->mAttachmentHolder->mAttachments.DataArrayTryToGet(static_cast<AttachmentID>(static_cast<unsigned int>(theAttachmentID)));
  theAttachmentID = AttachmentID::ATTACHMENTID_NULL;
  if (aAttachment) {
    aAttachment->Detach();
  }
}

Reanimation *FindReanimAttachment(AttachmentID const &theAttachmentID) {
  if (theAttachmentID == AttachmentID::ATTACHMENTID_NULL || gEffectSystem == nullptr ||
      gEffectSystem->mAttachmentHolder == nullptr || gEffectSystem->mReanimationHolder == nullptr) {
    return nullptr;
  }

  Attachment *aAttachment =
      gEffectSystem->mAttachmentHolder->mAttachments.DataArrayTryToGet(static_cast<AttachmentID>(static_cast<unsigned int>(theAttachmentID)));
  if (aAttachment == nullptr) {
    return nullptr;
  }

  int const aNumEffects = std::clamp(aAttachment->mNumEffects, 0, MAX_EFFECTS_PER_ATTACHMENT);
  for (int i = 0; i < aNumEffects; i++) {
    AttachEffect const *aAttachEffect = &aAttachment->mEffectArray[i];
    if (aAttachEffect->mEffectType == EffectType::EFFECT_REANIM) {
      Reanimation *aReanimation =
          gEffectSystem->mReanimationHolder->mReanimations.DataArrayTryToGet(static_cast<ReanimationID>(aAttachEffect->mEffectID));
      if (aReanimation) {
        return aReanimation;
      }
    }
  }
  return nullptr;
}

AttachEffect *FindFirstAttachment(AttachmentID const &theAttachmentID) {
  if (theAttachmentID == AttachmentID::ATTACHMENTID_NULL || gEffectSystem == nullptr ||
      gEffectSystem->mAttachmentHolder == nullptr) {
    return nullptr;
  }

  Attachment *aAttachment =
      gEffectSystem->mAttachmentHolder->mAttachments.DataArrayTryToGet(static_cast<AttachmentID>(static_cast<unsigned int>(theAttachmentID)));
  if (aAttachment == nullptr) {
    return nullptr;
  }

  return (aAttachment->mNumEffects <= 0) ? nullptr : aAttachment->mEffectArray.data();
}

AttachEffect *CreateEffectAttachment(AttachmentID &theAttachmentID, EffectType theEffectType, unsigned int theDataID,
                                     float theOffsetX, float theOffsetY) {
  if (gEffectSystem == nullptr || gEffectSystem->mAttachmentHolder == nullptr) {
    return nullptr;
  }

  Attachment *aAttachment =
      gEffectSystem->mAttachmentHolder->mAttachments.DataArrayTryToGet(static_cast<AttachmentID>(static_cast<unsigned int>(theAttachmentID)));
  if (aAttachment == nullptr || aAttachment->mDead) {
    aAttachment = gEffectSystem->mAttachmentHolder->AllocAttachment();
    if (aAttachment == nullptr) {
      return nullptr;
    }
    theAttachmentID = gEffectSystem->mAttachmentHolder->mAttachments.DataArrayGetID(aAttachment);
  }

  TOD_ASSERT(aAttachment->mNumEffects < MAX_EFFECTS_PER_ATTACHMENT);
  TOD_ASSERT(!aAttachment->mDead);
  if (aAttachment->mNumEffects < 0 || aAttachment->mNumEffects >= MAX_EFFECTS_PER_ATTACHMENT) {
    return nullptr;
  }

  AttachEffect *aAttachEffect = &aAttachment->mEffectArray[aAttachment->mNumEffects];
  aAttachEffect->mEffectType = theEffectType;
  aAttachEffect->mEffectID = theDataID;
  aAttachEffect->mDontDrawIfParentHidden = false;
  aAttachEffect->mDontPropogateColor = false;
  aAttachEffect->mOffset.LoadIdentity();
  aAttachEffect->mOffset.m02 = theOffsetX;
  aAttachEffect->mOffset.m12 = theOffsetY;
  aAttachment->mNumEffects++;
  return aAttachEffect;
}

AttachEffect *AttachReanim(AttachmentID &theAttachmentID, Reanimation *theReanimation, float theOffsetX,
                           float theOffsetY) {
  if (theReanimation == nullptr || gEffectSystem == nullptr || gEffectSystem->mReanimationHolder == nullptr) {
    return nullptr;
  }

  auto const aReanimId = static_cast<unsigned int>(gEffectSystem->mReanimationHolder->mReanimations.DataArrayGetID(theReanimation));
  AttachEffect *aAttachEffect =
      CreateEffectAttachment(theAttachmentID, EffectType::EFFECT_REANIM, aReanimId, theOffsetX, theOffsetY);
  if (aAttachEffect == nullptr) {
    return nullptr;
  }

  TOD_ASSERT(!theReanimation->mIsAttachment);
  theReanimation->mIsAttachment = true;

  return aAttachEffect;
}

AttachEffect *AttachParticle(AttachmentID &theAttachmentID, TodParticleSystem *theParticleSystem, float theOffsetX,
                             float theOffsetY) {
  if (theParticleSystem == nullptr || gEffectSystem == nullptr || gEffectSystem->mParticleHolder == nullptr) {
    return nullptr;
  }

  auto const aParticleId = static_cast<unsigned int>(gEffectSystem->mParticleHolder->mParticleSystems.DataArrayGetID(theParticleSystem));
  AttachEffect *aAttachEffect =
      CreateEffectAttachment(theAttachmentID, EffectType::EFFECT_PARTICLE, aParticleId, theOffsetX, theOffsetY);
  if (aAttachEffect == nullptr) {
    return nullptr;
  }

  TOD_ASSERT(!theParticleSystem->mIsAttachment);
  theParticleSystem->mIsAttachment = true;

  return aAttachEffect;
}

AttachEffect *AttachTrail(AttachmentID &theAttachmentID, Trail *theTrail, float theOffsetX, float theOffsetY) {
  if (theTrail == nullptr || gEffectSystem == nullptr || gEffectSystem->mTrailHolder == nullptr) {
    return nullptr;
  }

  unsigned int const aTrailId = gEffectSystem->mTrailHolder->mTrails.DataArrayGetID(theTrail);
  AttachEffect *aAttachEffect =
      CreateEffectAttachment(theAttachmentID, EffectType::EFFECT_TRAIL, aTrailId, theOffsetX, theOffsetY);
  if (aAttachEffect == nullptr) {
    return nullptr;
  }

  TOD_ASSERT(!theTrail->mIsAttachment);
  theTrail->mIsAttachment = true;

  return aAttachEffect;
}

bool IsFullOfAttachments(AttachmentID const &theAttachmentID) {
  if (theAttachmentID == AttachmentID::ATTACHMENTID_NULL || gEffectSystem == nullptr ||
      gEffectSystem->mAttachmentHolder == nullptr) {
    return false;
  }

  Attachment const *aAttachment =
      gEffectSystem->mAttachmentHolder->mAttachments.DataArrayTryToGet(static_cast<AttachmentID>(static_cast<unsigned int>(theAttachmentID)));
  return (aAttachment != nullptr) && aAttachment->mNumEffects >= MAX_EFFECTS_PER_ATTACHMENT;
}
