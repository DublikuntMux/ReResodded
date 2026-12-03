#pragma once
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <vector>

#include "Common/ConstEnums.hpp"
#include "SexyAppFramework/Color.hpp"
#include "SexyAppFramework/EnumUtils.hpp"
#include "SexyAppFramework/Rect.hpp"
#include "SexyAppFramework/SexyMatrix.hpp"
#include "TodLib/DataArray.hpp"
#include "TodLib/FilterEffect.hpp"
#include "TodLib/TodCommon.hpp"

class SaveContext;

inline constexpr unsigned int MAX_REANIMATIONS_SIZE = 1024U;

class Reanimation;
class ReanimationHolder;
class ReanimAtlas;
class ReanimAtlasImage;
class AttacherInfo;
class AttachEffect;
class TodTriangleGroup;
class TodParticleSystem;
class ReanimatorTransform;
class ReanimatorDefinition;
namespace Sexy {
class Font;
class Image;
class Graphics;
}; // namespace Sexy

constexpr const float DEFAULT_FIELD_PLACEHOLDER = -10000.0f;
constexpr const double SECONDS_PER_UPDATE = 0.01f;

enum class ReanimFlags : int {
  REANIM_NO_ATLAS,
  REANIM_LAZY_LOAD,
};

class ReanimatorTrack {
public:
  // name of the track
  const char *mName = "";
  // array of transform for each frame
  ReanimatorTransform *mTransforms = nullptr;
  // num of transforms i.e. frames
  int mTransformCount = 0;
};

class ReanimatorDefinition {
public:
  ReanimatorTrack *mTracks = nullptr;
  int mTrackCount = 0;
  float mFPS = 12.0f;
  ReanimAtlas *mReanimAtlas = nullptr;
};
extern std::vector<ReanimatorDefinition> gReanimatorDefArray;

class ReanimationParams {
public:
  ReanimationType mReanimationType;
  const char *mReanimFileName;
  unsigned int mReanimParamFlags;
};
extern std::span<ReanimationParams> gReanimationParamArray;

bool ReanimationLoadDefinition(const std::string &theFileName, ReanimatorDefinition *theDefinition);
void ReanimationFreeDefinition(ReanimatorDefinition *theDefinition);
void ReanimatorEnsureDefinitionLoaded(ReanimationType theReanimType, bool theIsPreloading);
void ReanimatorLoadDefinitions(std::span<ReanimationParams> theReanimationParams);
void ReanimatorFreeDefinitions();

extern Sexy::EnumArray<ReanimationParams, ReanimationType::NUM_REANIMS> gLawnReanimationArray;

inline constexpr int RENDER_GROUP_HIDDEN = -1;
inline constexpr int RENDER_GROUP_NORMAL = 0;

constexpr const int NO_BASE_POSE = -2;

class ReanimatorFrameTime {
public:
  // faction of what is already played between 2 frames
  float mFraction = 0.0f;
  // previous integer frame
  int mAnimFrameBeforeInt = 0;
  // next integer frame
  int mAnimFrameAfterInt = 0;
};

class ReanimatorTransform {
public:
  float mTransX = DEFAULT_FIELD_PLACEHOLDER;
  float mTransY = DEFAULT_FIELD_PLACEHOLDER;
  float mSkewX = DEFAULT_FIELD_PLACEHOLDER;
  float mSkewY = DEFAULT_FIELD_PLACEHOLDER;
  float mScaleX = DEFAULT_FIELD_PLACEHOLDER;
  float mScaleY = DEFAULT_FIELD_PLACEHOLDER;
  float mFrame = DEFAULT_FIELD_PLACEHOLDER;
  float mAlpha = DEFAULT_FIELD_PLACEHOLDER;
  Sexy::Image *mImage = nullptr;
  Sexy::Font *mFont = nullptr;
  const char *mText = "";

  void Sync(SaveContext &theContext);
};

