#include "Dialog.hpp"

#include <array>
#include <memory>
#include <string>
#include <utility>

#include "Color.hpp"
#include "DialogButton.hpp"
#include "ImageFont.hpp"
#include "Rect.hpp"
#include "SexyAppBase.hpp"
#include "SysFont.hpp"
#include "WidgetManager.hpp"

using namespace Sexy;

namespace {
constexpr auto DIALOG_YES_STRING = "YES";
constexpr auto DIALOG_NO_STRING = "NO";
constexpr auto DIALOG_OK_STRING = "OK";
constexpr auto DIALOG_CANCEL_STRING = "CANCEL";
} // namespace

static constexpr auto DIALOG_COLORS = std::to_array<std::array<int, 3>>({
    {255, 255, 255},
    {255, 255, 0},
    {255, 255, 255},
    {255, 255, 255},
    {255, 255, 255},

    {80, 80, 80},
    {255, 255, 255},
});

Dialog::Dialog(Image *theComponentImage,
               Image *theButtonComponentImage,
               bool theIsModal,
               std::string theDialogHeader,
               std::string theDialogLines,
               std::string theDialogFooter,
               int theButtonMode)
    : mComponentImage(theComponentImage), mDialogHeader(std::move(theDialogHeader)), mDialogFooter(std::move(theDialogFooter)),
      mDialogLines(std::move(theDialogLines)), mButtonMode(theButtonMode),
      mButtonHeight(theButtonComponentImage == nullptr ? 24 : theButtonComponentImage->mHeight),
      mIsModal(theIsModal) {

  if ((mButtonMode == BUTTONS_YES_NO) || (mButtonMode == BUTTONS_OK_CANCEL)) {
    mYesButton = std::make_unique<DialogButton>(theButtonComponentImage, ID_YES, this);
    mNoButton = std::make_unique<DialogButton>(theButtonComponentImage, ID_NO, this);
    mNumButtons = 2;

    if (mButtonMode == BUTTONS_YES_NO) {
      mYesButton->mLabel = DIALOG_YES_STRING;
      mNoButton->mLabel = DIALOG_NO_STRING;
    } else {
      mYesButton->mLabel = DIALOG_OK_STRING;
      mNoButton->mLabel = DIALOG_CANCEL_STRING;
    }
  } else if (mButtonMode == BUTTONS_FOOTER) {
    mYesButton = std::make_unique<DialogButton>(theButtonComponentImage, ID_FOOTER, this);
    mYesButton->mLabel = mDialogFooter;
    mNoButton = nullptr;
    mNumButtons = 1;
  } else {
    mYesButton = nullptr;
    mNoButton = nullptr;
    mNumButtons = 0;
  }

  mHasTransparencies = true;
  mHasAlpha = true;

  mPriority = 1;

  SetColors(DIALOG_COLORS);
  if (theButtonComponentImage == nullptr) {
    Dialog::SetColor(COLOR_BUTTON_TEXT, Color(0, 0, 0));
    Dialog::SetColor(COLOR_BUTTON_TEXT_HILITE, Color(0, 0, 0));
  }
}

Dialog::~Dialog() = default;

void Dialog::SetColor(int theIdx, const Color &theColor) {
  Widget::SetColor(theIdx, theColor);

  if (theIdx == COLOR_BUTTON_TEXT) {
    if (mYesButton != nullptr) {
      mYesButton->SetColor(DialogButton::COLOR_LABEL, theColor);
    }
    if (mNoButton != nullptr) {
      mNoButton->SetColor(DialogButton::COLOR_LABEL, theColor);
    }
  } else if (theIdx == COLOR_BUTTON_TEXT_HILITE) {
    if (mYesButton != nullptr) {
      mYesButton->SetColor(DialogButton::COLOR_LABEL_HILITE, theColor);
    }
    if (mNoButton != nullptr) {
      mNoButton->SetColor(DialogButton::COLOR_LABEL_HILITE, theColor);
    }
  }
}

void Dialog::SetButtonFont(Font *theFont) {
  if (mYesButton != nullptr) {
    mYesButton->SetFont(theFont);
  }

  if (mNoButton != nullptr) {
    mNoButton->SetFont(theFont);
  }
}

void Dialog::SetHeaderFont(Font *theFont) {
  mHeaderFont.reset();
  mHeaderFont = theFont->Duplicate();
}

void Dialog::SetLinesFont(Font *theFont) {
  mLinesFont.reset();
  mLinesFont = theFont->Duplicate();
}

void Dialog::EnsureFonts() {
  if (mHeaderFont == nullptr) {
    mHeaderFont = std::make_unique<SysFont>(gSexyAppBase, "Arial Unicode MS", 14);
  }
  if (mLinesFont == nullptr) {
    mLinesFont = std::make_unique<SysFont>(gSexyAppBase, "Arial Unicode MS", 12);
  }
}

