#include "TodLib/Definition.hpp"

#include <array>
#include <bit>
#include <cassert>
#include <cerrno>
#include <climits>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <format>
#include <fstream>
#include <ios>
#include <limits>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include <zlib.h>

#include "Common/ConstEnums.hpp"
#include "PakInterface.hpp"
#include "SexyAppFramework/Common.hpp"
#include "SexyAppFramework/Font.hpp"
#include "SexyAppFramework/Image.hpp"
#include "SexyAppFramework/SexyAppBase.hpp"
#include "SexyAppFramework/SharedImage.hpp"
#include "SexyAppFramework/XMLParser.hpp"
#include "StringCompare.hpp"
#include "TodLib/CompiledDefinition.hpp"
#include "TodLib/Reanimator.hpp"
#include "TodLib/TodCommon.hpp"
#include "TodLib/TodDebug.hpp"
#include "TodLib/TodParticle.hpp"
#include "TodLib/Trail.hpp"

#if SEXY_IS_X86
#include "TodLib/OriginalCompiledDefinition.hpp"
#endif

using namespace Sexy;

namespace {
auto gTrailFlagDefSymbols = std::to_array<DefSymbol>({
    {0, "Loops"},
    {-1, nullptr},
});
} // namespace
namespace {
auto gTrailDefFields = std::to_array<DefField>({
    {"Image", offsetof(TrailDefinition, mImage), DefFieldType::DT_IMAGE, nullptr},
    {"MaxPoints", offsetof(TrailDefinition, mMaxPoints), DefFieldType::DT_INT, nullptr},
    {"MinPointDistance", offsetof(TrailDefinition, mMinPointDistance), DefFieldType::DT_FLOAT, nullptr},
    {"TrailFlags", offsetof(TrailDefinition, mTrailFlags), DefFieldType::DT_FLAGS, gTrailFlagDefSymbols.data()},
    {"WidthOverLength", offsetof(TrailDefinition, mWidthOverLength), DefFieldType::DT_TRACK_FLOAT, nullptr},
    {"WidthOverTime", offsetof(TrailDefinition, mWidthOverTime), DefFieldType::DT_TRACK_FLOAT, nullptr},
    {"AlphaOverLength", offsetof(TrailDefinition, mAlphaOverLength), DefFieldType::DT_TRACK_FLOAT, nullptr},
    {"AlphaOverTime", offsetof(TrailDefinition, mAlphaOverTime), DefFieldType::DT_TRACK_FLOAT, nullptr},
    {"TrailDuration", offsetof(TrailDefinition, mTrailDuration), DefFieldType::DT_TRACK_FLOAT, nullptr},
    {"", 0x0, DefFieldType::DT_INVALID, nullptr},
});
} // namespace
const DefMap TRAIL_DEF_MAP = {gTrailDefFields.data(), sizeof(TrailDefinition), TrailDefinitionConstructor};

namespace {
auto gParticleFlagSymbols = std::to_array<DefSymbol>({
    {0, "RandomLaunchSpin"},
    {1, "AlignLaunchSpin"},
    {2, "AlignToPixel"},
    {4, "ParticleLoops"},
    {3, "SystemLoops"},
    {5, "ParticlesDontFollow"},
    {6, "RandomStartTime"},
    {7, "DieIfOverloaded"},
    {8, "Additive"},
    {9, "FullScreen"},
    {10, "SoftwareOnly"},
    {11, "HardwareOnly"},
    {-1, nullptr},
});
} // namespace
namespace {
auto gEmitterTypeSymbols = std::to_array<DefSymbol>({
    {0, "Circle"},
    {1, "Box"},
    {2, "BoxPath"},
    {3, "CirclePath"},
    {4, "CircleEvenSpacing"},
    {-1, nullptr},
});
} // namespace
namespace {
auto gParticleTypeSymbols = std::to_array<DefSymbol>({
    {1, "Friction"},
    {2, "Acceleration"},
    {3, "Attractor"},
    {4, "MaxVelocity"},
    {5, "Velocity"},
    {6, "Position"},
    {7, "SystemPosition"},
    {8, "GroundConstraint"},
    {9, "Shake"},
    {10, "Circle"},
    {11, "Away"},
    {-1, nullptr},
});
} // namespace

namespace {
auto gParticleFieldDefFields = std::to_array<DefField>({
    {"FieldType", offsetof(ParticleField, mFieldType), DefFieldType::DT_ENUM, gParticleTypeSymbols.data()},
    {"x", offsetof(ParticleField, mX), DefFieldType::DT_TRACK_FLOAT, nullptr},
    {"y", offsetof(ParticleField, mY), DefFieldType::DT_TRACK_FLOAT, nullptr},
    {"", 0x0, DefFieldType::DT_INVALID, nullptr},
});
} // namespace
const DefMap PARTICLE_FIELD_DEF_MAP = {gParticleFieldDefFields.data(), sizeof(ParticleField), ParticleFieldConstructor};

namespace {
auto gEmitterDefFields = std::to_array<DefField>({
    {"Image", offsetof(TodEmitterDefinition, mImage), DefFieldType::DT_IMAGE, nullptr},
    {"ImageRow", offsetof(TodEmitterDefinition, mImageRow), DefFieldType::DT_INT, nullptr},
    {"ImageCol", offsetof(TodEmitterDefinition, mImageCol), DefFieldType::DT_INT, nullptr},
    {"ImageFrames", offsetof(TodEmitterDefinition, mImageFrames), DefFieldType::DT_INT, nullptr},
    {"Animated", offsetof(TodEmitterDefinition, mAnimated), DefFieldType::DT_INT, nullptr},
    {"ParticleFlags", offsetof(TodEmitterDefinition, mParticleFlags), DefFieldType::DT_FLAGS, gParticleFlagSymbols.data()},
    {"EmitterType", offsetof(TodEmitterDefinition, mEmitterType), DefFieldType::DT_ENUM, gEmitterTypeSymbols.data()},
    {"Name", offsetof(TodEmitterDefinition, mName), DefFieldType::DT_STRING, nullptr},
    {"SystemDuration", offsetof(TodEmitterDefinition, mSystemDuration), DefFieldType::DT_TRACK_FLOAT, nullptr},
    {"OnDuration", offsetof(TodEmitterDefinition, mOnDuration), DefFieldType::DT_STRING, nullptr},
    {"CrossFadeDuration", offsetof(TodEmitterDefinition, mCrossFadeDuration), DefFieldType::DT_TRACK_FLOAT, nullptr},
    {"SpawnRate", offsetof(TodEmitterDefinition, mSpawnRate), DefFieldType::DT_TRACK_FLOAT, nullptr},
    {"SpawnMinActive", offsetof(TodEmitterDefinition, mSpawnMinActive), DefFieldType::DT_TRACK_FLOAT, nullptr},
    {"SpawnMaxActive", offsetof(TodEmitterDefinition, mSpawnMaxActive), DefFieldType::DT_TRACK_FLOAT, nullptr},
    {"SpawnMaxLaunched", offsetof(TodEmitterDefinition, mSpawnMaxLaunched), DefFieldType::DT_TRACK_FLOAT, nullptr},
    {"EmitterRadius", offsetof(TodEmitterDefinition, mEmitterRadius), DefFieldType::DT_TRACK_FLOAT, nullptr},
    {"EmitterOffsetX", offsetof(TodEmitterDefinition, mEmitterOffsetX), DefFieldType::DT_TRACK_FLOAT, nullptr},
    {"EmitterOffsetY", offsetof(TodEmitterDefinition, mEmitterOffsetY), DefFieldType::DT_TRACK_FLOAT, nullptr},
    {"EmitterBoxX", offsetof(TodEmitterDefinition, mEmitterBoxX), DefFieldType::DT_TRACK_FLOAT, nullptr},
    {"EmitterBoxY", offsetof(TodEmitterDefinition, mEmitterBoxY), DefFieldType::DT_TRACK_FLOAT, nullptr},
    {"EmitterPath", offsetof(TodEmitterDefinition, mEmitterPath), DefFieldType::DT_TRACK_FLOAT, nullptr},
    {"EmitterSkewX", offsetof(TodEmitterDefinition, mEmitterSkewX), DefFieldType::DT_TRACK_FLOAT, nullptr},
    {"EmitterSkewY", offsetof(TodEmitterDefinition, mEmitterSkewY), DefFieldType::DT_TRACK_FLOAT, nullptr},
    {"ParticleDuration", offsetof(TodEmitterDefinition, mParticleDuration), DefFieldType::DT_TRACK_FLOAT, nullptr},
    {"SystemRed", offsetof(TodEmitterDefinition, mSystemRed), DefFieldType::DT_TRACK_FLOAT, nullptr},
    {"SystemGreen", offsetof(TodEmitterDefinition, mSystemGreen), DefFieldType::DT_TRACK_FLOAT, nullptr},
    {"SystemBlue", offsetof(TodEmitterDefinition, mSystemBlue), DefFieldType::DT_TRACK_FLOAT, nullptr},
    {"SystemAlpha", offsetof(TodEmitterDefinition, mSystemAlpha), DefFieldType::DT_TRACK_FLOAT, nullptr},
    {"SystemBrightness", offsetof(TodEmitterDefinition, mSystemBrightness), DefFieldType::DT_TRACK_FLOAT, nullptr},
    {"LaunchSpeed", offsetof(TodEmitterDefinition, mLaunchSpeed), DefFieldType::DT_TRACK_FLOAT, nullptr},
    {"LaunchAngle", offsetof(TodEmitterDefinition, mLaunchAngle), DefFieldType::DT_TRACK_FLOAT, nullptr},
    {"Field", offsetof(TodEmitterDefinition, mParticleFields), DefFieldType::DT_ARRAY, &PARTICLE_FIELD_DEF_MAP},
    {"SystemField", offsetof(TodEmitterDefinition, mSystemFields), DefFieldType::DT_ARRAY, &PARTICLE_FIELD_DEF_MAP},
    {"ParticleRed", offsetof(TodEmitterDefinition, mParticleRed), DefFieldType::DT_TRACK_FLOAT, nullptr},
    {"ParticleGreen", offsetof(TodEmitterDefinition, mParticleGreen), DefFieldType::DT_TRACK_FLOAT, nullptr},
    {"ParticleBlue", offsetof(TodEmitterDefinition, mParticleBlue), DefFieldType::DT_TRACK_FLOAT, nullptr},
    {"ParticleAlpha", offsetof(TodEmitterDefinition, mParticleAlpha), DefFieldType::DT_TRACK_FLOAT, nullptr},
    {"ParticleBrightness", offsetof(TodEmitterDefinition, mParticleBrightness), DefFieldType::DT_TRACK_FLOAT, nullptr},
    {"ParticleSpinAngle", offsetof(TodEmitterDefinition, mParticleSpinAngle), DefFieldType::DT_TRACK_FLOAT, nullptr},
    {"ParticleSpinSpeed", offsetof(TodEmitterDefinition, mParticleSpinSpeed), DefFieldType::DT_TRACK_FLOAT, nullptr},
    {"ParticleScale", offsetof(TodEmitterDefinition, mParticleScale), DefFieldType::DT_TRACK_FLOAT, nullptr},
    {"ParticleStretch", offsetof(TodEmitterDefinition, mParticleStretch), DefFieldType::DT_TRACK_FLOAT, nullptr},
    {"CollisionReflect", offsetof(TodEmitterDefinition, mCollisionReflect), DefFieldType::DT_TRACK_FLOAT, nullptr},
    {"CollisionSpin", offsetof(TodEmitterDefinition, mCollisionSpin), DefFieldType::DT_TRACK_FLOAT, nullptr},
    {"ClipTop", offsetof(TodEmitterDefinition, mClipTop), DefFieldType::DT_TRACK_FLOAT, nullptr},
    {"ClipBottom", offsetof(TodEmitterDefinition, mClipBottom), DefFieldType::DT_TRACK_FLOAT, nullptr},
    {"ClipLeft", offsetof(TodEmitterDefinition, mClipLeft), DefFieldType::DT_TRACK_FLOAT, nullptr},
    {"ClipRight", offsetof(TodEmitterDefinition, mClipRight), DefFieldType::DT_TRACK_FLOAT, nullptr},
    {"AnimationRate", offsetof(TodEmitterDefinition, mAnimationRate), DefFieldType::DT_TRACK_FLOAT, nullptr},
    {"", 0x0, DefFieldType::DT_INVALID, nullptr},
});
} // namespace
const DefMap EMITTER_DEF_MAP = {gEmitterDefFields.data(), sizeof(TodEmitterDefinition), TodEmitterDefinitionConstructor};

