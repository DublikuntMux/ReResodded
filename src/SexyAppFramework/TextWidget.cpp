#include "TextWidget.hpp"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

#include "Color.hpp"
#include "Font.hpp"
#include "Graphics.hpp"
#include "KeyCodes.hpp"
#include "ScrollbarWidget.hpp"
#include "WidgetManager.hpp"

using namespace Sexy;

TextWidget::TextWidget() {
  mHiliteArea[0][0] = mHiliteArea[0][1] = 0;
  mHiliteArea[1][0] = mHiliteArea[1][1] = 0;
}

std::vector<std::string> TextWidget::GetLines() {
  return mLogicalLines;
}

void TextWidget::SetLines(std::vector<std::string> theNewLines) {
  mLogicalLines = std::move(theNewLines);
}

void TextWidget::Clear() {
  mLogicalLines.clear();
  mPhysicalLines.clear();
  mLineMap.clear();
  mPosition = 0.0;
  if (mScrollbar != nullptr) {
    mScrollbar->SetMaxValue(0.0);
  }
  MarkDirty();
}

void TextWidget::DrawColorString(Graphics *g, const std::string &theString, int x, int y, bool theUseColors) {
  int aWidth = 0;

  if (theUseColors) {
    g->SetColor(Color(0, 0, 0));
  }

  std::string aCurString;
  int const aLen = static_cast<int>(theString.length());
  for (int i = 0; i < aLen; i++) {
    if (static_cast<unsigned char>(theString[i]) == 0xFF && i + 3 < aLen) {
      if (!aCurString.empty()) {
        g->DrawString(aCurString, x + aWidth, y);
      }

      aWidth += g->GetFont()->StringWidth(aCurString);
      aCurString.clear();
      if (theUseColors) {
        g->SetColor(Color(static_cast<unsigned char>(theString[i + 1]),
                          static_cast<unsigned char>(theString[i + 2]),
                          static_cast<unsigned char>(theString[i + 3])));
      }
      i += 3;
    } else {
      aCurString += theString[i];
    }
  }

  if (!aCurString.empty()) {
    g->DrawString(aCurString, x + aWidth, y);
  }
}

void TextWidget::DrawColorStringHilited(
    Graphics *g, const std::string &theString, int x, int y, int theStartPos, int theEndPos) {
  DrawColorString(g, theString, x, y, true);

  if (theEndPos > theStartPos) {
    int const aXOfs = GetColorStringWidth(theString.substr(0, theStartPos));
    int const aWidth = GetColorStringWidth(theString.substr(0, theEndPos)) - aXOfs;

    Graphics aClipG(*g);
    aClipG.ClipRect(x + aXOfs, y - g->GetFont()->GetAscent(), aWidth, g->GetFont()->GetHeight());

    g->SetColor(Color(0, 0, 128));
    g->FillRect(x + aXOfs, y - g->GetFont()->GetAscent(), aWidth, g->GetFont()->GetHeight());

    aClipG.SetColor(Color(255, 255, 255));
    DrawColorString(&aClipG, theString, x, y, false);
  }
}

int TextWidget::GetStringIndex(const std::string &theString, int thePixel) {
  int aPos = 0;

  for (int i = 0; i < static_cast<int>(theString.length()); i++) {
    std::string const aLoSubStr = theString.substr(0, i);
    std::string const aHiSubStr = theString.substr(0, i + 1);

    int const aLoLen = GetColorStringWidth(aLoSubStr);
    int const aHiLen = GetColorStringWidth(aHiSubStr);
    if (thePixel >= (aLoLen + aHiLen) / 2) {
      aPos = i + 1;
    }
  }

  return aPos;
}

// UNICODE
int TextWidget::GetColorStringWidth(const std::string &theString) {
  int aWidth = 0;
  std::string aTempString;
  int const aLen = static_cast<int>(theString.length());

  for (int i = 0; i < aLen; i++) {
    if (static_cast<unsigned char>(theString[i]) == 0xFF && i + 3 < aLen) {
      aWidth += mFont->StringWidth(aTempString);
      aTempString.clear();

      i += 3;
    } else {
      aTempString += theString[i];
    }
  }

  aWidth += mFont->StringWidth(aTempString);

  return aWidth;
}

