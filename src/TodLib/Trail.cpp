#include "TodLib/Trail.hpp"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <format>
#include <span>
#include <vector>

#include <glm/geometric.hpp>

#include "SexyAppFramework/Color.hpp"
#include "SexyAppFramework/EnumUtils.hpp"
#include "SexyAppFramework/Graphics.hpp"
#include "SexyAppFramework/TriVertex.hpp"
#include "TodLib/Definition.hpp"
#include "TodLib/TodCommon.hpp"
#include "TodLib/TodDebug.hpp"

using namespace Sexy;

std::vector<TrailDefinition> gTrailDefArray;
std::span<TrailParams> gTrailParamArray;

Sexy::EnumArray<TrailParams, TrailType::NUM_TRAILS> gLawnTrailArray = {{{{TrailType::TRAIL_ICE, "particles/IceTrail.trail"}}}};

bool TrailLoadADef(TrailDefinition *theTrailDef, const char *theTrailFileName) {
  TodHesitationBracket const aHesitation("Load Trail '{}'", theTrailFileName);

  if (!DefinitionLoadXML(theTrailFileName, &TRAIL_DEF_MAP, theTrailDef)) {
    return false;
  }

  FloatTrackSetDefault(theTrailDef->mWidthOverLength, 1.0f);
  FloatTrackSetDefault(theTrailDef->mWidthOverTime, 1.0f);
  FloatTrackSetDefault(theTrailDef->mTrailDuration, 100.0f);
  FloatTrackSetDefault(theTrailDef->mAlphaOverLength, 1.0f);
  FloatTrackSetDefault(theTrailDef->mAlphaOverTime, 1.0f);
  return true;
}

void TrailLoadDefinitions(std::span<TrailParams> theTrailParams) {
  TodHesitationBracket const aHesitation("TrailLoadDefinitions");
  TOD_ASSERT(gTrailParamArray.empty() && gTrailDefArray.empty());

  gTrailParamArray = theTrailParams;
  gTrailDefArray.resize(theTrailParams.size());

  for (size_t i = 0; i < gTrailParamArray.size(); i++) {
    const TrailParams &aTrailParams = gTrailParamArray[i];
    TOD_ASSERT(aTrailParams.mTrailType == static_cast<TrailType>(i));
    if (!TrailLoadADef(&gTrailDefArray[i], aTrailParams.mTrailFileName)) {
      std::string aBuf;
      aBuf = std::format("Failed to load trail '{}'", aTrailParams.mTrailFileName);
      TodErrorMessageBox(aBuf, "[TodLib] - Trail Error");
    }
  }
}

void TrailFreeDefinitions() {
  for (TrailDefinition &aDef : gTrailDefArray) {
    DefinitionFreeMap(&TRAIL_DEF_MAP, &aDef);
  }
  gTrailDefArray.clear();
  gTrailParamArray = {};
}

Trail::Trail() {
  for (int i = 0; i < 4; i++) {
    mTrailInterp[i] = RandRangeFloat(0.0f, 1.0f);
  }
}

void Trail::AddPoint(float x, float y) {
  if (mDefinition == nullptr) {
    return;
  }
  int const aMaxPoints = ClampInt(mDefinition->mMaxPoints, 2, 20);
  mNumTrailPoints = ClampInt(mNumTrailPoints, 0, aMaxPoints);

  if (mNumTrailPoints > 0) {
    TrailPoint const &aPoint = mTrailPoints[mNumTrailPoints - 1];
    float const aDx = x - aPoint.mPos.x;
    float const aDy = y - aPoint.mPos.y;
    float const aMinDist = mDefinition->mMinPointDistance;
    if (aDx * aDx + aDy * aDy < aMinDist * aMinDist) {
      return;
    }
  }

  if (mNumTrailPoints >= aMaxPoints) {
    std::shift_left(mTrailPoints.begin(), mTrailPoints.begin() + mNumTrailPoints, 1);
    mNumTrailPoints--;
  }

  TrailPoint &aNewPoint = mTrailPoints[mNumTrailPoints];
  aNewPoint.mPos.x = x;
  aNewPoint.mPos.y = y;
  mNumTrailPoints++;
}

void Trail::Update() {
  mTrailAge++;
  if (mTrailAge >= mTrailDuration) {
    if (TestBit(mDefinition->mTrailFlags, static_cast<int>(TrailFlags::TRAIL_FLAG_LOOPS))) {
      mTrailAge = 0;
    } else {
      mDead = true;
    }
  }
}

