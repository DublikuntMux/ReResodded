#include "SysFont.hpp"

#include <algorithm>
#include <cctype>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <filesystem>
#include <memory>
#include <string>
#include <system_error>
#include <vector>

#include "Color.hpp"
#include "Graphics.hpp"
#include "Image.hpp"
#include "Platform.hpp"
#include "Rect.hpp"
#include "Renderer.hpp"
#include "RenderingTypes.hpp"
#include "SexyAppBase.hpp"
#include "WidgetManager.hpp"
#include FT_OUTLINE_H
#include FT_SYNTHESIS_H

using namespace Sexy;

namespace {

// FreeType's signed fixed-point metrics use floor rounding when converted to pixels.
int FloorPixels(FT_Pos theValue, FT_Pos theScale = 64) {
  return static_cast<int>(theValue / theScale - (theValue % theScale < 0 ? 1 : 0));
}

} // namespace

namespace {

std::string ResolveFontFile(const std::string &theFace) {
  namespace fs = std::filesystem;
  std::error_code ec;

  if (fs::is_regular_file(theFace, ec)) {
    return theFace;
  }

  std::string aBasePath = "fonts/" + theFace;
  if (fs::is_regular_file(aBasePath, ec)) {
    return aBasePath;
  }

  std::string aTtfExt = aBasePath + ".ttf";
  if (fs::is_regular_file(aTtfExt, ec)) {
    return aTtfExt;
  }

  std::string aLower = theFace;
  std::ranges::transform(aLower, aLower.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
  std::string aLowerPath = "fonts/" + aLower + ".ttf";
  if (fs::is_regular_file(aLowerPath, ec)) {
    return aLowerPath;
  }

  if (fs::is_directory("fonts", ec)) {
    for (const auto &anEntry : fs::directory_iterator("fonts", ec)) {
      if (!anEntry.is_regular_file(ec)) {
        continue;
      }
      std::string aStem = anEntry.path().stem().string();
      if (aStem.empty()) {
        continue;
      }
      std::ranges::transform(aStem, aStem.begin(),
                             [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
      if (aStem == aLower) {
        return anEntry.path().string();
      }
    }
  }

  std::string aFallback = "fonts/arial.ttf";
  if (fs::is_regular_file(aFallback, ec)) {
    return aFallback;
  }

  return "";
}

} // namespace

SysFont::SysFont(const std::string &theFace, int thePointSize, bool theBold, bool theItalics, bool theUnderline) {
  Init(gSexyAppBase, theFace, thePointSize, theBold, theItalics, theUnderline, false);
}

SysFont::SysFont(SexyAppBase *theApp,
                 const std::string &theFace,
                 int thePointSize,
                 bool theBold,
                 bool theItalics,
                 bool theUnderline) {
  Init(theApp, theFace, thePointSize, theBold, theItalics, theUnderline, true);
}

void SysFont::Init(SexyAppBase *theApp,
                   const std::string &theFace,
                   int thePointSize,
                   bool theBold,
                   bool theItalics,
                   bool theUnderline,
                   bool /*theUseDevCaps*/) {
  mApp = theApp;
  mBold = theBold;
  mItalic = theItalics;
  mUnderlined = theUnderline;
  mDrawShadow = false;
  mFontName = theFace;

  if (!mApp || !mApp->mFreeTypeLib) {
    mFontData = nullptr;
    mAscent = 0;
    mHeight = 0;
    return;
  }

  std::string aResolvedPath = ResolveFontFile(theFace);
  if (aResolvedPath.empty()) {
    aResolvedPath = "fonts/arial.ttf";
  }

  FT_Face aFontFace = nullptr;
  FT_Error anError = FT_New_Face(mApp->mFreeTypeLib, aResolvedPath.c_str(), 0, &aFontFace);
  if ((anError != 0) || !aFontFace) {
    std::string const aSysFontPath = Sexy::Platform::FindSystemFont(theFace);
    if (!aSysFontPath.empty()) {
      anError = FT_New_Face(mApp->mFreeTypeLib, aSysFontPath.c_str(), 0, &aFontFace);
    }

    if ((anError != 0) || !aFontFace) {
      mFontData = nullptr;
      mAscent = 0;
      mHeight = 0;
      return;
    }
  }

  FT_Select_Charmap(aFontFace, FT_ENCODING_UNICODE);
  if (mItalic) {
    FT_Matrix aMatrix = {1u << 16u, static_cast<FT_Fixed>(0.3 * (1u << 16u)), 0, 1u << 16u};
    FT_Set_Transform(aFontFace, &aMatrix, nullptr);
  }

  mFontData = std::make_shared<TrueTypeData>(mApp, aFontFace, thePointSize, mBold);

  if (aFontFace->size) {
    mAscent = FloorPixels(aFontFace->size->metrics.ascender);
    mHeight = FloorPixels(aFontFace->size->metrics.ascender - aFontFace->size->metrics.descender);
  } else {
    mAscent = 0;
    mHeight = 0;
  }
}

int SysFont::StringWidth(const std::string &theString) {
  if (!mFontData) {
    return 0;
  }
  int aWidth = 0;
  const auto &aGlyphs = mFontData->mAtlas.mGlyphs;
  auto it = theString.begin();
  auto const end = theString.end();
  while (it != end) {
    uint32_t const c = utf8::next(it, end);
    auto const aFound = aGlyphs.find(c);
    if (aFound != aGlyphs.end()) {
      aWidth += aFound->second.mAdvance;
    }
  }
  return aWidth;
}

void SysFont::DrawString(
    Graphics *g, int theX, int theY, const std::string &theString, const Color &theColor, const Rect &theClipRect) {
  if (mFontData == nullptr || !mFontData->mFace) {
    return;
  }

  int const aStartX = theX + static_cast<int>(g->mTransX);
  int aPosX = aStartX;
  int const aPosY = theY + static_cast<int>(g->mTransY);
  int const aUnderlineY = aPosY - FloorPixels(mFontData->mFace->underline_position * mFontData->mFace->size->metrics.y_scale, 65536 * 64);

  const auto &aGlyphs = mFontData->mAtlas.mGlyphs;
  const int aAtlasW = mFontData->mAtlas.mWidth;
  const int aAtlasH = mFontData->mAtlas.mHeight;
  TextureHandle const aAtlasTex = mFontData->mAtlas.mAtlas;
  const Color aShadowColor(0, 0, 0, theColor.mAlpha);

  auto it = theString.begin();
  auto const end = theString.end();
  while (it != end) {
    uint32_t const c = utf8::next(it, end);
    auto const aFound = aGlyphs.find(c);
    if (aFound == aGlyphs.end()) {
      continue;
    }

    const GlyphAtlasEntry &aGlyph = aFound->second;
    if (aGlyph.mWidth > 0 && aGlyph.mHeight > 0) {
      int const aDrawX = aPosX + aGlyph.mBearingX;
      int const aDrawY = aPosY - aGlyph.mBearingY;

      if (mDrawShadow) {
        g->mDestImage->BltRawTexture(
            aAtlasTex,
            aAtlasW,
            aAtlasH,
            Rect(aDrawX + 1, aDrawY + 1, aGlyph.mWidth, aGlyph.mHeight),
            Rect(aGlyph.mX, aGlyph.mY, aGlyph.mWidth, aGlyph.mHeight),
            theClipRect,
            aShadowColor,
            0);
      }

      g->mDestImage->BltRawTexture(
          aAtlasTex,
          aAtlasW,
          aAtlasH,
          Rect(aDrawX, aDrawY, aGlyph.mWidth, aGlyph.mHeight),
          Rect(aGlyph.mX, aGlyph.mY, aGlyph.mWidth, aGlyph.mHeight),
          theClipRect,
          theColor,
          0);
    }

    aPosX += aGlyph.mAdvance;
  }

  if (mUnderlined) {
    g->mDestImage->DrawLine(aStartX, aUnderlineY, aPosX, aUnderlineY, theColor, 0);
  }
}

std::unique_ptr<Font> SysFont::Duplicate() {
  return std::make_unique<SysFont>(*this);
}

void TrueTypeData::Init() {
  if (mFace == nullptr) {
    return;
  }

  FT_Set_Pixel_Sizes(mFace, 0, mSize);
  if (mAtlas.mAtlas != NO_TEXTURE) {
    Renderer::DeleteTexture(mAtlas.mAtlas);
    mAtlas.mAtlas = NO_TEXTURE;
  }
  mAtlas.mGlyphs.clear();

  const int aAtlasWidth = (mSize > 32) ? 1024 : 512;
  int aAtlasHeight = 256;
  mAtlas.mWidth = aAtlasWidth;

  int aLastX = mAtlas.mPadding;
  int aLastY = mAtlas.mPadding;
  int aRowHeight = 0;

  std::vector<uint32_t> anAtlasPixels(static_cast<size_t>(aAtlasWidth) * aAtlasHeight, 0);

  std::vector<uint32_t> aWantedChar;
  aWantedChar.reserve(('~' - ' ' + 1) + (0x024F - 0x00A0));
  for (uint32_t c = ' '; c <= '~'; c++) {
    aWantedChar.push_back(c);
  }
  for (uint32_t c = 0x00A0; c < 0x024F; c++) {
    aWantedChar.push_back(c);
  }

  mAtlas.mGlyphs.reserve(aWantedChar.size());

  for (uint32_t aSetupChar : aWantedChar) {
    if (FT_Load_Char(mFace, aSetupChar, FT_LOAD_RENDER) != 0) {
      continue;
    }

    if (mBold) {
      FT_GlyphSlot_Embolden(mFace->glyph);
    }

    const FT_Bitmap &aBitmap = mFace->glyph->bitmap;
    const int aW = static_cast<int>(aBitmap.width);
    const int aH = static_cast<int>(aBitmap.rows);

    if (aLastX + aW + mAtlas.mPadding > aAtlasWidth) {
      aLastX = mAtlas.mPadding;
      aLastY += aRowHeight + mAtlas.mPadding;
      aRowHeight = 0;
    }

    if (aLastY + aH + mAtlas.mPadding > aAtlasHeight) {
      while (aLastY + aH + mAtlas.mPadding > aAtlasHeight) {
        aAtlasHeight *= 2;
      }
      anAtlasPixels.resize(static_cast<size_t>(aAtlasWidth) * aAtlasHeight, 0);
    }

    GlyphAtlasEntry aGlyph;
    aGlyph.mX = aLastX;
    aGlyph.mY = aLastY;
    aGlyph.mWidth = aW;
    aGlyph.mHeight = aH;
    aGlyph.mBearingX = mFace->glyph->bitmap_left;
    aGlyph.mBearingY = mFace->glyph->bitmap_top;
    aGlyph.mAdvance = FloorPixels(mFace->glyph->advance.x);

    aRowHeight = std::max(aRowHeight, aH);
    aLastX += aW + mAtlas.mPadding;

    if (aBitmap.buffer != nullptr && aW > 0 && aH > 0) {
      const int aCopyW = std::min(aW, std::max(0, aAtlasWidth - aGlyph.mX));
      const int aCopyH = std::min(aH, std::max(0, aAtlasHeight - aGlyph.mY));
      for (int y = 0; y < aCopyH; ++y) {
        uint32_t *aDest = anAtlasPixels.data() + static_cast<size_t>(aGlyph.mY + y) * aAtlasWidth + aGlyph.mX;
        const int aSrcY = (aBitmap.pitch >= 0) ? y : (aH - 1 - y);
        const unsigned char *aSrcRow = aBitmap.buffer + aSrcY * std::abs(aBitmap.pitch);
        for (int x = 0; x < aCopyW; ++x) {
          aDest[x] = (static_cast<uint32_t>(aSrcRow[x]) << 24u) | 0x00FFFFFFu;
        }
      }
    }

    mAtlas.mGlyphs.emplace(aSetupChar, aGlyph);
  }

  // Trim height to tight power-of-2 fitting actual used rows
  const int aUsedHeight = aLastY + aRowHeight + mAtlas.mPadding;
  int aFinalHeight = 64;
  while (aFinalHeight < aUsedHeight) {
    aFinalHeight *= 2;
  }
  mAtlas.mHeight = aFinalHeight;
  anAtlasPixels.resize(static_cast<size_t>(aAtlasWidth) * aFinalHeight, 0);

  mAtlas.mAtlas = Renderer::CreateTexture(
      anAtlasPixels.data(), mAtlas.mWidth, mAtlas.mHeight, RawPixelFormat::RAW_FORMAT_RGBA, 1);
}

TrueTypeData::~TrueTypeData() {
  if (mAtlas.mAtlas != NO_TEXTURE && mApp && mApp->mRenderer) {
    Renderer::DeleteTexture(mAtlas.mAtlas);
  }
  if (mFace != nullptr) {
    FT_Done_Face(mFace);
  }
}