void TextWidget::Resize(int theX, int theY, int theWidth, int theHeight) {
  Widget::Resize(theX, theY, theWidth, theHeight);

  double aPageSize = 1;
  if (mFont != nullptr && mFont->GetHeight() > 0 && mHeight > mFont->GetHeight() + 16) {
    aPageSize = (mHeight - 8.0) / mFont->GetHeight();
  }

  int aLogValue = 0;
  if (!mLineMap.empty() && mScrollbar != nullptr) {
    int const aScrollIdx = std::clamp(static_cast<int>(mScrollbar->mValue), 0, static_cast<int>(mLineMap.size()) - 1);
    aLogValue = mLineMap[aScrollIdx];
  }

  int aNewPhysValue = 0;

  mLineMap.clear();
  mPhysicalLines.clear();
  for (int i = 0; i < static_cast<int>(mLogicalLines.size()); i++) {
    if (i == aLogValue) {
      aNewPhysValue = static_cast<int>(mPhysicalLines.size());
    }

    AddToPhysicalLines(i, mLogicalLines[i]);
  }

  bool const aAtBottom = mScrollbar->AtBottom();

  mPageSize = aPageSize;
  mScrollbar->SetMaxValue(mPhysicalLines.size());
  mScrollbar->SetPageSize(static_cast<int>(aPageSize));
  mScrollbar->SetValue(aNewPhysValue);

  if (mStickToBottom && aAtBottom) {
    mScrollbar->GoToBottom();
  }
}

// UNICODE
Color TextWidget::GetLastColor(const std::string &theString) {
  int const anIdx = static_cast<int>(theString.rfind(static_cast<char>(0xFF)));
  if (anIdx < 0 || anIdx + 3 >= static_cast<int>(theString.length())) {
    return {0, 0, 0};
  }

  return {static_cast<uint8_t>(theString[anIdx + 1]),
          static_cast<uint8_t>(theString[anIdx + 2]),
          static_cast<uint8_t>(theString[anIdx + 3])};
}

// UNICODE
void TextWidget::AddToPhysicalLines(int theIdx, const std::string &theLine) {
  std::string aCurString;

  if (GetColorStringWidth(theLine) <= mWidth - 8) {
    aCurString = theLine;
  } else {
    size_t aCurPos = 0;
    while (aCurPos < theLine.size()) {
      size_t aNextCheckPos = aCurPos;
      while (aNextCheckPos < theLine.size() && theLine[aNextCheckPos] == ' ') {
        aNextCheckPos++;
      }

      auto aSpacePos = theLine.find(' ', aNextCheckPos);
      if (aSpacePos == std::string::npos) {
        aSpacePos = theLine.length();
      }

      std::string const aNewString = aCurString + theLine.substr(aCurPos, aSpacePos - aCurPos);
      if (GetColorStringWidth(aNewString) > mWidth - 8) {
        mPhysicalLines.push_back(aCurString);
        mLineMap.push_back(theIdx);
        Color const aColor = GetLastColor(aCurString);
        aCurString = "  ";
        aCurString += static_cast<char>(0xFF);
        aCurString += static_cast<char>(aColor.mRed);
        aCurString += static_cast<char>(aColor.mGreen);
        aCurString += static_cast<char>(aColor.mBlue);
        aCurString.append(theLine, aNextCheckPos, aSpacePos - aNextCheckPos);
      } else {
        aCurString = aNewString;
      }

      aCurPos = aSpacePos;
    }
  }

  if (!aCurString.empty() || theLine.empty()) {
    mPhysicalLines.push_back(aCurString);
    mLineMap.push_back(theIdx);
  }
}

