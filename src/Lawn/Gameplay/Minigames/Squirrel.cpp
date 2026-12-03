#include "Gameplay/Minigames/Squirrel.hpp"

#include <algorithm>
#include <array>
#include <format>
#include <span>

#include "Common/ConstEnums.hpp"
#include "Common/LawnCommon.hpp"
#include "Gameplay/Board.hpp"
#include "Gameplay/BoardWaves.hpp"
#include "Gameplay/Challenge.hpp"
#include "Gameplay/Cutscene.hpp"
#include "Gameplay/LawnGridSize.hpp"
#include "Gameplay/MessageWidget.hpp"
#include "Gameplay/ZenGarden.hpp"
#include "LawnApp.hpp"
#include "Objects/GridItem.hpp"
#include "Objects/LawnMower.hpp"
#include "Objects/Plant.hpp"
#include "Objects/Projectile.hpp"
#include "Objects/Zombie.hpp"
#include "Objects/ZombieType.hpp"
#include "SexyAppFramework/Common.hpp"
#include "System/Achievements.hpp"
#include "System/Music.hpp"
#include "TodLib/TodCommon.hpp"
#include "TodLib/TodStringFile.hpp"
#include "Widget/GameButton.hpp"
#include "Widget/StoreScreen.hpp"

using namespace Sexy;

int Squirrel::CountUncaught() {
  int aCount = 0;

  for (GridItem const *aGridItem : mBoard->GridItems()) {
    if (aGridItem->mGridItemType == GridItemType::GRIDITEM_SQUIRREL &&
        aGridItem->mGridItemState != GridItemState::GRIDITEM_STATE_SQUIRREL_CAUGHT &&
        aGridItem->mGridItemState != GridItemState::GRIDITEM_STATE_SQUIRREL_ZOMBIE) {
      aCount++;
    }
  }

  return aCount;
}

void Squirrel::StartLevel() {
  int aPicksCount = 0;
  std::array<TodWeightedGridArray, MAX_GRID_SIZE_X *(MAX_GRID_SIZE_Y - 1)> aPicks{};
  for (int aCol = 0; aCol < MAX_GRID_SIZE_X; aCol++) {
    for (int aRow = 0; aRow < MAX_GRID_SIZE_Y - 1; aRow++) {
      aPicks[aPicksCount].mX = aCol;
      aPicks[aPicksCount].mY = aRow;
      aPicks[aPicksCount].mWeight = 1;
      aPicksCount++;
    }
  }

  for (int aCount = MAX_SQUIRRELS; aCount > 0; aCount--) {
    TodWeightedGridArray *aGrid = TodPickFromWeightedGridArray(std::span(aPicks).first(aPicksCount));
    if (aGrid == nullptr) {
      break;
    }
    aGrid->mWeight = 0;

    GridItem *aSquirrel = mBoard->mGridItems.DataArrayAlloc();
    if (aSquirrel == nullptr) {
      return;
    }

    aSquirrel->mGridItemType = GridItemType::GRIDITEM_SQUIRREL;
    aSquirrel->mGridItemState = GridItemState::GRIDITEM_STATE_SQUIRREL_WAITING;
    aSquirrel->mGridX = aGrid->mX;
    aSquirrel->mGridY = aGrid->mY;
    aSquirrel->mGridItemCounter = RandRangeInt(100, 400);
    aSquirrel->mRenderOrder = Board::MakeRenderOrder(RenderLayer::RENDER_LAYER_GRAVE_STONE, aSquirrel->mGridY, 1);
  }

  for (int i = 0; i < aPicksCount; i++) {
    if (aPicks[i].mX < 4) {
      aPicks[i].mWeight = 0;
    }
  }

  TodWeightedGridArray const *aGrid = TodPickFromWeightedGridArray(std::span(aPicks).first(aPicksCount));
  if (aGrid == nullptr) {
    return;
  }
  GridItem *aSquirrel = mBoard->mGridItems.DataArrayAlloc();
  if (aSquirrel == nullptr) {
    return;
  }

  aSquirrel->mGridItemType = GridItemType::GRIDITEM_SQUIRREL;
  aSquirrel->mGridItemState = GridItemState::GRIDITEM_STATE_SQUIRREL_ZOMBIE;
  aSquirrel->mGridX = aGrid->mX;
  aSquirrel->mGridY = aGrid->mY;
  aSquirrel->mRenderOrder = Board::MakeRenderOrder(RenderLayer::RENDER_LAYER_GRAVE_STONE, aGrid->mY, 1);
}

