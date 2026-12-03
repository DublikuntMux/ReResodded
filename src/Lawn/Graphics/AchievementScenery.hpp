#pragma once

#include <memory>

namespace Sexy {
class Graphics;
class Image;
} // namespace Sexy

class LawnApp;

// The hole behind the achievements, from the grass below the main menu down to the other side of the world.
// Its images are as wide as the board and are widened for the screen.
class AchievementScenery {
public:
  static constexpr int WALL_LEFT = 100;  // how much of the hole's images is the wall at the left
  static constexpr int WALL_RIGHT = 105; // and at the right
  static constexpr int FIRST_DECORATION_Y = 1125;

  explicit AchievementScenery(LawnApp *theApp);
  ~AchievementScenery();

  /// @param theVisibleTop What part of the hole is on the screen
  /// @param theHeight How deep the hole is
  /// @param theDecorationOffset How much deeper the things in the hole are
  void Draw(Sexy::Graphics *g, int theVisibleTop, int theHeight, int theDecorationOffset);

  static int GetTileHeight();

private:
  LawnApp *mApp;
  std::unique_ptr<Sexy::Image> mHeader;
  std::unique_ptr<Sexy::Image> mBottom;

  void MakeHeader();
  void MakeBottom();
  void FadeMenuIntoHeader();
  void DrawHeader(Sexy::Graphics *g);
  void DrawWithMovedSides(Sexy::Graphics *g, Sexy::Image *theImage, int theY, int theLeft, int theMiddle, int theMiddleEnd, int theRight);
};
