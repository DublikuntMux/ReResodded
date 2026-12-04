#pragma once

#include <cstdint>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "Files.hpp"

namespace Tools {

enum class FontImageFormat {
  Alpha,
  Rgba
};

struct FontBuildOptions {
  std::string mFontPath;
  std::string mOutputBase;
  int mPointSize = 16;
  int mDpi = 96;
  int mFaceIndex = 0;
  bool mBold = false;
  bool mItalic = false;
  bool mAntialias = true;
  float mOutline = 0.0f;
  float mOutlineBlur = 0.0f;
  float mOutlineAlpha = 1.0f;
  int mShadowOffsetX = 0;
  int mShadowOffsetY = 0;
  int mPadding = 1;
  int mMaxAtlasWidth = 2048;
  int mLineSpacingOffset = 0;
  bool mKerning = true;
  FontImageFormat mImageFormat = FontImageFormat::Alpha;
  std::vector<std::string> mSubsets;
  std::string mCustomChars;
  std::vector<std::pair<uint32_t, uint32_t>> mRanges;
};

struct FontBuildResult {
  std::string mDescriptorPath;
  std::string mMainImagePath;
  std::string mOutlineImagePath;
  int mGlyphCount = 0;
  int mKerningCount = 0;
  int mAtlasWidth = 0;
  int mAtlasHeight = 0;
};

// Returns true if theName is a recognized subset identifier (case-insensitive).
bool IsKnownFontSubset(std::string_view theName);

// Renders a TTF/OTF/TTC font into a PopCap/SexyAppFramework descriptor (.txt) and atlas PNG(s).
bool BuildPopCapFont(const FontBuildOptions &theOptions, FontBuildResult *theResult, std::string &theError);

void AddFontSubsets(FontBuildOptions &theOptions, std::string_view theSubsets);
void AddFontRange(FontBuildOptions &theOptions, std::string_view theRange);
int RunFont(Arguments theArgs);

} // namespace Tools
