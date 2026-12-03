#include "ListWidget.hpp"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <limits>
#include <string>
#include <utility>
#include <vector>

#include "Color.hpp"
#include "Font.hpp"
#include "ListListener.hpp"
#include "ScrollbarWidget.hpp"
#include "SexyAppBase.hpp"
#include "WidgetManager.hpp"

using namespace Sexy;

static constexpr auto INITIAL_LIST_WIDGET_COLORS = std::to_array<std::array<int, 3>>({
    {255, 255, 255},
    {255, 255, 255},
    {0, 0, 0},
    {0, 192, 0},
    {0, 0, 128},
    {255, 255, 255},
});

ListWidget::ListWidget(int theId, Font *theFont, ListListener *theListListener) {
  if (theFont != nullptr) {
    mItemHeight = theFont->GetHeight();
  } else {
    mItemHeight = -1;
  }

  SetColors(INITIAL_LIST_WIDGET_COLORS);

  mId = theId;
  mFont = theFont;
  mListListener = theListListener;
}

void ListWidget::RemovedFromManager(WidgetManager *theManager) {
  Widget::RemovedFromManager(theManager);
  if (mListListener) {
    mListListener->ListClosed(mId);
  }
}

std::string ListWidget::GetSortKey(int theIdx) {
  if (theIdx < 0 || theIdx >= static_cast<int>(mLines.size())) {
    return "";
  }

  std::string aString = mLines[theIdx];

  while (aString.length() < static_cast<uint32_t>(mMaxNumericPlaces)) {
    aString.insert(aString.begin(), '0');
  }

  if (mSortFromChild) {
    return mChild->GetSortKey(theIdx) + aString;
  }
  if (mChild == nullptr) {
    return aString;
  }
  return aString + mChild->GetSortKey(theIdx);

  return "";
}

void ListWidget::Sort(bool theAscending) {
  int const aCount = static_cast<int>(mLines.size());
  std::vector<int> aMap(aCount);
  std::vector<std::string> aKeys(aCount);

  for (int i = 0; i < aCount; i++) {
    aMap[i] = i;
    aKeys[i] = GetSortKey(i);
  }

  std::ranges::stable_sort(aMap, [&](int a, int b) {
    int const aComp = aKeys[a].compare(aKeys[b]);
    return theAscending ? (aComp < 0) : (aComp > 0);
  });

  ListWidget *aListWidget = this;
  while (aListWidget->mParent != nullptr) {
    aListWidget = aListWidget->mParent;
  }

  while (aListWidget != nullptr) {
    std::vector<std::string> aNewLines;
    ColorVector aNewLineColors;
    aNewLines.reserve(aCount);
    aNewLineColors.reserve(aCount);

    for (int i = 0; i < aCount; i++) {
      const int aIdx = aMap[i];
      aNewLines.push_back(aIdx < static_cast<int>(aListWidget->mLines.size()) ? std::move(aListWidget->mLines[aIdx]) : std::string{});
      aNewLineColors.push_back(aIdx < static_cast<int>(aListWidget->mLineColors.size()) ? aListWidget->mLineColors[aIdx] : mColors[COLOR_TEXT]);
    }

    aListWidget->mLines = std::move(aNewLines);
    aListWidget->mLineColors = std::move(aNewLineColors);

    aListWidget->MarkDirty();

    aListWidget = aListWidget->mChild;
  }
}

std::string ListWidget::GetStringAt(int theIdx) {
  if (theIdx < 0 || theIdx >= static_cast<int>(mLines.size())) {
    return {};
  }
  return mLines[theIdx];
}

void ListWidget::Resize(int theX, int theY, int theWidth, int theHeight) {
  Widget::Resize(theX, theY, theWidth, theHeight);

  double aPageSize = 1;
  int const anItemHeight = (mItemHeight != -1) ? mItemHeight : mFont->GetHeight();

  if (mHeight > anItemHeight + 8) {
    aPageSize = (mHeight - 8.0) / anItemHeight;
  }

  mPageSize = aPageSize;

  if (mScrollbar != nullptr) {
    mScrollbar->SetPageSize(aPageSize);
  }
}

