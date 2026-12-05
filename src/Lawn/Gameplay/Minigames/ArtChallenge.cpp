#include "Gameplay/Minigames/ArtChallenge.hpp"

#include "Common/ConstEnums.hpp"
#include "Gameplay/Board.hpp"
#include "Gameplay/Challenge.hpp"
#include "Gameplay/GameModes.hpp"
#include "Gameplay/LawnGridSize.hpp"
#include "LawnApp.hpp"
#include "Objects/Plant.hpp"
#include "Objects/PlantType.hpp"
#include "SexyAppFramework/Color.hpp"
#include "SexyAppFramework/Graphics.hpp"
#include "TodLib/TodCommon.hpp"
#include "TodLib/TodFoley.hpp"
#include "TodLib/TodParticle.hpp"

using namespace Sexy;

SeedType ArtChallenge::GetSeed(int theGridX, int theGridY) {
  const ArtLayout *aLayout = mApp->GetLevelDefinition().mArtLayout;
  if (aLayout && theGridX >= 0 && theGridX < ART_CHALLENGE_SIZE_X && theGridY >= 0 && theGridY < ART_CHALLENGE_SIZE_Y) {
    return (*aLayout)[theGridY][theGridX];
  }
  return {};
}

void ArtChallenge::CheckForCompletion(int theGridX, int theGridY) {
  if (mBoard->mCompletion.HasLevelAwardDropped()) {
    return;
  }

  for (int aGridY = 0; aGridY < MAX_GRID_SIZE_Y; aGridY++) {
    for (int aGridX = 0; aGridX < MAX_GRID_SIZE_X; aGridX++) {
      SeedType const aSeedType = GetSeed(aGridX, aGridY);
      if (aSeedType != SeedType()) {
        Plant const *aPlant = mBoard->mGrid.GetTopPlantAt(aGridX, aGridY, PlantPriority::TOPPLANT_ONLY_NORMAL_POSITION);
        if (aPlant == nullptr || aPlant->GetType() != aSeedType) {
          return;
        }
      }
    }
  }
  mChallenge->SpawnLevelAward(theGridX, theGridY);
}

void ArtChallenge::DrawBackdrop(Graphics *g) {
  g->SetColorizeImages(true);
  g->SetColor(Color(255, 255, 255, 100));

  for (int aRow = 0; aRow < MAX_GRID_SIZE_Y; aRow++) {
    for (int aCol = 0; aCol < MAX_GRID_SIZE_X; aCol++) {
      SeedType const aSeedType = GetSeed(aCol, aRow);
      if (aSeedType != SeedType() && mBoard->mGrid.GetTopPlantAt(aCol, aRow, PlantPriority::TOPPLANT_ONLY_NORMAL_POSITION) == nullptr) {
        Plant::DrawSeedType(g, aSeedType, SeedType(), DrawVariation::VARIATION_NORMAL, mBoard->mGrid.GridToPixelX(aCol, aRow),
                            mBoard->mGrid.GridToPixelY(aCol, aRow));
      }
    }
  }

  // Only for Bloom & Doom Beta 0.1.1.1014

  g->SetColorizeImages(false);
}

void ArtChallenge::StartLevel() {
  mBoard->mTutorial.DisplayAdvice(mApp->GetLevelDefinition().mGoalAdvice, MessageStyle::MESSAGE_STYLE_HINT_FAST, AdviceType::ADVICE_NONE);
}

void ArtChallenge::PlantAdded(Plant *thePlant) {
  SeedType const anArtSeed = GetSeed(thePlant->mPlantCol, thePlant->mRow);
  if (anArtSeed != SeedType() && anArtSeed == thePlant->GetType()) {
    mApp->PlayFoley(FoleyType::FOLEY_ART_CHALLENGE);
    mApp->AddTodParticle(thePlant->mX + 40, thePlant->mY + 40, static_cast<int>(RenderLayer::RENDER_LAYER_TOP), ParticleEffect::PARTICLE_PRESENT_PICKUP);
    CheckForCompletion(thePlant->mPlantCol, thePlant->mRow);
  }
}

PlantingReason ArtChallenge::CanPlantAt(int theGridX, int theGridY, SeedType theSeedType) {
  SeedType const anArtSeed = GetSeed(theGridX, theGridY);
  if (anArtSeed != SeedType() && anArtSeed != theSeedType && theSeedType != SeedType::Of<Plants::LilyPad>() &&
      theSeedType != SeedType::Of<Plants::Pumpkin>()) {
    return PlantingReason::PLANTING_NOT_ON_ART;
  }
  if ((mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_ART_CHALLENGE_WALLNUT) && ((theGridX == 4 || theGridX == 6) && theGridY == 1)) {
    return PlantingReason::PLANTING_NOT_HERE;
  }

  return PlantingReason::PLANTING_OK;
}
