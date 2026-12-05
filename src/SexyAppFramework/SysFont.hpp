#pragma once

#include <memory>
#include <string>
#include <string_view>

#include "Color.hpp"
#include "Font.hpp"
#include "Rect.hpp"
#include "UnicodeText.hpp"

namespace Sexy {

class SexyAppBase;

class SysFont : public Font {
public:
  bool mDrawShadow = false;

  SysFont(
      const std::string &theFace, int thePointSize, bool theBold = false, bool theItalics = false, bool theUnderline = false);
  SysFont(SexyAppBase *theApp,
          const std::string &theFace,
          int thePointSize,
          bool theBold = false,
          bool theItalics = false,
          bool theUnderline = false);

  int StringWidth(const std::string &theString) override;
  bool NeedsUnicodeLayout(std::string_view theText) override;
  UnicodeTextOptions GetUnicodeOptions() const override;
  void DrawString(
      Graphics *g, int theX, int theY, const std::string &theString, const Color &theColor, const Rect &theClipRect) override;

  std::unique_ptr<Font> Duplicate() override;

private:
  SexyAppBase *mApp;
  UnicodeTextOptions mOptions;
};

} // namespace Sexy
