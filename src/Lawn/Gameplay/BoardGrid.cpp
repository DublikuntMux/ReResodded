#include "Gameplay/BoardGrid.hpp"

#include <algorithm>
#include <array>
#include <span>

#include "Common/ConstEnums.hpp"
#include "Common/GameConstants.hpp"
#include "Common/LawnCommon.hpp"
#include "Gameplay/AdventureLevels.hpp"
#include "Gameplay/Board.hpp"
#include "Gameplay/Challenge.hpp"
#include "Gameplay/Cutscene.hpp"
#include "Gameplay/GameModes.hpp"
#include "Gameplay/LawnGridSize.hpp"
#include "Gameplay/ZenGarden.hpp"
#include "LawnApp.hpp"
#include "Objects/Plant.hpp"
#include "Objects/PlantDefinition.hpp"
#include "Objects/PlantType.hpp"
#include "Objects/Plants/AllPlants.hpp"
#include "Save/PlayerInfo.hpp"
#include "Save/SaveContext.hpp"
#include "SexyAppFramework/Common.hpp"
#include "SexyAppFramework/MTRand.hpp"
#include "TodLib/Reanimator.hpp"
#include "TodLib/TodCommon.hpp"
#include "TodLib/TodDebug.hpp"
#include "TodLib/TodParticle.hpp"

using namespace Sexy;

GridItem *BoardGrid::GetGridItemAt(GridItemType theGridItemType, int theGridX, int theGridY) {
  for (GridItem *aGridItem : mBoard.GridItems()) {
    if (aGridItem->mGridX == theGridX && aGridItem->mGridY == theGridY &&
        aGridItem->mGridItemType == theGridItemType) {
      return aGridItem;
    }
  }
  return nullptr;
}

GridItem *BoardGrid::GetCraterAt(int theGridX, int theGridY) {
  return GetGridItemAt(GridItemType::GRIDITEM_CRATER, theGridX, theGridY);
}

GridItem *BoardGrid::GetGraveStoneAt(int theGridX, int theGridY) {
  return GetGridItemAt(GridItemType::GRIDITEM_GRAVESTONE, theGridX, theGridY);
}

GridItem *BoardGrid::GetLadderAt(int theGridX, int theGridY) {
  return GetGridItemAt(GridItemType::GRIDITEM_LADDER, theGridX, theGridY);
}

GridItem *BoardGrid::GetScaryPotAt(int theGridX, int theGridY) {
  return GetGridItemAt(GridItemType::GRIDITEM_SCARY_POT, theGridX, theGridY);
}

GridItem *BoardGrid::GetSquirrelAt(int theGridX, int theGridY) {
  return GetGridItemAt(GridItemType::GRIDITEM_SQUIRREL, theGridX, theGridY);
}

GridItem *BoardGrid::GetZenToolAt(int theGridX, int theGridY) {
  return GetGridItemAt(GridItemType::GRIDITEM_ZEN_TOOL, theGridX, theGridY);
}

bool BoardGrid::CanAddGraveStoneAt(int theGridX, int theGridY) {
  if (theGridX < 0 || theGridX >= MAX_GRID_SIZE_X || theGridY < 0 || theGridY >= MAX_GRID_SIZE_Y) {
    return false;
  }

  if (mGridSquareType[theGridX][theGridY] != GridSquareType::GRIDSQUARE_GRASS &&
      mGridSquareType[theGridX][theGridY] != GridSquareType::GRIDSQUARE_HIGH_GROUND) {
    return false;
  }

  return std::ranges::none_of(mBoard.GridItems(), [theGridX, theGridY](const GridItem *theGridItem) {
    return theGridItem->mGridX == theGridX && theGridItem->mGridY == theGridY &&
           (theGridItem->mGridItemType == GridItemType::GRIDITEM_GRAVESTONE ||
            theGridItem->mGridItemType == GridItemType::GRIDITEM_CRATER ||
            theGridItem->mGridItemType == GridItemType::GRIDITEM_LADDER);
  });
}

GridItem *BoardGrid::AddALadder(int theGridX, int theGridY) {
  GridItem *aLadder = mBoard.mGridItems.DataArrayAlloc();
  if (aLadder == nullptr) {
    return nullptr;
  }

  aLadder->mGridItemType = GridItemType::GRIDITEM_LADDER;
  aLadder->mRenderOrder = Board::MakeRenderOrder(RenderLayer::RENDER_LAYER_PLANT, theGridY, 800);
  aLadder->mGridX = theGridX;
  aLadder->mGridY = theGridY;
  return aLadder;
}

GridItem *BoardGrid::AddACrater(int theGridX, int theGridY) {
  GridItem *aCrater = mBoard.mGridItems.DataArrayAlloc();
  if (aCrater == nullptr) {
    return nullptr;
  }

  aCrater->mGridItemType = GridItemType::GRIDITEM_CRATER;
  aCrater->mRenderOrder = Board::MakeRenderOrder(RenderLayer::RENDER_LAYER_GROUND, theGridY, 1);
  aCrater->mGridX = theGridX;
  aCrater->mGridY = theGridY;
  return aCrater;
}

GridItem *BoardGrid::AddAGraveStone(int theGridX, int theGridY) {
  GridItem *aGraveStone = mBoard.mGridItems.DataArrayAlloc();
  if (aGraveStone == nullptr) {
    return nullptr;
  }

  aGraveStone->mGridItemType = GridItemType::GRIDITEM_GRAVESTONE;
  aGraveStone->mGridItemCounter = -Rand(50);
  aGraveStone->mRenderOrder = Board::MakeRenderOrder(RenderLayer::RENDER_LAYER_GRAVE_STONE, theGridY, 3);
  aGraveStone->mGridX = theGridX;
  aGraveStone->mGridY = theGridY;
  return aGraveStone;
}