int ListWidget::AddLine(const std::string &theLine, bool theAlphabetical) {
  if (GetLineCount() == std::numeric_limits<int>::max()) {
    return -1;
  }

  int anIdx = -1;
  bool aInserted = false;

  if (theAlphabetical) {
    for (int i = 0; i < static_cast<int>(mLines.size()); i++) {
      if (strcmp(theLine.c_str(), mLines[i].c_str()) < 0) {
        anIdx = i;

        ListWidget *aListWidget = this;

        while (aListWidget->mParent != nullptr) {
          aListWidget = aListWidget->mParent;
        }

        while (aListWidget != nullptr) {
          const size_t aLinePos = std::min(static_cast<size_t>(i), aListWidget->mLines.size());
          const size_t aColorPos = std::min(static_cast<size_t>(i), aListWidget->mLineColors.size());
          if (aListWidget == this) {
            aListWidget->mLines.insert(aListWidget->mLines.begin() + static_cast<ptrdiff_t>(aLinePos), theLine);
          } else {
            aListWidget->mLines.insert(aListWidget->mLines.begin() + static_cast<ptrdiff_t>(aLinePos), "-");
          }

          aListWidget->mLineColors.insert(aListWidget->mLineColors.begin() + static_cast<ptrdiff_t>(aColorPos), mColors[COLOR_TEXT]);
          aListWidget->MarkDirty();

          aListWidget = aListWidget->mChild;
        }

        aInserted = true;
        break;
      }
    }
  }

  if (!aInserted) {
    anIdx = GetLineCount();

    ListWidget *aListWidget = this;

    while (aListWidget->mParent != nullptr) {
      aListWidget = aListWidget->mParent;
    }

    while (aListWidget != nullptr) {
      if (aListWidget == this) {
        aListWidget->mLines.push_back(theLine);
      } else {
        aListWidget->mLines.emplace_back("-");
      }

      aListWidget->mLineColors.push_back(mColors[COLOR_TEXT]);
      aListWidget->MarkDirty();

      aListWidget = aListWidget->mChild;
    }
  }

  if (mScrollbar != nullptr) {
    mScrollbar->SetMaxValue(mLines.size());
  }

  return anIdx;
}

void ListWidget::SetLine(int theIdx, const std::string &theString) {
  if (theIdx < 0 || theIdx >= static_cast<int>(mLines.size())) {
    return;
  }
  mLines[theIdx] = theString;
  MarkDirty();
}

int ListWidget::GetLineCount() {
  return static_cast<int>(std::min(mLines.size(), static_cast<size_t>(std::numeric_limits<int>::max())));
}

int ListWidget::GetLineIdx(const std::string &theLine) {
  for (int i = 0; i < GetLineCount(); ++i) {
    if (strcmp(mLines[i].c_str(), theLine.c_str()) == 0) {
      return i;
    }
  }

  return -1;
}

void ListWidget::SetColor(const std::string &theLine, const Color &theColor) {
  int const anIdx = GetLineIdx(theLine);
  SetLineColor(anIdx, theColor);
}

void ListWidget::SetColor(int theIdx, const Color &theColor) {
  Widget::SetColor(theIdx, theColor);
}

void ListWidget::SetLineColor(int theIdx, const Color &theColor) {
  if ((theIdx >= 0) && (theIdx < static_cast<int>(mLines.size()))) {
    ListWidget *aListWidget = this;

    while (aListWidget->mParent != nullptr) {
      aListWidget = aListWidget->mParent;
    }

    while (aListWidget != nullptr) {
      if (theIdx < static_cast<int>(aListWidget->mLineColors.size())) {
        aListWidget->mLineColors[theIdx] = theColor;
      }
      aListWidget->MarkDirty();

      aListWidget = aListWidget->mChild;
    }
  }
}

