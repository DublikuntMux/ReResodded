#include "Gameplay/ToolTipWidget.hpp"

#include <algorithm>
#include <cstddef>
#include <string>
#include <utility>
#include <vector>

#include "Common/GameConstants.hpp"
#include "Common/Resources.hpp"
#include "SexyAppFramework/Color.hpp"
#include "SexyAppFramework/Font.hpp"
#include "TodLib/TodCommon.hpp"
#include "TodLib/TodStringFile.hpp"

using namespace Sexy;

ToolTipWidget::ToolTipWidget() : mMaxBottom(BOARD_HEIGHT) {
}

void ToolTipWidget::GetLines(std::vector<std::string> &theLines) {
  int aLineWidth = 0;
  unsigned int aIndexStart = 0;
  unsigned int aIndexInLine = 0;

  while (aIndexInLine != mLabel.size()) {
    while (aIndexInLine < mLabel.size() && mLabel[aIndexInLine] != ' ' && mLabel[aIndexInLine] != '\n') {
      aLineWidth += FONT_PICO129->CharWidth(mLabel[aIndexInLine]);
      aIndexInLine++;
    }

    if (aIndexInLine != mLabel.size() && aLineWidth < mGetsLinesWidth && mLabel[aIndexInLine] != '\n') {
      aLineWidth += FONT_PICO129->CharWidth(mLabel[aIndexInLine]);
      aIndexInLine++;
    } else {
      std::string const aLine = mLabel.substr(aIndexStart, aIndexInLine - aIndexStart);
      aLineWidth = 0;
      theLines.push_back(aLine);

      if (aIndexInLine < mLabel.size() && mLabel[aIndexInLine] == '\n') {
        aIndexInLine++;
      }
      while (aIndexInLine < mLabel.size() && mLabel[aIndexInLine] == ' ') {
        aIndexInLine++;
      }

      aIndexStart = aIndexInLine;
    }
  }
}

void ToolTipWidget::CalculateSize() {
  mCachedLines.clear();
  mCachedLineWidths.clear();

  mTitleWidth = FONT_TINYBOLD->StringWidth(mTitle);
  mWarningWidth = FONT_PICO129->StringWidth(mWarningText);
  int aMaxWidth = std::max(mTitleWidth, mWarningWidth);

  mGetsLinesWidth = std::max(aMaxWidth - 30, 100);
  GetLines(mCachedLines);
  mCachedLineWidths.reserve(mCachedLines.size());

  for (const auto &aCachedLine : mCachedLines) {
    int const aLineWidth = FONT_PICO129->StringWidth(aCachedLine);
    mCachedLineWidths.push_back(aLineWidth);
    aMaxWidth = std::max(aMaxWidth, aLineWidth);
  }

  int aHeight = 6;
  if (!mTitle.empty()) {
    aHeight = FONT_TINYBOLD->GetAscent() + 8;
  }
  if (!mWarningText.empty()) {
    aHeight += FONT_TINYBOLD->GetAscent() + 2;
  }
  aHeight += static_cast<int>(mCachedLines.size()) * FONT_PICO129->GetAscent();

  mWidth = aMaxWidth + 10;
  mHeight = aHeight + static_cast<int>(mCachedLines.size()) * 2 - 2;
}

void ToolTipWidget::SetLabel(const std::string &theLabel) {
  std::string aTranslated = TodStringTranslate(theLabel);
  if (mLabel == aTranslated) {
    return;
  }
  mLabel = std::move(aTranslated);
  CalculateSize();
}

void ToolTipWidget::SetTitle(const std::string &theTitle) {
  std::string aTranslated = TodStringTranslate(theTitle);
  if (mTitle == aTranslated) {
    return;
  }
  mTitle = std::move(aTranslated);
  CalculateSize();
}

void ToolTipWidget::SetWarningText(const std::string &theWarningText) {
  std::string aTranslated = TodStringTranslate(theWarningText);
  if (mWarningText == aTranslated) {
    return;
  }
  mWarningText = std::move(aTranslated);
  CalculateSize();
}

void ToolTipWidget::Draw(Graphics *g) {
  if (!mVisible) {
    return;
  }

  int aPosX = mX;
  if (mCenter) {
    aPosX -= mWidth / 2;
  }
  const int aScreenWidth = g->mDestImage->mWidth;
  const int aMinLeft = mMinLeft + (aScreenWidth - BOARD_WIDTH) / 2;
  if (aMinLeft - g->mTransX > aPosX) // aPosX + g->mTransX < aMinLeft
  {
    aPosX = aMinLeft - static_cast<int>(g->mTransX);
  } else if (aPosX + mWidth + g->mTransX > aScreenWidth) {
    aPosX = static_cast<int>(aScreenWidth - g->mTransX - mWidth);
  }

  int aPosY = mY;
  if (-g->mTransY > aPosY) // aPosY + g->mTransY > 0
  {
    aPosY = static_cast<int>(-g->mTransY);
  } else if (mMaxBottom < mY + mHeight + g->mTransY) {
    aPosY = mMaxBottom - static_cast<int>(g->mTransY) - mHeight;
  }

  g->SetColor(Color(255, 255, 200, 255));
  g->FillRect(aPosX, aPosY, mWidth, mHeight);
  g->SetColor(Color::BLACK);
  g->DrawRect(aPosX, aPosY, mWidth - 1, mHeight - 1);
  aPosY++;

  if (!mTitle.empty()) {
    g->SetFont(FONT_TINYBOLD);
    g->DrawString(mTitle, aPosX + (mWidth - mTitleWidth) / 2, aPosY + FONT_TINYBOLD->GetAscent());
    aPosY += FONT_TINYBOLD->GetAscent() + 2;
  }

  if (!mWarningText.empty()) {
    g->SetFont(FONT_PICO129);
    int const x = aPosX + (mWidth - mWarningWidth) / 2;
    int const y = aPosY + FONT_PICO129->GetAscent();

    Color aWarningColor(255, 0, 0);
    if (mWarningFlashCounter > 0 && mWarningFlashCounter % 20 < 10) {
      aWarningColor = Color(0, 0, 0);
    }

    g->SetColor(aWarningColor);
    g->DrawString(mWarningText, x, y);
    g->SetColor(Color::BLACK);

    aPosY += FONT_PICO129->GetAscent() + 2;
  }

  if (!mCachedLines.empty()) {
    const int aAscent = FONT_PICO129->GetAscent();
    g->SetFont(FONT_PICO129);
    for (size_t i = 0; i < mCachedLines.size(); i++) {
      g->DrawString(mCachedLines[i], aPosX + (mWidth - mCachedLineWidths[i]) / 2, aPosY + aAscent);
      aPosY += aAscent + 2;
    }
  }
}
