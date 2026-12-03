#pragma once

#include <array>

#include "Common/ConstEnums.hpp"
#include "Gameplay/LawnGridSize.hpp"

class Board;
class SaveContext;
namespace Sexy {
class Graphics;
}

class BoardIce {
public:
  explicit BoardIce(Board &theBoard) : mBoard(theBoard) {
  }

  std::array<int, MAX_GRID_SIZE_Y> mIceMinX{};
  std::array<int, MAX_GRID_SIZE_Y> mIceTimer{};
  std::array<ParticleSystemID, MAX_GRID_SIZE_Y> mIceParticleID{};
  int mIceTrapCounter = 0;

  /// @brief Draw the ice
  /// @param g Graphics object
  /// @param theGridY The row to draw the ice on
  void DrawIce(Sexy::Graphics *g, int theGridY);
  /// @brief Is the grid space covered in Ice
  /// @return True if the grid at coordinates theGridX and theGridY is ice, false otherwise
  bool IsIceAt(int theGridX, int theGridY);
  /// @brief Update the iced rows on the Board
  void UpdateIce();
  /// @brief Get the ice's render order in a row
  /// @param theRow The reference row
  /// @return The render order
  static int GetIceZPos(int theRow);
  void Sync(SaveContext &theContext);

private:
  Board &mBoard;
  void UpdateIceTrails();
};
