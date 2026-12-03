#pragma once

#include <atomic>
#include <cstdint>
#include <exception>
#include <list>
#include <map>
#include <memory>
#include <set>
#include <string>
#include <unordered_map>
#include <utility>

#include "Common.hpp"
#include "Font.hpp"
#include "Image.hpp"
#include "SexyAppBase.hpp"
#include "SharedImage.hpp"

namespace Sexy {

class XMLParser;
class XMLElement;
class Image;
class SoundInstance;
class SexyAppBase;
class Font;

using StringToStringMap = std::map<std::string, std::string>;
using XMLParamMap = std::map<std::string, std::string>;

///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
class ResourceManager {
protected:
  enum class ResType : int {
    RES_TYPE_IMAGE,
    RES_TYPE_SOUND,
    RES_TYPE_FONT,
  };

  struct BaseRes {
    ResType mType{};
    std::string mId;
    std::string mResGroup;
    std::string mPath;
    XMLParamMap mXMLAttributes;
    bool mFromProgram = false;

    virtual ~BaseRes() = default;
    virtual void DeleteResource() {
    }
  };

  struct ImageRes : public BaseRes {
    SharedImageRef mImage;
    std::string mAlphaImage;
    std::string mAlphaGridImage;
    std::string mVariant;
    bool mAutoFindAlpha = false;
    bool mA4R4G4B4 = false;
    int mRows = 0;
    int mCols = 0;
    uint32_t mAlphaColor = 0;
    AnimInfo mAnimInfo;

    ImageRes() {
      mType = ResType::RES_TYPE_IMAGE;
    }
    void DeleteResource() override;
  };

  struct SoundRes : public BaseRes {
    int mSoundId = -1;
    double mVolume = -1.0;
    int mPanning = 0;

    SoundRes() {
      mType = ResType::RES_TYPE_SOUND;
    }
    void DeleteResource() override;
  };

  struct FontRes : public BaseRes {
    std::unique_ptr<Font> mFont;
    std::unique_ptr<Image> mImage;
    std::string mImagePath;
    std::string mTags;

    // For SysFonts
    bool mSysFont = false;
    bool mBold = false;
    bool mItalic = false;
    bool mUnderline = false;
    bool mShadow = false;
    int mSize = 0;

    FontRes() {
      mType = ResType::RES_TYPE_FONT;
    }
    void DeleteResource() override;
  };

  // Entries keep their address, so groups can refer to them.
  template <typename T>
  using ResMap = std::unordered_map<std::string, T>;
  using ResList = std::list<BaseRes *>;
  using ResGroupMap = std::map<std::string, ResList, StringLessNoCase>;

  std::set<std::string, StringLessNoCase> mLoadedGroups;

  ResMap<ImageRes> mImageMap;
  ResMap<SoundRes> mSoundMap;
  ResMap<FontRes> mFontMap;

  std::unique_ptr<XMLParser> mXMLParser;
  std::string mError;
  bool mHasFailed = false;
  SexyAppBase *mApp;
  std::string mCurResGroup;
  std::string mDefaultPath;
  std::string mDefaultIdPrefix;
  bool mAllowMissingProgramResources = false;
  bool mAllowAlreadyDefinedResources = false; // for reparsing file while running

  ResGroupMap mResGroupMap;
  ResList *mCurResGroupList = nullptr;
  ResList::iterator mCurResGroupListItr;

  bool Fail(const std::string &theErrorText);

  bool ParseCommonAttributes(XMLElement &theElement, BaseRes &theRes);
  // Adds a resource to the map, or updates the one being redefined. Returns null on failure.
  template <typename T>
  T *ParseCommonResource(XMLElement &theElement, ResMap<T> &theMap);
  virtual bool ParseSoundResource(XMLElement &theElement);
  virtual bool ParseImageResource(XMLElement &theElement);
  virtual bool ParseFontResource(XMLElement &theElement);
  virtual bool ParseSetDefaults(XMLElement &theElement);
  virtual bool ParseResources();

  bool DoParseResources();
  template <typename T>
  void DeleteResources(ResMap<T> &theMap, const std::string &theGroup);

  bool LoadAlphaGridImage(ImageRes *theRes, Image *theImage);
  bool LoadAlphaImage(ImageRes *theRes, Image *theImage);
  virtual bool DoLoadImage(ImageRes *theRes);
  virtual bool DoLoadFont(FontRes *theRes);
  virtual bool DoLoadSound(SoundRes *theRes);
  void SoundLoaded(SoundRes &theRes, int theSoundId);

  template <typename T>
  int GetNumResources(const std::string &theGroup, const ResMap<T> &theMap);

public:
  explicit ResourceManager(SexyAppBase *theApp);
  virtual ~ResourceManager();

  bool ParseResourcesFile(const std::string &theFilename);
  // Add additional resources/overwrite resources
  bool AddResourcesFile(const std::string &theFilename);
  bool ReparseResourcesFile(const std::string &theFilename);

  std::string GetErrorText();
  bool HadError() const;
  bool IsGroupLoaded(const std::string &theGroup);

  int GetNumImages(const std::string &theGroup);
  int GetNumSounds(const std::string &theGroup);
  int GetNumFonts(const std::string &theGroup);
  int GetNumResources(const std::string &theGroup);

  virtual bool LoadNextResource();
  virtual void ResourceLoadedHook(BaseRes *theRes);

  virtual void StartLoadResources(const std::string &theGroup);
  virtual bool LoadResources(const std::string &theGroup);
  // Loads the sounds of a group on several threads and counts those that are done.
  bool LoadSounds(const std::string &theGroup, std::atomic<int> &theNumLoaded);

  // Takes ownership of the image. The raw pointer is what the generated Resources.cpp passes.
  bool ReplaceImage(const std::string &theId, Image *theImage);
  bool ReplaceSound(const std::string &theId, int theSound);
  bool ReplaceFont(const std::string &theId, std::unique_ptr<Font> theFont);

  void DeleteImage(const std::string &theName);
  SharedImageRef LoadImage(const std::string &theName);

  void DeleteFont(const std::string &theName);
  Font *LoadFont(const std::string &theName);

  SharedImageRef GetImage(const std::string &theId);
  int GetSound(const std::string &theId);
  Font *GetFont(const std::string &theId);

  // Returns all the XML attributes associated with the image
  const XMLParamMap &GetImageAttributes(const std::string &theId);

  // These throw a ResourceManagerException if the resource is not found
  virtual Image *GetImageThrow(const std::string &theId);
  virtual int GetSoundThrow(const std::string &theId);
  virtual Font *GetFontThrow(const std::string &theId);

  void SetAllowMissingProgramImages(bool theAllow);

  virtual void DeleteResources(const std::string &theGroup);

  const ResList *GetCurResGroupList() {
    return mCurResGroupList;
  }
  std::string GetCurResGroup() {
    return mCurResGroup;
  }
  void DumpCurResGroup(std::string &theDestStr);
};

///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
struct ResourceManagerException : public std::exception {
  std::string mWhat;
  explicit ResourceManagerException(std::string theWhat) : mWhat(std::move(theWhat)) {
  }
};

} // namespace Sexy
