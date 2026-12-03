#pragma once

#include "Common/ConstEnums.hpp"
#include "Gameplay/Minigames/Minigame.hpp"
#include "Objects/PlantType.hpp"

// The plants have to form a picture
class ArtChallenge : public Minigame {
public:
  using Minigame::Minigame;

  void StartLevel() override;
  void DrawBackdrop(Sexy::Graphics *g) override;
  PlantingReason CanPlantAt(int theGridX, int theGridY, SeedType theSeedType) override;
  void PlantAdded(Plant *thePlant) override;

  /// @brief Get the seed type required for an art challenge at a grid position
  /// @param theGridX The grid X coordinate
  /// @param theGridY The grid Y coordinate
  /// @return The required seed type, or SEED_NONE if no requirement
  SeedType GetSeed(int theGridX, int theGridY);

private:
  /// @brief Check if the art challenge placement criteria have been met
  /// @param theGridX The grid X coordinate of the last placed plant
  /// @param theGridY The grid Y coordinate of the last placed plant
  void CheckForCompletion(int theGridX, int theGridY);
};
