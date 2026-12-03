#pragma once

#include <array>

#include "Common/ObjectType.hpp"
#include "Objects/Plant.hpp"
#include "Objects/PlantDefinition.hpp"
#include "SexyAppFramework/Graphics.hpp"

class Coin;
class GridItem;

inline constexpr int MAX_MAGNET_ITEMS = 5;

enum class MagnetItemType : int {
  MAGNET_ITEM_NONE,
  MAGNET_ITEM_PAIL_1,
  MAGNET_ITEM_PAIL_2,
  MAGNET_ITEM_PAIL_3,
  MAGNET_ITEM_FOOTBALL_HELMET_1,
  MAGNET_ITEM_FOOTBALL_HELMET_2,
  MAGNET_ITEM_FOOTBALL_HELMET_3,
  MAGNET_ITEM_DOOR_1,
  MAGNET_ITEM_DOOR_2,
  MAGNET_ITEM_DOOR_3,
  // MAGNET_ITEM_PROPELLER,
  MAGNET_ITEM_POGO_1,
  MAGNET_ITEM_POGO_2,
  MAGNET_ITEM_POGO_3,
  MAGNET_ITEM_JACK_IN_THE_BOX,
  MAGNET_ITEM_LADDER_1,
  MAGNET_ITEM_LADDER_2,
  MAGNET_ITEM_LADDER_3,
  MAGNET_ITEM_LADDER_PLACED,
  MAGNET_ITEM_SILVER_COIN,
  MAGNET_ITEM_GOLD_COIN,
  MAGNET_ITEM_DIAMOND,
  MAGNET_ITEM_PICK_AXE,
};

class MagnetItem {
public:
  float mPosX = 0.0f;
  float mPosY = 0.0f;
  float mDestOffsetX = 0.0f;
  float mDestOffsetY = 0.0f;
  MagnetItemType mItemType = MagnetItemType::MAGNET_ITEM_NONE;

  void Sync(SaveContext &theContext);
};

namespace Plants {
// Plants that pull items to themselves.
class Magnet : public Plant {
public:
  void OffsetFirstItem(int theDeltaX, int theDeltaY);
  void DrawMagnetItems(Sexy::Graphics *theGraphics);
  /// @brief Should it draw the magnet items on top of other plants
  virtual bool DrawsItemsOnTop() const = 0;
  void Sync(SaveContext &theContext) override;

protected:
  std::array<MagnetItem, MAX_MAGNET_ITEMS> mMagnetItems{};

  void Setup(Reanimation *theBodyReanim) override;
};

class MagnetShroom : public ClassOf<MagnetShroom, Plant, Magnet> {
public:
  static const PlantDefinition DEFINITION;

  bool DrawsItemsOnTop() const override;

protected:
  void UpdateBehavior() override;
  void DrawOverlay(Sexy::Graphics *g) override;

private:
  void AttractZombieItem(Zombie *theZombie);
  void PullMagnetItems();
  void FinishCharging();
  Zombie *FindZombie();
  GridItem *FindLadder();
  void AttractLadder(GridItem *theLadder);
};

// Collects coins.
class GoldMagnet : public ClassOf<GoldMagnet, Plant, Magnet> {
public:
  static const PlantDefinition DEFINITION;

  bool DrawsItemsOnTop() const override;

protected:
  void UpdateBehavior() override;

private:
  MagnetItem *GetFreeMagnetItem();
  Coin *FindTarget();
  void FindTargets();
  bool IsAGoldMagnetAboutToSuck();
};
} // namespace Plants
