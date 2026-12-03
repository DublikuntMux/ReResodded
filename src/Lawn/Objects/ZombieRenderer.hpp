#pragma once

#include "Common/ConstEnums.hpp"
#include "SexyAppFramework/Color.hpp"
#include "SexyAppFramework/Point.hpp"

class Zombie;
class SaveContext;
class Reanimation;
namespace Sexy {
class Graphics;
class Image;
} // namespace Sexy

inline constexpr float CLIP_HEIGHT_OFF = -200.0f;
inline constexpr float CLIP_HEIGHT_LIMIT = -100.0f;
inline constexpr int RENDER_GROUP_ZOMBATAR_COSMETICS = 9;
inline constexpr int RENDER_GROUP_BOSS_FIREBALL_TOP = 8;
inline constexpr int RENDER_GROUP_BOSS_FIREBALL_ADDITIVE = 7;
inline constexpr int RENDER_GROUP_BOSS_BACK_ARM = 6;
inline constexpr int RENDER_GROUP_BOSS_FRONT_LEG = 5;
inline constexpr int RENDER_GROUP_BOSS_BACK_LEG = 4;
inline constexpr int RENDER_GROUP_OVER_SHIELD = 3;
inline constexpr int RENDER_GROUP_ARMS = 2;
inline constexpr int RENDER_GROUP_SHIELD = 1;

class ZombieDrawPosition {
public:
  int mHeadX;
  int mHeadY;
  int mArmY;
  float mBodyY;
  float mImageOffsetX;
  float mImageOffsetY;
  float mClipHeight;
};

class ZombieRenderer {
public:
  int mZombieFade = -1;
  ReanimationID mMoweredReanimID = ReanimationID::REANIMATIONID_NULL;

  void Sync(SaveContext &theContext);

  /// @brief Draw the Zombie
  /// @param theGraphics Graphics object
  void Draw(Zombie &theZombie, Sexy::Graphics *theGraphics) const;
  /// @brief Get the drawing offsets for the sprite-sheet Zombie (Beta 0.1.1.1014)
  /// @param theDrawPos The Offset object to edit
  static void GetDrawPos(Zombie &theZombie, ZombieDrawPosition &theDrawPos);
  /// @brief Draws the Zombie's Reanimation at the specified position and render group
  /// @param theGraphics Graphics context to draw to
  /// @param theDrawPos The position data used to place the Zombie on screen
  /// @param theBaseRenderGroup The base render group layer for draw ordering
  void DrawReanim(Zombie &theZombie, Sexy::Graphics *theGraphics, const ZombieDrawPosition &theDrawPos, int theBaseRenderGroup) const;
  /// @brief Draws the Zombie's shadow beneath it
  /// @param theGraphics Graphics context to draw to
  static void DrawShadow(Zombie &theZombie, Sexy::Graphics *theGraphics);
  /// @brief Checks whether this Zombie should display a shadow
  /// @return True if the Zombie has a shadow, false otherwise
  static bool HasShadow(Zombie &theZombie);

  static void RaiseToHighGround(Zombie &theZombie, ZombieDrawPosition &theDrawPos);

private:
  class ReanimColors {
  public:
    Sexy::Color mOverride;
    Sexy::Color mExtraAdditive;
    bool mEnableExtraAdditive{};

    void ApplyTo(Reanimation *theReanim) const;
  };
  /// @brief Sets up and validates the draw state for the Zombie-won sequence
  /// @param theGraphics Graphics context used for rendering
  /// @return True if the won draw state was set up successfully, false otherwise
  static bool SetupDrawZombieWon(Zombie &theZombie, Sexy::Graphics *theGraphics);
  // Steps of DrawReanim.
  static ReanimColors GetBodyColors(Zombie &theZombie, int theFadeAlpha);
  static ReanimColors GetShieldColors(Zombie &theZombie, int theFadeAlpha);
  // Steps of GetDrawPos.
  static Sexy::Point GetHeadOffset(const Zombie &theZombie);
};
