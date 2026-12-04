#include "TodLib/TodCommon.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <format>
#include <numbers>
#include <span>
#include <string>

#include "Common/ConstEnums.hpp"
#include "Common/Resources.hpp"
#include "LawnApp.hpp"
#include "SexyAppFramework/Color.hpp"
#include "SexyAppFramework/Common.hpp"
#include "SexyAppFramework/Font.hpp"
#include "SexyAppFramework/Graphics.hpp"
#include "SexyAppFramework/Image.hpp"
#include "SexyAppFramework/ImageFont.hpp"
#include "SexyAppFramework/PerfTimer.hpp"
#include "SexyAppFramework/Rect.hpp"
#include "SexyAppFramework/RenderCommand.hpp"
#include "SexyAppFramework/Renderer.hpp"
#include "SexyAppFramework/SexyAppBase.hpp"
#include "SexyAppFramework/SexyMatrix.hpp"
#include "SexyAppFramework/SharedImage.hpp"
#include "SexyAppFramework/UnicodeText.hpp"
#include "TodLib/TodDebug.hpp"
#include "TodLib/TodStringFile.hpp"

using namespace Sexy;

bool TodHasUsedCheatKeys() {
  return false;
}

bool TodAppCloseRequest() {
  return false;
}

TodWeightedGridArray *TodPickFromWeightedGridArray(std::span<TodWeightedGridArray> theArray) {
  return TodPickWeighted(theArray);
}

float TodCalcSmoothWeight(float theWeight, float theLastPicked, float theSecondLastPicked) {
  if (theWeight < 1E-6f) {
    return 0.0f;
  }

  float const aExpectedLength1 = 1.0f / theWeight;
  float const aExpectedLength2 = aExpectedLength1 * 2.0f;
  float const aAdvancedLength1 = theLastPicked + 1.0f - aExpectedLength1;
  float const aAdvancedLength2 = theSecondLastPicked + 1.0f - aExpectedLength2;
  float const aFactor1 = 1.0f + aAdvancedLength1 / aExpectedLength1 * 2.0f;
  float const aFactor2 = 1.0f + aAdvancedLength2 / aExpectedLength2 * 2.0f;
  float const aFactorFinal = ClampFloat(aFactor1 * 0.75f + aFactor2 * 0.25f, 0.01f, 100.0f);
  return theWeight * aFactorFinal;
}

uintptr_t TodPickFromSmoothArray(std::span<TodSmoothArray> theArray) {
  if (theArray.empty()) {
    return 0;
  }

  float aTotalWeight = 0.0f;
  for (const TodSmoothArray &anItem : theArray) {
    aTotalWeight += anItem.mWeight;
  }
  TOD_ASSERT(aTotalWeight > 0.0f);

  float const aNormalizeFactor = 1.0f / aTotalWeight;
  float aTotalAdjustedWeight = 0.0f;
  for (const TodSmoothArray &anItem : theArray) {
    aTotalAdjustedWeight +=
        TodCalcSmoothWeight(anItem.mWeight * aNormalizeFactor, anItem.mLastPicked, anItem.mSecondLastPicked);
  }
  TOD_ASSERT(aTotalAdjustedWeight > 0.0f);

  float const aRandWeight = Rand(aTotalAdjustedWeight);
  float aAccumulatedWeight = 0.0f;
  int aPick = 0;
  for (int const aLast = static_cast<int>(theArray.size()) - 1; aPick < aLast; aPick++) {
    const TodSmoothArray &anItem = theArray[aPick];
    aAccumulatedWeight +=
        TodCalcSmoothWeight(anItem.mWeight * aNormalizeFactor, anItem.mLastPicked, anItem.mSecondLastPicked);
    if (aRandWeight <= aAccumulatedWeight) {
      break;
    }
  }

  TodUpdateSmoothArrayPick(theArray, aPick);
  return theArray[aPick].mItem;
}

void TodUpdateSmoothArrayPick(std::span<TodSmoothArray> theArray, int thePickIndex) {
  if (thePickIndex < 0 || thePickIndex >= static_cast<int>(theArray.size())) {
    return;
  }

  for (TodSmoothArray &anItem : theArray) {
    if (anItem.mWeight > 0.0f) {
      anItem.mLastPicked += 1.0f;
      anItem.mSecondLastPicked += 1.0f;
    }
  }

  theArray[thePickIndex].mSecondLastPicked = theArray[thePickIndex].mLastPicked;
  theArray[thePickIndex].mLastPicked = 0.0f;
}

float TodCurveQuad(float theTime) {
  return theTime * theTime;
}

float TodCurveInvQuad(float theTime) {
  return 2 * theTime - theTime * theTime;
}

float TodCurveS(float theTime) {
  return 3 * theTime * theTime - 2 * theTime * theTime * theTime;
}

float TodCurveInvQuadS(float theTime) {
  if (theTime <= 0.5f) {
    return TodCurveInvQuad(theTime * 2.0f) * 0.5f;
  }
  return TodCurveQuad((theTime - 0.5f) * 2.0f) * 0.5f + 0.5f;
}

float TodCurveBounce(float theTime) {
  return 1.0f - fabsf(2.0f * theTime - 1.0f);
}

float TodCurveQuadS(float theTime) {
  if (theTime <= 0.5f) {
    return TodCurveQuad(theTime * 2.0f) * 0.5f;
  }
  return TodCurveInvQuad((theTime - 0.5f) * 2.0f) * 0.5f + 0.5f;
}