bool Trail::GetNormalAtPoint(int theIndex, glm::vec2 &theNormal) {
  if (mNumTrailPoints < 2 || theIndex < 0 || theIndex >= mNumTrailPoints) {
    return false;
  }

  glm::vec2 aDirection;
  if (theIndex == 0) {
    glm::vec2 const aToNext = mTrailPoints[theIndex + 1].mPos - mTrailPoints[theIndex].mPos;
    aDirection = {-aToNext.y, aToNext.x};
  } else if (theIndex == mNumTrailPoints - 1) {
    glm::vec2 const aFromPrev = mTrailPoints[theIndex].mPos - mTrailPoints[theIndex - 1].mPos;
    aDirection = {-aFromPrev.y, aFromPrev.x};
  } else {
    glm::vec2 const aToNext = mTrailPoints[theIndex + 1].mPos - mTrailPoints[theIndex].mPos;
    glm::vec2 const aToPrev = mTrailPoints[theIndex - 1].mPos - mTrailPoints[theIndex].mPos;
    aDirection = TodNormalizeVector(aToNext) + TodNormalizeVector(aToPrev);
  }

  float const aMag = glm::length(aDirection);
  if (FloatApproxEqual(aMag, 0.0f)) {
    return false;
  }

  theNormal = aDirection / aMag;
  return true;
}

void Trail::Draw(Graphics *g) {
  if (mDead || mDefinition == nullptr || mNumTrailPoints < 2) {
    return;
  }

  float const aTimeValue = (mTrailDuration > 1) ? (mTrailAge / static_cast<float>(mTrailDuration - 1)) : 0.0f;
  int const aMaxTriangles = (mNumTrailPoints - 1) * 2;
  TOD_ASSERT(aMaxTriangles <= MAX_TRAIL_TRIANGLES);

  float const aWidthOverTime =
      FloatTrackEvaluate(mDefinition->mWidthOverTime, aTimeValue, mTrailInterp[static_cast<int>(TrailTracks::TRACK_WIDTH_OVER_TIME)]);
  float const aAlphaOverTime = FloatTrackEvaluate(
      mDefinition->mAlphaOverTime, aTimeValue, mTrailInterp[static_cast<int>(TrailTracks::TRACK_ALPHA_OVER_TIME)]);
  float const aInvSegments = 1.0f / static_cast<float>(mNumTrailPoints - 1);

  std::array<std::array<TriVertex, 3>, MAX_TRAIL_TRIANGLES> aVertArray;
  int aWrittenTriangles = 0;

  bool aHavePrev = false;
  glm::vec2 aNormalPrev;
  float aWidthCur = 0.0f;
  uint32_t aColorCurInt = 0;

  for (int i = 0; i < mNumTrailPoints - 1 && aWrittenTriangles + 2 <= MAX_TRAIL_TRIANGLES; i++) {
    float const aUCur = 1.0f - i * aInvSegments;
    float const aUNext = 1.0f - (i + 1) * aInvSegments;

    if (!aHavePrev) {
      if (!GetNormalAtPoint(i, aNormalPrev)) {
        continue;
      }
      aHavePrev = true;
      aWidthCur = FloatTrackEvaluate(mDefinition->mWidthOverLength, aUCur,
                                     mTrailInterp[static_cast<int>(TrailTracks::TRACK_WIDTH_OVER_LENGTH)]) *
                  aWidthOverTime;
      float const aAlphaOverLengthCur = FloatTrackEvaluate(mDefinition->mAlphaOverLength, aUCur,
                                                           mTrailInterp[static_cast<int>(TrailTracks::TRACK_ALPHA_OVER_LENGTH)]);
      Sexy::Color aColorCur = mColorOverride;
      aColorCur.mAlpha = ClampInt(FloatRoundToInt(aAlphaOverLengthCur * aAlphaOverTime * mColorOverride.mAlpha), 0, 255);
      aColorCurInt = aColorCur.ToInt();
    }

    glm::vec2 aNormalNext;
    glm::vec2 const aNormalCur = aNormalPrev;
    if (!GetNormalAtPoint(i + 1, aNormalNext)) {
      aNormalNext = aNormalPrev;
    } else {
      aNormalPrev = aNormalNext;
    }

    float const aWidthNext = FloatTrackEvaluate(mDefinition->mWidthOverLength, aUNext,
                                                mTrailInterp[static_cast<int>(TrailTracks::TRACK_WIDTH_OVER_LENGTH)]) *
                             aWidthOverTime;
    float const aAlphaOverLengthNext = FloatTrackEvaluate(mDefinition->mAlphaOverLength, aUNext,
                                                          mTrailInterp[static_cast<int>(TrailTracks::TRACK_ALPHA_OVER_LENGTH)]);
    Sexy::Color aColorNext = mColorOverride;
    aColorNext.mAlpha =
        ClampInt(FloatRoundToInt(aAlphaOverLengthNext * aAlphaOverTime * mColorOverride.mAlpha), 0, 255);
    uint32_t const aColorNextInt = aColorNext.ToInt();

    TrailPoint const &aPointCur = mTrailPoints[i];
    TrailPoint const &aPointNext = mTrailPoints[i + 1];

    float const aCurCenterX = mTrailCenter.x + aPointCur.mPos.x;
    float const aCurCenterY = mTrailCenter.y + aPointCur.mPos.y;
    float const aCurOffX = aNormalCur.x * aWidthCur;
    float const aCurOffY = aNormalCur.y * aWidthCur;

    float const aNextCenterX = mTrailCenter.x + aPointNext.mPos.x;
    float const aNextCenterY = mTrailCenter.y + aPointNext.mPos.y;
    float const aNextOffX = aNormalNext.x * aWidthNext;
    float const aNextOffY = aNormalNext.y * aWidthNext;

    int const aVertCur = aWrittenTriangles;
    int const aVertNext = aVertCur + 1;
    aWrittenTriangles += 2;

    aVertArray[aVertCur][0] = TriVertex(aCurCenterX + aCurOffX, aCurCenterY + aCurOffY, aUCur, 1.0f, aColorCurInt);
    aVertArray[aVertCur][1] = TriVertex(aCurCenterX - aCurOffX, aCurCenterY - aCurOffY, aUCur, 0.0f, aColorCurInt);
    aVertArray[aVertCur][2] =
        TriVertex(aNextCenterX + aNextOffX, aNextCenterY + aNextOffY, aUNext, 1.0f, aColorNextInt);
    aVertArray[aVertNext][0] = aVertArray[aVertCur][2];
    aVertArray[aVertNext][1] = aVertArray[aVertCur][1];
    aVertArray[aVertNext][2] =
        TriVertex(aNextCenterX - aNextOffX, aNextCenterY - aNextOffY, aUNext, 0.0f, aColorNextInt);

    aWidthCur = aWidthNext;
    aColorCurInt = aColorNextInt;
  }

  if (aWrittenTriangles > 0) {
    g->DrawTrianglesTex(mDefinition->mImage, std::span(aVertArray).first(aWrittenTriangles));
  }
}

