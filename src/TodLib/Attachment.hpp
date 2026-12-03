#pragma once

#include <array>
#include <string>

#include "Common/ConstEnums.hpp"
#include "SexyAppFramework/Color.hpp"
#include "SexyAppFramework/SexyMatrix.hpp"
#include "SexyAppFramework/SexyVector.hpp"
#include "TodLib/DataArray.hpp"

class SaveContext;

namespace Sexy {
class Graphics;
}

inline constexpr unsigned int MAX_ATTACHMENTS = 1024U;
inline constexpr int MAX_EFFECTS_PER_ATTACHMENT = 16;

class Trail;
class Reanimation;
class TodParticleSystem;

class AttachEffect {
public:
  unsigned int mEffectID = 0;
  EffectType mEffectType{};
  Sexy::SexyTransform2D mOffset;
  bool mDontDrawIfParentHidden = false;
  bool mDontPropogateColor = false;

  void Sync(SaveContext &theContext);
};

class AttacherInfo {
public:
  std::string mReanimName;
  std::string mTrackName;
  float mAnimRate = 0.0f;
  ReanimLoopType mLoopType{};
};

class Attachment {
public:
  unsigned int mPoolId = 0;
  std::array<AttachEffect, MAX_EFFECTS_PER_ATTACHMENT> mEffectArray;
  int mNumEffects = 0;
  bool mDead = false;

  Attachment() = default;
  Attachment(const Attachment &) = delete;
  Attachment &operator=(const Attachment &) = delete;
  ~Attachment();

  void Update();
  void SetPosition(const Sexy::SexyVector2 &thePosition);
  void SetMatrix(const Sexy::SexyTransform2D &theMatrix);
  void OverrideColor(const Sexy::Color &theColor);
  void OverrideScale(float theScale);
  void Draw(Sexy::Graphics *g, bool theParentHidden);
  void AttachmentDie();
  void Detach();
  void CrossFade(const char *theCrossFadeName);
  void PropogateColor(const Sexy::Color &theColor,
                      bool theEnableAdditiveColor,
                      const Sexy::Color &theAdditiveColor,
                      bool theEnableOverlayColor,
                      const Sexy::Color &theOverlayColor);

  void Sync(SaveContext &theContext);
};

AttachEffect *AttachReanim(AttachmentID &theAttachmentID,
                           Reanimation *theReanimation,
                           float theOffsetX,
                           float theOffsetY);
AttachEffect *AttachParticle(AttachmentID &theAttachmentID,
                             TodParticleSystem *theParticleSystem,
                             float theOffsetX,
                             float theOffsetY);
AttachEffect *AttachTrail(AttachmentID &theAttachmentID, Trail *theTrail, float theOffsetX, float theOffsetY);
void AttachmentPropogateColor(AttachmentID const &theAttachmentID,
                              const Sexy::Color &theColor,
                              bool theEnableAdditiveColor,
                              const Sexy::Color &theAdditiveColor,
                              bool theEnableOverlayColor,
                              const Sexy::Color &theOverlayColor);
void AttachmentOverrideColor(AttachmentID const &theAttachmentID, const Sexy::Color &theColor);
void AttachmentOverrideScale(AttachmentID const &theAttachmentID, float theScale);
void AttachmentUpdateAndMove(AttachmentID &theAttachmentID, float theX, float theY);
void AttachmentUpdateAndSetMatrix(AttachmentID &theAttachmentID, Sexy::SexyTransform2D const &theMatrix);
void AttachmentDraw(AttachmentID const &theAttachmentID, Sexy::Graphics *g, bool theParentHidden);
void AttachmentDetach(AttachmentID &theAttachmentID);
void AttachmentDetachCrossFadeParticleType(AttachmentID &theAttachmentID,
                                           ParticleEffect theParticleEffect,
                                           const char *theCrossFadeName);
void AttachmentReanimTypeDie(AttachmentID const &theAttachmentID, ReanimationType theReanimType);
void AttachmentDie(AttachmentID &theAttachmentID);
void AttachmentCrossFade(AttachmentID const &theAttachmentID, const char *theCrossFadeName);
AttachEffect *FindFirstAttachment(AttachmentID const &theAttachmentID);
Reanimation *FindReanimAttachment(AttachmentID const &theAttachmentID);
AttachEffect *CreateEffectAttachment(AttachmentID &theAttachmentID,
                                     EffectType theEffectType,
                                     unsigned int theDataID,
                                     float theOffsetX,
                                     float theOffsetY);
bool IsFullOfAttachments(AttachmentID const &theAttachmentID);

class AttachmentHolder {
public:
  DataArray<Attachment, AttachmentID> mAttachments;

  void InitializeHolder();
  Attachment *AllocAttachment();
};
