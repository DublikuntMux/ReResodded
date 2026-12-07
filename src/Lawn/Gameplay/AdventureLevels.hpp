#pragma once

#include <optional>
#include <span>
#include <variant>

#include "Common/ConstEnums.hpp"
#include "Objects/CoinType.hpp"
#include "Objects/PlantType.hpp"
#include "Objects/ZombieType.hpp"

namespace Sexy {
class Image;
}

struct GraveStoneColumn {
  int mGridX;
  int mCount;
};

// A group of zombies that appears on the lawn at once
struct ZombieAmbush {
  int mCount = 3;
  int mPoints = 7;
};

// Something other than a seed
struct FoundItem {
  CoinType mCoin;
  const char *mTitle;
  const char *mName;
  const char *mDescription;
  Sexy::Image **mImage;
  int mImageY;
  // As the player picks it up
  const int *mSound = nullptr;
};

// A letter from the zombies
struct ZombieNote {
  const char *mBackgroundResources;
  const char *mNoteResources;
  Sexy::Image **mBackground;
  Sexy::Image **mNote;
  int mNoteX;
  int mNoteY;
};

struct MoneyBag {
};

struct SilverSunflower {
};

using LevelAward = std::variant<MoneyBag, SeedType, FoundItem, ZombieNote, SilverSunflower>;

// What there is on a level of the adventure. How it is played, where that differs from other levels, is in its GameModeDefinition.
struct AdventureLevel {
  BackgroundType mBackground = BackgroundType::BACKGROUND_1_DAY;
  int mNumWaves = 10;
  // The zombies its waves are made of
  std::span<const ZombieType> mZombies = std::span<const ZombieType, 0>{};
  // The zombies that the player meets here for the first time, starting with the one that has to appear
  std::span<const ZombieType> mNewZombies = std::span<const ZombieType, 0>{};
  // The zombies that come out of the pool or down to the roof in the final wave
  ZombieAmbush mAmbush = {};
  // How many rows at the top, and as many at the bottom, have no grass the first time
  int mUnsoddedRows = 0;
  std::span<const GraveStoneColumn> mGraves = std::span<const GraveStoneColumn, 0>{};
  int mLeftFogColumn = 5;
  int mFlowerPotColumns = 0;
  // What the player gets for it the first time
  LevelAward mAward = MoneyBag{};

  SeedType GetAwardSeed() const;
  CoinType GetAwardCoin() const;
  bool HasAwardScreen() const;
  bool EndsWithNote() const;
  bool HasZombie(ZombieType theZombieType) const;
};

/// @return A level without anything special if there is no such level
const AdventureLevel &GetAdventureLevel(int theLevel);
/// @return The level at which the player meets a zombie for the first time, none if it is not in the adventure
std::optional<int> GetFirstLevelWithZombie(ZombieType theZombieType);
/// @return Whether the player has met a zombie once a level is reached
bool HasMetZombie(ZombieType theZombieType, int theLevel);
/// @return Whether the player has got a seed, from the levels before one or from the start
bool IsSeedAwardedBefore(SeedType theSeedType, int theLevel);
