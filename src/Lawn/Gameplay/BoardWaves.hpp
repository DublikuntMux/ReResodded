#pragma once

#include <array>

#include "Common/ObjectType.hpp"
#include "Gameplay/LawnGridSize.hpp"
#include "Objects/ZombieType.hpp"
#include "TodLib/TodCommon.hpp"

class Board;
class SaveContext;
class Zombie;
namespace Sexy {
class Graphics;
}

inline constexpr int MAX_ZOMBIES_IN_WAVE = 400;
inline constexpr int MAX_ZOMBIE_WAVES = 100;
inline constexpr int PROGRESS_METER_COUNTER = 150;

struct ZombiePicker {
  int mZombieCount;
  int mZombiePoints;
  TypeArray<Zombie, int> mZombieTypeCount;
  TypeArray<Zombie, int> mAllWavesZombieTypeCount;
};

void ZombiePickerInitForWave(ZombiePicker *theZombiePicker);
void ZombiePickerInit(ZombiePicker *theZombiePicker);

struct BungeeDropGrid {
  std::array<TodWeightedGridArray, MAX_GRID_SIZE_X * MAX_GRID_SIZE_Y> mGridArray;
  int mGridArrayCount;
};

class BoardWaves {
public:
  explicit BoardWaves(Board &theBoard) : mBoard(theBoard) {
  }

  std::array<int, MAX_GRID_SIZE_Y> mWaveRowGotLawnMowered{};
  std::array<TodSmoothArray, MAX_GRID_SIZE_Y> mRowPickingArray{};
  std::array<std::array<ZombieType, MAX_ZOMBIES_IN_WAVE>, MAX_ZOMBIE_WAVES> mZombiesInWave{};
  TypeArray<Zombie, bool> mZombieAllowed{};
  int mNumWaves = 0;
  int mRiseFromGraveCounter = 0;
  int mCurrentWave = 0;
  int mTotalSpawnedWaves = 0;
  int mLastBungeeWave = 0;
  int mZombieHealthToNextWave = 0;
  int mZombieHealthWaveStart = 0;
  int mZombieCountDown = 0;
  int mZombieCountDownStart = 0;
  int mHugeWaveCountDown = 0;
  int mProgressMeterWidth = 0;
  int mFlagRaiseCounter = 0;
  int mFinalWaveSoundCounter = 0;