namespace {
auto gParticleDefFields = std::to_array<DefField>({
    {"Emitter", 0x0, DefFieldType::DT_ARRAY, &EMITTER_DEF_MAP},
    {"", 0x0, DefFieldType::DT_INVALID, nullptr},
});
} // namespace
const DefMap PARTICLE_DEF_MAP = {gParticleDefFields.data(), sizeof(TodParticleDefinition), TodParticleDefinitionConstructor};

namespace {
auto gReanimatorTransformDefFields = std::to_array<DefField>({
    {"x", offsetof(ReanimatorTransform, mTransX), DefFieldType::DT_FLOAT, nullptr},
    {"y", offsetof(ReanimatorTransform, mTransY), DefFieldType::DT_FLOAT, nullptr},
    {"kx", offsetof(ReanimatorTransform, mSkewX), DefFieldType::DT_FLOAT, nullptr},
    {"ky", offsetof(ReanimatorTransform, mSkewY), DefFieldType::DT_FLOAT, nullptr},
    {"sx", offsetof(ReanimatorTransform, mScaleX), DefFieldType::DT_FLOAT, nullptr},
    {"sy", offsetof(ReanimatorTransform, mScaleY), DefFieldType::DT_FLOAT, nullptr},
    {"f", offsetof(ReanimatorTransform, mFrame), DefFieldType::DT_FLOAT, nullptr},
    {"a", offsetof(ReanimatorTransform, mAlpha), DefFieldType::DT_FLOAT, nullptr},
    {"i", offsetof(ReanimatorTransform, mImage), DefFieldType::DT_IMAGE, nullptr},
    {"font", offsetof(ReanimatorTransform, mFont), DefFieldType::DT_FONT, nullptr},
    {"text", offsetof(ReanimatorTransform, mText), DefFieldType::DT_STRING, nullptr},
    {"", 0x0, DefFieldType::DT_INVALID, nullptr},
});
} // namespace
const DefMap REANIMATOR_TRANSFORM_DEF_MAP = {
    gReanimatorTransformDefFields.data(),
    sizeof(ReanimatorTransform),
    ReanimatorTransformConstructor,
};

namespace {
auto gReanimatorTrackDefFields = std::to_array<DefField>({
    {"name", offsetof(ReanimatorTrack, mName), DefFieldType::DT_STRING, nullptr},
    {"t", offsetof(ReanimatorTrack, mTransforms), DefFieldType::DT_ARRAY, &REANIMATOR_TRANSFORM_DEF_MAP},
    {"", 0x0, DefFieldType::DT_INVALID, nullptr},
});
} // namespace
const DefMap REANIMATOR_TRACK_DEF_MAP = {gReanimatorTrackDefFields.data(), sizeof(ReanimatorTrack), ReanimatorTrackConstructor};

namespace {
auto gReanimatorDefFields = std::to_array<DefField>({
    {"track", offsetof(ReanimatorDefinition, mTracks), DefFieldType::DT_ARRAY, &REANIMATOR_TRACK_DEF_MAP},
    {"fps", offsetof(ReanimatorDefinition, mFPS), DefFieldType::DT_FLOAT, nullptr},
    {"", 0x0, DefFieldType::DT_INVALID, nullptr},
});
} // namespace
const DefMap REANIMATOR_DEF_MAP = {gReanimatorDefFields.data(), sizeof(ReanimatorDefinition), ReanimatorDefinitionConstructor};

namespace {
std::array<DefLoadResPath, 4> gDefLoadResPaths = {
    {
        {"IMAGE_", ""},
        {"IMAGE_", "particles/"},
        {"IMAGE_REANIM_", "reanim/"},
        {"IMAGE_REANIM_", "images/"},
    },
};
} // namespace

void *ParticleFieldConstructor(void *thePointer) {
  if (thePointer) {
    (static_cast<ParticleField *>(thePointer))->mX.mNodes = nullptr;
    (static_cast<ParticleField *>(thePointer))->mX.mCountNodes = 0;
    (static_cast<ParticleField *>(thePointer))->mY.mNodes = nullptr;
    (static_cast<ParticleField *>(thePointer))->mY.mCountNodes = 0;
    (static_cast<ParticleField *>(thePointer))->mFieldType = ParticleFieldType::FIELD_INVALID;
  }
  return thePointer;
}

void *TodEmitterDefinitionConstructor(void *thePointer) {
  if (thePointer) {
    memset(thePointer, 0, sizeof(TodEmitterDefinition));
    (static_cast<TodEmitterDefinition *>(thePointer))->mImageFrames = 1;
    (static_cast<TodEmitterDefinition *>(thePointer))->mEmitterType = EmitterType::EMITTER_BOX;
    (static_cast<TodEmitterDefinition *>(thePointer))->mName = "";
    (static_cast<TodEmitterDefinition *>(thePointer))->mOnDuration = "";
    (static_cast<TodEmitterDefinition *>(thePointer))->mImageRow = 0;
    (static_cast<TodEmitterDefinition *>(thePointer))->mImageCol = 0;
    (static_cast<TodEmitterDefinition *>(thePointer))->mAnimated = 0;
    (static_cast<TodEmitterDefinition *>(thePointer))->mImage = nullptr;
  }
  return thePointer;
}