float TodCurveCubic(float theTime) {
  return theTime * theTime * theTime;
}

float TodCurveInvCubic(float theTime) {
  return (theTime - 1.0f) * (theTime - 1.0f) * (theTime - 1.0f) + 1.0f;
}

float TodCurveCubicS(float theTime) {
  if (theTime <= 0.5f) {
    return TodCurveCubic(theTime * 2.0f) * 0.5f;
  }
  return TodCurveInvCubic((theTime - 0.5f) * 2.0f) * 0.5f + 0.5f;
}

float TodCurvePoly(float theTime, float thePoly) {
  return powf(theTime, thePoly);
}

float TodCurveInvPoly(float theTime, float thePoly) {
  return powf(theTime - 1.0f, thePoly) + 1.0f;
}

float TodCurvePolyS(float theTime, float thePoly) {
  if (theTime <= 0.5f) {
    return TodCurvePoly(theTime * 2.0f, thePoly) * 0.5f;
  }
  return TodCurveInvPoly((theTime - 0.5f) * 2.0f, thePoly) * 0.5f + 0.5f;
}

float TodCurveCircle(float theTime) {
  if (theTime > 1.0f - 1E-6f) {
    return 1.0f;
  }
  return 1.0f - sqrtf(1.0f - theTime * theTime);
}

float TodCurveInvCircle(float theTime) {
  if (theTime < 1E-06f) {
    return 0.0f;
  }
  return sqrtf(1.0f - (theTime - 1.0f) * (theTime - 1.0f));
}

float TodCurveEvaluate(float theTime, float thePositionStart, float thePositionEnd, TodCurves theCurve) {
  float aWarpedTime = 0.0f;
  switch (theCurve) {
  case TodCurves::CURVE_CONSTANT:
    aWarpedTime = 0;
    break;
  case TodCurves::CURVE_LINEAR:
    aWarpedTime = theTime;
    break;
  case TodCurves::CURVE_EASE_IN:
    aWarpedTime = TodCurveQuad(theTime);
    break;
  case TodCurves::CURVE_EASE_OUT:
    aWarpedTime = TodCurveInvQuad(theTime);
    break;
  case TodCurves::CURVE_EASE_IN_OUT:
    aWarpedTime = TodCurveS(TodCurveS(theTime));
    break;
  case TodCurves::CURVE_EASE_IN_OUT_WEAK:
    aWarpedTime = TodCurveS(theTime);
    break;
  case TodCurves::CURVE_FAST_IN_OUT:
    aWarpedTime = TodCurveInvQuadS(TodCurveInvQuadS(theTime));
    break;
  case TodCurves::CURVE_FAST_IN_OUT_WEAK:
    aWarpedTime = TodCurveInvQuadS(theTime);
    break;
  case TodCurves::CURVE_BOUNCE:
    aWarpedTime = TodCurveBounce(theTime);
    break;
  case TodCurves::CURVE_BOUNCE_FAST_MIDDLE:
    aWarpedTime = TodCurveQuad(TodCurveBounce(theTime));
    break;
  case TodCurves::CURVE_BOUNCE_SLOW_MIDDLE:
    aWarpedTime = TodCurveInvQuad(TodCurveBounce(theTime));
    break;
  case TodCurves::CURVE_SIN_WAVE:
    aWarpedTime = sinf(2.0f * std::numbers::pi_v<float> * theTime);
    break;
  case TodCurves::CURVE_EASE_SIN_WAVE:
    aWarpedTime = sinf(2.0f * std::numbers::pi_v<float> * TodCurveS(theTime));
    break;
  default:
    TOD_ASSERT(false);
    break;
  }
  return (thePositionEnd - thePositionStart) * aWarpedTime + thePositionStart;
}

float TodCurveEvaluateClamped(float theTime, float thePositionStart, float thePositionEnd, TodCurves theCurve) {
  if (theTime <= 0.0f) {
    return thePositionStart;
  }

  if (theTime >= 1.0f) {
    if (theCurve == TodCurves::CURVE_BOUNCE || theCurve == TodCurves::CURVE_BOUNCE_FAST_MIDDLE ||
        theCurve == TodCurves::CURVE_BOUNCE_SLOW_MIDDLE || theCurve == TodCurves::CURVE_SIN_WAVE ||
        theCurve == TodCurves::CURVE_EASE_SIN_WAVE) {
      return thePositionStart;
    }
    return thePositionEnd;
  }

  return TodCurveEvaluate(theTime, thePositionStart, thePositionEnd, theCurve);
}

float TodAnimateCurveFloatTime(float theTimeStart, float theTimeEnd, float theTimeAge, float thePositionStart,
                               float thePositionEnd, TodCurves theCurve) {
  float const aWarpedAge = (theTimeAge - theTimeStart) / (theTimeEnd - theTimeStart);
  return TodCurveEvaluateClamped(aWarpedAge, thePositionStart, thePositionEnd, theCurve);
}

float TodAnimateCurveFloat(int theTimeStart, int theTimeEnd, int theTimeAge, float thePositionStart,
                           float thePositionEnd, TodCurves theCurve) {

  float const aWarpedAge = (theTimeAge - theTimeStart) / static_cast<float>(theTimeEnd - theTimeStart);
  return TodCurveEvaluateClamped(aWarpedAge, thePositionStart, thePositionEnd, theCurve);
}

