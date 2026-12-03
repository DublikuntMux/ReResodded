#pragma once

#include <array>
#include <span>

#include "Common/ConstEnums.hpp"
#include "Gameplay/LawnGridSize.hpp"

class Board;
class SaveContext;
namespace Sexy {
class Graphics;
class Image;
} // namespace Sexy

class BoardScenery {
public:
  explicit BoardScenery(Board &theBoard) : mBoard(theBoard) {
  }

  BackgroundType mBackground = BackgroundType::BACKGROUND_1_DAY;
  int mSodPosition = 0;
  ParticleSystemID mPoolSparklyParticleID = ParticleSystemID::PARTICLESYSTEMID_NULL;

  /// @brief Draw the lawn
  /// @param g Graphics object
  void DrawBackdrop(Sexy::Graphics *g);
  /// @return Whether the stage is a lawn that the camera can pan over
  bool IsLawn() const;
  Sexy::Image *GetBackdropImage() const;
  /// @return Where the left edge of the lawn image is on the board
  int GetBackdropX() const;
  /// @return Where the right edge of the lawn image is on the board
  int GetBackdropRight() const;
  /// @return The images of the bushes that zombies come out of, one for each row. There are none on the roof.
  std::span<Sexy::Image **const> GetBushImages() const;
  /// @brief Shake the bush of a row as a zombie comes out of it
  void RustleBush(int theRow);
  void UpdateBushes();
  /// @brief Draw what is behind the zombies that are in the bushes
  /// @param g Graphics object
  void DrawBushBase(Sexy::Graphics *g) const;
  /// @brief Draw the bush in front of the zombies of a row
  /// @param g Graphics object
  void DrawBush(Sexy::Graphics *g, int theRow);
  /// @brief Draw the pole in front of the edge of the roof, closer to the camera than the board
  /// @param g Graphics object
  void DrawPole(Sexy::Graphics *g);
  /// @brief Is the stage during the Night
  /// @return True if the stage is during the Night, false otherwise
  bool StageIsNight() const;
  /// @brief Does the stage have a Pool
  /// @return True if the stage has a Pool, false otherwise
  bool StageHasPool() const;
  /// @brief Does the stage have 6 Rows
  /// @return True if the stage has 6 Rows, false otherwise
  bool StageHas6Rows() const;
  /// @brief Does the stage have Fog
  /// @return True if the stage has Fog, false otherwise
  bool StageHasFog() const;
  /// @brief Does the stage have GraveStones
  /// @return True if the Stage has GraveStones, false otherwise
  bool StageHasGraveStones() const;
  /// @brief Setup the Background image and rows
  void PickBackground();
  void UpdatePool();
  /// @brief Draw the top layer of the door
  /// @param g Graphics object
  void DrawHouseDoorTop(Sexy::Graphics *g) const;
  /// @brief Draw the buttom layer of the door
  /// @param g Graphics object
  void DrawHouseDoorBottom(Sexy::Graphics *g) const;
  /// @brief Does the stage have a roof
  /// @return True if the stage has a roof, false otherwise
  bool StageHasRoof() const;
  /// @return True if Zombies can walk from the right, false otherwise
  bool StageHasZombieWalkInFromRight() const;
  /// @brief Load the background images from their respective groups
  void LoadBackgroundImages() const;
  void Sync(SaveContext &theContext);

private:
  Board &mBoard;
  std::array<int, MAX_GRID_SIZE_Y> mBushRustleCounters{};

  void DrawWaterAndLight(Sexy::Graphics *g) const;
};
