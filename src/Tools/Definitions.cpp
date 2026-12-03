#include "Definitions.hpp"

#include <algorithm>
#include <array>
#include <bit>
#include <charconv>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <exception>
#include <filesystem>
#include <format>
#include <limits>
#include <memory>
#include <print>
#include <set>
#include <span>
#include <stdexcept>
#include <string>
#include <string_view>
#include <system_error>
#include <type_traits>
#include <utility>
#include <variant>
#include <vector>

#include <zlib.h>

#include "Common/ConstEnums.hpp"
#include "Files.hpp"
#include "SexyAppFramework/Image.hpp"
#include "SexyAppFramework/XMLParser.hpp"
#include "StringCompare.hpp"
#include "TodLib/CompiledDefinition.hpp"
#include "TodLib/Definition.hpp"
#include "TodLib/TodParticle.hpp"
#include "Xml.hpp"

namespace Tools {
namespace {

constexpr uint32_t LEGACY_MAGIC = 0xDEADFED4U;
constexpr size_t MAX_DEFINITION_BYTES = 64 * 1024 * 1024;
static_assert(std::endian::native == std::endian::little);

bool SameName(const char *theLeft, const std::string &theRight) {
  return CompareNoCase(theLeft, theRight) == 0;
}

template <typename T>
T Scalar(std::string_view theBytes) {
  T aValue{};
  // Callers provide a checked span of at least sizeof(T) bytes.
  // NOLINTNEXTLINE(bugprone-suspicious-stringview-data-usage)
  std::memcpy(&aValue, theBytes.data(), sizeof(T));
  return aValue;
}

class Reader {
public:
  explicit Reader(std::string_view theBytes) : mBytes(theBytes) {}

  std::string_view Take(size_t theCount) {
    if (theCount > mBytes.size()) {
      throw std::runtime_error("Truncated compiled definition");
    }
    const auto aValue = mBytes.substr(0, theCount);
    mBytes.remove_prefix(theCount);
    return aValue;
  }

  template <typename T>
  T Read() {
    return Scalar<T>(Take(sizeof(T)));
  }

  size_t Remaining() const {
    return mBytes.size();
  }

