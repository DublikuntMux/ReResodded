#pragma once

#include "Common/ConstEnums.hpp"

class Board;
class Plant;
class Zombie;

class HitResult {
public:
  void *mObject;
  GameObjectType mObjectType;
};

class BoardHitTest {
public:
  explicit BoardHitTest(Board &theBoard) : mBoard(theBoard) {
  }

  /// @param x The X coordinate
  /// @param y The Y coordinate
  /// @param theHitResult The HitResult to fill with data
  /// @return	True if the mouse hits something
  bool MouseHitTest(int x, int y, HitResult *theHitResult);
  /// @brief Get Zombie at the mouse position
  /// @param theX The X Coordinate
  /// @param theY	The Y Coordinate
  /// @return Zombie or nullptr if it doesn't exist
  Zombie *ZombieHitTest(int theMouseX, int theMouseY);
  /// @brief Test if a Plant it's hovered
  /// @param theX The X coordinate
  /// @param theY The Y coordinate
  /// @return Plant or nullptr if none was found
  Plant *ToolHitTest(int theX, int theY);
  /// @param x The X coordinate
  /// @param y The Y coordinate
  /// @param theHitResult The HitResult to fill with data
  /// @return True if a Plant is present at coordinates, false otherwise
  bool MouseHitTestPlant(int x, int y, HitResult *theHitResult);

private:
  Board &mBoard;
  Plant *SpecialPlantHitTest(int x, int y);
  /// @brief Setup the Plant mouse hover
  /// @param theHitResult Object containing mouse hit information
  /// @return Plant or nullptr if none was found
  Plant *ToolHitTestHelper(HitResult *theHitResult) const;
  bool MouseHitTestCoin(int x, int y, HitResult &theHitResult);
  bool MouseHitTestStinky(int x, int y, HitResult &theHitResult) const;
  bool MouseHitTestZenTool(int x, int y, HitResult &theHitResult);
  bool MouseHitTestScaryPot(int x, int y, HitResult &theHitResult);
};