class ReanimatorTrackInstance {
public:
  int mBlendCounter = 0;
  int mBlendTime = 0;
  ReanimatorTransform mBlendTransform;
  float mShakeOverride = 0.0f;
  float mShakeX = 0.0f;
  float mShakeY = 0.0f;
  AttachmentID mAttachmentID = AttachmentID::ATTACHMENTID_NULL;
  Sexy::Image *mImageOverride = nullptr;
  int mRenderGroup = RENDER_GROUP_NORMAL;
  Sexy::Color mTrackColor = Sexy::Color::WHITE;
  bool mIgnoreClipRect = false;
  bool mTruncateDisappearingFrames = true;
  bool mIgnoreColorOverride = false;
  bool mIgnoreExtraAdditiveColor = false;

  void Sync(SaveContext &theContext);
};

class Reanimation {
public:
  unsigned int mPoolId = 0;
  ReanimationType mReanimationType = ReanimationType::REANIM_NONE;
  float mAnimTime = 0;
  float mAnimRate = 12.0f;
  ReanimatorDefinition *mDefinition = nullptr;
  ReanimLoopType mLoopType = ReanimLoopType::REANIM_PLAY_ONCE;
  bool mDead = false;
  int mFrameStart = 0;
  int mFrameCount = 0;
  int mFrameBasePose = -1;
  Sexy::SexyTransform2D mOverlayMatrix;
  Sexy::Color mColorOverride = Sexy::Color::WHITE;
  std::vector<ReanimatorTrackInstance> mTrackInstances;
  int mLoopCount = 0;
  ReanimationHolder *mReanimationHolder = nullptr;
  bool mIsAttachment = false;
  int mRenderOrder = 0;
  Sexy::Color mExtraAdditiveColor = Sexy::Color::WHITE;
  bool mEnableExtraAdditiveDraw = false;
  Sexy::Color mExtraOverlayColor = Sexy::Color::WHITE;
  bool mEnableExtraOverlayDraw = false;
  float mLastFrameTime = -1.0f;
  FilterEffect mFilterEffect = FilterEffect::FILTER_EFFECT_NONE;

  Reanimation();
  Reanimation(const Reanimation &) = delete;
  Reanimation &operator=(const Reanimation &) = delete;
  ~Reanimation();

