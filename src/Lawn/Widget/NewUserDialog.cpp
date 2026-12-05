#include "Widget/NewUserDialog.hpp"

#include <algorithm>
#include <cctype>
#include <string>

#include "Common/ConstEnums.hpp"
#include "Common/LawnCommon.hpp"
#include "Common/Resources.hpp"
#include "LawnApp.hpp"
#include "SexyAppFramework/Common.hpp"
#include "SexyAppFramework/Font.hpp"
#include "SexyAppFramework/Graphics.hpp"
#include "SexyAppFramework/WidgetManager.hpp"
#include "Widget/LawnDialog.hpp"

using namespace Sexy;

NewUserDialog::NewUserDialog(LawnApp *theApp, bool theIsRename)
    : LawnDialog(theApp,
                 true,
                 theIsRename ? "[RENAME_USER]" : "[NEW_USER]",
                 "[PLEASE_ENTER_NAME]",
                 "[DIALOG_BUTTON_OK]",
                 Dialog::BUTTONS_OK_CANCEL),
      mIsRename(theIsRename) {
  mVerticalCenterText = false;
  mNameEditWidget = CreateEditWidget(0, this, this);
  mNameEditWidget->mMaxChars = 12;
  mNameEditWidget->AddWidthCheckFont(FONT_BRIANNETOD16, 220);
  CalcSize(110, 40);
}

void NewUserDialog::AddedToManager(WidgetManager *theWidgetManager) {
  LawnDialog::AddedToManager(theWidgetManager);
  AddWidget(mNameEditWidget.get());
}

void NewUserDialog::RemovedFromManager(WidgetManager *theWidgetManager) {
  LawnDialog::RemovedFromManager(theWidgetManager);
  RemoveWidget(mNameEditWidget.get());
}

int NewUserDialog::GetPreferredHeight(int theWidth) {
  return LawnDialog::GetPreferredHeight(theWidth) + 40;
}

void NewUserDialog::Resize(int theX, int theY, int theWidth, int theHeight) {
  LawnDialog::Resize(theX, theY, theWidth, theHeight);
  Graphics g;
  g.SetFont(mLinesFont.get());
  const int aPromptHeight = GetWordWrappedHeight(&g, GetWidth() - 4, mDialogLines,
                                                 mLinesFont->GetLineSpacing() + mLineSpacingOffset);
  const int anEditY = std::max(mHeight - 155, GetDialogLinesTop() + aPromptHeight + 4);
  mNameEditWidget->Resize(
      mContentInsets.mLeft + 12, anEditY, mWidth - mContentInsets.mLeft - mContentInsets.mRight - 24, 28);
}

void NewUserDialog::Draw(Graphics *g) {
  LawnDialog::Draw(g);
  DrawEditBox(g, mNameEditWidget.get());
}

void NewUserDialog::EditWidgetText(int /*theId*/, const std::string & /*theString*/) {
  ButtonDepress(ID_OK);
}

void NewUserDialog::OnDialogResult(int theResult) {
  const bool anAccepted = theResult == ID_OK;
  const auto aName = anAccepted ? GetName() : std::string{};
  if (mIsRename) {
    mApp->FinishRenameUserDialog(*this, anAccepted, aName);
  } else {
    mApp->FinishCreateUserDialog(*this, anAccepted, aName);
  }
}

void NewUserDialog::ShowNameError(const std::string &theHeader, const std::string &theBody) {
  auto *aDialog = mApp->ShowDialog(theHeader, theBody, "[DIALOG_BUTTON_OK]", BUTTONS_FOOTER);
  const auto *aKey = mIsRename ? &RENAME_KEY : &CREATE_KEY;
  aDialog->SetResultHandler([anApp = mApp, aKey](int) {
    if (const auto *aForm = static_cast<const NewUserDialog *>(anApp->GetDialog(*aKey))) {
      anApp->mWidgetManager->SetFocus(aForm->mNameEditWidget.get());
    }
  });
}

bool NewUserDialog::AllowChar(int /*theId*/, SexyChar theChar) {
  return (isalnum(static_cast<unsigned char>(theChar)) != 0) || theChar == ' ';
}

std::string NewUserDialog::GetName() const {
  std::string aString;
  char aLastChar = ' ';

  for (const char aChar : mNameEditWidget->mString) {
    if (aChar != ' ') {
      aString.push_back(aChar);
    } else if (aChar != aLastChar) {
      aString.push_back(' ');
    }

    aLastChar = aChar;
  }

  if (!aString.empty() && aString.back() == ' ') {
    aString.pop_back();
  }

  return aString;
}

void NewUserDialog::SetName(const std::string &theName) const {
  mNameEditWidget->SetText(theName, true);
}