// UNICODE
void TextWidget::AddLine(const std::string &theLine) {
  std::string aLine = theLine;

  if (aLine.empty()) {
    aLine = " ";
  }

  bool const aAtBottom = mScrollbar->AtBottom();

  mLogicalLines.push_back(aLine);

  if (mMaxLines > 0 && static_cast<int>(mLogicalLines.size()) > mMaxLines) {
    // Remove an extra 10 lines, for safty
    int const aNumLinesToRemove = std::min(static_cast<int>(mLogicalLines.size()), static_cast<int>(mLogicalLines.size()) - mMaxLines + 10);

    mLogicalLines.erase(mLogicalLines.begin(), mLogicalLines.begin() + aNumLinesToRemove);

    int aPhysLineRemoveCount = 0;

    // Remove all physical lines and linemap entries relating to deleted logical lines
    while (aPhysLineRemoveCount < static_cast<int>(mLineMap.size()) && mLineMap[aPhysLineRemoveCount] < aNumLinesToRemove) {
      aPhysLineRemoveCount++;
    }

    mLineMap.erase(mLineMap.begin(), mLineMap.begin() + aPhysLineRemoveCount);
    int const aSafePhysRemove = std::min(aPhysLineRemoveCount, static_cast<int>(mPhysicalLines.size()));
    mPhysicalLines.erase(mPhysicalLines.begin(), mPhysicalLines.begin() + aSafePhysRemove);

    // Offset the line map numbers
    int i = 0;
    for (i = 0; i < static_cast<int>(mLineMap.size()); i++) {
      mLineMap[i] -= aNumLinesToRemove;
    }

    // Move the hilited area
    for (i = 0; i < 2; i++) {
      mHiliteArea[i][1] -= aNumLinesToRemove;
      if (mHiliteArea[i][1] < 0) {
        mHiliteArea[i][0] = 0;
        mHiliteArea[i][1] = 0;
      }
    }

    mScrollbar->SetValue(mScrollbar->mValue - aNumLinesToRemove);
  }

  AddToPhysicalLines(static_cast<int>(mLogicalLines.size()) - 1, aLine);

  mScrollbar->SetMaxValue(mPhysicalLines.size());

  if (aAtBottom) {
    mScrollbar->GoToBottom();
  }

  MarkDirty();
}

bool TextWidget::SelectionReversed() {
  return ((mHiliteArea[1][1] < mHiliteArea[0][1]) ||
          ((mHiliteArea[1][1] == mHiliteArea[0][1]) && (mHiliteArea[1][0] < mHiliteArea[0][0])));
}

void TextWidget::GetSelectedIndices(int theLineIdx, int *theIndices) {
  if (theIndices == nullptr || theLineIdx < 0 || theLineIdx >= static_cast<int>(mPhysicalLines.size())) {
    if (theIndices != nullptr) {
      theIndices[0] = 0;
      theIndices[1] = 0;
    }
    return;
  }
  const bool aReversed = SelectionReversed();
  for (int aPosIdx = 0; aPosIdx < 2; aPosIdx++) {
    int aVal = 0;

    if (mHiliteArea[aPosIdx][1] < theLineIdx) {
      aVal = 0;
    } else if (mHiliteArea[aPosIdx][1] == theLineIdx) {
      aVal = std::clamp(mHiliteArea[aPosIdx][0], 0, static_cast<int>(mPhysicalLines[theLineIdx].length()));
    } else {
      aVal = static_cast<int>(mPhysicalLines[theLineIdx].length());
    }

    theIndices[aReversed ? 1 - aPosIdx : aPosIdx] = aVal;
  }
}

