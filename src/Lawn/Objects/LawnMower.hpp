#pragma once

#include "Common/ConstEnums.hpp"
#include "SexyAppFramework/Rect.hpp"

class SaveContext;

class LawnApp;
class Board;
class Zombie;
namespace Sexy {
class Graphics;
};

class LawnMower {
public:
  LawnApp *mApp = nullptr;
  Board *mBoard = nullptr;
  float mPosX = -160.0f;
  float mPosY = 0.0f;
  unsigned int mPoolId = 0;
  int mRenderOrder = 0;
  int mRow = 0;
  int mAnimTicksPerFrame = 0;
  ReanimationID mReanimID{};
  int mChompCounter = 0;
  int mRollingInCounter = 0;
  int mSquishedCounter = 0;
  LawnMowerState mMowerState = LawnMowerState::MOWER_READY;
  bool mDead = false;
  bool mVisible = true;
  LawnMowerType mMowerType{};
  float mAltitude = 0.0f;
  MowerHeight mMowerHeight = MowerHeight::MOWER_HEIGHT_LAND;
  int mLastPortalX = -1;

  /// @brief Initialize the LawnMower
  /// @param theRow The row to spawn the LawnMower on
  void LawnMowerInitialize(int theRow);

  /// @brief Start the LawnMower
  void StartMower();

  /// @brief Update the LawnMower
  void Update();

  /// @brief Draw the LawnMower
  /// @param g Graphics object
  void Draw(Sexy::Graphics *g) const;

  /// @brief Destroy the LawnMower, you can't use it anymore
  void Die();

  /// @brief Get the LawnMower's World-Space attack rect
  Sexy::Rect GetLawnMowerAttackRect() const;

  /// @brief Update the LawnMower's Pool State
  void UpdatePool();

  /// @brief Mow a Zombie
  /// @param theZombie Zombie to mow down
  void MowZombie(Zombie *theZombie);

  /// @brief Squish the LawnMower
  void SquishMower();

  /// @brief Set the SuperMower mode
  /// @param theEnable The state of the SuperMower
  void EnableSuperMower(bool theEnable) const;

  void Sync(SaveContext &theContext);
};
