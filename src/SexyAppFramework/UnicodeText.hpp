#pragma once

#include <cstdint>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

#include "Color.hpp"
#include "Rect.hpp"

namespace Sexy {

class Image;
class SexyAppBase;

enum class TextAlignment { Left,
                           Center,
                           Right };

struct UnicodeTextSpan {
  unsigned int mStart;
  unsigned int mEnd;
  int mPixelSize;
  Color mColor;

  bool operator==(const UnicodeTextSpan &) const = default;
};

struct UnicodeTextOptions {
  explicit UnicodeTextOptions(int thePixelSize) : mPixelSize(thePixelSize) {}

  int mPixelSize;
  int mWrapWidth = -1;
  int mLineSpacing = 0;
  int mIndent = 0;
  TextAlignment mAlignment = TextAlignment::Left;
  bool mBold = false;
  bool mItalic = false;
  bool mUnderline = false;
  bool mShadow = false;
  std::string mFontDescription;
  std::vector<UnicodeTextSpan> mSpans;

  bool operator==(const UnicodeTextOptions &) const = default;
};

struct UnicodeTextLayout {
  int mWidth = 0;
  int mHeight = 0;
  int mBaseline = 0;
  int mLastLineWidth = 0;
  int mLineCount = 0;
  int mUnknownGlyphs = 0;
  Rect mInk;
  Image *mImage = nullptr;
};

bool NeedsUnicodeShaping(uint32_t theChar);

class UnicodeText {
public:
  explicit UnicodeText(SexyAppBase *theApp);
  ~UnicodeText();

  std::string DescribeFont(std::string_view theFace);
  UnicodeTextLayout Layout(std::string_view theText, const UnicodeTextOptions &theOptions, bool theDraw = false);
  void TrimCache();

private:
  struct Data;
  std::unique_ptr<Data> mData;
};

} // namespace Sexy