void BoardGrid::AddGraveStones(int theGridX, int theCount, MTRand &theLevelRNG) {
  TOD_ASSERT(theCount <= MAX_GRID_SIZE_Y);

  int aGridAllowGraveStonesCount = 0;
  for (int y = 0; y < MAX_GRID_SIZE_Y; y++) {
    if (CanAddGraveStoneAt(theGridX, y)) {
      aGridAllowGraveStonesCount++;
    }
  }
  theCount = std::min(theCount, aGridAllowGraveStonesCount);

  int i = 0;
  while (i < theCount) {
    int const aGridY = theLevelRNG.Next(MAX_GRID_SIZE_Y);

    if (CanAddGraveStoneAt(theGridX, aGridY)) {
      AddAGraveStone(theGridX, aGridY);
      ++i;
    }
  }
}

bool BoardGrid::IsPoolSquare(int theGridX, int theGridY) {
  if (theGridX >= 0 && theGridY >= 0) {
    TOD_ASSERT(theGridX < MAX_GRID_SIZE_X && theGridY < MAX_GRID_SIZE_Y);
    if (theGridX >= MAX_GRID_SIZE_X || theGridY >= MAX_GRID_SIZE_Y) {
      return false;
    }

    return mGridSquareType[theGridX][theGridY] == GridSquareType::GRIDSQUARE_POOL;
  }
  return false;
}

void BoardGrid::RebuildPlantGrid() {
  mPlantGrid = {};
  mRowHasTorchwood = {};
  mPlantGridDirty = false;

  const bool aIsZenGarden = (mBoard.mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_ZEN_GARDEN);
  for (Plant *aPlant : mBoard.Plants()) {
    if (aPlant->NotOnGround()) {
      continue;
    }

    const int aRow = aPlant->mRow;
    const int aCol = aPlant->mPlantCol;
    if (aRow < 0 || aRow >= MAX_GRID_SIZE_Y || aCol < 0 || aCol >= MAX_GRID_SIZE_X) {
      continue;
    }

    if (aPlant->HasTrait(PlantTraits::HEATS_PEAS)) {
      mRowHasTorchwood[aRow] = true;
    }

    SeedType aSeedType = aPlant->GetType();
    if (aSeedType == SeedType::Of<Plants::Imitater>() && Plant::IsValidImitaterType(aPlant->mImitaterType)) {
      aSeedType = aPlant->mImitaterType;
    }

    if (Plant::IsFlying(aPlant->GetType())) {
      TOD_ASSERT(!mPlantGrid[aCol][aRow].mFlyingPlant);
      mPlantGrid[aCol][aRow].mFlyingPlant = aPlant;
    } else if (aSeedType == SeedType::Of<Plants::FlowerPot>() || (aSeedType == SeedType::Of<Plants::LilyPad>() && !aIsZenGarden)) {
      mPlantGrid[aCol][aRow].mUnderPlant = aPlant;
    } else if (aSeedType == SeedType::Of<Plants::Pumpkin>()) {
      TOD_ASSERT(!mPlantGrid[aCol][aRow].mPumpkinPlant);
      mPlantGrid[aCol][aRow].mPumpkinPlant = aPlant;
    } else {
      mPlantGrid[aCol][aRow].mNormalPlant = aPlant;
      if (aSeedType == SeedType::Of<Plants::CobCannon>() && aCol + 1 < MAX_GRID_SIZE_X) {
        mPlantGrid[aCol + 1][aRow].mNormalPlant = aPlant;
      }
    }
  }
}

Plant *BoardGrid::GetPumpkinAt(int theGridX, int theGridY) {
  if (theGridX < 0 || theGridX >= MAX_GRID_SIZE_X || theGridY < 0 || theGridY >= MAX_GRID_SIZE_Y) {
    return nullptr;
  }

  EnsurePlantGrid();
  Plant *aPumpkin = mPlantGrid[theGridX][theGridY].mPumpkinPlant;
  return (aPumpkin && aPumpkin->HasTrait(PlantTraits::ARMOR_OVERLAY)) ? aPumpkin : nullptr;
}

Plant *BoardGrid::GetFlowerPotAt(int theGridX, int theGridY) {
  if (theGridX < 0 || theGridX >= MAX_GRID_SIZE_X || theGridY < 0 || theGridY >= MAX_GRID_SIZE_Y) {
    return nullptr;
  }

  EnsurePlantGrid();
  Plant *aUnder = mPlantGrid[theGridX][theGridY].mUnderPlant;
  return (aUnder && aUnder->HasTrait(PlantTraits::PRIMARY_BASE_IS_GROUND)) ? aUnder : nullptr;
}

void BoardGrid::GetPlantsOnLawn(int theGridX, int theGridY, PlantsOnLawn *thePlantOnLawn) {
  if (theGridX < 0 || theGridX >= MAX_GRID_SIZE_X || theGridY < 0 || theGridY >= MAX_GRID_SIZE_Y ||
      (mBoard.mApp->IsWallnutBowlingLevel() && !mBoard.mCutScene->IsInShovelTutorial())) {
    thePlantOnLawn->mUnderPlant = nullptr;
    thePlantOnLawn->mPumpkinPlant = nullptr;
    thePlantOnLawn->mFlyingPlant = nullptr;
    thePlantOnLawn->mNormalPlant = nullptr;
    return;
  }

  EnsurePlantGrid();
  *thePlantOnLawn = mPlantGrid[theGridX][theGridY];
}

