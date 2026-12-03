#include "Common/ConstEnums.hpp"
#include "Common/Resources.hpp"
#include "Gameplay/Board.hpp"
#include "Gameplay/Challenge.hpp"
#include "Gameplay/CursorObject.hpp"
#include "Gameplay/Cutscene.hpp"
#include "Gameplay/GameModes.hpp"
#include "Gameplay/ZenGarden.hpp"
#include "LawnApp.hpp"
#include "SexyAppFramework/Common.hpp"
#include "SexyAppFramework/KeyCodes.hpp"
#include "SexyAppFramework/Widget.hpp"
#include "Widget/GameButton.hpp"
#include "Widget/SeedChooserScreen.hpp"

using namespace Sexy;

bool Board::IsPointVisible(int x, int /*y*/) {
  return mApp->mGameScene != GameScenes::SCENE_PLAYING || mApp->HasTrait(GameModeTraits::GARDEN) || (x >= 0 && x < mWidth);
}

void Board::MouseMove(int x, int y) {
  Widget::MouseMove(x, y);
  mChallenge->GetMinigame().MouseMove(x, y);
}

void Board::MouseDrag(int x, int y) {
  Widget::MouseDrag(x, y);
  mChallenge->GetMinigame().MouseMove(x, y);
}

void Board::MouseDown(int x, int y, int theClickCount) {
  Widget::MouseDown(x, y, theClickCount);
  mIgnoreMouseUp = !CanInteractWithBoardButtons();
  if (mTimeStopCounter > 0) {
    return;
  }

  HitResult aHitResult;
  mHitTest.MouseHitTest(x, y, &aHitResult);
#if LAWN_DEBUG_TOOLS
  if (aHitResult.mObjectType == GameObjectType::OBJECT_TYPE_NONE) {
    mDebug.SelectDebugZombie(x, y);
  }
#endif

  if (mChallenge->MouseDown(x, y, theClickCount, &aHitResult)) {
    return;
  }

  PlayBoardButtonSound(theClickCount);

  if (mApp->mGameScene == GameScenes::SCENE_LEVEL_INTRO && mApp->mSeedChooserScreen) {
    mApp->mSeedChooserScreen->CancelLawnView();
  }
  if (mApp->mGameScene == GameScenes::SCENE_ZOMBIES_WON) {
    mCutScene->ZombieWonClick();
    return;
  }
  if (mApp->mGameScene == GameScenes::SCENE_LEVEL_INTRO) {
    mCutScene->MouseDown(x, y);
  }

  if (mApp->mTodCheatKeys && mApp->mGameScene == GameScenes::SCENE_PLAYING &&
      (mApp->IsSurvivalMode() || mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_LAST_STAND) &&
      mCompletion.mNextSurvivalStageCounter > 0) {
    mDebug.HurryNextSurvivalStage();
  }

  mTools.HandleCursorClick(x, y, theClickCount, aHitResult);
}

void Board::PlayBoardButtonSound(int theClickCount) const {
  if (mMenuButton->IsMouseOver() && CanInteractWithBoardButtons() && theClickCount > 0) {
    mApp->PlaySample(Sexy::SOUND_GRAVEBUTTON);
  } else if (mStoreButton && mStoreButton->IsMouseOver() && CanInteractWithBoardButtons() && theClickCount > 0) {
    if (mApp->HasTrait(GameModeTraits::GARDEN)) {
      mApp->PlaySample(Sexy::SOUND_TAP);
    } else if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_LAST_STAND ||
               mApp->mGameMode == GameMode::GAMEMODE_UPSELL) {
      mApp->PlaySample(Sexy::SOUND_GRAVEBUTTON);
    }
  }
}

