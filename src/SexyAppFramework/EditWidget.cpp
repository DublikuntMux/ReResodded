#include "EditWidget.hpp"

#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdlib>
#include <limits>
#include <memory>
#include <string>
#include <utility>

#include "Common.hpp"
#include "EditListener.hpp"
#include "KeyCodes.hpp"
#include "SexyAppBase.hpp"
#include "SysFont.hpp"
#include "WidgetManager.hpp"

using namespace Sexy;

static constexpr auto EDIT_WIDGET_COLORS = std::to_array<std::array<int, 3>>({
    {255, 255, 255},
    {0, 0, 0},
    {0, 0, 0},
    {0, 0, 0},
    {255, 255, 255},
});

EditWidget::EditWidget(int theId, EditListener *theEditListener)
    : mId(theId), mEditListener(theEditListener) {
  SetColors(EDIT_WIDGET_COLORS);
}

void EditWidget::ClearWidthCheckFonts() {
  mWidthCheckList.clear();
}

void EditWidget::AddWidthCheckFont(Font *theFont, int theMaxPixels) {
  mWidthCheckList.emplace_back();
  WidthCheck &aCheck = mWidthCheckList.back();
  aCheck.mWidth = theMaxPixels;
  aCheck.mFont = theFont->Duplicate();
}

void EditWidget::SetText(const std::string &theText, bool theLeftPosToZero) {
  if (theText.size() > static_cast<size_t>(std::numeric_limits<int>::max())) {
    return;
  }
  mString = theText;
  mCursorPos = static_cast<int>(mString.length());
  mHilitePos = 0;
  if (theLeftPosToZero) {
    mLeftPos = 0;
  } else {
    FocusCursor(true);
  }

  MarkDirty();
}

std::string &EditWidget::GetDisplayString() {
  if (mPasswordChar == 0) {
    return mString;
  }

  if (mPasswordDisplayString.size() != mString.size()) {
    const auto aMaskChar = mPasswordChar <= 0x7Fu ? static_cast<char>(mPasswordChar) : '*';
    mPasswordDisplayString.assign(mString.size(), aMaskChar);
  }

  return mPasswordDisplayString;
}

bool EditWidget::WantsFocus() {
  return true;
}

void EditWidget::Resize(int theX, int theY, int theWidth, int theHeight) {
  Widget::Resize(theX, theY, theWidth, theHeight);

  FocusCursor(false);
}

void EditWidget::SetFont(Font *theFont, Font *theWidthCheckFont) {
  mFont.reset();
  mFont = theFont->Duplicate();

  ClearWidthCheckFonts();
  if (theWidthCheckFont != nullptr) {
    AddWidthCheckFont(theWidthCheckFont);
  }
}

void EditWidget::Draw(Graphics *g) // Already translated
{
  if (mFont == nullptr) {
    mFont = std::make_unique<SysFont>(mWidgetManager->mApp, "Arial Unicode MS", 10, false);
  }

  std::string const &aString = GetDisplayString();

  g->SetColor(mColors[COLOR_BKG]);
  g->FillRect(0, 0, mWidth, mHeight);

  for (int i = 0; i < 2; i++) {
    Graphics aClipG(*g);
    aClipG.SetFont(mFont.get());

    if (i == 1) {
      int aCursorX =
          mFont->StringWidth(aString.substr(0, mCursorPos)) - mFont->StringWidth(aString.substr(0, mLeftPos));
      int aHiliteX = aCursorX + 2;
      if ((mHilitePos != -1) && (mCursorPos != mHilitePos)) {
        aHiliteX =
            mFont->StringWidth(aString.substr(0, mHilitePos)) - mFont->StringWidth(aString.substr(0, mLeftPos));
      }

      if (!mShowingCursor) {
        aCursorX += 2;
      }

      aCursorX = std::min(std::max(0, aCursorX), mWidth - 8);
      aHiliteX = std::min(std::max(0, aHiliteX), mWidth - 8);

      aClipG.ClipRect(4 + std::min(aCursorX, aHiliteX),
                      (mHeight - mFont->GetHeight()) / 2,
                      abs(aHiliteX - aCursorX),
                      mFont->GetHeight());
    } else {
      aClipG.ClipRect(4, 0, mWidth - 8, mHeight);
    }

    bool const aHasfocus = mHasFocus || mDrawSelOverride;
    if (i == 1 && aHasfocus) {
      aClipG.SetColor(mColors[COLOR_HILITE]);
      aClipG.FillRect(0, 0, mWidth, mHeight);
    }

    if (i == 0 || !aHasfocus) {
      aClipG.SetColor(mColors[COLOR_TEXT]);
    } else {
      aClipG.SetColor(mColors[COLOR_HILITE_TEXT]);
    }
    int const aSafeLeftPos = std::clamp(mLeftPos, 0, static_cast<int>(aString.length()));
    aClipG.DrawString(aString.substr(aSafeLeftPos), 4, (mHeight - mFont->GetHeight()) / 2 + mFont->GetAscent());
  }

  g->SetColor(mColors[COLOR_OUTLINE]);
  g->DrawRect(0, 0, mWidth - 1, mHeight - 1);
}

