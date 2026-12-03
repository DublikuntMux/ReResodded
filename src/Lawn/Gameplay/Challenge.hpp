#pragma once

#include <span>

#include "Common/ConstEnums.hpp"
#include "Gameplay/Minigames/ArtChallenge.hpp"
#include "Gameplay/Minigames/Beghouled.hpp"
#include "Gameplay/Minigames/ConveyorBelt.hpp"
#include "Gameplay/Minigames/FinalBoss.hpp"
#include "Gameplay/Minigames/IZombie.hpp"
#include "Gameplay/Minigames/LastStand.hpp"
#include "Gameplay/Minigames/Minigame.hpp"
#include "Gameplay/Minigames/PortalCombat.hpp"
#include "Gameplay/Minigames/ScaryPotter.hpp"
#include "Gameplay/Minigames/SlotMachine.hpp"
#include "Gameplay/Minigames/Squirrel.hpp"
#include "Gameplay/Minigames/TreeOfWisdom.hpp"
#include "Gameplay/Minigames/WallnutBowling.hpp"
#include "Gameplay/Minigames/Weather.hpp"
#include "Gameplay/Minigames/WhackAZombie.hpp"
#include "Gameplay/Minigames/ZenGardenLevel.hpp"
#include "Gameplay/Minigames/Zombiquarium.hpp"
#include "Objects/ZombieType.hpp"

class SaveContext;

inline constexpr int MAX_PICK_GRID_SIZE = 50;

class LawnApp;
class Board;
class Plant;
class Zombie;
class GridItem;
class SeedPacket;
class HitResult;

// What the survival, minigame and puzzle levels have in common
class Challenge {
public:
  LawnApp *mApp;
  Board *mBoard;
  ChallengeState mChallengeState = ChallengeState::STATECHALLENGE_NORMAL;
  int mChallengeStateCounter = 0;
  int mChallengeScore = 0;
  int mSurvivalStage = 0;

  // The minigames, GetMinigame() is the one being played
  Minigame mOrdinaryLevel{*this};
  Beghouled mBeghouled{*this};
  IZombie mIZombie{*this};
  ScaryPotter mScaryPotter{*this};
  WhackAZombie mWhackAZombie{*this};
  TreeOfWisdom mTreeOfWisdom{*this};
  SlotMachine mSlotMachine{*this};
  Zombiquarium mZombiquarium{*this};
  Squirrel mSquirrel{*this};
  PortalCombat mPortalCombat{*this};
  Weather mWeather{*this};
  ConveyorBelt mConveyorBelt{*this};
  WallnutBowling mWallnutBowling{*this};
  ArtChallenge mArtChallenge{*this};
  LastStand mLastStand{*this};
  FinalBoss mFinalBoss{*this};
  ZenGardenLevel mZenGardenLevel{*this};

  explicit Challenge(Board &theBoard);

  /// @brief Get the minigame that the level plays
  /// @return The minigame, one that does nothing special in an ordinary level
  Minigame &GetMinigame();

  /// @brief Start the challenge level and apply challenge-specific startup behavior
  void StartLevel();

  /// @brief Handle mouse down events for challenge-specific interactions
  /// @param x The screen X coordinate
  /// @param y The screen Y coordinate
  /// @param theClickCount The number of clicks
  /// @param theHitResult The hit test result
  /// @return True if the mouse down was handled by the challenge, false otherwise
  bool MouseDown(int x, int y, int theClickCount, HitResult *theHitResult);

  /// @brief Main update function for the challenge system
  void Update();

  /// @brief Initialize zombie waves for survival mode based on current stage
  void InitZombieWavesSurvival() const;

  /// @brief Initialize zombie waves for the current game mode
  void InitZombieWaves();

  /// @brief Initialize challenge-specific state based on the current game mode
  void InitLevel();

  /// @brief Spawn the next zombie wave with challenge-specific modifications
  void SpawnZombieWave() const;

  /// @brief Spawn a random grave on the board for Grave Danger challenge
  void GraveDangerSpawnRandomGrave() const;

  /// @brief Spawn a grave at the specified grid position
  /// @param theGridX The grid X coordinate
  /// @param theGridY The grid Y coordinate
  void GraveDangerSpawnGraveAt(int theGridX, int theGridY) const;

  /// @brief Spawn the level award (trophy/money bag) at a grid position
  /// @param theGridX The grid X coordinate
  /// @param theGridY The grid Y coordinate
  void SpawnLevelAward(int theGridX, int theGridY);

  /// @brief Add wallnut plants across the board for Shovel/Wallnut Bowling modes
  void ShovelAddWallnuts() const;

  /// @brief Clear the board and advance to the next puzzle/I-Zombie stage
  void PuzzleNextStageClear();

  /// @brief Execute stage completion (award prize or fade to next stage)
  /// @param theGridX The grid X coordinate of the completion trigger
  /// @param theGridY The grid Y coordinate of the completion trigger
  void PuzzlePhaseComplete(int theGridX, int theGridY) const;

  /// @brief Check if the current puzzle stage awards a prize (every N stages)
  /// @return True if this stage should award a prize instead of clearing, false otherwise
  bool PuzzleIsAwardStage() const;

  void SlideInSeedBank() const;

  void Sync(SaveContext &theContext);

private:
  void StartZombieCountDown() const;
  void CoverLandRowsWithIce() const;
  void DisplayGoalAdvice() const;
  void AllowZombies(std::span<const ZombieType> theZombieTypes) const;
};
