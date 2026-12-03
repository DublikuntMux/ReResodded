#pragma once

#include <list>
#include <memory>
#include <string>

#include "Common.hpp"
#include "Graphics.hpp"
#include "KeyCodes.hpp"
#include "Widget.hpp"

namespace Sexy {

class Font;
class EditListener;

class EditWidget : public Widget {
public:
  static constexpr int COLOR_BKG = 0;
  static constexpr int COLOR_OUTLINE = 1;
  static constexpr int COLOR_TEXT = 2;
  static constexpr int COLOR_HILITE = 3;
  static constexpr int COLOR_HILITE_TEXT = 4;
  static constexpr int NUM_COLORS = 5;

  int mId;
  std::string mString;
  std::string mPasswordDisplayString;
  std::unique_ptr<Font> mFont;

  struct WidthCheck {
    std::unique_ptr<Font> mFont;
    int mWidth = 0;
  };
  using WidthCheckList = std::list<WidthCheck>;
  WidthCheckList mWidthCheckList;

  EditListener *mEditListener;
  bool mShowingCursor = false;
  bool mDrawSelOverride = false; // set this to true to draw selected text even when not in focus
  bool
      mHadDoubleClick = false; // Used to fix a bug with double clicking to hilite a word after the widget manager started calling mouse drag before mouse down/up events
  int mCursorPos = 0;
  int mHilitePos = -1;
  int mBlinkAcc = 0;
  int mBlinkDelay = 40;
  int mLeftPos = 0;
  int mMaxChars = -1;
  int mMaxPixels = -1;
  SexyChar mPasswordChar = 0;

  std::string mUndoString;
  int mUndoCursor = 0;
  int mUndoHilitePos = 0;
  int mLastModifyIdx = 0;

protected:
  virtual void ProcessKey(KeyCode theKey, SexyChar theChar);
  bool HasSelection() const;
  void ReplaceSelection(const std::string &theText);
  void CopySelection();
  std::string FilterPastedText(const std::string &theText) const;
  bool Paste();
  void Undo();
  void MoveCursorLeft(bool theShiftDown, bool theControlDown);
  void MoveCursorRight(bool theShiftDown, bool theControlDown);
  bool DeleteText(bool theBackward);
  bool TypeChar(SexyChar theChar, const std::string &theCharString);
  void FinishEdit(const std::string &theOldString, int theOldCursorPos, int theOldHilitePos, bool theBigChange, bool theRemoveHilite);
  std::string &GetDisplayString();
  virtual void HiliteWord();
  void UpdateCaretPos();

public:
  virtual void SetFont(Font *theFont, Font *theWidthCheckFont);
  virtual void SetText(const std::string &theText, bool theLeftPosToZero);
  virtual bool IsPartOfWord(SexyChar theChar);
  virtual int GetCharAt(int x, int y);

  void Resize(int theX, int theY, int theWidth, int theHeight) override;
  void Draw(Graphics *g) override; // Already translated;

  void Update() override;
  void MarkDirty() override;

  bool WantsFocus() override;
  void GotFocus() override;
  void LostFocus() override;
  virtual void FocusCursor(bool theBigJump);

  void KeyDown(KeyCode theKey) override;
  void KeyChar(SexyChar theChar) override;

  void MouseDown(int x, int y, int theClickCount) override {
    Widget::MouseDown(x, y, theClickCount);
  }
  void MouseDown(int x, int y, int theBtnNum, int theClickCount) override;
  void MouseUp(int x, int y) override {
    Widget::MouseUp(x, y);
  }
  void MouseUp(int x, int y, int theClickCount) override {
    Widget::MouseUp(x, y, theClickCount);
  }
  void MouseUp(int x, int y, int theBtnNum, int theClickCount) override;
  void MouseDrag(int x, int y) override;
  void MouseEnter() override;
  void MouseLeave() override;
  void ClearWidthCheckFonts();
  void AddWidthCheckFont(Font *theFont, int theMaxPixels = -1); // defaults to mMaxPixels
  void EnforceMaxPixels();

  EditWidget(int theId, EditListener *theEditListener);
};

} // namespace Sexy