void TextWidget::Draw(Graphics *g) {
  g->SetColor(Color(255, 255, 255));
  g->FillRect(0, 0, mWidth, mHeight);

  Graphics aClipG(*g);
  aClipG.ClipRect(4, 4, mWidth - 8, mHeight - 8);

  aClipG.SetColor(Color(0, 0, 0));
  aClipG.SetFont(mFont);

  int const aFirstLine = std::max(0, static_cast<int>(mPosition));
  int const aLastLine = std::min(static_cast<int>(mPhysicalLines.size()) - 1, static_cast<int>(mPosition) + static_cast<int>(mPageSize) + 1);

  for (int i = aFirstLine; i <= aLastLine; i++) {
    int const aYPos = 4 + ((i - static_cast<int>(mPosition)) * mFont->GetHeight()) + mFont->GetAscent();
    std::string const aString = mPhysicalLines[i];

    std::array<int, 2> aHilitePos{};
    GetSelectedIndices(i, aHilitePos.data());
    DrawColorStringHilited(&aClipG, aString, 4, aYPos, aHilitePos[0], aHilitePos[1]);
  }
}

void TextWidget::ScrollPosition(int /*theId*/, double thePosition) {
  mPosition = thePosition;
  MarkDirty();
}

void TextWidget::GetTextIndexAt(int x, int y, int *thePosArray) {
  if (mFont == nullptr || mFont->GetHeight() <= 0 || mScrollbar == nullptr) {
    thePosArray[0] = 0;
    thePosArray[1] = 0;
    return;
  }
  int const aLineNum = static_cast<int>(mScrollbar->mValue + (y / static_cast<double>(mFont->GetHeight())));
  if (y < 0 || aLineNum < 0) {
    thePosArray[0] = 0;
    thePosArray[1] = 0;
  } else if (aLineNum < static_cast<int>(mPhysicalLines.size())) {
    thePosArray[0] = GetStringIndex(mPhysicalLines[aLineNum], x);
    thePosArray[1] = aLineNum;
  } else {
    if (!mPhysicalLines.empty()) {
      thePosArray[0] = static_cast<int>(mPhysicalLines.back().size());
      thePosArray[1] = static_cast<int>(mPhysicalLines.size()) - 1;
    } else {
      thePosArray[0] = 0;
      thePosArray[1] = 0;
    }
  }
}

void TextWidget::MouseDown(int x, int y, int theClickCount) {
  Widget::MouseDown(x, y, theClickCount);

  GetTextIndexAt(x - 4, y - 4, mHiliteArea[0].data());
  mHiliteArea[1][0] = mHiliteArea[0][0];
  mHiliteArea[1][1] = mHiliteArea[0][1];
  MarkDirty();
}

void TextWidget::MouseDrag(int x, int y) {
  Widget::MouseDrag(x, y);

  GetTextIndexAt(x - 4, y - 4, mHiliteArea[1].data());
  MarkDirty();
}

std::string TextWidget::GetSelection() {
  if (mPhysicalLines.empty()) {
    return "";
  }
  std::string aSelString;
  std::array<int, 2> aSelIndices{};
  bool aFirst = true;

  bool const aReverse = SelectionReversed();
  int const aStartLine = std::clamp(mHiliteArea[aReverse ? 1 : 0][1], 0, static_cast<int>(mPhysicalLines.size()) - 1);
  int const aEndLine = std::clamp(mHiliteArea[aReverse ? 0 : 1][1], 0, static_cast<int>(mPhysicalLines.size()) - 1);
  for (int aLineNum = aStartLine; aLineNum <= aEndLine; aLineNum++) {
    std::string aString = mPhysicalLines[aLineNum];

    GetSelectedIndices(aLineNum, aSelIndices.data());
    int const aStartCol = std::clamp(aSelIndices[0], 0, static_cast<int>(aString.length()));
    int const aEndCol = std::clamp(aSelIndices[1], 0, static_cast<int>(aString.length()));

    if (!aFirst) {
      aSelString += '\n';
    }

    for (int aStrIdx = aStartCol; aStrIdx < aEndCol; aStrIdx++) {
      const char aChar = aString[aStrIdx];
      if (static_cast<unsigned char>(aChar) != 0xFF) {
        aSelString += aChar;
      } else {
        aStrIdx += 3;
      }
    }

    aFirst = false;
  }

  return aSelString;
}

void TextWidget::KeyDown(KeyCode theKey) {
}
