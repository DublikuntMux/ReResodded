#include "ImageFont.hpp"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <format>
#include <memory>
#include <mutex>
#include <optional>
#include <sstream>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "Color.hpp"
#include "Common.hpp"
#include "Graphics.hpp"
#include "Image.hpp"
#include "Point.hpp"
#include "Rect.hpp"
#include "RenderCommand.hpp"
#include "SexyAppBase.hpp"
#include "SharedImage.hpp"
#include "StringCompare.hpp"
#include "UnicodeText.hpp"
#include <PakInterface.hpp>

using namespace Sexy;

////

SingleDataElement::SingleDataElement(std::string theString) : mString(std::move(theString)) {
}

std::unique_ptr<DataElement> SingleDataElement::Duplicate() {
  return std::make_unique<SingleDataElement>(*this);
}

ListDataElement::ListDataElement() {
  mIsList = true;
}

ListDataElement::ListDataElement(const ListDataElement &theListDataElement)
    : DataElement(theListDataElement) {
  mElementVector.reserve(theListDataElement.mElementVector.size());
  for (const auto &anElement : theListDataElement.mElementVector) {
    mElementVector.push_back(anElement->Duplicate());
  }
}

ListDataElement &ListDataElement::operator=(const ListDataElement &theListDataElement) {
  if (this == &theListDataElement) {
    return *this;
  }

  auto aCopy = ListDataElement(theListDataElement);
  mElementVector = std::move(aCopy.mElementVector);

  return *this;
}

std::unique_ptr<DataElement> ListDataElement::Duplicate() {
  return std::make_unique<ListDataElement>(*this);
}

///

FontLayer::FontLayer(FontData *theFontData) : mFontData(theFontData) {
}

CharData *FontLayer::GetCharData(SexyChar theValue) {
  return &this->mCharData[theValue];
}

bool FontData::Error(const std::string &theError) {
  if (mApp != nullptr) {
    std::string anErrorString = mFontErrorHeader + theError;

    if (!mCurrentLine.empty()) {
      anErrorString += " on Line " + std::format("{}:\r\n\r\n", mCurrentLineNum) + mCurrentLine;
    }

    mApp->Popup(anErrorString);
  }

  return false;
}

bool FontData::DataToLayer(DataElement *theSource, FontLayer **theFontLayer) {
  *theFontLayer = nullptr;

  if (theSource->mIsList) {
    return false;
  }

  std::string const aLayerName = StringToUpper((static_cast<SingleDataElement *>(theSource))->mString);

  auto const anItr = mFontLayerMap.find(aLayerName);
  if (anItr == mFontLayerMap.end()) {
    Error("Undefined Layer");
    return false;
  }

  *theFontLayer = anItr->second;

  return true;
}

bool FontData::GetColorFromDataElement(DataElement *theElement, Color &theColor) {
  if (theElement->mIsList) {
    std::vector<double> aFactorVector;
    if (!DataToDoubleVector(theElement, &aFactorVector) || (aFactorVector.size() != 4)) {
      return false;
    }

    theColor = Color(static_cast<int>(aFactorVector[0] * 255),
                     static_cast<int>(aFactorVector[1] * 255),
                     static_cast<int>(aFactorVector[2] * 255),
                     static_cast<int>(aFactorVector[3] * 255));

    return true;
  }

  int aColor = 0;
  if (!StringToInt((static_cast<SingleDataElement *>(theElement))->mString, &aColor)) {
    return false;
  }

  theColor = Color(aColor);
  return true;
}