Plant *BoardGrid::GetTopPlantAt(int theGridX, int theGridY, PlantPriority thePriority) {
  if (theGridX < 0 || theGridX >= MAX_GRID_SIZE_X || theGridY < 0 || theGridY >= MAX_GRID_SIZE_Y) {
    return nullptr;
  }

  if (mBoard.mApp->IsWallnutBowlingLevel() && !mBoard.mCutScene->IsInShovelTutorial()) {
    return nullptr;
  }

  PlantsOnLawn aPlantOnLawn{};
  GetPlantsOnLawn(theGridX, theGridY, &aPlantOnLawn);

  switch (thePriority) {
  case PlantPriority::TOPPLANT_EATING_ORDER:
    if (aPlantOnLawn.mPumpkinPlant) {
      return aPlantOnLawn.mPumpkinPlant;
    }
    return aPlantOnLawn.mNormalPlant ? aPlantOnLawn.mNormalPlant : aPlantOnLawn.mUnderPlant;
  case PlantPriority::TOPPLANT_DIGGING_ORDER:
    return aPlantOnLawn.mNormalPlant ? aPlantOnLawn.mNormalPlant : aPlantOnLawn.mUnderPlant;
  case PlantPriority::TOPPLANT_BUNGEE_ORDER:
  case PlantPriority::TOPPLANT_CATAPULT_ORDER:
  case PlantPriority::TOPPLANT_ANY:
    if (aPlantOnLawn.mFlyingPlant) {
      return aPlantOnLawn.mFlyingPlant;
    }
    if (aPlantOnLawn.mNormalPlant) {
      return aPlantOnLawn.mNormalPlant;
    }
    if (aPlantOnLawn.mPumpkinPlant) {
      return aPlantOnLawn.mPumpkinPlant;
    }
    return aPlantOnLawn.mUnderPlant;
  case PlantPriority::TOPPLANT_ZEN_TOOL_ORDER:
    if (aPlantOnLawn.mFlyingPlant) {
      return aPlantOnLawn.mFlyingPlant;
    }
    if (aPlantOnLawn.mPumpkinPlant) {
      return aPlantOnLawn.mPumpkinPlant;
    }
    return aPlantOnLawn.mNormalPlant ? aPlantOnLawn.mNormalPlant : aPlantOnLawn.mUnderPlant;
  case PlantPriority::TOPPLANT_ONLY_NORMAL_POSITION:
    return aPlantOnLawn.mNormalPlant;
  case PlantPriority::TOPPLANT_ONLY_FLYING:
    return aPlantOnLawn.mFlyingPlant;
  case PlantPriority::TOPPLANT_ONLY_PUMPKIN:
    return aPlantOnLawn.mPumpkinPlant;
  case PlantPriority::TOPPLANT_ONLY_UNDER_PLANT:
    return aPlantOnLawn.mUnderPlant;
  default:
    TOD_ASSERT(false);
    return nullptr;
  }
}

bool BoardGrid::IsValidCobCannonSpotHelper(int theGridX, int theGridY) {
  PlantsOnLawn aPlantOnLawn{};
  GetPlantsOnLawn(theGridX, theGridY, &aPlantOnLawn);
  if (aPlantOnLawn.mPumpkinPlant) {
    return false;
  }

  if (aPlantOnLawn.mNormalPlant && aPlantOnLawn.mNormalPlant->Is<Plants::KernelPult>()) {
    return true;
  }

  return mBoard.mDebug.IsEasyPlantingEnabled() &&
         CanPlantAt(theGridX, theGridY, SeedType::Of<Plants::KernelPult>()) == PlantingReason::PLANTING_OK;
}

bool BoardGrid::IsValidCobCannonSpot(int theGridX, int theGridY) {
  if (!IsValidCobCannonSpotHelper(theGridX, theGridY) || !IsValidCobCannonSpotHelper(theGridX + 1, theGridY)) {
    return false;
  }

  bool const aHasLeftPot = GetFlowerPotAt(theGridX, theGridY) != nullptr;
  bool const aHasRightPot = GetFlowerPotAt(theGridX + 1, theGridY) != nullptr;
  return aHasLeftPot == aHasRightPot;
}

bool BoardGrid::HasValidCobCannonSpot() {
  return std::ranges::any_of(mBoard.Plants(), [this](const Plant *thePlant) {
    return thePlant->Is<Plants::KernelPult>() && IsValidCobCannonSpot(thePlant->mPlantCol, thePlant->mRow);
  });
}

namespace {
bool IsBeingGrabbedByBungee(const Plant &thePlant) {
  return thePlant.mOnBungeeState == PlantOnBungeeState::GETTING_GRABBED_BY_BUNGEE;
}

// Whether planting theSeedType over thePlant repairs it, with the first aid upgrade
bool CanRepairWith(const Plant &thePlant, SeedType theSeedType) {
  return thePlant.mPlantHealth < thePlant.mPlantMaxHealth * 2 / 3 && thePlant.GetType() == theSeedType &&
         !IsBeingGrabbedByBungee(thePlant);
}

PlantingReason OkIf(bool theCondition, PlantingReason theOtherwise) {
  return theCondition ? PlantingReason::PLANTING_OK : theOtherwise;
}
} // namespace

