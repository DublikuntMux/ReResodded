#pragma once

#include "Common/ConstEnums.hpp"
#include "Gameplay/Minigames/Minigame.hpp"
#include "Objects/PlantType.hpp"

// The fight with Dr. Zomboss
class FinalBoss : public Minigame {
public:
  using Minigame::Minigame;

  PlantingReason CanPlantAt(int theGridX, int theGridY, SeedType theSeedType) override;

  void Enter();
};
