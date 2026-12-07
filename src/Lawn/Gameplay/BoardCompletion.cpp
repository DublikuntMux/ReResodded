#include "Gameplay/BoardCompletion.hpp"

#include <memory>
#include <string>

#include "Common/ConstEnums.hpp"
#include "Common/GameConstants.hpp"
#include "Common/Resources.hpp"
#include "Gameplay/AdventureLevels.hpp"
#include "Gameplay/Board.hpp"
#include "Gameplay/Challenge.hpp"
#include "Gameplay/CursorObject.hpp"
#include "Gameplay/Cutscene.hpp"
#include "Gameplay/GameModes.hpp"
#include "Gameplay/LawnGridSize.hpp"
#include "Gameplay/MessageWidget.hpp"
#include "LawnApp.hpp"
#include "Objects/Coin.hpp"
#include "Objects/CoinType.hpp"
#include "Objects/LawnMower.hpp"
#include "Objects/SeedPacket.hpp"
#include "Save/PlayerInfo.hpp"
#include "Save/SaveContext.hpp"
#include "SexyAppFramework/Common.hpp"
#include "SexyAppFramework/Graphics.hpp"
#include "SexyAppFramework/SexyAppBase.hpp"
#include "SexyAppFramework/SoundInstance.hpp"
#include "SexyAppFramework/SoundManager.hpp"
#include "System/Achievements.hpp"
#include "System/Music.hpp"
#include "TodLib/Reanimator.hpp"
#include "TodLib/TodCommon.hpp"
#include "TodLib/TodDebug.hpp"
#include "TodLib/TodFoley.hpp"
#include "TodLib/TodStringFile.hpp"
#include "Widget/AwardScreen.hpp"
#include "Widget/ChallengeScreen.hpp"
#include "Widget/GameButton.hpp"
#include "Widget/LawnDialog.hpp"

using namespace Sexy;

void BoardCompletion::UpdateLevelEndSequence() {
  if (mNextSurvivalStageCounter > 0) {
    if (!mBoard.IsScaryPotterDaveTalking()) {
      mNextSurvivalStageCounter--;
      if (mBoard.mApp->IsAdventureMode() && mBoard.mApp->IsScaryPotterLevel() && mNextSurvivalStageCounter == 300) {
        mBoard.mApp->CrazyDaveEnter();
        mBoard.mApp->CrazyDaveTalkIndex(mBoard.mChallenge->mSurvivalStage == 0 ? 2700 : 2800);
        mBoard.mChallenge->PuzzleNextStageClear();
        mNextSurvivalStageCounter = 100;
      }
    }

    if (mNextSurvivalStageCounter == 1 && mBoard.mApp->IsSurvivalMode()) {
      mBoard.TryToSaveGame();
    }

    if (mNextSurvivalStageCounter == 0) {
      mBoard.mChallenge->GetMinigame().StartNextStage();
      return;
    }
  }

  if (mBoardFadeOutCounter < 0) {
    return;
  }

  mBoardFadeOutCounter--;
  if (mBoardFadeOutCounter == 0) {
    mLevelComplete = true;
    return;
  }
  if ((mBoardFadeOutCounter == 300) && (!IsSurvivalStageWithRepick() &&
                                        !GetAdventureLevel(mBoard.mLevel).EndsWithNote())) {
    mBoard.mApp->PlaySample(Sexy::SOUND_LIGHTFILL);
  }

  if (mScoreNextMowerCounter > 0) {
    mScoreNextMowerCounter--;
    if (mScoreNextMowerCounter != 0) {
      return;
    }
  }

  if (mBoard.mBank.CanDropLoot() && !IsSurvivalStageWithRepick()) {
    mScoreNextMowerCounter = 40;
    LawnMower *aLawnMower = mBoard.GetBottomLawnMower();
    if (aLawnMower) {
      mBoard.AddCoin(static_cast<int>(aLawnMower->mPosX + 40), static_cast<int>(aLawnMower->mPosY + 40), CoinType::Of<Coins::Gold>(),
                     CoinMotion::COIN_MOTION_LAWNMOWER_COIN);
      SoundInstance *aSoundInstance = mBoard.mApp->mSoundManager->GetSoundInstance(Sexy::SOUND_POINTS);
      if (aSoundInstance) {
        aSoundInstance->Play(false, true);
        float const aPitch = ClampFloat(6 - mBoard.CountUntriggerLawnMowers(), 0.0f, 6.0f);
        aSoundInstance->AdjustPitch(aPitch);
      }
      aLawnMower->Die();
    }
  }
}

