#include "Widget/NewOptionsDialog.hpp"

#include <algorithm>
#include <memory>
#include <utility>

#include "Common/ConstEnums.hpp"
#include "Common/LawnCommon.hpp"
#include "Common/Resources.hpp"
#include "Gameplay/Board.hpp"
#include "Gameplay/Cutscene.hpp"
#include "Gameplay/GameModes.hpp"
#include "LawnApp.hpp"
#include "ResoddedFramework/SettingsDialog.hpp"
#include "SexyAppFramework/Checkbox.hpp"
#include "SexyAppFramework/KeyCodes.hpp"
#include "SexyAppFramework/Slider.hpp"
#include "SexyAppFramework/WidgetManager.hpp"
#include "System/Music.hpp"
#include "TodLib/TodCommon.hpp"
#include "TodLib/TodFoley.hpp"
#include "TodLib/TodStringFile.hpp"
#include "Widget/AlmanacDialog.hpp"
#include "Widget/GameButton.hpp"
#include "Widget/LawnDialog.hpp"

using namespace Sexy;

NewOptionsDialog::NewOptionsDialog(LawnApp *theApp, bool theFromGameSelector)
    : Dialog(nullptr, nullptr, static_cast<int>(Dialogs::DIALOG_NEWOPTIONS), true, "Options", "", "", Dialog::BUTTONS_NONE), mApp(theApp), mFromGameSelector(theFromGameSelector) {
  SetColor(Dialog::COLOR_BUTTON_TEXT, Color(255, 255, 100));
  mAlmanacButton = MakeButton(NewOptionsDialog::NEW_OPTIONS_DIALOG_ALMANAC, this, "[VIEW_ALMANAC_BUTTON]");
  mRestartButton = MakeButton(NewOptionsDialog::NEW_OPTIONS_DIALOG_RESTART, this, "[RESTART_LEVEL_BUTTON]");
  mBackToMainButton = MakeButton(NewOptionsDialog::NEW_OPTIONS_DIALOG_MAIN_MENU, this, "[MAIN_MENU_BUTTON]");
  mSettingsButton = MakeNewButton(NewOptionsDialog::NEW_OPTIONS_DIALOG_SETTINGS, this, "[SETTINGS_BUTTON]", Sexy::FONT_DWARVENTODCRAFT18GREENINSET, nullptr, nullptr, nullptr);
  mSettingsButton->mHiliteFont = Sexy::FONT_DWARVENTODCRAFT18BRIGHTGREENINSET;
  mSettingsButton->mWidth = 70;
  mSettingsButton->mHeight = 33;

  mBackToGameButton = MakeNewButton(Dialog::ID_OK,
                                    this,
                                    "[BACK_TO_GAME]",
                                    nullptr,
                                    IMAGE_OPTIONS_BACKTOGAMEBUTTON0,
                                    IMAGE_OPTIONS_BACKTOGAMEBUTTON0,
                                    IMAGE_OPTIONS_BACKTOGAMEBUTTON2);
  mBackToGameButton->mTranslateX = 0;
  mBackToGameButton->mTranslateY = 0;
  mBackToGameButton->mTextOffsetX = -2;
  mBackToGameButton->mTextOffsetY = -5;
  mBackToGameButton->mTextDownOffsetX = 0;
  mBackToGameButton->mTextDownOffsetY = 1;
  mBackToGameButton->SetFont(FONT_DWARVENTODCRAFT36GREENINSET);
  mBackToGameButton->SetColor(ButtonWidget::COLOR_LABEL, Color::WHITE);
  mBackToGameButton->SetColor(ButtonWidget::COLOR_LABEL_HILITE, Color::WHITE);
  mBackToGameButton->mHiliteFont = FONT_DWARVENTODCRAFT36BRIGHTGREENINSET;

  mMusicVolumeSlider = std::make_unique<Slider>(
      IMAGE_OPTIONS_SLIDERSLOT, IMAGE_OPTIONS_SLIDERKNOB2, NewOptionsDialog::NEW_OPTIONS_DIALOG_MUSIC_VOLUME, this);
  double aMusicVolume = theApp->GetMusicVolume();
  aMusicVolume = std::max(0.0, std::min(1.0, aMusicVolume));
  mMusicVolumeSlider->SetValue(aMusicVolume);

  mSfxVolumeSlider = std::make_unique<Slider>(
      IMAGE_OPTIONS_SLIDERSLOT, IMAGE_OPTIONS_SLIDERKNOB2, NewOptionsDialog::NEW_OPTIONS_DIALOG_SOUND_VOLUME, this);
  mSfxVolumeSlider->SetValue(theApp->GetSfxVolume() / 0.65);

  if (mFromGameSelector) {
    mRestartButton->SetVisible(false);
    mBackToGameButton->SetLabel("[DIALOG_BUTTON_OK]");
    if (mApp->HasFinishedAdventure() && !mApp->IsTrialStageLocked()) {
      mBackToMainButton->SetLabel("[CREDITS]");
    } else {
      mBackToMainButton->SetVisible(false);
    }
  }

  if (mApp->HasTrait(GameModeTraits::NO_RESTART)) {
    mRestartButton->SetVisible(false);
  }
  if (mApp->mGameScene == GameScenes::SCENE_LEVEL_INTRO && !mApp->mBoard->mCutScene->IsSurvivalRepick()) {
    mRestartButton->SetVisible(false);
  }
  if (!mApp->CanShowAlmanac() || mApp->mGameScene == GameScenes::SCENE_LEVEL_INTRO ||
      mApp->HasTrait(GameModeTraits::GARDEN) || mFromGameSelector) {
    mAlmanacButton->SetVisible(false);
  }
}

