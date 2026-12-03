#pragma once

#include <string>

#include "Common/ConstEnums.hpp"
#include "Gameplay/Minigames/Minigame.hpp"
#include "Objects/PlantType.hpp"
#include "Objects/ZombieType.hpp"
#include "TodLib/FilterEffect.hpp"

class GridItem;

inline constexpr int I_ZOMBIE_WINNING_SCORE = 5;

// The player places the zombies, which have to eat the brains behind the plants
class IZombie : public Minigame {
public:
  using Minigame::Minigame;

  void InitLevel() override;
  void StartLevel() override;
  void Update() override;
  void DrawBackdrop(Sexy::Graphics *g) override;
  PlantingReason CanPlantAt(int theGridX, int theGridY, SeedType theSeedType) override;
  std::string GetProgressText() override;
  std::string GetGameOverMessage() override;
  void StartNextStage() override;
  void LevelAwardSpawned(Coin *theAward) override {
  }

  /// @brief Place a zombie on the board in I-Zombie mode
  /// @param theZombieType The type of zombie to place
  /// @param theGridX The grid X coordinate
  /// @param theGridY The grid Y coordinate
  void PlaceZombie(ZombieType theZombieType, int theGridX, int theGridY);

  /// @brief Handle mouse down in I-Zombie mode (place zombie on click)
  /// @param theX The screen X coordinate
  /// @param theY The screen Y coordinate
  /// @param theClickCount The number of clicks
  void MouseDownWithZombie(int theX, int theY, int theClickCount);

  /// @brief Setup a plant for I-Zombie mode (freeze reanim, arm potato mine)
  /// @param thePlant The plant to setup
  void SetupPlant(Plant *thePlant);

  /// @brief Place a single plant in I-Zombie mode at a specific grid square
  /// @param theSeedType The type of plant to place
  /// @param theGridX The grid X coordinate
  /// @param theGridY The grid Y coordinate
  void PlacePlantInSquare(SeedType theSeedType, int theGridX, int theGridY = -1);

  /// @brief Place multiple plants randomly in I-Zombie mode
  /// @param theSeedType The type of plant to place
  /// @param theCount The number of plants to place
  /// @param theGridY Optional row restriction (-1 for any row)
  void PlacePlants(SeedType theSeedType, int theCount, int theGridY = -1);

  /// @brief Apply a filter effect to all reanimations of a plant in I-Zombie
  /// @param thePlant The plant to apply the filter to
  /// @param theFilterEffect The filter effect to apply
  void SetPlantFilterEffect(Plant *thePlant, FilterEffect theFilterEffect);

  /// @brief Draw a plant in I-Zombie mode with a zombie-like palette
  /// @param g The graphics context to draw with
  /// @param thePlant The plant to draw
  void DrawPlant(Sexy::Graphics *g, Plant *thePlant);

  GridItem *GetBrainTarget(Zombie *theZombie);

  /// @brief Score a brain collection and check for win condition
  /// @param theBrain The brain grid item that was scored
  void ScoreBrain(GridItem *theBrain);

  /// @brief Handle a zombie eating a brain in I-Zombie mode
  /// @param theZombie The zombie eating the brain
  /// @return True if the zombie ate a brain, false otherwise
  bool EatBrain(Zombie *theZombie);

  /// @brief Drop sun from a sunflower when it is eaten in I-Zombie mode
  /// @param thePlant The plant that was eaten
  void PlantDropRemainingSun(Plant *thePlant);

  /// @brief Squish an I-Zombie brain with the cursor
  /// @param theBrain The brain grid item to squish
  void SquishBrain(GridItem *theBrain);

private:
  void AddBrains();
  void PlaceEndlessPlants();
};
