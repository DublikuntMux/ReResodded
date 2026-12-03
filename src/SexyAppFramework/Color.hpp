#pragma once

#include <cstdint>
#include <span>

namespace Sexy {

class Color {
public:
  int mRed = 0;
  int mGreen = 0;
  int mBlue = 0;
  int mAlpha = 0xFF;

  static const Color BLACK;
  static const Color WHITE;

  Color() = default;
  explicit Color(int theColor);
  Color(int theColor, int theAlpha);
  constexpr Color(int theRed, int theGreen, int theBlue) noexcept
      : mRed(theRed), mGreen(theGreen), mBlue(theBlue) {
  }
  constexpr Color(int theRed, int theGreen, int theBlue, int theAlpha) noexcept
      : mRed(theRed), mGreen(theGreen), mBlue(theBlue), mAlpha(theAlpha) {
  }
  explicit Color(const uint8_t *theElements);
  explicit Color(std::span<const int, 3> theElements);

  int GetRed() const;
  int GetGreen() const;
  int GetBlue() const;
  int GetAlpha() const;
  uint32_t ToInt() const;

  int &operator[](int theIdx);
  int operator[](int theIdx) const;
};

bool operator==(const Color &theColor1, const Color &theColor2);
bool operator!=(const Color &theColor1, const Color &theColor2);

} // namespace Sexy
