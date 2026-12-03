#pragma once

#include <cstdint>
#include <memory>
#include <string>
#include <unordered_map>

#include <freetype/freetype.h>

#include "Color.hpp"
#include "Font.hpp"
#include "Rect.hpp"
#include "RenderingTypes.hpp"

namespace Sexy {

class SexyAppBase;

struct GlyphAtlasEntry {
  int mX = 0;
  int mY = 0;
  int mWidth = 0;
  int mHeight = 0;
  int mBearingX = 0;
  int mBearingY = 0;
  int mAdvance = 0;
};
using GlpyhAtlasEntry = GlyphAtlasEntry;

struct GlyphAtlas {
  int mPadding = 1;
  int mWidth = 512;
  int mHeight = 256;
  TextureHandle mAtlas = NO_TEXTURE;
  std::unordered_map<uint32_t, GlyphAtlasEntry> mGlyphs;
};

class TrueTypeData {
public:
  GlyphAtlas mAtlas;
  SexyAppBase *mApp;
  FT_Face mFace;
  int mSize;
  bool mBold;
  bool mIsDirty = false;

  TrueTypeData(SexyAppBase *theApp, FT_Face theFace, int theSize, bool theBold)
      : mApp(theApp), mFace(theFace), mSize(theSize), mBold(theBold) {
    Init();
  }

  ~TrueTypeData();
  TrueTypeData(const TrueTypeData &) = delete;
  TrueTypeData &operator=(const TrueTypeData &) = delete;

  void Init();
};

class SysFont : public Font {
public:
  std::shared_ptr<TrueTypeData> mFontData;
  SexyAppBase *mApp = nullptr;
  std::string mFontName;
  bool mDrawShadow = false;
  bool mBold = false;
  bool mItalic = false;
  bool mUnderlined = false;

  void Init(SexyAppBase *theApp,
            const std::string &theFace,
            int thePointSize,
            bool theBold,
            bool theItalics,
            bool theUnderline,
            bool theUseDevCaps);

  SysFont(
      const std::string &theFace, int thePointSize, bool theBold = false, bool theItalics = false, bool theUnderline = false);
  SysFont(SexyAppBase *theApp,
          const std::string &theFace,
          int thePointSize,
          bool theBold = false,
          bool theItalics = false,
          bool theUnderline = false);
  int StringWidth(const std::string &theString) override;
  void DrawString(
      Graphics *g, int theX, int theY, const std::string &theString, const Color &theColor, const Rect &theClipRect) override;

  std::unique_ptr<Font> Duplicate() override;
};

} // namespace Sexy