int TodAnimateCurve(int theTimeStart, int theTimeEnd, int theTimeAge, int thePositionStart, int thePositionEnd,
                    TodCurves theCurve) {
  return FloatRoundToInt(
      TodAnimateCurveFloat(theTimeStart, theTimeEnd, theTimeAge, thePositionStart, thePositionEnd, theCurve));
}

int RandRangeInt(int theMin, int theMax) {
  TOD_ASSERT(theMin <= theMax);
  return Rand(theMax - theMin + 1) + theMin;
}

float RandRangeFloat(float theMin, float theMax) {
  TOD_ASSERT(theMin <= theMax);
  return Rand(theMax - theMin) + theMin;
}

void TodDrawString(Graphics *g, const std::string &theText, int thePosX, int thePosY, Font *theFont,
                   const Color &theColor, DrawStringJustification theJustification) {
  std::string const aFinalString = TodStringTranslate(theText);

  int aPosX = thePosX;
  if (theJustification == DrawStringJustification::DS_ALIGN_RIGHT ||
      theJustification == DrawStringJustification::DS_ALIGN_RIGHT_VERTICAL_MIDDLE) {
    aPosX -= theFont->StringWidth(aFinalString);
  } else if (theJustification == DrawStringJustification::DS_ALIGN_CENTER ||
             theJustification == DrawStringJustification::DS_ALIGN_CENTER_VERTICAL_MIDDLE) {
    aPosX -= theFont->StringWidth(aFinalString) / 2;
  }

  theFont->DrawString(g, aPosX, thePosY, aFinalString, theColor, g->mClipRect);
}

void TodDrawImageCelScaled(Graphics *g, Image *theImageStrip, int thePosX, int thePosY, int theCelCol, int theCelRow,
                           float theScaleX, float theScaleY) {
  TOD_ASSERT(theCelCol >= 0 && theCelCol < theImageStrip->mNumCols);
  TOD_ASSERT(theCelRow >= 0 && theCelRow < theImageStrip->mNumRows);
  if (theCelCol < 0 || theCelCol >= theImageStrip->mNumCols || theCelRow < 0 || theCelRow >= theImageStrip->mNumRows) {
    return;
  }

  int const aCelWidth = theImageStrip->GetCelWidth();
  int const aCelHeight = theImageStrip->GetCelHeight();
  Rect const aSrcRect(aCelWidth * theCelCol, aCelHeight * theCelRow, aCelWidth, aCelHeight);
  Rect const aDestRect(thePosX, thePosY, FloatRoundToInt(aCelWidth * theScaleX), FloatRoundToInt(aCelHeight * theScaleY));
  g->DrawImage(theImageStrip, aDestRect, aSrcRect);
}

