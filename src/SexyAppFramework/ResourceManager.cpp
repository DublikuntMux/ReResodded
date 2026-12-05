#include "ResourceManager.hpp"

#include <algorithm>
#include <atomic>
#include <charconv>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <format>
#include <memory>
#include <string>
#include <string_view>
#include <system_error>
#include <type_traits>
#include <utility>
#include <vector>

#include "Common.hpp"
#include "Image.hpp"
#include "ImageFont.hpp"
#include "Parallel.hpp"
#include "Renderer.hpp"
#include "SexyAppBase.hpp"
#include "SharedImage.hpp"
#include "SoundManager.hpp"
#include "StringCompare.hpp"
#include "SysFont.hpp"
#include "XMLParser.hpp"
#include <ImageLib.hpp>

// #define SEXY_PERF_ENABLED
#include "PerfTimer.hpp"

using namespace Sexy;

///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
void ResourceManager::ImageRes::DeleteResource() {
  mImage.Release();
}

///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
void ResourceManager::SoundRes::DeleteResource() {
  if (mSoundId >= 0) {
    gSexyAppBase->mSoundManager->ReleaseSound(mSoundId);
  }

  mSoundId = -1;
}

///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
void ResourceManager::FontRes::DeleteResource() {
  mFont.reset();

  mImage.reset();
}

///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
ResourceManager::ResourceManager(SexyAppBase *theApp) : mApp(theApp) {
}

///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
ResourceManager::~ResourceManager() {
  // Sounds live in the sound manager and are not released by the maps.
  DeleteResources(mSoundMap, "");
}

///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
bool ResourceManager::IsGroupLoaded(const std::string &theGroup) {
  return mLoadedGroups.contains(theGroup);
}

///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
template <typename T>
void ResourceManager::DeleteResources(ResMap<T> &theMap, const std::string &theGroup) {
  for (auto &anItr : theMap) {
    if (theGroup.empty() || anItr.second.mResGroup == theGroup) {
      anItr.second.DeleteResource();
    }
  }
}

///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
void ResourceManager::DeleteResources(const std::string &theGroup) {
  DeleteResources(mImageMap, theGroup);
  DeleteResources(mSoundMap, theGroup);
  DeleteResources(mFontMap, theGroup);
  mLoadedGroups.erase(theGroup);
}

///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
std::string ResourceManager::GetErrorText() {
  return mError;
}

///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
bool ResourceManager::HadError() const {
  return mHasFailed;
}

///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
bool ResourceManager::Fail(const std::string &theErrorText) {
  if (!mHasFailed) {
    mHasFailed = true;
    if (mXMLParser == nullptr) {
      mError = theErrorText;
      return false;
    }

    int aLineNum = mXMLParser->GetCurrentLineNum();

    std::string aLineNumStr;
    aLineNumStr = std::format("{}", aLineNum);

    mError = theErrorText;

    if (aLineNum > 0) {
      mError += std::string(" on Line ") + aLineNumStr;
    }

    if (!mXMLParser->GetFileName().empty()) {
      mError += " in File '" + mXMLParser->GetFileName() + "'";
    }
  }

  return false;
}

///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
bool ResourceManager::ParseCommonAttributes(XMLElement &theElement, BaseRes &theRes) {
  const std::string &aPath = theElement.mAttributes["path"];
  if (aPath.empty()) {
    return Fail("No path specified.");
  }

  theRes.mXMLAttributes = theElement.mAttributes;
  theRes.mFromProgram = false;
  if (aPath[0] == '!') {
    theRes.mPath = aPath;
    if (aPath == "!program") {
      theRes.mFromProgram = true;
    }
  } else {
    theRes.mPath = mDefaultPath + aPath;
  }

  std::string anId;
  auto const anItr = theElement.mAttributes.find("id");
  if (anItr == theElement.mAttributes.end()) {
    anId = mDefaultIdPrefix + GetFileName(theRes.mPath, true);
  } else {
    anId = mDefaultIdPrefix + anItr->second;
  }

  theRes.mResGroup = mCurResGroup;
  theRes.mId = anId;
  return true;
}

template <typename T>
T *ResourceManager::ParseCommonResource(XMLElement &theElement, ResMap<T> &theMap) {
  T aParsed;
  if (!ParseCommonAttributes(theElement, aParsed)) {
    return nullptr;
  }

  auto [anItr, aInserted] = theMap.try_emplace(aParsed.mId);
  T &aRes = anItr->second;
  if (aInserted) {
    aRes = std::move(aParsed);
    mCurResGroupList->push_back(&aRes);
  } else if (mAllowAlreadyDefinedResources) {
    aRes.mPath = aParsed.mPath;
    aRes.mXMLAttributes = aParsed.mXMLAttributes;
  } else {
    Fail("Resource already defined.");
    return nullptr;
  }
  return &aRes;
}

