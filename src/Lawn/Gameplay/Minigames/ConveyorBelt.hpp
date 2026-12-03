#pragma once

#include "Gameplay/Minigames/Minigame.hpp"
#include "Objects/PlantType.hpp"

// Brings the seeds in levels without sun
class ConveyorBelt : public Minigame {
public:
  int mCounter = 0;
  SeedType mLastSeedType;

  using Minigame::Minigame;

  void InitLevel() override;
  void StartLevel() override;
  void Update() override;

  void Sync(SaveContext &theContext);

private:
  int GetDelay();
  int GetSeedWeight(SeedType theSeedType, int theBaseWeight, bool theAvoidRepeats);
};