namespace {
RenderCommandList gDrawStringMatrixRenderCommandList;
}
void TodDrawStringMatrix(Graphics *g, Font *theFont,
                         const SexyMatrix3 &theMatrix, const std::string &theString,
                         const Color &theColor) {
  std::string aFinalString = TodStringTranslate(theString);
  if (gSexyAppBase->mUnicodeText && theFont && theFont->NeedsUnicodeLayout(aFinalString)) {
    const auto aLayout = gSexyAppBase->mUnicodeText->Layout(
        aFinalString, theFont->GetUnicodeOptions(), true);
    if (aLayout.mImage) {
      const Rect aSrc(0, 0, aLayout.mInk.mWidth, aLayout.mInk.mHeight);
      SexyTransform2D aTransform;
      SexyMatrix3Translation(aTransform, aLayout.mInk.mX + aSrc.mWidth * 0.5f,
                             aLayout.mInk.mY - aLayout.mBaseline + aSrc.mHeight * 0.5f);
      SexyMatrix3Multiply(aTransform, theMatrix, aTransform);
      TodBltMatrix(g, aLayout.mImage, aTransform, g->mClipRect, theColor, g->GetDrawMode(), aSrc);
    }
    return;
  }
  gDrawStringMatrixRenderCommandList.Clear();

  auto *aFont = dynamic_cast<ImageFont *>(theFont);
  if (aFont == nullptr || !aFont->mFontData->mInitialized) {
    return;
  }

  aFont->Prepare();
  int aCurXPos = 0;
  auto it = aFinalString.begin();
  auto const end = aFinalString.end();
  while (it != end) {
    uint32_t const aCodepoint = utf8::next(it, end);

    SexyChar const aChar = aFont->GetMappedChar(aCodepoint);
    SexyChar aNextChar = '\0';
    auto aCopy = it;
    if (aCopy != end) {
      uint32_t const aNextPoint = utf8::next(aCopy, end);

      aNextChar = aFont->GetMappedChar(aNextPoint);
    }

    int aMaxXPos = aCurXPos;
    for (const auto &aKernLayer : aFont->mActiveLayerList) {
      FontLayer *aLayer = aKernLayer.mBaseFontLayer;
      CharData *aCharData = aLayer->GetCharData(aChar);
      int aKern = 0;
      if (aNextChar != '\0') {
        auto const aKernPos = aCharData->mKerningOffsets.find(aNextChar);
        if (aKernPos != aCharData->mKerningOffsets.end()) {
          aKern = aKernPos->second;
        }
      }
      const int anImageX = aCharData->mOffset.mX + aLayer->mOffset.mX + aCurXPos;
      const int anImageY = aCharData->mOffset.mY + aLayer->mOffset.mY - aLayer->mAscent;
      const int aSpacing = (aNextChar == '\0') ? 0 : (aLayer->mSpacing + aKern);

      Color aColor;
      aColor.mRed = std::min(aLayer->mColorAdd.mRed + theColor.mRed * aLayer->mColorMult.mRed / 255, 255);
      aColor.mGreen = std::min(aLayer->mColorAdd.mGreen + theColor.mGreen * aLayer->mColorMult.mGreen / 255, 255);
      aColor.mBlue = std::min(aLayer->mColorAdd.mBlue + theColor.mBlue * aLayer->mColorMult.mBlue / 255, 255);
      aColor.mAlpha = std::min(aLayer->mColorAdd.mAlpha + theColor.mAlpha * aLayer->mColorMult.mAlpha / 255, 255);
      int const anOrder = aCharData->mOrder + aLayer->mBaseOrder;

      auto const aRectItr = aKernLayer.mCharImageRects.find(aChar);
      if (aRectItr != aKernLayer.mCharImageRects.end() && aRectItr->second.mWidth > 0 &&
          aRectItr->second.mHeight > 0) {
        RenderCommand *aRenderCommand = gDrawStringMatrixRenderCommandList.PushWithOrder(anOrder);
        if (!aRenderCommand) {
          break;
        }
        aRenderCommand->mImage = aKernLayer.mImage;
        aRenderCommand->mColor = aColor;
        aRenderCommand->mDestX = anImageX;
        aRenderCommand->mDestY = anImageY;
        aRenderCommand->mSrc = aRectItr->second;
        aRenderCommand->mMode = aLayer->mDrawMode;
      }

      aMaxXPos = std::max(aMaxXPos, aCurXPos + aSpacing + aCharData->mWidth);
    }

    aCurXPos = aMaxXPos;
  }

  for (const auto &aCommand : gDrawStringMatrixRenderCommandList) {
    int const aDrawMode = aCommand.mMode == -1 ? g->GetDrawMode() : aCommand.mMode;
    if (aCommand.mImage) {
      const Rect &aSrcRect = aCommand.mSrc;
      SexyTransform2D aTransform;
      float const aPosX = aSrcRect.mWidth * 0.5f + aCommand.mDestX;
      float const aPosY = aSrcRect.mHeight * 0.5f + aCommand.mDestY;
      SexyMatrix3Translation(aTransform, aPosX, aPosY);
      SexyMatrix3Multiply(aTransform, theMatrix, aTransform);
      TodBltMatrix(g, aCommand.mImage, aTransform, g->mClipRect, aCommand.mColor, aDrawMode,
                   aSrcRect);
    }
  }
}

void TodDrawImageCelF(Graphics *g, Image *theImageStrip, float thePosX, float thePosY, int theCelCol, int theCelRow) {
  TOD_ASSERT(theCelCol >= 0 && theCelCol < theImageStrip->mNumCols);
  TOD_ASSERT(theCelRow >= 0 && theCelRow < theImageStrip->mNumRows);
  if (theCelCol < 0 || theCelCol >= theImageStrip->mNumCols || theCelRow < 0 || theCelRow >= theImageStrip->mNumRows) {
    return;
  }

  int const aCelWidth = theImageStrip->GetCelWidth();
  int const aCelHeight = theImageStrip->GetCelHeight();
  Rect const aSrcRect(aCelWidth * theCelCol, aCelHeight * theCelRow, aCelWidth, aCelHeight);
  g->DrawImageF(theImageStrip, thePosX, thePosY, aSrcRect);
}

void SexyMatrix3Translation(SexyMatrix3 &m, float x, float y) {
  m.m02 += x;
  m.m12 += y;
}

void TodScaleTransformMatrix(SexyMatrix3 &m, float x, float y, float theScaleX, float theScaleY) {
  m.m00 = theScaleX;
  m.m10 = 0.0f;
  m.m20 = 0.0f;
  m.m01 = 0.0f;
  m.m11 = theScaleY;
  m.m21 = 0.0f;
  m.m02 = x;
  m.m12 = y;
  m.m22 = 1.0f;
}

void TodScaleRotateTransformMatrix(SexyMatrix3 &m, float x, float y, float theRad, float theScaleX, float theScaleY) {
  float const aCos = cosf(theRad);
  float const aSin = sinf(theRad);
  m.m00 = aCos * theScaleX;
  m.m10 = -aSin * theScaleX;
  m.m20 = 0.0f;
  m.m01 = aSin * theScaleY;
  m.m11 = aCos * theScaleY;
  m.m21 = 0.0f;
  m.m02 = x;
  m.m12 = y;
  m.m22 = 1.0f;
}

void SexyMatrix3ExtractScale(const SexyMatrix3 &m, float &theScaleX, float &theScaleY) {
  float const kx = atan2f(m.m00, m.m10);
  if (fabsf(kx) < std::numbers::pi_v<float> / 4.0f || fabsf(kx) > 4.0f * std::numbers::pi_v<float> / 3.0f) {
    theScaleX = m.m10 / cosf(kx);
  } else {
    theScaleX = m.m00 / sinf(kx);
  }

  float const ky = atan2f(m.m11, m.m01);
  if (fabsf(ky) < std::numbers::pi_v<float> / 4.0f || fabsf(ky) > 4.0f * std::numbers::pi_v<float> / 3.0f) {
    theScaleY = m.m01 / cosf(ky);
  } else {
    theScaleY = m.m11 / sinf(ky);
  }
}