void *TodParticleDefinitionConstructor(void *thePointer) {
  if (thePointer) {
    (static_cast<TodParticleDefinition *>(thePointer))->mEmitterDefs = nullptr;
    (static_cast<TodParticleDefinition *>(thePointer))->mEmitterDefCount = 0;
  }
  return thePointer;
}

void *TrailDefinitionConstructor(void *thePointer) {
  if (thePointer) {
    memset(thePointer, 0, sizeof(TrailDefinition));
    (static_cast<TrailDefinition *>(thePointer))->mMinPointDistance = 1.0f;
    (static_cast<TrailDefinition *>(thePointer))->mMaxPoints = 2;
    (static_cast<TrailDefinition *>(thePointer))->mTrailFlags = 0U;
    (static_cast<TrailDefinition *>(thePointer))->mImage = nullptr;
  }
  return thePointer;
}

void *ReanimatorTransformConstructor(void *thePointer) {
  if (thePointer) {
    (static_cast<ReanimatorTransform *>(thePointer))->mTransX = DEFAULT_FIELD_PLACEHOLDER;
    (static_cast<ReanimatorTransform *>(thePointer))->mTransY = DEFAULT_FIELD_PLACEHOLDER;
    (static_cast<ReanimatorTransform *>(thePointer))->mSkewX = DEFAULT_FIELD_PLACEHOLDER;
    (static_cast<ReanimatorTransform *>(thePointer))->mSkewY = DEFAULT_FIELD_PLACEHOLDER;
    (static_cast<ReanimatorTransform *>(thePointer))->mScaleX = DEFAULT_FIELD_PLACEHOLDER;
    (static_cast<ReanimatorTransform *>(thePointer))->mScaleY = DEFAULT_FIELD_PLACEHOLDER;
    (static_cast<ReanimatorTransform *>(thePointer))->mFrame = DEFAULT_FIELD_PLACEHOLDER;
    (static_cast<ReanimatorTransform *>(thePointer))->mAlpha = DEFAULT_FIELD_PLACEHOLDER;
    (static_cast<ReanimatorTransform *>(thePointer))->mImage = nullptr;
    (static_cast<ReanimatorTransform *>(thePointer))->mFont = nullptr;
    (static_cast<ReanimatorTransform *>(thePointer))->mText = "";
  }
  return thePointer;
}

void *ReanimatorTrackConstructor(void *thePointer) {
  if (thePointer) {
    (static_cast<ReanimatorTrack *>(thePointer))->mName = "";
    (static_cast<ReanimatorTrack *>(thePointer))->mTransforms = nullptr;
    (static_cast<ReanimatorTrack *>(thePointer))->mTransformCount = 0;
  }
  return thePointer;
}

void *ReanimatorDefinitionConstructor(void *thePointer) {
  if (thePointer) {
    (static_cast<ReanimatorDefinition *>(thePointer))->mTracks = nullptr;
    (static_cast<ReanimatorDefinition *>(thePointer))->mTrackCount = 0;
    (static_cast<ReanimatorDefinition *>(thePointer))->mFPS = 12.0f;
    (static_cast<ReanimatorDefinition *>(thePointer))->mReanimAtlas = nullptr;
  }
  return thePointer;
}

void *DefinitionAlloc(size_t theSize) {
  void *aPtr = new char[theSize]();
  TOD_ASSERT(aPtr);
  return aPtr;
}

void DefinitionFree(void *&theMemory) {
  delete[] static_cast<char *>(theMemory);
  theMemory = nullptr;
}

bool DefinitionLoadImage(Image **theImage, const std::string &theName) {
  // If the texture file path does not exist, there is no need to obtain the texture.
  if (theName.empty()) {
    *theImage = nullptr;
    return true;
  }

  // Try using File Explorer to load textures from XML.
  Image *anImage = static_cast<Image *>(gSexyAppBase->mResourceManager->LoadImage(theName));
  if (anImage) {
    *theImage = anImage;
    return true;
  }

  // Manually load textures from possible texture paths.
  for (const DefLoadResPath &aLoadResPath : gDefLoadResPaths) {
    const size_t aNameLen = theName.size();
    const size_t aPrefixLen = strlen(aLoadResPath.mPrefix);
    if (aPrefixLen < aNameLen) {
      std::string const aPathToTry = aLoadResPath.mDirectory + theName.substr(aPrefixLen, aNameLen);
      SharedImageRef aImageRef = gSexyAppBase->GetSharedImage(aPathToTry, {}, nullptr);
      if (static_cast<Image *>(aImageRef) != nullptr) {
        TodAddImageToMap(&aImageRef, theName);
        TodMarkImageForSanding(static_cast<Image *>(aImageRef));
        *theImage = static_cast<Image *>(aImageRef);
        return true;
      }
    }
  }
  return false;
}

bool DefinitionLoadFont(Font **theFont, const std::string &theName) {
  Font *aFont = gSexyAppBase->mResourceManager->LoadFont(theName);
  *theFont = aFont;
  return aFont != nullptr;
}

bool DefinitionLoadXML(const std::string &theFileName, const DefMap *theDefMap, void *theDefinition) {
  return DefinitionCompileAndLoad(theFileName, theDefMap, theDefinition);
}

namespace {
size_t DefCacheRemaining(const void *theReadPtr, const void *theReadEnd) {
  const auto *aRead = static_cast<const char *>(theReadPtr);
  const auto *anEnd = static_cast<const char *>(theReadEnd);
  return aRead <= anEnd ? static_cast<size_t>(anEnd - aRead) : 0U;
}
} // namespace

bool DefCacheRead(void *&theReadPtr, const void *theReadEnd, void *theDest, size_t theSize) {
  if (theSize > DefCacheRemaining(theReadPtr, theReadEnd)) {
    return false;
  }
  SMemR(theReadPtr, theDest, theSize);
  return true;
}

bool DefReadFromCacheArray(void *&theReadPtr, const void *theReadEnd, DefinitionArrayDef *theArray, const DefMap *theDefMap) {
  theArray->mArrayData = nullptr;
  theArray->mArrayCount = 0;

  if (theDefMap == nullptr || theDefMap->mDefSize <= 0) {
    return false;
  }

  uint32_t anArraySize = 0;
  if (!DefCacheRead(theReadPtr, theReadEnd, &anArraySize, sizeof(uint32_t))) { // Read the amount of elements in the array
    return false;
  }
  if (anArraySize == 0) { // If there are no instances of the class, then there is no need to read them.
    return true;
  }

  // Every serialized element takes at least one 4-byte field, which bounds a sane element count
  if (anArraySize > DefCacheRemaining(theReadPtr, theReadEnd) / sizeof(uint32_t)) {
    return false;
  }
  if (anArraySize > static_cast<uint32_t>(INT_MAX) ||
      static_cast<size_t>(anArraySize) > SIZE_MAX / static_cast<size_t>(theDefMap->mDefSize)) {
    return false;
  }

  size_t const aArraySize = static_cast<size_t>(theDefMap->mDefSize) * anArraySize;
  void *aData = DefinitionAlloc(aArraySize); // Allocate memory and initialize it with 0.
  if (aData == nullptr) {
    return false;
  }
  theArray->mArrayData = aData;
  theArray->mArrayCount = static_cast<int>(anArraySize);
  for (int i = 0; i < theArray->mArrayCount; i++) {
    void *aElement = static_cast<uint8_t *>(aData) + static_cast<size_t>(theDefMap->mDefSize) * i;
    if (!DefMapReadFromCache(theReadPtr, theReadEnd, theDefMap, aElement)) // The last parameter represents pData[i].
    {
      for (int j = 0; j <= i; j++) {
        DefinitionFreeMap(theDefMap, static_cast<uint8_t *>(aData) + static_cast<size_t>(theDefMap->mDefSize) * j);
      }
      DefinitionFree(aData);
      theArray->mArrayData = nullptr;
      theArray->mArrayCount = 0;
      return false;
    }
  }

  return true;
}

bool DefReadFromCacheFloatTrack(void *&theReadPtr, const void *theReadEnd, FloatParameterTrack *theTrack) {
  theTrack->mNodes = nullptr;
  theTrack->mCountNodes = 0;

  int aCountNodes = 0;
  if (!DefCacheRead(theReadPtr, theReadEnd, &aCountNodes, sizeof(int))) {
    return false;
  }
  if (aCountNodes < 0 ||
      static_cast<size_t>(aCountNodes) > DefCacheRemaining(theReadPtr, theReadEnd) / sizeof(FloatParameterTrackNode)) {
    return false;
  }

  if (aCountNodes > 0) {
    size_t const aSize = static_cast<size_t>(aCountNodes) * sizeof(FloatParameterTrackNode);
    auto *aPtr = static_cast<FloatParameterTrackNode *>(DefinitionAlloc(aSize));
    theTrack->mNodes = aPtr;
    theTrack->mCountNodes = aCountNodes;
    SMemR(theReadPtr, aPtr, aSize);
  }
  return true;
}
bool DefReadFromCacheInt(void *&theReadPtr, const void *theReadEnd, int *theInt) {
  int aValue = 0;
  if (!DefCacheRead(theReadPtr, theReadEnd, &aValue, sizeof(int))) {
    return false;
  }
  *theInt = aValue;
  return true;
}