namespace {

enum class CommandResult {
  OK,
  INVALID_PARAM_COUNT,
  INVALID_PARAM_TYPE,
  SIZE_MISMATCH,
  FAILED, // the handler reported the error itself
};

using Params = ElementVector;
using CommandHandler = CommandResult (*)(FontData &theData, const Params &theParams);

struct FontCommand {
  const char *mName;
  size_t mParamCount; // not counting the command name
  CommandHandler mHandler;
};

CommandResult ResultFromBool(bool theParamsValid) {
  return theParamsValid ? CommandResult::OK : CommandResult::INVALID_PARAM_TYPE;
}

const std::string &GetSingle(const Params &theParams, size_t theIndex) {
  return static_cast<SingleDataElement *>(theParams[theIndex].get())->mString;
}

bool ReadInt(const Params &theParams, size_t theIndex, int &theValue) {
  return !theParams[theIndex]->mIsList && StringToInt(GetSingle(theParams, theIndex), &theValue);
}

// A character name is a UTF-8 string; its last code point is the character it stands for.
std::optional<uint32_t> ReadCodepoint(const std::string &theString) {
  if (!utf8::is_valid(theString)) {
    return std::nullopt;
  }

  uint32_t aCodepoint = 0;
  auto anItr = theString.begin();
  while (anItr != theString.end()) {
    aCodepoint = utf8::next(anItr, theString.end());
  }
  return aCodepoint;
}

CommandResult Define(FontData &theData, const Params &theParams) {
  if (theParams[1]->mIsList) {
    return CommandResult::INVALID_PARAM_TYPE;
  }

  std::string const aDefineName = StringToUpper(GetSingle(theParams, 1));
  if (FontData::IsImmediate(aDefineName)) {
    return CommandResult::INVALID_PARAM_TYPE;
  }

  theData.mDefineMap.erase(aDefineName);

  if (theParams[2]->mIsList) {
    auto aValues = std::make_unique<ListDataElement>();
    if (!theData.GetValues(static_cast<ListDataElement *>(theParams[2].get()), aValues.get())) {
      return CommandResult::FAILED;
    }

    theData.mDefineMap[aDefineName] = std::move(aValues);
    return CommandResult::OK;
  }

  DataElement *aDerefVal = theData.Dereference(GetSingle(theParams, 2));
  theData.mDefineMap[aDefineName] = aDerefVal != nullptr ? aDerefVal->Duplicate() : theParams[2]->Duplicate();
  return CommandResult::OK;
}

CommandResult CreateHorzSpanRectList(FontData &theData, const Params &theParams) {
  std::vector<int> aRect;
  std::vector<int> aWidths;
  if (theParams[1]->mIsList || !theData.DataToIntVector(theParams[2].get(), &aRect) || aRect.size() != 4 ||
      !theData.DataToIntVector(theParams[3].get(), &aWidths)) {
    return CommandResult::INVALID_PARAM_TYPE;
  }

  auto aRectList = std::make_unique<ListDataElement>();
  int aXPos = 0;
  for (int const aWidth : aWidths) {
    auto aRectElement = std::make_unique<ListDataElement>();
    for (int const aValue : {aRect[0] + aXPos, aRect[1], aWidth, aRect[3]}) {
      aRectElement->mElementVector.push_back(std::make_unique<SingleDataElement>(std::to_string(aValue)));
    }

    aRectList->mElementVector.push_back(std::move(aRectElement));
    aXPos += aWidth;
  }

  theData.mDefineMap[StringToUpper(GetSingle(theParams, 1))] = std::move(aRectList);
  return CommandResult::OK;
}

CommandResult SetDefaultPointSize(FontData &theData, const Params &theParams) {
  return ResultFromBool(ReadInt(theParams, 1, theData.mDefaultPointSize));
}

CommandResult SetCharMap(FontData &theData, const Params &theParams) {
  std::vector<std::string> aFrom;
  std::vector<std::string> aTo;
  if (!theData.DataToStringVector(theParams[1].get(), &aFrom) || !theData.DataToStringVector(theParams[2].get(), &aTo)) {
    return CommandResult::INVALID_PARAM_TYPE;
  }
  if (aFrom.size() != aTo.size()) {
    return CommandResult::SIZE_MISMATCH;
  }

  bool aValid = true;
  for (size_t i = 0; i < aFrom.size(); i++) {
    if (aFrom[i].length() == 1 && aTo[i].length() == 1) {
      theData.mCharMap[static_cast<uint8_t>(aFrom[i][0])] = static_cast<uint8_t>(aTo[i][0]);
    } else {
      aValid = false;
    }
  }
  return ResultFromBool(aValid);
}

void AddLayer(FontData &theData, const std::string &theName, const FontLayer &theLayer) {
  FontLayer &aLayer = theData.mFontLayerList.emplace_back(theLayer);
  aLayer.mBaseOrder = static_cast<int>(theData.mFontLayerList.size() - 1);
  if (!theData.mFontLayerMap.try_emplace(StringToUpper(theName), &aLayer).second) {
    theData.Error("Layer Already Exists");
  }
}

CommandResult CreateLayer(FontData &theData, const Params &theParams) {
  if (theParams[1]->mIsList) {
    return CommandResult::INVALID_PARAM_TYPE;
  }

  AddLayer(theData, GetSingle(theParams, 1), FontLayer(&theData));
  return CommandResult::OK;
}

CommandResult CreateLayerFrom(FontData &theData, const Params &theParams) {
  FontLayer *aSourceLayer = nullptr;
  if (theParams[1]->mIsList || !theData.DataToLayer(theParams[2].get(), &aSourceLayer)) {
    return CommandResult::INVALID_PARAM_TYPE;
  }

  AddLayer(theData, GetSingle(theParams, 1), *aSourceLayer);
  return CommandResult::OK;
}

template <std::vector<std::string> FontLayer::*MEMBER>
CommandResult LayerAddTags(FontData &theData, const Params &theParams) {
  FontLayer *aLayer = nullptr;
  std::vector<std::string> aTags;
  if (!theData.DataToLayer(theParams[1].get(), &aLayer) || !theData.DataToStringVector(theParams[2].get(), &aTags)) {
    return CommandResult::INVALID_PARAM_TYPE;
  }

  for (const std::string &aTag : aTags) {
    (aLayer->*MEMBER).push_back(StringToUpper(aTag));
  }
  return CommandResult::OK;
}

template <int FontLayer::*MEMBER>
CommandResult LayerSetInt(FontData &theData, const Params &theParams) {
  FontLayer *aLayer = nullptr;
  return ResultFromBool(theData.DataToLayer(theParams[1].get(), &aLayer) && ReadInt(theParams, 2, aLayer->*MEMBER));
}

template <Color FontLayer::*MEMBER>
CommandResult LayerSetColor(FontData &theData, const Params &theParams) {
  FontLayer *aLayer = nullptr;
  return ResultFromBool(theData.DataToLayer(theParams[1].get(), &aLayer) &&
                        theData.GetColorFromDataElement(theParams[2].get(), aLayer->*MEMBER));
}

CommandResult LayerPointRange(FontData &theData, const Params &theParams) {
  FontLayer *aLayer = nullptr;
  int aMinPointSize = 0;
  int aMaxPointSize = 0;
  if (!theData.DataToLayer(theParams[1].get(), &aLayer) || !ReadInt(theParams, 2, aMinPointSize) ||
      !ReadInt(theParams, 3, aMaxPointSize)) {
    return CommandResult::INVALID_PARAM_TYPE;
  }

  aLayer->mMinPointSize = aMinPointSize;
  aLayer->mMaxPointSize = aMaxPointSize;
  return CommandResult::OK;
}

CommandResult LayerSetImage(FontData &theData, const Params &theParams) {
  FontLayer *aLayer = nullptr;
  std::string aFileName;
  if (!theData.DataToLayer(theParams[1].get(), &aLayer) || !theData.DataToString(theParams[2].get(), &aFileName)) {
    return CommandResult::INVALID_PARAM_TYPE;
  }

  SharedImageRef const anImage =
      theData.mApp->GetSharedImage(GetPathFrom(aFileName, GetFileDir(theData.mSourceFile)), {}, nullptr);
  if (static_cast<Image *>(anImage) == nullptr) {
    theData.Error("Failed to Load Image");
    return CommandResult::FAILED;
  }

  aLayer->mImage = anImage;
  return CommandResult::OK;
}

CommandResult LayerSetDrawMode(FontData &theData, const Params &theParams) {
  FontLayer *aLayer = nullptr;
  int aDrawMode = 0;
  if (!theData.DataToLayer(theParams[1].get(), &aLayer) || !ReadInt(theParams, 2, aDrawMode) || aDrawMode < 0 ||
      aDrawMode > 1) {
    return CommandResult::INVALID_PARAM_TYPE;
  }

  aLayer->mDrawMode = aDrawMode;
  return CommandResult::OK;
}

CommandResult LayerSetOffset(FontData &theData, const Params &theParams) {
  FontLayer *aLayer = nullptr;
  std::vector<int> anOffset;
  if (!theData.DataToLayer(theParams[1].get(), &aLayer) || !theData.DataToIntVector(theParams[2].get(), &anOffset) ||
      anOffset.size() != 2) {
    return CommandResult::INVALID_PARAM_TYPE;
  }

  aLayer->mOffset = Point(anOffset[0], anOffset[1]);
  return CommandResult::OK;
}

template <int CharData::*MEMBER>
CommandResult LayerSetCharInts(FontData &theData, const Params &theParams) {
  FontLayer *aLayer = nullptr;
  std::vector<std::string> aChars;
  std::vector<int> aValues;
  if (!theData.DataToLayer(theParams[1].get(), &aLayer) || !theData.DataToStringVector(theParams[2].get(), &aChars) ||
      !theData.DataToIntVector(theParams[3].get(), &aValues)) {
    return CommandResult::INVALID_PARAM_TYPE;
  }
  if (aChars.size() != aValues.size()) {
    return CommandResult::SIZE_MISMATCH;
  }

  bool aValid = true;
  for (size_t i = 0; i < aChars.size(); i++) {
    if (std::optional<uint32_t> aCodepoint = ReadCodepoint(aChars[i])) {
      aLayer->mCharData[*aCodepoint].*MEMBER = aValues[i];
    } else {
      aValid = false;
    }
  }
  return ResultFromBool(aValid);
}

bool IsInsideImage(const Rect &theRect, Image const &theImage) {
  return theRect.mX >= 0 && theRect.mY >= 0 && theRect.mWidth >= 0 && theRect.mHeight >= 0 &&
         theRect.mWidth <= theImage.GetWidth() - theRect.mX && theRect.mHeight <= theImage.GetHeight() - theRect.mY;
}

CommandResult LayerSetImageMap(FontData &theData, const Params &theParams) {
  FontLayer *aLayer = nullptr;
  std::vector<std::string> aChars;
  ListDataElement aRectList;
  if (!theData.DataToLayer(theParams[1].get(), &aLayer) || !theData.DataToStringVector(theParams[2].get(), &aChars) ||
      !theData.DataToList(theParams[3].get(), &aRectList)) {
    return CommandResult::INVALID_PARAM_TYPE;
  }
  if (aChars.size() != aRectList.mElementVector.size()) {
    return CommandResult::SIZE_MISMATCH;
  }

  const Image *anImage = aLayer->mImage.Get();
  if (anImage == nullptr) {
    theData.Error("Layer image not set");
    return CommandResult::FAILED;
  }

  bool aValid = true;
  for (size_t i = 0; i < aChars.size(); i++) {
    std::optional<uint32_t> aCodepoint = ReadCodepoint(aChars[i]);
    std::vector<int> aValues;
    if (!aCodepoint || !theData.DataToIntVector(aRectList.mElementVector[i].get(), &aValues) || aValues.size() != 4) {
      aValid = false;
      continue;
    }

    Rect const aRect(aValues[0], aValues[1], aValues[2], aValues[3]);
    if (!IsInsideImage(aRect, *anImage)) {
      theData.Error("Image rectangle out of bounds");
      return CommandResult::FAILED;
    }
    aLayer->mCharData[*aCodepoint].mImageRect = aRect;
  }

  aLayer->mDefaultHeight = 0;
  for (const auto &[aCodepoint, aCharData] : aLayer->mCharData) {
    aLayer->mDefaultHeight = std::max(aLayer->mDefaultHeight, aCharData.mImageRect.mHeight + aCharData.mOffset.mY);
  }
  return ResultFromBool(aValid);
}

CommandResult LayerSetCharOffsets(FontData &theData, const Params &theParams) {
  FontLayer *aLayer = nullptr;
  std::vector<std::string> aChars;
  ListDataElement anOffsetList;
  if (!theData.DataToLayer(theParams[1].get(), &aLayer) || !theData.DataToStringVector(theParams[2].get(), &aChars) ||
      !theData.DataToList(theParams[3].get(), &anOffsetList)) {
    return CommandResult::INVALID_PARAM_TYPE;
  }
  if (aChars.size() != anOffsetList.mElementVector.size()) {
    return CommandResult::SIZE_MISMATCH;
  }

  bool aValid = true;
  for (size_t i = 0; i < aChars.size(); i++) {
    std::optional<uint32_t> aCodepoint = ReadCodepoint(aChars[i]);
    std::vector<int> anOffset;
    if (aCodepoint && theData.DataToIntVector(anOffsetList.mElementVector[i].get(), &anOffset) && anOffset.size() == 2) {
      aLayer->mCharData[*aCodepoint].mOffset = Point(anOffset[0], anOffset[1]);
    } else {
      aValid = false;
    }
  }
  return ResultFromBool(aValid);
}

CommandResult LayerSetKerningPairs(FontData &theData, const Params &theParams) {
  FontLayer *aLayer = nullptr;
  std::vector<std::string> aPairs;
  std::vector<int> anOffsets;
  if (!theData.DataToLayer(theParams[1].get(), &aLayer) || !theData.DataToStringVector(theParams[2].get(), &aPairs) ||
      !theData.DataToIntVector(theParams[3].get(), &anOffsets)) {
    return CommandResult::INVALID_PARAM_TYPE;
  }
  if (aPairs.size() != anOffsets.size()) {
    return CommandResult::SIZE_MISMATCH;
  }

  bool aValid = true;
  for (size_t i = 0; i < aPairs.size(); i++) {
    const std::string &aPair = aPairs[i];
    if (aPair.length() == 2) {
      aLayer->mCharData[static_cast<uint8_t>(aPair[0])].mKerningOffsets[static_cast<uint8_t>(aPair[1])] = anOffsets[i];
    } else {
      aValid = false;
    }
  }
  return ResultFromBool(aValid);
}

constexpr auto FONT_COMMANDS = std::to_array<FontCommand>({
    {"Define", 2, Define},
    {"CreateHorzSpanRectList", 3, CreateHorzSpanRectList},
    {"SetDefaultPointSize", 1, SetDefaultPointSize},
    {"SetCharMap", 2, SetCharMap},
    {"CreateLayer", 1, CreateLayer},
    {"CreateLayerFrom", 2, CreateLayerFrom},
    {"LayerRequireTags", 2, LayerAddTags<&FontLayer::mRequiredTags>},
    {"LayerExcludeTags", 2, LayerAddTags<&FontLayer::mExcludedTags>},
    {"LayerPointRange", 3, LayerPointRange},
    {"LayerSetPointSize", 2, LayerSetInt<&FontLayer::mPointSize>},
    {"LayerSetHeight", 2, LayerSetInt<&FontLayer::mHeight>},
    {"LayerSetImage", 2, LayerSetImage},
    {"LayerSetDrawMode", 2, LayerSetDrawMode},
    {"LayerSetColorMult", 2, LayerSetColor<&FontLayer::mColorMult>},
    {"LayerSetColorAdd", 2, LayerSetColor<&FontLayer::mColorAdd>},
    {"LayerSetAscent", 2, LayerSetInt<&FontLayer::mAscent>},
    {"LayerSetAscentPadding", 2, LayerSetInt<&FontLayer::mAscentPadding>},
    {"LayerSetLineSpacingOffset", 2, LayerSetInt<&FontLayer::mLineSpacingOffset>},
    {"LayerSetOffset", 2, LayerSetOffset},
    {"LayerSetCharWidths", 3, LayerSetCharInts<&CharData::mWidth>},
    {"LayerSetSpacing", 2, LayerSetInt<&FontLayer::mSpacing>},
    {"LayerSetImageMap", 3, LayerSetImageMap},
    {"LayerSetCharOffsets", 3, LayerSetCharOffsets},
    {"LayerSetKerningPairs", 3, LayerSetKerningPairs},
    {"LayerSetBaseOrder", 2, LayerSetInt<&FontLayer::mBaseOrder>},
    {"LayerSetCharOrders", 3, LayerSetCharInts<&CharData::mOrder>},
});

} // namespace