///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
namespace {

template <typename Number>
bool ReadNumber(std::string_view theText, Number &theNumber, int theBase = 10) {
  constexpr std::string_view SPACE = " \t\r\n";
  const auto aFirst = theText.find_first_not_of(SPACE);
  if (aFirst == std::string_view::npos) {
    return false;
  }
  const auto aLast = theText.find_last_not_of(SPACE);
  theText = theText.substr(aFirst, aLast - aFirst + 1);
  if (theText.starts_with('+')) {
    theText.remove_prefix(1);
  }
  if (theBase == 16 && (theText.starts_with("0x") || theText.starts_with("0X"))) {
    theText.remove_prefix(2);
  }

  const char *const aBegin = theText.data();
  const char *const anEnd = aBegin + theText.size();
  std::from_chars_result aResult{};
  if constexpr (std::is_floating_point_v<Number>) {
    aResult = std::from_chars(aBegin, anEnd, theNumber);
  } else {
    aResult = std::from_chars(aBegin, anEnd, theNumber, theBase);
  }
  return aResult.ec == std::errc{} && aResult.ptr == anEnd;
}

template <typename Number>
bool ReadNumberAttribute(const XMLParamMap &theAttributes, const char *theName, Number &theNumber, int theBase = 10) {
  const auto anEntry = theAttributes.find(theName);
  return anEntry == theAttributes.end() || ReadNumber(anEntry->second, theNumber, theBase);
}

bool ReadIntVector(std::string_view theValue, std::vector<int> &theVector) {
  std::vector<int> aValues;
  for (;;) {
    const auto aSeparator = theValue.find(',');
    int aNumber = 0;
    if (!ReadNumber(theValue.substr(0, aSeparator), aNumber)) {
      return false;
    }
    aValues.push_back(aNumber);
    if (aSeparator == std::string_view::npos) {
      break;
    }
    theValue.remove_prefix(aSeparator + 1);
  }
  theVector = std::move(aValues);
  return true;
}

} // namespace

bool ResourceManager::ParseSoundResource(XMLElement &theElement) {
  SoundRes *aRes = ParseCommonResource(theElement, mSoundMap);
  if (aRes == nullptr) {
    return false;
  }

  if (!ReadNumberAttribute(theElement.mAttributes, "volume", aRes->mVolume)) {
    return Fail("Invalid sound volume.");
  }
  if (!ReadNumberAttribute(theElement.mAttributes, "pan", aRes->mPanning)) {
    return Fail("Invalid sound pan.");
  }
  return true;
}

