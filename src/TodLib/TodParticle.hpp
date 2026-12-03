#pragma once

#include <array>
#include <list>
#include <span>
#include <vector>

#include "Common/ConstEnums.hpp"
#include "SexyAppFramework/Color.hpp"
#include "SexyAppFramework/EnumUtils.hpp"
#include "SexyAppFramework/SexyVector.hpp"
#include "TodLib/DataArray.hpp"
#include "TodLib/TodCommon.hpp"
class SaveContext;

namespace Sexy {
class Image;
class Graphics;
}; // namespace Sexy

inline constexpr unsigned int MAX_PARTICLE_SYSTEM_SIZE = 1024U;
inline constexpr unsigned int MAX_EMITTER_SIZE = 1024U;
inline constexpr unsigned int MAX_PARTICLE_INSTANCE_SIZE = 1024U;
inline constexpr int MAX_PARTICLES_SIZE = 900;
inline constexpr int MAX_PARTICLE_FIELDS = 4;

enum class ParticleFlags : int {
  PARTICLE_RANDOM_LAUNCH_SPIN,
  PARTICLE_ALIGN_LAUNCH_SPIN,
  PARTICLE_ALIGN_TO_PIXELS,
  PARTICLE_SYSTEM_LOOPS,
  PARTICLE_PARTICLE_LOOPS,
  PARTICLE_PARTICLES_DONT_FOLLOW,
  PARTICLE_RANDOM_START_TIME,
  PARTICLE_DIE_IF_OVERLOADED,
  PARTICLE_ADDITIVE,
  PARTICLE_FULLSCREEN,
  PARTICLE_SOFTWARE_ONLY,
  PARTICLE_HARDWARE_ONLY,
};

enum class ParticleFieldType : int {
  FIELD_INVALID,
  FIELD_FRICTION,
  FIELD_ACCELERATION,
  FIELD_ATTRACTOR,
  FIELD_MAX_VELOCITY,
  FIELD_VELOCITY,
  FIELD_POSITION,
  FIELD_SYSTEM_POSITION,
  FIELD_GROUND_CONSTRAINT,
  FIELD_SHAKE,
  FIELD_CIRCLE,
  FIELD_AWAY,
  PARTICLE_FIELD_COUNT,
};

// ################################################################################

// ++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
// <Emitter>                                                         —
//                       ↓←Node→↓                                ↑
//     <SpawnRate>[.5 2] [2.5 4.5],40 [5 10]</SpawnRate>    TodEmitterDefinition
//     ↑←      FloatParameterTrack::mNodes        →↑             ↓
// </Emitter>                                                        —
// ################################################################################

class FloatParameterTrackNode {
public:
  float mTime;
  float mLowValue;
  float mHighValue;
  TodCurves mCurveType;
  TodCurves mDistribution;
};

class FloatParameterTrack {
public:
  FloatParameterTrackNode *mNodes{};
  int mCountNodes{};
};

class ParticleField {
public:
  ParticleFieldType mFieldType{};
  FloatParameterTrack mX;
  FloatParameterTrack mY;
};

class TodEmitterDefinition {
public:
  Sexy::Image *mImage = nullptr;
  int mImageCol = 0;
  int mImageRow = 0;
  int mImageFrames = 0;
  int mAnimated = 0;
  uint32_t mParticleFlags = 0;
  EmitterType mEmitterType{};
  const char *mName = nullptr;
  const char *mOnDuration = nullptr;
  FloatParameterTrack mSystemDuration;
  FloatParameterTrack mCrossFadeDuration;
  FloatParameterTrack mSpawnRate;
  FloatParameterTrack mSpawnMinActive;
  FloatParameterTrack mSpawnMaxActive;
  FloatParameterTrack mSpawnMaxLaunched;
  FloatParameterTrack mEmitterRadius;
  FloatParameterTrack mEmitterOffsetX;
  FloatParameterTrack mEmitterOffsetY;
  FloatParameterTrack mEmitterBoxX;
  FloatParameterTrack mEmitterBoxY;
  FloatParameterTrack mEmitterSkewX;
  FloatParameterTrack mEmitterSkewY;
  FloatParameterTrack mEmitterPath;
  FloatParameterTrack mParticleDuration;
  FloatParameterTrack mLaunchSpeed;
  FloatParameterTrack mLaunchAngle;
  FloatParameterTrack mSystemRed;
  FloatParameterTrack mSystemGreen;
  FloatParameterTrack mSystemBlue;
  FloatParameterTrack mSystemAlpha;
  FloatParameterTrack mSystemBrightness;
  ParticleField *mParticleFields = nullptr;
  int mParticleFieldCount = 0;
  ParticleField *mSystemFields = nullptr;
  int mSystemFieldCount = 0;
  FloatParameterTrack mParticleRed;
  FloatParameterTrack mParticleGreen;
  FloatParameterTrack mParticleBlue;
  FloatParameterTrack mParticleAlpha;
  FloatParameterTrack mParticleBrightness;
  FloatParameterTrack mParticleSpinAngle;
  FloatParameterTrack mParticleSpinSpeed;
  FloatParameterTrack mParticleScale;
  FloatParameterTrack mParticleStretch;
  FloatParameterTrack mCollisionReflect;
  FloatParameterTrack mCollisionSpin;
  FloatParameterTrack mClipTop;
  FloatParameterTrack mClipBottom;
  FloatParameterTrack mClipLeft;
  FloatParameterTrack mClipRight;
  FloatParameterTrack mAnimationRate;
};

