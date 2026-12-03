#if SEXY_IS_X86

#include "TodLib/OriginalCompiledDefinition.hpp"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <span>
#include <string>
#include <vector>

#include <zlib.h>

#include "PakInterface.hpp"
#include "SexyAppFramework/Common.hpp"
#include "SexyAppFramework/Font.hpp"
#include "SexyAppFramework/Image.hpp"
#include "TodLib/Definition.hpp"
#include "TodLib/TodDebug.hpp"

namespace LegacyDefinition {
namespace {

constexpr uint32_t COMPILED_LEGACY_DEFINITION_MAGIC = 0xDEADFED4U;

struct CompressedDefinitionHeader {
  uint32_t mCookie;
  uint32_t mUncompressedSize;
};

void ClearLegacyPointerFields(const DefMap *theDefMap, void *theDefinition) {
  for (const DefField *aField = theDefMap->mMapFields; *aField->mFieldName != '\0'; ++aField) {
    void *aDest = static_cast<char *>(theDefinition) + aField->mFieldOffset;
    switch (aField->mFieldType) {
    case DefFieldType::DT_STRING:
      *static_cast<const char **>(aDest) = "";
      break;
    case DefFieldType::DT_ARRAY:
      static_cast<DefinitionArrayDef *>(aDest)->mArrayData = nullptr;
      break;
    case DefFieldType::DT_IMAGE:
      *static_cast<Sexy::Image **>(aDest) = nullptr;
      break;
    case DefFieldType::DT_FONT:
      *static_cast<Sexy::Font **>(aDest) = nullptr;
      break;
    case DefFieldType::DT_TRACK_FLOAT:
      static_cast<FloatParameterTrack *>(aDest)->mNodes = nullptr;
      break;
    default:
      break;
    }
  }
}

bool DefMapReadFromLegacyCache(void *&theReadPtr, const void *theReadEnd, const DefMap *theDefMap, void *theDefinition);

bool DefReadLegacyArray(void *&theReadPtr, const void *theReadEnd, DefinitionArrayDef *theArray, const DefMap *theDefMap) {
  int aDefSize = 0;
  const int aCount = theArray->mArrayCount;
  theArray->mArrayData = nullptr;
  theArray->mArrayCount = 0;
  if (!DefCacheRead(theReadPtr, theReadEnd, &aDefSize, sizeof(aDefSize)) ||
      aDefSize <= 0 || aDefSize != theDefMap->mDefSize) {
    TodTrace("[TodLib] - cache has old def: array size");
    return false;
  }
  if (aCount == 0) {
    return true;
  }

  const auto *aRead = static_cast<const char *>(theReadPtr);
  const auto *anEnd = static_cast<const char *>(theReadEnd);
  const auto aStride = static_cast<size_t>(aDefSize);
  if (aCount < 0 || aRead > anEnd || static_cast<size_t>(aCount) > static_cast<size_t>(anEnd - aRead) / aStride) {
    return false;
  }

  const size_t aArraySize = aStride * static_cast<size_t>(aCount);
  auto *aData = static_cast<char *>(DefinitionAlloc(aArraySize));
  if (!DefCacheRead(theReadPtr, theReadEnd, aData, aArraySize)) {
    void *aMemory = aData;
    DefinitionFree(aMemory);
    return false;
  }
  theArray->mArrayData = aData;
  theArray->mArrayCount = aCount;
  for (int i = 0; i < aCount; ++i) {
    ClearLegacyPointerFields(theDefMap, aData + aStride * static_cast<size_t>(i));
  }
  for (int i = 0; i < aCount; ++i) {
    if (!DefMapReadFromLegacyCache(theReadPtr, theReadEnd, theDefMap, aData + aStride * static_cast<size_t>(i))) {
      DefinitionFreeArrayField(theArray, theDefMap);
      return false;
    }
  }
  return true;
}

bool DefMapReadFromLegacyCache(void *&theReadPtr, const void *theReadEnd, const DefMap *theDefMap, void *theDefinition) {
  for (const DefField *aField = theDefMap->mMapFields; *aField->mFieldName != '\0'; ++aField) {
    void *aDest = static_cast<char *>(theDefinition) + aField->mFieldOffset;
    bool aSuccess = true;
    switch (aField->mFieldType) {
    case DefFieldType::DT_STRING:
      aSuccess = DefReadFromCacheString(theReadPtr, theReadEnd, static_cast<const char **>(aDest));
      break;
    case DefFieldType::DT_ARRAY:
      aSuccess = DefReadLegacyArray(theReadPtr, theReadEnd, static_cast<DefinitionArrayDef *>(aDest), static_cast<const DefMap *>(aField->mExtraData));
      break;
    case DefFieldType::DT_IMAGE:
      aSuccess = DefReadFromCacheImage(theReadPtr, theReadEnd, static_cast<Sexy::Image **>(aDest));
      break;
    case DefFieldType::DT_FONT:
      aSuccess = DefReadFromCacheFont(theReadPtr, theReadEnd, static_cast<Sexy::Font **>(aDest));
      break;
    case DefFieldType::DT_TRACK_FLOAT:
      aSuccess = DefReadFromCacheFloatTrack(theReadPtr, theReadEnd, static_cast<FloatParameterTrack *>(aDest));
      break;
    default:
      break;
    }
    if (!aSuccess) {
      return false;
    }
  }
  return true;
}

uLong UpdateHash(uLong theSchemaHash, const void *theData, size_t theSize) {
  return crc32_z(theSchemaHash, static_cast<const Bytef *>(theData), theSize);
}

uLong DefinitionCalcHashSymbolMap(uLong theSchemaHash, const DefSymbol *theSymbolMap) {
  for (; theSymbolMap->mSymbolName != nullptr; ++theSymbolMap) {
    theSchemaHash = UpdateHash(theSchemaHash, theSymbolMap->mSymbolName, std::strlen(theSymbolMap->mSymbolName));
    theSchemaHash = UpdateHash(theSchemaHash, &theSymbolMap->mSymbolValue, sizeof(theSymbolMap->mSymbolValue));
  }
  return theSchemaHash;
}

uLong DefinitionCalcHashDefMap(uLong theSchemaHash, const DefMap *theDefMap, std::vector<const DefMap *> &theProgressMaps) {
  if (std::ranges::find(theProgressMaps, theDefMap) != theProgressMaps.end()) {
    return theSchemaHash;
  }
  theProgressMaps.push_back(theDefMap);

  theSchemaHash = UpdateHash(theSchemaHash, &theDefMap->mDefSize, sizeof(theDefMap->mDefSize));
  for (const DefField *aField = theDefMap->mMapFields; *aField->mFieldName != '\0'; ++aField) {
    theSchemaHash = UpdateHash(theSchemaHash, &aField->mFieldType, sizeof(aField->mFieldType));
    theSchemaHash = UpdateHash(theSchemaHash, &aField->mFieldOffset, sizeof(aField->mFieldOffset));
    switch (aField->mFieldType) {
    case DefFieldType::DT_ENUM:
    case DefFieldType::DT_FLAGS:
      theSchemaHash = DefinitionCalcHashSymbolMap(theSchemaHash, static_cast<const DefSymbol *>(aField->mExtraData));
      break;
    case DefFieldType::DT_ARRAY:
      theSchemaHash = DefinitionCalcHashDefMap(theSchemaHash, static_cast<const DefMap *>(aField->mExtraData), theProgressMaps);
      break;
    default:
      break;
    }
  }
  return theSchemaHash;
}

std::vector<uint8_t> UncompressLegacyDefinition(std::span<const uint8_t> theFile, const std::string &theCompiledFilePath) {
  CompressedDefinitionHeader aHeader{};
  if (theFile.size() < sizeof(aHeader)) {
    TodTrace("[TodLib] - Compile def too small: {}", theCompiledFilePath);
    return {};
  }
  std::memcpy(&aHeader, theFile.data(), sizeof(aHeader));
  if (aHeader.mCookie != COMPILED_LEGACY_DEFINITION_MAGIC) {
    TodTrace("[TodLib] - Compiled file cookie wrong: {}", theCompiledFilePath);
    return {};
  }
  constexpr uint32_t MAX_LEGACY_UNCOMPRESSED_SIZE = 64U * 1024U * 1024U;
  if (aHeader.mUncompressedSize == 0 || aHeader.mUncompressedSize > MAX_LEGACY_UNCOMPRESSED_SIZE) {
    TodTrace("[TodLib] - Compiled def invalid uncompressed size: {}", theCompiledFilePath);
    return {};
  }

  std::vector<uint8_t> aData(aHeader.mUncompressedSize);
  uLongf aDestLen = aHeader.mUncompressedSize;
  const auto aCompressed = theFile.subspan(sizeof(aHeader));
  const int aResult = uncompress(aData.data(), &aDestLen, aCompressed.data(), static_cast<uLong>(aCompressed.size()));
  if (aResult != Z_OK || aDestLen != aHeader.mUncompressedSize) {
    return {};
  }
  return aData;
}
} // namespace

bool DefinitionReadCompiledFile(const std::string &theCompiledFilePath, const DefMap *theDefMap, void *theDefinition) {
  const auto aFile = gPakInterface.ReadFile(theCompiledFilePath);
  if (!aFile || aFile->empty() || aFile->size() > INT32_MAX) {
    return false;
  }

  auto aData = UncompressLegacyDefinition(*aFile, theCompiledFilePath);
  if (aData.empty()) {
    return false;
  }

  void *aReadPtr = aData.data();
  const void *anEnd = aData.data() + aData.size();
  uint32_t aCacheHash = 0;
  const auto aDefSize = static_cast<size_t>(theDefMap->mDefSize);
  if (aData.size() < sizeof(aCacheHash) + aDefSize ||
      !DefCacheRead(aReadPtr, anEnd, &aCacheHash, sizeof(aCacheHash))) {
    TodTrace("[TodLib] - Compiled file size too small: {}", theCompiledFilePath);
    return false;
  }

  std::vector<const DefMap *> aProgressMaps;
  if (aCacheHash != DefinitionCalcHashDefMap(1U, theDefMap, aProgressMaps)) {
    TodTrace("[TodLib] - Compiled file schema wrong: {}", theCompiledFilePath);
    return false;
  }

  Sexy::SMemR(aReadPtr, theDefinition, aDefSize);
  ClearLegacyPointerFields(theDefMap, theDefinition);
  if (!DefMapReadFromLegacyCache(aReadPtr, anEnd, theDefMap, theDefinition)) {
    DefinitionFreeMap(theDefMap, theDefinition);
    return false;
  }
  if (aReadPtr != anEnd) {
    TodTrace("[TodLib] - Compiled file wrong size: {}", theCompiledFilePath);
  }
  return true;
}

} // namespace LegacyDefinition

#endif