bool ResourceManager::ParseImageResource(XMLElement &theElement) {
  ImageRes *aRes = ParseCommonResource(theElement, mImageMap);
  if (aRes == nullptr) {
    return false;
  }

  aRes->mA4R4G4B4 = theElement.mAttributes.contains("a4r4g4b4");
  aRes->mAutoFindAlpha = !theElement.mAttributes.contains("noalpha");

  XMLParamMap::iterator anItr;
  anItr = theElement.mAttributes.find("alphaimage");
  if (anItr != theElement.mAttributes.end()) {
    aRes->mAlphaImage = mDefaultPath + anItr->second;
  }

  aRes->mAlphaColor = 0xFFFFFF;
  if (!ReadNumberAttribute(theElement.mAttributes, "alphacolor", aRes->mAlphaColor, 16)) {
    return Fail("Invalid image alpha color.");
  }

  anItr = theElement.mAttributes.find("variant");
  if (anItr != theElement.mAttributes.end()) {
    aRes->mVariant = anItr->second;
  }

  anItr = theElement.mAttributes.find("alphagrid");
  if (anItr != theElement.mAttributes.end()) {
    aRes->mAlphaGridImage = mDefaultPath + anItr->second;
  }

  aRes->mRows = 1;
  aRes->mCols = 1;
  if (!ReadNumberAttribute(theElement.mAttributes, "rows", aRes->mRows) ||
      !ReadNumberAttribute(theElement.mAttributes, "cols", aRes->mCols) ||
      aRes->mRows <= 0 || aRes->mCols <= 0) {
    return Fail("Image rows and cols must be positive integers.");
  }

  anItr = theElement.mAttributes.find("anim");
  AnimType anAnimType = AnimType::ANIM_TYPE_NONE;
  if (anItr != theElement.mAttributes.end()) {
    const SexyCharByte *aType = anItr->second.c_str();

    if (CompareNoCase(aType, "none") == 0) {
      anAnimType = AnimType::ANIM_TYPE_NONE;
    } else if (CompareNoCase(aType, "once") == 0) {
      anAnimType = AnimType::ANIM_TYPE_ONCE;
    } else if (CompareNoCase(aType, "loop") == 0) {
      anAnimType = AnimType::ANIM_TYPE_LOOP;
    } else if (CompareNoCase(aType, "pingpong") == 0) {
      anAnimType = AnimType::ANIM_TYPE_PING_PONG;
    } else {
      Fail("Invalid animation type.");
      return false;
    }
  }
  aRes->mAnimInfo.mAnimType = anAnimType;
  if (anAnimType != AnimType::ANIM_TYPE_NONE) {
    int const aNumCels = std::max(aRes->mRows, aRes->mCols);
    int aBeginDelay = 0;
    int anEndDelay = 0;

    if (!ReadNumberAttribute(theElement.mAttributes, "framedelay", aRes->mAnimInfo.mFrameDelay) ||
        !ReadNumberAttribute(theElement.mAttributes, "begindelay", aBeginDelay) ||
        !ReadNumberAttribute(theElement.mAttributes, "enddelay", anEndDelay)) {
      return Fail("Invalid animation delay.");
    }

    anItr = theElement.mAttributes.find("perframedelay");
    if (anItr != theElement.mAttributes.end() && !ReadIntVector(anItr->second, aRes->mAnimInfo.mPerFrameDelay)) {
      return Fail("Invalid animation frame delay list.");
    }

    anItr = theElement.mAttributes.find("framemap");
    if (anItr != theElement.mAttributes.end() && !ReadIntVector(anItr->second, aRes->mAnimInfo.mFrameMap)) {
      return Fail("Invalid animation frame map.");
    }

    aRes->mAnimInfo.Compute(aNumCels, aBeginDelay, anEndDelay);
  }

  return true;
}

///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
bool ResourceManager::ParseFontResource(XMLElement &theElement) {
  FontRes *aRes = ParseCommonResource(theElement, mFontMap);
  if (aRes == nullptr) {
    return false;
  }

  XMLParamMap::iterator anItr;
  anItr = theElement.mAttributes.find("image");
  if (anItr != theElement.mAttributes.end()) {
    aRes->mImagePath = anItr->second;
  }

  anItr = theElement.mAttributes.find("tags");
  if (anItr != theElement.mAttributes.end()) {
    aRes->mTags = anItr->second;
  }

  if (strncmp(aRes->mPath.c_str(), "!sys:", 5) == 0) {
    aRes->mSysFont = true;
    aRes->mPath = aRes->mPath.substr(5);

    anItr = theElement.mAttributes.find("size");
    if (anItr == theElement.mAttributes.end() || !ReadNumber(anItr->second, aRes->mSize) || aRes->mSize <= 0) {
      return Fail("SysFont needs point size");
    }

    aRes->mBold = theElement.mAttributes.contains("bold");
    aRes->mItalic = theElement.mAttributes.contains("italic");
    aRes->mShadow = theElement.mAttributes.contains("shadow");
    aRes->mUnderline = theElement.mAttributes.contains("underline");
  } else {
    aRes->mSysFont = false;
  }

  return true;
}

///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
bool ResourceManager::ParseSetDefaults(XMLElement &theElement) {
  XMLParamMap::iterator anItr;
  anItr = theElement.mAttributes.find("path");
  if (anItr != theElement.mAttributes.end()) {
    mDefaultPath = RemoveTrailingSlash(anItr->second) + '/';
  }

  anItr = theElement.mAttributes.find("idprefix");
  if (anItr != theElement.mAttributes.end()) {
    mDefaultIdPrefix = RemoveTrailingSlash(anItr->second);
  }

  return true;
}

///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
bool ResourceManager::ParseResources() {
  for (;;) {
    XMLElement anElement;
    if (!mXMLParser->NextElement(&anElement)) {
      return false;
    }
    if (anElement.mType == XMLElement::TYPE_END) {
      return true;
    }
    if (anElement.mType == XMLElement::TYPE_ELEMENT) {
      return Fail("Element Not Expected '" + anElement.mValue + "'");
    }
    if (anElement.mType != XMLElement::TYPE_START) {
      continue;
    }

    bool (ResourceManager::*aParse)(XMLElement &) = nullptr;
    if (anElement.mValue == "Image") {
      aParse = &ResourceManager::ParseImageResource;
    } else if (anElement.mValue == "Sound") {
      aParse = &ResourceManager::ParseSoundResource;
    } else if (anElement.mValue == "Font") {
      aParse = &ResourceManager::ParseFontResource;
    } else if (anElement.mValue == "SetDefaults") {
      aParse = &ResourceManager::ParseSetDefaults;
    } else {
      return Fail("Invalid Section '" + anElement.mValue + "'");
    }

    if (!(this->*aParse)(anElement) || !mXMLParser->NextElement(&anElement)) {
      return false;
    }
    if (anElement.mType != XMLElement::TYPE_END) {
      return Fail("Unexpected element found.");
    }
  }
}