void BoardCompletion::CompleteEndLevelSequenceForSaving() {
  if (mBoard.mBank.CanDropLoot()) {
    for (LawnMower const *aLawnMower : mBoard.LawnMowers()) {
      if (aLawnMower->mMowerState != LawnMowerState::MOWER_TRIGGERED &&
          aLawnMower->mMowerState != LawnMowerState::MOWER_SQUISHED) {
        int const aCoinValue = Coin::GetCoinValue(CoinType::Of<Coins::Gold>());
        mBoard.mApp->mPlayerInfo->AddCoins(aCoinValue);
        mBoard.mStats.mCoinsCollected += aCoinValue;
      }
    }
  }

  for (Coin *aCoin : mBoard.Coins()) {
    if (aCoin->mIsBeingCollected) {
      aCoin->ScoreCoin();
    } else {
      aCoin->Die();
    }
  }

  mBoard.mApp->UpdatePlayerProfileForFinishingLevel();
}

void BoardCompletion::FadeOutLevel() {
  if (mBoard.mApp->mGameScene != GameScenes::SCENE_PLAYING) {
    mBoard.mTools.RefreshSeedPacketFromCursor();
    mBoard.mApp->mLastLevelStats->Reset();
    mLevelComplete = true;
  }

  bool const aIsScaryPotterRepick = mBoard.mApp->IsScaryPotterLevel() && !IsFinalScaryPotterStage();
  if (!aIsScaryPotterRepick && !IsSurvivalStageWithRepick() && !IsLastStandStageWithRepick() &&
      !LawnApp::IsEndlessIZombie(mBoard.mApp->mGameMode)) {
    mBoard.mApp->mMusic->StopAllMusic();
    if ((mBoard.mApp->IsAdventureMode() && mBoard.mLevel == FINAL_LEVEL) || mBoard.mApp->TrophiesNeedForGoldSunflower() == 1) {
      mBoard.mApp->PlayFoley(FoleyType::FOLEY_FINAL_FANFARE);
    } else {
      mBoard.mApp->PlayFoley(FoleyType::FOLEY_WINMUSIC);
    }
  }

  if (aIsScaryPotterRepick) {
    mNextSurvivalStageCounter = 500;
    if (mBoard.mApp->IsAdventureMode()) {
      mBoard.mTutorial.ClearAdvice(AdviceType::ADVICE_NONE);
    } else {
      mLevelAwardSpawned = true;
      std::string const aStreakStr =
          LawnApp::IsEndlessScaryPotter(mBoard.mApp->mGameMode) ? "[ADVICE_MORE_SCARY_POTS]" : "[ADVICE_3_IN_A_ROW]";
      std::string const aMessage = TodReplaceNumberString(aStreakStr, "{STREAK}", mBoard.mChallenge->mSurvivalStage + 1);
      PuzzleSaveStreak();
      mBoard.mTutorial.ClearAdvice(AdviceType::ADVICE_NONE);
      mBoard.mTutorial.DisplayAdvice(aMessage, MessageStyle::MESSAGE_STYLE_BIG_MIDDLE, AdviceType::ADVICE_NONE);
    }
    return;
  }

  if (LawnApp::IsEndlessIZombie(mBoard.mApp->mGameMode)) {
    mNextSurvivalStageCounter = 500;
    std::string const aMessage =
        TodReplaceNumberString("[ADVICE_MORE_IZOMBIE]", "{STREAK}", mBoard.mChallenge->mSurvivalStage + 1);
    PuzzleSaveStreak();
    mBoard.mTutorial.ClearAdvice(AdviceType::ADVICE_NONE);
    mBoard.mTutorial.DisplayAdvice(aMessage, MessageStyle::MESSAGE_STYLE_BIG_MIDDLE, AdviceType::ADVICE_NONE);
    return;
  }

  if (IsLastStandStageWithRepick()) {
    mNextSurvivalStageCounter = 500;
    mBoard.mChallenge->mLastStand.CompletedStage();
    return;
  }

  if (!IsSurvivalStageWithRepick()) {
    mBoard.mTools.RefreshSeedPacketFromCursor();
    mBoard.mApp->mLastLevelStats->mUnusedLawnMowers = mBoard.CountUntriggerLawnMowers();

    mBoardFadeOutCounter = 600;
    if (GetAdventureLevel(mBoard.mLevel).EndsWithNote()) {
      mBoardFadeOutCounter = 500;
    }

    if (mBoard.mBank.CanDropLoot()) {
      mScoreNextMowerCounter = 200;
    }

    for (Coin *aCoin : mBoard.Coins()) {
      aCoin->TryAutoCollectAfterLevelAward();
    }
  } else {
    TOD_ASSERT(mBoard.mApp->IsSurvivalMode());
    mNextSurvivalStageCounter = 500;
    mBoard.mTutorial.DisplayAdvice("[ADVICE_MORE_ZOMBIES]", MessageStyle::MESSAGE_STYLE_BIG_MIDDLE, AdviceType::ADVICE_NONE);
    mBoard.mApp->mMusic->FadeOut(500);
    mBoard.mApp->PlaySample(Sexy::SOUND_HUGE_WAVE);
    for (int aRow = 0; aRow < MAX_GRID_SIZE_Y; aRow++) {
      mBoard.mIce.mIceTimer[aRow] = mNextSurvivalStageCounter;
    }
  }

  mBoard.mApp->SetCursor(CURSOR_POINTER);
}

