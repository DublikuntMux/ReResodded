#pragma once

#include <array>

#include "Common/ConstEnums.hpp"
#include "Gameplay/LawnGridSize.hpp"
#include "Objects/PlantType.hpp"

class Board;
class SaveContext;
class Plant;
class GridItem;
class Reanimation;

namespace Sexy {
class MTRand;
}

inline constexpr int MAX_GRAVE_STONES = MAX_GRID_SIZE_X * MAX_GRID_SIZE_Y;

struct PlantsOnLawn {
  Plant *mUnderPlant;
  Plant *mPumpkinPlant;
  Plant *mFlyingPlant;
  Plant *mNormalPlant;
};

class BoardGrid {
public:
  explicit BoardGrid(Board &theBoard) : mBoard(theBoard) {
  }

  std::array<std::array<GridSquareType, MAX_GRID_SIZE_Y>, MAX_GRID_SIZE_X> mGridSquareType{};
  std::array<std::array<int, MAX_GRID_SIZE_Y>, MAX_GRID_SIZE_X> mGridCelLook{};
  std::array<std::array<std::array<int, 2>, MAX_GRID_SIZE_Y>, MAX_GRID_SIZE_X> mGridCelOffset{};
  // Projectile collision reads the cache after EnsurePlantGrid().
  std::array<std::array<PlantsOnLawn, MAX_GRID_SIZE_Y>, MAX_GRID_SIZE_X> mPlantGrid{};
  std::array<bool, MAX_GRID_SIZE_Y> mRowHasTorchwood{};
  bool mEnableGraveStones = false;
  int mSpecialGraveStoneX = -1;
  int mSpecialGraveStoneY = -1;
  std::array<PlantRowType, MAX_GRID_SIZE_Y> mPlantRow{};

