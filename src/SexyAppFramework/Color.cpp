#include "Color.hpp"

#include <cstdint>
#include <span>

using namespace Sexy;

const Color Color::BLACK(0, 0, 0);
const Color Color::WHITE(255, 255, 255);

namespace {
int GetColorChannel(int theColor, unsigned int theShift) {
  return static_cast<int>((static_cast<uint32_t>(theColor) >> theShift) & 0xFFu);
}
} // namespace

Color::Color(int theColor) : Color(theColor, GetColorChannel(theColor, 24u)) {
  if (mAlpha == 0) {
    mAlpha = 0xFF;
  }
}

Color::Color(int theColor, int theAlpha)
    : Color(GetColorChannel(theColor, 16u), GetColorChannel(theColor, 8u), GetColorChannel(theColor, 0u), theAlpha) {
}

Color::Color(const uint8_t *theElements) : mRed(theElements[0]), mGreen(theElements[1]), mBlue(theElements[2]) {
}

Color::Color(std::span<const int, 3> theElements) : mRed(theElements[0]), mGreen(theElements[1]), mBlue(theElements[2]) {
}

int Color::GetRed() const {
  return mRed;
}

int Color::GetGreen() const {
  return mGreen;
}

int Color::GetBlue() const {
  return mBlue;
}

int Color::GetAlpha() const {
  return mAlpha;
}

int &Color::operator[](int theIdx) {
  static int aJunk = 0;

  switch (theIdx) {
  case 0:
    return mRed;
  case 1:
    return mGreen;
  case 2:
    return mBlue;
  case 3:
    return mAlpha;
  default:
    return aJunk;
  }
}

int Color::operator[](int theIdx) const {
  switch (theIdx) {
  case 0:
    return mRed;
  case 1:
    return mGreen;
  case 2:
    return mBlue;
  case 3:
    return mAlpha;
  default:
    return 0;
  }
}

uint32_t Color::ToInt() const {
  return (static_cast<uint32_t>(mAlpha) << 24u) | (static_cast<uint32_t>(mRed) << 16u) |
         (static_cast<uint32_t>(mGreen) << 8u) | static_cast<uint32_t>(mBlue);
}

bool Sexy::operator==(const Color &theColor1, const Color &theColor2) {
  return (theColor1.mRed == theColor2.mRed) && (theColor1.mGreen == theColor2.mGreen) &&
         (theColor1.mBlue == theColor2.mBlue) && (theColor1.mAlpha == theColor2.mAlpha);
}

bool Sexy::operator!=(const Color &theColor1, const Color &theColor2) {
  return (theColor1.mRed != theColor2.mRed) || (theColor1.mGreen != theColor2.mGreen) ||
         (theColor1.mBlue != theColor2.mBlue) || (theColor1.mAlpha != theColor2.mAlpha);
}