void TrailHolder::InitializeHolder() {
  mTrails.DataArrayInitialize(MAX_TRAIL_SIZE, "trails");
}

Trail *TrailHolder::AllocTrail(int theRenderOrder, TrailType theTrailType) {
  TOD_ASSERT((int)theTrailType >= 0 && (int)theTrailType < static_cast<int>(gTrailDefArray.size()));
  if (static_cast<int>(theTrailType) < 0 || static_cast<int>(theTrailType) >= static_cast<int>(gTrailDefArray.size()) || gTrailDefArray.empty()) {
    return nullptr;
  }
  return AllocTrailFromDef(theRenderOrder, &gTrailDefArray[static_cast<int>(theTrailType)]);
}

Trail *TrailHolder::AllocTrailFromDef(int theRenderOrder, TrailDefinition *theDefinition) {
  if (mTrails.mSize == mTrails.mMaxSize) {
    return nullptr;
  }

  Trail *aTrail = mTrails.DataArrayAlloc();
  if (aTrail == nullptr) {
    return nullptr;
  }
  aTrail->mTrailHolder = this;
  aTrail->mDefinition = theDefinition;
  aTrail->mRenderOrder = theRenderOrder;

  float const aDurationInterp = RandRangeFloat(0.0f, 1.0f);
  aTrail->mTrailDuration = static_cast<int>(FloatTrackEvaluate(aTrail->mDefinition->mTrailDuration, 0.0f, aDurationInterp));
  return aTrail;
}