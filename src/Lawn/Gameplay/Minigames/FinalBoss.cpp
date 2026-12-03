#include "Gameplay/Minigames/FinalBoss.hpp"

#include "Common/ConstEnums.hpp"
#include "Gameplay/Board.hpp"
#include "Gameplay/Challenge.hpp"
#include "Objects/PlantType.hpp"
#include "Objects/ZombieType.hpp"

void FinalBoss::Enter() {
  mBoard->mWaves.AddZombie(ZombieType::Of<Zombies::Boss>(), 0);
}

PlantingReason FinalBoss::CanPlantAt(int theGridX, int /*theGridY*/, SeedType /*theSeedType*/) {
  return theGridX >= 8 ? PlantingReason::PLANTING_NOT_HERE : PlantingReason::PLANTING_OK;
}