bool FontData::HandleCommand(const ListDataElement &theParams) {
  const ElementVector &aParams = theParams.mElementVector;
  if (aParams.empty() || aParams[0]->mIsList) {
    return false;
  }

  const std::string &aName = GetSingle(aParams, 0);

  // Used in the Chinese versions, not implemented.
  if (CompareNoCase(aName, "LayerSetExInfo") == 0) {
    return true;
  }

  const auto aCommand = std::ranges::find_if(FONT_COMMANDS, [&](const FontCommand &theCommand) {
    return CompareNoCase(aName, theCommand.mName) == 0;
  });
  if (aCommand == FONT_COMMANDS.end()) {
    Error("Unknown Command");
    return false;
  }

  CommandResult aResult = CommandResult::INVALID_PARAM_COUNT;
  if (aParams.size() == aCommand->mParamCount + 1) {
    aResult = aCommand->mHandler(*this, aParams);
  }

  switch (aResult) {
  case CommandResult::OK:
    return true;
  case CommandResult::INVALID_PARAM_COUNT:
    Error("Invalid Number of Parameters");
    return false;
  case CommandResult::INVALID_PARAM_TYPE:
    Error("Invalid Paramater Type");
    return false;
  case CommandResult::SIZE_MISMATCH:
    Error("List Size Mismatch");
    return false;
  case CommandResult::FAILED:
    return false;
  }
  return false;
}