bool Board::CanInteractWithBoardButtons() const {
  if (mPaused || mApp->GetDialogCount() > 0) {
    return false;
  }

  if (mTools.mCursorObject->mCursorType != CursorType::CURSOR_TYPE_NORMAL &&
      mTools.mCursorObject->mCursorType != CursorType::CURSOR_TYPE_HAMMER &&
      mTools.mCursorObject->mCursorType != CursorType::CURSOR_TYPE_COBCANNON_TARGET) {
    return false;
  }

  if (mChallenge->mChallengeState == ChallengeState::STATECHALLENGE_ZEN_FADING) {
    return false;
  }

  return mApp->mGameMode == GameMode::GAMEMODE_UPSELL || mApp->mCrazyDaveState == CrazyDaveState::CRAZY_DAVE_OFF;
}

void Board::MouseUp(int x, int y, int theClickCount) {
  Widget::MouseUp(x, y, theClickCount);
  if (mIgnoreMouseUp) {
    mIgnoreMouseUp = false;
    return;
  }

  mChallenge->GetMinigame().MouseUp(x, y);

  if (CanInteractWithBoardButtons() && theClickCount > 0) {
    if (mMenuButton->IsMouseOver() && !mApp->GetDialog(static_cast<int>(Dialogs::DIALOG_GAME_OVER)) &&
        !mApp->GetDialog(static_cast<int>(Dialogs::DIALOG_LEVEL_COMPLETE))) {
      mMenuButton->mIsOver = false;
      mMenuButton->mIsDown = false;
      mTools.UpdateCursor();
      mTools.ClearCursor();
      if (mTutorial.mTutorialState == TutorialState::TUTORIAL_ZEN_GARDEN_COMPLETED) {
        mApp->FinishZenGardenToturial();
      } else if (!mApp->HasTrait(GameModeTraits::GARDEN) && mApp->mGameMode != GameMode::GAMEMODE_UPSELL) {
        mApp->PlaySample(Sexy::SOUND_PAUSE);
        mApp->DoNewOptions(false);
      } else {
        mApp->mBoardResult = BoardResult::BOARDRESULT_QUIT;
        mApp->DoBackToMain();
      }
    } else if (mStoreButton && mStoreButton->IsMouseOver()) {
      if (mApp->mGameMode == GameMode::GAMEMODE_UPSELL) {
        mApp->DoBackToMain();
      } else {
        mChallenge->GetMinigame().StoreButtonClicked();
      }
    }
  }
}

void Board::KeyDown(KeyCode theKey) {
  mDebug.DoTypingCheck(theKey);

  if (mApp->mGameScene == GameScenes::SCENE_LEVEL_INTRO && !mApp->HasTrait(GameModeTraits::GARDEN)) {
    mCutScene->KeyDown(theKey);
    if (mCutScene->IsInShovelTutorial()) {
      mTools.HandleKeyDown(theKey);
    }
  } else if (theKey == KeyCode::KEYCODE_RETURN || theKey == KeyCode::KEYCODE_SPACE) {
    if (IsScaryPotterDaveTalking() && mApp->mCrazyDaveMessageIndex != -1) {
      mChallenge->mScaryPotter.AdvanceCrazyDaveDialog();
    } else if (mApp->HasTrait(GameModeTraits::GARDEN)) {
      mApp->mZenGarden->AdvanceCrazyDaveDialog();
    } else if (theKey == KeyCode::KEYCODE_SPACE && mApp->CanPauseNow()) {
      mApp->PlaySample(Sexy::SOUND_PAUSE);
      mApp->DoPauseDialog();
    }
  } else if (theKey == KeyCode::KEYCODE_ESCAPE) {
    if (mTools.mCursorObject->mCursorType != CursorType::CURSOR_TYPE_NORMAL) {
      mTools.RefreshSeedPacketFromCursor();
    } else if (CanInteractWithBoardButtons() && mApp->mGameScene != GameScenes::SCENE_ZOMBIES_WON) {
      mApp->DoNewOptions(false);
    }
  } else {
    mTools.HandleKeyDown(theKey);
  }
}

void Board::KeyChar(SexyChar theChar) {
  mDebug.HandleCheatKey(theChar);
}
