#pragma once

#include <cstdint>
#include <list>
#include <map>
#include <memory>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

#include "Color.hpp"
#include "Common.hpp"
#include "Font.hpp"
#include "Point.hpp"
#include "Rect.hpp"
#include "SharedImage.hpp"

namespace Sexy {

class SexyAppBase;
class Image;

template <typename T>
using GlyphMap = std::unordered_map<uint32_t, T>;

class CharData {
public:
  Rect mImageRect;
  Point mOffset;
  GlyphMap<int> mKerningOffsets;
  int mWidth = 0;
  int mOrder = 0;
};

class FontData;

class FontLayer {
public:
  FontData *mFontData;
  std::vector<std::string> mRequiredTags;
  std::vector<std::string> mExcludedTags;
  GlyphMap<CharData> mCharData;
  Color mColorMult = Sexy::Color::WHITE;
  Color mColorAdd{0, 0, 0, 0};
  SharedImageRef mImage;
  int mDrawMode = -1;
  Point mOffset;
  int mSpacing = 0;
  int mMinPointSize = -1;
  int mMaxPointSize = -1;
  int mPointSize = 0;
  int mAscent = 0;
  int mAscentPadding = 0;     // How much space is above the avg uppercase char
  int mHeight = 0;            //
  int mDefaultHeight = 0;     // Max height of font character image rects
  int mLineSpacingOffset = 0; // This plus height should get added between lines
  int mBaseOrder = 0;

  explicit FontLayer(FontData *theFontData);
  CharData *GetCharData(SexyChar theValue);
};

using FontLayerList = std::list<FontLayer>;
using FontLayerMap = std::map<std::string, FontLayer *>;
using RectList = std::list<Rect>;

class DataElement {
public:
  bool mIsList = false;

  virtual ~DataElement() = default;

  virtual std::unique_ptr<DataElement> Duplicate() = 0;
};

class SingleDataElement : public DataElement {
public:
  std::string mString;

  SingleDataElement() = default;
  explicit SingleDataElement(std::string theString);

  std::unique_ptr<DataElement> Duplicate() override;
};

using ElementVector = std::vector<std::unique_ptr<DataElement>>;

class ListDataElement : public DataElement {
public:
  ElementVector mElementVector;

  ListDataElement();
  ListDataElement(const ListDataElement &theListDataElement);
  ListDataElement(ListDataElement &&) noexcept = default;
  ListDataElement &operator=(ListDataElement &&) noexcept = default;
  ~ListDataElement() override = default;

  ListDataElement &operator=(const ListDataElement &theListDataElement);

  std::unique_ptr<DataElement> Duplicate() override;
};

using DataElementMap = std::map<std::string, std::unique_ptr<DataElement>>;

// A font description file, and what it defines.
class FontData {
public:
  static constexpr unsigned int CMDSEP_SEMICOLON = 1;
  static constexpr unsigned int CMDSEP_NO_INDENT = 2;

  unsigned int mCmdSep = CMDSEP_SEMICOLON;

  std::string mError;
  int mCurrentLineNum = 0;
  std::string mCurrentLine;
  DataElementMap mDefineMap;

  bool mInitialized = false;
  SexyAppBase *mApp = nullptr;

  int mDefaultPointSize = 0;
  GlyphMap<uint32_t> mCharMap;
  FontLayerList mFontLayerList;
  FontLayerMap mFontLayerMap;

  std::string mSourceFile;
  std::string mFontErrorHeader;

  bool Error(const std::string &theError);
  DataElement *Dereference(const std::string &theString);
  static bool IsImmediate(const std::string &theString);
  static std::string Unquote(const std::string &theQuotedString);
  bool GetValues(ListDataElement *theSource, ListDataElement *theValues);
  std::string DataElementToString(DataElement *theDataElement);
  bool DataToString(DataElement *theSource, std::string *theString);
  bool DataToInt(DataElement *theSource, int *theInt);
  bool DataToStringVector(DataElement *theSource, std::vector<std::string> *theStringVector);
  bool DataToList(DataElement *theSource, ListDataElement *theValues);
  bool DataToIntVector(DataElement *theSource, std::vector<int> *theIntVector);
  bool DataToDoubleVector(DataElement *theSource, std::vector<double> *theDoubleVector);
  bool ParseToList(std::string::const_iterator &it, const std::string::const_iterator &theEnd, ListDataElement *theList,
                   bool theExpectListEnd);
  bool ParseDescriptorLine(const std::string &theDescriptorLine);
  bool LoadDescriptor(const std::string &theFileName);

  bool GetColorFromDataElement(DataElement *theElement, Color &theColor);
  bool DataToLayer(DataElement *theSource, FontLayer **theFontLayer);
  bool HandleCommand(const ListDataElement &theParams);

  bool Load(SexyAppBase *theSexyApp, const std::string &theFontDescFileName);
  bool LoadLegacy(Image *theFontImage, const std::string &theFontDescFileName);
};

class ActiveFontLayer {
public:
  FontLayer *mBaseFontLayer = nullptr;
  Image *mImage = nullptr;
  GlyphMap<Rect> mCharImageRects;
};

using ActiveFontLayerList = std::list<ActiveFontLayer>;

class ImageFont : public Font {
  explicit ImageFont(std::shared_ptr<FontData> theFontData);

public:
  std::shared_ptr<FontData> mFontData;
  int mPointSize;
  std::vector<std::string> mTagVector;

  bool mActiveListValid = false;
  ActiveFontLayerList mActiveLayerList;

  virtual void GenerateActiveFontLayers();
  virtual void DrawStringEx(Graphics *g,
                            int theX,
                            int theY,
                            const std::string &theString,
                            const Color &theColor,
                            const Rect *theClipRect,
                            RectList *theDrawnAreas,
                            int *theWidth);
  SexyChar GetMappedChar(uint32_t theValue);

  ImageFont(SexyAppBase *theSexyApp, const std::string &theFontDescFileName);
  explicit ImageFont(Image *theFontImage); // for constructing your own image font without a file descriptor
  ImageFont(const ImageFont &theImageFont);
  ImageFont &operator=(const ImageFont &) = default;
  ImageFont(ImageFont &&) noexcept = default;
  ImageFont &operator=(ImageFont &&) noexcept = default;
  ~ImageFont() override = default;

  // Deprecated
  ImageFont(Image *theFontImage, const std::string &theFontDescFileName);

  int CharWidth(uint32_t theChar) override;
  int CharWidthKern(uint32_t theChar, uint32_t thePrevChar) override;
  int StringWidth(const std::string &theString) override;
  bool NeedsUnicodeLayout(std::string_view theText) override;
  UnicodeTextOptions GetUnicodeOptions() const override;
  void DrawString(
      Graphics *g, int theX, int theY, const std::string &theString, const Color &theColor, const Rect &theClipRect) override;

  std::unique_ptr<Font> Duplicate() override;

  virtual int GetPointSize();
  virtual int GetDefaultPointSize();
  virtual bool AddTag(const std::string &theTagName);
  virtual bool RemoveTag(const std::string &theTagName);
  virtual bool HasTag(const std::string &theTagName);
  virtual std::string GetDefine(const std::string &theName);

  virtual void Prepare();
};

} // namespace Sexy
