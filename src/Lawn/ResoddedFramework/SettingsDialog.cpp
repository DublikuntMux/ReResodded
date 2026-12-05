#include "ResoddedFramework/SettingsDialog.hpp"

#include <string>

#include "Common/ConstEnums.hpp"
#include "Common/LawnCommon.hpp"
#include "Common/Resources.hpp"
#include "LawnApp.hpp"
#include "SexyAppFramework/Checkbox.hpp"
#include "SexyAppFramework/Color.hpp"
#include "SexyAppFramework/Common.hpp"
#include "SexyAppFramework/Dialog.hpp"
#include "SexyAppFramework/Font.hpp"
#include "SexyAppFramework/KeyCodes.hpp"
#include "SexyAppFramework/Platform.hpp"
#include "SexyAppFramework/Renderer.hpp"
#include "SexyAppFramework/SexyAppBase.hpp"
#include "TodLib/TodCommon.hpp"
#include "TodLib/TodStringFile.hpp"
#include "Widget/GameButton.hpp"
#include "Widget/LawnDialog.hpp"

using namespace Sexy;

SettingsDialog::SettingsDialog(LawnApp *theApp)
    : LawnDialog(theApp, true, "[SETTINGS_HEADER]", "", "", BUTTONS_NONE) {
  mFullscreenCheckbox = MakeNewCheckbox(SETTINGS_FULLSCREEN, this, !theApp->mIsWindowed);
  mVSyncCheckbox = MakeNewCheckbox(SETTINGS_VSYNC, this, theApp->mWaitForVSync);
  mSaveFileButton = MakeButton(SETTINGS_OPEN_SAVE_FOLDER, this, "[SETTINGS_OPEN_USERDATA_FOLDER]");
  mCheckForUpdatesButton = MakeButton(SETTINGS_CHECK_FOR_UPDATES, this, "[UPDATE_TITLE]");
  mApplyButton = MakeButton(SETTINGS_BACK, this, "[SETTINGS_BACK]");
}

SettingsDialog::~SettingsDialog() = default;

void SettingsDialog::Draw(Graphics *g) {
  LawnDialog::Draw(g);

  TodDrawString(g, "[SETTINGS_VIDEO]", mVSyncCheckbox->mX, mVSyncCheckbox->mY - 15, FONT_BRIANNETOD16,
                Color::WHITE, DrawStringJustification::DS_ALIGN_LEFT);
  TodDrawString(g, "[SETTINGS_VSYNC]", mVSyncCheckbox->mX + 55, mVSyncCheckbox->mY + 29, FONT_BRIANNETOD12,
                Color::WHITE, DrawStringJustification::DS_ALIGN_LEFT);
  TodDrawString(g, "[SETTINGS_FULLSCREEN]", mFullscreenCheckbox->mX + 55, mFullscreenCheckbox->mY + 29,
                FONT_BRIANNETOD12, Color::WHITE, DrawStringJustification::DS_ALIGN_LEFT);
  TodDrawString(g, "[SETTINGS_MISC]", mSaveFileButton->mX, mSaveFileButton->mY - 12, FONT_BRIANNETOD16,
                Color::WHITE, DrawStringJustification::DS_ALIGN_LEFT);
}

void SettingsDialog::AddedToManager(WidgetManager *theWidgetManager) {
  LawnDialog::AddedToManager(theWidgetManager);
  AddWidget(mApplyButton.get());
  AddWidget(mVSyncCheckbox.get());
  AddWidget(mFullscreenCheckbox.get());
  AddWidget(mSaveFileButton.get());
  AddWidget(mCheckForUpdatesButton.get());
}

void SettingsDialog::RemovedFromManager(WidgetManager *theWidgetManager) {
  LawnDialog::RemovedFromManager(theWidgetManager);
  RemoveWidget(mApplyButton.get());
  RemoveWidget(mVSyncCheckbox.get());
  RemoveWidget(mFullscreenCheckbox.get());
  RemoveWidget(mSaveFileButton.get());
  RemoveWidget(mCheckForUpdatesButton.get());
}

