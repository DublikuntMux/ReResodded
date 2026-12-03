#include "FontBuilder.hpp"

#include <algorithm>
#include <array>
#include <cctype>
#include <charconv>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <format>
#include <fstream>
#include <ios>
#include <limits>
#include <print>
#include <set>
#include <stdexcept>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>
#include <vector>

#include <ft2build.h>

#include FT_FREETYPE_H
#include FT_GLYPH_H
#include FT_STROKER_H
#include FT_SYNTHESIS_H
#include <stb_image_write.h>

#include "Files.hpp"

namespace Tools {

namespace {

std::string ToLowerAscii(std::string_view theText) {
  std::string aOut;
  aOut.reserve(theText.size());
  for (unsigned char const c : theText) {
    aOut.push_back(static_cast<char>(std::tolower(c)));
  }
  return aOut;
}

bool EndsWithNoCase(std::string_view theText, std::string_view theSuffix) {
  if (theText.size() < theSuffix.size()) {
    return false;
  }
  const size_t aOffset = theText.size() - theSuffix.size();
  for (size_t i = 0; i < theSuffix.size(); ++i) {
    if (std::tolower(static_cast<unsigned char>(theText[aOffset + i])) !=
        std::tolower(static_cast<unsigned char>(theSuffix[i]))) {
      return false;
    }
  }
  return true;
}

bool IsFilteredCodepoint(uint32_t theCodepoint) {
  return theCodepoint <= 0x20 || (theCodepoint >= 0x7F && theCodepoint <= 0x9F) || theCodepoint == 0xAD ||
         theCodepoint > 0x10FFFF;
}

void AppendRange(std::set<uint32_t> &theSet, uint32_t theStart, uint32_t theEnd) {
  if (theStart > theEnd) {
    return;
  }
  const uint32_t aClampedEnd = std::min<uint32_t>(theEnd, 0x10FFFF);
  for (uint32_t cp = theStart; cp <= aClampedEnd; ++cp) {
    if (!IsFilteredCodepoint(cp)) {
      theSet.insert(cp);
    }
  }
}

void DecodeUtf8Codepoints(std::string_view theUtf8, std::set<uint32_t> &theOut) {
  const auto aByteAt = [theUtf8](size_t theIndex) { return static_cast<unsigned int>(static_cast<unsigned char>(theUtf8[theIndex])); };
  const size_t n = theUtf8.size();
  size_t i = 0;
  while (i < n) {
    uint32_t cp = 0;
    const auto b0 = aByteAt(i);
    if (b0 < 0x80u) {
      cp = b0;
      i += 1;
    } else if ((b0 & 0xE0u) == 0xC0u && i + 1 < n && (aByteAt(i + 1) & 0xC0u) == 0x80u) {
      cp = ((b0 & 0x1Fu) << 6u) | (aByteAt(i + 1) & 0x3Fu);
      if (cp < 0x80u) {
        cp = 0xFFFDu;
      }
      i += 2;
    } else if ((b0 & 0xF0u) == 0xE0u && i + 2 < n && (aByteAt(i + 1) & 0xC0u) == 0x80u && (aByteAt(i + 2) & 0xC0u) == 0x80u) {
      cp = ((b0 & 0x0Fu) << 12u) | ((aByteAt(i + 1) & 0x3Fu) << 6u) | (aByteAt(i + 2) & 0x3Fu);
      if (cp < 0x800u || (cp >= 0xD800u && cp <= 0xDFFFu)) {
        cp = 0xFFFDu;
      }
      i += 3;
    } else if ((b0 & 0xF8u) == 0xF0u && i + 3 < n && (aByteAt(i + 1) & 0xC0u) == 0x80u && (aByteAt(i + 2) & 0xC0u) == 0x80u &&
               (aByteAt(i + 3) & 0xC0u) == 0x80u) {
      cp = ((b0 & 0x07u) << 18u) | ((aByteAt(i + 1) & 0x3Fu) << 12u) | ((aByteAt(i + 2) & 0x3Fu) << 6u) | (aByteAt(i + 3) & 0x3Fu);
      if (cp < 0x10000u || cp > 0x10FFFFu) {
        cp = 0xFFFDu;
      }
      i += 4;
    } else {
      i += 1;
      continue;
    }

    if (cp == 0xFEFFu) { // skip BOM if read from a file
      continue;
    }
    if (!IsFilteredCodepoint(cp)) {
      theOut.insert(cp);
    }
  }
}

std::string EncodeUtf8(uint32_t theCodepoint) {
  std::string aOut;
  if (theCodepoint < 0x80u) {
    aOut.push_back(static_cast<char>(theCodepoint));
  } else if (theCodepoint < 0x800u) {
    aOut.push_back(static_cast<char>(0xC0u | (theCodepoint >> 6u)));
    aOut.push_back(static_cast<char>(0x80u | (theCodepoint & 0x3Fu)));
  } else if (theCodepoint < 0x10000u) {
    aOut.push_back(static_cast<char>(0xE0u | (theCodepoint >> 12u)));
    aOut.push_back(static_cast<char>(0x80u | ((theCodepoint >> 6u) & 0x3Fu)));
    aOut.push_back(static_cast<char>(0x80u | (theCodepoint & 0x3Fu)));
  } else {
    aOut.push_back(static_cast<char>(0xF0u | (theCodepoint >> 18u)));
    aOut.push_back(static_cast<char>(0x80u | ((theCodepoint >> 12u) & 0x3Fu)));
    aOut.push_back(static_cast<char>(0x80u | ((theCodepoint >> 6u) & 0x3Fu)));
    aOut.push_back(static_cast<char>(0x80u | (theCodepoint & 0x3Fu)));
  }
  return aOut;
}

// Formats a single codepoint for CharList matching PopCap FontData::Unquote rules.
std::string FormatCharLiteral(uint32_t theCodepoint) {
  if (theCodepoint == '\'') {
    return "\"'\"";
  }
  if (theCodepoint == '\\') {
    return "'\\\\'";
  }
  return std::format("'{}'", EncodeUtf8(theCodepoint));
}

// Formats a 2-character ASCII kerning pair matching PopCap FontData::Unquote rules.
std::string FormatPairLiteral(uint32_t theFirst, uint32_t theSecond) {
  const char c1 = static_cast<char>(theFirst);
  const char c2 = static_cast<char>(theSecond);

  auto const aEscapeBackslashes = [](char c) -> std::string {
    return c == '\\' ? "\\\\" : std::string(1, c);
  };

  if (c1 != '"' && c2 != '"') {
    return std::format("\"{}{}\"", aEscapeBackslashes(c1), aEscapeBackslashes(c2));
  }
  if (c1 != '\'' && c2 != '\'') {
    return std::format("'{}{}'", aEscapeBackslashes(c1), aEscapeBackslashes(c2));
  }

  // Pair contains both ' and " — wrap in "..." and escape '"' as '\"'.
  std::string aOut = "\"";
  for (char const c : {c1, c2}) {
    if (c == '\\') {
      aOut += "\\\\";
    } else if (c == '"') {
      aOut += "\\\"";
    } else {
      aOut.push_back(c);
    }
  }
  aOut.push_back('"');
  return aOut;
}

std::string QuoteImageName(std::string_view theName) {
  const bool aHasSingle = theName.contains('\'');
  const char aQuote = aHasSingle ? '"' : '\'';
  std::string aOut;
  aOut.reserve(theName.size() + 2);
  aOut.push_back(aQuote);
  for (char const c : theName) {
    if (c == '\\') {
      aOut += "\\\\";
    } else if (c == aQuote) {
      aOut.push_back('\\');
      aOut.push_back(c);
    } else {
      aOut.push_back(c);
    }
  }
  aOut.push_back(aQuote);
  return aOut;
}

struct BitmapData {
  int mWidth = 0;
  int mHeight = 0;
  int mLeft = 0;
  int mTop = 0;
  std::vector<uint8_t> mAlpha;
};

BitmapData ExtractBitmap(const FT_Bitmap &theBitmap, int theLeft, int theTop) {
  BitmapData aOut;
  aOut.mWidth = static_cast<int>(theBitmap.width);
  aOut.mHeight = static_cast<int>(theBitmap.rows);
  aOut.mLeft = theLeft;
  aOut.mTop = theTop;
  if (aOut.mWidth <= 0 || aOut.mHeight <= 0 || !theBitmap.buffer) {
    return aOut;
  }

  aOut.mAlpha.assign(static_cast<size_t>(aOut.mWidth) * static_cast<size_t>(aOut.mHeight), 0);
  const int aAbsPitch = theBitmap.pitch < 0 ? -theBitmap.pitch : theBitmap.pitch;

  for (int y = 0; y < aOut.mHeight; ++y) {
    const int aSrcRow = theBitmap.pitch >= 0 ? y : (aOut.mHeight - 1 - y);
    const uint8_t *aRow = theBitmap.buffer + static_cast<size_t>(aSrcRow) * static_cast<size_t>(aAbsPitch);
    uint8_t *aDst = aOut.mAlpha.data() + static_cast<size_t>(y) * static_cast<size_t>(aOut.mWidth);

    if (theBitmap.pixel_mode == FT_PIXEL_MODE_GRAY) {
      const unsigned int aMaxGray = theBitmap.num_grays > 1 ? static_cast<unsigned int>(theBitmap.num_grays - 1) : 255u;
      if (aMaxGray == 255u) {
        std::memcpy(aDst, aRow, static_cast<size_t>(aOut.mWidth));
      } else {
        for (int x = 0; x < aOut.mWidth; ++x) {
          aDst[x] = static_cast<uint8_t>((static_cast<unsigned int>(aRow[x]) * 255u) / aMaxGray);
        }
      }
    } else if (theBitmap.pixel_mode == FT_PIXEL_MODE_MONO) {
      for (int x = 0; x < aOut.mWidth; ++x) {
        const uint8_t aByte = aRow[static_cast<unsigned int>(x) >> 3u];
        const unsigned int aBit = 0x80U >> (static_cast<unsigned int>(x) & 7U);
        aDst[x] = ((static_cast<unsigned int>(aByte) & aBit) != 0) ? 255 : 0;
      }
    }
  }

  return aOut;
}

struct RenderedGlyph {
  uint32_t mCodepoint = 0;
  FT_UInt mGlyphIndex = 0;
  int mAdvance = 0;
  int mBoxLeft = 0;
  int mAtlasX = 0;
  int mAtlasY = 0;
  int mCellWidth = 0;
  BitmapData mFill;
  BitmapData mOutline;
};

struct KerningPair {
  uint32_t mFirst = 0;
  uint32_t mSecond = 0;
  int mAmount = 0;
};

template <typename T, auto Release>
struct FtHandle {
  T mHandle = nullptr;
  FtHandle() = default;
  FtHandle(const FtHandle &) = delete;
  FtHandle &operator=(const FtHandle &) = delete;

