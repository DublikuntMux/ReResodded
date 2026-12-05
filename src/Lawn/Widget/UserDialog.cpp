#include "Widget/UserDialog.hpp"

#include <algorithm>
#include <array>
#include <memory>
#include <string>

#include "Common/ConstEnums.hpp"
#include "Common/Resources.hpp"
#include "LawnApp.hpp"
#include "Save/PlayerInfo.hpp"
#include "Save/ProfileMgr.hpp"
#include "SexyAppFramework/Dialog.hpp"
#include "SexyAppFramework/ListWidget.hpp"
#include "SexyAppFramework/Rect.hpp"
#include "SexyAppFramework/Slider.hpp"
#include "SexyAppFramework/Widget.hpp"
#include "SexyAppFramework/WidgetManager.hpp"
#include "TodLib/TodStringFile.hpp"
#include "Widget/GameButton.hpp"
#include "Widget/LawnDialog.hpp"

using namespace Sexy;

static constexpr auto USER_LIST_WIDGET_COLORS = std::to_array<std::array<int, 3>>({
    {23, 24, 35},
    {0, 0, 0},
    {235, 225, 180},
    {255, 255, 255},
    {20, 180, 15},
});

UserDialog::UserDialog(LawnApp *theApp)
    : LawnDialog(theApp,
                 true,
                 "[WHO_ARE_YOU]",
                 "",
                 "",
                 Dialog::BUTTONS_OK_CANCEL) {
  mVerticalCenterText = false;
  mUserList = std::make_unique<ListWidget>(0, FONT_BRIANNETOD16, this);
  mUserList->SetColors(USER_LIST_WIDGET_COLORS);
  mUserList->mDrawOutline = true;
  mUserList->mJustify = ListWidget::JUSTIFY_CENTER;
  mUserList->mItemHeight = 24;

  mRenameButton = MakeButton(UserDialog::USER_DIALOG_RENAME_USER, this, "[RENAME_BUTTON]");
  mDeleteButton = MakeButton(UserDialog::USER_DIALOG_DELETE_USER, this, "[DELETE_BUTTON]");

  mListSlider = std::make_unique<Slider>(IMAGE_ZOMBATAR_TOS_SLIDER, IMAGE_ZOMBATAR_TOS_SLIDER_THUMB, UserDialog::USER_DIALOG_LIST_SLIDER, this);
  mListSlider->mHorizontal = false;
  mListSlider->SetValue(0);
  mListSlider->mDisabled = true;
  mListSlider->mVisible = false;

  if (theApp->mPlayerInfo) {
    mUserList->SetSelect(mUserList->AddLine(theApp->mPlayerInfo->mName, false));
    mNumUsers++;
  }

  const ProfileMap &aMap = theApp->mProfileMgr->GetProfileMap();
  for (const auto &anItr : aMap) {
    if (theApp->mPlayerInfo && anItr.second.mName == theApp->mPlayerInfo->mName) {
      continue;
    }

    mUserList->AddLine(anItr.second.mName, false);
    mNumUsers++;
  }
  mUserList->AddLine(TodStringTranslate("[CREATE_NEW_USER]"), false);

  if (mNumUsers >= 8) {
    mListSlider->mDisabled = false;
    mListSlider->mVisible = true;
  }

  mTallBottom = true;
  CalcSize(210, 270);
}

UserDialog::~UserDialog() = default;

void UserDialog::Resize(int theX, int theY, int theWidth, int theHeight) {
  LawnDialog::Resize(theX, theY, theWidth, theHeight);
  mUserList->Resize(GetLeft() + 30, GetTop() + 4, GetWidth() - 60, 200);
  mRenameButton->Layout(LayoutFlags::LAY_SAME_LEFT | LayoutFlags::LAY_ABOVE | LayoutFlags::LAY_SAME_HEIGHT |
                            LayoutFlags::LAY_SAME_WIDTH,
                        mLawnYesButton.get(),
                        0,
                        0,
                        0,
                        0);
  mDeleteButton->Layout(LayoutFlags::LAY_SAME_LEFT | LayoutFlags::LAY_ABOVE | LayoutFlags::LAY_SAME_HEIGHT |
                            LayoutFlags::LAY_SAME_WIDTH,
                        mLawnNoButton.get(),
                        0,
                        0,
                        0,
                        0);

  mListSlider->Resize(Rect(GetWidth() + 20, GetTop() + 5, 40, 200));
}