void TodMarkImageForSanding(Image *theImage) {
  theImage->mGPUFlags |= GPUIMAGEFLAG_SANDING;
}

void TodSandImageIfNeeded(Image *theImage) {
  if ((theImage->mGPUFlags & GPUIMAGEFLAG_SANDING) != 0) {
    FixPixelsOnAlphaEdgeForBlending(theImage);
    theImage->mGPUFlags &= ~GPUIMAGEFLAG_SANDING;
  }
}

void TodBltMatrix(Graphics const *g, Image *theImage, const SexyMatrix3 &theTransform, const Rect &theClipRect,
                  const Color &theColor, int theDrawMode, const Rect &theSrcRect) {
  TodSandImageIfNeeded(theImage);
  g->mDestImage->BltMatrix(theImage, 0.0f, 0.0f, theTransform, theClipRect, theColor, theDrawMode, theSrcRect);
}

void TodDrawImageCelCenterScaledF(Graphics *g, Image *theImageStrip, float thePosX, float thePosY, int theCelCol,
                                  int theCelRow, float theScaleX, float theScaleY) {
  TOD_ASSERT(theCelCol >= 0 && theCelCol < theImageStrip->mNumCols);
  TOD_ASSERT(theCelRow >= 0 && theCelRow < theImageStrip->mNumRows);
  if (theCelCol < 0 || theCelCol >= theImageStrip->mNumCols || theCelRow < 0 || theCelRow >= theImageStrip->mNumRows) {
    return;
  }

  int const aCelWidth = theImageStrip->GetCelWidth();
  int const aCelHeight = theImageStrip->GetCelHeight();
  Rect const aSrcRect(aCelWidth * theCelCol, aCelHeight * theCelRow, aCelWidth, aCelHeight);
  if (theScaleX == 1.0f && theScaleY == 1.0f) {
    g->DrawImageF(theImageStrip, thePosX, thePosY, aSrcRect);
    return;
  }

  float const aTransX = aCelWidth * 0.5f + thePosX + g->mTransX;
  float const aTransY = aCelHeight * 0.5f + thePosY + g->mTransY;

  SexyMatrix3 aTransform{};
  aTransform.m00 = theScaleX;
  aTransform.m10 = 0.0f;
  aTransform.m20 = 0.0f;
  aTransform.m01 = 0.0f;
  aTransform.m11 = theScaleY;
  aTransform.m21 = 0.0f;
  aTransform.m02 = aTransX;
  aTransform.m12 = aTransY;
  aTransform.m22 = 1.0f;

  const Color &aColor = g->mColorizeImages ? g->mColor : Color::WHITE;
  TodBltMatrix(g, theImageStrip, aTransform, g->mClipRect, aColor, g->mDrawMode, aSrcRect);
}

void TodDrawImageCelScaledF(Graphics *g, Image *theImageStrip, float thePosX, float thePosY, int theCelCol,
                            int theCelRow, float theScaleX, float theScaleY) {
  TOD_ASSERT(theCelCol >= 0 && theCelCol < theImageStrip->mNumCols);
  TOD_ASSERT(theCelRow >= 0 && theCelRow < theImageStrip->mNumRows);
  if (theCelCol < 0 || theCelCol >= theImageStrip->mNumCols || theCelRow < 0 || theCelRow >= theImageStrip->mNumRows) {
    return;
  }

  int const aCelWidth = theImageStrip->GetCelWidth();
  int const aCelHeight = theImageStrip->GetCelHeight();
  Rect const aSrcRect(aCelWidth * theCelCol, aCelHeight * theCelRow, aCelWidth, aCelHeight);
  if (theScaleX == 1.0f && theScaleY == 1.0f) {
    g->DrawImageF(theImageStrip, thePosX, thePosY, aSrcRect);
    return;
  }

  float const aTransX = aCelWidth * 0.5f * theScaleX + thePosX + g->mTransX;
  float const aTransY = aCelHeight * 0.5f * theScaleY + thePosY + g->mTransY;

  SexyMatrix3 aTransform{};
  aTransform.m00 = theScaleX;
  aTransform.m10 = 0.0f;
  aTransform.m20 = 0.0f;
  aTransform.m01 = 0.0f;
  aTransform.m11 = theScaleY;
  aTransform.m21 = 0.0f;
  aTransform.m02 = aTransX;
  aTransform.m12 = aTransY;
  aTransform.m22 = 1.0f;

  const Color &aColor = g->mColorizeImages ? g->mColor : Color::WHITE;
  TodBltMatrix(g, theImageStrip, aTransform, g->mClipRect, aColor, g->mDrawMode, aSrcRect);
}