class TodParticleDefinition {
public:
  TodEmitterDefinition *mEmitterDefs;
  int mEmitterDefCount;
};

extern std::vector<TodParticleDefinition> gParticleDefArray;

class ParticleParams {
public:
  ParticleEffect mParticleEffect;
  const char *mParticleFileName;
};
extern std::span<ParticleParams> gParticleParamArray;

bool TodParticleLoadADef(TodParticleDefinition *theParticleDef, const char *theParticleFileName);
void TodParticleLoadDefinitions(std::span<ParticleParams> theParticleParams);
void TodParticleFreeDefinitions();

extern Sexy::EnumArray<ParticleParams, ParticleEffect::NUM_PARTICLES> gLawnParticleArray;

enum class ParticleSystemTracks : int {
  TRACK_SPAWN_RATE,
  TRACK_SPAWN_MIN_ACTIVE,
  TRACK_SPAWN_MAX_ACTIVE,
  TRACK_SPAWN_MAX_LAUNCHED,
  TRACK_EMITTER_PATH,
  TRACK_SYSTEM_RED,
  TRACK_SYSTEM_GREEN,
  TRACK_SYSTEM_BLUE,
  TRACK_SYSTEM_ALPHA,
  TRACK_SYSTEM_BRIGHTNESS,
  NUM_SYSTEM_TRACKS,
};

enum class ParticleTracks : int {
  TRACK_PARTICLE_RED,
  TRACK_PARTICLE_GREEN,
  TRACK_PARTICLE_BLUE,
  TRACK_PARTICLE_ALPHA,
  TRACK_PARTICLE_BRIGHTNESS,
  TRACK_PARTICLE_SPIN_SPEED,
  TRACK_PARTICLE_SPIN_ANGLE,
  TRACK_PARTICLE_SCALE,
  TRACK_PARTICLE_STRETCH,
  TRACK_PARTICLE_COLLISION_REFLECT,
  TRACK_PARTICLE_COLLISION_SPIN,
  TRACK_PARTICLE_CLIP_TOP,
  TRACK_PARTICLE_CLIP_BOTTOM,
  TRACK_PARTICLE_CLIP_LEFT,
  TRACK_PARTICLE_CLIP_RIGHT,
  TRACK_PARTICLE_ANIMATION_RATE,
  NUM_PARTICLE_TRACKS,
};

class TodParticleSystem;
class TodParticleEmitter;
class TodParticle;
class TodParticleHolder {
public:
  // Destroyed bottom-up: a dying system still reaches its emitters, and an emitter its particles.
  DataArray<TodParticle, ParticleID> mParticles;
  DataArray<TodParticleEmitter, ParticleEmitterID> mEmitters;
  DataArray<TodParticleSystem, ParticleSystemID> mParticleSystems;

  void InitializeHolder();
  TodParticleSystem *AllocParticleSystemFromDef(float theX,
                                                float theY,
                                                int theRenderOrder,
                                                TodParticleDefinition *theDefinition,
                                                ParticleEffect theParticleEffect);
  TodParticleSystem *AllocParticleSystem(float theX,
                                         float theY,
                                         int theRenderOrder,
                                         ParticleEffect theParticleEffect);
  bool IsOverLoaded() const;
};

class ParticleRenderParams {
public:
  bool mRedIsSet;
  bool mGreenIsSet;
  bool mBlueIsSet;
  bool mAlphaIsSet;
  bool mParticleScaleIsSet;
  bool mParticleStretchIsSet;
  bool mSpinPositionIsSet;
  bool mPositionIsSet;
  float mRed;
  float mGreen;
  float mBlue;
  float mAlpha;
  float mParticleScale;
  float mParticleStretch;
  float mSpinPosition;
  float mPosX;
  float mPosY;
};

class TodParticle {
public:
  unsigned int mPoolId = 0;
  TodParticleEmitter *mParticleEmitter = nullptr;
  int mParticleDuration = 0;
  int mParticleAge = 0;
  float mParticleTimeValue = 0.0f;
  float mParticleLastTimeValue = 0.0f;
  float mAnimationTimeValue = 0.0f;
  Sexy::SexyVector2 mVelocity;
  Sexy::SexyVector2 mPosition;
  int mImageFrame = 0;
  float mSpinPosition = 0.0f;
  float mSpinVelocity = 0.0f;
  ParticleID mCrossFadeParticleID{};
  int mCrossFadeDuration = 0;
  Sexy::EnumArray<float, ParticleTracks::NUM_PARTICLE_TRACKS> mParticleInterp{};
  std::array<std::array<float, 2>, MAX_PARTICLE_FIELDS> mParticleFieldInterp{};