bool ResourceManager::DoParseResources() {
  if (!mXMLParser->HasFailed()) {
    for (;;) {
      XMLElement aXMLElement;
      if (!mXMLParser->NextElement(&aXMLElement)) {
        break;
      }

      if (aXMLElement.mType == XMLElement::TYPE_START) {
        if (aXMLElement.mValue == "Resources") {
          mCurResGroup = aXMLElement.mAttributes["id"];
          mCurResGroupList = &mResGroupMap[mCurResGroup];

          if (mCurResGroup.empty()) {
            Fail("No id specified.");
            break;
          }

          if (!ParseResources()) {
            break;
          }
        } else {
          Fail("Invalid Section '" + aXMLElement.mValue + "'");
          break;
        }
      } else if (aXMLElement.mType == XMLElement::TYPE_ELEMENT) {
        Fail("Element Not Expected '" + aXMLElement.mValue + "'");
        break;
      }
    }
  }

  if (mXMLParser->HasFailed()) {
    Fail(mXMLParser->GetErrorText());
  }

  mXMLParser.reset();

  return !mHasFailed;
}

///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
bool ResourceManager::ParseResourcesFile(const std::string &theFilename) {
  mXMLParser = std::make_unique<XMLParser>();
  if (!mXMLParser->OpenFile(theFilename)) {
    Fail("Resource file not found: " + theFilename);
  }

  XMLElement aXMLElement;
  while (!mXMLParser->HasFailed()) {
    if (!mXMLParser->NextElement(&aXMLElement)) {
      Fail(mXMLParser->GetErrorText());
    }

    if (aXMLElement.mType == XMLElement::TYPE_START) {
      if (aXMLElement.mValue != "ResourceManifest") {
        break;
      }
      return DoParseResources();
    }
  }

  Fail("Expecting ResourceManifest tag");

  return DoParseResources();
}

bool ResourceManager::AddResourcesFile(const std::string &theFilename) {
  return ReparseResourcesFile(theFilename);
}

///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
bool ResourceManager::ReparseResourcesFile(const std::string &theFilename) {
  bool const aOldDefined = mAllowAlreadyDefinedResources;
  mAllowAlreadyDefinedResources = true;

  bool const aResult = ParseResourcesFile(theFilename);

  mAllowAlreadyDefinedResources = aOldDefined;

  return aResult;
}

///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
bool ResourceManager::LoadAlphaGridImage(ImageRes *theRes, Image *theImage) {
  std::unique_ptr<ImageLib::Image> anAlphaImage = ImageLib::GetImage(theRes->mAlphaGridImage, true);
  if (anAlphaImage == nullptr) {
    return Fail(std::format("Failed to load image: {}", theRes->mAlphaGridImage));
  }

  int const aNumRows = theRes->mRows;
  int const aNumCols = theRes->mCols;
  if (aNumRows <= 0 || aNumCols <= 0) {
    return Fail(std::format("Invalid grid dimensions for {}", theRes->mPath));
  }

  int const aCelWidth = theImage->mWidth / aNumCols;
  int const aCelHeight = theImage->mHeight / aNumRows;
  if (aCelWidth <= 0 || aCelHeight <= 0) {
    return Fail(std::format("Invalid cell dimensions for {}", theRes->mPath));
  }

  if (anAlphaImage->mBits.empty() || anAlphaImage->mWidth != aCelWidth || anAlphaImage->mHeight != aCelHeight) {
    return Fail(std::format("GridAlphaImage size mismatch between {} and {}", theRes->mPath, theRes->mAlphaGridImage));
  }

  uint32_t *aMasterRowPtr = theImage->GetBits();
  if (aMasterRowPtr == nullptr) {
    return Fail(std::format("Failed to access image bits: {}", theRes->mPath));
  }

  for (int i = 0; i < aNumRows; i++) {
    uint32_t *aMasterColPtr = aMasterRowPtr;
    for (int j = 0; j < aNumCols; j++) {
      uint32_t *aRowPtr = aMasterColPtr;
      uint32_t const *anAlphaBits = anAlphaImage->mBits.data();
      for (int y = 0; y < aCelHeight; y++) {
        uint32_t *aDestPtr = aRowPtr;
        for (int x = 0; x < aCelWidth; x++) {
          *aDestPtr = (*aDestPtr & 0x00FFFFFFu) | ((*anAlphaBits & 0xFFu) << 24u);
          ++anAlphaBits;
          ++aDestPtr;
        }
        aRowPtr += theImage->mWidth;
      }

      aMasterColPtr += aCelWidth;
    }
    aMasterRowPtr += aCelHeight * theImage->mWidth;
  }

  theImage->BitsChanged();
  return true;
}