int BoardCompletion::GetSurvivalFlagsCompleted() const {
  int const aWavesPerFlag = mBoard.mWaves.GetNumWavesPerFlag();
  int const aFlagsCompleted = mBoard.mChallenge->mSurvivalStage * mBoard.mWaves.GetNumWavesPerSurvivalStage() / aWavesPerFlag;
  int aCurrentWave = mBoard.mWaves.mCurrentWave;
  if (mBoard.mWaves.IsFlagWave(aCurrentWave - 1) && mBoardFadeOutCounter < 0 && (mNextSurvivalStageCounter == 0)) {
    aCurrentWave -= 1;
  }
  return aCurrentWave / aWavesPerFlag + aFlagsCompleted;
}

void BoardCompletion::SurvivalSaveScore() const {
  if (!mBoard.mApp->IsSurvivalMode()) {
    return;
  }

  int const aChallengeIdx = mBoard.mApp->GetCurrentChallengeIndex();
  if (aChallengeIdx < 0 || aChallengeIdx >= static_cast<int>(GameMode::NUM_GAME_MODES)) {
    return;
  }

  int const aFlagsCompleted = GetSurvivalFlagsCompleted();
  int &aFlagsRecord = mBoard.mApp->mPlayerInfo->mChallengeRecords[aChallengeIdx];
  if (aFlagsCompleted > aFlagsRecord) {
    aFlagsRecord = aFlagsCompleted;
    mBoard.mApp->WriteCurrentUserConfig();
  }
}

void BoardCompletion::PuzzleSaveStreak() const {
  if (!mBoard.mApp->IsPuzzleMode() || !mBoard.mApp->HasTrait(GameModeTraits::ENDLESS)) {
    return;
  }

  int const aChallengeIdx = mBoard.mApp->GetCurrentChallengeIndex();
  if (aChallengeIdx < 0 || aChallengeIdx >= static_cast<int>(GameMode::NUM_GAME_MODES)) {
    return;
  }

  int const aStreak = mBoard.mChallenge->mSurvivalStage + 1;
  int &aRecord = mBoard.mApp->mPlayerInfo->mChallengeRecords[aChallengeIdx];
  if (aStreak > aRecord) {
    aRecord = aStreak;
    mBoard.mApp->WriteCurrentUserConfig();
  }
}