NewOptionsDialog::~NewOptionsDialog() = default;

int NewOptionsDialog::GetPreferredHeight(int /*theWidth*/) {
  return IMAGE_OPTIONS_MENUBACK->mHeight;
}

void NewOptionsDialog::AddedToManager(Sexy::WidgetManager *theWidgetManager) {
  Dialog::AddedToManager(theWidgetManager);
  AddWidget(mAlmanacButton.get());
  AddWidget(mRestartButton.get());
  AddWidget(mBackToMainButton.get());
  AddWidget(mMusicVolumeSlider.get());
  AddWidget(mSfxVolumeSlider.get());
  AddWidget(mBackToGameButton.get());
  AddWidget(mSettingsButton.get());
}

void NewOptionsDialog::RemovedFromManager(Sexy::WidgetManager *theWidgetManager) {
  Dialog::RemovedFromManager(theWidgetManager);
  RemoveWidget(mAlmanacButton.get());
  RemoveWidget(mMusicVolumeSlider.get());
  RemoveWidget(mSfxVolumeSlider.get());
  RemoveWidget(mBackToMainButton.get());
  RemoveWidget(mBackToGameButton.get());
  RemoveWidget(mRestartButton.get());
  RemoveWidget(mSettingsButton.get());
}

void NewOptionsDialog::Resize(int theX, int theY, int theWidth, int theHeight) {
  Dialog::Resize(theX, theY, theWidth, theHeight);
  mMusicVolumeSlider->Resize(199, 116, 135, 40);
  mSfxVolumeSlider->Resize(199, 143, 135, 40);
  mSettingsButton->Resize(107, 185, 209, 46);
  mAlmanacButton->Resize(107, 241, 209, 46);
  mRestartButton->Resize(mAlmanacButton->mX, mAlmanacButton->mY + 43, 209, 46);
  mBackToMainButton->Resize(mRestartButton->mX, mRestartButton->mY + 43, 209, 46);
  mBackToGameButton->Resize(30, 381, mBackToGameButton->mWidth, mBackToGameButton->mHeight);

  if (mFromGameSelector) {
    mMusicVolumeSlider->mY += 5;
    mSfxVolumeSlider->mY += 10;
  }

  if (mApp->HasTrait(GameModeTraits::GARDEN)) {
    mAlmanacButton->mY += 43;
  }
}

void NewOptionsDialog::Draw(Sexy::Graphics *g) {
  g->DrawImage(IMAGE_OPTIONS_MENUBACK, 0, 0);

  int aMusicOffset = 0;
  int aSfxOffset = 0;
  if (mFromGameSelector) {
    aMusicOffset = 5;
    aSfxOffset = 10;
  }
  Sexy::Color const aTextColor(107, 109, 145);

  TodDrawString(g,
                "[OPTIONS_MUSIC_LABEL]", // "Music"
                186,
                140 + aMusicOffset,
                FONT_DWARVENTODCRAFT18,
                aTextColor,
                DrawStringJustification::DS_ALIGN_RIGHT);
  TodDrawString(g,
                "[OPTIONS_SOUNDFX]", // "Sound FX"
                186,
                167 + aSfxOffset,
                FONT_DWARVENTODCRAFT18,
                aTextColor,
                DrawStringJustification::DS_ALIGN_RIGHT);
}

void NewOptionsDialog::SliderVal(int theId, double theVal) {
  switch (theId) {
  case NewOptionsDialog::NEW_OPTIONS_DIALOG_MUSIC_VOLUME:
    mApp->SetMusicVolume(theVal);
    mApp->mSoundSystem->RehookupSoundWithMusicVolume();
    break;

  case NewOptionsDialog::NEW_OPTIONS_DIALOG_SOUND_VOLUME:
    mApp->SetSfxVolume(theVal * 0.65);
    mApp->mSoundSystem->RehookupSoundWithMusicVolume();
    if (!mSfxVolumeSlider->mDragging) {
      mApp->PlaySample(SOUND_BUTTONCLICK);
    }
    break;
  default:
    break;
  }
}

