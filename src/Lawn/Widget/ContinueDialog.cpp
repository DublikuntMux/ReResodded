#include "Widget/ContinueDialog.hpp"

#include "Common/ConstEnums.hpp"
#include "Common/LawnCommon.hpp"
#include "Common/Resources.hpp"
#include "Gameplay/Board.hpp"
#include "Gameplay/GameModes.hpp"
#include "LawnApp.hpp"
#include "Objects/Zombie.hpp"
#include "TodLib/TodFoley.hpp"
#include "TodLib/TodStringFile.hpp"
#include "Widget/GameButton.hpp"
#include "Widget/LawnDialog.hpp"

using namespace Sexy;

ContinueDialog::ContinueDialog(LawnApp *theApp)
    : LawnDialog(theApp,
                 static_cast<int>(Dialogs::DIALOG_CONTINUE),
                 true,
                 "[CONTINUE_GAME_HEADER]",
                 "",
                 "[DIALOG_BUTTON_CANCEL]",
                 Dialog::BUTTONS_FOOTER) {
  if (theApp->IsAdventureMode()) {
    mDialogLines = TodStringTranslate("[CONTINUE_GAME_OR_RESTART]");
    mContinueButton =
        MakeButton(ContinueDialog::CONTINUE_DIALOG_CONTINUE, this, "[CONTINUE_BUTTON]");
    mNewGameButton =
        MakeButton(ContinueDialog::CONTINUE_DIALOG_NEW_GAME, this, "[RESTART_BUTTON]");
  } else {
    mDialogLines = TodStringTranslate("[CONTINUE_GAME]");
    mContinueButton = MakeButton(ContinueDialog::CONTINUE_DIALOG_CONTINUE, this, "[CONTINUE_BUTTON]");
    mNewGameButton = MakeButton(ContinueDialog::CONTINUE_DIALOG_NEW_GAME, this, "[NEW_GAME_BUTTON]");
  }

  mTallBottom = true;
  CalcSize(10, 60);
}

int ContinueDialog::GetPreferredHeight(int theWidth) {
  return LawnDialog::GetPreferredHeight(theWidth) + 40;
}

void ContinueDialog::Resize(int theX, int theY, int theWidth, int theHeight) {
  LawnDialog::Resize(theX, theY, theWidth, theHeight);

  int const aBtnWidth = IMAGE_BUTTON_LEFT->mWidth + IMAGE_BUTTON_MIDDLE->mWidth * 3 + IMAGE_BUTTON_RIGHT->mWidth;
  int const aBtnHeight = mLawnYesButton->mHeight;

  mContinueButton->Resize(mLawnYesButton->mX - 20, mLawnYesButton->mY - aBtnHeight, aBtnWidth, aBtnHeight);
  mNewGameButton->Resize(
      mLawnYesButton->mX + mLawnYesButton->mWidth - aBtnWidth + 20, mContinueButton->mY, aBtnWidth, aBtnHeight);
}

void ContinueDialog::AddedToManager(WidgetManager *theWidgetManager) {
  LawnDialog::AddedToManager(theWidgetManager);
  AddWidget(mContinueButton.get());
  AddWidget(mNewGameButton.get());
}

void ContinueDialog::RemovedFromManager(WidgetManager *theWidgetManager) {
  LawnDialog::RemovedFromManager(theWidgetManager);
  RemoveWidget(mContinueButton.get());
  RemoveWidget(mNewGameButton.get());
}

void ContinueDialog::RestartLoopingSounds() {
  if (mApp->HasTrait(GameModeTraits::RAIN)) {
    mApp->PlayFoley(FoleyType::FOLEY_RAIN);
  }

  for (Zombie *aZombie : mApp->mBoard->Zombies()) {
    if (aZombie->mPlayingSong) {
      aZombie->StartZombieSound();
    }
  }
}

void ContinueDialog::ButtonDepress(int theId) {
  if (theId == ContinueDialog::CONTINUE_DIALOG_CONTINUE) {
    if (mApp->mBoard->mCompletion.mNextSurvivalStageCounter != 1) {
      std::string const aFileName = GetSavedGameName(mApp->mGameMode, mApp->mPlayerInfo->mId);
      mApp->EraseFile(aFileName + ".data");
    }

    RestartLoopingSounds();
    mApp->KillDialog(mId);
  } else if (theId == ContinueDialog::CONTINUE_DIALOG_NEW_GAME) {
    if (mApp->IsAdventureMode()) {
      LawnDialog *aDialog =
          static_cast<LawnDialog *>(mApp->DoDialog(static_cast<int>(Dialogs::DIALOG_RESTARTCONFIRM),
                                                   true,
                                                   TodStringTranslate("[RESTART_LEVEL_HEADER]"),
                                                   TodStringTranslate("[RESTART_LEVEL]"),
                                                   "",
                                                   Dialog::BUTTONS_OK_CANCEL));
      aDialog->mLawnYesButton->mLabel = TodStringTranslate("[RESTART_BUTTON]");
    } else {
      LawnDialog *aDialog =
          static_cast<LawnDialog *>(mApp->DoDialog(static_cast<int>(Dialogs::DIALOG_RESTARTCONFIRM),
                                                   true,
                                                   "[NEW_GAME_HEADER]",
                                                   "[NEW_GAME]",
                                                   "",
                                                   Dialog::BUTTONS_OK_CANCEL));
      aDialog->mLawnYesButton->mLabel = TodStringTranslate("[NEW_GAME_BUTTON]");
    }
  } else {
    mApp->KillDialog(mId);
    if (mApp->IsAdventureMode()) {
      mApp->ShowGameSelector();
    } else if (mApp->IsSurvivalMode()) {
      mApp->KillBoard();
      mApp->ShowChallengeScreen(ChallengePage::CHALLENGE_PAGE_SURVIVAL);
    } else if (mApp->IsPuzzleMode()) {
      mApp->KillBoard();
      mApp->ShowChallengeScreen(ChallengePage::CHALLENGE_PAGE_PUZZLE);
    } else {
      mApp->KillBoard();
      mApp->ShowChallengeScreen(ChallengePage::CHALLENGE_PAGE_CHALLENGE);
    }
  }
}