void Squirrel::Chew(GridItem *theSquirrel) {
  theSquirrel->mGridItemCounter = RandRangeInt(100, 400);

  Plant *aPlant = mBoard->mGrid.GetTopPlantAt(theSquirrel->mGridX, theSquirrel->mGridY, PlantPriority::TOPPLANT_EATING_ORDER);
  if (aPlant) {
    float const aPosX = mBoard->mGrid.GridToPixelX(theSquirrel->mGridX, theSquirrel->mGridY);
    float const aPosY = mBoard->mGrid.GridToPixelY(theSquirrel->mGridX, theSquirrel->mGridY);
    mApp->AddTodParticle(aPosX + 40, aPosY + 40, aPlant->mRenderOrder + 1, ParticleEffect::PARTICLE_WALLNUT_EAT_SMALL);

    aPlant->mEatenFlashCountdown = std::max(aPlant->mEatenFlashCountdown, 25);
  }
}

void Squirrel::Peek(GridItem *theSquirrel) {
  theSquirrel->mGridItemCounter = 50;
  theSquirrel->mGridItemState = GridItemState::GRIDITEM_STATE_SQUIRREL_PEEKING;
}

void Squirrel::Found(GridItem *theSquirrel) {
  if (theSquirrel->mGridItemState == GridItemState::GRIDITEM_STATE_SQUIRREL_ZOMBIE) {
    Zombie *aZombie = mBoard->AddZombieInRow(ZombieType::Of<Zombies::Normal>(), theSquirrel->mGridY, 0);
    if (aZombie) {
      aZombie->mPosX = mBoard->mGrid.GridToPixelX(theSquirrel->mGridX, theSquirrel->mGridY);
    }
    theSquirrel->GridItemDie();
    mBoard->mTutorial.DisplayAdvice("[ADVICE_SQUIRREL_ZOMBIE]", MessageStyle::MESSAGE_STYLE_HINT_FAST, AdviceType::ADVICE_NONE);
  } else {
    constexpr std::array STEPS{std::array{-1, 0}, std::array{1, 0}, std::array{0, -1}, std::array{0, 1}};
    std::array<TodWeightedGridArray, STEPS.size()> aPicks{};
    int aPickCount = 0;
    for (const auto &[aDeltaX, aDeltaY] : STEPS) {
      int const aGridX = theSquirrel->mGridX + aDeltaX;
      int const aGridY = theSquirrel->mGridY + aDeltaY;

      if (!mBoard->mGrid.GetGridItemAt(GridItemType::GRIDITEM_SQUIRREL, aGridX, aGridY) &&
          mBoard->mGrid.GetTopPlantAt(aGridX, aGridY, PlantPriority::TOPPLANT_EATING_ORDER)) {
        aPicks[aPickCount].mX = aGridX;
        aPicks[aPickCount].mY = aGridY;
        aPicks[aPickCount].mWeight = 1;
        aPickCount++;
      }
    }

    if (aPickCount > 0) {
      TodWeightedGridArray const *aGrid = TodPickFromWeightedGridArray(std::span(aPicks).first(aPickCount));

      if (aGrid->mX < theSquirrel->mGridX) {
        theSquirrel->mGridItemState = GridItemState::GRIDITEM_STATE_SQUIRREL_RUNNING_LEFT;
      } else if (aGrid->mX > theSquirrel->mGridX) {
        theSquirrel->mGridItemState = GridItemState::GRIDITEM_STATE_SQUIRREL_RUNNING_RIGHT;
      } else if (aGrid->mY < theSquirrel->mGridY) {
        theSquirrel->mGridItemState = GridItemState::GRIDITEM_STATE_SQUIRREL_RUNNING_UP;
      } else {
        theSquirrel->mGridItemState = GridItemState::GRIDITEM_STATE_SQUIRREL_RUNNING_DOWN;
      }

      theSquirrel->mGridX = aGrid->mX;
      theSquirrel->mGridY = aGrid->mY;
      theSquirrel->mRenderOrder = Board::MakeRenderOrder(RenderLayer::RENDER_LAYER_GRAVE_STONE, aGrid->mY, 1);
    } else {
      theSquirrel->mGridItemState = GridItemState::GRIDITEM_STATE_SQUIRREL_CAUGHT;
      theSquirrel->mGridItemCounter = 100;

      int const aSquirrelsRemaining = CountUncaught();
      if (aSquirrelsRemaining != 0) {
        std::string const aMessage =
            LawnApp::Pluralize(aSquirrelsRemaining, "[ADVICE_SQUIRRELS_ONE_LEFT]", "[ADVICE_SQUIRRELS_LEFT]");
        mBoard->mTutorial.DisplayAdvice(aMessage, MessageStyle::MESSAGE_STYLE_HINT_FAST, AdviceType::ADVICE_NONE);
      } else {
        mBoard->mTutorial.ClearAdvice(AdviceType::ADVICE_NONE);
        mChallenge->SpawnLevelAward(theSquirrel->mGridX, theSquirrel->mGridY);
      }
    }
  }
}