///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
bool ResourceManager::LoadAlphaImage(ImageRes *theRes, Image *theImage) {
  SEXY_PERF_BEGIN("ResourceManager::GetImage");
  std::unique_ptr<ImageLib::Image> anAlphaImage = ImageLib::GetImage(theRes->mAlphaImage, true);
  SEXY_PERF_END("ResourceManager::GetImage");

  if (anAlphaImage == nullptr) {
    return Fail(std::format("Failed to load image: {}", theRes->mAlphaImage));
  }

  if (anAlphaImage->mWidth != theImage->mWidth || anAlphaImage->mHeight != theImage->mHeight) {
    return Fail(std::format("AlphaImage size mismatch between {} and {}", theRes->mPath, theRes->mAlphaImage));
  }

  uint32_t *aBits1 = theImage->GetBits();
  uint32_t const *aBits2 = anAlphaImage->mBits.data();
  if (aBits1 == nullptr || aBits2 == nullptr) {
    return Fail(std::format("Failed to access image bits: {}", theRes->mPath));
  }

  int const aSize = theImage->mWidth * theImage->mHeight;

  for (int i = 0; i < aSize; i++) {
    *aBits1 = (*aBits1 & 0x00FFFFFFu) | ((*aBits2 & 0xFFu) << 24u);
    ++aBits1;
    ++aBits2;
  }

  theImage->BitsChanged();
  return true;
}

///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
bool ResourceManager::DoLoadImage(ImageRes *theRes) {
  SEXY_PERF_BEGIN("ResourceManager:GetImage");

  bool aIsNew = false;
  ImageLib::gAlphaComposeColor = static_cast<int>(theRes->mAlphaColor & 0x00FFFFFFu);
  SharedImageRef aSharedImageRef = gSexyAppBase->GetSharedImage(theRes->mPath, theRes->mVariant, &aIsNew);
  ImageLib::gAlphaComposeColor = 0xFFFFFF;

  Image *anImage = aSharedImageRef.Get();

  if (anImage == nullptr) {
    return Fail(std::format("Failed to load image: {}", theRes->mPath));
  }

  if (aIsNew) {
    if ((!theRes->mAlphaImage.empty()) && (!LoadAlphaImage(theRes, anImage))) {
      return false;
    }

    if ((!theRes->mAlphaGridImage.empty()) && (!LoadAlphaGridImage(theRes, anImage))) {
      return false;
    }
  }

  anImage->CommitBits();
  theRes->mImage = std::move(aSharedImageRef);

  if (theRes->mA4R4G4B4) {
    anImage->mGPUFlags |= IMAGE_FLAG_USE_A4R4G4B4;
  }

  if (theRes->mAnimInfo.mAnimType != AnimType::ANIM_TYPE_NONE) {
    anImage->mAnimInfo = std::make_unique<AnimInfo>(theRes->mAnimInfo);
  }

  anImage->mNumRows = theRes->mRows;
  anImage->mNumCols = theRes->mCols;

  ResourceLoadedHook(theRes);
  return true;
}

///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
void ResourceManager::DeleteImage(const std::string &theName) {
  ReplaceImage(theName, nullptr);
}

///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////

SharedImageRef ResourceManager::LoadImage(const std::string &theName) {
  auto const anItr = mImageMap.find(theName);
  if (anItr == mImageMap.end()) {
    return {};
  }

  ImageRes *aRes = &anItr->second;
  if (static_cast<Image *>(aRes->mImage) != nullptr) {
    return aRes->mImage;
  }

  if (aRes->mFromProgram) {
    return {};
  }

  if (!DoLoadImage(aRes)) {
    return {};
  }

  return aRes->mImage;
}