  void Sync(SaveContext &theContext);
};

class TodTriangleGroup;
class TodParticleEmitter {
public:
  unsigned int mPoolId = 0;
  TodEmitterDefinition *mEmitterDef = nullptr;
  TodParticleSystem *mParticleSystem = nullptr;
  std::list<ParticleID> mParticleList;
  float mSpawnAccum = 0.0f;
  Sexy::SexyVector2 mSystemCenter;
  int mParticlesSpawned = 0;
  int mSystemAge = -1;
  int mSystemDuration = 0;
  float mSystemTimeValue = -1.0f;
  float mSystemLastTimeValue = -1.0f;
  bool mDead = false;
  Sexy::Color mColorOverride = Sexy::Color::WHITE;
  bool mExtraAdditiveDrawOverride = false;
  float mScaleOverride = 1.0f;
  Sexy::Image *mImageOverride = nullptr;
  ParticleEmitterID mCrossFadeEmitterID{};
  int mEmitterCrossFadeCountDown = 0;
  int mFrameOverride = -1;
  Sexy::EnumArray<float, ParticleSystemTracks::NUM_SYSTEM_TRACKS> mTrackInterp{};
  std::array<std::array<float, 2>, MAX_PARTICLE_FIELDS> mSystemFieldInterp{};

  void TodEmitterInitialize(float theX,
                            float theY,
                            TodParticleSystem *theSystem,
                            TodEmitterDefinition *theEmitterDef);
  void Update();
  void Draw(Sexy::Graphics *g);
  void SystemMove(float theX, float theY);
  static bool GetRenderParams(TodParticle *theParticle, ParticleRenderParams *theParams);
  void DrawParticle(Sexy::Graphics *g, TodParticle *theParticle, TodTriangleGroup *theTriangleGroup) const;
  void UpdateSpawning();
  bool UpdateParticle(TodParticle *theParticle);
  TodParticle *SpawnParticle(int theIndex, int theSpawnCount);
  bool CrossFadeParticle(TodParticle *theParticle, TodParticleEmitter *theToEmitter);
  void CrossFadeEmitter(TodParticleEmitter *theToEmitter);
  bool CrossFadeParticleToName(TodParticle *theParticle, const char *theEmitterName);
  void DeleteAll();
  void UpdateParticleField(TodParticle *theParticle,
                           ParticleField *theParticleField,
                           float theParticleTimeValue,
                           int theFieldIndex) const;
  void UpdateSystemField(ParticleField *theParticleField, float theParticleTimeValue, int theFieldIndex);
  float SystemTrackEvaluate(FloatParameterTrack &theTrack, ParticleSystemTracks theSystemTrack);
  static float ParticleTrackEvaluate(FloatParameterTrack &theTrack,
                                     TodParticle *theParticle,
                                     ParticleTracks theParticleTrack);
  void DeleteParticle(TodParticle *theParticle);
  void DeleteNonCrossFading();

  void Sync(SaveContext &theContext);
};
float CrossFadeLerp(float theFrom, float theTo, bool theFromIsSet, bool theToIsSet, float theFraction);
void RenderParticle(Sexy::Graphics *g,
                    TodParticle *theParticle,
                    const Sexy::Color &theColor,
                    ParticleRenderParams *theParams,
                    TodTriangleGroup *theTriangleGroup);

class TodParticleSystem {
public:
  unsigned int mPoolId = 0;
  ParticleEffect mEffectType = ParticleEffect::PARTICLE_NONE;
  TodParticleDefinition *mParticleDef = nullptr;
  TodParticleHolder *mParticleHolder = nullptr;
  std::list<ParticleEmitterID> mEmitterList;
  bool mDead = false;
  bool mIsAttachment = false;
  int mRenderOrder = 0;
  bool mDontUpdate = false;

  TodParticleSystem() = default;
  TodParticleSystem(const TodParticleSystem &) = delete;
  TodParticleSystem &operator=(const TodParticleSystem &) = delete;
  ~TodParticleSystem();

  void TodParticleInitializeFromDef(
      float theX, float theY, int theRenderOrder, TodParticleDefinition *theDefinition, ParticleEffect theEffectType);
  void ParticleSystemDie();
  void Update();
  void Draw(Sexy::Graphics *g);
  void SystemMove(float theX, float theY);
  void OverrideColor(const char *theEmitterName, const Sexy::Color &theColor);
  void OverrideExtraAdditiveDraw(const char *theEmitterName, bool theEnableExtraAdditiveDraw);
  void OverrideImage(const char *theEmitterName, Sexy::Image *theImage);
  void OverrideFrame(const char *theEmitterName, int theFrame);
  void OverrideScale(const char *theEmitterName, float theScale);
  void CrossFade(const char *theEmitterName);
  TodParticleEmitter *FindEmitterByName(const char *theEmitterName);
  TodEmitterDefinition *FindEmitterDefByName(const char *theEmitterName) const;

  void Sync(SaveContext &theContext);
};