void Squirrel::UpdateOne(GridItem *theSquirrel) {
  int &aCounter = theSquirrel->mGridItemCounter;
  if (aCounter > 0) {
    aCounter--;
  }

  GridItemState &aState = theSquirrel->mGridItemState;
  if (aState == GridItemState::GRIDITEM_STATE_SQUIRREL_WAITING || aState == GridItemState::GRIDITEM_STATE_SQUIRREL_ZOMBIE) {
    if (!mBoard->mGrid.GetTopPlantAt(theSquirrel->mGridX, theSquirrel->mGridY, PlantPriority::TOPPLANT_EATING_ORDER)) {
      Found(theSquirrel);
    }
    if (aCounter == 0) {
      if ((Rand(2) != 0) && aState != GridItemState::GRIDITEM_STATE_SQUIRREL_ZOMBIE) {
        Peek(theSquirrel);
      } else {
        Chew(theSquirrel);
      }
    }
  }

  if (aState >= GridItemState::GRIDITEM_STATE_SQUIRREL_PEEKING && aState <= GridItemState::GRIDITEM_STATE_SQUIRREL_RUNNING_RIGHT && aCounter == 0) {
    aState = GridItemState::GRIDITEM_STATE_SQUIRREL_WAITING;
    aCounter = RandRangeInt(100, 400);
  }
  if (aState == GridItemState::GRIDITEM_STATE_SQUIRREL_CAUGHT && aCounter == 0) {
    theSquirrel->GridItemDie();
  }
}

void Squirrel::Update() {
  for (GridItem *aGridItem : mBoard->GridItems()) {
    if (aGridItem->mGridItemType == GridItemType::GRIDITEM_SQUIRREL) {
      UpdateOne(aGridItem);
    }
  }

  mChallenge->mChallengeScore = MAX_SQUIRRELS - CountUncaught();
  mBoard->mWaves.mProgressMeterWidth =
      TodAnimateCurve(0, MAX_SQUIRRELS, mChallenge->mChallengeScore, 0, PROGRESS_METER_COUNTER, TodCurves::CURVE_LINEAR);
}

std::string Squirrel::GetProgressText() {
  return std::format("{} / {} {}", mChallenge->mChallengeScore, MAX_SQUIRRELS, TodStringTranslate("[SQUIRRELS]"));
}