///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
bool ResourceManager::DoLoadSound(SoundRes *theRes) {
  SoundRes *aRes = theRes;

  SEXY_PERF_BEGIN("ResourceManager:LoadSound");
  int const aSoundId = mApp->mSoundManager->GetFreeSoundId();
  if (aSoundId < 0) {
    return Fail("Out of free sound ids");
  }

  if (!mApp->mSoundManager->LoadSound(aSoundId, aRes->mPath)) {
    return Fail(std::format("Failed to load sound: {}", aRes->mPath));
  }
  SEXY_PERF_END("ResourceManager:LoadSound");

  SoundLoaded(*theRes, aSoundId);
  return true;
}

void ResourceManager::SoundLoaded(SoundRes &theRes, int theSoundId) {
  if (theRes.mVolume >= 0) {
    mApp->mSoundManager->SetBaseVolume(theSoundId, theRes.mVolume);
  }

  if (theRes.mPanning != 0) {
    mApp->mSoundManager->SetBasePan(theSoundId, theRes.mPanning);
  }

  theRes.mSoundId = theSoundId;

  ResourceLoadedHook(&theRes);
}

bool ResourceManager::LoadSounds(const std::string &theGroup, std::atomic<int> &theNumLoaded) {
  struct Loading {
    SoundRes *mRes;
    int mSoundId;
    bool mIsLoaded = false;
  };
  std::vector<Loading> aLoadings;
  int aSoundId = -1;

  StartLoadResources(theGroup);
  for (BaseRes *aRes : *mCurResGroupList) {
    if (aRes->mType != ResType::RES_TYPE_SOUND || aRes->mFromProgram || static_cast<SoundRes *>(aRes)->mSoundId != -1) {
      continue;
    }

    aSoundId = mApp->mSoundManager->GetFreeSoundId(aSoundId + 1);
    if (aSoundId < 0) {
      return Fail("Out of free sound ids");
    }
    aLoadings.push_back({static_cast<SoundRes *>(aRes), aSoundId});
  }

  ParallelFor(aLoadings.size(), [&](size_t theIndex) {
    Loading &aLoading = aLoadings[theIndex];
    aLoading.mIsLoaded = mApp->mSoundManager->LoadSound(aLoading.mSoundId, aLoading.mRes->mPath);
    theNumLoaded++;
  });

  for (const Loading &aLoading : aLoadings) {
    if (!aLoading.mIsLoaded) {
      return Fail(std::format("Failed to load sound: {}", aLoading.mRes->mPath));
    }
    SoundLoaded(*aLoading.mRes, aLoading.mSoundId);
  }
  return true;
}

///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
bool ResourceManager::DoLoadFont(FontRes *theRes) {
  std::unique_ptr<Font> aFont;

  SEXY_PERF_BEGIN("ResourceManager:DoLoadFont");

  if (theRes->mSysFont) {
    auto aSysFont = std::make_unique<SysFont>(theRes->mPath, theRes->mSize, theRes->mBold, theRes->mItalic, theRes->mUnderline);
    aSysFont->mDrawShadow = theRes->mShadow;
    aFont = std::move(aSysFont);
  } else if (theRes->mImagePath.empty()) {
    if (strncmp(theRes->mPath.c_str(), "!ref:", 5) == 0) {
      std::string const aRefName = theRes->mPath.substr(5);
      Font *aRefFont = GetFont(aRefName);
      if (aRefFont == nullptr) {
        return Fail("Ref font not found: " + aRefName);
      }

      aFont = aRefFont->Duplicate();
    } else {
      aFont = std::make_unique<ImageFont>(mApp, theRes->mPath);
    }
  } else {
    theRes->mImage = mApp->GetImage(theRes->mImagePath, true);
    if (theRes->mImage == nullptr) {
      return Fail(std::format("Failed to load image: {}", theRes->mImagePath));
    }

    aFont = std::make_unique<ImageFont>(theRes->mImage.get(), theRes->mPath);
  }

  auto *anImageFont = dynamic_cast<ImageFont *>(aFont.get());
  if (anImageFont != nullptr) {
    if (anImageFont->mFontData == nullptr || !anImageFont->mFontData->mInitialized) {
      return Fail(std::format("Failed to load font: {}", theRes->mPath));
    }

    if (!theRes->mTags.empty()) {
      const std::string &aTags = theRes->mTags;
      const char *aDelims = ", \r\n\t";
      size_t aStart = aTags.find_first_not_of(aDelims);
      while (aStart != std::string::npos) {
        size_t const anEnd = aTags.find_first_of(aDelims, aStart);
        anImageFont->AddTag(aTags.substr(aStart, anEnd - aStart));
        aStart = (anEnd == std::string::npos) ? std::string::npos : aTags.find_first_not_of(aDelims, anEnd);
      }
      anImageFont->Prepare();
    }
  }

  theRes->mFont = std::move(aFont);

  SEXY_PERF_END("ResourceManager:DoLoadFont");

  ResourceLoadedHook(theRes);
  return true;
}