PlantingReason BoardGrid::CanPlantAt(int theGridX, int theGridY, SeedType theSeedType) {
  if (theGridX < 0 || theGridX >= MAX_GRID_SIZE_X || theGridY < 0 || theGridY >= MAX_GRID_SIZE_Y) {
    return PlantingReason::PLANTING_NOT_HERE;
  }

  PlantingReason const aReason = mBoard.mChallenge->GetMinigame().CanPlantAt(theGridX, theGridY, theSeedType);
  if (aReason != PlantingReason::PLANTING_OK || (theSeedType && !IsPlantType(theSeedType))) {
    return aReason;
  }

  PlantsOnLawn aPlantOnLawn{};
  GetPlantsOnLawn(theGridX, theGridY, &aPlantOnLawn);
  if (mBoard.mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_ZEN_GARDEN) {
    return CanPlantInZenGarden(aPlantOnLawn, theSeedType);
  }

  bool const aHasGrave = GetGraveStoneAt(theGridX, theGridY) != nullptr;
  if (theSeedType == SeedType::Of<Plants::GraveBuster>()) {
    if (aPlantOnLawn.mNormalPlant) {
      return PlantingReason::PLANTING_NOT_HERE;
    }

    return OkIf(aHasGrave, PlantingReason::PLANTING_ONLY_ON_GRAVES);
  }
  if (theSeedType == SeedType::Of<Plants::CoffeeBean>()) {
    return CanPlantCoffee(aPlantOnLawn);
  }
  if (aHasGrave) {
    return OkIf(Plant::IsFlying(theSeedType), PlantingReason::PLANTING_NOT_ON_GRAVE);
  }
  if (GetCraterAt(theGridX, theGridY)) {
    return PlantingReason::PLANTING_NOT_ON_CRATER;
  }
  if (GetScaryPotAt(theGridX, theGridY) || mBoard.mIce.IsIceAt(theGridX, theGridY)) {
    return PlantingReason::PLANTING_NOT_HERE;
  }
  GridSquareType const aGridSquare = mGridSquareType[theGridX][theGridY];
  if (aGridSquare == GridSquareType::GRIDSQUARE_DIRT || aGridSquare == GridSquareType::GRIDSQUARE_NONE) {
    return PlantingReason::PLANTING_NOT_HERE;
  }
  if (theSeedType == SeedType::Of<Plants::LilyPad>() || theSeedType == SeedType::Of<Plants::TangleKelp>() ||
      theSeedType == SeedType::Of<Plants::SeaShroom>()) {
    if (!IsPoolSquare(theGridX, theGridY)) {
      return PlantingReason::PLANTING_ONLY_IN_POOL;
    }

    return OkIf((aPlantOnLawn.mNormalPlant == nullptr) && (aPlantOnLawn.mUnderPlant == nullptr), PlantingReason::PLANTING_NOT_HERE);
  }
  if (Plant::IsFlying(theSeedType)) {
    return OkIf(aPlantOnLawn.mFlyingPlant == nullptr, PlantingReason::PLANTING_NOT_HERE);
  }
  return CanPlantOnLawn(theGridX, theGridY, aPlantOnLawn, theSeedType);
}

PlantingReason BoardGrid::CanPlantInZenGarden(const PlantsOnLawn &thePlants, SeedType theSeedType) const {
  if (thePlants.mUnderPlant || thePlants.mPumpkinPlant || thePlants.mFlyingPlant || thePlants.mNormalPlant) {
    return PlantingReason::PLANTING_NOT_HERE;
  }
  if (mBoard.mApp->mZenGarden->mGardenType == GardenType::GARDEN_AQUARIUM && !Plant::IsAquatic(theSeedType)) {
    return PlantingReason::PLANTING_NOT_ON_WATER;
  }

  return PlantingReason::PLANTING_OK;
}

PlantingReason BoardGrid::CanPlantCoffee(const PlantsOnLawn &thePlants) {
  if (thePlants.mFlyingPlant) {
    return PlantingReason::PLANTING_NOT_HERE;
  }

  const Plant *aNormalPlant = thePlants.mNormalPlant;
  return OkIf((aNormalPlant != nullptr) && aNormalPlant->mIsAsleep && aNormalPlant->mWakeUpCounter <= 0 &&
                  !IsBeingGrabbedByBungee(*aNormalPlant),
              PlantingReason::PLANTING_NEEDS_SLEEPING);
}

// Whether a plant that is neither flying nor floating can be planted on a plantable square.
PlantingReason BoardGrid::CanPlantOnLawn(int theGridX, int theGridY, const PlantsOnLawn &thePlants, SeedType theSeedType) {
  GridSquareType const aGridSquare = mGridSquareType[theGridX][theGridY];
  Plant *aUnderPlant = thePlants.mUnderPlant;
  Plant *aNormalPlant = thePlants.mNormalPlant;
  Plant const *aPumpkinPlant = thePlants.mPumpkinPlant;
  bool const aCanUseUnderPlant = (aUnderPlant != nullptr) && !IsBeingGrabbedByBungee(*aUnderPlant);
  bool const aHasLilypad = aCanUseUnderPlant && aUnderPlant->HasTrait(PlantTraits::PRIMARY_BASE_IS_WATER);
  bool const aHasFlowerPot = aCanUseUnderPlant && aUnderPlant->HasTrait(PlantTraits::PRIMARY_BASE_IS_GROUND);

  if (Plant::HasTrait(theSeedType, PlantTraits::SPIKY) &&
      (aGridSquare == GridSquareType::GRIDSQUARE_POOL || mBoard.mScenery.StageHasRoof() || aUnderPlant)) {
    return PlantingReason::PLANTING_NEEDS_GROUND;
  }

  if (aGridSquare == GridSquareType::GRIDSQUARE_POOL && !aHasLilypad && theSeedType != SeedType::Of<Plants::Cattail>()) {
    bool const aIsPumpkinForCattail = (aNormalPlant != nullptr) && aNormalPlant->Is<Plants::Cattail>() &&
                                      theSeedType == SeedType::Of<Plants::Pumpkin>();
    if (!aIsPumpkinForCattail) {
      return PlantingReason::PLANTING_NOT_ON_WATER;
    }
  }
  if (theSeedType == SeedType::Of<Plants::FlowerPot>()) {
    return OkIf((aNormalPlant == nullptr) && (aUnderPlant == nullptr) && (aPumpkinPlant == nullptr), PlantingReason::PLANTING_NOT_HERE);
  }
  if (mBoard.mScenery.StageHasRoof() && !aHasFlowerPot) {
    return PlantingReason::PLANTING_NEEDS_POT;
  }
  if (theSeedType == SeedType::Of<Plants::Pumpkin>()) {
    return CanPlantPumpkin(thePlants);
  }
  if (aHasLilypad && theSeedType == SeedType::Of<Plants::PotatoMine>()) {
    return PlantingReason::PLANTING_ONLY_ON_GROUND;
  }

  if (aUnderPlant && theSeedType == SeedType::Of<Plants::Cattail>()) {
    if (aNormalPlant) {
      return PlantingReason::PLANTING_NOT_HERE;
    }
    if (aUnderPlant->IsUpgradableTo(theSeedType) && !IsBeingGrabbedByBungee(*aUnderPlant)) {
      return PlantingReason::PLANTING_OK;
    }
    if (Plant::IsUpgrade(theSeedType)) {
      return PlantingReason::PLANTING_NEEDS_UPGRADE;
    }
  } else if (aUnderPlant && aUnderPlant->Is<Plants::Imitater>()) {
    return PlantingReason::PLANTING_NOT_HERE;
  }

  if (aNormalPlant) {
    return CanPlantOver(*aNormalPlant, theSeedType);
  }

  if (!mBoard.mDebug.IsEasyPlantingEnabled() && Plant::IsUpgrade(theSeedType)) {
    return PlantingReason::PLANTING_NEEDS_UPGRADE;
  }
  if (theSeedType == SeedType::Of<Plants::CobCannon>() && !IsValidCobCannonSpot(theGridX, theGridY)) {
    return PlantingReason::PLANTING_NEEDS_UPGRADE;
  }
  if (theSeedType == SeedType::Of<Plants::Cattail>() && aGridSquare != GridSquareType::GRIDSQUARE_POOL) {
    return PlantingReason::PLANTING_NOT_HERE;
  }

  return PlantingReason::PLANTING_OK;
}