bool DefReadFromCacheFloat(void *&theReadPtr, const void *theReadEnd, float *theFloat) {
  float aValue = 0.0f;
  if (!DefCacheRead(theReadPtr, theReadEnd, &aValue, sizeof(float))) {
    return false;
  }
  *theFloat = aValue;
  return true;
}

bool DefReadFromCacheFlag(void *&theReadPtr, const void *theReadEnd, uint32_t *theFlag) {
  uint32_t aValue = 0;
  if (!DefCacheRead(theReadPtr, theReadEnd, &aValue, sizeof(uint32_t))) {
    return false;
  }
  *theFlag = aValue;
  return true;
}

bool DefReadFromCacheString(void *&theReadPtr, const void *theReadEnd, const char **theString) {
  *theString = "";

  uint32_t aLen = 0;
  if (!DefCacheRead(theReadPtr, theReadEnd, &aLen, sizeof(uint32_t))) {
    return false;
  }
  TOD_ASSERT(aLen <= 100000);
  if (aLen > DefCacheRemaining(theReadPtr, theReadEnd)) {
    return false;
  }

  if (aLen != 0) {
    char *aPtr = static_cast<char *>(DefinitionAlloc(aLen + 1));
    *theString = aPtr;
    SMemR(theReadPtr, aPtr, aLen);
    aPtr[aLen] = '\0';
  }
  return true;
}

bool DefReadFromCacheVector2(void *&theReadPtr, const void *theReadEnd, glm::vec2 *theVector) {
  std::array<float, 2> aCoordinates;
  if (!DefCacheRead(theReadPtr, theReadEnd, aCoordinates.data(), aCoordinates.size() * sizeof(float))) {
    return false;
  }
  *theVector = {aCoordinates[0], aCoordinates[1]};
  return true;
}

// Reads a length-prefixed resource name
namespace {
bool DefReadFromCacheResourceName(void *&theReadPtr, const void *theReadEnd, std::string &theName) {
  uint32_t aLen = 0;
  if (!DefCacheRead(theReadPtr, theReadEnd, &aLen, sizeof(uint32_t))) {
    return false;
  }
  if (aLen > DefCacheRemaining(theReadPtr, theReadEnd)) {
    return false;
  }

  theName.assign(static_cast<const char *>(theReadPtr), aLen);
  theReadPtr = (static_cast<char *>(theReadPtr) + aLen);
  return true;
}
} // namespace

bool DefReadFromCacheImage(void *&theReadPtr, const void *theReadEnd, Image **theImage) {
  *theImage = nullptr;

  // Read the length of the string and then read the string based on that length
  std::string aImageName;
  if (!DefReadFromCacheResourceName(theReadPtr, theReadEnd, aImageName)) {
    return false;
  }

  return aImageName.c_str()[0] == '\0' || DefinitionLoadImage(theImage, aImageName);
}

bool DefReadFromCacheFont(void *&theReadPtr, const void *theReadEnd, Font **theFont) {
  *theFont = nullptr;

  // Read the length of the string and then read the string based on that length
  std::string aFontName;
  if (!DefReadFromCacheResourceName(theReadPtr, theReadEnd, aFontName)) {
    return false;
  }

  return aFontName.c_str()[0] == '\0' || DefinitionLoadFont(theFont, aFontName);
}

bool DefMapReadFromCache(void *&theReadPtr, const void *theReadEnd, DefMap const *theDefMap, void *theDefinition) {
  for (DefField const *aField = theDefMap->mMapFields; *aField->mFieldName != '\0'; aField++) {
    bool aSucceed = true;
    void *aDest = (static_cast<char *>(theDefinition) + aField->mFieldOffset);
    switch (aField->mFieldType) {
    case DefFieldType::DT_ENUM:
    case DefFieldType::DT_INT:
      aSucceed = DefReadFromCacheInt(theReadPtr, theReadEnd, static_cast<int *>(aDest));
      break;
    case DefFieldType::DT_FLOAT:
      aSucceed = DefReadFromCacheFloat(theReadPtr, theReadEnd, static_cast<float *>(aDest));
      break;
    case DefFieldType::DT_FLAGS:
      aSucceed = DefReadFromCacheFlag(theReadPtr, theReadEnd, static_cast<uint32_t *>(aDest));
      break;
    case DefFieldType::DT_STRING:
      aSucceed = DefReadFromCacheString(theReadPtr, theReadEnd, static_cast<const char **>(aDest));
      break;
    case DefFieldType::DT_VECTOR2:
      aSucceed = DefReadFromCacheVector2(theReadPtr, theReadEnd, static_cast<glm::vec2 *>(aDest));
      break;
    case DefFieldType::DT_ARRAY:
      aSucceed = DefReadFromCacheArray(theReadPtr, theReadEnd, static_cast<DefinitionArrayDef *>(aDest), static_cast<const DefMap *>(aField->mExtraData));
      break;
    case DefFieldType::DT_IMAGE:
      aSucceed = DefReadFromCacheImage(theReadPtr, theReadEnd, static_cast<Image **>(aDest));
      break;
    case DefFieldType::DT_FONT:
      aSucceed = DefReadFromCacheFont(theReadPtr, theReadEnd, static_cast<Font **>(aDest));
      break;
    case DefFieldType::DT_TRACK_FLOAT:
      aSucceed = DefReadFromCacheFloatTrack(theReadPtr, theReadEnd, static_cast<FloatParameterTrack *>(aDest));
      break;
    default:
      break;
    }

    if (!aSucceed) {
      return false;
    }
  }
  return true;
}

namespace {
std::vector<uint8_t> DefinitionUncompressCompiledBuffer(const CompiledDefinitionHeader &theHeader,
                                                        const uint8_t *theCompressedBuffer,
                                                        size_t theCompressedBufferSize,
                                                        const std::string &theCompiledFilePath) {
  if (theCompressedBufferSize < 8) {
    TodTraceAndLog("[TodLib] - Compile def too small: {}", theCompiledFilePath);
    return {};
  }

  constexpr uint32_t MAX_UNCOMPRESSED_DEF_SIZE = 64U * 1024U * 1024U;
  if (theHeader.mUncompressedSize == 0 || theHeader.mUncompressedSize > MAX_UNCOMPRESSED_DEF_SIZE) {
    TodTraceAndLog("[TodLib] - Invalid uncompressed size: {}", theCompiledFilePath);
    return {};
  }

  std::vector<uint8_t> aBuffer(theHeader.mUncompressedSize);
  uLongf aDestLen = theHeader.mUncompressedSize;
  const int aResult = uncompress(aBuffer.data(), &aDestLen, theCompressedBuffer, static_cast<uLong>(theCompressedBufferSize));
  if (aResult != Z_OK || aDestLen != theHeader.mUncompressedSize) {
    return {};
  }
  return aBuffer;
}
} // namespace

bool DefinitionReadCompiledFile(const std::string &theCompiledFilePath, const DefMap *theDefMap, void *theDefinition) {
  const auto aFile = gPakInterface.ReadFile(theCompiledFilePath);
  if (!aFile) {
    return false;
  }
  if (aFile->empty() || aFile->size() > INT32_MAX) {
    TodTraceAndLog("[TodLib] - Invalid compiled file size: {}", theCompiledFilePath);
    return false;
  }

  CompiledDefinitionHeader aHeader{};
  if (aFile->size() >= sizeof(aHeader)) {
    std::memcpy(&aHeader, aFile->data(), sizeof(aHeader));
  }
  if (aHeader.mCookie == COMPILED_DEFINITION_MAGIC &&
      aHeader.mDataOffset >= sizeof(aHeader) && aHeader.mDataOffset <= aFile->size()) {
    auto aData = DefinitionUncompressCompiledBuffer(aHeader, aFile->data() + aHeader.mDataOffset,
                                                    aFile->size() - aHeader.mDataOffset, theCompiledFilePath);
    if (aData.empty()) {
      TodTraceAndLog("[TodLib] - Failed to uncompress: {}", theCompiledFilePath);
      return false;
    }

    void *aReadPtr = aData.data();
    if (!DefMapReadFromCache(aReadPtr, aData.data() + aData.size(), theDefMap, theDefinition)) {
      TodTraceAndLog("[TodLib] - Failed to read from cache: {}", theCompiledFilePath);
      return false;
    }
    return true;
  }

#if SEXY_IS_X86
  if (LegacyDefinition::DefinitionReadCompiledFile(theCompiledFilePath, theDefMap, theDefinition)) {
    TodTraceAndLog("[TodLib] - Converting a Legacy Compiled Definition: \"{}\" to the New Format", theCompiledFilePath);
    DefinitionWriteCompiledFile(theCompiledFilePath, theDefMap, theDefinition);
    return true;
  }
#else
  TodTraceAndLog("[TodLib] - Cache is not valid: {}", theCompiledFilePath);
#endif
  return false;
}