void BoardCompletion::ZombiesWon(Zombie *theZombie) {
  if (mBoard.mApp->mGameScene == GameScenes::SCENE_ZOMBIES_WON) {
    return;
  }

  mBoard.mTutorial.ClearAdvice(AdviceType::ADVICE_NONE);
  mBoard.mApp->mBoardResult = BoardResult::BOARDRESULT_LOST;

  for (Zombie *aZombie : mBoard.Zombies()) {
    if (aZombie == theZombie) {
      continue;
    }

    if ((aZombie->GetZombieRect().mX < -50 || aZombie->mZombiePhase == ZombiePhase::PHASE_RISING_FROM_GRAVE ||
         aZombie->mZombiePhase == ZombiePhase::PHASE_DANCER_RISING) &&
        (aZombie->IsGargantuar() &&
         aZombie->IsDeadOrDying() && aZombie->mPosX < 140)) {
      aZombie->DieNoLoot();
    }
  }
  SurvivalSaveScore();

  std::string const aGameOverMsg = mBoard.mChallenge->GetMinigame().GetGameOverMessage();
  if (aGameOverMsg.empty()) {
    mBoard.mApp->mGameScene = GameScenes::SCENE_ZOMBIES_WON;
    if (theZombie) {
      theZombie->WalkIntoHouse();
    }

    mBoard.mTutorial.ClearAdvice(AdviceType::ADVICE_NONE);
    mBoard.mCutScene->StartZombiesWon();
    mBoard.FreezeEffectsForCutscene(true);
    mBoard.mTutorial.TutorialArrowRemove();
    mBoard.mTools.UpdateCursor();
    return;
  }

  mBoard.mApp->AddDialog(std::make_unique<GameOverDialog>(mBoard.mApp, aGameOverMsg, true), &GameOverDialog::KEY);

  mBoard.mApp->mMusic->StopAllMusic();
  mBoard.StopAllZombieSounds();
  mBoard.mApp->PlaySample(Sexy::SOUND_LOSEMUSIC);

  ReanimatorEnsureDefinitionLoaded(ReanimationType::REANIM_ZOMBIES_WON, true);
  Reanimation *aReanim =
      mBoard.mApp->AddReanimation(-BOARD_OFFSET, 0, Board::MakeRenderOrder(RenderLayer::RENDER_LAYER_SCREEN_FADE, 0, 0),
                                  ReanimationType::REANIM_ZOMBIES_WON);
  aReanim->mLoopType = ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD;
  ReanimatorTrackInstance *aFullscreenTrack = aReanim->GetTrackInstanceByName("fullscreen");
  if (aFullscreenTrack) {
    aFullscreenTrack->mTrackColor = Color::BLACK;
  }
  aReanim->SetFramesForLayer("anim_screen");
}

bool BoardCompletion::IsFinalScaryPotterStage() const {
  if (!mBoard.mApp->IsScaryPotterLevel()) {
    return false;
  }

  if (mBoard.mApp->IsAdventureMode()) {
    return mBoard.mChallenge->mSurvivalStage == 2;
  }

  return !LawnApp::IsEndlessScaryPotter(mBoard.mApp->mGameMode);
}

bool BoardCompletion::IsFinalSurvivalStage() const {
  if (!mBoard.mApp->IsSurvivalMode()) {
    return false;
  }

  int const aFlags = mBoard.mWaves.GetNumWavesPerSurvivalStage() * (mBoard.mChallenge->mSurvivalStage + 1) / mBoard.mWaves.GetNumWavesPerFlag();
  if (LawnApp::IsSurvivalNormal(mBoard.mApp->mGameMode)) {
    return aFlags >= 5;
  }
  if (LawnApp::IsSurvivalHard(mBoard.mApp->mGameMode)) {
    return aFlags >= 10;
  }

  return false;
}

bool BoardCompletion::IsLastStandFinalStage() const {
  return mBoard.mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_LAST_STAND &&
         mBoard.mChallenge->mSurvivalStage == LAST_STAND_FLAGS - 1;
}

bool BoardCompletion::IsSurvivalStageWithRepick() const {
  return mBoard.mApp->IsSurvivalMode() && !IsFinalSurvivalStage();
}

