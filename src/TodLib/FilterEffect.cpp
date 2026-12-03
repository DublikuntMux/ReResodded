#include "TodLib/FilterEffect.hpp"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <span>

#include "SexyAppFramework/EnumUtils.hpp"
#include "SexyAppFramework/Image.hpp"
#include "TodLib/TodCommon.hpp"
#include "TodLib/TodDebug.hpp"

using namespace Sexy;

namespace {
void RgbToHsl(float r, float g, float b, float &h, float &s, float &l) {
  h = 0.0f;
  s = 0.0f;
  float aMaxval = std::max(r, g);
  aMaxval = std::max(aMaxval, b);
  float aMinval = std::min(r, g);
  aMinval = std::min(aMinval, b);

  l = (aMinval + aMaxval) * 0.5f; // luminosity
  if (l <= 0.0f) {
    return;
  }

  float const aDelta = aMaxval - aMinval;
  s = aDelta;
  if (s <= 0.0f) {
    return;
  }
  s /= ((l <= 0.5f) ? (aMinval + aMaxval) : (2.0f - aMinval - aMaxval)); // saturation

  float const r2 = (aMaxval - r) / aDelta;
  float const g2 = (aMaxval - g) / aDelta;
  float const b2 = (aMaxval - b) / aDelta;
  if (aMaxval == r) {
    h = ((g == aMinval) ? (5.0f + b2) : (1.0f - g2));
  } else if (aMaxval == g) {
    h = ((b == aMinval) ? (1.0f + r2) : (3.0f - b2));
  } else {
    h = ((r == aMinval) ? (3.0f + g2) : (5.0f - r2));
  }
  h /= 6.0f; // hue
}

void HslToRgb(float h, float sl, float l, float &r, float &g, float &b) {
  float const v = (l <= 0.5f) ? (l * (1.0f + sl)) : (l + sl - l * sl);
  if (v <= 0.0f) {
    r = 0.0f;
    g = 0.0f;
    b = 0.0f;
    return;
  }

  float const y = 2 * l - v;
  float const sv = (v - y) / v;
  h *= 6.0f;
  int const aSextant = ClampInt(static_cast<int>(h), 0, 5);
  float const vsf = v * sv * (h - aSextant);
  float const x = y + vsf;
  float const z = v - vsf;

  switch (aSextant) {
  case 0:
    r = v;
    g = x;
    b = y;
    break;
  case 1:
    r = z;
    g = v;
    b = y;
    break;
  case 2:
    r = y;
    g = v;
    b = x;
    break;
  case 3:
    r = y;
    g = z;
    b = v;
    break;
  case 4:
    r = x;
    g = y;
    b = v;
    break;
  default:
    r = v;
    g = y;
    b = z;
    break;
  }
}

} // namespace

Sexy::EnumArray<ImageFilterMap, FilterEffect::NUM_FILTER_EFFECTS> gFilterMap;

void FilterEffectInitForApp() {
}

void FilterEffectDisposeForApp() {
  for (int i = 0; i < static_cast<int>(FilterEffect::NUM_FILTER_EFFECTS); i++) {
    gFilterMap[i].clear();
  }
}

namespace {
void FilterEffectDoLumSat(Image *theImage, float theLum, float theSat) {
  if (theImage == nullptr || theImage->mBits.empty() || theImage->mWidth <= 0 || theImage->mHeight <= 0) {
    return;
  }
  constexpr float INV_255 = 1.0f / 255.0f;
  uint32_t *ptr = theImage->mBits.data();
  int const aCount = theImage->mWidth * theImage->mHeight;
  for (int i = 0; i < aCount; i++) {
    uint32_t const aPix = ptr[i];
    uint32_t const a = (aPix >> 24U) & 255U;
    if (a == 0) {
      continue;
    }

    float b = static_cast<float>(aPix & 255U) * INV_255;
    float g = static_cast<float>((aPix >> 8U) & 255U) * INV_255;
    float r = static_cast<float>((aPix >> 16U) & 255U) * INV_255;

    float h = 0.0f;
    float s = 0.0f;
    float l = 0.0f;
    RgbToHsl(r, g, b, h, s, l);
    s *= theSat;
    l *= theLum;
    HslToRgb(h, s, l, r, g, b);

    ptr[i] = (a << 24U) | (static_cast<uint32_t>(ClampInt(static_cast<int>(r * 255.0f), 0, 255)) << 16U) |
             (static_cast<uint32_t>(ClampInt(static_cast<int>(g * 255.0f), 0, 255)) << 8U) |
             static_cast<uint32_t>(ClampInt(static_cast<int>(b * 255.0f), 0, 255));
  }
}

void FilterEffectDoWashedOut(Image *theImage) {
  FilterEffectDoLumSat(theImage, 1.8f, 0.2f);
}

void FilterEffectDoLessWashedOut(Image *theImage) {
  FilterEffectDoLumSat(theImage, 1.2f, 0.3f);
}

void FilterEffectDoWhite(Image *theImage) {
  if (theImage == nullptr || theImage->mBits.empty() || theImage->mWidth <= 0 || theImage->mHeight <= 0) {
    return;
  }
  const auto aCount = static_cast<size_t>(theImage->mWidth) * theImage->mHeight;
  for (uint32_t &aPixel : std::span(theImage->mBits).first(aCount)) {
    aPixel |= 0x00FFFFFFU;
  }
}

} // namespace

std::unique_ptr<Image> FilterEffectCreateImage(Image *theImage, FilterEffect theFilterEffect) {
  if (theImage == nullptr || theImage->mWidth <= 0 || theImage->mHeight <= 0) {
    return nullptr;
  }
  uint32_t *aSrcBits = theImage->GetBits();
  if (aSrcBits == nullptr) {
    return nullptr;
  }

  auto aImage = std::make_unique<Image>();
  aImage->SetBits(aSrcBits, theImage->mWidth, theImage->mHeight, false);
  aImage->mHasTrans = true;
  aImage->mHasAlpha = true;

  if (theFilterEffect != FilterEffect::FILTER_EFFECT_WHITE) {
    FixPixelsOnAlphaEdgeForBlending(aImage.get());
  }

  switch (theFilterEffect) {
  case FilterEffect::FILTER_EFFECT_WASHED_OUT:
    FilterEffectDoWashedOut(aImage.get());
    break;
  case FilterEffect::FILTER_EFFECT_LESS_WASHED_OUT:
    FilterEffectDoLessWashedOut(aImage.get());
    break;
  case FilterEffect::FILTER_EFFECT_WHITE:
    FilterEffectDoWhite(aImage.get());
    break;
  default:
    break;
  }

  aImage->mNumCols = theImage->mNumCols;
  aImage->mNumRows = theImage->mNumRows;
  return aImage;
}

Image *FilterEffectGetImage(Image *theImage, FilterEffect theFilterEffect) {
  TOD_ASSERT(static_cast<int>(theFilterEffect) >= 0 && theFilterEffect < FilterEffect::NUM_FILTER_EFFECTS);
  if (theImage == nullptr || static_cast<int>(theFilterEffect) < 0 || static_cast<int>(theFilterEffect) >= static_cast<int>(FilterEffect::NUM_FILTER_EFFECTS)) {
    return theImage;
  }

  ImageFilterMap &aFilterMap = gFilterMap[static_cast<int>(theFilterEffect)];
  auto const it = aFilterMap.find(theImage);
  if (it != aFilterMap.end()) {
    return it->second.get();
  }

  return aFilterMap.emplace(theImage, FilterEffectCreateImage(theImage, theFilterEffect)).first->second.get();
}
