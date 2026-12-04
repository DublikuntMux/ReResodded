#include "Font.hpp"

#include <iterator>
#include <string>
#include <string_view>

#include "Color.hpp"
#include "Common.hpp"
#include "Rect.hpp"
#include "UnicodeText.hpp"

using namespace Sexy;

int Font::GetAscent() {
  return mAscent;
}

int Font::GetAscentPadding() {
  return mAscentPadding;
}

int Font::GetDescent() {
  return mHeight - mAscent;
}

int Font::GetHeight() {
  return mHeight;
}

int Font::GetLineSpacingOffset() {
  return mLineSpacingOffset;
}

int Font::GetLineSpacing() {
  return mHeight + mLineSpacingOffset;
}

int Font::StringWidth(const std::string & /*theString*/) {
  return 0;
}

int Font::CharWidth(SexyChar theChar) {
  // theChar is really a Codepoint (see derived class StringWidth implementations)
  std::string aString;
  utf8::append(theChar, std::back_inserter(aString));
  return StringWidth(aString);
}

int Font::CharWidthKern(SexyChar theChar, SexyChar /*thePrevChar*/) {
  return CharWidth(theChar);
}

bool Font::NeedsUnicodeLayout(std::string_view /*theText*/) {
  return false;
}

UnicodeTextOptions Font::GetUnicodeOptions() const {
  return UnicodeTextOptions(mHeight);
}

void Font::DrawString(
    Graphics *g, int theX, int theY, const std::string &theString, const Color &theColor, const Rect &theClipRect) {
}