void EditWidget::UpdateCaretPos() {
}

void EditWidget::GotFocus() {
  Widget::GotFocus();
  if (mWidgetManager && mWidgetManager->mApp->mTabletPC) {
    UpdateCaretPos();
  }

  mShowingCursor = true;
  mBlinkAcc = 0;
  MarkDirty();
}

void EditWidget::LostFocus() {
  Widget::LostFocus();

  if (mWidgetManager && mWidgetManager->mApp->mTabletPC) {
  }

  mShowingCursor = false;
  MarkDirty();
}

void EditWidget::Update() {
  Widget::Update();

  if (mHasFocus) {
    if (mWidgetManager->mApp->mTabletPC) {
      UpdateCaretPos();
    }

    if (++mBlinkAcc > mBlinkDelay) {
      MarkDirty();
      mBlinkAcc = 0;
      mShowingCursor = !mShowingCursor;
    }
  }
}

void EditWidget::EnforceMaxPixels() {
  if (mFont == nullptr || (mMaxPixels <= 0 && mWidthCheckList.empty())) { // no width checking in effect
    return;
  }

  if (mWidthCheckList.empty()) {
    while (!mString.empty() && mFont->StringWidth(mString) > mMaxPixels) {
      mString = mString.substr(0, mString.length() - 1);
    }

    return;
  }

  for (auto &anItr : mWidthCheckList) {
    if (anItr.mFont == nullptr) {
      continue;
    }
    int aWidth = anItr.mWidth;
    if (aWidth <= 0) {
      aWidth = mMaxPixels;
      if (aWidth <= 0) {
        continue;
      }
    }

    while (!mString.empty() && anItr.mFont->StringWidth(mString) > aWidth) {
      mString = mString.substr(0, mString.length() - 1);
    }
  }
}

bool EditWidget::IsPartOfWord(SexyChar /*theChar*/) {
  return true; // std::string::isValid(theChar);
}

// The control characters that a key press sends for Ctrl+letter.
constexpr SexyChar CHAR_COPY = 3;
constexpr SexyChar CHAR_PASTE = 22;
constexpr SexyChar CHAR_CUT = 24;
constexpr SexyChar CHAR_UNDO = 26;

bool EditWidget::HasSelection() const {
  return mHilitePos != -1 && mHilitePos != mCursorPos;
}

// Replaces the selection and leaves the cursor in front of the new text.
void EditWidget::ReplaceSelection(const std::string &theText) {
  int const aSelStart = std::min(mCursorPos, mHilitePos);
  int const aSelEnd = std::max(mCursorPos, mHilitePos);
  mString = mString.substr(0, aSelStart) + theText + mString.substr(aSelEnd);
  mCursorPos = aSelStart;
  mHilitePos = -1;
}

void EditWidget::CopySelection() {
  int const aSelStart = std::min(mCursorPos, mHilitePos);
  int const aSelLen = abs(mHilitePos - mCursorPos);
  mWidgetManager->mApp->CopyToClipboard(GetDisplayString().substr(aSelStart, aSelLen));
}