  ~FtHandle() {
    if (mHandle != nullptr) {
      Release(mHandle);
    }
  }
};

using FtLibrary = FtHandle<FT_Library, FT_Done_FreeType>;
using FtFace = FtHandle<FT_Face, FT_Done_Face>;
using FtStroker = FtHandle<FT_Stroker, FT_Stroker_Done>;
using FtGlyph = FtHandle<FT_Glyph, FT_Done_Glyph>;

// stb_image_write requires this callback signature.
// NOLINTNEXTLINE(misc-const-correctness,readability-non-const-parameter)
void PngWriteCallback(void *theContext, void *theData, int theSize) {
  static_cast<std::ofstream *>(theContext)->write(static_cast<const char *>(theData), theSize);
}

bool WriteAtlasPng(const fs::path &thePath, int theWidth, int theHeight, const std::vector<uint8_t> &theAlpha,
                   FontImageFormat theFormat, std::string &theError) {
  std::ofstream anOutput(thePath, std::ios::binary);
  std::vector<uint8_t> aRgba;
  const auto *aPixels = theAlpha.data();
  int aChannels = 1;
  if (theFormat == FontImageFormat::Rgba) {
    aChannels = 4;
    aRgba.resize(theAlpha.size() * aChannels, 255);
    for (size_t i = 0; i < theAlpha.size(); ++i) {
      aRgba[i * aChannels + 3] = theAlpha[i];
    }
    aPixels = aRgba.data();
  }
  if (anOutput && stbi_write_png_to_func(PngWriteCallback, &anOutput, theWidth, theHeight, aChannels, aPixels, theWidth * aChannels) != 0 && anOutput.flush()) {
    return true;
  }
  theError = std::format("Failed to write PNG '{}'.", thePath.string());
  return false;
}

void BlitMax(std::vector<uint8_t> &theAtlas,
             int theAtlasWidth,
             int theAtlasHeight,
             int theDestX,
             int theDestY,
             const BitmapData &theBitmap) {
  if (theBitmap.mWidth <= 0 || theBitmap.mHeight <= 0 || theBitmap.mAlpha.empty()) {
    return;
  }

  for (int y = 0; y < theBitmap.mHeight; ++y) {
    const int aDy = theDestY + y;
    if (aDy < 0 || aDy >= theAtlasHeight) {
      continue;
    }

    for (int x = 0; x < theBitmap.mWidth; ++x) {
      const int aDx = theDestX + x;
      if (aDx < 0 || aDx >= theAtlasWidth) {
        continue;
      }

      const uint8_t aSrc = theBitmap.mAlpha[static_cast<size_t>(y) * static_cast<size_t>(theBitmap.mWidth) + static_cast<size_t>(x)];
      uint8_t &aDst = theAtlas[static_cast<size_t>(aDy) * static_cast<size_t>(theAtlasWidth) + static_cast<size_t>(aDx)];
      aDst = std::max(aSrc, aDst);
    }
  }
}

void EmitWrappedList(std::string &theOut,
                     const std::string &theDefineName,
                     const std::vector<std::string> &theItems,
                     size_t thePerLine) {
  theOut += std::format("Define {}\n (", theDefineName);
  for (size_t i = 0; i < theItems.size(); ++i) {
    if (i > 0) {
      if (i % thePerLine == 0) {
        theOut += ",\n   ";
      } else {
        theOut += ", ";
      }
    }
    theOut += theItems[i];
  }
  theOut += ");\n\n";
}

void EmitLayerCommands(std::string &theOut,
                       const std::string &theLayerName,
                       const std::string &theImageName,
                       int theAscent,
                       int theSpaceWidth,
                       const std::vector<std::pair<uint32_t, int>> &theEmptyWidthChars,
                       bool theHasKerning,
                       int theAscentPadding,
                       int theLineSpacingOffset,
                       int thePointSize,
                       bool theIsOutline) {
  theOut += std::format("CreateLayer               {};\n", theLayerName);
  theOut += std::format("LayerSetImage             {} {};\n", theLayerName, QuoteImageName(theImageName));
  theOut += std::format("LayerSetAscent            {} {};\n", theLayerName, theAscent);
  theOut += std::format("LayerSetCharWidths        {} CharList WidthList;\n", theLayerName);
  theOut += std::format("LayerSetCharWidths        {} (' ') ({});\n", theLayerName, theSpaceWidth);
  if (!theEmptyWidthChars.empty()) {
    std::string aChars;
    std::string aWidths;
    for (size_t i = 0; i < theEmptyWidthChars.size(); ++i) {
      if (i > 0) {
        aChars += ", ";
        aWidths += ", ";
      }
      aChars += FormatCharLiteral(theEmptyWidthChars[i].first);
      aWidths += std::format("{}", theEmptyWidthChars[i].second);
    }
    theOut += std::format("LayerSetCharWidths        {} ({}) ({});\n", theLayerName, aChars, aWidths);
  }
  if (theHasKerning) {
    theOut += std::format("LayerSetKerningPairs      {} KerningPairs KerningValues;\n", theLayerName);
  }
  theOut += std::format("LayerSetImageMap          {} CharList RectList;\n", theLayerName);
  theOut += std::format("LayerSetCharOffsets       {} CharList OffsetList;\n", theLayerName);
  theOut += std::format("LayerSetAscentPadding     {} {};\n", theLayerName, theAscentPadding);
  theOut += std::format("LayerSetLineSpacingOffset {} {};\n", theLayerName, theLineSpacingOffset);
  theOut += std::format("LayerSetPointSize         {} {};\n", theLayerName, thePointSize);
  if (theIsOutline) {
    theOut += std::format("LayerSetColorMult         {} 0;\n", theLayerName);
  }
  theOut += '\n';
}

} // namespace

bool IsKnownFontSubset(std::string_view theName) {
  const std::string aLower = ToLowerAscii(theName);
  return aLower == "ascii" || aLower == "latin1" || aLower == "latin-ext" || aLower == "cyrillic" ||
         aLower == "greek" || aLower == "punctuation" || aLower == "all";
}

namespace {

struct Raster {
  std::vector<RenderedGlyph> mGlyphs;
  std::vector<std::pair<uint32_t, int>> mEmptyWidthChars;
  int mAscent{};
  int mAscentPadding{};
  int mSpaceWidth{};
  int mCellHeight{};
};

struct Atlas {
  int mWidth{};
  int mHeight{};
  std::vector<uint8_t> mMain;
  std::vector<uint8_t> mOutline;
};

bool ValidateOptions(const FontBuildOptions &theOptions, std::string &theError) {
  if (theOptions.mFontPath.empty()) {
    theError = "Font path is empty.";
    return false;
  }
  if (theOptions.mOutputBase.empty()) {
    theError = "Output path is empty.";
    return false;
  }
  if (theOptions.mPointSize < 1) {
    theError = "Point size must be at least 1.";
    return false;
  }
  if (theOptions.mDpi < 1) {
    theError = "DPI must be at least 1.";
    return false;
  }
  if (theOptions.mFaceIndex < 0) {
    theError = "Face index must be non-negative.";
    return false;
  }
  if (theOptions.mOutline < 0) {
    theError = "Outline width must be non-negative.";
    return false;
  }
  if (theOptions.mPadding < 0) {
    theError = "Padding must be non-negative.";
    return false;
  }
  if (theOptions.mMaxAtlasWidth < 0) {
    theError = "Max atlas width must be non-negative.";
    return false;
  }

  const auto aPixelSize = static_cast<int64_t>(theOptions.mPointSize) * theOptions.mDpi / 72;
  if (aPixelSize > 4096 || theOptions.mOutline > 4096 ||
      theOptions.mPointSize > std::numeric_limits<FT_F26Dot6>::max() / 64) {
    theError = "Font size or outline width exceeds the rasterizer limit.";
    return false;
  }
  return true;
}

std::set<uint32_t> CollectCodepoints(FT_Face theFace, const FontBuildOptions &theOptions, std::string &theError) {
  std::set<uint32_t> aCodepoints;
  std::vector<std::string> aSubsets = theOptions.mSubsets;
  if (aSubsets.empty() && theOptions.mRanges.empty() && theOptions.mCustomChars.empty()) {
    aSubsets.emplace_back("ascii");
    aSubsets.emplace_back("latin1");
  }

  for (const std::string &aSubsetName : aSubsets) {
    const std::string aLower = ToLowerAscii(aSubsetName);
    if (aLower == "ascii") {
      AppendRange(aCodepoints, 0x0021, 0x007E);
    } else if (aLower == "latin1") {
      AppendRange(aCodepoints, 0x00A1, 0x00FF);
    } else if (aLower == "latin-ext") {
      AppendRange(aCodepoints, 0x0100, 0x017F);
    } else if (aLower == "cyrillic") {
      AppendRange(aCodepoints, 0x0400, 0x04FF);
    } else if (aLower == "greek") {
      AppendRange(aCodepoints, 0x0370, 0x03FF);
    } else if (aLower == "punctuation") {
      AppendRange(aCodepoints, 0x2000, 0x206F);
      aCodepoints.insert(0x20AC);
      aCodepoints.insert(0x2122);
    } else if (aLower == "all") {
      FT_UInt aGlyphIdx = 0;
      FT_ULong aCp = FT_Get_First_Char(theFace, &aGlyphIdx);
      while (aGlyphIdx != 0) {
        if (!IsFilteredCodepoint(static_cast<uint32_t>(aCp))) {
          aCodepoints.insert(static_cast<uint32_t>(aCp));
        }
        aCp = FT_Get_Next_Char(theFace, aCp, &aGlyphIdx);
      }
    } else {
      theError = std::format("Unknown subset '{}'.", aSubsetName);
      return {};
    }
  }

  for (const auto &aRange : theOptions.mRanges) {
    AppendRange(aCodepoints, aRange.first, aRange.second);
  }

  if (!theOptions.mCustomChars.empty()) {
    DecodeUtf8Codepoints(theOptions.mCustomChars, aCodepoints);
  }

  if (aCodepoints.empty()) {
    theError = "No characters selected to build.";
    return {};
  }

  return aCodepoints;
}

void ApplySyntheticStyle(FT_GlyphSlot theSlot, const FontBuildOptions &theOptions) {
  if (theSlot->format != FT_GLYPH_FORMAT_OUTLINE) {
    return;
  }
  if (theOptions.mItalic) {
    FT_GlyphSlot_Oblique(theSlot);
  }
  if (theOptions.mBold) {
    FT_GlyphSlot_Embolden(theSlot);
  }
}

BitmapData RenderOutlineBitmap(FT_GlyphSlot theSlot, FT_Stroker theStroker, FT_Render_Mode theRenderMode, int theOutline) {
  if (theOutline <= 0 || theSlot->format != FT_GLYPH_FORMAT_OUTLINE) {
    return {};
  }
  FtGlyph aOutGlyph;
  if (FT_Get_Glyph(theSlot, &aOutGlyph.mHandle) != 0 ||
      FT_Glyph_StrokeBorder(&aOutGlyph.mHandle, theStroker, 0, 1) != 0 ||
      FT_Glyph_To_Bitmap(&aOutGlyph.mHandle, theRenderMode, nullptr, 1) != 0) {
    return {};
  }
  // FreeType returns this concrete glyph type after FT_Glyph_To_Bitmap.
  // NOLINTNEXTLINE(cppcoreguidelines-pro-type-reinterpret-cast)
  const auto *aBmpGlyph = reinterpret_cast<const FT_BitmapGlyphRec *>(aOutGlyph.mHandle);
  return ExtractBitmap(aBmpGlyph->bitmap, aBmpGlyph->left, aBmpGlyph->top);
}

bool RenderGlyphs(FT_Library theLibrary, FT_Face theFace, const FontBuildOptions &theOptions,
                  const std::set<uint32_t> &theCodepoints, Raster &theRaster, std::string &theError) {
  // Measure space width.
  int aSpaceWidth = std::max(1, theOptions.mPointSize / 3);
  const FT_Int32 aLoadFlags = theOptions.mAntialias ? FT_LOAD_DEFAULT : FT_LOAD_TARGET_MONO;
  if (const FT_UInt aSpaceIdx = FT_Get_Char_Index(theFace, ' '); aSpaceIdx != 0 && (FT_Load_Glyph(theFace, aSpaceIdx, aLoadFlags) == 0)) {
    if (theOptions.mBold && theFace->glyph->format == FT_GLYPH_FORMAT_OUTLINE) {
      FT_GlyphSlot_Embolden(theFace->glyph);
    }
    aSpaceWidth = std::max(1, static_cast<int>(std::lround(theFace->glyph->advance.x / 64.0)));
  }

  FtStroker aStroker;
  if (theOptions.mOutline > 0) {
    if (FT_Stroker_New(theLibrary, &aStroker.mHandle) != 0) {
      theError = "Failed to initialize FreeType stroker.";
      return false;
    }
    FT_Stroker_Set(aStroker.mHandle,
                   static_cast<FT_Fixed>(theOptions.mOutline) * 64,
                   FT_STROKER_LINECAP_ROUND,
                   FT_STROKER_LINEJOIN_ROUND,
                   0);
  }

  const FT_Render_Mode aRenderMode = theOptions.mAntialias ? FT_RENDER_MODE_NORMAL : FT_RENDER_MODE_MONO;

  auto &aGlyphs = theRaster.mGlyphs;
  auto &aEmptyWidthChars = theRaster.mEmptyWidthChars;
  aGlyphs.reserve(theCodepoints.size());

  int aMaxTop = static_cast<int>(std::ceil(theFace->size->metrics.ascender / 64.0));
  int aMaxBottom = static_cast<int>(std::ceil(-theFace->size->metrics.descender / 64.0));
  bool aHasCapTop = false;
  int aCapTop = 0;

  for (uint32_t const aCp : theCodepoints) {
    const FT_UInt aGlyphIdx = FT_Get_Char_Index(theFace, aCp);
    if (aGlyphIdx == 0) {
      continue;
    }

    if (FT_Load_Glyph(theFace, aGlyphIdx, aLoadFlags) != 0) {
      continue;
    }

    FT_GlyphSlot aSlot = theFace->glyph;
    ApplySyntheticStyle(aSlot, theOptions);

    const int aAdvance = static_cast<int>(std::lround(aSlot->advance.x / 64.0));
    BitmapData aOutlineBmp = RenderOutlineBitmap(aSlot, aStroker.mHandle, aRenderMode, theOptions.mOutline);

    if (FT_Render_Glyph(aSlot, aRenderMode) != 0) {
      continue;
    }

    BitmapData aFillBmp = ExtractBitmap(aSlot->bitmap, aSlot->bitmap_left, aSlot->bitmap_top);

    const bool aHasFill = aFillBmp.mWidth > 0 && aFillBmp.mHeight > 0;
    const bool aHasOutline = aOutlineBmp.mWidth > 0 && aOutlineBmp.mHeight > 0;

    if (!aHasFill && !aHasOutline) {
      if (aAdvance > 0) {
        aEmptyWidthChars.emplace_back(aCp, aAdvance);
      }
      continue;
    }

    if (aHasFill && (aCp == 'A' || (!aHasCapTop && aCp == 'H'))) {
      aCapTop = aFillBmp.mTop;
      aHasCapTop = true;
    }

    int aLeft = 0;
    int aRight = 0;
    int aTop = 0;
    int aBottom = 0;
    auto const aExpandBox = [&](const BitmapData &b, bool &theFirst) {
      if (b.mWidth <= 0 || b.mHeight <= 0) {
        return;
      }
      const int l = b.mLeft;
      const int r = b.mLeft + b.mWidth;
      const int t = b.mTop;
      const int bot = b.mTop - b.mHeight;
      if (theFirst) {
        aLeft = l;
        aRight = r;
        aTop = t;
        aBottom = bot;
        theFirst = false;
      } else {
        aLeft = std::min(aLeft, l);
        aRight = std::max(aRight, r);
        aTop = std::max(aTop, t);
        aBottom = std::min(aBottom, bot);
      }
    };

    bool aFirstBox = true;
    aExpandBox(aFillBmp, aFirstBox);
    aExpandBox(aOutlineBmp, aFirstBox);

    aMaxTop = std::max(aMaxTop, aTop);
    aMaxBottom = std::max(aMaxBottom, -aBottom);

    RenderedGlyph aGlyph;
    aGlyph.mCodepoint = aCp;
    aGlyph.mGlyphIndex = aGlyphIdx;
    aGlyph.mAdvance = aAdvance;
    aGlyph.mBoxLeft = aLeft;
    aGlyph.mCellWidth = std::max(1, aRight - aLeft);
    aGlyph.mFill = std::move(aFillBmp);
    aGlyph.mOutline = std::move(aOutlineBmp);
    aGlyphs.push_back(std::move(aGlyph));
  }

  if (aGlyphs.empty()) {
    theError = "None of the selected characters exist as renderable glyphs in this font.";
    return false;
  }

  theRaster.mAscent = std::max(1, aMaxTop);
  theRaster.mCellHeight = std::max(1, theRaster.mAscent + std::max(0, aMaxBottom));
  theRaster.mAscentPadding = aHasCapTop ? std::max(0, theRaster.mAscent - aCapTop) : 0;
  theRaster.mSpaceWidth = aSpaceWidth;
  return true;
}

bool PackAtlas(Raster &theRaster, const FontBuildOptions &theOptions, Atlas &theAtlas, std::string &theError) {
  // Shelf-pack all glyphs into the atlas.
  int64_t aCursorX = 0;
  int64_t aCursorY = 0;
  int64_t aMaxRowWidth = 0;
  constexpr int MAX_ATLAS_SIDE = 32768;
  constexpr int64_t MAX_ATLAS_PIXELS = 64 * 1024 * 1024;

  for (auto &aGlyph : theRaster.mGlyphs) {
    if (theOptions.mMaxAtlasWidth > 0 && aCursorX > 0 && aCursorX + aGlyph.mCellWidth > theOptions.mMaxAtlasWidth) {
      aCursorY += static_cast<int64_t>(theRaster.mCellHeight) + theOptions.mPadding;
      aCursorX = 0;
    }
    aMaxRowWidth = std::max(aMaxRowWidth, aCursorX + aGlyph.mCellWidth);
    const auto aHeight = aCursorY + theRaster.mCellHeight;
    if (aMaxRowWidth > MAX_ATLAS_SIDE || aHeight > MAX_ATLAS_SIDE || aMaxRowWidth * aHeight > MAX_ATLAS_PIXELS) {
      theError = "Font atlas exceeds the image size limit. Reduce the font size or character selection.";
      return false;
    }
    aGlyph.mAtlasX = static_cast<int>(aCursorX);
    aGlyph.mAtlasY = static_cast<int>(aCursorY);
    aCursorX += static_cast<int64_t>(aGlyph.mCellWidth) + theOptions.mPadding;
  }

  const int aAtlasWidth = static_cast<int>(aMaxRowWidth);
  const int aAtlasHeight = static_cast<int>(aCursorY + theRaster.mCellHeight);
  theAtlas.mWidth = aAtlasWidth;
  theAtlas.mHeight = aAtlasHeight;
  const auto aPixelCount = static_cast<size_t>(aAtlasWidth) * static_cast<size_t>(aAtlasHeight);
  auto &aMainAtlas = theAtlas.mMain;
  auto &aOutlineAtlas = theAtlas.mOutline;
  aMainAtlas.assign(aPixelCount, 0);
  if (theOptions.mOutline > 0) {
    aOutlineAtlas.assign(aPixelCount, 0);
  }

  for (const auto &aGlyph : theRaster.mGlyphs) {
    if (aGlyph.mFill.mWidth > 0 && aGlyph.mFill.mHeight > 0) {
      const int aDx = aGlyph.mAtlasX + (aGlyph.mFill.mLeft - aGlyph.mBoxLeft);
      const int aDy = aGlyph.mAtlasY + (theRaster.mAscent - aGlyph.mFill.mTop);
      BlitMax(aMainAtlas, aAtlasWidth, aAtlasHeight, aDx, aDy, aGlyph.mFill);
    }
    if (theOptions.mOutline > 0 && aGlyph.mOutline.mWidth > 0 && aGlyph.mOutline.mHeight > 0) {
      const int aDx = aGlyph.mAtlasX + (aGlyph.mOutline.mLeft - aGlyph.mBoxLeft);
      const int aDy = aGlyph.mAtlasY + (theRaster.mAscent - aGlyph.mOutline.mTop);
      BlitMax(aOutlineAtlas, aAtlasWidth, aAtlasHeight, aDx, aDy, aGlyph.mOutline);
    }
  }

  return true;
}

std::vector<KerningPair> CollectKerning(FT_Face theFace, bool theKerning, const std::vector<RenderedGlyph> &theGlyphs) {
  // Collect ASCII kerning pairs (SexyAppFramework requires pair length == 2 bytes).
  std::vector<KerningPair> aKerningPairs;
  if (theKerning && FT_HAS_KERNING(theFace) != 0) {
    for (const auto &aFirst : theGlyphs) {
      if (aFirst.mCodepoint >= 0x80) {
        continue;
      }
      for (const auto &aSecond : theGlyphs) {
        if (aSecond.mCodepoint >= 0x80) {
          continue;
        }
        FT_Vector aDelta{};
        if (FT_Get_Kerning(theFace, aFirst.mGlyphIndex, aSecond.mGlyphIndex, FT_KERNING_DEFAULT, &aDelta) == 0) {
          const int aKern = static_cast<int>(std::lround(aDelta.x / 64.0));
          if (aKern != 0) {
            aKerningPairs.push_back({aFirst.mCodepoint, aSecond.mCodepoint, aKern});
          }
        }
      }
    }
  }

  return aKerningPairs;
}

bool WriteFont(const FontBuildOptions &theOptions, const Raster &theRaster, const Atlas &theAtlas,
               const std::vector<KerningPair> &theKerningPairs, FontBuildResult *theResult, std::string &theError) {
  // Resolve output paths.
  std::string aBaseStr = theOptions.mOutputBase;
  if (EndsWithNoCase(aBaseStr, ".txt")) {
    aBaseStr.resize(aBaseStr.size() - 4);
  }

  fs::path const aBasePath(aBaseStr);
  fs::path const aDir = aBasePath.parent_path();
  std::string const aStem = aBasePath.filename().string();
  if (aStem.empty()) {
    theError = std::format("Invalid output path '{}'.", theOptions.mOutputBase);
    return false;
  }

  if (!aDir.empty()) {
    std::error_code aEc;
    fs::create_directories(aDir, aEc);
    if (aEc) {
      theError = std::format("Failed to create output directory '{}': {}", aDir.string(), aEc.message());
      return false;
    }
  }

  const fs::path aDescPath = aDir / (aStem + ".txt");
  const std::string aImagePrefix = (theOptions.mImageFormat == FontImageFormat::Alpha) ? "_" : "";
  const fs::path aMainImagePath = aDir / (aImagePrefix + aStem + ".png");
  const std::string aOutlineStem = aStem + "Outline";
  const fs::path aOutlineImagePath = aDir / (aImagePrefix + aOutlineStem + ".png");

  if (!WriteAtlasPng(aMainImagePath, theAtlas.mWidth, theAtlas.mHeight, theAtlas.mMain, theOptions.mImageFormat, theError)) {
    return false;
  }

  if (theOptions.mOutline > 0 && !WriteAtlasPng(aOutlineImagePath, theAtlas.mWidth, theAtlas.mHeight, theAtlas.mOutline, theOptions.mImageFormat, theError)) {
    return false;
  }

  // Build descriptor text.
  std::vector<std::string> aCharItems;
  std::vector<std::string> aWidthItems;
  std::vector<std::string> aRectItems;
  std::vector<std::string> aOffsetItems;
  aCharItems.reserve(theRaster.mGlyphs.size());
  aWidthItems.reserve(theRaster.mGlyphs.size());
  aRectItems.reserve(theRaster.mGlyphs.size());
  aOffsetItems.reserve(theRaster.mGlyphs.size());

  for (const auto &g : theRaster.mGlyphs) {
    aCharItems.push_back(FormatCharLiteral(g.mCodepoint));
    aWidthItems.push_back(std::format("{:3d}", g.mAdvance));
    aRectItems.push_back(std::format("({:4d}, {:3d}, {:3d}, {:3d})", g.mAtlasX, g.mAtlasY, g.mCellWidth, theRaster.mCellHeight));
    aOffsetItems.push_back(std::format("({:3d}, {:2d})", g.mBoxLeft, 0));
  }

  std::string aDescText;
  EmitWrappedList(aDescText, "CharList", aCharItems, 16);
  EmitWrappedList(aDescText, "WidthList", aWidthItems, 16);
  EmitWrappedList(aDescText, "RectList", aRectItems, 4);
  EmitWrappedList(aDescText, "OffsetList", aOffsetItems, 8);

  const bool aHasKerning = !theKerningPairs.empty();
  if (aHasKerning) {
    std::vector<std::string> aPairItems;
    std::vector<std::string> aKernValues;
    aPairItems.reserve(theKerningPairs.size());
    aKernValues.reserve(theKerningPairs.size());
    for (const auto &kp : theKerningPairs) {
      aPairItems.push_back(FormatPairLiteral(kp.mFirst, kp.mSecond));
      aKernValues.push_back(std::format("{:3d}", kp.mAmount));
    }
    EmitWrappedList(aDescText, "KerningPairs", aPairItems, 16);
    EmitWrappedList(aDescText, "KerningValues", aKernValues, 16);
  }

  if (theOptions.mOutline > 0) {
    EmitLayerCommands(aDescText,
                      "Outline",
                      aOutlineStem,
                      theRaster.mAscent,
                      theRaster.mSpaceWidth,
                      theRaster.mEmptyWidthChars,
                      aHasKerning,
                      theRaster.mAscentPadding,
                      theOptions.mLineSpacingOffset,
                      theOptions.mPointSize,
                      true);
  }

  EmitLayerCommands(aDescText,
                    "Main",
                    aStem,
                    theRaster.mAscent,
                    theRaster.mSpaceWidth,
                    theRaster.mEmptyWidthChars,
                    aHasKerning,
                    theRaster.mAscentPadding,
                    theOptions.mLineSpacingOffset,
                    theOptions.mPointSize,
                    false);

  aDescText += std::format("SetDefaultPointSize  {};\n", theOptions.mPointSize);

  {
    std::ofstream aDescFile(aDescPath, std::ios::binary);
    if (!aDescFile) {
      theError = std::format("Failed to open '{}' for writing.", aDescPath.string());
      return false;
    }
    aDescFile.write(aDescText.data(), static_cast<std::streamsize>(aDescText.size()));
    if (!aDescFile) {
      theError = std::format("Failed to write '{}'.", aDescPath.string());
      return false;
    }
  }

  if (theResult) {
    theResult->mDescriptorPath = aDescPath.string();
    theResult->mMainImagePath = aMainImagePath.string();
    theResult->mOutlineImagePath = (theOptions.mOutline > 0) ? aOutlineImagePath.string() : std::string();
    theResult->mGlyphCount = static_cast<int>(theRaster.mGlyphs.size());
    theResult->mKerningCount = static_cast<int>(theKerningPairs.size());
    theResult->mAtlasWidth = theAtlas.mWidth;
    theResult->mAtlasHeight = theAtlas.mHeight;
  }

  return true;
}

} // namespace

bool BuildPopCapFont(const FontBuildOptions &theOptions, FontBuildResult *theResult, std::string &theError) {
  if (!ValidateOptions(theOptions, theError)) {
    return false;
  }

  FtLibrary aFtLib;
  if (FT_Init_FreeType(&aFtLib.mHandle) != 0) {
    theError = "Failed to initialize FreeType.";
    return false;
  }

  FtFace aFtFace;
  if (FT_New_Face(aFtLib.mHandle, theOptions.mFontPath.c_str(), theOptions.mFaceIndex, &aFtFace.mHandle) != 0) {
    theError = std::format("Failed to load font '{}'.", theOptions.mFontPath);
    return false;
  }

  FT_Select_Charmap(aFtFace.mHandle, FT_ENCODING_UNICODE);

  if (FT_Set_Char_Size(aFtFace.mHandle,
                       0,
                       static_cast<FT_F26Dot6>(theOptions.mPointSize) * 64,
                       static_cast<FT_UInt>(theOptions.mDpi),
                       static_cast<FT_UInt>(theOptions.mDpi)) != 0) {
    theError = std::format("Failed to set font size {}pt at {} DPI.", theOptions.mPointSize, theOptions.mDpi);
    return false;
  }

  const auto aCodepoints = CollectCodepoints(aFtFace.mHandle, theOptions, theError);
  Raster aRaster;
  Atlas anAtlas;
  if (aCodepoints.empty() || !RenderGlyphs(aFtLib.mHandle, aFtFace.mHandle, theOptions, aCodepoints, aRaster, theError) ||
      !PackAtlas(aRaster, theOptions, anAtlas, theError)) {
    return false;
  }
  const auto aKerning = CollectKerning(aFtFace.mHandle, theOptions.mKerning, aRaster.mGlyphs);
  return WriteFont(theOptions, aRaster, anAtlas, aKerning, theResult, theError);
}

namespace {

uint32_t ParseCodepoint(std::string_view theText) {
  int aBase = 10;
  if (theText.starts_with("0x") || theText.starts_with("0X") || theText.starts_with("U+") || theText.starts_with("u+")) {
    theText.remove_prefix(2);
    aBase = 16;
  }
  uint32_t aValue{};
  if (theText.empty()) {
    throw std::invalid_argument("Expected a Unicode codepoint");
  }
  const char *anEnd = theText.data() + theText.size();
  // from_chars takes a bounded input range.
  // NOLINTNEXTLINE(bugprone-suspicious-stringview-data-usage)
  const auto [aNext, anError] = std::from_chars(theText.data(), anEnd, aValue, aBase);
  if (anError != std::errc{} || aNext != anEnd || aValue > 0x10FFFFU) {
    throw std::invalid_argument(std::format("Invalid Unicode codepoint '{}'", theText));
  }
  return aValue;
}

} // namespace

void AddFontSubsets(FontBuildOptions &theOptions, std::string_view theSubsets) {
  for (;;) {
    const auto aComma = theSubsets.find(',');
    const auto aSubset = theSubsets.substr(0, aComma);
    if (!IsKnownFontSubset(aSubset)) {
      throw std::invalid_argument(std::format("Unknown font subset '{}'", aSubset));
    }
    theOptions.mSubsets.emplace_back(aSubset);
    if (aComma == std::string_view::npos) {
      return;
    }
    theSubsets.remove_prefix(aComma + 1);
  }
}

void AddFontRange(FontBuildOptions &theOptions, std::string_view theRange) {
  const auto aDash = theRange.find('-');
  if (aDash == std::string_view::npos) {
    throw std::invalid_argument("Expected a Unicode range such as U+0410-U+044F");
  }
  const auto aFirst = ParseCodepoint(theRange.substr(0, aDash));
  const auto aLast = ParseCodepoint(theRange.substr(aDash + 1));
  if (aFirst > aLast) {
    throw std::invalid_argument("Unicode range ends before it starts");
  }
  theOptions.mRanges.emplace_back(aFirst, aLast);
}

int RunFont(Arguments theArgs) {
  if (WantsHelp(theArgs)) {
    std::print(
        "Usage: ResoddedTools font build <font> <output> [options]\n"
        "  -s/--size <pt>  --dpi <n>  --face <index>  --line-spacing <px>\n"
        "  --subset <ascii,latin1,latin-ext,cyrillic,greek,punctuation,all>\n"
        "  --range <first-last>  --chars <text>  --chars-file <path>\n"
        "  --bold  --italic  --no-antialias  --no-kerning\n"
        "  --outline <px>  --padding <px>  --max-width <px>  --format <alpha|rgba>\n"
        "  -h/--help\n");
    return 0;
  }
  FontBuildOptions anOptions;
  std::vector<std::string_view> aPaths;
  using OptionMember = int FontBuildOptions::*;
  constexpr auto NUMBERS = std::to_array<std::pair<std::string_view, OptionMember>>({
      {"-s", &FontBuildOptions::mPointSize},
      {"--size", &FontBuildOptions::mPointSize},
      {"--dpi", &FontBuildOptions::mDpi},
      {"--face", &FontBuildOptions::mFaceIndex},
      {"--outline", &FontBuildOptions::mOutline},
      {"--padding", &FontBuildOptions::mPadding},
      {"--max-width", &FontBuildOptions::mMaxAtlasWidth},
      {"--line-spacing", &FontBuildOptions::mLineSpacingOffset},
  });
  for (size_t i = 0; i < theArgs.size(); ++i) {
    const auto aFlag = theArgs[i];
    const auto *const aNumber = std::ranges::find(NUMBERS, aFlag, &decltype(NUMBERS)::value_type::first);
    if (aNumber != std::end(NUMBERS)) {
      anOptions.*aNumber->second = ParseInt(OptionValue(theArgs, i));
    } else if (aFlag == "--subset") {
      AddFontSubsets(anOptions, OptionValue(theArgs, i));
    } else if (aFlag == "--range") {
      AddFontRange(anOptions, OptionValue(theArgs, i));
    } else if (aFlag == "--chars") {
      anOptions.mCustomChars += OptionValue(theArgs, i);
    } else if (aFlag == "--chars-file") {
      anOptions.mCustomChars += ReadFile(OptionValue(theArgs, i));
    } else if (aFlag == "--format") {
      const auto aFormat = ToLowerAscii(OptionValue(theArgs, i));
      if (aFormat != "alpha" && aFormat != "rgba") {
        throw std::invalid_argument("Font format must be alpha or rgba");
      }
      anOptions.mImageFormat = aFormat == "alpha" ? FontImageFormat::Alpha : FontImageFormat::Rgba;
    } else if (aFlag == "--bold") {
      anOptions.mBold = true;
    } else if (aFlag == "--italic") {
      anOptions.mItalic = true;
    } else if (aFlag == "--no-antialias") {
      anOptions.mAntialias = false;
    } else if (aFlag == "--no-kerning") {
      anOptions.mKerning = false;
    } else if (aFlag.starts_with('-')) {
      throw std::invalid_argument(std::format("Unknown font option '{}'", aFlag));
    } else {
      aPaths.push_back(aFlag);
    }
  }
  if (aPaths.size() != 3 || aPaths[0] != "build") {
    throw std::invalid_argument("Expected font build <font> <output> [options]");
  }
  anOptions.mFontPath = aPaths[1];
  anOptions.mOutputBase = aPaths[2];
  FontBuildResult aResult;
  std::string anError;
  if (!BuildPopCapFont(anOptions, &aResult, anError)) {
    throw std::runtime_error(anError);
  }
  std::println("Wrote {} and {} ({} glyphs, {} kerning pairs, {} × {})", aResult.mDescriptorPath,
               aResult.mMainImagePath, aResult.mGlyphCount, aResult.mKerningCount, aResult.mAtlasWidth, aResult.mAtlasHeight);
  if (!aResult.mOutlineImagePath.empty()) {
    std::println("Wrote {}", aResult.mOutlineImagePath);
  }
  return 0;
}

} // namespace Tools