void ListWidget::RemoveLine(int theIdx) {
  if (theIdx >= 0 && theIdx < static_cast<int>(mLines.size())) {
    ListWidget *aListWidget = this;

    while (aListWidget->mParent != nullptr) {
      aListWidget = aListWidget->mParent;
    }

    while (aListWidget != nullptr) {
      if (theIdx < static_cast<int>(aListWidget->mLines.size())) {
        aListWidget->mLines.erase(aListWidget->mLines.begin() + theIdx);
      }
      if (theIdx < static_cast<int>(aListWidget->mLineColors.size())) {
        aListWidget->mLineColors.erase(aListWidget->mLineColors.begin() + theIdx);
      }

      aListWidget->MarkDirty();
      aListWidget = aListWidget->mChild;
    }
  }

  if (mScrollbar != nullptr) {
    mScrollbar->SetMaxValue(mLines.size());
  }
}

void ListWidget::RemoveAll() {
  ListWidget *aListWidget = this;

  while (aListWidget->mParent != nullptr) {
    aListWidget = aListWidget->mParent;
  }

  while (aListWidget != nullptr) {
    aListWidget->mLines.clear();
    aListWidget->mLineColors.clear();
    aListWidget->mSelectIdx = -1;
    aListWidget->mHiliteIdx = -1;

    aListWidget->MarkDirty();
    aListWidget = aListWidget->mChild;
  }

  if (mScrollbar != nullptr) {
    mScrollbar->SetMaxValue(mLines.size());
  }
}

int ListWidget::GetOptimalWidth() {
  int aMaxWidth = 0;

  for (const auto &aLine : mLines) {
    aMaxWidth = std::max(aMaxWidth, mFont->StringWidth(aLine));
  }

  return aMaxWidth + 16;
}

int ListWidget::GetOptimalHeight() {
  int const anItemHeight = (mItemHeight != -1) ? mItemHeight : mFont->GetHeight();

  const int64_t aHeight = static_cast<int64_t>(anItemHeight) * GetLineCount() + 8;
  return static_cast<int>(std::clamp(aHeight, static_cast<int64_t>(std::numeric_limits<int>::min()),
                                     static_cast<int64_t>(std::numeric_limits<int>::max())));
}

void ListWidget::OrderInManagerChanged() {
  Widget::OrderInManagerChanged();

  if (mChild != nullptr) {
    mWidgetManager->PutInfront(mChild, this);
  }
  if (mScrollbar != nullptr) {
    mWidgetManager->PutInfront(mScrollbar, this);
  }
}

void ListWidget::Draw(Graphics *g) {
  g->SetColor(mColors[COLOR_BKG]);
  g->FillRect(0, 0, mWidth, mHeight);

  Graphics aClipG(*g);
  aClipG.ClipRect(4, 4, mWidth - 8, mHeight - 8);

  Graphics aSelectClipG(*g);
  aSelectClipG.ClipRect(0, 4, mWidth, mHeight - 8);

  aClipG.SetFont(mFont);

  int const aFirstLine = std::max(0, static_cast<int>(mPosition));
  int const aLastLine = std::min(static_cast<int>(mLines.size()) - 1, static_cast<int>(mPosition) + static_cast<int>(mPageSize) + 1);

  int anItemHeight = 0;
  int anItemOffset = 0;
  if (mItemHeight != -1) {
    anItemHeight = mItemHeight;
    anItemOffset = (anItemHeight - mFont->GetHeight()) / 2;
  } else {
    anItemHeight = mFont->GetHeight();
    anItemOffset = 0;
  }

  for (int i = aFirstLine; i <= aLastLine; i++) {
    int const aDrawY = 4 + static_cast<int>((i - mPosition) * anItemHeight);

    if (i == mSelectIdx || (i == mHiliteIdx && mDrawSelectWhenHilited)) {
      aSelectClipG.SetColor(mColors[COLOR_SELECT]);
      aSelectClipG.FillRect(0, aDrawY, mWidth, anItemHeight);
    }

    if (i == mHiliteIdx) {
      aClipG.SetColor(mColors[COLOR_HILITE]);
    } else if ((i == mSelectIdx) && (mColors.size() > COLOR_SELECT_TEXT)) {
      aClipG.SetColor(mColors[COLOR_SELECT_TEXT]);
    } else if (i < static_cast<int>(mLineColors.size())) {
      aClipG.SetColor(mLineColors[i]);
    } else {
      aClipG.SetColor(mColors[COLOR_TEXT]);
    }

    std::string const aString = mLines[i];
    int aFontX = 0;
    switch (mJustify) {
    case JUSTIFY_LEFT:
      aFontX = 4;
      break;
    case JUSTIFY_CENTER:
      aFontX = (mWidth - mFont->StringWidth(aString)) / 2;
      break;
    default:
      aFontX = mWidth - mFont->StringWidth(aString) - 4;
      break;
    }

    aClipG.DrawString(aString, aFontX, aDrawY + mFont->GetAscent() + anItemOffset);
  }

  if (mDrawOutline) {
    g->SetColor(mColors[COLOR_OUTLINE]);
    g->DrawRect(0, 0, mWidth - 1, mHeight - 1);
  }
}