///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
Font *ResourceManager::LoadFont(const std::string &theName) {
  auto const anItr = mFontMap.find(theName);
  if (anItr == mFontMap.end()) {
    return nullptr;
  }

  FontRes *aRes = &anItr->second;
  if (aRes->mFont != nullptr) {
    return aRes->mFont.get();
  }

  if (aRes->mFromProgram) {
    return nullptr;
  }

  if (!DoLoadFont(aRes)) {
    return nullptr;
  }

  return aRes->mFont.get();
}

///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
void ResourceManager::DeleteFont(const std::string &theName) {
  ReplaceFont(theName, nullptr);
}

///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
bool ResourceManager::LoadNextResource() {
  if (HadError()) {
    return false;
  }

  if (mCurResGroupList == nullptr) {
    return false;
  }

  while (mCurResGroupListItr != mCurResGroupList->end()) {
    BaseRes *aRes = *mCurResGroupListItr++;
    if (aRes->mFromProgram) {
      continue;
    }

    switch (aRes->mType) {
    case ResType::RES_TYPE_IMAGE: {
      auto *anImageRes = static_cast<ImageRes *>(aRes);
      if (static_cast<Image *>(anImageRes->mImage) != nullptr) {
        continue;
      }

      return DoLoadImage(anImageRes);
    }

    case ResType::RES_TYPE_SOUND: {
      auto *aSoundRes = static_cast<SoundRes *>(aRes);
      if (aSoundRes->mSoundId != -1) {
        continue;
      }

      return DoLoadSound(aSoundRes);
    }

    case ResType::RES_TYPE_FONT: {
      auto *aFontRes = static_cast<FontRes *>(aRes);
      if (aFontRes->mFont != nullptr) {
        continue;
      }

      return DoLoadFont(aFontRes);
    }
    }
  }

  return false;
}

///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
void ResourceManager::ResourceLoadedHook(BaseRes *theRes) {
}

///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
void ResourceManager::StartLoadResources(const std::string &theGroup) {
  mError = "";
  mHasFailed = false;

  mCurResGroup = theGroup;
  mCurResGroupList = &mResGroupMap[theGroup];
  mCurResGroupListItr = mCurResGroupList->begin();
}

//////////////////////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////////////////////
void ResourceManager::DumpCurResGroup(std::string &theDestStr) {
  auto const aGroupItr = mResGroupMap.find(mCurResGroup);
  if (aGroupItr == mResGroupMap.end()) {
    theDestStr = std::format("Resource group {} not found\r\n", mCurResGroup);
    return;
  }
  const ResList *rl = &aGroupItr->second;
  auto it = rl->begin();
  theDestStr = std::format("About to dump {} elements from current res group name {}\r\n", rl->size(),
                           mCurResGroup);

  auto const aRlEnd = rl->end();
  while (it != aRlEnd) {
    BaseRes *br = *it++;
    std::string const aPrefix = std::format("{}: {}\r\n", br->mId, br->mPath);
    theDestStr += aPrefix;
    if (br->mFromProgram) {
      theDestStr += std::string("     res is from program\r\n");
    } else if (br->mType == ResType::RES_TYPE_IMAGE) {
      theDestStr += std::string("     res is an image\r\n");
    } else if (br->mType == ResType::RES_TYPE_SOUND) {
      theDestStr += std::string("     res is a sound\r\n");
    } else if (br->mType == ResType::RES_TYPE_FONT) {
      theDestStr += std::string("     res is a font\r\n");
    }

    if (it == mCurResGroupListItr) {
      theDestStr += std::string("iterator has reached mCurResGroupItr\r\n");
    }
  }

  theDestStr += std::string("Done dumping resources\r\n");
}

///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
bool ResourceManager::LoadResources(const std::string &theGroup) {
  mError = "";
  mHasFailed = false;
  StartLoadResources(theGroup);
  while (LoadNextResource()) {
  }

  if (!HadError()) {
    mLoadedGroups.insert(theGroup);
    return true;
  }
  return false;
}

///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
template <typename T>
int ResourceManager::GetNumResources(const std::string &theGroup, const ResMap<T> &theMap) {
  if (theGroup.empty()) {
    return theMap.size();
  }

  int aCount = 0;
  for (auto &anItr : theMap) {
    const BaseRes &aRes = anItr.second;
    if (aRes.mResGroup == theGroup && !aRes.mFromProgram) {
      ++aCount;
    }
  }

  return aCount;
}

///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
int ResourceManager::GetNumImages(const std::string &theGroup) {
  return GetNumResources(theGroup, mImageMap);
}

