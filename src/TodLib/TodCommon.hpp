#pragma once

#include <cfloat>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <span>
#include <string>
#include <type_traits>

#include "Common/ConstEnums.hpp"
#include "SexyAppFramework/Color.hpp"
#include "SexyAppFramework/Common.hpp"
#include "SexyAppFramework/Graphics.hpp"
#include "SexyAppFramework/Rect.hpp"
#include "SexyAppFramework/ResourceManager.hpp"
#include "SexyAppFramework/SharedImage.hpp"
#include "TodLib/TodDebug.hpp"

class SaveContext;

namespace Sexy {
class Graphics;
class SexyMatrix;
class SexyVector2;
}; // namespace Sexy

inline constexpr uint32_t GPUIMAGEFLAG_SANDING = 0x1000U;
template <typename T>
constexpr auto DegreesToRadians(T theDegrees) noexcept {
  return theDegrees * 0.017453292f;
}

template <typename T>
constexpr auto RadiansToDegrees(T theRadians) noexcept {
  return theRadians * 57.29578f;
}

// #################################################################################################### //

template <typename T>
struct TodWeightedItem {
  T mItem{};
  int mWeight = 0;
};

struct TodWeightedGridArray {
  int mX;
  int mY;
  int mWeight;
};

class TodSmoothArray {
public:
  uintptr_t mItem;
  float mWeight;
  float mLastPicked;
  float mSecondLastPicked;

  void Sync(SaveContext &theContext);
};

template <typename T, size_t N>
std::remove_cv_t<T> TodPickFromArray(std::span<T, N> theArray) {
  TOD_ASSERT(!theArray.empty());
  if (theArray.empty()) {
    return std::remove_cv_t<T>();
  }
  return theArray[Sexy::Rand(static_cast<int>(theArray.size()))];
}

// Picks an item with probability proportional to its weight; falls back to a uniform pick when all weights are 0.
template <typename T>
T *TodPickWeighted(std::span<T> theArray) {
  if (theArray.empty()) {
    return nullptr;
  }

  int aTotalWeight = 0;
  for (const T &anItem : theArray) {
    aTotalWeight += anItem.mWeight;
  }
  TOD_ASSERT(aTotalWeight > 0);

  if (aTotalWeight <= 0) {
    return &theArray[Sexy::Rand(static_cast<int>(theArray.size()))];
  }

  aTotalWeight = Sexy::Rand(aTotalWeight);
  for (T &anItem : theArray) {
    aTotalWeight -= anItem.mWeight;
    if (aTotalWeight < 0) {
      return &anItem;
    }
  }

  TOD_ASSERT(false);
  return &theArray.back();
}

// Returns a default value if there is nothing to pick.
template <typename T>
T TodPickFromWeightedArray(std::span<TodWeightedItem<T>> theArray) {
  const TodWeightedItem<T> *aPick = TodPickWeighted(theArray);
  return aPick != nullptr ? aPick->mItem : T{};
}
TodWeightedGridArray *TodPickFromWeightedGridArray(std::span<TodWeightedGridArray> theArray);
float TodCalcSmoothWeight(float theWeight, float theLastPicked, float theSecondLastPicked);
void TodUpdateSmoothArrayPick(std::span<TodSmoothArray> theArray, int thePickIndex);
uintptr_t TodPickFromSmoothArray(std::span<TodSmoothArray> theArray);

// #################################################################################################### //

class TodResourceManager : public Sexy::ResourceManager {
public:
  using ResourceManager::ResourceManager;

  bool FindFontPath(Sexy::Font *theFont, std::string *thePath);
  bool FindImagePath(Sexy::Image *theImage, std::string *thePath);
  void AddImageToMap(Sexy::SharedImageRef *theImage, const std::string &thePath);
  bool TodLoadNextResource();
  bool TodLoadResources(const std::string &theGroup);
};

bool TodLoadResources(const std::string &theGroup);
bool TodLoadNextResource();
void TodAddImageToMap(Sexy::SharedImageRef *theImage, const std::string &thePath);
bool TodFindImagePath(Sexy::Image *theImage, std::string *thePath);
bool TodFindFontPath(Sexy::Font *theFont, std::string *thePath);