void TodDrawImageScaledF(Graphics *g, Image *theImage, float thePosX, float thePosY, float theScaleX, float theScaleY) {
  if (theScaleX == 1.0f && theScaleY == 1.0f) {
    g->DrawImageF(theImage, thePosX, thePosY);
    return;
  }

  Rect const aSrcRect(0, 0, theImage->mWidth, theImage->mHeight);
  float const aTransX = theImage->mWidth * 0.5f * theScaleX + thePosX + g->mTransX;
  float const aTransY = theImage->mHeight * 0.5f * theScaleY + thePosY + g->mTransY;

  SexyMatrix3 aTransform{};
  aTransform.m00 = theScaleX;
  aTransform.m10 = 0.0f;
  aTransform.m20 = 0.0f;
  aTransform.m01 = 0.0f;
  aTransform.m11 = theScaleY;
  aTransform.m21 = 0.0f;
  aTransform.m02 = aTransX;
  aTransform.m12 = aTransY;
  aTransform.m22 = 1.0f;

  const Color &aColor = g->mColorizeImages ? g->mColor : Color::WHITE;
  TodBltMatrix(g, theImage, aTransform, g->mClipRect, aColor, g->mDrawMode, aSrcRect);
}

void TodDrawImageCenterScaledF(Graphics *g, Image *theImage, float thePosX, float thePosY, float theScaleX,
                               float theScaleY) {
  if (theScaleX == 1.0f && theScaleY == 1.0f) {
    g->DrawImageF(theImage, thePosX, thePosY);
    return;
  }

  Rect const aSrcRect(0, 0, theImage->mWidth, theImage->mHeight);
  float const aTransX = theImage->mWidth * 0.5f + thePosX + g->mTransX;
  float const aTransY = theImage->mHeight * 0.5f + thePosY + g->mTransY;

  SexyMatrix3 aTransform{};
  aTransform.m00 = theScaleX;
  aTransform.m10 = 0.0f;
  aTransform.m20 = 0.0f;
  aTransform.m01 = 0.0f;
  aTransform.m11 = theScaleY;
  aTransform.m21 = 0.0f;
  aTransform.m02 = aTransX;
  aTransform.m12 = aTransY;
  aTransform.m22 = 1.0f;

  const Color &aColor = g->mColorizeImages ? g->mColor : Color::WHITE;
  TodBltMatrix(g, theImage, aTransform, g->mClipRect, aColor, g->mDrawMode, aSrcRect);
}

uint32_t AverageNearByPixels(Image const *theImage, uint32_t const *thePixel, int x, int y) {
  if (theImage == nullptr || theImage->mBits.empty() || thePixel == nullptr ||
      x < 0 || x >= theImage->mWidth || y < 0 || y >= theImage->mHeight) {
    return 0;
  }

  unsigned int aRed = 0;
  unsigned int aGreen = 0;
  unsigned int aBlue = 0;
  unsigned int aBitsCount = 0;

  for (int i = -1; i <= 1; i++) {
    for (int j = -1; j <= 1; j++) {
      if (i == 0 && j == 0) {
        continue;
      }

      if ((x != 0 || j != -1) && (x != theImage->mWidth - 1 || j != 1) && (y != 0 || i != -1) &&
          (y != theImage->mHeight - 1 || i != 1)) {
        uint32_t const aPixel = *(thePixel + i * theImage->mWidth + j);
        if ((aPixel & 0xFF000000U) != 0u) {
          aRed += (aPixel >> 16U) & 0x000000FFU;
          aGreen += (aPixel >> 8U) & 0x000000FFU;
          aBlue += aPixel & 0x000000FFU;
          aBitsCount++;
        }
      }
    }
  }

  if (aBitsCount == 0) {
    return 0;
  }

  aRed /= aBitsCount;
  aRed = std::min(aRed, 255U);
  aGreen /= aBitsCount;
  aGreen = std::min(aGreen, 255U);
  aBlue /= aBitsCount;
  aBlue = std::min(aBlue, 255U);
  return (aRed << 16U) | (aGreen << 8U) | aBlue;
}

void FixPixelsOnAlphaEdgeForBlending(Image *theImage) {
  theImage->CommitBits();
  if (!theImage->mHasTrans || theImage->GetBits() == nullptr) {
    return;
  }

  PerfTimer aTimer;
  aTimer.Start();

  uint32_t *aBitsPtr = theImage->mBits.data();
  for (int y = 0; y < theImage->mHeight; y++) {
    for (int x = 0; x < theImage->mWidth; x++) {
      if ((*aBitsPtr & 0xFF000000UL) == 0) {
        *aBitsPtr = AverageNearByPixels(theImage, aBitsPtr, x, y);
      }

      aBitsPtr++;
    }
  }
  theImage->mBitsChangedCount++;

  const auto aDuration = static_cast<int>(std::max(aTimer.GetDuration(), 0.0));
  if (aDuration > 20) {
    TodTraceAndLog("[TodLib] - LOADING:Long sanding '{}' {} ms on {}", theImage->mFilePath, aDuration,
                   gGetCurrentLevelName());
  }
}

void SexyMatrix3Transpose(const SexyMatrix3 &m, SexyMatrix3 &r) {
  SexyMatrix3 aTemp{};
  aTemp.m00 = m.m00;
  aTemp.m01 = m.m10;
  aTemp.m02 = m.m20;
  aTemp.m10 = m.m01;
  aTemp.m11 = m.m11;
  aTemp.m12 = m.m21;
  aTemp.m20 = m.m02;
  aTemp.m21 = m.m12;
  aTemp.m22 = m.m22;

  for (int i = 0; i < 3; i++) {
    for (int j = 0; j < 3; j++) {
      r.m[i][j] = aTemp.m[i][j];
    }
  }
}

