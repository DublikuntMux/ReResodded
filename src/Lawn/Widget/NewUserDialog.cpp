#include "Widget/NewUserDialog.hpp"

#include <cctype>

#include "Common/ConstEnums.hpp"
#include "Common/LawnCommon.hpp"
#include "Common/Resources.hpp"
#include "LawnApp.hpp"
#include "SexyAppFramework/Common.hpp"
#include "SexyAppFramework/WidgetManager.hpp"
#include "Widget/LawnDialog.hpp"

using namespace Sexy;

NewUserDialog::NewUserDialog(LawnApp *theApp, bool theIsRename)
    : LawnDialog(theApp,
                 theIsRename ? static_cast<int>(Dialogs::DIALOG_RENAMEUSER) : static_cast<int>(Dialogs::DIALOG_CREATEUSER),
                 true,
                 theIsRename ? "[RENAME_USER]" : "[NEW_USER]",
                 "[PLEASE_ENTER_NAME]",
                 "[DIALOG_BUTTON_OK]",
                 Dialog::BUTTONS_OK_CANCEL) {
  mVerticalCenterText = false;
  mNameEditWidget = CreateEditWidget(0, this, this);
  mNameEditWidget->mMaxChars = 12;
  mNameEditWidget->AddWidthCheckFont(FONT_BRIANNETOD16, 220);
  CalcSize(110, 40);
}

void NewUserDialog::AddedToManager(WidgetManager *theWidgetManager) {
  LawnDialog::AddedToManager(theWidgetManager);
  AddWidget(mNameEditWidget.get());
  theWidgetManager->SetFocus(mNameEditWidget.get());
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
  mNameEditWidget->Resize(
      mContentInsets.mLeft + 12, mHeight - 155, mWidth - mContentInsets.mLeft - mContentInsets.mRight - 24, 28);
}

void NewUserDialog::Draw(Graphics *g) {
  LawnDialog::Draw(g);
  DrawEditBox(g, mNameEditWidget.get());
}

void NewUserDialog::EditWidgetText(int /*theId*/, const std::string & /*theString*/) {
  mApp->ButtonDepress(mId + 2000);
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