  void ReanimationInitialize(float theX, float theY, ReanimatorDefinition *theDefinition);
  void ReanimationInitializeType(float theX, float theY, ReanimationType theReanimType);
  void ReanimationDie();
  void Update();
  void Draw(Sexy::Graphics *g);
  void DrawRenderGroup(Sexy::Graphics *g, int theRenderGroup);
  bool DrawTrack(Sexy::Graphics *g, int theTrackIndex, TodTriangleGroup *theTriangleGroup);
  bool DrawTrackWithFrameTime(Sexy::Graphics *g,
                              int theTrackIndex,
                              TodTriangleGroup *theTriangleGroup,
                              ReanimatorFrameTime *theFrameTime,
                              Sexy::Image *theAtlasImage,
                              Sexy::Image *theAtlasWhiteImage);
  struct TrackDraw {
    Sexy::SexyMatrix3 mMatrix{};
    Sexy::Rect mClipRect;
    Sexy::Color mColor;
    std::optional<Sexy::Color> mAdditiveColor;
    std::optional<Sexy::Color> mOverlayColor;
  };
  static void DrawAtlasTrack(Sexy::Graphics *g,
                             TrackDraw &theDraw,
                             TodTriangleGroup *theTriangleGroup,
                             const ReanimAtlasImage &theImage,
                             Sexy::Image *theAtlasImage,
                             Sexy::Image *theAtlasWhiteImage);
  void DrawImageTrack(Sexy::Graphics *g, TrackDraw &theDraw, Sexy::Image *theImage, int theImageFrame) const;
  static void DrawTextTrack(Sexy::Graphics *g, TrackDraw &theDraw, const ReanimatorTransform &theTransform);
  void GetCurrentTransform(int theTrackIndex, ReanimatorTransform *theTransformCurrent);
  void GetTransformAtTime(int theTrackIndex, ReanimatorTransform *theTransform, ReanimatorFrameTime *theFrameTime) const;
  void GetFrameTime(ReanimatorFrameTime *theFrameTime) const;
  int FindTrackIndex(const char *theTrackName) const;
  void AttachToAnotherReanimation(Reanimation *theAttachReanim, const char *theTrackName);
  void GetAttachmentOverlayMatrix(int theTrackIndex, Sexy::SexyTransform2D &theOverlayMatrix);
  void SetFramesForLayer(const char *theTrackName);
  static void MatrixFromTransform(const ReanimatorTransform &theTransform, Sexy::SexyMatrix3 &theMatrix);
  bool TrackExists(const char *theTrackName) const;
  void StartBlend(int theBlendTime);
  void SetShakeOverride(const char *theTrackName, float theShakeAmount);
  void SetPosition(float theX, float theY);
  void OverrideScale(float theScaleX, float theScaleY);
  float GetTrackVelocity(const char *theTrackName) const;
  void SetImageOverride(const char *theTrackName, Sexy::Image *theImage);
  Sexy::Image *GetImageOverride(const char *theTrackName);
  void ShowOnlyTrack(const char *theTrackName);
  void GetTrackMatrix(int theTrackIndex, Sexy::SexyTransform2D &theMatrix);
  void AssignRenderGroupToTrack(const char *theTrackName, int theRenderGroup);
  void AssignRenderGroupToPrefix(const char *theTrackName, int theRenderGroup);
  void PropogateColorToAttachments() const;
  bool ShouldTriggerTimedEvent(float theEventTime) const;
  Sexy::Image *GetCurrentTrackImage(const char *theTrackName);
  AttachEffect *AttachParticleToTrack(const char *theTrackName, TodParticleSystem *theParticleSystem, float thePosX,
                                      float thePosY);
  void GetTrackBasePoseMatrix(int theTrackIndex, Sexy::SexyTransform2D &theBasePosMatrix);
  bool IsTrackShowing(const char *theTrackName) const;
  void SetTruncateDisappearingFrames(const char *theTrackName = nullptr, bool theTruncateDisappearingFrames = false);
  void PlayReanim(const char *theTrackName, ReanimLoopType theLoopType, int theBlendTime, float theAnimRate);
  ReanimatorTrackInstance *GetTrackInstanceByName(const char *theTrackName);
  void GetFramesForLayer(const char *theTrackName, int &theFrameStart, int &theFrameCount) const;
  void UpdateAttacherTrack(int theTrackIndex);
  static void ParseAttacherTrack(const ReanimatorTransform &theTransform, AttacherInfo &theAttacherInfo);
  void AttacherSynchWalkSpeed(int theTrackIndex, Reanimation *theAttachReanim);
  bool IsAnimPlaying(const char *theTrackName) const;
  void SetBasePoseFromAnim(const char *theTrackName);
  static void ReanimBltMatrix(Sexy::Graphics *g, Sexy::Image *theImage, Sexy::SexyMatrix3 &theTransform, const Sexy::Rect &theClipRect,
                              const Sexy::Color &theColor, int theDrawMode, const Sexy::Rect &theSrcRect);
  Reanimation *FindSubReanim(ReanimationType theReanimType);

  void Sync(SaveContext &theContext);
};

class ReanimationHolder {
public:
  DataArray<Reanimation, ReanimationID> mReanimations;

  void InitializeHolder();
  Reanimation *AllocReanimation(float theX, float theY, int theRenderOrder, ReanimationType theReanimationType);
};

void ReanimationCreateAtlas(ReanimatorDefinition *theDefinition, ReanimationType theReanimationType);
void ReanimationPreload(ReanimationType theReanimationType);
void BlendTransform(ReanimatorTransform *theResult, const ReanimatorTransform &theTransform1,
                    const ReanimatorTransform &theTransform2, float theBlendFactor);
