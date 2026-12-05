#pragma once

#include "Common/ConstEnums.hpp"

class Board;
class SaveContext;
class Zombie;

namespace Sexy {
class Graphics;
}

class BoardCompletion {
public:
  explicit BoardCompletion(Board &theBoard) : mBoard(theBoard) {
  }

  int mBonusLawnMowersRemaining = 0;
  bool mFinalBossKilled = false;
  bool mLevelComplete = false;
  int mBoardFadeOutCounter = -1;
  int mNextSurvivalStageCounter = 0;
  int mScoreNextMowerCounter = 0;
  bool mLevelAwardSpawned = false;
  BoardResult mPrevBoardResult{};

  /// @brief Make the Zombies win
  /// @param theZombie The Zombie that will walk into the house
  void ZombiesWon(Zombie *theZombie = nullptr);
  /// @brief Draw the level title
  /// @param g Graphics object
  void DrawLevel(Sexy::Graphics *g) const;
  /// @brief Start the level fade-out sequence or go to the next stage in LastStand/IZombie/Vasebreaker/Survival
  void FadeOutLevel();
  /// @brief Draw the Fade-Out transition
  /// @param g Graphics object
  void DrawFadeOut(Sexy::Graphics *g) const;
  bool HasLevelAwardDropped() const;
  /// @brief Update the End Sequence (Timers, LawnMower Coins)
  void UpdateLevelEndSequence();
  /// @return Number of Survival Flags completed
  int GetSurvivalFlagsCompleted() const;
  /// @return True if it's the final Survival Stage, false otherwise, false otherwise
  bool IsFinalSurvivalStage() const;
  /// @brief Save the survival score to the current profile
  void SurvivalSaveScore() const;
  /// @brief Save the puzzle streak to the current profile
  void PuzzleSaveStreak() const;
  /// @return Is the current Vasebreaker Stage the final one
  /// @return True if it's the final Vasebreaker Stage, false otherwise
  bool IsFinalScaryPotterStage() const;
  /// @brief Get the Zombie that had entered the house
  /// @return The Zombie or nullptr if there is none
  Zombie *GetWinningZombie();
  /// @brief Is the current stage the final LastStand stage
  /// @return True if the stage is the final LastStand stage, false otherwise
  bool IsLastStandFinalStage() const;
  /// @brief Save to profile the values changed during gameplay
  void CompleteEndLevelSequenceForSaving();
  /// @brief Can we repick after the Survival Stage
  /// @return True if we can repick our seeds, false otherwise
  bool IsSurvivalStageWithRepick() const;
  /// @brief Can we repick/replant after the LastStand Stage
  /// @return True if we can repick/replant our seeds, false otherwise
  bool IsLastStandStageWithRepick() const;
  void Sync(SaveContext &theContext);

private:
  Board &mBoard;
};
