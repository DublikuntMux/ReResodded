#include "SysFont.hpp"

#include <memory>
#include <string>
#include <string_view>

#include "Color.hpp"
#include "Graphics.hpp"
#include "Image.hpp"
#include "Rect.hpp"
#include "SexyAppBase.hpp"
#include "UnicodeText.hpp"

using namespace Sexy;

SysFont::SysFont(const std::string &theFace, int thePointSize, bool theBold, bool theItalics, bool theUnderline)
    : SysFont(gSexyAppBase, theFace, thePointSize, theBold, theItalics, theUnderline) {}

SysFont::SysFont(SexyAppBase *theApp,
                 const std::string &theFace,
                 int thePointSize,
                 bool theBold,
                 bool theItalics,
                 bool theUnderline)
    : mApp(theApp), mOptions(thePointSize) {
  mOptions.mBold = theBold;
  mOptions.mItalic = theItalics;
  mOptions.mUnderline = theUnderline;
  if (mApp && mApp->mUnicodeText) {
    mOptions.mFontDescription = mApp->mUnicodeText->DescribeFont(theFace);
    const auto aLine = mApp->mUnicodeText->Layout(" ", mOptions);
    mAscent = aLine.mBaseline;
    mHeight = aLine.mHeight;
  }
}

UnicodeTextOptions SysFont::GetUnicodeOptions() const {
  auto anOptions = mOptions;
  anOptions.mShadow = mDrawShadow;
  return anOptions;
}

bool SysFont::NeedsUnicodeLayout(std::string_view theText) {
  return !theText.empty();
}

int SysFont::StringWidth(const std::string &theString) {
  return mApp && mApp->mUnicodeText ? mApp->mUnicodeText->Layout(theString, mOptions).mWidth : 0;
}

void SysFont::DrawString(
    Graphics *g, int theX, int theY, const std::string &theString, const Color &theColor, const Rect &theClipRect) {
  if (!mApp || !mApp->mUnicodeText) {
    return;
  }

  const auto aLayout = mApp->mUnicodeText->Layout(theString, mOptions, true);
  if (!aLayout.mImage) {
    return;
  }
  const Rect aSrc(0, 0, aLayout.mInk.mWidth, aLayout.mInk.mHeight);
  const float aX = theX + g->mTransX + aLayout.mInk.mX;
  const float aY = theY + g->mTransY + aLayout.mInk.mY - aLayout.mBaseline;
  if (mDrawShadow) {
    g->mDestImage->BltF(aLayout.mImage, aX + 1, aY + 1, aSrc, theClipRect, Color(0, 0, 0, theColor.mAlpha), 0);
  }
  g->mDestImage->BltF(aLayout.mImage, aX, aY, aSrc, theClipRect, theColor, 0);
}

std::unique_ptr<Font> SysFont::Duplicate() {
  return std::make_unique<SysFont>(*this);
}