int Dialog::GetPreferredHeight(int theWidth) {
  EnsureFonts();

  int aHeight = mContentInsets.mTop + mContentInsets.mBottom + mBackgroundInsets.mTop + mBackgroundInsets.mBottom;

  bool aNeedSpace = false;
  if (!mDialogHeader.empty()) {
    aHeight += mHeaderFont->GetHeight() - mHeaderFont->GetAscentPadding();
    aNeedSpace = true;
  }

  if (!mDialogLines.empty()) {
    if (aNeedSpace) {
      aHeight += mSpaceAfterHeader;
    }
    Graphics g;
    g.SetFont(mLinesFont.get());
    aHeight += GetWordWrappedHeight(&g,
                                    theWidth - mContentInsets.mLeft - mContentInsets.mRight -
                                        mBackgroundInsets.mLeft - mBackgroundInsets.mRight - 4,
                                    mDialogLines,
                                    mLinesFont->GetLineSpacing() + mLineSpacingOffset);
    aNeedSpace = true;
  }

  if ((!mDialogFooter.empty()) && (mButtonMode != BUTTONS_FOOTER)) {
    if (aNeedSpace) {
      aHeight += 8;
    }
    aHeight += mHeaderFont->GetLineSpacing();
    aNeedSpace = true;
  }

  if (mYesButton != nullptr) {
    if (aNeedSpace) {
      aHeight += 8;
    }
    aHeight += mButtonHeight + 8;
  }

  return aHeight;
}

void Dialog::Draw(Graphics *g) {
  EnsureFonts();

  Rect const aBoxRect(mBackgroundInsets.mLeft,
                      mBackgroundInsets.mTop,
                      mWidth - mBackgroundInsets.mLeft - mBackgroundInsets.mRight,
                      mHeight - mBackgroundInsets.mTop - mBackgroundInsets.mBottom);
  if (mComponentImage != nullptr) {
    g->DrawImageBox(aBoxRect, mComponentImage);
  } else {
    g->SetColor(GetColor(COLOR_OUTLINE, Color(DIALOG_COLORS[COLOR_OUTLINE])));
    g->DrawRect(12, 12, mWidth - 12 * 2 - 1, mHeight - 12 * 2 - 1);
    g->SetColor(GetColor(COLOR_BKG, Color(DIALOG_COLORS[COLOR_BKG])));
    g->FillRect(12 + 1, 12 + 1, mWidth - 12 * 2 - 2, mHeight - 12 * 2 - 2);

    g->SetColor(Color(0, 0, 0, 128));
    g->FillRect(mWidth - 12, 12 * 2, 12, mHeight - 12 * 3);
    g->FillRect(12 * 2, mHeight - 12, mWidth - 12 * 2, 12);
  }

  int aCurY = mContentInsets.mTop + mBackgroundInsets.mTop;

  if (!mDialogHeader.empty()) {
    aCurY += mHeaderFont->GetAscent() - mHeaderFont->GetAscentPadding();

    g->SetFont(mHeaderFont.get());
    g->SetColor(mColors[COLOR_HEADER]);
    WriteCenteredLine(g, aCurY, mDialogHeader);

    aCurY += mHeaderFont->GetHeight() - mHeaderFont->GetAscent();

    aCurY += mSpaceAfterHeader;
  }

  g->SetFont(mLinesFont.get());
  g->SetColor(mColors[COLOR_LINES]);

  Rect const aRect(mBackgroundInsets.mLeft + mContentInsets.mLeft + 2,
                   aCurY,
                   mWidth - mContentInsets.mLeft - mContentInsets.mRight - mBackgroundInsets.mLeft -
                       mBackgroundInsets.mRight - 4,
                   0);
  aCurY += WriteWordWrapped(g, aRect, mDialogLines, mLinesFont->GetLineSpacing() + mLineSpacingOffset, mTextAlign);

  if ((!mDialogFooter.empty()) && (mButtonMode != BUTTONS_FOOTER)) {
    aCurY += 8;
    aCurY += mHeaderFont->GetLineSpacing();

    g->SetFont(mHeaderFont.get());
    g->SetColor(mColors[COLOR_FOOTER]);
    WriteCenteredLine(g, aCurY, mDialogFooter);
  }
}

void Dialog::AddedToManager(WidgetManager *theWidgetManager) {
  Widget::AddedToManager(theWidgetManager);

  if (mYesButton != nullptr) {
    theWidgetManager->AddWidget(mYesButton.get());
  }
  if (mNoButton != nullptr) {
    theWidgetManager->AddWidget(mNoButton.get());
  }
}

void Dialog::RemovedFromManager(WidgetManager *theWidgetManager) {
  Widget::RemovedFromManager(theWidgetManager);

  if (mYesButton != nullptr) {
    theWidgetManager->RemoveWidget(mYesButton.get());
  }
  if (mNoButton != nullptr) {
    theWidgetManager->RemoveWidget(mNoButton.get());
  }
}

void Dialog::OrderInManagerChanged() {
  Widget::OrderInManagerChanged();
  if (mYesButton != nullptr) {
    mWidgetManager->PutInfront(mYesButton.get(), this);
  }
  if (mNoButton != nullptr) {
    mWidgetManager->PutInfront(mNoButton.get(), this);
  }
}