int UserDialog::GetPreferredHeight(int theWidth) {
  return LawnDialog::GetPreferredHeight(theWidth) + 190;
}

void UserDialog::AddedToManager(WidgetManager *theWidgetManager) {
  LawnDialog::AddedToManager(theWidgetManager);
  AddWidget(mUserList.get());
  AddWidget(mDeleteButton.get());
  AddWidget(mRenameButton.get());
  AddWidget(mListSlider.get());
}

void UserDialog::RemovedFromManager(WidgetManager *theWidgetManager) {
  LawnDialog::RemovedFromManager(theWidgetManager);
  RemoveWidget(mUserList.get());
  RemoveWidget(mDeleteButton.get());
  RemoveWidget(mRenameButton.get());
  RemoveWidget(mListSlider.get());
}

std::string UserDialog::GetSelName() const {
  if (mUserList->mSelectIdx < 0 || mUserList->mSelectIdx >= mNumUsers) {
    return "";
  }
  return mUserList->GetStringAt(mUserList->mSelectIdx);
}

void UserDialog::FinishDeleteUser() {
  int aSelIdx = mUserList->mSelectIdx;
  mUserList->RemoveLine(mUserList->mSelectIdx);

  aSelIdx--;
  aSelIdx = std::max(aSelIdx, 0);
  if (mUserList->GetLineCount() > 0) {
    mUserList->SetSelect(aSelIdx);
  }

  mNumUsers--;

  if (mNumUsers >= 8) {
    mListSlider->mDisabled = false;
    mListSlider->mVisible = true;
  } else {
    mListSlider->mDisabled = true;
    mListSlider->mVisible = false;
  }
}

void UserDialog::FinishRenameUser(const std::string &theNewName) const {
  if (mUserList->mSelectIdx < mNumUsers) {
    mUserList->SetLine(mUserList->mSelectIdx, theNewName);
  }
}

void UserDialog::Draw(Graphics *g) {
  LawnDialog::Draw(g);
}

void UserDialog::Update() {
  LawnDialog::Update();
  if (!mListSlider->mDisabled) {
    mUserList->mPosition = mListSlider->mVal * (mNumUsers - 7);
  }
}

void UserDialog::ListClicked(int /*theId*/, int theIdx, int theClickCount) {
  if (theIdx == mNumUsers) {
    mApp->DoCreateUserDialog();
  } else {
    mUserList->SetSelect(theIdx);
    if (theClickCount == 2) {
      ButtonDepress(ID_OK);
    }
  }
}

void UserDialog::OnDialogResult(int theResult) {
  mApp->FinishUserDialog(*this, theResult == ID_OK);
}

void UserDialog::ButtonDepress(int theId) {
  if (theId == ID_OK || theId == ID_CANCEL) {
    LawnDialog::ButtonDepress(theId);
    return;
  }
  std::string const aSelName = GetSelName();
  if (!aSelName.empty()) {
    switch (theId) {
    case UserDialog::USER_DIALOG_RENAME_USER:
      mApp->DoRenameUserDialog(aSelName);
      break;

    case UserDialog::USER_DIALOG_DELETE_USER:
      mApp->DoConfirmDeleteUserDialog(aSelName);
      break;
    default:
      break;
    }
  }
}

void UserDialog::MouseWheel(int theDelta) {
  if (Rect(mX + mUserList->mX, mY + mUserList->mY, mUserList->mWidth, mUserList->mHeight).Contains(mApp->mWidgetManager->mLastMouseX, mApp->mWidgetManager->mLastMouseY)) {
    mListSlider->mVal -= theDelta * 0.1f;
    mListSlider->mVal = std::min<double>(mListSlider->mVal, 1);
    mListSlider->mVal = std::max<double>(mListSlider->mVal, 0);
  }
}