  size_t Count(size_t theMinimumWidth) {
    const auto aCount = Read<uint32_t>();
    if (aCount > Remaining() / theMinimumWidth) {
      throw std::runtime_error("Invalid count in compiled definition");
    }
    return aCount;
  }

private:
  std::string_view mBytes;
};

std::string_view FileExtension(std::string_view theModule) {
  if (theModule == "reanim") {
    return ".reanim";
  }
  return theModule == "particle" ? ".xml" : ".trail";
}

const DefMap &ChildMap(const DefField &theField) {
  return *static_cast<const DefMap *>(theField.mExtraData);
}

const DefSymbol *Symbols(const DefField &theField) {
  return static_cast<const DefSymbol *>(theField.mExtraData);
}

float ParseFloat(std::string_view theText) {
  float aValue{};
  // from_chars omits support for a leading plus sign.
  if (theText.starts_with('+')) {
    theText.remove_prefix(1);
  }
  if (theText.empty()) {
    throw std::runtime_error("Expected a float");
  }
  const auto *anEnd = theText.data() + theText.size();
  // from_chars takes a bounded input range.
  // NOLINTNEXTLINE(bugprone-suspicious-stringview-data-usage)
  const auto [aNext, anError] = std::from_chars(theText.data(), anEnd, aValue);
  if (anError != std::errc{} || aNext != anEnd || !std::isfinite(aValue)) {
    throw std::runtime_error(std::format("Invalid float '{}'", theText));
  }
  return aValue;
}

std::string FloatText(float theValue) {
  // The shortest representation sufficient to recover the original float.
  return std::format("{}", theValue);
}

std::string_view CurveName(TodCurves theCurve) {
  const auto anIndex = static_cast<size_t>(theCurve);
  return anIndex < CURVE_NAMES.size() ? CURVE_NAMES[anIndex] : CURVE_NAMES[1];
}

bool XmlCurve(TodCurves theCurve) {
  return theCurve != TodCurves::CURVE_CONSTANT && theCurve != TodCurves::CURVE_WEAK_FAST_IN_OUT &&
         static_cast<size_t>(theCurve) < CURVE_NAMES.size();
}

std::string Percent(float theTime) {
  const float aPercent = theTime * 100;
  if (!std::isfinite(aPercent)) {
    return "0";
  }
  const auto aRounded = std::round(aPercent);
  if (static_cast<float>(aRounded * 0.01) == theTime) {
    return FloatText(aRounded);
  }
  for (auto const aValue : {aPercent, std::nextafter(aPercent, 0.0f), std::nextafter(aPercent, std::numeric_limits<float>::infinity())}) {
    if (static_cast<float>(aValue * 0.01) == theTime) {
      return FloatText(aValue);
    }
  }
  return FloatText(aPercent);
}

bool SameTrack(const Track &theFirst, const Track &theSecond) {
  return std::ranges::equal(theFirst, theSecond, [](const auto &theLeft, const auto &theRight) {
    return std::bit_cast<std::array<char, sizeof(FloatParameterTrackNode)>>(theLeft) ==
           std::bit_cast<std::array<char, sizeof(FloatParameterTrackNode)>>(theRight);
  });
}

Track ParseExactTrack(std::string_view theText, Track theTrack) {
  for (auto &aNode : theTrack) {
    std::array<float *, 3> const aFloats{&aNode.mTime, &aNode.mLowValue, &aNode.mHighValue};
    for (float *aValue : aFloats) {
      const auto aSpace = theText.find(' ');
      *aValue = ParseFloat(theText.substr(0, aSpace));
      theText = aSpace == std::string_view::npos ? std::string_view{} : theText.substr(aSpace + 1);
    }
    for (TodCurves *aCurve : {&aNode.mCurveType, &aNode.mDistribution}) {
      const auto aSpace = theText.find(' ');
      const auto aValue = ParseInt(theText.substr(0, aSpace));
      if (aValue < 0 || static_cast<size_t>(aValue) >= CURVE_NAMES.size()) {
        throw std::runtime_error("Unknown curve in exact track attribute");
      }
      *aCurve = static_cast<TodCurves>(aValue);
      theText = aSpace == std::string_view::npos ? std::string_view{} : theText.substr(aSpace + 1);
    }
  }
  if (!theText.empty()) {
    throw std::runtime_error("Unexpected data in exact track attribute");
  }
  return theTrack;
}

std::string ExactTrack(const Track &theTrack) {
  std::string aText;
  for (const auto &aNode : theTrack) {
    if (!aText.empty()) {
      aText += ' ';
    }
    aText += std::format("{} {} {} {} {}", aNode.mTime, aNode.mLowValue, aNode.mHighValue,
                         static_cast<int>(aNode.mCurveType), static_cast<int>(aNode.mDistribution));
  }
  return aText;
}

size_t MinimumWidth(const DefMap &theMap) {
  size_t aWidth = 0;
  for (const auto *aField = theMap.mMapFields; (*aField->mFieldName) != 0; ++aField) {
    aWidth += aField->mFieldType == DefFieldType::DT_VECTOR2 ? 8 : 4;
  }
  return aWidth;
}

void SetXmlValue(FieldValue &theValue, const DefField &theField, const XmlNode &theNode);
void FillXml(Definition &theDefinition, const std::vector<XmlNode> &theNodes);

bool ApplyXmlField(Definition &theDefinition, const XmlNode &theNode) {
  for (size_t i = 0; i < theDefinition.mFields.size(); ++i) {
    const auto &aField = theDefinition.mMap->mMapFields[i];
    auto &aValue = theDefinition.mFields[i];
    if (aField.mFieldType == DefFieldType::DT_FLAGS) {
      int aBit = 0;
      if (DefSymbolValueFromString(Symbols(aField), theNode.mName.c_str(), &aBit)) {
        const uint32_t aMask = uint32_t{1} << static_cast<unsigned>(aBit);
        auto &aFlags = std::get<uint32_t>(aValue);
        aFlags = std::trunc(ParseFloat(theNode.mText)) == 0 ? aFlags & ~aMask : aFlags | aMask;
        return true;
      }
    } else if (SameName(aField.mFieldName, theNode.mName)) {
      SetXmlValue(aValue, aField, theNode);
      return true;
    }
  }
  return false;
}

void FillXml(Definition &theDefinition, const std::vector<XmlNode> &theNodes) {
  for (const auto &aNode : theNodes) {
    if (aNode.mName == "#comment") {
      continue;
    }
    try {
      if (!ApplyXmlField(theDefinition, aNode)) {
        throw std::runtime_error("Unknown field");
      }
    } catch (const std::exception &anError) {
      throw std::runtime_error(std::format("<{}>: {}", aNode.mName, anError.what()));
    }
  }
}

void SetXmlValue(FieldValue &theValue, const DefField &theField, const XmlNode &theNode) {
  const auto &aText = theNode.mText;
  if (theField.mFieldType != DefFieldType::DT_ARRAY &&
      std::ranges::any_of(theNode.mChildren, [](const XmlNode &theChild) { return theChild.mName != "#comment"; })) {
    throw std::runtime_error("Expected a scalar XML field");
  }
  switch (theField.mFieldType) {
  case DefFieldType::DT_ARRAY: {
    auto &aChild = std::get<Definitions>(theValue).emplace_back(ChildMap(theField));
    FillXml(aChild, theNode.mChildren);
    break;
  }
  case DefFieldType::DT_INT:
    theValue = ParseInt(aText);
    break;
  case DefFieldType::DT_FLOAT:
    theValue = ParseFloat(aText);
    break;
  case DefFieldType::DT_ENUM: {
    int aSymbol = 0;
    if ((!DefSymbolValueFromString(Symbols(theField), aText.c_str(), &aSymbol)) && (aText != "0"))
    // Zero is the constructor's unset particle-field type.
    {
      throw std::runtime_error(std::format("Unknown value '{}'", aText));
    }

    theValue = aSymbol;
    break;
  }
  case DefFieldType::DT_TRACK_FLOAT: {
    auto aTrack = ParseTrack(aText);
    const auto anExact = theNode.Attribute("resoddedNodes");
    theValue = anExact.empty() ? std::move(aTrack) : ParseExactTrack(anExact, std::move(aTrack));
    break;
  }
  case DefFieldType::DT_STRING:
  case DefFieldType::DT_IMAGE:
  case DefFieldType::DT_FONT:
    theValue = aText;
    break;
  case DefFieldType::DT_VECTOR2: {
    const auto aSpace = aText.find(' ');
    if (aSpace == std::string::npos) {
      throw std::runtime_error("Expected x and y coordinates");
    }
    theValue = Sexy::SexyVector2(ParseFloat(std::string_view(aText).substr(0, aSpace)), ParseFloat(std::string_view(aText).substr(aSpace + 1)));
    break;
  }
  default:
    throw std::runtime_error("Unexpected field type");
  }
}

void AppendDefinitionXml(std::string &theXml, const Definition &theDefinition, size_t theDepth);

void AppendXmlField(std::string &theXml, const DefField &theField, const FieldValue &theValue,
                    const FieldValue &theDefault, size_t theDepth) {
  XmlNode aNode{.mName = theField.mFieldName};
  if (const auto *anArray = std::get_if<Definitions>(&theValue)) {
    const std::string anIndent(theDepth * 2, ' ');
    for (const auto &aChild : *anArray) {
      theXml += std::format("{}<{}>\n", anIndent, aNode.mName);
      AppendDefinitionXml(theXml, aChild, theDepth + 1);
      theXml += std::format("{}</{}>\n", anIndent, aNode.mName);
    }
    return;
  }
  if (const auto *aFlags = std::get_if<uint32_t>(&theValue)) {
    for (const auto *aSymbol = Symbols(theField); aSymbol->mSymbolName; ++aSymbol) {
      if ((*aFlags & (uint32_t{1} << static_cast<unsigned>(aSymbol->mSymbolValue))) != 0) {
        AppendXml(theXml, {.mName = aSymbol->mSymbolName, .mText = "1"}, theDepth);
      }
    }
    return;
  }
  if (const auto *aTrack = std::get_if<Track>(&theValue)) {
    if (aTrack->empty()) {
      return;
    }
    aNode.mText = TrackText(*aTrack);
    if (!SameTrack(*aTrack, ParseTrack(aNode.mText))) {
      aNode.mAttributes.emplace_back("resoddedNodes", ExactTrack(*aTrack));
    }
  } else if (const auto *aText = std::get_if<std::string>(&theValue)) {
    if (aText->empty()) {
      return;
    }
    aNode.mText = *aText;
  } else if (const auto *aFloat = std::get_if<float>(&theValue)) {
    if (std::bit_cast<uint32_t>(*aFloat) == std::bit_cast<uint32_t>(std::get<float>(theDefault))) {
      return;
    }
    aNode.mText = FloatText(*aFloat);
  } else if (const auto *anInt = std::get_if<int>(&theValue)) {
    if (*anInt == std::get<int>(theDefault)) {
      return;
    }
    aNode.mText = std::to_string(*anInt);
    if (theField.mFieldType == DefFieldType::DT_ENUM) {
      for (const auto *aSymbol = Symbols(theField); aSymbol->mSymbolName; ++aSymbol) {
        if (aSymbol->mSymbolValue == *anInt) {
          aNode.mText = aSymbol->mSymbolName;
          break;
        }
      }
    }
  } else if (const auto *aVector = std::get_if<Sexy::SexyVector2>(&theValue)) {
    aNode.mText = std::format("{} {}", aVector->x, aVector->y);
  }
  AppendXml(theXml, aNode, theDepth);
}

void AppendDefinitionXml(std::string &theXml, const Definition &theDefinition, size_t theDepth) {
  const Definition aDefaults(*theDefinition.mMap);
  for (size_t i = 0; i < theDefinition.mFields.size(); ++i) {
    AppendXmlField(theXml, theDefinition.mMap->mMapFields[i], theDefinition.mFields[i], aDefaults.mFields[i], theDepth);
  }
}

Track ReadTrack(Reader &theReader) {
  static_assert(sizeof(FloatParameterTrackNode) == 20);
  const auto aCount = theReader.Count(sizeof(FloatParameterTrackNode));
  Track aTrack(aCount);
  for (auto &aNode : aTrack) {
    aNode = theReader.Read<FloatParameterTrackNode>();
    if (!std::isfinite(aNode.mTime) || !std::isfinite(aNode.mLowValue) || !std::isfinite(aNode.mHighValue) ||
        static_cast<size_t>(aNode.mCurveType) >= CURVE_NAMES.size() || static_cast<size_t>(aNode.mDistribution) >= CURVE_NAMES.size()) {
      throw std::runtime_error("Invalid track node in compiled definition");
    }
  }
  return aTrack;
}

void ReadFields(Reader &theReader, Definition &theDefinition);

void ReadField(Reader &theReader, const DefField &theField, FieldValue &theValue) {
  switch (theField.mFieldType) {
  case DefFieldType::DT_ARRAY: {
    const auto &aMap = ChildMap(theField);
    auto &anArray = std::get<Definitions>(theValue);
    const auto aCount = theReader.Count(MinimumWidth(aMap));
    anArray.reserve(aCount);
    for (size_t i = 0; i < aCount; ++i) {
      ReadFields(theReader, anArray.emplace_back(aMap));
    }
    break;
  }
  case DefFieldType::DT_TRACK_FLOAT:
    theValue = ReadTrack(theReader);
    break;
  case DefFieldType::DT_IMAGE:
  case DefFieldType::DT_FONT:
  case DefFieldType::DT_STRING:
    theValue = std::string(theReader.Take(theReader.Read<uint32_t>()));
    break;
  case DefFieldType::DT_FLOAT: {
    const auto aValue = theReader.Read<float>();
    if (!std::isfinite(aValue)) {
      throw std::runtime_error("Invalid float in compiled definition");
    }
    theValue = aValue;
    break;
  }
  case DefFieldType::DT_INT:
  case DefFieldType::DT_ENUM:
    theValue = theReader.Read<int>();
    break;
  case DefFieldType::DT_FLAGS:
    theValue = theReader.Read<uint32_t>();
    break;
  case DefFieldType::DT_VECTOR2: {
    const auto aCoordinates = theReader.Read<std::array<float, 2>>();
    theValue = Sexy::SexyVector2(aCoordinates[0], aCoordinates[1]);
    break;
  }
  default:
    throw std::runtime_error("Unexpected field type");
  }
}

void ReadFields(Reader &theReader, Definition &theDefinition) {
  for (size_t i = 0; i < theDefinition.mFields.size(); ++i) {
    ReadField(theReader, theDefinition.mMap->mMapFields[i], theDefinition.mFields[i]);
  }
}

struct LegacyLayout {
  int mSize;
  std::vector<size_t> mOffsets;
};

LegacyLayout OriginalLayout(const DefMap &theMap) {
  std::vector<const DefField *> aFields;
  for (const auto *aField = theMap.mMapFields; (*aField->mFieldName) != 0; ++aField) {
    aFields.push_back(aField);
  }
  std::ranges::sort(aFields, {}, &DefField::mFieldOffset);
  LegacyLayout aLayout{.mSize = 0, .mOffsets = std::vector<size_t>(aFields.size())};
  for (const auto *aField : aFields) {
    aLayout.mOffsets[aField - theMap.mMapFields] = aLayout.mSize;
    switch (aField->mFieldType) {
    case DefFieldType::DT_ARRAY:
    case DefFieldType::DT_TRACK_FLOAT:
    case DefFieldType::DT_VECTOR2:
      aLayout.mSize += 8;
      break;
    default:
      aLayout.mSize += 4;
      break;
    }
  }
  if (&theMap == &REANIMATOR_DEF_MAP) {
    aLayout.mSize += 4; // Runtime atlas pointer, omitted from the field map.
  }
  return aLayout;
}

uLong LegacyHash(uLong theHash, const DefMap &theMap, std::set<const DefMap *> &theVisited) {
  if (!theVisited.insert(&theMap).second) {
    return theHash;
  }
  const auto aLayout = OriginalLayout(theMap);
  const auto anUpdate = [&](const auto &theValue) {
    const auto aBytes = std::bit_cast<std::array<Bytef, sizeof(theValue)>>(theValue);
    theHash = crc32_z(theHash, aBytes.data(), aBytes.size());
  };
  anUpdate(aLayout.mSize);
  for (size_t i = 0; i < aLayout.mOffsets.size(); ++i) {
    const auto &aField = theMap.mMapFields[i];
    anUpdate(aField.mFieldType);
    anUpdate(static_cast<int>(aLayout.mOffsets[i]));
    if (aField.mFieldType == DefFieldType::DT_ARRAY) {
      theHash = LegacyHash(theHash, ChildMap(aField), theVisited);
    } else if (aField.mFieldType == DefFieldType::DT_ENUM || aField.mFieldType == DefFieldType::DT_FLAGS) {
      for (const auto *aSymbol = Symbols(aField); aSymbol->mSymbolName; ++aSymbol) {
        // NOLINTNEXTLINE(cppcoreguidelines-pro-type-reinterpret-cast)
        theHash = crc32_z(theHash, reinterpret_cast<const Bytef *>(aSymbol->mSymbolName), std::strlen(aSymbol->mSymbolName));
        anUpdate(aSymbol->mSymbolValue);
      }
    }
  }
  return theHash;
}

void ReadLegacyFields(Reader &theReader, std::string_view theRecord, Definition &theDefinition) {
  const auto aLayout = OriginalLayout(*theDefinition.mMap);
  for (size_t i = 0; i < aLayout.mOffsets.size(); ++i) {
    const auto &aField = theDefinition.mMap->mMapFields[i];
    const auto aMember = theRecord.substr(aLayout.mOffsets[i]);
    auto &aValue = theDefinition.mFields[i];
    switch (aField.mFieldType) {
    case DefFieldType::DT_ARRAY: {
      const auto &aMap = ChildMap(aField);
      const int aStride = OriginalLayout(aMap).mSize;
      const auto aCount = Scalar<uint32_t>(aMember.substr(4));
      if (theReader.Read<int>() != aStride || aCount > theReader.Remaining() / aStride) {
        throw std::runtime_error("Invalid array in legacy compiled definition");
      }
      Reader aRecords(theReader.Take(aCount * static_cast<size_t>(aStride)));
      auto &anArray = std::get<Definitions>(aValue);
      anArray.reserve(aCount);
      for (size_t j = 0; j < aCount; ++j) {
        ReadLegacyFields(theReader, aRecords.Take(aStride), anArray.emplace_back(aMap));
      }
      break;
    }
    case DefFieldType::DT_TRACK_FLOAT:
    case DefFieldType::DT_IMAGE:
    case DefFieldType::DT_FONT:
    case DefFieldType::DT_STRING:
      ReadField(theReader, aField, aValue);
      break;
    default: {
      Reader aScalar(aMember);
      ReadField(aScalar, aField, aValue);
      break;
    }
    }
  }
}

Definition ReadCompiled(std::string_view theFile, const DefMap &theMap) {
  Reader aFile(theFile);
  const auto aMagic = aFile.Read<uint32_t>();
  const auto aSize = aFile.Read<uint32_t>();
  if ((aMagic != COMPILED_DEFINITION_MAGIC && aMagic != LEGACY_MAGIC) || aSize == 0 || aSize > MAX_DEFINITION_BYTES) {
    throw std::runtime_error("Invalid compiled definition header");
  }
  if (aMagic == COMPILED_DEFINITION_MAGIC) {
    const auto anOffset = aFile.Read<uint32_t>();
    if (anOffset < sizeof(CompiledDefinitionHeader)) {
      throw std::runtime_error("Invalid compiled data offset");
    }
    aFile.Take(anOffset - sizeof(CompiledDefinitionHeader));
  }
  const auto aCompressed = aFile.Take(aFile.Remaining());
  std::string aBuffer(aSize, '\0');
  uLongf aWritten = aSize;
  // NOLINTBEGIN(cppcoreguidelines-pro-type-reinterpret-cast)
  if (uncompress(reinterpret_cast<Bytef *>(aBuffer.data()), &aWritten,
                 reinterpret_cast<const Bytef *>(aCompressed.data()), static_cast<uLong>(aCompressed.size())) != Z_OK ||
      aWritten != aSize) {
    // NOLINTEND(cppcoreguidelines-pro-type-reinterpret-cast)
    throw std::runtime_error("Invalid zlib payload in compiled definition");
  }
  Reader aData(aBuffer);
  Definition aDefinition(theMap);
  if (aMagic == LEGACY_MAGIC) {
    std::set<const DefMap *> aVisited;
    if (aData.Read<uint32_t>() != LegacyHash(1U, theMap, aVisited)) {
      throw std::runtime_error("Legacy x86 definition schema does not match this type");
    }
    ReadLegacyFields(aData, aData.Take(OriginalLayout(theMap).mSize), aDefinition);
  } else {
    ReadFields(aData, aDefinition);
  }
  if (aData.Remaining() != 0) {
    throw std::runtime_error("Trailing data in compiled definition");
  }
  return aDefinition;
}

void WriteFields(DefinitionCompiler &theOutput, const Definition &theDefinition) {
  for (const auto &aValue : theDefinition.mFields) {
    std::visit([&theOutput](const auto &theField) {
      using T = std::decay_t<decltype(theField)>;
      if constexpr (std::is_same_v<T, Definitions>) {
        theOutput.Write(static_cast<uint32_t>(theField.size()));
        for (const auto &aChild : theField) {
          WriteFields(theOutput, aChild);
        }
      } else if constexpr (std::is_same_v<T, Track>) {
        theOutput.Write(static_cast<uint32_t>(theField.size()));
        if (!theField.empty()) {
          theOutput.Write(theField.data(), theField.size() * sizeof(FloatParameterTrackNode));
        }
      } else if constexpr (std::is_same_v<T, std::string>) {
        DefWriteToCacheString(&theOutput, theField.c_str());
      } else {
        theOutput.Write(theField);
      }
    },
               aValue);
  }
}

std::string WriteCompiled(const Definition &theDefinition) {
  DefinitionCompiler aPayload;
  WriteFields(aPayload, theDefinition);
  if (aPayload.mBuffer.size() > MAX_DEFINITION_BYTES) {
    throw std::runtime_error("Definition is too large to compile");
  }
  const CompiledDefinitionHeader aHeader{
      COMPILED_DEFINITION_MAGIC,
      static_cast<uint32_t>(aPayload.mBuffer.size()),
      sizeof(CompiledDefinitionHeader),
  };
  uLongf aSize = compressBound(aHeader.mUncompressedSize);
  std::string aFile(sizeof(aHeader) + aSize, '\0');
  std::memcpy(aFile.data(), &aHeader, sizeof(aHeader));
  // NOLINTNEXTLINE(cppcoreguidelines-pro-type-reinterpret-cast)
  if (compress(reinterpret_cast<Bytef *>(aFile.data() + sizeof(aHeader)), &aSize,
               aPayload.mBuffer.data(), aHeader.mUncompressedSize) != Z_OK) {
    throw std::runtime_error("Could not compress definition");
  }
  aFile.resize(sizeof(aHeader) + aSize);
  return aFile;
}

} // namespace

Definition::Definition(const DefMap &theMap) : mMap(&theMap) {
  std::vector<char> aDefaults(theMap.mDefSize);
  theMap.mConstructorFunc(aDefaults.data());
  for (const auto *aField = theMap.mMapFields; (*aField->mFieldName) != 0; ++aField) {
    const auto aBytes = std::string_view(aDefaults.data(), aDefaults.size()).substr(aField->mFieldOffset);
    switch (aField->mFieldType) {
    case DefFieldType::DT_INT:
    case DefFieldType::DT_ENUM:
      mFields.emplace_back(Scalar<int>(aBytes));
      break;
    case DefFieldType::DT_FLOAT:
      mFields.emplace_back(Scalar<float>(aBytes));
      break;
    case DefFieldType::DT_FLAGS:
      mFields.emplace_back(Scalar<uint32_t>(aBytes));
      break;
    case DefFieldType::DT_VECTOR2:
      mFields.emplace_back(Sexy::SexyVector2{});
      break;
    case DefFieldType::DT_STRING:
    case DefFieldType::DT_IMAGE:
    case DefFieldType::DT_FONT:
      mFields.emplace_back(std::string{});
      break;
    case DefFieldType::DT_ARRAY:
      mFields.emplace_back(Definitions{});
      break;
    case DefFieldType::DT_TRACK_FLOAT:
      mFields.emplace_back(Track{});
      break;
    default:
      throw std::logic_error("Unexpected field type");
    }
  }
}

size_t Definition::FieldIndex(std::string_view theName) const {
  for (size_t i = 0; i < mFields.size(); ++i) {
    if (theName == mMap->mMapFields[i].mFieldName) {
      return i;
    }
  }
  throw std::logic_error(std::format("Unknown definition field '{}'", theName));
}

const DefMap &DefinitionMap(std::string_view theModule) {
  if (theModule == "reanim") {
    return REANIMATOR_DEF_MAP;
  }
  return theModule == "particle" ? PARTICLE_DEF_MAP : TRAIL_DEF_MAP;
}

Track ParseTrack(std::string_view theText) {
  if (theText.find_first_not_of(" \t\r\n") == std::string_view::npos) {
    return {};
  }
  Sexy::XMLParser aParser;
  aParser.SetStringSource(std::format("<track>{}</track>", EscapeXml(theText)));
  Sexy::XMLElement aTag;
  FloatParameterTrack aTrack;
  if (!aParser.NextElement(&aTag) || !DefinitionReadFloatTrackField(&aParser, &aTrack)) {
    throw std::runtime_error("Invalid PopCap track syntax");
  }
  const auto aRelease = [](FloatParameterTrackNode *theNodes) {
    void *aData = theNodes;
    DefinitionFree(aData);
  };
  const std::unique_ptr<FloatParameterTrackNode, decltype(aRelease)> aMemory(aTrack.mNodes, aRelease);
  return {aTrack.mNodes, aTrack.mNodes + aTrack.mCountNodes};
}

std::string TrackText(const Track &theTrack) {
  std::string aText;
  for (size_t i = 0; i < theTrack.size(); ++i) {
    const auto &aNode = theTrack[i];
    if (i != 0) {
      aText += ' ';
    }
    const bool aRange = aNode.mLowValue != aNode.mHighValue || aNode.mDistribution != TodCurves::CURVE_LINEAR;
    if (aRange) {
      aText += std::format("[{}", FloatText(aNode.mLowValue));
      if (aNode.mDistribution != TodCurves::CURVE_LINEAR && XmlCurve(aNode.mDistribution)) {
        aText += std::format(" {}", CurveName(aNode.mDistribution));
      }
      aText += std::format(" {}]", FloatText(aNode.mHighValue));
    } else {
      aText += FloatText(aNode.mLowValue);
    }
    if (theTrack.size() > 1 || aNode.mTime != 0.0f) {
      aText += ',' + Percent(std::max(0.0f, aNode.mTime));
    }
    if (!aRange && aNode.mCurveType != TodCurves::CURVE_LINEAR && XmlCurve(aNode.mCurveType)) {
      aText += std::format(" {}", CurveName(aNode.mCurveType));
    }
  }
  return aText;
}

float Evaluate(const Track &theTrack, float theTime, float theRandom) {
  // The game evaluator takes the original shallow, read-only track view.
  // NOLINTNEXTLINE(cppcoreguidelines-pro-type-const-cast)
  return FloatTrackEvaluate({const_cast<FloatParameterTrackNode *>(theTrack.data()), static_cast<int>(theTrack.size())},
                            theTime, theRandom);
}

Definition LoadDefinition(const fs::path &thePath, const DefMap &theMap) {
  try {
    if (thePath.extension() == ".compiled") {
      return ReadCompiled(ReadFile(thePath), theMap);
    }
    Definition aDefinition(theMap);
    FillXml(aDefinition, ReadXml(thePath));
    return aDefinition;
  } catch (const std::exception &anError) {
    throw std::runtime_error(std::format("{}: {}", thePath.string(), anError.what()));
  }
}

void SaveDefinition(const fs::path &thePath, const Definition &theDefinition, bool theCompile) {
  if (theCompile) {
    WriteFile(thePath, WriteCompiled(theDefinition));
  } else {
    std::string anXml;
    AppendDefinitionXml(anXml, theDefinition, 0);
    WriteFile(thePath, anXml);
  }
}

size_t ConvertDefinitions(std::string_view theModule, bool theCompile, const fs::path &theInput, const fs::path &theOutput) {
  const auto &aMap = DefinitionMap(theModule);
  const auto aSuffix = std::string(FileExtension(theModule)) + (theCompile ? "" : ".compiled");
  const auto anOutputName = [theCompile](const fs::path &thePath) {
    return theCompile ? fs::path(thePath.string() + ".compiled") : fs::path(thePath).replace_extension();
  };
  if (!fs::is_directory(theInput)) {
    if (!theInput.string().ends_with(aSuffix)) {
      throw std::invalid_argument(std::format("Expected an input ending in {}", aSuffix));
    }
    const auto aDestination = fs::is_directory(theOutput) ? theOutput / anOutputName(theInput.filename()) : theOutput;
    SaveDefinition(aDestination, LoadDefinition(theInput, aMap), theCompile);
    return 1;
  }

  std::vector<fs::path> aPaths;
  for (const auto &anEntry : fs::recursive_directory_iterator(theInput)) {
    if (anEntry.is_regular_file() && anEntry.path().string().ends_with(aSuffix)) {
      aPaths.push_back(anEntry.path());
    }
  }
  std::ranges::sort(aPaths);
  std::vector<std::string> anErrors;
  for (const auto &aPath : aPaths) {
    try {
      const auto aRelative = aPath.lexically_relative(theInput);
      SaveDefinition(theOutput / anOutputName(aRelative), LoadDefinition(aPath, aMap), theCompile);
    } catch (const std::exception &anError) {
      anErrors.emplace_back(anError.what());
    }
  }
  if (!anErrors.empty()) {
    std::string aMessage = std::format("Converted {} of {} files", aPaths.size() - anErrors.size(), aPaths.size());
    for (const auto &anError : anErrors) {
      aMessage += '\n' + anError;
    }
    throw std::runtime_error(aMessage);
  }
  return aPaths.size();
}

void PopulateRuntimeDefinition(const Definition &theDefinition, void *theRuntime, const ImageResolver &theImage) {
  theDefinition.mMap->mConstructorFunc(theRuntime);
  for (size_t i = 0; i < theDefinition.mFields.size(); ++i) {
    const auto &aField = theDefinition.mMap->mMapFields[i];
    const auto &aValue = theDefinition.mFields[i];
    void *aDestination = static_cast<char *>(theRuntime) + aField.mFieldOffset;
    if (aField.mFieldType == DefFieldType::DT_FONT) {
      continue;
    }
    if (aField.mFieldType == DefFieldType::DT_IMAGE) {
      *static_cast<Sexy::Image **>(aDestination) = theImage(std::get<std::string>(aValue));
      continue;
    }
    std::visit([&](const auto &theValue) {
      using T = std::decay_t<decltype(theValue)>;
      if constexpr (std::is_same_v<T, Definitions>) {
        if (!theValue.empty()) {
          const auto aStride = static_cast<size_t>(ChildMap(aField).mDefSize);
          auto &anArray = *static_cast<DefinitionArrayDef *>(aDestination);
          anArray.mArrayData = DefinitionAlloc(aStride * theValue.size());
          for (const auto &aChild : theValue) {
            auto *aRecord = static_cast<char *>(anArray.mArrayData) + aStride * anArray.mArrayCount++;
            PopulateRuntimeDefinition(aChild, aRecord, theImage);
          }
        }
      } else if constexpr (std::is_same_v<T, Track>) {
        if (!theValue.empty()) {
          auto &aTrack = *static_cast<FloatParameterTrack *>(aDestination);
          const auto aSize = theValue.size() * sizeof(FloatParameterTrackNode);
          aTrack.mNodes = static_cast<FloatParameterTrackNode *>(DefinitionAlloc(aSize));
          std::memcpy(aTrack.mNodes, theValue.data(), aSize);
          aTrack.mCountNodes = static_cast<int>(theValue.size());
        }
      } else if constexpr (std::is_same_v<T, std::string>) {
        if (!theValue.empty()) {
          auto *aString = static_cast<char *>(DefinitionAlloc(theValue.size() + 1));
          std::ranges::copy(theValue, aString);
          aString[theValue.size()] = '\0';
          *static_cast<const char **>(aDestination) = aString;
        }
      } else {
        std::memcpy(aDestination, &theValue, sizeof(T));
      }
    },
               aValue);
  }
}

int RunDefinition(std::string_view theModule, Arguments theArgs) {
  const auto aSuffix = FileExtension(theModule);
  if (WantsHelp(theArgs)) {
    std::print("Usage: ResoddedTools {0} compile <input{1}|dir> <output{1}.compiled|dir>\n"
               "       ResoddedTools {0} decompile <input{1}.compiled|dir> <output{1}|dir>\n",
               theModule, aSuffix);
    if (theModule == "reanim") {
      std::print("       ResoddedTools reanim inspect <input.reanim|input.reanim.compiled>\n");
    }
    return 0;
  }
  if (theModule == "reanim" && theArgs.size() == 2 && theArgs.front() == "inspect") {
    const auto aDefinition = LoadDefinition(theArgs[1], REANIMATOR_DEF_MAP);
    const auto &aTracks = aDefinition.Get<Definitions>("track");
    std::set<std::string_view> anImages;
    std::set<std::string_view> aFonts;
    std::println("{} FPS, {} tracks", aDefinition.Get<float>("fps"), aTracks.size());
    for (const auto &aTrack : aTracks) {
      const auto &aFrames = aTrack.Get<Definitions>("t");
      std::println("  {}: {} frames", aTrack.Get<std::string>("name"), aFrames.size());
      for (const auto &aFrame : aFrames) {
        anImages.insert(aFrame.Get<std::string>("i"));
        aFonts.insert(aFrame.Get<std::string>("font"));
      }
    }
    for (const auto anImage : anImages) {
      if (!anImage.empty()) {
        std::println("Image {}", anImage);
      }
    }
    for (const auto aFont : aFonts) {
      if (!aFont.empty()) {
        std::println("Font {}", aFont);
      }
    }
    return 0;
  }
  if (theArgs.size() != 3 || (theArgs.front() != "compile" && theArgs.front() != "decompile")) {
    throw std::invalid_argument(std::format("See ResoddedTools {} --help", theModule));
  }
  const auto aCount = ConvertDefinitions(theModule, theArgs.front() == "compile", theArgs[1], theArgs[2]);
  std::println("Converted {} file(s)", aCount);
  return 0;
}

} // namespace Tools