// #################################################################################################### //

float TodCurveQuad(float theTime);
float TodCurveInvQuad(float theTime);
float TodCurveS(float theTime);
float TodCurveInvQuadS(float theTime);
float TodCurveBounce(float theTime);
float TodCurveQuadS(float theTime);
float TodCurveCubic(float theTime);
float TodCurveInvCubic(float theTime);
float TodCurveCubicS(float theTime);
float TodCurvePoly(float theTime, float thePoly);
float TodCurveInvPoly(float theTime, float thePoly);
float TodCurvePolyS(float theTime, float thePoly);
float TodCurveCircle(float theTime);
float TodCurveInvCircle(float theTime);
float TodCurveEvaluate(float theTime, float thePositionStart, float thePositionEnd, TodCurves theCurve);
float TodCurveEvaluateClamped(float theTime, float thePositionStart, float thePositionEnd, TodCurves theCurve);
float TodAnimateCurveFloatTime(float theTimeStart,
                               float theTimeEnd,
                               float theTimeAge,
                               float thePositionStart,
                               float thePositionEnd,
                               TodCurves theCurve);
float TodAnimateCurveFloat(
    int theTimeStart, int theTimeEnd, int theTimeAge, float thePositionStart, float thePositionEnd, TodCurves theCurve);
int TodAnimateCurve(
    int theTimeStart, int theTimeEnd, int theTimeAge, int thePositionStart, int thePositionEnd, TodCurves theCurve);

void TodScaleTransformMatrix(Sexy::SexyMatrix3 &m, float x, float y, float theScaleX, float theScaleY);
void TodScaleRotateTransformMatrix(Sexy::SexyMatrix3 &m, float x, float y, float theRad, float theScaleX, float theScaleY);
void SexyMatrix3ExtractScale(const Sexy::SexyMatrix3 &m, float &theScaleX, float &theScaleY);
void SexyMatrix3Translation(Sexy::SexyMatrix3 &m, float x, float y);
void SexyMatrix3Transpose(const Sexy::SexyMatrix3 &m, Sexy::SexyMatrix3 &r);                            // r = m ^ T
void SexyMatrix3Inverse(const Sexy::SexyMatrix3 &m, Sexy::SexyMatrix3 &r);                              // r = m ^ -1
void SexyMatrix3Multiply(Sexy::SexyMatrix3 &m, const Sexy::SexyMatrix3 &l, const Sexy::SexyMatrix3 &r); // m = l ¡Á r
bool TodIsPointInPolygon(const Sexy::SexyVector2 *thePolygonPoint,
                         int theNumberPolygonPoints,
                         const Sexy::SexyVector2 &theCheckPoint);

void TodDrawString(Sexy::Graphics *g,
                   const std::string &theText,
                   int thePosX,
                   int thePosY,
                   Sexy::Font *theFont,
                   const Sexy::Color &theColor,
                   DrawStringJustification theJustification);
void TodDrawStringMatrix(
    Sexy::Graphics *g, Sexy::Font *theFont, const Sexy::SexyMatrix3 &theMatrix, const std::string &theString, const Sexy::Color &theColor);
void TodDrawImageScaledF(Sexy::Graphics *g, Sexy::Image *theImage, float thePosX, float thePosY, float theScaleX, float theScaleY);
void TodDrawImageCenterScaledF(
    Sexy::Graphics *g, Sexy::Image *theImage, float thePosX, float thePosY, float theScaleX, float theScaleY);
void TodDrawImageCelF(Sexy::Graphics *g, Sexy::Image *theImageStrip, float thePosX, float thePosY, int theCelCol, int theCelRow);
void TodDrawImageCelScaled(Sexy::Graphics *g,
                           Sexy::Image *theImageStrip,
                           int thePosX,
                           int thePosY,
                           int theCelCol,
                           int theCelRow,
                           float theScaleX,
                           float theScaleY);
