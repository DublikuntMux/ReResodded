#pragma once

#include "Common/ConstEnums.hpp"
#include "Gameplay/Minigames/Minigame.hpp"
#include "Objects/PlantType.hpp"

// Wall-nuts are bowled at the zombies
class WallnutBowling : public Minigame {
public:
  bool mShowLine = false;

  using Minigame::Minigame;

  void InitLevel() override;
  void StartLevel() override;
  void DrawBackdrop(Sexy::Graphics *g) override;
  PlantingReason CanPlantAt(int theGridX, int theGridY, SeedType theSeedType) override;

  void Sync(SaveContext &theContext);
};