void Dialog::Resize(int theX, int theY, int theWidth, int theHeight) {
  Widget::Resize(theX, theY, theWidth, theHeight);

  if ((mYesButton != nullptr) && (mNoButton != nullptr)) {
    int const aBtnWidth = (mWidth - mContentInsets.mLeft - mContentInsets.mRight - mBackgroundInsets.mLeft -
                           mBackgroundInsets.mRight - mButtonSidePadding * 2 - mButtonHorzSpacing) /
                          2;
    int const aBtnHeight = mButtonHeight;

    mYesButton->Resize(mX + mBackgroundInsets.mLeft + mContentInsets.mLeft + mButtonSidePadding,
                       mY + mHeight - mContentInsets.mBottom - mBackgroundInsets.mBottom - aBtnHeight,
                       aBtnWidth,
                       aBtnHeight);
    mNoButton->Resize(mYesButton->mX + aBtnWidth + mButtonHorzSpacing, mYesButton->mY, aBtnWidth, aBtnHeight);
  } else if (mYesButton != nullptr) {
    int const aBtnHeight = mButtonHeight;

    mYesButton->Resize(mX + mContentInsets.mLeft + mBackgroundInsets.mLeft,
                       mY + mHeight - mContentInsets.mBottom - mBackgroundInsets.mBottom - aBtnHeight,
                       mWidth - mContentInsets.mLeft - mContentInsets.mRight - mBackgroundInsets.mLeft -
                           mBackgroundInsets.mRight,
                       aBtnHeight);
  }
}

void Dialog::MouseDown(int x, int y, int theBtnNum, int theClickCount) {
  if (theClickCount == 1) {
    mWidgetManager->mApp->SetCursor(CURSOR_DRAGGING);
    mDragging = true;
    mDragMouseX = x;
    mDragMouseY = y;
  }
  Widget::MouseDown(x, y, theBtnNum, theClickCount);
}

void Dialog::MouseDrag(int x, int y) {
  if (mDragging) {
    int aNewX = mX + x - mDragMouseX;
    int aNewY = mY + y - mDragMouseY;

    const Rect &aBounds = mWidgetManager->mMouseDestRect;
    int const aMinX = aBounds.mX - 8;
    int const aMaxX = aBounds.mX + aBounds.mWidth - mWidth + 8;
    if (aNewX < aMinX) {
      aNewX = aMinX;
    } else if (aNewX > aMaxX) {
      aNewX = aMaxX;
    }

    int const aMinY = aBounds.mY - 8;
    int const aMaxY = aBounds.mY + aBounds.mHeight - mHeight + 8;
    if (aNewY < aMinY) {
      aNewY = aMinY;
    } else if (aNewY > aMaxY) {
      aNewY = aMaxY;
    }

    mDragMouseX = mX + x - aNewX;
    mDragMouseY = mY + y - aNewY;

    if (mDragMouseX < 8) {
      mDragMouseX = 8;
    } else if (mDragMouseX > mWidth - 9) {
      mDragMouseX = mWidth - 9;
    }

    if (mDragMouseY < 8) {
      mDragMouseY = 8;
    } else if (mDragMouseY > mHeight - 9) {
      mDragMouseY = mHeight - 9;
    }

    Move(aNewX, aNewY);
  }
}

void Dialog::MouseUp(int x, int y, int theBtnNum, int theClickCount) {
  if (mDragging) {
    mWidgetManager->mApp->SetCursor(CURSOR_POINTER);
    mDragging = false;
  }
  Widget::MouseUp(x, y, theBtnNum, theClickCount);
}

void Dialog::Update() {
  Widget::Update();
}

bool Dialog::IsModal() {
  return mIsModal;
}

int Dialog::WaitForResult(bool theAutoKill) {
  if (mWidgetManager == nullptr) {
    return mResult == RESULT_PENDING ? 0 : mResult;
  }

  if (!mWaitState) {
    mWaitState = std::make_shared<WaitState>(WaitState{mResult});
  }
  // A nested update can close and destroy the dialog before it returns.
  const auto aWaitState = mWaitState;
  auto *const anApp = mWidgetManager->mApp;
  while (aWaitState->mResult == RESULT_PENDING && anApp->UpdateAppStep(nullptr)) {
  }

  if (theAutoKill && !aWaitState->mClosed) {
    anApp->KillDialog(this);
  }
  return aWaitState->mResult == RESULT_PENDING ? 0 : aWaitState->mResult;
}

void Dialog::SetResult(int theResult) {
  mResult = theResult;
  if (mWaitState) {
    mWaitState->mResult = theResult;
  }
}

void Dialog::MarkClosed() {
  if (mResult == RESULT_PENDING) {
    SetResult(0);
  }
  if (mWaitState) {
    mWaitState->mClosed = true;
  }
}

void Dialog::OnDialogResult(int theResult) {
  SetResult(theResult);
  if (mWidgetManager) {
    mWidgetManager->mApp->KillDialog(this);
  }
}

void Dialog::ButtonDepress(int theId) {
  if (mWidgetManager && (theId == ID_YES || theId == ID_NO)) {
    OnDialogResult(theId);
  }
}

void Dialog::ButtonDownTick(int theId) {
}
