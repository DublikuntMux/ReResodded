#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <functional>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

#include <glm/vec2.hpp>

#include "Files.hpp"
#include "SexyAppFramework/Image.hpp"
#include "TodLib/Definition.hpp"
#include "TodLib/TodParticle.hpp"

namespace Tools {

struct Definition;
using Track = std::vector<FloatParameterTrackNode>;
using Definitions = std::vector<Definition>;
using FieldValue = std::variant<int, float, uint32_t, std::string, glm::vec2, Track, Definitions>;

inline constexpr std::array<std::string_view, 14> CURVE_NAMES{
    "Constant",
    "Linear",
    "EaseIn",
    "EaseOut",
    "EaseInOut",
    "EaseInOutWeak",
    "FastInOut",
    "FastInOutWeak",
    "WeakFastInOut",
    "Bounce",
    "BounceFastMiddle",
    "BounceSlowMiddle",
    "SinWave",
    "EaseSinWave",
};

struct Definition {
  const DefMap *mMap;
  std::vector<FieldValue> mFields;

  explicit Definition(const DefMap &theMap);
  size_t FieldIndex(std::string_view theName) const;

  template <typename T>
  T &Get(std::string_view theName) {
    return std::get<T>(mFields[FieldIndex(theName)]);
  }

  template <typename T>
  const T &Get(std::string_view theName) const {
    return std::get<T>(mFields[FieldIndex(theName)]);
  }
};

const DefMap &DefinitionMap(std::string_view theModule);
Track ParseTrack(std::string_view theText);
std::string TrackText(const Track &theTrack);
float Evaluate(const Track &theTrack, float theTime, float theRandom);
Definition LoadDefinition(const fs::path &thePath, const DefMap &theMap);
void SaveDefinition(const fs::path &thePath, const Definition &theDefinition, bool theCompile);
size_t ConvertDefinitions(std::string_view theModule, bool theCompile, const fs::path &theInput, const fs::path &theOutput);
using ImageResolver = std::function<Sexy::Image *(std::string_view)>;
void PopulateRuntimeDefinition(const Definition &theDefinition, void *theRuntime, const ImageResolver &theImage);
int RunDefinition(std::string_view theModule, Arguments theArgs);

} // namespace Tools