PlantingReason BoardGrid::CanPlantPumpkin(const PlantsOnLawn &thePlants) const {
  if (thePlants.mNormalPlant && thePlants.mNormalPlant->HasTrait(PlantTraits::OCCUPIES_TWO_COLUMNS)) {
    return PlantingReason::PLANTING_NOT_HERE;
  }

  bool const aAidPurchased = mBoard.mApp->mPlayerInfo->mPurchases[StoreItem::STORE_ITEM_FIRSTAID] > 0;
  return OkIf((thePlants.mPumpkinPlant == nullptr) ||
                  (aAidPurchased && CanRepairWith(*thePlants.mPumpkinPlant, SeedType::Of<Plants::Pumpkin>())),
              PlantingReason::PLANTING_NOT_HERE);
}

// Whether theSeedType upgrades or repairs the plant in its place.
PlantingReason BoardGrid::CanPlantOver(Plant &theNormalPlant, SeedType theSeedType) const {
  if (theNormalPlant.IsUpgradableTo(theSeedType) && !IsBeingGrabbedByBungee(theNormalPlant)) {
    return PlantingReason::PLANTING_OK;
  }
  if (Plant::IsUpgrade(theSeedType)) {
    return PlantingReason::PLANTING_NEEDS_UPGRADE;
  }

  bool const aAidPurchased = mBoard.mApp->mPlayerInfo->mPurchases[StoreItem::STORE_ITEM_FIRSTAID] > 0;
  bool const aIsRepairable = Plant::HasTrait(theSeedType, PlantTraits::FIRST_AID_REPAIRABLE);
  return OkIf(aAidPurchased && aIsRepairable && CanRepairWith(theNormalPlant, theSeedType),
              PlantingReason::PLANTING_NOT_HERE);
}

int BoardGrid::GetGraveStonesCount() {
  int aCount = 0;

  for (GridItem const *aGridItem : mBoard.GridItems()) {
    if (aGridItem->mGridItemType == GridItemType::GRIDITEM_GRAVESTONE) {
      aCount++;
    }
  }

  return aCount;
}

void BoardGrid::OffsetYForPlanting(int &theY, SeedType theSeedType) const {
  if (Plant::IsFlying(theSeedType) || theSeedType == SeedType::Of<Plants::GraveBuster>()) {
    theY += 15;
  }
  if (Plant::HasTrait(theSeedType, PlantTraits::SPIKY)) {
    theY -= 15;
  }
  if (mBoard.mScenery.mBackground == BackgroundType::BACKGROUND_GREENHOUSE) {
    theY -= 25;
  }
}

int BoardGrid::PlantingPixelToGridX(int theX, int theY, SeedType theSeedType) const {
  OffsetYForPlanting(theY, theSeedType);
  return PixelToGridX(theX, theY);
}

int BoardGrid::PlantingPixelToGridY(int theX, int theY, SeedType theSeedType) {
  OffsetYForPlanting(theY, theSeedType);

  int const aGridY = PixelToGridY(theX, theY);
  if (theSeedType == SeedType::Of<Plants::CoffeeBean>()) {
    int const aGridX = PixelToGridX(theX, theY);

    Plant const *aPlant = GetTopPlantAt(aGridX, aGridY, PlantPriority::TOPPLANT_ONLY_NORMAL_POSITION);
    if (aPlant && aPlant->mIsAsleep) {
      return aGridY;
    }

    int const aGridYDown = PixelToGridY(theX, theY + 30);
    if (aGridYDown != aGridY) {
      Plant const *aPlantDown = GetTopPlantAt(aGridX, aGridYDown, PlantPriority::TOPPLANT_ONLY_NORMAL_POSITION);
      if (aPlantDown && aPlantDown->mIsAsleep) {
        return aGridYDown;
      }
    }

    int const aGridYUp = PixelToGridY(theX, theY - 50);
    if (aGridYUp != aGridY) {
      Plant const *aPlantUp = GetTopPlantAt(aGridX, aGridYUp, PlantPriority::TOPPLANT_ONLY_NORMAL_POSITION);
      if (aPlantUp && aPlantUp->mIsAsleep) {
        return aGridYUp;
      }
    }
  }
  return aGridY;
}