std::string DefinitionGetCompiledFilePathFromXMLFilePath(const std::string &theXMLFilePath) {
  return "compiled/" + theXMLFilePath + ".compiled";
}

bool DefinitionIsCompiled(const std::string &theXMLFilePath) {
  std::string const aCompiledFilePath = DefinitionGetCompiledFilePathFromXMLFilePath(theXMLFilePath);
  // Unlike the original game, this doesn't check whether the XML file is newer
  return gPakInterface.FileExists(aCompiledFilePath);
}

void DefinitionFillWithDefaults(DefMap const *theDefMap, void *theDefinition) {
  memset(theDefinition, 0, theDefMap->mDefSize); // Initialize theDefinition to 0.
  for (DefField const *aField = theDefMap->mMapFields; *aField->mFieldName != '\0';
       aField++) {
    if (aField->mFieldType == DefFieldType::DT_STRING) {
      void *aFieldAddress = static_cast<char *>(theDefinition) + aField->mFieldOffset;
      *static_cast<const char **>(aFieldAddress) = "";
    }
  }
}

namespace {
template <typename... Args>
void DefinitionXmlError(XMLParser *theXmlParser, std::format_string<Args...> theFormat, Args &&...theArgs) {
  TodTraceAndLog("[TodLib] - {}({}): XML Definition Error: {}", theXmlParser->GetFileName(),
                 theXmlParser->GetCurrentLineNum(), std::format(theFormat, std::forward<Args>(theArgs)...));
}

bool ReadFloatToken(const char *&theNext, float &theValue) {
  char *anEnd = nullptr;
  errno = 0;
  const float aValue = std::strtof(theNext, &anEnd);
  if (anEnd == theNext || errno == ERANGE || !std::isfinite(aValue)) {
    return false;
  }
  theValue = aValue;
  theNext = anEnd;
  return true;
}
} // namespace

bool DefinitionReadXMLString(XMLParser *theXmlParser, std::string &theValue) {
  XMLElement aXMLElement;
  if (!theXmlParser->NextElement(&aXMLElement)) // Read the next XML element
  {
    DefinitionXmlError(theXmlParser, "Missing element value");
    return false;
  }
  if (aXMLElement.mType == XMLElement::TYPE_END) { // Processing ends when the end tag is read.
    return true;
  }
  if (
      aXMLElement.mType !=
      XMLElement::
          TYPE_ELEMENT) // Apart from the closing tag, under normal circumstances, the content read here should be the defined main text.
  {
    DefinitionXmlError(theXmlParser, "unknown element type");
    return false;
  }

  theValue = aXMLElement.mValue; // Assigning values ​​to output parameters

  if (!theXmlParser->NextElement(&aXMLElement)) // Continue reading the next XML element
  {
    DefinitionXmlError(theXmlParser, "Can't read element end");
    return false;
  }
  if (aXMLElement.mType != XMLElement::TYPE_END) // Normally, what should be read here is the end tag.
  {
    DefinitionXmlError(theXmlParser, "Missing element end");
    return false;
  }
  return true;
}

bool DefSymbolValueFromString(DefSymbol const *theSymbolMap, const char *theName, int *theResultValue) {
  while (theSymbolMap->mSymbolName != nullptr) {
    if (CompareNoCase(theName, theSymbolMap->mSymbolName) == 0) {
      *theResultValue = theSymbolMap->mSymbolValue;
      return true;
    }
    theSymbolMap++;
  }
  return false;
}

bool DefinitionReadIntField(XMLParser *theXmlParser, int *theValue) {
  std::string aStringValue;
  if (!DefinitionReadXMLString(theXmlParser, aStringValue)) {
    return false;
  }

  char *anEnd = nullptr;
  errno = 0;
  const long aValue = std::strtol(aStringValue.c_str(), &anEnd, 10);
  if (anEnd != aStringValue.c_str() && errno != ERANGE && std::in_range<int>(aValue)) {
    *theValue = static_cast<int>(aValue);
    return true;
  }

  DefinitionXmlError(theXmlParser, "Can't parse int value '{}'", aStringValue);
  return false;
}

bool DefinitionReadFloatField(XMLParser *theXmlParser, float *theValue) {
  std::string aStringValue;
  if (!DefinitionReadXMLString(theXmlParser, aStringValue)) {
    return false;
  }

  const char *aNext = aStringValue.c_str();
  if (ReadFloatToken(aNext, *theValue)) {
    return true;
  }

  DefinitionXmlError(theXmlParser, "Can't parse float value '{}'", aStringValue);
  return false;
}

bool DefinitionReadStringField(XMLParser *theXmlParser, char **theValue) {
  std::string aStringValue;
  if (!DefinitionReadXMLString(theXmlParser, aStringValue)) {
    return false;
  }

  *theValue = static_cast<char *>(DefinitionAlloc(aStringValue.size() + 1));
  std::memcpy(*theValue, aStringValue.c_str(), aStringValue.size() + 1);
  return true;
}

bool DefinitionReadEnumField(XMLParser *theXmlParser, int *theValue, const DefSymbol *theSymbolMap) {
  std::string aStringValue;
  if (!DefinitionReadXMLString(theXmlParser, aStringValue)) {
    return false;
  }

  if (DefSymbolValueFromString(theSymbolMap, aStringValue.c_str(), theValue)) {
    return true;
  }

  DefinitionXmlError(theXmlParser, "Can't parse enum value '{}'", aStringValue);
  return false;
}

bool DefinitionReadVector2Field(XMLParser *theXmlParser, glm::vec2 *theValue) {
  std::string aStringValue;
  if (!DefinitionReadXMLString(theXmlParser, aStringValue)) {
    return false;
  }

  const char *aNext = aStringValue.c_str();
  if (ReadFloatToken(aNext, theValue->x) && ReadFloatToken(aNext, theValue->y)) {
    return true;
  }

  DefinitionXmlError(theXmlParser, "Can't parse vector2 value '{}'", aStringValue);
  return false;
}

bool DefinitionReadArrayField(XMLParser *theXmlParser, DefinitionArrayDef *theArray, DefField const *theField) {
  const auto *aDefMap = static_cast<const DefMap *>(theField->mExtraData);

  if (aDefMap == nullptr || aDefMap->mDefSize <= 0) {
    return false;
  }

  if (theArray->mArrayCount == 0) {
    theArray->mArrayCount = 1;
    theArray->mArrayData = DefinitionAlloc(aDefMap->mDefSize);
    if (theArray->mArrayData == nullptr) {
      theArray->mArrayCount = 0;
      return false;
    }
  } else {
    // When theArray already contains elements, and the number of elements is a power of 2.
    if (theArray->mArrayCount >= 1 &&
        std::has_single_bit(static_cast<unsigned int>(theArray->mArrayCount))) {
      size_t const aNewCount = static_cast<size_t>(theArray->mArrayCount) * 2;
      if (aNewCount > SIZE_MAX / static_cast<size_t>(aDefMap->mDefSize)) {
        return false;
      }
      void *anNewData = DefinitionAlloc(aNewCount * static_cast<size_t>(aDefMap->mDefSize));
      if (anNewData == nullptr) {
        return false;
      }
      memcpy(anNewData, theArray->mArrayData, static_cast<size_t>(theArray->mArrayCount) * static_cast<size_t>(aDefMap->mDefSize));
      DefinitionFree(theArray->mArrayData);
      theArray->mArrayData = anNewData;
    }
    theArray->mArrayCount++;
  }

  if (DefinitionLoadMap(theXmlParser, aDefMap,
                        static_cast<unsigned char *>(theArray->mArrayData) + aDefMap->mDefSize * (theArray->mArrayCount - 1))) {
    return true;
  }

  DefinitionXmlError(theXmlParser, "failed to read sub def");
  return false;
}

namespace {
auto gDefTrackEaseSymbols = std::to_array<DefSymbol>({
    {static_cast<int>(TodCurves::CURVE_EASE_IN_OUT_WEAK), "EaseInOutWeak"},
    {static_cast<int>(TodCurves::CURVE_FAST_IN_OUT_WEAK), "FastInOutWeak"},
    {static_cast<int>(TodCurves::CURVE_EASE_IN_OUT), "EaseInOut"},
    {static_cast<int>(TodCurves::CURVE_FAST_IN_OUT), "FastInOut"},
    {static_cast<int>(TodCurves::CURVE_EASE_IN), "EaseIn"},
    {static_cast<int>(TodCurves::CURVE_EASE_OUT), "EaseOut"},
    {static_cast<int>(TodCurves::CURVE_EASE_SIN_WAVE), "EaseSinWave"},
    {static_cast<int>(TodCurves::CURVE_BOUNCE_FAST_MIDDLE), "BounceFastMiddle"},
    {static_cast<int>(TodCurves::CURVE_BOUNCE_SLOW_MIDDLE), "BounceSlowMiddle"},
    {static_cast<int>(TodCurves::CURVE_BOUNCE), "Bounce"},
    {static_cast<int>(TodCurves::CURVE_SIN_WAVE), "SinWave"},
    {static_cast<int>(TodCurves::CURVE_LINEAR), "Linear"},
});
} // namespace