void SettingsDialog::Resize(int theX, int theY, int theWidth, int theHeight) {
  LawnDialog::Resize(theX, theY, theWidth, theHeight);
  constexpr int SIDE_PADDING = 55;
  constexpr int BACK_BUTTON_WIDTH = 209;
  constexpr int SAVE_BUTTON_WIDTH = 265;
  constexpr int BUTTON_GAP = 10;
  mVSyncCheckbox->Resize(SIDE_PADDING, 151, 46, 41);
  mFullscreenCheckbox->Resize(SIDE_PADDING, 192, 46, 41);
  mSaveFileButton->Resize(SIDE_PADDING, 262, SAVE_BUTTON_WIDTH, 46);
  const int anUpdateButtonX = SIDE_PADDING + SAVE_BUTTON_WIDTH + BUTTON_GAP;
  mCheckForUpdatesButton->Resize(anUpdateButtonX, 262, mWidth - SIDE_PADDING - anUpdateButtonX, 46);
  mApplyButton->Resize(mWidth - SIDE_PADDING - BACK_BUTTON_WIDTH, mHeight - 89, BACK_BUTTON_WIDTH, 46);
}

void SettingsDialog::KeyDown(KeyCode theKey) {
  if (theKey == KeyCode::KEYCODE_ESCAPE || theKey == KeyCode::KEYCODE_RETURN || theKey == KeyCode::KEYCODE_SPACE) {
    ButtonDepress(SETTINGS_BACK);
  }
}

void SettingsDialog::ButtonDepress(int theId) {
  switch (theId) {
  case SettingsDialog::SETTINGS_BACK: {
    mApp->KillDialog(this);
    break;
  }
  case SettingsDialog::SETTINGS_CHECK_FOR_UPDATES:
    mApp->CheckForUpdates();
    break;
  case SettingsDialog::SETTINGS_OPEN_SAVE_FOLDER: {
    std::string aSaveFileFolder = GetAppDataFolder();
    if (!Sexy::Platform::OpenFolderInFileManager(aSaveFileFolder)) {
      const std::string aFailString = TodReplaceString("[SETTINGS_OPEN_USERDATA_FAILED]", "{PATH}", aSaveFileFolder);
      mApp->ShowDialog("[SETTINGS_FAILED]", aFailString, "[DIALOG_BUTTON_OK]", Dialog::BUTTONS_FOOTER);
    }
    break;
  }
  default:
    break;
  }
}

void SettingsDialog::CheckboxChecked(int theId, bool theChecked) {
  switch (theId) {
  case SettingsDialog::SETTINGS_VSYNC: {
    mApp->mWaitForVSync = theChecked;
    RendererError const anError = mApp->mRenderer->UpdateVSync();
    if (anError == RendererError::ERROR_VSYNC) {
      mVSyncCheckbox->SetChecked(!theChecked, false);
      const char *aMessage = theChecked ? "[SETTINGS_VSYNC_ENABLE_FAILED]" : "[SETTINGS_VSYNC_DISABLE_FAILED]";
      mApp->ShowDialog("[SETTINGS_FAILED]", aMessage, "[DIALOG_BUTTON_OK]", Dialog::BUTTONS_FOOTER);
    }
  } break;
  case SettingsDialog::SETTINGS_FULLSCREEN:
    if (!theChecked && mApp->mForceFullscreen) {
      mApp->ShowDialog("[NO_WINDOWED_MODE]", "[INVALID_WINDOWS_MODE]", "[DIALOG_BUTTON_OK]", Dialog::BUTTONS_FOOTER);

      mFullscreenCheckbox->SetChecked(true, false);
    } else {
      mApp->SwitchScreenMode(!mFullscreenCheckbox->IsChecked(), false);
    }
    break;
  default:
    break;
  }
}
