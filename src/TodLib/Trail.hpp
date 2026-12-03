#pragma once

#include <array>
#include <span>
#include <vector>

#include "SexyAppFramework/Color.hpp"
#include "SexyAppFramework/EnumUtils.hpp"
#include "SexyAppFramework/SexyVector.hpp"
#include "TodLib/DataArray.hpp"
#include "TodLib/TodParticle.hpp"

class SaveContext;

inline constexpr unsigned int MAX_TRAIL_SIZE = 1024U;
inline constexpr int MAX_TRAIL_TRIANGLES = 38;

enum class TrailType : int {
  TRAIL_NONE = -1,
  TRAIL_ICE,
  NUM_TRAILS,
};

enum class TrailTracks : int {
  TRACK_WIDTH_OVER_LENGTH,
  TRACK_WIDTH_OVER_TIME,
  TRACK_ALPHA_OVER_LENGTH,
  TRACK_ALPHA_OVER_TIME,
  NUM_TRAIL_TRACKS,
};

enum class TrailFlags : int {
  TRAIL_FLAG_LOOPS = 0,
};

class TrailParams {
public:
  TrailType mTrailType;
  const char *mTrailFileName;
};

extern std::span<TrailParams> gTrailParamArray;

extern Sexy::EnumArray<TrailParams, TrailType::NUM_TRAILS> gLawnTrailArray;

class TrailDefinition {
public:
  Sexy::Image *mImage = nullptr;
  int mMaxPoints = 2;
  float mMinPointDistance = 1.0f;
  uint32_t mTrailFlags = 0U;
  FloatParameterTrack mTrailDuration;
  FloatParameterTrack mWidthOverLength;
  FloatParameterTrack mWidthOverTime;
  FloatParameterTrack mAlphaOverLength;
  FloatParameterTrack mAlphaOverTime;
};
bool TrailLoadADef(TrailDefinition *theTrailDef, const char *theTrailFileName);
void TrailLoadDefinitions(std::span<TrailParams> theTrailParams);
void TrailFreeDefinitions();

extern std::vector<TrailDefinition> gTrailDefArray;

// #################################################################################################### //

class TrailPoint {
public:
  Sexy::SexyVector2 mPos;

  void Sync(SaveContext &theContext);
};

class TrailHolder;

class Trail {
public:
  unsigned int mPoolId = 0;
  std::array<TrailPoint, 20> mTrailPoints;
  int mNumTrailPoints = 0;
  bool mDead = false;
  int mRenderOrder = 0;
  int mTrailAge = 0;
  int mTrailDuration = 0;
  TrailDefinition *mDefinition = nullptr;
  TrailHolder *mTrailHolder = nullptr;
  std::array<float, 4> mTrailInterp{};
  Sexy::SexyVector2 mTrailCenter;
  bool mIsAttachment = false;
  Sexy::Color mColorOverride = Sexy::Color::WHITE;

  Trail();

  void Update();
  void Draw(Sexy::Graphics *g);
  void AddPoint(float x, float y);
  bool GetNormalAtPoint(int theIndex, Sexy::SexyVector2 &theNormal);

  void Sync(SaveContext &theContext);
};

class TrailHolder {
public:
  DataArray<Trail> mTrails;

  void InitializeHolder();
  Trail *AllocTrail(int theRenderOrder, TrailType theTrailType);
  Trail *AllocTrailFromDef(int theRenderOrder, TrailDefinition *theDefinition);
};