// Returns the first line of the text without characters that can't be typed here.
std::string EditWidget::FilterPastedText(const std::string &theText) const {
  std::string aText;
  for (auto anItr = theText.begin(); anItr != theText.end();) {
    uint32_t const aCodepoint = utf8::next(anItr, theText.end());
    if (aCodepoint == '\r' || aCodepoint == '\n') {
      break;
    }

    if (mFont->CharWidth(aCodepoint) != 0 && mEditListener->AllowChar(mId, aCodepoint)) {
      utf8::append(aCodepoint, aText);
    }
  }
  return aText;
}

// Returns whether the clipboard had anything to paste.
bool EditWidget::Paste() {
  std::string const aClipboard = SexyAppBase::GetClipboard();
  if (aClipboard.empty()) {
    return false;
  }

  std::string const aText = FilterPastedText(aClipboard);
  if (aText.size() > static_cast<size_t>(std::numeric_limits<int>::max()) - mString.size()) {
    return false;
  }
  if (mHilitePos == -1) {
    mString.insert(mCursorPos, aText);
  } else {
    ReplaceSelection(aText);
  }

  mCursorPos += static_cast<int>(aText.length());
  return true;
}

void EditWidget::Undo() {
  mLastModifyIdx = -1;
  std::swap(mString, mUndoString);
  std::swap(mCursorPos, mUndoCursor);
  std::swap(mHilitePos, mUndoHilitePos);
}

void EditWidget::MoveCursorLeft(bool theShiftDown, bool theControlDown) {
  if (theControlDown) {
    // Get to a word
    while ((mCursorPos > 0) && (!IsPartOfWord(mString[mCursorPos - 1]))) {
      mCursorPos--;
    }

    // Go beyond the word
    while ((mCursorPos > 0) && IsPartOfWord(mString[mCursorPos - 1])) {
      mCursorPos--;
    }
  } else if (theShiftDown || mHilitePos == -1) {
    mCursorPos--;
  } else {
    mCursorPos = std::min(mCursorPos, mHilitePos);
  }
}

void EditWidget::MoveCursorRight(bool theShiftDown, bool theControlDown) {
  if (theControlDown) {
    const int aLast = static_cast<int>(mString.length()) - 1;

    // Get to whitespace
    while (mCursorPos < aLast && IsPartOfWord(mString[mCursorPos + 1])) {
      mCursorPos++;
    }

    // Go beyond the whitespace
    while (mCursorPos < aLast && !IsPartOfWord(mString[mCursorPos + 1])) {
      mCursorPos++;
    }
  }

  if (theShiftDown || mHilitePos == -1) {
    mCursorPos++;
  } else {
    mCursorPos = std::max(mCursorPos, mHilitePos);
  }
}

// Deletes the selection or a character. Returns whether the change can be undone by itself.
bool EditWidget::DeleteText(bool theBackward) {
  if (mString.empty()) {
    return false;
  }

  if (HasSelection()) {
    ReplaceSelection("");
    return true;
  }

  if (theBackward) {
    if (mCursorPos > 0) {
      mString.erase(mCursorPos - 1, 1);
    }
    mCursorPos--;
    mHilitePos = -1;

    bool const aBigChange = mCursorPos != mLastModifyIdx;
    mLastModifyIdx = mCursorPos - 1;
    return aBigChange;
  }

  if (mCursorPos < static_cast<int>(mString.length())) {
    mString.erase(mCursorPos, 1);
  }

  bool const aBigChange = mCursorPos != mLastModifyIdx;
  mLastModifyIdx = mCursorPos;
  return aBigChange;
}

// Types a character over the selection or at the cursor. Returns whether the change can be undone by itself.
bool EditWidget::TypeChar(SexyChar /*theChar*/, const std::string &theCharString) {
  if (theCharString.size() > static_cast<size_t>(std::numeric_limits<int>::max()) - mString.size()) {
    return false;
  }
  const int aLen = static_cast<int>(mString.length());
  mCursorPos = std::clamp(mCursorPos, 0, aLen);
  if (mHilitePos != -1) {
    mHilitePos = std::clamp(mHilitePos, 0, aLen);
  }

  bool aBigChange = true;
  if (HasSelection()) {
    ReplaceSelection(theCharString);
  } else {
    mString.insert(mCursorPos, theCharString);
    aBigChange = mCursorPos != mLastModifyIdx + 1;
    mLastModifyIdx = mCursorPos;
    mHilitePos = -1;
  }

  mCursorPos += static_cast<int>(theCharString.size());
  FocusCursor(false);
  return aBigChange;
}