bool FontData::Load(SexyAppBase *theSexyApp, const std::string &theFontDescFileName) {
  if (mInitialized) {
    return false;
  }

  mApp = theSexyApp;
  mCurrentLine = "";

  mFontErrorHeader = "Font Descriptor Error in " + theFontDescFileName + "\r\n";

  mSourceFile = theFontDescFileName;

  mInitialized = LoadDescriptor(theFontDescFileName);

  return mInitialized;
}

bool FontData::LoadLegacy(Image *theFontImage, const std::string &theFontDescFileName) {
  if (mInitialized) {
    return false;
  }

  if (theFontImage == nullptr) {
    return false;
  }

  mApp = gSexyAppBase;

  mFontLayerList.emplace_back(this);
  FontLayer *aFontLayer = &mFontLayerList.back();

  auto const anItr = mFontLayerMap.insert(FontLayerMap::value_type("", aFontLayer)).first;
  if (anItr == mFontLayerMap.end()) {
    return false;
  }

  aFontLayer->mImage = theFontImage;
  aFontLayer->mDefaultHeight = aFontLayer->mImage->GetHeight();
  aFontLayer->mAscent = aFontLayer->mImage->GetHeight();

  const auto aDescriptor = gPakInterface.ReadFile(theFontDescFileName);
  if (!aDescriptor) {
    return false;
  }
  int aCharPos = 0;
  std::istringstream aStream(std::string(aDescriptor->begin(), aDescriptor->end()));
  if (!(aStream >> aFontLayer->mCharData[' '].mWidth >> aFontLayer->mAscent)) {
    return false;
  }

  mSourceFile = theFontDescFileName;

  char aChar = 0;
  while (aStream >> aChar) {
    int aWidth = 0;
    if (!(aStream >> aWidth) || aWidth < 0 || aWidth > theFontImage->GetWidth() - aCharPos) {
      return false;
    }
    const auto aUChar = static_cast<unsigned char>(aChar);

    aFontLayer->mCharData[aUChar].mImageRect = Rect(aCharPos, 0, aWidth, aFontLayer->mImage->GetHeight());
    aFontLayer->mCharData[aUChar].mWidth = aWidth;

    aCharPos += aWidth;
  }

  char c = 0;

  for (c = 'A'; c <= 'Z'; c++) {
    if ((aFontLayer->mCharData[c].mWidth == 0) && (aFontLayer->mCharData[c - 'A' + 'a'].mWidth != 0)) {
      mCharMap[c] = c - 'A' + 'a';
    }
  }

  for (c = 'a'; c <= 'z'; c++) {
    if ((aFontLayer->mCharData[c].mWidth == 0) && (aFontLayer->mCharData[c - 'a' + 'A'].mWidth != 0)) {
      mCharMap[c] = c - 'a' + 'A';
    }
  }

  mInitialized = true;

  return true;
}

