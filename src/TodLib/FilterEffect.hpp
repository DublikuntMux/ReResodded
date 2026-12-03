#pragma once

#include <memory>
#include <unordered_map>

#include "SexyAppFramework/EnumUtils.hpp"

namespace Sexy {
class Image;
} // namespace Sexy

enum class FilterEffect : int {
  FILTER_EFFECT_NONE = -1,
  FILTER_EFFECT_WASHED_OUT,
  FILTER_EFFECT_LESS_WASHED_OUT,
  FILTER_EFFECT_WHITE,
  NUM_FILTER_EFFECTS,
};

using ImageFilterMap = std::unordered_map<Sexy::Image *, std::unique_ptr<Sexy::Image>>;
extern Sexy::EnumArray<ImageFilterMap, FilterEffect::NUM_FILTER_EFFECTS> gFilterMap;

void FilterEffectInitForApp();
void FilterEffectDisposeForApp();
std::unique_ptr<Sexy::Image> FilterEffectCreateImage(Sexy::Image *theImage, FilterEffect theFilterEffect);
Sexy::Image *FilterEffectGetImage(Sexy::Image *theImage, FilterEffect theFilterEffect);
