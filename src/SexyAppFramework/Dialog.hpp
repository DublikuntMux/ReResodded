#pragma once

#include <memory>
#include <string>

#include "ButtonListenerWidget.hpp"
#include "Color.hpp"
#include "Graphics.hpp"
#include "Image.hpp"
#include "Insets.hpp"
#include "Widget.hpp"

namespace Sexy {

class ButtonWidget;
class DialogButton;
class Font;
class SexyAppBase;

// Declare a static key for a dialog that can be found or replaced by its caller.
struct DialogKey {};

class Dialog : public ButtonListenerWidget {
public:
  static constexpr int BUTTONS_NONE = 0;
  static constexpr int BUTTONS_YES_NO = 1;
  static constexpr int BUTTONS_OK_CANCEL = 2;
  static constexpr int BUTTONS_FOOTER = 3;

  static constexpr int ID_YES = 1000;
  static constexpr int ID_NO = 1001;
  static constexpr int ID_OK = 1000;
  static constexpr int ID_CANCEL = 1001;
  static constexpr int ID_FOOTER = 1000;

  static constexpr int COLOR_HEADER = 0;
  static constexpr int COLOR_LINES = 1;
  static constexpr int COLOR_FOOTER = 2;
  static constexpr int COLOR_BUTTON_TEXT = 3;
  static constexpr int COLOR_BUTTON_TEXT_HILITE = 4;
  static constexpr int COLOR_BKG = 5;
  static constexpr int COLOR_OUTLINE = 6;
  static constexpr int NUM_COLORS = 7;

  Image *mComponentImage;
  std::unique_ptr<DialogButton> mYesButton;
  std::unique_ptr<DialogButton> mNoButton;
  int mNumButtons;

  std::string mDialogHeader;
  std::string mDialogFooter;
  std::string mDialogLines;

  int mButtonMode;
  std::unique_ptr<Font> mHeaderFont;
  std::unique_ptr<Font> mLinesFont;
  int mTextAlign = 0;
  int mLineSpacingOffset = 0;
  int mButtonHeight;
  Insets mBackgroundInsets;
  Insets mContentInsets{24, 24, 24, 24};
  int mSpaceAfterHeader = 10;
  bool mDragging = false;
  int mDragMouseX = 0;
  int mDragMouseY = 0;
  bool mIsModal;

  int mButtonHorzSpacing = 8;
  int mButtonSidePadding = 0;

  void EnsureFonts();

  Dialog(Image *theComponentImage,
         Image *theButtonComponentImage,
         bool theIsModal,
         std::string theDialogHeader,
         std::string theDialogLines,
         std::string theDialogFooter,
         int theButtonMode); // UNICODE

  ~Dialog() override;

  virtual void SetButtonFont(Font *theFont);
  virtual void SetHeaderFont(Font *theFont);
  virtual void SetLinesFont(Font *theFont);

  void SetColor(int theIdx, const Color &theColor) override;
  virtual int GetPreferredHeight(int theWidth);

  void Draw(Graphics *g) override;
  void AddedToManager(WidgetManager *theWidgetManager) override;
  void RemovedFromManager(WidgetManager *theWidgetManager) override;
  void OrderInManagerChanged() override;
  void Resize(int theX, int theY, int theWidth, int theHeight) override;

  void MouseDown(int x, int y, int theClickCount) override {
    Widget::MouseDown(x, y, theClickCount);
  }
  void MouseDown(int x, int y, int theBtnNum, int theClickCount) override;
  void MouseDrag(int x, int y) override;
  void MouseUp(int x, int y) override {
    Widget::MouseUp(x, y);
  }
  void MouseUp(int x, int y, int theClickCount) override {
    Widget::MouseUp(x, y, theClickCount);
  }
  void MouseUp(int x, int y, int theBtnNum, int theClickCount) override;
  void Update() override;
  virtual bool IsModal();
  virtual int WaitForResult(bool theAutoKill);

  void ButtonDepress(int theId) override;
  void ButtonDownTick(int theId) override;

protected:
  void SetResult(int theResult);
  virtual void OnDialogResult(int theResult);

private:
  friend class SexyAppBase;

  static constexpr int RESULT_PENDING = -1;
  int mResult = RESULT_PENDING;
  const DialogKey *mKey = nullptr;

  struct WaitState {
    int mResult;
    bool mClosed = false;
  };
  std::shared_ptr<WaitState> mWaitState;

  void MarkClosed();
};

} // namespace Sexy