////

ImageFont::ImageFont(std::shared_ptr<FontData> theFontData)
    : mFontData(std::move(theFontData)), mPointSize(mFontData->mDefaultPointSize) {
  ImageFont::GenerateActiveFontLayers();
}

ImageFont::ImageFont(SexyAppBase *theSexyApp, const std::string &theFontDescFileName)
    : ImageFont([&] {
        auto aFontData = std::make_shared<FontData>();
        aFontData->Load(theSexyApp, theFontDescFileName);
        return aFontData;
      }()) {
}

ImageFont::ImageFont(Image *theFontImage)
    : mFontData(std::make_shared<FontData>()), mPointSize(mFontData->mDefaultPointSize) {
  mFontData->mInitialized = true;

  mFontData->mFontLayerList.emplace_back(mFontData.get());
  FontLayer *aFontLayer = &mFontData->mFontLayerList.back();

  mFontData->mFontLayerMap.try_emplace("", aFontLayer);
  mFontData->mApp = gSexyAppBase;
  aFontLayer->mImage = theFontImage;
  if (theFontImage != nullptr) {
    aFontLayer->mDefaultHeight = aFontLayer->mImage->GetHeight();
    aFontLayer->mAscent = aFontLayer->mImage->GetHeight();
  }
}

ImageFont::ImageFont(const ImageFont &theImageFont)
    : Font(theImageFont), mFontData(theImageFont.mFontData), mPointSize(theImageFont.mPointSize),
      mTagVector(theImageFont.mTagVector), mActiveListValid(theImageFont.mActiveListValid) {
  if (mActiveListValid) {
    mActiveLayerList = theImageFont.mActiveLayerList;
  }
}