  /// @return Get the ZombieType that will rise of the grave if we have theZombiePoints available
  ZombieType PickGraveRisingZombieType(int theZombiePoints);
  /// @return Get the ZombieType based on theWaveIndex and available theZombiePoints
  ZombieType PickZombieType(int theZombiePoints, int theWaveIndex, ZombiePicker *theZombiePicker);
  /// @return	Row Index for theZombieType
  int PickRowForNewZombie(ZombieType theZombieType);
  Zombie *AddZombie(ZombieType theZombieType, int theFromWave);
  /// @brief Add a zombie of the current wave that comes out of the bushes
  void AddWalkingZombie(ZombieType theZombieType);
  /// @brief Spawn a wave of Zombies
  void SpawnZombieWave();
  /// @brief Spawn all final-flag Zombies from the GraveStones
  void SpawnZombiesFromGraves();
  /// @brief Draw the progress bar
  /// @param g Graphics object
  void DrawProgressMeter(Sexy::Graphics *g) const;
  /// @brief Update the Zombie Spawning
  void UpdateZombieSpawning();
  /// @return	True if theRow can have a theZombieType
  bool RowCanHaveZombieType(int theRow, ZombieType theZombieType);
  /// @brief Get the number of Zombies in a wave
  /// @param theWaveIndex The wave to count
  /// @return The number of Zombies in the wave
  int NumberZombiesInWave(int theWaveIndex);
  /// @return The total amount of health that the Zombies from theWaveIndex have
  int TotalZombiesHealthInWave(int theWaveIndex) const;
  /// @brief Can we spawn a BobsledZombie
  /// @return True if the requirments are met, false otherwise
  bool CanAddBobSled();
  /// @brief Initiates the level's zombie waves
  void PickZombieWaves();
  /// @brief Update the progress meter values
  void UpdateProgressMeter();
  /// @return True if theZombieType can spawn in theLevel, false otherwise
  bool CanZombieSpawnOnLevel(ZombieType theZombieType, int theLevel) const;
  bool IsZombieWaveDistributionOk();
  /// @brief Setup the Zombie waves
  void InitZombieWaves();
  /// @brief Setup the Zombie waves for a specific level
  void InitZombieWavesForLevel(int theForLevel);
  /// @brief Is the specified ZombieType Pool-Only
  /// @param theZombieType The ZombieType to check
  /// @return True if the ZombieType can only appear in the Pool, false otherwise
  static bool IsZombieTypePoolOnly(ZombieType theZombieType);
  /// @return Get the ZombieType introduced in this level or ZombieType() if none
  ZombieType GetIntroducedZombieType() const;
  /// @brief Announce a new incoming wave
  void NextWaveComing();
  /// @return True if a BungeeZombie is targetting this cell, false otherwise
  /// @param theGridX The Grid X Coordinate
  /// @param theGridY The Grid Y Coordinate
  bool BungeeIsTargetingCell(int theGridX, int theGridY);
  /// @return True if the level can have a progress bar, false otherwise
  bool HasProgressMeter() const;
  /// @return True if the given wave index is a flag wave, false otherwise
  bool IsFlagWave(int theWaveNumber) const;
  /// @brief Spawn the end-flag Zombies from the pool
  void SpawnZombiesFromPool();
  /// @brief Spawn all final-flag Zombies from the Sky
  void SpawnZombiesFromSky();
  /// @brief Drop a BungeeZombie with a theZombieType on the Board
  /// @param theBungeeDropGrid Struct containing weighted arrays for determining the spot
  /// @param theZombieType The ZombieType that is dropped by the Bungee
  void BungeeDropZombie(BungeeDropGrid *theBungeeDropGrid, ZombieType theZombieType);
  /// @brief Setup the Stuct for determining BungeeZombie dropping
  /// @param theBungeeDropGrid Struct that is getting initialized
  static void SetupBungeeDrop(BungeeDropGrid *theBungeeDropGrid);
  /// @brief Insert a ZombieType into a specific wave
  /// @param theZombieType The ZombieType to add into the wave
  /// @param theWaveNumber The wave to insert into
  /// @param theZombiePicker The picker instance
  void PutZombieInWave(ZombieType theZombieType, int theWaveNumber, ZombiePicker *theZombiePicker);
  /// @brief Fill the wave with missing ZombieTypes
  /// @param theWaveNumber The wave to insert into
  /// @param theZombiePicker The picker instance
  void PutInMissingZombies(int theWaveNumber, ZombiePicker *theZombiePicker);
  /// @brief Get the number of spawn waves per Survival Stage
  /// @return Number of waves per Survival Stage
  int GetNumWavesPerSurvivalStage() const;
  /// @brief Does the progress meter can have flags
  /// @return True if the progress meter can have flags, false otherwise
  bool ProgressMeterHasFlags() const;
  /// @brief Get the number of spawn waves per flag
  /// @return Number of waves
  int GetNumWavesPerFlag() const;
  /// @brief Is the specified ZombieType spawned only
  /// @param theZombieType The ZombieType to check
  /// @return True if the ZombieType can only be spawned by other Zombies, false otherwise
  static bool IsZombieTypeSpawnedOnly(ZombieType theZombieType);
  void Sync(SaveContext &theContext);

private:
  Board &mBoard;
  int PickNumWaves() const;
  int GetBaseZombiePoints(int theWave) const;
  int GetZombiePointsMultiplier() const;
  bool ShouldIntroduceZombieInWave(ZombieType theIntroZombieType, int theWave) const;
  void PutZombiesInWave(ZombieType theZombieType, int theCount, int theWave, ZombiePicker &theZombiePicker);
  void PutColumnZombiesInWave(int theWave, ZombiePicker &theZombiePicker);
  void PickZombieWave(int theWave, ZombieType theIntroZombieType, ZombiePicker &theZombiePicker);
  bool UpdateHugeWaveCountDown();
  void StartZombieCountDown();
};