// @return Whether plants stand where the garden has its places instead of on the lawn's grid
bool BoardGrid::HasGardenGrid() const {
  return mBoard.mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_ZEN_GARDEN &&
         (mBoard.mScenery.mBackground == BackgroundType::BACKGROUND_GREENHOUSE ||
          mBoard.mScenery.mBackground == BackgroundType::BACKGROUND_MUSHROOM_GARDEN ||
          mBoard.mScenery.mBackground == BackgroundType::BACKGROUND_ZOMBIQUARIUM);
}

int BoardGrid::PixelToGridX(int theX, int theY) const {
  if (HasGardenGrid()) {
    return mBoard.mApp->mZenGarden->PixelToGridX(theX, theY);
  }

  if (theX < LAWN_XMIN) {
    return -1;
  }

  return ClampInt((theX - LAWN_XMIN) / 80, 0, MAX_GRID_SIZE_X - 1);
}

int BoardGrid::PixelToGridXKeepOnBoard(int theX, int theY) const {
  int const aGridX = PixelToGridX(theX, theY);
  return std::max(aGridX, 0);
}

int BoardGrid::PixelToGridY(int theX, int theY) const {
  if (HasGardenGrid()) {
    return mBoard.mApp->mZenGarden->PixelToGridY(theX, theY);
  }

  int const aGridX = PixelToGridX(theX, theY);
  if (aGridX == -1 || theY < LAWN_YMIN) {
    return -1;
  }

  if (mBoard.mScenery.StageHasRoof()) {
    if (aGridX < 5) {
      theY -= (4 - aGridX) * 20;
    }
    return ClampInt((theY - LAWN_YMIN) / 85, 0, MAX_GRID_SIZE_Y - 2);
  }
  if (mBoard.mScenery.StageHasPool()) {
    return ClampInt((theY - LAWN_YMIN) / 85, 0, MAX_GRID_SIZE_Y - 1);
  }
  return ClampInt((theY - LAWN_YMIN) / 100, 0, MAX_GRID_SIZE_Y - 2);
}

int BoardGrid::PixelToGridYKeepOnBoard(int theX, int theY) const {
  int const aGridY = PixelToGridY(std::max(theX, 80), theY);
  return std::max(aGridY, 0);
}

int BoardGrid::GridToPixelX(int theGridX, int theGridY) const {
  TOD_ASSERT(theGridX >= 0 && theGridX < MAX_GRID_SIZE_X);
  TOD_ASSERT(theGridY >= 0 && theGridY < MAX_GRID_SIZE_Y);
  if (HasGardenGrid()) {
    return mBoard.mApp->mZenGarden->GridToPixelX(theGridX, theGridY);
  }

  return theGridX * 80 + LAWN_XMIN;
}

float BoardGrid::GetPosYBasedOnRow(float thePosX, int theRow) {
  if (mBoard.mScenery.StageHasRoof()) {
    float aSlopeOffset = 0.0f;
    if (thePosX < 440.0f) {
      aSlopeOffset = (440.0f - thePosX) * 0.25f;
    }

    return GridToPixelY(8, theRow) + aSlopeOffset;
  }

  return GridToPixelY(0, theRow);
}

int BoardGrid::GridToPixelY(int theGridX, int theGridY) {
  TOD_ASSERT(theGridX >= 0 && theGridX < MAX_GRID_SIZE_X);
  TOD_ASSERT(theGridY >= 0 && theGridY < MAX_GRID_SIZE_Y);
  if (HasGardenGrid()) {
    return mBoard.mApp->mZenGarden->GridToPixelY(theGridX, theGridY);
  }

  int aY = 0;
  if (mBoard.mScenery.StageHasRoof()) {
    int aSlopeOffset = 0;
    if (theGridX < 5) {
      aSlopeOffset = (5 - theGridX) * 20;
    } else {
      aSlopeOffset = 0;
    }
    aY = theGridY * 85 + aSlopeOffset + LAWN_YMIN - 10;
  } else if (mBoard.mScenery.StageHasPool()) {
    aY = theGridY * 85 + LAWN_YMIN;
  } else {
    aY = theGridY * 100 + LAWN_YMIN;
  }

  if (theGridX >= 0 && theGridX < MAX_GRID_SIZE_X && theGridY >= 0 && theGridY < MAX_GRID_SIZE_Y &&
      mGridSquareType[theGridX][theGridY] == GridSquareType::GRIDSQUARE_HIGH_GROUND) {
    aY -= HIGH_GROUND_HEIGHT;
  }

  return aY;
}

int BoardGrid::GetGraveStoneCount() {
  int aCount = 0;

  for (GridItem const *aGridItem : mBoard.GridItems()) {
    if (aGridItem->mGridItemType == GridItemType::GRIDITEM_GRAVESTONE) {
      aCount++;
    }
  }

  return aCount;
}

bool BoardGrid::PlantingRequirementsMet(SeedType theSeedType) {
  if (theSeedType == SeedType::Of<Plants::Cattail>()) {
    return CountEmptyPotsOrLilies(SeedType::Of<Plants::LilyPad>()) != 0;
  }
  if (theSeedType == SeedType::Of<Plants::CobCannon>()) {
    return HasValidCobCannonSpot();
  }
  return !theSeedType || !theSeedType->mUpgrade || mBoard.CountPlantByType(theSeedType->mUpgrade->mBase) > 0;
}