ImageFont::ImageFont(Image *theFontImage, const std::string &theFontDescFileName)
    : ImageFont([&] {
        auto aFontData = std::make_shared<FontData>();
        aFontData->LoadLegacy(theFontImage, theFontDescFileName);
        return aFontData;
      }()) {
}

void ImageFont::GenerateActiveFontLayers() {
  if (!mFontData->mInitialized) {
    return;
  }

  mActiveLayerList.clear();

  uint32_t i = 0;

  mAscent = 0;
  mAscentPadding = 0;
  mHeight = 0;
  mLineSpacingOffset = 0;

  auto anItr = mFontData->mFontLayerList.begin();

  bool aFirstLayer = true;

  while (anItr != mFontData->mFontLayerList.end()) {
    FontLayer *aFontLayer = &*anItr;

    if ((mPointSize >= aFontLayer->mMinPointSize) &&
        ((mPointSize <= aFontLayer->mMaxPointSize) || (aFontLayer->mMaxPointSize == -1))) {
      bool aActive = true;

      // Make sure all required tags are included
      for (i = 0; i < aFontLayer->mRequiredTags.size(); i++) {
        if (std::ranges::find(mTagVector, aFontLayer->mRequiredTags[i]) == mTagVector.end()) {
          aActive = false;
        }
      }

      // Make sure no excluded tags are included
      for (i = 0; i < mTagVector.size(); i++) {
        if (std::ranges::find(aFontLayer->mExcludedTags, mTagVector[i]) !=
            aFontLayer->mExcludedTags.end()) {
          aActive = false;
        }
      }

      if (aActive) {
        mActiveLayerList.emplace_back();

        ActiveFontLayer *anActiveFontLayer = &mActiveLayerList.back();

        anActiveFontLayer->mBaseFontLayer = aFontLayer;

        anActiveFontLayer->mImage = aFontLayer->mImage.Get();
        for (auto const &it : aFontLayer->mCharData) {
          anActiveFontLayer->mCharImageRects[it.first] = it.second.mImageRect; // glyph code and data
        }

        mAscent = std::max(mAscent, aFontLayer->mAscent);
        mHeight = std::max(mHeight, aFontLayer->mHeight != 0 ? aFontLayer->mHeight : aFontLayer->mDefaultHeight);
        if (aFirstLayer || aFontLayer->mAscentPadding < mAscentPadding) {
          mAscentPadding = aFontLayer->mAscentPadding;
        }
        if (aFirstLayer || aFontLayer->mLineSpacingOffset > mLineSpacingOffset) {
          mLineSpacingOffset = aFontLayer->mLineSpacingOffset;
        }

        aFirstLayer = false;
      }
    }

    ++anItr;
  }
}

UnicodeTextOptions ImageFont::GetUnicodeOptions() const {
  return UnicodeTextOptions(mPointSize > 0 ? mPointSize : mHeight);
}

bool ImageFont::NeedsUnicodeLayout(std::string_view theText) {
  Prepare();
  auto anItr = theText.begin();
  const auto anEnd = theText.end();
  while (anItr != anEnd) {
    const uint32_t aChar = utf8::next(anItr, anEnd);
    if (aChar < 128) {
      continue;
    }
    const uint32_t aMapped = GetMappedChar(aChar);
    if (NeedsUnicodeShaping(aChar) || std::ranges::none_of(mActiveLayerList, [aMapped](const auto &theLayer) {
          return theLayer.mBaseFontLayer->mCharData.contains(aMapped);
        })) {
      return true;
    }
  }
  return false;
}

int ImageFont::StringWidth(const std::string &theString) {
  auto *anApp = mFontData->mApp;
  if (anApp && anApp->mUnicodeText && NeedsUnicodeLayout(theString)) {
    return anApp->mUnicodeText->Layout(theString, GetUnicodeOptions()).mWidth;
  }
  int aWidth = 0;
  uint32_t aPrevChar = 0;
  auto it = theString.begin();
  auto const end = theString.end();
  while (it != end) {
    uint32_t const aChar = utf8::next(it, end);

    aWidth += CharWidthKern(aChar, aPrevChar);
    aPrevChar = aChar;
  }

  return aWidth;
}