///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
int ResourceManager::GetNumSounds(const std::string &theGroup) {
  return GetNumResources(theGroup, mSoundMap);
}

///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
int ResourceManager::GetNumFonts(const std::string &theGroup) {
  return GetNumResources(theGroup, mFontMap);
}

///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
int ResourceManager::GetNumResources(const std::string &theGroup) {
  if (theGroup.empty()) {
    return static_cast<int>(mImageMap.size() + mSoundMap.size() + mFontMap.size());
  }

  auto const anItr = mResGroupMap.find(theGroup);
  if (anItr == mResGroupMap.end()) {
    return 0;
  }

  int aCount = 0;
  for (const BaseRes *aRes : anItr->second) {
    if (!aRes->mFromProgram) {
      ++aCount;
    }
  }
  return aCount;
}

///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
SharedImageRef ResourceManager::GetImage(const std::string &theId) {
  auto const anItr = mImageMap.find(theId);
  if (anItr != mImageMap.end()) {
    return anItr->second.mImage;
  }
  return {};
}

///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
int ResourceManager::GetSound(const std::string &theId) {
  auto const anItr = mSoundMap.find(theId);
  if (anItr != mSoundMap.end()) {
    return anItr->second.mSoundId;
  }
  return -1;
}

///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
Font *ResourceManager::GetFont(const std::string &theId) {
  auto const anItr = mFontMap.find(theId);
  if (anItr != mFontMap.end()) {
    return anItr->second.mFont.get();
  }
  return nullptr;
}

///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
Image *ResourceManager::GetImageThrow(const std::string &theId) {
  auto const anItr = mImageMap.find(theId);
  if (anItr != mImageMap.end()) {
    ImageRes const *aRes = &anItr->second;
    if (static_cast<Image *>(aRes->mImage) != nullptr) {
      return aRes->mImage.Get();
    }

    if (mAllowMissingProgramResources && aRes->mFromProgram) {
      return nullptr;
    }
  }

  Fail(std::format("Image resource not found: {}", theId));
  throw ResourceManagerException(GetErrorText());
}

///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
int ResourceManager::GetSoundThrow(const std::string &theId) {
  auto const anItr = mSoundMap.find(theId);
  if (anItr != mSoundMap.end()) {
    SoundRes const *aRes = &anItr->second;
    if (aRes->mSoundId != -1) {
      return aRes->mSoundId;
    }

    if (mAllowMissingProgramResources && aRes->mFromProgram) {
      return -1;
    }
  }

  Fail(std::format("Sound resource not found: {}", theId));
  throw ResourceManagerException(GetErrorText());
}

///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
Font *ResourceManager::GetFontThrow(const std::string &theId) {
  auto const anItr = mFontMap.find(theId);
  if (anItr != mFontMap.end()) {
    FontRes const *aRes = &anItr->second;
    if (aRes->mFont != nullptr) {
      return aRes->mFont.get();
    }

    if (mAllowMissingProgramResources && aRes->mFromProgram) {
      return nullptr;
    }
  }

  Fail(std::format("Font resource not found: {}", theId));
  throw ResourceManagerException(GetErrorText());
}

///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
void ResourceManager::SetAllowMissingProgramImages(bool theAllow) {
  mAllowMissingProgramResources = theAllow;
}

///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
bool ResourceManager::ReplaceImage(const std::string &theId, Image *theImage) {
  auto const anItr = mImageMap.find(theId);
  if (anItr != mImageMap.end()) {
    anItr->second.DeleteResource();
    anItr->second.mImage = std::unique_ptr<Image>(theImage);
    return true;
  }
  return false;
}

///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
bool ResourceManager::ReplaceSound(const std::string &theId, int theSound) {
  auto const anItr = mSoundMap.find(theId);
  if (anItr != mSoundMap.end()) {
    anItr->second.DeleteResource();
    anItr->second.mSoundId = theSound;
    return true;
  }
  return false;
}

///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
bool ResourceManager::ReplaceFont(const std::string &theId, std::unique_ptr<Font> theFont) {
  auto const anItr = mFontMap.find(theId);
  if (anItr != mFontMap.end()) {
    anItr->second.DeleteResource();
    anItr->second.mFont = std::move(theFont);
    return true;
  }
  return false;
}

///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
const XMLParamMap &ResourceManager::GetImageAttributes(const std::string &theId) {
  static XMLParamMap const A_STR_MAP;

  auto const anItr = mImageMap.find(theId);
  if (anItr != mImageMap.end()) {
    return anItr->second.mXMLAttributes;
  }
  return A_STR_MAP;
}
