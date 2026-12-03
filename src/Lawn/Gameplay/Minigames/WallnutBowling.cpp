#include "Gameplay/Minigames/WallnutBowling.hpp"

#include "Common/ConstEnums.hpp"
#include "Common/Resources.hpp"
#include "Gameplay/Board.hpp"
#include "Gameplay/Challenge.hpp"
#include "LawnApp.hpp"
#include "Objects/PlantType.hpp"
#include "Objects/SeedPacket.hpp"
#include "SexyAppFramework/Graphics.hpp"

using namespace Sexy;

void WallnutBowling::InitLevel() {
  if (mApp->IsFirstTimeAdventureMode()) {
    mBoard->NewPlant(5, 1, SeedType::Of<Plants::Peashooter>(), SeedType());
    mBoard->NewPlant(7, 2, SeedType::Of<Plants::Peashooter>(), SeedType());
    mBoard->NewPlant(6, 3, SeedType::Of<Plants::Peashooter>(), SeedType());
  }
}

void WallnutBowling::StartLevel() {
  mBoard->mSeedBank->AddSeed(SeedType::Of<Plants::Wallnut>());
  mShowLine = true;
}

void WallnutBowling::DrawBackdrop(Graphics *g) {
  if (mShowLine) {
    g->DrawImage(Sexy::IMAGE_WALLNUT_BOWLINGSTRIPE, 268, 77);
  }
}

PlantingReason WallnutBowling::CanPlantAt(int theGridX, int /*theGridY*/, SeedType /*theSeedType*/) {
  return theGridX > 2 ? PlantingReason::PLANTING_NOT_PASSED_LINE : PlantingReason::PLANTING_OK;
}