  /// @brief Determines if a plant can be placed.
  /// @param theGridX The Grid X Coordinate
  /// @param theGridY The Grid Y Coordinate
  /// @param theSeedType The SeedType to check
  /// @return Reason for planting here (inspect PlantingReason enum)
  PlantingReason CanPlantAt(int theGridX, int theGridY, SeedType theSeedType);
  /// @brief Can the row have Zombies
  /// @param theRow The row to check
  /// @return True if the row can have Zombies, false otherwise
  bool RowCanHaveZombies(int theRow);
  bool HasGardenGrid() const;
  /// @return The translated Grid X
  /// @param theX The X Coordinate in World-Space
  /// @param theX The Y Coordinate in World-Space
  int PixelToGridX(int theX, int theY) const;
  /// @return The translated Grid Y
  /// @param theX The X Coordinate in World-Space
  /// @param theX The Y Coordinate in World-Space
  int PixelToGridY(int theX, int theY) const;
  /// @brief Convert Grid Coordinates to World-Space X Coordinates
  /// @param theGridX The Grid X Coordinate
  /// @param theGridX The Grid Y Coordinate
  /// @return The translated World-Space X
  int GridToPixelX(int theGridX, int theGridY) const;
  /// @brief Convert Grid Coordinates to World-Space Y Coordinates
  /// @param theGridX The Grid X Coordinate
  /// @param theGridX The Grid Y Coordinate
  /// @return The translated World-Space Y
  int GridToPixelY(int theGridX, int theGridY);
  /// @brief Convert World-Space to Grid X Coordinates
  /// @param theGridX The X Coordinate
  /// @param theGridX The Y Coordinate
  /// @return The translated World-Space Y
  int PixelToGridXKeepOnBoard(int theX, int theY) const;
  /// @brief Convert World-Space to Grid Y Coordinates
  /// @param theGridX The X Coordinate
  /// @param theGridX The Y Coordinate
  /// @return The translated World-Space Y
  int PixelToGridYKeepOnBoard(int theX, int theY) const;
  /// @brief Get the Plant on a specific grid coordinate
  /// @param theGridX The X grid coordinate
  /// @param theGridY The Y grid coordinate
  /// @param PlantPriority The Plant picking priority (see PlantPriority)
  /// @param Plant or nullptr if it doesn't exist
  Plant *GetTopPlantAt(int theGridX, int theGridY, PlantPriority thePriority);
  /// @brief Get all plants on a specific grid coordinate
  /// @param theGridX The X grid coordinate
  /// @param theGridY The Y grid coordinate
  /// @return Get an object containing the Plants on that grid space
  void GetPlantsOnLawn(int theGridX, int theGridY, PlantsOnLawn *thePlantOnLawn);
  /// @brief Calculate and place all the GraveStones for the level
  /// @param theGridX The X grid coordinate
  /// @param theGridY The Y grid coordinate
  /// @param theLevelRNG Random Number Generator instance reference
  void AddGraveStones(int theGridX, int theCount, Sexy::MTRand &theLevelRNG);
  /// @return Amount of GraveStones
  int GetGraveStoneCount();
  /// @brief Is the grid space inside the Pool
  /// @return True if the grid at coordinates are in a Pool Square, false otherwise
  bool IsPoolSquare(int theGridX, int theGridY);
  /// @brief Get Pumpkin at the grid coordinate
  /// @param theGridX The grid X Coordinate
  /// @param theGridY	The grid Y Coordinate
  /// @return Pumpkin or nullptr if it doesn't exist
  Plant *GetPumpkinAt(int theGridX, int theGridY);
  /// @brief Get FlowerPot at the grid coordinate
  /// @param theGridX The grid X Coordinate
  /// @param theGridY	The grid Y Coordinate
  /// @return FlowerPot or nullptr if it doesn't exist
  Plant *GetFlowerPotAt(int theGridX, int theGridY);
  /// @brief Get UmbrellaLeaf at the grid coordinate
  /// @param theGridX The grid X Coordinate
  /// @param theGridY	The grid Y Coordinate
  /// @return UmbrellaLeaf or nullptr if it doesn't exist
  Plants::UmbrellaLeaf *FindUmbrellaPlant(int theGridX, int theGridY);
  /// @brief Pick a random GraveStone to be special
  void PickSpecialGraveStone();
  /// @return Y Offset for the row
  /// @param thePosX X position on the row
  /// @param theRow Row to calculate with
  float GetPosYBasedOnRow(float thePosX, int theRow);
  /// @brief Convert World-Space Coordinates to Grid X Coordinates for Planting
  /// @param theX The X Coordinate
  /// @param theX The Y Coordinate
  /// @param theSeedType The SeedType for specific offsets
  /// @return The translated Grid X
  int PlantingPixelToGridX(int theX, int theY, SeedType theSeedType) const;
  /// @brief Convert World-Space Coordinates to Grid Y Coordinates for Planting
  /// @param theX The X Coordinate
  /// @param theX The Y Coordinate
  /// @param theSeedType The SeedType for specific offsets
  /// @return The translated Grid Y
  int PlantingPixelToGridY(int theX, int theY, SeedType theSeedType);
  /// @brief Can the grid coordinate have a GraveStone
  /// @param theGridX The X grid coordinate
  /// @param theGridY The Y grid coordinate
  /// @return True if the grid can have a GraveStone, false otherwise
  bool CanAddGraveStoneAt(int theGridX, int theGridY);
  /// @brief Update all GridItems
  void UpdateGridItems();
  /// @brief Add a GraveStone GridItem
  /// @param theGridX The X grid coordinate
  /// @param theGridY The Y grid coordinate
  /// @return Created GraveStone
  GridItem *AddAGraveStone(int theGridX, int theGridY);
  /// @return True if the SeedType can be planted, false otherwise
  /// @param theSeedType The SeedType to check
  bool PlantingRequirementsMet(SeedType theSeedType);
  /// @return True if the CobCannon has the minimum requirements to be planted, false otherwise
  bool HasValidCobCannonSpot();
  /// @return True if theGridX and theGridY are valid CobCannon coordinates, false otherwise
  bool IsValidCobCannonSpot(int theGridX, int theGridY);
  /// @brief Try to get the Crater GridItem
  /// @param theGridX The X grid coordinate
  /// @param theGridY The Y grid coordinate
  /// @return Crater or nullptr if it doesn't exist
  GridItem *GetCraterAt(int theGridX, int theGridY);
  /// @brief Try to get the GraveStone GridItem
  /// @param theGridX The X grid coordinate
  /// @param theGridY The Y grid coordinate
  /// @return GraveStone or nullptr if it doesn't exist
  GridItem *GetGraveStoneAt(int theGridX, int theGridY);
  /// @brief Try to get the Ladder GridItem
  /// @param theGridX The X grid coordinate
  /// @param theGridY The Y grid coordinate
  /// @return Ladder or nullptr if it doesn't exist
  GridItem *GetLadderAt(int theGridX, int theGridY);
  /// @brief Add a Ladder GridItem
  /// @param theGridX The X grid coordinate
  /// @param theGridY The Y grid coordinate
  /// @return Created Ladder
  GridItem *AddALadder(int theGridX, int theGridY);
  /// @brief Add a Crater GridItem
  /// @param theGridX The X grid coordinate
  /// @param theGridY The Y grid coordinate
  /// @return Created Crater
  GridItem *AddACrater(int theGridX, int theGridY);
  /// @brief Try to get the ScaryPot GridItem
  /// @param theGridX The X grid coordinate
  /// @param theGridY The Y grid coordinate
  /// @return ScaryPot or nullptr if it doesn't exist
  GridItem *GetScaryPotAt(int theGridX, int theGridY);
  /// @brief Try to get the Squirrel GridItem
  /// @param theGridX The X grid coordinate
  /// @param theGridY The Y grid coordinate
  /// @return Squirrel or nullptr if it doesn't exist
  GridItem *GetSquirrelAt(int theGridX, int theGridY);
  /// @brief Try to get the ZenTool GridItem
  /// @param theGridX The X grid coordinate
  /// @param theGridY The Y grid coordinate
  /// @return ZenTool or nullptr if it doesn't exist
  GridItem *GetZenToolAt(int theGridX, int theGridY);
  /// @brief Place a rake on the Board if has one purchased
  void PlaceRake();
  /// @brief Place a rake on the Board if has one purchased
  /// @return
  GridItem *GetRake();
  /// @brief Get the number of plants that don't have a plant on top on  the Board
  /// @param theSeedType The SeedType to count
  /// @return Number of plants that are of type theSeedType and don't have a Plant on top on the Board
  int CountEmptyPotsOrLilies(SeedType theSeedType);
  /// @brief Try to get a GridItem
  /// @param theGridItemType The type to look fore
  /// @param theGridX The X grid coordinate
  /// @param theGridY The Y grid coordinate
  /// @return GridItem or nullptr if it doesn't exist
  GridItem *GetGridItemAt(GridItemType theGridItemType, int theGridX, int theGridY);
  void OffsetYForPlanting(int &theY, SeedType theSeedType) const;
  /// @brief Get the amount of GraveStones on the Board
  /// @return Number of GraveStones
  int GetGraveStonesCount();
  void InvalidatePlantGrid() {
    mPlantGridDirty = true;
  }
  void EnsurePlantGrid() {
    if (mPlantGridDirty) {
      RebuildPlantGrid();
    }
  }
  void InitCellAppearance();
  void InitPlantRows();
  void InitGridSquareTypes();
  void InitGraveStones(Sexy::MTRand &theLevelRNG);
  void Sync(SaveContext &theContext);

private:
  Board &mBoard;
  bool mPlantGridDirty = true;
  /// @return True if theGridX and theGridY can form a set of CobCannon Coordinates, false otherwise
  bool IsValidCobCannonSpotHelper(int theGridX, int theGridY);
  Reanimation *CreateRakeReanim(int theGridX, int theGridY, int theRenderOrder);
  void RebuildPlantGrid();
  void RemoveUnsoddedRows();
  PlantingReason CanPlantInZenGarden(const PlantsOnLawn &thePlants, SeedType theSeedType) const;
  static PlantingReason CanPlantCoffee(const PlantsOnLawn &thePlants);
  PlantingReason CanPlantOnLawn(int theGridX, int theGridY, const PlantsOnLawn &thePlants, SeedType theSeedType);
  PlantingReason CanPlantPumpkin(const PlantsOnLawn &thePlants) const;
  PlantingReason CanPlantOver(Plant &theNormalPlant, SeedType theSeedType) const;
};