int ImageFont::CharWidthKern(uint32_t theChar, uint32_t thePrevChar) {
  Prepare();

  int aMaxXPos = 0;

  theChar = GetMappedChar(theChar);
  if (thePrevChar != 0) {
    thePrevChar = GetMappedChar(thePrevChar);
  }

  for (ActiveFontLayer const &anActiveFontLayer : mActiveLayerList) {
    const FontLayer *aBaseLayer = anActiveFontLayer.mBaseFontLayer;
    const auto aCharIt = aBaseLayer->mCharData.find(theChar);
    const int aRawWidth = (aCharIt != aBaseLayer->mCharData.end()) ? aCharIt->second.mWidth : 0;

    int aRawKern = 0;
    if (thePrevChar != 0) {
      const auto aPrevIt = aBaseLayer->mCharData.find(thePrevChar);
      if (aPrevIt != aBaseLayer->mCharData.end()) {
        const auto aKernIt = aPrevIt->second.mKerningOffsets.find(theChar);
        if (aKernIt != aPrevIt->second.mKerningOffsets.end()) {
          aRawKern = aKernIt->second;
        }
      }
    }

    const int aSpacing = (thePrevChar != 0) ? aBaseLayer->mSpacing + aRawKern : 0;
    const int aLayerXPos = aRawWidth + aSpacing;
    aMaxXPos = std::max(aLayerXPos, aMaxXPos);
  }

  return aMaxXPos;
}

int ImageFont::CharWidth(uint32_t theChar) {
  if (theChar >= 128) {
    return Font::CharWidth(theChar);
  }
  return CharWidthKern(theChar, 0);
}

namespace {

std::mutex gRenderCritSec;
RenderCommandList gRenderCommandList;

} // namespace

void ImageFont::DrawStringEx(Graphics *g,
                             int theX,
                             int theY,
                             const std::string &theString,
                             const Color &theColor,
                             const Rect *theClipRect,
                             RectList *theDrawnAreas,
                             int *theWidth) {
  static const CharData EMPTY_CHAR_DATA;

  if (theDrawnAreas != nullptr) {
    theDrawnAreas->clear();
  }

  if (!mFontData->mInitialized) {
    if (theWidth != nullptr) {
      *theWidth = 0;
    }
    return;
  }

  Prepare();

  auto *anApp = mFontData->mApp;
  if (anApp && anApp->mUnicodeText && NeedsUnicodeLayout(theString)) {
    const auto aLayout = anApp->mUnicodeText->Layout(theString, GetUnicodeOptions(), true);
    if (theWidth != nullptr) {
      *theWidth = aLayout.mWidth;
    }
    if (aLayout.mImage) {
      const Rect aSrc(0, 0, aLayout.mInk.mWidth, aLayout.mInk.mHeight);
      const int aX = theX + aLayout.mInk.mX;
      const int aY = theY + aLayout.mInk.mY - aLayout.mBaseline;
      if (theDrawnAreas != nullptr) {
        theDrawnAreas->emplace_back(aX, aY, aSrc.mWidth, aSrc.mHeight);
      }
      g->mDestImage->BltF(aLayout.mImage, aX + g->mTransX, aY + g->mTransY, aSrc,
                          theClipRect ? *theClipRect : g->mClipRect, theColor, g->GetDrawMode());
    }
    return;
  }

  auto const aLock = std::scoped_lock(gRenderCritSec);
  gRenderCommandList.Clear();

  bool const aColorizeImages = g->GetColorizeImages();
  g->SetColorizeImages(true);

  int aCurXPos = theX;
  auto it = theString.begin();
  auto const end = theString.end();

  while (it != end) {
    const uint32_t aCodePoint = utf8::next(it, end);
    const uint32_t aChar = GetMappedChar(aCodePoint);

    uint32_t aNextChar = 0;
    if (it != end) {
      auto aItCopy = it;
      aNextChar = GetMappedChar(utf8::next(aItCopy, end));
    }

    int aMaxXPos = aCurXPos;

    for (ActiveFontLayer &anActiveFontLayer : mActiveLayerList) {
      const FontLayer *aBaseLayer = anActiveFontLayer.mBaseFontLayer;
      const auto aCharIt = aBaseLayer->mCharData.find(aChar);
      const CharData &aCharData = (aCharIt != aBaseLayer->mCharData.end()) ? aCharIt->second : EMPTY_CHAR_DATA;

      int aKerning = 0;
      if (aNextChar != 0 && !aCharData.mKerningOffsets.empty()) {
        const auto aKernIt = aCharData.mKerningOffsets.find(aNextChar);
        if (aKernIt != aCharData.mKerningOffsets.end()) {
          aKerning = aKernIt->second;
        }
      }

      int aLayerXPos = aCurXPos;
      const int anImageX = aLayerXPos + aBaseLayer->mOffset.mX + aCharData.mOffset.mX;
      const int anImageY = theY - (aBaseLayer->mAscent - aBaseLayer->mOffset.mY - aCharData.mOffset.mY);
      const int aSpacing = (aNextChar != 0) ? (aBaseLayer->mSpacing + aKerning) : 0;

      const auto aRectIt = anActiveFontLayer.mCharImageRects.find(aChar);
      const bool aHasRect = (aRectIt != anActiveFontLayer.mCharImageRects.end() &&
                             aRectIt->second.mWidth > 0 && aRectIt->second.mHeight > 0);

      if (aHasRect) {
        Color aColor;
        aColor.mRed = std::clamp((theColor.mRed * aBaseLayer->mColorMult.mRed / 255) + aBaseLayer->mColorAdd.mRed, 0, 255);
        aColor.mGreen = std::clamp((theColor.mGreen * aBaseLayer->mColorMult.mGreen / 255) + aBaseLayer->mColorAdd.mGreen, 0, 255);
        aColor.mBlue = std::clamp((theColor.mBlue * aBaseLayer->mColorMult.mBlue / 255) + aBaseLayer->mColorAdd.mBlue, 0, 255);
        aColor.mAlpha = std::clamp((theColor.mAlpha * aBaseLayer->mColorMult.mAlpha / 255) + aBaseLayer->mColorAdd.mAlpha, 0, 255);

        const int anOrder = aBaseLayer->mBaseOrder + aCharData.mOrder;
        RenderCommand *aRenderCommand = gRenderCommandList.PushWithOrder(anOrder);
        if (!aRenderCommand) {
          break;
        }

        aRenderCommand->mImage = anActiveFontLayer.mImage;
        aRenderCommand->mColor = aColor;
        aRenderCommand->mDestX = anImageX;
        aRenderCommand->mDestY = anImageY;
        aRenderCommand->mSrc = aRectIt->second;
        aRenderCommand->mMode = aBaseLayer->mDrawMode;
      }

      if (theDrawnAreas != nullptr) {
        const Rect aSrc = aHasRect ? aRectIt->second : Rect(0, 0, 0, 0);
        theDrawnAreas->emplace_back(anImageX, anImageY, aSrc.mWidth, aSrc.mHeight);
      }

      aLayerXPos += aCharData.mWidth + aSpacing;
      aMaxXPos = std::max(aLayerXPos, aMaxXPos);
    }

    aCurXPos = aMaxXPos;
  }

  if (theWidth != nullptr) {
    *theWidth = aCurXPos - theX;
  }

  const Color anOrigColor = g->GetColor();
  const int anOrigDrawMode = g->GetDrawMode();
  for (const auto &aCommand : gRenderCommandList) {
    if (aCommand.mMode != -1) {
      g->SetDrawMode(aCommand.mMode);
    } else {
      g->SetDrawMode(anOrigDrawMode);
    }
    g->SetColor(aCommand.mColor);
    if (aCommand.mImage) {
      g->DrawImage(aCommand.mImage,
                   aCommand.mDestX,
                   aCommand.mDestY,
                   aCommand.mSrc);
    }
  }

  g->SetDrawMode(anOrigDrawMode);
  g->SetColor(anOrigColor);
  g->SetColorizeImages(aColorizeImages);
}