void SexyMatrix3Inverse(const SexyMatrix3 &m, SexyMatrix3 &r) {
  float const aDet = (m.m22 * m.m11 - m.m21 * m.m12) * m.m00 - (m.m22 * m.m10 - m.m20 * m.m12) * m.m01 +
                     (m.m21 * m.m10 - m.m20 * m.m11) * m.m02;
  float const aInvDet = 1.0f / aDet;

  SexyMatrix3 aTemp{};
  aTemp.m00 = (m.m22 * m.m11 - m.m21 * m.m12) * aInvDet;
  aTemp.m01 = (m.m02 * m.m21 - m.m22 * m.m01) * aInvDet;
  aTemp.m02 = (m.m12 * m.m01 - m.m02 * m.m11) * aInvDet;
  aTemp.m10 = (m.m20 * m.m12 - m.m22 * m.m10) * aInvDet;
  aTemp.m11 = (m.m00 * m.m22 - m.m02 * m.m20) * aInvDet;
  aTemp.m12 = (m.m02 * m.m10 - m.m12 * m.m00) * aInvDet;
  aTemp.m20 = (m.m21 * m.m10 - m.m20 * m.m11) * aInvDet;
  aTemp.m21 = (m.m20 * m.m01 - m.m21 * m.m00) * aInvDet;
  aTemp.m22 = (m.m00 * m.m11 - m.m10 * m.m01) * aInvDet;

  for (int i = 0; i < 3; i++) {
    for (int j = 0; j < 3; j++) {
      r.m[i][j] = aTemp.m[i][j];
    }
  }
}

void SexyMatrix3Multiply(SexyMatrix3 &m, const SexyMatrix3 &l, const SexyMatrix3 &r) {
  SexyMatrix3 aTemp{};
  aTemp.m00 = l.m00 * r.m00 + l.m01 * r.m10 + l.m02 * r.m20;
  aTemp.m01 = l.m00 * r.m01 + l.m01 * r.m11 + l.m02 * r.m21;
  aTemp.m02 = l.m00 * r.m02 + l.m01 * r.m12 + l.m02 * r.m22;
  aTemp.m10 = l.m10 * r.m00 + l.m11 * r.m10 + l.m12 * r.m20;
  aTemp.m11 = l.m10 * r.m01 + l.m11 * r.m11 + l.m12 * r.m21;
  aTemp.m12 = l.m10 * r.m02 + l.m11 * r.m12 + l.m12 * r.m22;
  aTemp.m20 = l.m20 * r.m00 + l.m21 * r.m10 + l.m22 * r.m20;
  aTemp.m21 = l.m20 * r.m01 + l.m21 * r.m11 + l.m22 * r.m21;
  aTemp.m22 = l.m20 * r.m02 + l.m21 * r.m12 + l.m22 * r.m22;

  for (int i = 0; i < 3; i++) {
    for (int j = 0; j < 3; j++) {
      m.m[i][j] = aTemp.m[i][j];
    }
  }
}

Color GetFlashingColor(int theCounter, int theFlashTime) {
  int const aTimeAge = theCounter % theFlashTime;
  int const aTimeInf = theFlashTime / 2;
  int const aGrayness = ClampInt(55 + 200 * abs(aTimeInf - aTimeAge) / aTimeInf, 0, 255);
  return {aGrayness, aGrayness, aGrayness, 255};
}

Color ColorAdd(const Color &theColor1, const Color &theColor2) {
  int const r = theColor1.mRed + theColor2.mRed;
  int const g = theColor1.mGreen + theColor2.mGreen;
  int const b = theColor1.mBlue + theColor2.mBlue;
  int const a = theColor1.mAlpha + theColor2.mAlpha;

  return {ClampInt(r, 0, 255), ClampInt(g, 0, 255), ClampInt(b, 0, 255), ClampInt(a, 0, 255)};
}

int ColorComponentMultiply(int theColor1, int theColor2) {
  return ClampInt(theColor1 * theColor2 / 255, 0, 255);
}

Color ColorsMultiply(const Color &theColor1, const Color &theColor2) {
  return {ColorComponentMultiply(theColor1.mRed, theColor2.mRed),
          ColorComponentMultiply(theColor1.mGreen, theColor2.mGreen),
          ColorComponentMultiply(theColor1.mBlue, theColor2.mBlue),
          ColorComponentMultiply(theColor1.mAlpha, theColor2.mAlpha)};
}

bool TodLoadResources(const std::string &theGroup) {
  return (static_cast<TodResourceManager *>(gSexyAppBase->mResourceManager.get()))->TodLoadResources(theGroup);
}

bool TodResourceManager::TodLoadResources(const std::string &theGroup) {
  if (IsGroupLoaded(theGroup)) {
    return true;
  }

  PerfTimer aTimer;
  aTimer.Start();

  StartLoadResources(theGroup);
  while (!gSexyAppBase->mShutdown && TodLoadNextResource()) {
    ;
  }
  if (gSexyAppBase->mShutdown) {
    return false;
  }

  if (HadError()) {
    gSexyAppBase->ShowResourceError(true);
    return false;
  }

  if (!ExtractResourcesByName(this, theGroup.c_str())) {
    gSexyAppBase->ShowResourceError(true);
    return false;
  }

  mLoadedGroups.insert(theGroup);

  const auto aDuration = static_cast<int>(std::max(aTimer.GetDuration(), 0.0));
  if (aDuration > 20) {
    TodTraceAndLog("[TodLib] - LOADED: '{}' {} ms on {}", theGroup, aDuration,
                   gGetCurrentLevelName());
  }

  return true;
}