namespace {
using PlantRows = std::array<PlantRowType, MAX_GRID_SIZE_Y>;

constexpr PlantRows FIVE_ROW_LAWN = {
    PlantRowType::PLANTROW_NORMAL,
    PlantRowType::PLANTROW_NORMAL,
    PlantRowType::PLANTROW_NORMAL,
    PlantRowType::PLANTROW_NORMAL,
    PlantRowType::PLANTROW_NORMAL,
    PlantRowType::PLANTROW_DIRT,
};

constexpr PlantRows POOL_LAWN = {
    PlantRowType::PLANTROW_NORMAL,
    PlantRowType::PLANTROW_NORMAL,
    PlantRowType::PLANTROW_POOL,
    PlantRowType::PLANTROW_POOL,
    PlantRowType::PLANTROW_NORMAL,
    PlantRowType::PLANTROW_NORMAL,
};

constexpr auto SURVIVAL_NORMAL_GRAVES = std::to_array<GraveStoneColumn>({
    {5, 1},
    {6, 1},
    {7, 1},
    {8, 2},
});
constexpr auto CHALLENGE_GRAVES = std::to_array<GraveStoneColumn>({
    {4, 1},
    {5, 1},
    {6, 2},
    {7, 2},
    {8, 3},
});

} // namespace

GridItem *BoardGrid::GetRake() {
  for (GridItem *aGridItem : mBoard.GridItems()) {
    if (aGridItem->mGridItemType == GridItemType::GRIDITEM_RAKE) {
      return aGridItem;
    }
  }
  return nullptr;
}

void BoardGrid::InitPlantRows() {
  switch (mBoard.mScenery.mBackground) {
  case BackgroundType::BACKGROUND_1_DAY:
  case BackgroundType::BACKGROUND_GREENHOUSE:
  case BackgroundType::BACKGROUND_TREEOFWISDOM:
    mPlantRow = FIVE_ROW_LAWN;
    RemoveUnsoddedRows();
    break;

  case BackgroundType::BACKGROUND_2_NIGHT:
  case BackgroundType::BACKGROUND_5_ROOF:
  case BackgroundType::BACKGROUND_6_BOSS:
    mPlantRow = FIVE_ROW_LAWN;
    break;

  case BackgroundType::BACKGROUND_3_POOL:
  case BackgroundType::BACKGROUND_ZOMBIQUARIUM:
  case BackgroundType::BACKGROUND_4_FOG:
    mPlantRow = POOL_LAWN;
    break;

  default:
    TOD_ASSERT(false);
    break;
  }
}

// The first levels are played on a partly sodded lawn.
void BoardGrid::RemoveUnsoddedRows() {
  int aUnsoddedRows = 0; // at the top, and as many at the bottom
  if (mBoard.mApp->IsAdventureMode() && mBoard.mApp->IsFirstTimeAdventureMode()) {
    aUnsoddedRows = GetAdventureLevel(mBoard.mLevel).mUnsoddedRows;
  } else if (mBoard.mApp->HasTrait(GameModeTraits::UNSODDED)) {
    aUnsoddedRows = 1;
  }

  for (int aRow = 0; aRow < aUnsoddedRows; aRow++) {
    mPlantRow[aRow] = PlantRowType::PLANTROW_DIRT;
    mPlantRow[4 - aRow] = PlantRowType::PLANTROW_DIRT;
  }
}

void BoardGrid::InitGridSquareTypes() {
  for (int x = 0; x < MAX_GRID_SIZE_X; x++) {
    for (int y = 0; y < MAX_GRID_SIZE_Y; y++) {
      if (mPlantRow[y] == PlantRowType::PLANTROW_DIRT) {
        mGridSquareType[x][y] = GridSquareType::GRIDSQUARE_DIRT;
      } else if (mPlantRow[y] == PlantRowType::PLANTROW_POOL) {
        mGridSquareType[x][y] = GridSquareType::GRIDSQUARE_POOL;
      } else if (mPlantRow[y] == PlantRowType::PLANTROW_HIGH_GROUND && x >= 4) {
        mGridSquareType[x][y] = GridSquareType::GRIDSQUARE_HIGH_GROUND;
      }
    }
  }
}

void BoardGrid::InitGraveStones(MTRand &theLevelRNG) {
  if (mBoard.mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_GRAVE_DANGER) {
    AddGraveStones(6, RandRangeInt(1, 2), theLevelRNG);
    AddGraveStones(7, RandRangeInt(1, 3), theLevelRNG);
    AddGraveStones(8, RandRangeInt(2, 3), theLevelRNG);
    return;
  }

  if (mBoard.mApp->IsWhackAZombieLevel()) {
    mBoard.mChallenge->mWhackAZombie.PlaceGraves(9);
    return;
  }

  if (mBoard.mScenery.mBackground != BackgroundType::BACKGROUND_2_NIGHT) {
    return;
  }

  std::span<const GraveStoneColumn> aGraves;
  if (LawnApp::IsSurvivalNormal(mBoard.mApp->mGameMode)) {
    aGraves = SURVIVAL_NORMAL_GRAVES;
  } else if (!mBoard.mApp->IsAdventureMode()) {
    aGraves = CHALLENGE_GRAVES;
  } else {
    aGraves = GetAdventureLevel(mBoard.mLevel).mGraves;
  }

  for (const GraveStoneColumn &aColumn : aGraves) {
    AddGraveStones(aColumn.mGridX, aColumn.mCount, theLevelRNG);
  }
}

Reanimation *BoardGrid::CreateRakeReanim(int theGridX, int theGridY, int theRenderOrder) {
  Reanimation *aReanim = mBoard.mApp->AddReanimation(GridToPixelX(theGridX, theGridY) + 20, GridToPixelY(theGridX, theGridY),
                                                     theRenderOrder, ReanimationType::REANIM_RAKE);
  aReanim->mAnimRate = 0;
  aReanim->mLoopType = ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD;
  aReanim->mIsAttachment = true;
  return aReanim;
}