bool BoardCompletion::IsLastStandStageWithRepick() const {
  return mBoard.mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_LAST_STAND && !IsLastStandFinalStage();
}

bool BoardCompletion::HasLevelAwardDropped() const {
  return mLevelAwardSpawned || mNextSurvivalStageCounter > 0 || mBoardFadeOutCounter >= 0;
}

Zombie *BoardCompletion::GetWinningZombie() {
  for (Zombie *aZombie : mBoard.Zombies()) {
    if (aZombie->mFromWave == Zombie::ZOMBIE_WAVE_WINNER) {
      return aZombie;
    }
  }
  return nullptr;
}

void BoardCompletion::DrawLevel(Graphics *g) const {
  std::string aLevelStr;
  if (mBoard.mApp->IsAdventureMode()) {
    aLevelStr = TodReplaceString("[ADVENTURE_LEVEL]", "{STAGE}", Trim(LawnApp::GetStageString(mBoard.mLevel)));
  } else {
    aLevelStr = TodStringTranslate(mBoard.mApp->GetCurrentChallengeDef().mChallengeName);
    std::string aProgress;
    if (mBoard.mApp->IsSurvivalMode() || mBoard.mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_LAST_STAND) {
      int const aFlags = GetSurvivalFlagsCompleted();
      if (aFlags > 0) {
        std::string const aFlagStr = LawnApp::Pluralize(aFlags, "[ONE_FLAG]", "[COUNT_FLAGS]");
        aProgress = TodReplaceString("[FLAGS_COMPLETED]", "{FLAGS}", aFlagStr);
      }
    } else if (mBoard.mApp->IsPuzzleMode() && mBoard.mApp->HasTrait(GameModeTraits::ENDLESS)) {
      int aStreak = mBoard.mChallenge->mSurvivalStage;
      if (mNextSurvivalStageCounter > 0) {
        aStreak++;
      }
      if (aStreak > 0) {
        aProgress = TodReplaceNumberString("[ENDLESS_STREAK]", "{STREAK}", aStreak);
      }
    }
    if (!aProgress.empty()) {
      const std::string aLevelProgress = TodReplaceString("[LEVELS_COMPLETED]", "{CHALLENGE}", aLevelStr);
      aLevelStr = TodReplaceString(aLevelProgress, "{PROGRESS}", aProgress);
    }
  }

  int aPosX = 780;
  int aPosY = 595;
  if (mBoard.mWaves.HasProgressMeter()) {
    aPosX = 593;
  }
  if (mBoard.mChallenge->mChallengeState == ChallengeState::STATECHALLENGE_ZEN_FADING) {
    aPosY += TodAnimateCurve(50, 0, mBoard.mChallenge->mChallengeStateCounter, 0, 50, TodCurves::CURVE_EASE_IN_OUT);
  }
  TodDrawString(g, aLevelStr, aPosX, aPosY, Sexy::FONT_HOUSEOFTERROR16, Color(224, 187, 98),
                DrawStringJustification::DS_ALIGN_RIGHT);
}

void BoardCompletion::DrawFadeOut(Graphics *g) const {
  if (mBoardFadeOutCounter < 0 || IsSurvivalStageWithRepick()) {
    return;
  }

  int const anAlpha = TodAnimateCurve(200, 0, mBoardFadeOutCounter, 0, 255, TodCurves::CURVE_LINEAR);
  if (GetAdventureLevel(mBoard.mLevel).EndsWithNote()) {
    g->SetColor(Color(0, 0, 0, anAlpha));
  } else {
    g->SetColor(Color(255, 255, 255, anAlpha));
  }
  g->FillRect(mBoard.mApp->mScreenBounds);
}

void BoardCompletion::Sync(SaveContext &theContext) {
  SYNC(mBonusLawnMowersRemaining);
  SYNC(mFinalBossKilled);
  SYNC(mLevelComplete);
  SYNC(mBoardFadeOutCounter);
  SYNC(mNextSurvivalStageCounter);
  SYNC(mScoreNextMowerCounter);
  SYNC(mLevelAwardSpawned);
  SYNC(mPrevBoardResult);
}
