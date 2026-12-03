#pragma once

#include <array>

#include "Common/ConstEnums.hpp"
#include "Objects/PlantType.hpp"
#include "Objects/ZombieType.hpp"

class SaveContext;

inline constexpr int NUM_MOTION_TRAIL_FRAMES = 12;

class LawnApp;
class Board;
class Zombie;
namespace Sexy {
class Graphics;
};

class MotionTrailFrame {
public:
  float mPosX;
  float mPosY;
  float mAnimTime;

  void Sync(SaveContext &theContext);
};

class GridItem {
public:
  LawnApp *mApp;
  Board *mBoard;
  GridItemType mGridItemType = GridItemType::GRIDITEM_NONE;
  GridItemState mGridItemState = GridItemState::GRIDITEM_STATE_NORMAL;
  int mGridX = 0;
  int mGridY = 0;
  int mGridItemCounter = 0;
  unsigned int mPoolId = 0;
  int mRenderOrder = 0;
  bool mDead = false;
  float mPosX = 0.0f;
  float mPosY = 0.0f;
  float mGoalX = 0.0f;
  float mGoalY = 0.0f;
  ReanimationID mGridItemReanimID = ReanimationID::REANIMATIONID_NULL;
  ParticleSystemID mGridItemParticleID = ParticleSystemID::PARTICLESYSTEMID_NULL;
  ZombieType mZombieType;
  SeedType mSeedType;
  ScaryPotType mScaryPotType = ScaryPotType::SCARYPOT_NONE;
  bool mHighlighted = false;
  int mTransparentCounter = 0;
  int mSunCount = 0;
  std::array<MotionTrailFrame, NUM_MOTION_TRAIL_FRAMES> mMotionTrailFrames{};
  int mMotionTrailCount = 0;

  GridItem();

  /// @brief Draw the Ladder GridType
  /// @param g Graphics object
  void DrawLadder(Sexy::Graphics *g) const;
  /// @brief Draw the Crater GridType
  /// @param g Graphics object
  void DrawCrater(Sexy::Graphics *g) const;
  /// @brief Draw the GraveStone GridType
  /// @param g Graphics object
  void DrawGraveStone(Sexy::Graphics *g) const;
  /// @brief Destroy the GridItem (can't be used after this)
  void GridItemDie();
  /// @brief Add the GraveStone particles
  void AddGraveStoneParticles() const;
  /// @brief Draw a GridItem
  /// @param g Graphics object
  void DrawGridItem(Sexy::Graphics *g);
  /// @brief Draw the GridItemOverlay
  /// @param g Graphics object
  void DrawGridItemOverlay(Sexy::Graphics *g) const;
  /// @brief Open the Portal GridType
  void OpenPortal();
  /// @brief Update the GridItem
  void Update();
  /// @brief Close the Portal GridType
  void ClosePortal();
  /// @brief Draw the ScaryPot GridType
  /// @param g Graphics object
  void DrawScaryPot(Sexy::Graphics *g) const;
  /// @brief Update the ScaryPot GridType
  void UpdateScaryPot();
  /// @brief Update the Portal GridType
  void UpdatePortal();
  /// @brief Update the Rake GridType
  void UpdateRake();
  /// @brief Find a Zombie for the Rake GridType
  /// @return Zombie or nullptr if it doesn't exist
  Zombie *RakeFindZombie() const;
  /// @brief Draw the IZombieBrain GridType
  /// @param g Graphics object
  void DrawIZombieBrain(Sexy::Graphics *g) const;
  void UpdateBrain();
  /// @brief Draw the Stinky GridType
  /// @param g Graphics object
  void DrawStinky(Sexy::Graphics *g) const;
  /// @brief Is the Portal GridType opened
  /// @return True if the GridType is a portal and it's in the opened state, false otherwise
  bool IsOpenPortal() const;

  void Sync(SaveContext &theContext);
};