void BoardGrid::PlaceRake() {
  if (mBoard.mApp->mPlayerInfo->mPurchases[static_cast<int>(StoreItem::STORE_ITEM_RAKE)] == 0) {
    return;
  }

  int aGridX = 7;
  if (mBoard.mApp->IsScaryPotterLevel()) {
    for (GridItem const *aGridItem : mBoard.GridItems()) {
      if (aGridItem->mGridItemType == GridItemType::GRIDITEM_SCARY_POT && aGridItem->mGridX <= aGridX &&
          aGridItem->mGridX > 0) {
        aGridX = aGridItem->mGridX - 1;
      }
    }
  } else {
    if (!mBoard.mScenery.StageHasZombieWalkInFromRight() || mBoard.mApp->HasTrait(GameModeTraits::NO_RAKE)) {
      return;
    }
  }

  int aPickCount = 0;
  std::array<TodWeightedItem<int>, MAX_GRID_SIZE_Y> aPickArray;
  for (int aRow = 0; aRow < MAX_GRID_SIZE_Y; aRow++) {
    if (aRow != 5 && mPlantRow[aRow] == PlantRowType::PLANTROW_NORMAL) {
      aPickArray[aPickCount].mWeight = 1;
      aPickArray[aPickCount].mItem = aRow;
      aPickCount++;
    }
  }
  if (aPickCount == 0) {
    return;
  }

  int const aGridY = TodPickFromWeightedArray(std::span(aPickArray).first(aPickCount));
  mBoard.mApp->mPlayerInfo->mPurchases[static_cast<int>(StoreItem::STORE_ITEM_RAKE)]--;
  GridItem *aRake = mBoard.mGridItems.DataArrayAlloc();
  if (aRake == nullptr) {
    return;
  }

  aRake->mGridItemType = GridItemType::GRIDITEM_RAKE;
  aRake->mGridX = aGridX;
  aRake->mGridY = aGridY;
  aRake->mPosX = GridToPixelX(aGridX, aGridY);
  aRake->mPosY = GridToPixelY(aGridX, aGridY);
  aRake->mRenderOrder = Board::MakeRenderOrder(RenderLayer::RENDER_LAYER_GRAVE_STONE, aGridY, 9);
  aRake->mGridItemReanimID = mBoard.mApp->ReanimationGetID(CreateRakeReanim(aGridX, aGridY, 0));
  aRake->mGridItemState = GridItemState::GRIDITEM_STATE_RAKE_ATTRACTING;
}

int BoardGrid::CountEmptyPotsOrLilies(SeedType theSeedType) {
  int aCount = 0;
  for (Plant const *aPlant : mBoard.Plants()) {
    if (aPlant->GetType() == theSeedType &&
        !GetTopPlantAt(aPlant->mPlantCol, aPlant->mRow, PlantPriority::TOPPLANT_ONLY_NORMAL_POSITION)) {
      aCount++;
    }
  }
  return aCount;
}

Plants::UmbrellaLeaf *BoardGrid::FindUmbrellaPlant(int theGridX, int theGridY) {
  for (Plant *aPlant : mBoard.Plants()) {
    auto *anUmbrella = aPlant->As<Plants::UmbrellaLeaf>();
    if (anUmbrella && !anUmbrella->NotOnGround() &&
        GridInRange(theGridX, theGridY, anUmbrella->mPlantCol, anUmbrella->mRow, 1, 1)) {
      return anUmbrella;
    }
  }
  return nullptr;
}

void BoardGrid::UpdateGridItems() {
  for (GridItem *aGridItem : mBoard.GridItems()) {
    if (mEnableGraveStones && aGridItem->mGridItemType == GridItemType::GRIDITEM_GRAVESTONE &&
        aGridItem->mGridItemCounter < 100) {
      aGridItem->mGridItemCounter++;
    }

    if (aGridItem->mGridItemType == GridItemType::GRIDITEM_CRATER && mBoard.mApp->mGameScene == GameScenes::SCENE_PLAYING) {
      if (aGridItem->mGridItemCounter > 0) {
        aGridItem->mGridItemCounter--;
      }
      if (aGridItem->mGridItemCounter == 0) {
        aGridItem->GridItemDie();
      }
    }
    aGridItem->Update();
  }
}

void BoardGrid::PickSpecialGraveStone() {
  std::array<GridItem *, MAX_GRAVE_STONES> aPicks{};
  int aPickCount = 0;
  for (GridItem *aGridItem : mBoard.GridItems()) {
    if (aGridItem->mGridItemType == GridItemType::GRIDITEM_GRAVESTONE) {
      TOD_ASSERT(aPickCount < MAX_GRAVE_STONES);
      if (aPickCount >= MAX_GRAVE_STONES) {
        break;
      }

      aPicks[aPickCount] = aGridItem;
      aPickCount++;
    }
  }

  if (aPickCount > 0) {
    (static_cast<GridItem *>(TodPickFromArray(std::span(aPicks).first(aPickCount))))->mGridItemState =
        GridItemState::GRIDITEM_STATE_GRAVESTONE_SPECIAL;
  }
}

bool BoardGrid::RowCanHaveZombies(int theRow) {
  if (theRow < 0 || theRow >= MAX_GRID_SIZE_Y) {
    return false;
  }

  return (mBoard.mApp->HasTrait(GameModeTraits::UNSODDED) && theRow <= 4) ||
         mPlantRow[theRow] != PlantRowType::PLANTROW_DIRT;
}

void BoardGrid::InitCellAppearance() {
  for (int i = 0; i < MAX_GRID_SIZE_X; i++) {
    for (int j = 0; j < MAX_GRID_SIZE_Y; j++) {
      mGridSquareType[i][j] = GridSquareType::GRIDSQUARE_GRASS;
      mGridCelLook[i][j] = Rand(20);
      mGridCelOffset[i][j][0] = Rand(10) - 5;
      mGridCelOffset[i][j][1] = Rand(10) - 5;
    }
  }
}

void BoardGrid::Sync(SaveContext &theContext) {
  SYNC(mGridSquareType);
  SYNC(mGridCelLook);
  SYNC(mGridCelOffset);
  SYNC(mEnableGraveStones);
  SYNC(mSpecialGraveStoneX);
  SYNC(mSpecialGraveStoneY);
  SYNC(mPlantRow);
}
