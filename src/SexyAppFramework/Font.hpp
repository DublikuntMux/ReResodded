#pragma once

#include <memory>
#include <string>

#include "Color.hpp"
#include "Common.hpp"
#include "Rect.hpp"

namespace Sexy {

class Graphics;

class Font {
public:
  int mAscent = 0;
  int mAscentPadding = 0; // How much space is above the avg uppercase char
  int mHeight = 0;
  int mLineSpacingOffset = 0; // This plus height should get added between lines

  Font() = default;
  virtual ~Font() = default;

  virtual int GetAscent();
  virtual int GetAscentPadding();
  virtual int GetDescent();
  virtual int GetHeight();
  virtual int GetLineSpacingOffset();
  virtual int GetLineSpacing();
  virtual int StringWidth(const std::string &theString);
  virtual int CharWidth(SexyChar theChar);
  virtual int CharWidthKern(SexyChar theChar, SexyChar thePrevChar);

  virtual void DrawString(
      Graphics *g, int theX, int theY, const std::string &theString, const Color &theColor, const Rect &theClipRect);

  virtual std::unique_ptr<Font> Duplicate() = 0;
};

} // namespace Sexy