namespace {

// Reads the text form of a float track, a list of "value[,time] [curve]" or "[low [distribution] high][,time]".
class FloatTrackParser {
public:
  explicit FloatTrackParser(const std::string &theText) : mNext(theText.c_str()) {
  }

  // Returns nothing if the text is malformed.
  std::optional<std::vector<FloatParameterTrackNode>> Parse() {
    std::vector<FloatParameterTrackNode> aNodes;
    if (AtEnd()) {
      return std::nullopt;
    }

    NodeResult aResult = NodeResult::MORE;
    while (aResult == NodeResult::MORE) {
      FloatParameterTrackNode &aNode = aNodes.emplace_back();
      aNode.mTime = -1;
      aNode.mCurveType = TodCurves::CURVE_LINEAR;
      aNode.mDistribution = TodCurves::CURVE_LINEAR;
      aResult = *mNext == '[' ? ParseRange(aNode) : ParseValue(aNode);
      if (aResult == NodeResult::MORE && AtEnd()) {
        return std::nullopt;
      }
    }
    if (aResult == NodeResult::FAILED) {
      return std::nullopt;
    }
    return aNodes;
  }

private:
  enum class NodeResult {
    MORE,
    LAST,
    FAILED,
  };

  bool AtEnd() const {
    return *mNext == '\0';
  }

  std::optional<TodCurves> ReadCurve() {
    for (const DefSymbol &aSymbol : gDefTrackEaseSymbols) {
      const size_t aLen = strlen(aSymbol.mSymbolName);
      if (strncmp(aSymbol.mSymbolName, mNext, aLen) == 0) {
        mNext += aLen;
        return static_cast<TodCurves>(aSymbol.mSymbolValue);
      }
    }
    return std::nullopt;
  }

  // Reads an optional time and the separator after it.
  NodeResult ReadTime(FloatParameterTrackNode &theNode) {
    if (*mNext == ',') {
      mNext++;
      float aTime = 0;
      if (!ReadFloatToken(mNext, aTime)) {
        return NodeResult::FAILED;
      }
      theNode.mTime = aTime * 0.01;
    }
    if (AtEnd()) {
      return NodeResult::LAST;
    }
    mNext++;
    return NodeResult::MORE;
  }

  NodeResult ParseRange(FloatParameterTrackNode &theNode) {
    mNext++;
    if (!ReadFloatToken(mNext, theNode.mLowValue)) {
      return NodeResult::FAILED;
    }
    theNode.mHighValue = theNode.mLowValue;

    if (*mNext != ']') {
      if (AtEnd()) {
        return NodeResult::FAILED;
      }
      mNext++; // space (' ')

      if (std::optional<TodCurves> aDistribution = ReadCurve()) {
        theNode.mDistribution = *aDistribution;
        if (*mNext == ' ') {
          mNext++;
        }
      }
      // The high value is optional
      if (*mNext != ']' && !ReadFloatToken(mNext, theNode.mHighValue)) {
        return NodeResult::FAILED;
      }
    }
    if (*mNext != ']') {
      return NodeResult::FAILED;
    }
    mNext++;
    return AtEnd() ? NodeResult::LAST : ReadTime(theNode);
  }

  NodeResult ParseValue(FloatParameterTrackNode &theNode) {
    if (!ReadFloatToken(mNext, theNode.mLowValue)) {
      return NodeResult::FAILED;
    }
    theNode.mHighValue = theNode.mLowValue;

    NodeResult const aResult = ReadTime(theNode);
    if (aResult != NodeResult::MORE) {
      return aResult;
    }

    if (std::optional<TodCurves> aCurve = ReadCurve()) {
      theNode.mCurveType = *aCurve;
      if (AtEnd()) {
        return NodeResult::LAST;
      }
      mNext++;
    }
    return NodeResult::MORE;
  }

  const char *mNext;
};

// Spreads the nodes without a time evenly between the ones that have one.
void FillTrackTimes(std::vector<FloatParameterTrackNode> &theNodes) {
  float aLow = 0.0f;
  size_t aFirst = 0;
  do {
    size_t aNextTimed = aFirst;
    while (aNextTimed < theNodes.size() && theNodes[aNextTimed].mTime < 0.0f) {
      ++aNextTimed;
    }
    // The track ends at 1 if there is no further time
    const float aHigh = aNextTimed < theNodes.size() ? theNodes[aNextTimed].mTime : 1.0f;

    for (size_t i = aFirst; i < aNextTimed; ++i) {
      const size_t aLast = aNextTimed - 1;
      float aInterp = 0.0f;
      if (aLast != aFirst) {
        aInterp = static_cast<float>(i - aFirst) / static_cast<float>(aLast - aFirst);
      } else {
        aInterp = aFirst == 0 ? 0.0f : 1.0f;
      }
      theNodes[i].mTime = aHigh * aInterp + aLow * (1 - aInterp);
    }

    aFirst = aNextTimed + 1;
    aLow = aHigh;
  } while (aFirst < theNodes.size());
}

} // namespace

// Read FloatTrackField from Definition XML
// Implementation originally by @Patoke, tweaked by @Electr0Gunner
bool DefinitionReadFloatTrackField(XMLParser *theXmlParser, FloatParameterTrack *theTrack) {
  std::string aStringValue;
  if (!DefinitionReadXMLString(theXmlParser, aStringValue)) {
    return false;
  }

  theTrack->mCountNodes = 0;
  std::optional<std::vector<FloatParameterTrackNode>> aNodes = FloatTrackParser(aStringValue).Parse();
  if (!aNodes) {
    return false;
  }

  FillTrackTimes(*aNodes);

  const size_t aSize = aNodes->size() * sizeof(FloatParameterTrackNode);
  theTrack->mCountNodes = static_cast<int>(aNodes->size());
  theTrack->mNodes = static_cast<FloatParameterTrackNode *>(DefinitionAlloc(static_cast<int>(aSize)));
  std::memcpy(theTrack->mNodes, aNodes->data(), aSize);
  return true;
}

bool DefinitionReadFlagField(XMLParser *theXmlParser, const std::string &theElementName, uint32_t *theResultValue,
                             const DefSymbol *theSymbolMap) {
  int aValue = 0;
  if (!DefSymbolValueFromString(theSymbolMap, theElementName.c_str(), &aValue) ||
      aValue < 0 || aValue >= std::numeric_limits<uint32_t>::digits) {
    return false;
  }

  std::string aStringValue;
  if (!DefinitionReadXMLString(theXmlParser, aStringValue)) {
    return false;
  }

  float aFlagFloat = 0.0f;
  const char *aNext = aStringValue.c_str();
  if (!ReadFloatToken(aNext, aFlagFloat)) {
    DefinitionXmlError(theXmlParser, "Can't parse int value '{}'", aStringValue);
    return false;
  }
  SetBit(*theResultValue, aValue, std::trunc(aFlagFloat) != 0.0f);
  return true;
}

bool DefinitionReadImageField(XMLParser *theXmlParser, Image **theImage) {
  std::string aStringValue;
  if (!DefinitionReadXMLString(theXmlParser, aStringValue)) {
    return false;
  }

  if (DefinitionLoadImage(theImage, aStringValue)) {
    return true;
  }

  std::string const aMessgae =
      std::format("Failed to find image '{}' in {}", aStringValue, theXmlParser->GetFileName());
  TodErrorMessageBox(aMessgae, "[TodLib] - Missing Image");
  return false;
}

bool DefinitionReadFontField(XMLParser *theXmlParser, Font **theFont) {
  std::string aStringValue;
  if (!DefinitionReadXMLString(theXmlParser, aStringValue)) {
    return false;
  }

  if (DefinitionLoadFont(theFont, aStringValue)) {
    return true;
  }

  std::string const aMessgae =
      std::format("Failed to find font '{}' in {}", aStringValue, theXmlParser->GetFileName());
  TodErrorMessageBox(aMessgae, "[TodLib] - Missing Font");
  return false;
}