void NewOptionsDialog::CheckboxChecked(int theId, bool theChecked) {
}

void NewOptionsDialog::KeyDown(Sexy::KeyCode theKey) {
  if (mApp->mBoard) {
    mApp->mBoard->mDebug.DoTypingCheck(theKey);
  }

  if (theKey == KeyCode::KEYCODE_SPACE || theKey == KeyCode::KEYCODE_RETURN) {
    Dialog::ButtonDepress(Dialog::ID_OK);
  } else if (theKey == KeyCode::KEYCODE_ESCAPE) {
    Dialog::ButtonDepress(Dialog::ID_CANCEL);
  }
}

void NewOptionsDialog::ButtonPress(int /*theId*/) {
  mApp->PlaySample(SOUND_GRAVEBUTTON);
}

void NewOptionsDialog::ButtonDepress(int theId) {
  Dialog::ButtonDepress(theId);

  switch (theId) {
  case NewOptionsDialog::NEW_OPTIONS_DIALOG_ALMANAC: {
    AlmanacDialog *aDialog = mApp->DoAlmanacDialog(SeedType(), ZombieType());
    aDialog->WaitForResult(true);
    break;
  }

  case NewOptionsDialog::NEW_OPTIONS_DIALOG_MAIN_MENU: {
    if (mFromGameSelector) {
      mApp->KillNewOptionsDialog();
      mApp->KillGameSelector();
      mApp->ShowAwardScreen(AwardType::AWARD_CREDITS_ZOMBIENOTE);
    } else if (mApp->mBoard && (mApp->mBoard->NeedSaveGame() ||
                                (mApp->mBoard->mCutScene && mApp->mBoard->mCutScene->IsSurvivalRepick()))) {
      mApp->DoConfirmBackToMain();
    } else {
      mApp->mBoardResult = BoardResult::BOARDRESULT_QUIT;
      mApp->DoBackToMain();
    }
    break;
  }

  case NewOptionsDialog::NEW_OPTIONS_DIALOG_RESTART: {
    if (mApp->mBoard) {
      std::string aDialogTitle;
      std::string aDialogMessage;
      if (mApp->IsPuzzleMode()) {
        aDialogTitle = "[RESTART_PUZZLE_HEADER]";
        aDialogMessage = "[RESTART_PUZZLE_BODY]";
      } else if (mApp->IsChallengeMode()) {
        aDialogTitle = "[RESTART_CHALLENGE_HEADER]";
        aDialogMessage = "[RESTART_CHALLENGE_BODY]";
      } else if (mApp->IsSurvivalMode()) {
        aDialogTitle = "[RESTART_SURVIVAL_HEADER]";
        aDialogMessage = "[RESTART_SURVIVAL_BODY]";
      } else {
        aDialogTitle = "[RESTART_LEVEL_HEADER]";
        aDialogMessage = "[RESTART_LEVEL_BODY]";
      }

      LawnDialog *aDialog = static_cast<LawnDialog *>(mApp->DoDialog(
          static_cast<int>(Dialogs::DIALOG_CONFIRM_RESTART), true, aDialogTitle, aDialogMessage, "", Dialog::BUTTONS_YES_NO));
      aDialog->mLawnYesButton->mLabel = TodStringTranslate("[RESTART_LABEL]");
      aDialog->mLawnNoButton->mLabel = TodStringTranslate("[DIALOG_BUTTON_CANCEL]");

      if (aDialog->WaitForResult(true) == Dialog::ID_YES) {
        mApp->mMusic->StopAllMusic();
        mApp->mSoundSystem->CancelPausedFoley();
        mApp->KillNewOptionsDialog();
        mApp->mBoardResult = BoardResult::BOARDRESULT_RESTART;
        mApp->mSawYeti = mApp->mBoard->mStats.mKilledYeti;
        mApp->PreNewGame(mApp->mGameMode, false);
      }
    }
    break;
  }

  case NewOptionsDialog::NEW_OPTIONS_DIALOG_SETTINGS: {
    {
      auto aNewDialog = std::make_unique<SettingsDialog>(mApp);
      SettingsDialog *aDialog = aNewDialog.get();
      LawnApp::CenterDialog(aDialog, 600, 420);
      mApp->AddDialog(static_cast<int>(Dialogs::DIALOG_SETTINGS), std::move(aNewDialog));
      mApp->mWidgetManager->SetFocus(aDialog);
    }
    break;
  }

  case NewOptionsDialog::NEW_OPTIONS_DIALOG_UPDATE:
    LawnApp::CheckForUpdates();
    break;
  default:
    break;
  }
}
