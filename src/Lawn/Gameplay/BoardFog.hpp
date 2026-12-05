#pragma once

#include <array>

#include "Gameplay/LawnGridSize.hpp"

class Board;
class SaveContext;
class Plant;

namespace Sexy {
class Graphics;
}

class BoardFog {
public:
  explicit BoardFog(Board &theBoard) : mBoard(theBoard) {
  }

  std::array<std::array<int, MAX_GRID_SIZE_Y + 1>, MAX_GRID_SIZE_X> mGridCelFog{};
  float mFogOffset = 0.0f;
  int mFogBlownCountDown = 0;

  /// @brief Draw the level Fog
  /// @param g Graphics object
  void DrawFog(Sexy::Graphics *g);
  /// @brief Update the level Fog
  void UpdateFog();
  void UpdateFogOffset();
  void UpdateFogCountDown();
  /// @brief Get the left-most column where fog can appear
  /// @return The column X grid coordinate
  int LeftFogColumn() const;
  /// @param thePlant The plant for position reference
  /// @param theSize The amount of fog to remove (In pixels)
  void ClearFogAroundPlant(Plant *thePlant, int theSize);
  void Sync(SaveContext &theContext);

private:
  Board &mBoard;
};