void EditWidget::ProcessKey(KeyCode theKey, SexyChar theChar) {
  bool const aShiftDown = mWidgetManager->mKeyDown[static_cast<int>(KeyCode::KEYCODE_SHIFT)];
  bool const aControlDown = mWidgetManager->mKeyDown[static_cast<int>(KeyCode::KEYCODE_CONTROL)];

  if ((theKey == KeyCode::KEYCODE_SHIFT) || (theKey == KeyCode::KEYCODE_CONTROL)) {
    return;
  }

  bool aBigChange = false;
  bool aRemoveHilite = !aShiftDown;

  if (aShiftDown && (mHilitePos == -1)) {
    mHilitePos = mCursorPos;
  }

  std::string const anOldString = mString;
  int const anOldCursorPos = mCursorPos;
  int const anOldHilitePos = mHilitePos;
  if (theChar == CHAR_COPY || theChar == CHAR_CUT) {
    if (HasSelection()) {
      CopySelection();
      if (theChar == CHAR_COPY) {
        aRemoveHilite = false;
      } else {
        ReplaceSelection("");
        aBigChange = true;
      }
    }
  } else if (theChar == CHAR_PASTE) {
    aBigChange = Paste();
  } else if (theChar == CHAR_UNDO) {
    Undo();
    aRemoveHilite = false;
  } else if (theKey == KeyCode::KEYCODE_LEFT) {
    MoveCursorLeft(aShiftDown, aControlDown);
  } else if (theKey == KeyCode::KEYCODE_RIGHT) {
    MoveCursorRight(aShiftDown, aControlDown);
  } else if (theKey == KeyCode::KEYCODE_BACK || theKey == KeyCode::KEYCODE_DELETE) {
    aBigChange = DeleteText(theKey == KeyCode::KEYCODE_BACK);
  } else if (theKey == KeyCode::KEYCODE_HOME) {
    mCursorPos = 0;
  } else if (theKey == KeyCode::KEYCODE_END) {
    mCursorPos = static_cast<int>(mString.length());
  } else if (theKey == KeyCode::KEYCODE_RETURN) {
    mEditListener->EditWidgetText(mId, mString);
  } else {
    std::string aCharString;
    utf8::append(theChar, aCharString);

    if ((mFont->StringWidth(aCharString) > 0) && mEditListener->AllowChar(mId, theChar)) {
      aBigChange = TypeChar(theChar, aCharString);
    } else {
      aRemoveHilite = false;
    }
  }

  FinishEdit(anOldString, anOldCursorPos, anOldHilitePos, aBigChange, aRemoveHilite);
}

// Enforces the limits of the text after a key press and lets the listener reject it.
void EditWidget::FinishEdit(const std::string &theOldString, int theOldCursorPos, int theOldHilitePos, bool theBigChange, bool theRemoveHilite) {
  if ((mMaxChars != -1) && (static_cast<int>(mString.length()) > mMaxChars)) {
    mString = mString.substr(0, mMaxChars);
  }

  EnforceMaxPixels();

  mCursorPos = std::clamp(mCursorPos, 0, static_cast<int>(mString.length()));
  if (theOldCursorPos != mCursorPos) {
    mBlinkAcc = 0;
    mShowingCursor = true;
  }

  FocusCursor(true);

  if (theRemoveHilite || mHilitePos == mCursorPos) {
    mHilitePos = -1;
  }

  if (!mEditListener->AllowText(mId, mString)) {
    mString = theOldString;
    mCursorPos = theOldCursorPos;
    mHilitePos = theOldHilitePos;
  } else if (theBigChange) {
    mUndoString = theOldString;
    mUndoCursor = theOldCursorPos;
    mUndoHilitePos = theOldHilitePos;
  }

  MarkDirty();
}

void EditWidget::KeyDown(KeyCode theKey) {
  if (((static_cast<int>(theKey) < 'A') || (static_cast<int>(theKey) > 'Z')) && mEditListener->AllowKey(mId, theKey)) {
    ProcessKey(theKey, 0);
  }

  Widget::KeyDown(theKey);
}

void EditWidget::KeyChar(SexyChar theChar) {
  ProcessKey(KeyCode::KEYCODE_UNKNOWN, theChar);

  Widget::KeyChar(theChar);
}