void TodAddImageToMap(SharedImageRef *theImage, const std::string &thePath) {
  (static_cast<TodResourceManager *>(gSexyAppBase->mResourceManager.get()))->AddImageToMap(theImage, thePath);
}

void TodResourceManager::AddImageToMap(SharedImageRef *theImage, const std::string &thePath) {
  TOD_ASSERT(!mImageMap.contains(thePath));

  ImageRes &aImageRes = mImageMap[thePath];
  aImageRes.mImage = *theImage;
  aImageRes.mPath = thePath;
}

bool TodLoadNextResource() {
  return (static_cast<TodResourceManager *>(gSexyAppBase->mResourceManager.get()))->TodLoadNextResource();
}

bool TodResourceManager::TodLoadNextResource() {
  while (mCurResGroupListItr != mCurResGroupList->end()) {
    BaseRes *aRes = *mCurResGroupListItr;
    if (aRes->mFromProgram) {
      mCurResGroupListItr++;
      continue;
    }

    switch (aRes->mType) {
    case ResType::RES_TYPE_IMAGE: {
      const auto *anImageRes = static_cast<const ImageRes *>(aRes);
      if (static_cast<Image *>(anImageRes->mImage) != nullptr) {
        mCurResGroupListItr++;
        continue;
      }

      break;
    }

    case ResType::RES_TYPE_SOUND: {
      auto const *aSoundRes = static_cast<SoundRes *>(aRes);
      if (aSoundRes->mSoundId != -1) {
        mCurResGroupListItr++;
        continue;
      }

      break;
    }

    case ResType::RES_TYPE_FONT: {
      auto const *aFontRes = static_cast<FontRes *>(aRes);
      if (aFontRes->mFont != nullptr) {
        mCurResGroupListItr++;
        continue;
      }

      break;
    }
    }

    if (!LoadNextResource()) {
      break;
    }

    if (aRes->mType == ResType::RES_TYPE_IMAGE) {
      const auto *anImageRes = static_cast<const ImageRes *>(aRes);
      auto *aImage = static_cast<Image *>(anImageRes->mImage);
      if (aImage != nullptr) {
        TodMarkImageForSanding(aImage);
      }
    }

    return true;
  }

  return false;
}

bool TodFindFontPath(Font *theFont, std::string *thePath) {
  return (static_cast<TodResourceManager *>(gSexyAppBase->mResourceManager.get()))->FindFontPath(theFont, thePath);
}

bool TodFindImagePath(Image *theImage, std::string *thePath) {
  return (static_cast<TodResourceManager *>(gSexyAppBase->mResourceManager.get()))->FindImagePath(theImage, thePath);
}

bool TodResourceManager::FindImagePath(Image *theImage, std::string *thePath) {
  const auto anEntry = std::ranges::find_if(mImageMap, [theImage](const auto &theEntry) {
    return static_cast<Image *>(theEntry.second.mImage) == theImage;
  });
  if (anEntry == mImageMap.end()) {
    return false;
  }
  *thePath = anEntry->first;
  return true;
}

bool TodResourceManager::FindFontPath(Font *theFont, std::string *thePath) {
  const auto anEntry = std::ranges::find_if(mFontMap, [theFont](const auto &theEntry) {
    return theEntry.second.mFont.get() == theFont;
  });
  if (anEntry == mFontMap.end()) {
    return false;
  }
  *thePath = anEntry->first;
  return true;
}

std::string TodReplaceString(const std::string &theText, const std::string &theStringToFind,
                             const std::string &theStringToSubstitute) {
  std::string aFinalString = TodStringTranslate(theText);
  size_t const aPos = aFinalString.find(theStringToFind);
  if (aPos != std::string::npos) {
    std::string const aFinalStringToSubstitute = TodStringTranslate(theStringToSubstitute);
    aFinalString.replace(aPos, theStringToFind.size(), aFinalStringToSubstitute);
  }

  return aFinalString;
}

std::string TodReplaceNumberString(const std::string &theText, const std::string &theStringToFind, int theNumber) {
  std::string aFinalString = TodStringTranslate(theText);
  size_t const aPos = aFinalString.find(theStringToFind);
  if (aPos != std::string::npos) {
    std::string const aNumberString = std::format("{}", theNumber);
    aFinalString.replace(aPos, theStringToFind.size(), aNumberString);
  }

  return aFinalString;
}

bool TodIsPointInPolygon(const SexyVector2 *thePolygonPoint, int theNumberPolygonPoints,
                         const SexyVector2 &theCheckPoint) {
  TOD_ASSERT(theNumberPolygonPoints >= 3);

  for (int i = 0; i < theNumberPolygonPoints; i++) {
    const SexyVector2 &cur = thePolygonPoint[i];
    const SexyVector2 &nex = thePolygonPoint[i == theNumberPolygonPoints - 1 ? 0 : i + 1];

    SexyVector2 const u = (nex - cur).Perp();
    SexyVector2 const v = theCheckPoint - cur;
    if (u.Dot(v) < 0) {
      return false;
    }
  }
  return true;
}