void ListWidget::ScrollPosition(int theId, double thePosition) {
  if (mChild != nullptr) {
    mChild->ScrollPosition(theId, thePosition);
  }

  mPosition = thePosition;
  MarkDirty();
}

void ListWidget::SetHilite(int theHiliteIdx, bool theNotifyListener) {
  int const anOldIdx = mHiliteIdx;
  mHiliteIdx = theHiliteIdx;
  if (anOldIdx != mHiliteIdx && theNotifyListener && mListListener != nullptr) {
    mListListener->ListHiliteChanged(mId, anOldIdx, mHiliteIdx);
  }
}

void ListWidget::MouseMove(int /*x*/, int y) {
  int const anItemHeight = (mItemHeight != -1) ? mItemHeight : mFont->GetHeight();

  int aNewHilite = static_cast<int>(((y - 4) / static_cast<double>(anItemHeight)) + mPosition);
  if ((aNewHilite < 0) || (aNewHilite >= static_cast<int>(mLines.size()))) {
    aNewHilite = -1;
  }

  if (aNewHilite != mHiliteIdx) {
    ListWidget *aListWidget = this;

    while (aListWidget->mParent != nullptr) {
      aListWidget = aListWidget->mParent;
    }

    while (aListWidget != nullptr) {
      aListWidget->SetHilite(aNewHilite, true);
      aListWidget->MarkDirty();
      aListWidget = aListWidget->mChild;
    }

    if (mHiliteIdx == -1 || !mDoFingerWhenHilited) {
      mWidgetManager->mApp->SetCursor(CURSOR_POINTER);
    } else {
      mWidgetManager->mApp->SetCursor(CURSOR_HAND);
    }
  }
}

void ListWidget::MouseDown(int /*x*/, int /*y*/, int /*theBtnNum*/, int theClickCount) {
  if ((mHiliteIdx != -1) && (mListListener != nullptr)) {
    mListListener->ListClicked(mId, mHiliteIdx, theClickCount);
  }
}

void ListWidget::MouseLeave() {
  ListWidget *aListWidget = this;

  while (aListWidget->mParent != nullptr) {
    aListWidget = aListWidget->mParent;
  }

  while (aListWidget != nullptr) {
    aListWidget->SetHilite(-1, true);
    aListWidget->MarkDirty();
    aListWidget = aListWidget->mChild;
  }

  mWidgetManager->mApp->SetCursor(CURSOR_POINTER);
}

void ListWidget::SetSelect(int theSelectIdx) {
  ListWidget *aListWidget = this;

  while (aListWidget->mParent != nullptr) {
    aListWidget = aListWidget->mParent;
  }

  while (aListWidget != nullptr) {
    aListWidget->mSelectIdx = theSelectIdx;
    aListWidget->MarkDirty();
    aListWidget = aListWidget->mChild;
  }
}

void ListWidget::MouseWheel(int theDelta) {
  if (mScrollbar != nullptr) {
    int const aScrollAmount = 5;
    if (theDelta > 0) {
      mScrollbar->SetValue(mScrollbar->mValue - aScrollAmount);
    } else if (theDelta < 0) {
      mScrollbar->SetValue(mScrollbar->mValue + aScrollAmount);
    }
  }
}