int EditWidget::GetCharAt(int x, int /*y*/) {
  int aPos = 0;

  std::string const &aString = GetDisplayString();

  for (int i = mLeftPos; i < static_cast<int>(aString.length()); i++) {
    std::string const aLoSubStr = aString.substr(mLeftPos, i - mLeftPos);
    std::string const aHiSubStr = aString.substr(mLeftPos, i - mLeftPos + 1);

    int const aLoLen = mFont->StringWidth(aLoSubStr);
    int const aHiLen = mFont->StringWidth(aHiSubStr);
    if (x >= (aLoLen + aHiLen) / 2 + 5) {
      aPos = i + 1;
    }
  }

  return aPos;
}

void EditWidget::FocusCursor(bool theBigJump) {
  while (mCursorPos < mLeftPos) {
    if (theBigJump) {
      mLeftPos = std::max(0, mLeftPos - 10);
    } else {
      mLeftPos = std::max(0, mLeftPos - 1);
    }
    MarkDirty();
  }

  if (mFont != nullptr) {
    std::string const &aString = GetDisplayString();
    int const aMaxLeft = std::max(0, static_cast<int>(mString.length()) - 1);
    while ((mWidth - 8 > 0) && (mLeftPos < aMaxLeft) && (mLeftPos < mCursorPos) &&
           (mFont->StringWidth(aString.substr(0, mCursorPos)) - mFont->StringWidth(aString.substr(0, mLeftPos)) >=
            mWidth - 8)) {
      int const aPrevLeftPos = mLeftPos;
      if (theBigJump) {
        mLeftPos = std::min(mLeftPos + 10, aMaxLeft);
      } else {
        mLeftPos = std::min(mLeftPos + 1, aMaxLeft);
      }

      if (mLeftPos == aPrevLeftPos) {
        break;
      }

      MarkDirty();
    }
  }
}

void EditWidget::MouseDown(int x, int y, int theBtnNum, int theClickCount) {
  Widget::MouseDown(x, y, theBtnNum, theClickCount);

  mHilitePos = -1;
  mCursorPos = GetCharAt(x, y);

  if (theClickCount > 1) {
    mHadDoubleClick = true;
    HiliteWord();
  }

  MarkDirty();

  FocusCursor(false);
}

void EditWidget::MouseUp(int x, int y, int theBtnNum, int theClickCount) {
  Widget::MouseUp(x, y, theBtnNum, theClickCount);
  if (mHilitePos == mCursorPos) {
    mHilitePos = -1;
  }

  if (mHadDoubleClick) {
    mHilitePos = -1;
    mCursorPos = GetCharAt(x, y);

    mHadDoubleClick = false;
    HiliteWord();
  }

  MarkDirty();
}

void EditWidget::HiliteWord() {
  std::string &aString = GetDisplayString();

  if (mCursorPos < static_cast<int>(aString.length())) {
    // Find first space before word
    mHilitePos = mCursorPos;
    while ((mHilitePos > 0) && IsPartOfWord(aString[mHilitePos - 1])) {
      mHilitePos--;
    }

    // Find first space after word
    while ((mCursorPos < static_cast<int>(aString.length()) - 1) && IsPartOfWord(aString[mCursorPos + 1])) {
      mCursorPos++;
    }
    if (mCursorPos < static_cast<int>(aString.length())) {
      mCursorPos++;
    }
  }
}

void EditWidget::MouseDrag(int x, int y) {
  Widget::MouseDrag(x, y);

  if (mHilitePos == -1) {
    mHilitePos = mCursorPos;
  }

  mCursorPos = GetCharAt(x, y);
  MarkDirty();

  FocusCursor(false);
}

void EditWidget::MouseEnter() {
  Widget::MouseEnter();

  mWidgetManager->mApp->SetCursor(CURSOR_TEXT);
}

void EditWidget::MouseLeave() {
  Widget::MouseLeave();

  mWidgetManager->mApp->SetCursor(CURSOR_POINTER);
}

void EditWidget::MarkDirty() {
  if (mColors[COLOR_BKG].mAlpha != 255) {
    Widget::MarkDirtyFull();
  } else {
    Widget::MarkDirty();
  }
}