bool DefinitionReadField(XMLParser *theXmlParser, DefMap const *theDefMap, void *theDefinition, bool *theDone) {
  if (theXmlParser->HasFailed()) {
    return false;
  }

  XMLElement aXMLElement;

  if (!theXmlParser->NextElement(&aXMLElement)) {
    *theDone = true; // We finished the file
    return true;
  }
  if (aXMLElement.mType == XMLElement::TYPE_END) {
    *theDone = true; // We reached the end of the field
    return true;
  }
  if (aXMLElement.mType !=
      XMLElement::
          TYPE_START) // Normally, the start tag should be read here, while other content is read in subsequent corresponding functions.
  {
    DefinitionXmlError(theXmlParser, "Missing element start");
    return false;
  }

  for (const DefField *aField = theDefMap->mMapFields; *aField->mFieldName != '\0'; aField++) {
    void *aVar = (static_cast<char *>(theDefinition) + aField->mFieldOffset);
    if (aField->mFieldType == DefFieldType::DT_FLAGS &&
        DefinitionReadFlagField(theXmlParser, aXMLElement.mValue, static_cast<uint32_t *>(aVar), static_cast<const DefSymbol *>(aField->mExtraData))) {
      return true;
    }

    if (CompareNoCase(aXMLElement.mValue, aField->mFieldName) ==
        0) // Determine if aXMLElement is defined as the member variable.
    {
      bool aSuccess = false;
      switch (aField->mFieldType) {
      case DefFieldType::DT_INT:
        aSuccess = DefinitionReadIntField(theXmlParser, static_cast<int *>(aVar));
        break;
      case DefFieldType::DT_FLOAT:
        aSuccess = DefinitionReadFloatField(theXmlParser, static_cast<float *>(aVar));
        break;
      case DefFieldType::DT_STRING:
        aSuccess = DefinitionReadStringField(theXmlParser, static_cast<char **>(aVar));
        break;
      case DefFieldType::DT_ENUM:
        aSuccess = DefinitionReadEnumField(theXmlParser, static_cast<int *>(aVar), static_cast<const DefSymbol *>(aField->mExtraData));
        break;
      case DefFieldType::DT_VECTOR2:
        aSuccess = DefinitionReadVector2Field(theXmlParser, static_cast<glm::vec2 *>(aVar));
        break;
      case DefFieldType::DT_ARRAY:
        aSuccess = DefinitionReadArrayField(theXmlParser, static_cast<DefinitionArrayDef *>(aVar), aField);
        break;
      case DefFieldType::DT_TRACK_FLOAT:
        aSuccess = DefinitionReadFloatTrackField(theXmlParser, static_cast<FloatParameterTrack *>(aVar));
        break;
      case DefFieldType::DT_IMAGE:
        aSuccess = DefinitionReadImageField(theXmlParser, static_cast<Image **>(aVar));
        break;
      case DefFieldType::DT_FONT:
        aSuccess = DefinitionReadFontField(theXmlParser, static_cast<Font **>(aVar));
        break;
      default:
        TOD_ASSERT(false);
        break;
      }
      if (aSuccess) {
        return true;
      }

      DefinitionXmlError(theXmlParser, "Failed to read '{}' field", aXMLElement.mValue);
      return false;
    }
  }
  DefinitionXmlError(theXmlParser, "Ignoring unknown element '{}'",
                     aXMLElement.mValue); // When no member variables are defined in aXMLElement
  return false;
}

bool DefinitionLoadMap(XMLParser *theXmlParser, const DefMap *theDefMap, void *theDefinition) {
  if (theDefMap->mConstructorFunc) {
    theDefMap->mConstructorFunc(theDefinition); // Construct theDefinition using the constructor
  } else {
    DefinitionFillWithDefaults(theDefMap, theDefinition); // TheDefinition is populated with the default value.
  }

  bool aDone = false;
  while (!aDone) {
    if (!DefinitionReadField(theXmlParser, theDefMap, theDefinition, &aDone)) {
      return false;
    }
  }
  return true;
}

void DefWriteToCacheString(DefinitionCompiler *theWritePtr, const char *theValue) {
  if (theValue == nullptr) {
    theWritePtr->Write(0);
    return;
  }
  auto const aLen = static_cast<uint32_t>(strlen(theValue));
  theWritePtr->Write(aLen);
  if (aLen > 0) {
    theWritePtr->Write(theValue, aLen);
  }
}

void DefWriteToCacheImage(DefinitionCompiler *theWritePtr, Image *const *theValue) {
  std::string aImageName{};
  if ((*theValue) != nullptr) {
    TodFindImagePath(*theValue, &aImageName);
  }

  uint32_t const aImageSize = aImageName.length();
  theWritePtr->Write(aImageSize);
  if (aImageSize > 0) {
    theWritePtr->Write(aImageName.data(), aImageSize);
  }
}

void DefWriteToCacheFont(DefinitionCompiler *theWritePtr, Font *const *theValue) {
  std::string aFontName{};
  if ((*theValue) != nullptr) {
    TodFindFontPath(*theValue, &aFontName);
  }

  uint32_t const aFontSize = aFontName.length();
  theWritePtr->Write(aFontSize);
  if (aFontSize > 0) {
    theWritePtr->Write(aFontName.data(), aFontSize);
  }
}

void DefWriteToCacheArray(DefinitionCompiler *theWritePtr, DefinitionArrayDef const *theValue, const DefMap *theDefMap) {
  if (theValue == nullptr || theValue->mArrayData == nullptr || theValue->mArrayCount <= 0) {
    theWritePtr->Write(0);
    return;
  }
  theWritePtr->Write(theValue->mArrayCount);
  for (uint32_t i = 0; i < static_cast<uint32_t>(theValue->mArrayCount); i++) {
    void *aElem = static_cast<uint8_t *>(theValue->mArrayData) + static_cast<size_t>(i) * theDefMap->mDefSize;
    DefMapWriteToCache(theWritePtr, theDefMap, aElem);
  }
}

void DefWriteToCacheFloatTrack(DefinitionCompiler *theWritePtr, FloatParameterTrack const *theValue) {
  if (theValue == nullptr || theValue->mNodes == nullptr || theValue->mCountNodes <= 0) {
    theWritePtr->Write(0);
    return;
  }
  theWritePtr->Write(theValue->mCountNodes);
  theWritePtr->Write(theValue->mNodes, static_cast<size_t>(theValue->mCountNodes) * sizeof(FloatParameterTrackNode));
}

namespace {
void DefWriteToCacheVector2(DefinitionCompiler *theWritePtr, glm::vec2 const *theValue) {
  const glm::vec2 aCoordinates = theValue != nullptr ? *theValue : glm::vec2(0.0f);
  theWritePtr->Write(aCoordinates.x);
  theWritePtr->Write(aCoordinates.y);
}
} // namespace

void DefMapWriteToCache(DefinitionCompiler *theWritePtr, DefMap const *theDefMap, void *theDefinition) {
  for (DefField const *aField = theDefMap->mMapFields; *aField->mFieldName != '\0'; aField++) {
    void *aSrc = (static_cast<char *>(theDefinition) + aField->mFieldOffset);
    switch (aField->mFieldType) {
    case DefFieldType::DT_ENUM:
    case DefFieldType::DT_INT: {
      int const aValue = *static_cast<int *>(aSrc);
      theWritePtr->Write(aValue);
      break;
    }
    case DefFieldType::DT_FLOAT: {
      float const aValue = *static_cast<float *>(aSrc);
      theWritePtr->Write(aValue);
      break;
    }
    case DefFieldType::DT_FLAGS:
      theWritePtr->Write(*static_cast<uint32_t *>(aSrc));
      break;
    case DefFieldType::DT_VECTOR2:
      DefWriteToCacheVector2(theWritePtr, static_cast<glm::vec2 *>(aSrc));
      break;

    case DefFieldType::DT_STRING:
      DefWriteToCacheString(theWritePtr, *static_cast<char **>(aSrc));
      break;

    case DefFieldType::DT_ARRAY:
      DefWriteToCacheArray(theWritePtr, static_cast<DefinitionArrayDef *>(aSrc), static_cast<const DefMap *>(aField->mExtraData));
      break;

    case DefFieldType::DT_TRACK_FLOAT:
      DefWriteToCacheFloatTrack(theWritePtr, static_cast<FloatParameterTrack *>(aSrc));
      break;

    case DefFieldType::DT_IMAGE:
      DefWriteToCacheImage(theWritePtr, static_cast<Image **>(aSrc));
      break;

    case DefFieldType::DT_FONT:
      DefWriteToCacheFont(theWritePtr, static_cast<Font **>(aSrc));
      break;

    default:
      break;
    }
  }
}

bool DefinitionWriteCompiledFile(const std::string &theCompiledFilePath, const DefMap *theDefMap, void *theDefinition) {
  DefinitionCompiler aCompiler;
  DefMapWriteToCache(&aCompiler, theDefMap, theDefinition);
  if (!std::in_range<uint32_t>(aCompiler.mBuffer.size())) {
    TodTraceAndLog("[TodLib] - Compiled definition is too large: {}", theCompiledFilePath);
    return false;
  }
  const CompiledDefinitionHeader aHeader{
      COMPILED_DEFINITION_MAGIC,
      static_cast<uint32_t>(aCompiler.mBuffer.size()),
      sizeof(CompiledDefinitionHeader),
  };

  uLongf aCompressedSize = compressBound(aHeader.mUncompressedSize);
  std::vector<char> aCompressedData(aCompressedSize);
  void *aCompressedBytes = aCompressedData.data();
  const int aResult = compress(static_cast<Bytef *>(aCompressedBytes), &aCompressedSize,
                               aCompiler.mBuffer.data(), aHeader.mUncompressedSize);
  if (aResult != Z_OK || !std::in_range<std::streamsize>(aCompressedSize)) {
    TodTraceAndLog("[TodLib] - Failed to compress file: {} (zlib result {})", theCompiledFilePath, aResult);
    return false;
  }

  const std::filesystem::path aPath(theCompiledFilePath);
  std::filesystem::create_directories(aPath.parent_path());
  std::ofstream anOut(aPath, std::ios::binary);
  const auto aHeaderBytes = std::bit_cast<std::array<char, sizeof(aHeader)>>(aHeader);
  anOut.write(aHeaderBytes.data(), aHeaderBytes.size());
  anOut.write(aCompressedData.data(), static_cast<std::streamsize>(aCompressedSize));
  return static_cast<bool>(anOut);
}