SexyChar ImageFont::GetMappedChar(uint32_t theValue) {
  auto const it = mFontData->mCharMap.find(theValue);
  return (it != mFontData->mCharMap.end()) ? it->second : theValue;
}

void ImageFont::DrawString(
    Graphics *g, int theX, int theY, const std::string &theString, const Color &theColor, const Rect &theClipRect) {
  DrawStringEx(g, theX, theY, theString, theColor, &theClipRect, nullptr, nullptr);
}

std::unique_ptr<Font> ImageFont::Duplicate() {
  return std::make_unique<ImageFont>(*this);
}

int ImageFont::GetPointSize() {
  return mPointSize;
}

int ImageFont::GetDefaultPointSize() {
  return mFontData->mDefaultPointSize;
}

bool ImageFont::AddTag(const std::string &theTagName) {
  if (HasTag(theTagName)) {
    return false;
  }

  std::string const aTagName = StringToUpper(theTagName);
  mTagVector.push_back(aTagName);
  mActiveListValid = false;
  return true;
}

bool ImageFont::RemoveTag(const std::string &theTagName) {
  std::string const aTagName = StringToUpper(theTagName);

  auto const anItr = std::ranges::find(mTagVector, aTagName);
  if (anItr == mTagVector.end()) {
    return false;
  }

  mTagVector.erase(anItr);
  mActiveListValid = false;
  return true;
}

bool ImageFont::HasTag(const std::string &theTagName) {
  std::string const aTagName = StringToUpper(theTagName);
  auto const anItr = std::ranges::find(mTagVector, aTagName);
  return anItr != mTagVector.end();
}

std::string ImageFont::GetDefine(const std::string &theName) {
  DataElement *aDataElement = mFontData->Dereference(theName);

  if (aDataElement == nullptr) {
    return "";
  }

  return mFontData->DataElementToString(aDataElement);
}

void ImageFont::Prepare() {
  if (!mActiveListValid) {
    GenerateActiveFontLayers();
    mActiveListValid = true;
  }
}