void TodDrawImageCelScaledF(Sexy::Graphics *g,
                            Sexy::Image *theImageStrip,
                            float thePosX,
                            float thePosY,
                            int theCelCol,
                            int theCelRow,
                            float theScaleX,
                            float theScaleY);
void TodDrawImageCelCenterScaledF(Sexy::Graphics *g, Sexy::Image *theImageStrip, float thePosX, float thePosY, int theCelCol, int theCelRow, float theScaleX, float theScaleY);
void TodBltMatrix(Sexy::Graphics const *g,
                  Sexy::Image *theImage,
                  const Sexy::SexyMatrix3 &theTransform,
                  const Sexy::Rect &theClipRect,
                  const Sexy::Color &theColor,
                  int theDrawMode,
                  const Sexy::Rect &theSrcRect);
void TodMarkImageForSanding(Sexy::Image *theImage);
void TodSandImageIfNeeded(Sexy::Image *theImage);
void FixPixelsOnAlphaEdgeForBlending(Sexy::Image *theImage);
uint32_t AverageNearByPixels(Sexy::Image const *theImage, uint32_t const *thePixel, int x, int y);

std::string TodReplaceString(const std::string &theText,
                             const std::string &theStringToFind,
                             const std::string &theStringToSubstitute);
std::string TodReplaceNumberString(const std::string &theText, const std::string &theStringToFind, int theNumber);

bool TodHasUsedCheatKeys();
bool TodAppCloseRequest();

//====================================================================================================//
int RandRangeInt(int theMin, int theMax);
float RandRangeFloat(float theMin, float theMax);
inline char ClampByte(char theNum, char theMin, char theMax) {
  if (theNum <= theMin) {
    return theMin;
  }
  return theNum >= theMax ? theMax : theNum;
}
inline int ClampInt(int theNum, int theMin, int theMax) {
  if (theNum <= theMin) {
    return theMin;
  }
  return theNum >= theMax ? theMax : theNum;
}
inline float ClampFloat(float theNum, float theMin, float theMax) {
  if (theNum <= theMin) {
    return theMin;
  }
  return theNum >= theMax ? theMax : theNum;
}
inline float Distance2D(float x1, float y1, float x2, float y2) {
  return sqrtf((x2 - x1) * (x2 - x1) + (y2 - y1) * (y2 - y1));
}
inline float FloatLerp(float theStart, float theEnd, float theFactor) {
  return theStart + theFactor * (theEnd - theStart);
}
inline int FloatRoundToInt(float theFloatValue) {
  return static_cast<int>(theFloatValue > 0 ? theFloatValue + 0.5f : theFloatValue - 0.5f);
}
inline bool FloatApproxEqual(float theFloatVal1, float theFloatVal2) {
  return fabsf(theFloatVal1 - theFloatVal2) < FLT_EPSILON;
}

Sexy::Color GetFlashingColor(int theCounter, int theFlashTime);
int ColorComponentMultiply(int theColor1, int theColor2);
Sexy::Color ColorsMultiply(const Sexy::Color &theColor1, const Sexy::Color &theColor2);
Sexy::Color ColorAdd(const Sexy::Color &theColor1, const Sexy::Color &theColor2);

// Bit helpers; the index may be an int or an enumerator naming the bit position.
template <typename T>
  requires std::is_integral_v<T> || std::is_enum_v<T>
constexpr unsigned int BitIndex(T theIdx) noexcept {
  return static_cast<unsigned int>(theIdx);
}

template <typename T>
constexpr unsigned int GetBit(T theIdx) noexcept {
  return 1U << BitIndex(theIdx);
}

template <typename T>
constexpr void SetBit(unsigned int &theNum, T theIdx, bool theValue = true) {
  if (theValue) {
    theNum |= GetBit(theIdx);
  } else {
    theNum &= ~GetBit(theIdx);
  }
}

template <typename T>
constexpr bool TestBit(unsigned int theNum, T theIdx) {
  return (theNum & GetBit(theIdx)) != 0;
}