bool DefinitionCompileFile(const std::string &theXMLFilePath, const std::string &theCompiledFilePath, const DefMap *theDefMap,
                           void *theDefinition) {
  XMLParser aXMLParser;
  if (!aXMLParser.OpenFile(theXMLFilePath)) {
    TodTraceAndLog("[TodLib] - XML file not found: {}\n", theXMLFilePath);
    return false;
  }
  if (!DefinitionLoadMap(&aXMLParser, theDefMap, theDefinition)) {
    return false;
  }

  DefinitionWriteCompiledFile(theCompiledFilePath, theDefMap, theDefinition);
  return true;
}

bool DefinitionCompileAndLoad(const std::string &theXMLFilePath, const DefMap *theDefMap, void *theDefinition) {
  std::string aCompiledFilePath = DefinitionGetCompiledFilePathFromXMLFilePath(theXMLFilePath);
  TodHesitationBracket const aDefinitionLoad("Definition Loading: {}", theXMLFilePath);

  try {
    if (DefinitionReadCompiledFile(aCompiledFilePath, theDefMap, theDefinition)) {
      return true;
    }
  } catch (int anErrorCode) {
    TodTraceAndLog("[TodLib] - Failed to read compiled definition {} (error {})", aCompiledFilePath, anErrorCode);
  }

  // write to fresh_compiled to not overwrite on game re-compile by accident
  aCompiledFilePath = "fresh_" + aCompiledFilePath;

  TodHesitationBracket const aCompilationTrace("Compiling {}", aCompiledFilePath);

  bool const aResult = DefinitionCompileFile(theXMLFilePath, aCompiledFilePath, theDefMap, theDefinition);

  if (aResult) {
    return aResult;
  }

  TodErrorMessageBox(std::format("missing resource {}", aCompiledFilePath), "[TodLib] - Definition Error");
  exit(0);
}

float FloatTrackEvaluate(FloatParameterTrack const &theTrack, float theTimeValue, float theInterp) {
  if (theTrack.mCountNodes <= 0 || theTrack.mNodes == nullptr) {
    return 0.0f;
  }

  FloatParameterTrackNode const &aFirstNode = theTrack.mNodes[0];
  if (theTrack.mCountNodes == 1 || theTimeValue < aFirstNode.mTime) {
    if (aFirstNode.mLowValue == aFirstNode.mHighValue) {
      return aFirstNode.mLowValue;
    }
    return TodCurveEvaluate(theInterp, aFirstNode.mLowValue, aFirstNode.mHighValue, aFirstNode.mDistribution);
  }

  for (int i = 1; i < theTrack.mCountNodes; i++) {
    FloatParameterTrackNode const *aNodeNxt = &theTrack.mNodes[i];
    if (theTimeValue <= aNodeNxt->mTime) // Find the first node whose start time is greater than the current time.
    {
      FloatParameterTrackNode const *aNodeCur = &theTrack.mNodes[i - 1];
      float const aTimeSpan = aNodeNxt->mTime - aNodeCur->mTime;
      float const aTimeFraction = (aTimeSpan > 0.0f) ? (theTimeValue - aNodeCur->mTime) / aTimeSpan : 0.0f;
      float const aLeftValue = (aNodeCur->mLowValue == aNodeCur->mHighValue)
                                   ? aNodeCur->mLowValue
                                   : TodCurveEvaluate(theInterp, aNodeCur->mLowValue, aNodeCur->mHighValue,
                                                      aNodeCur->mDistribution);
      float const aRightValue = (aNodeNxt->mLowValue == aNodeNxt->mHighValue)
                                    ? aNodeNxt->mLowValue
                                    : TodCurveEvaluate(theInterp, aNodeNxt->mLowValue, aNodeNxt->mHighValue,
                                                       aNodeNxt->mDistribution);
      return TodCurveEvaluate(aTimeFraction, aLeftValue, aRightValue, aNodeCur->mCurveType);
    }
  }

  FloatParameterTrackNode const *aLastNode =
      &theTrack
           .mNodes[theTrack.mCountNodes - 1]; // If the current time is greater than the start time of the last node
  if (aLastNode->mLowValue == aLastNode->mHighValue) {
    return aLastNode->mLowValue;
  }
  return TodCurveEvaluate(theInterp, aLastNode->mLowValue, aLastNode->mHighValue, aLastNode->mDistribution);
}

void FloatTrackSetDefault(FloatParameterTrack &theTrack, float theValue) {
  if (theTrack.mNodes == nullptr &&
      theValue !=
          0.0f) // Ensure that this parameter has no nodes (has not been assigned a value) and that the given default value is not 0.
  {
    theTrack.mCountNodes = 1; // The default parameter track has exactly one node.
    auto *aNode = static_cast<FloatParameterTrackNode *>(DefinitionAlloc(sizeof(FloatParameterTrackNode)));
    theTrack.mNodes = aNode;
    aNode->mTime = 0.0f;
    aNode->mLowValue = theValue;
    aNode->mHighValue = theValue;
    aNode->mCurveType = TodCurves::CURVE_CONSTANT;
    aNode->mDistribution = TodCurves::CURVE_LINEAR;
  }
}

bool FloatTrackIsSet(const FloatParameterTrack &theTrack) {
  return theTrack.mCountNodes > 0 && theTrack.mNodes != nullptr && theTrack.mNodes[0].mCurveType != TodCurves::CURVE_CONSTANT;
}

bool FloatTrackIsConstantZero(FloatParameterTrack const &theTrack) {
  // When a track has no nodes, or has only one node whose maximum and minimum values ​​are both 0, the values ​​on that track are considered to be always zero.
  return theTrack.mCountNodes <= 0 || theTrack.mNodes == nullptr ||
         (theTrack.mCountNodes == 1 && theTrack.mNodes[0].mLowValue == 0.0f && theTrack.mNodes[0].mHighValue == 0.0f);
}

float FloatTrackEvaluateFromLastTime(const FloatParameterTrack &theTrack, float theTimeValue, float theInterp) {
  return theTimeValue < 0.0f ? 0.0f : FloatTrackEvaluate(theTrack, theTimeValue, theInterp);
}

void DefinitionFreeArrayField(DefinitionArrayDef *theArray, const DefMap *theDefMap) {
  if (theArray == nullptr || theArray->mArrayData == nullptr) {
    return;
  }
  for (int i = 0; i < theArray->mArrayCount; i++) {
    DefinitionFreeMap(theDefMap,
                      static_cast<char *>(theArray->mArrayData) + theDefMap->mDefSize * i); // The last parameter represents pData[i].
  }
  DefinitionFree(theArray->mArrayData);
  theArray->mArrayData = nullptr;
  theArray->mArrayCount = 0;
}

void DefinitionFreeMap(DefMap const *theDefMap, void *theDefinition) {
  // Iterate through each member variable of theDefinition using theDefMap.
  for (DefField const *aField = theDefMap->mMapFields; *aField->mFieldName != '\0'; aField++) {
    void *aVar = (static_cast<char *>(theDefinition) + aField->mFieldOffset); // pointer to this member variable
    switch (aField->mFieldType) {
    case DefFieldType::DT_STRING: {
      char const *aStr = *static_cast<char **>(aVar);
      if (aStr == nullptr) {
        continue;
      }
      if (*aStr != '\0') {
        delete[] aStr; // Release character array
      }

      *static_cast<char **>(aVar) = nullptr;
      break;
    }
    case DefFieldType::DT_ARRAY:
      DefinitionFreeArrayField(static_cast<DefinitionArrayDef *>(aVar), static_cast<const DefMap *>(aField->mExtraData));
      break;
    case DefFieldType::DT_TRACK_FLOAT: {
      auto *aCastedField = static_cast<FloatParameterTrack *>(aVar);
      if (aCastedField->mCountNodes != 0 && aCastedField->mNodes != nullptr) {
        void *aNodes = aCastedField->mNodes;
        DefinitionFree(aNodes);
      }
      aCastedField->mNodes = nullptr;
      aCastedField->mCountNodes = 0;
      break;
    }
    default:
      break;
    }
  }
}
