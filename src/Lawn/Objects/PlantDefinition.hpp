#pragma once

#include <array>
#include <optional>

#include "Common/ConstEnums.hpp"
#include "Common/GameConstants.hpp"
#include "Objects/CoinType.hpp"
#include "Objects/PlantType.hpp"
#include "Objects/ProjectileType.hpp"
#include "Objects/ZombieDefinition.hpp"
#include "Objects/ZombieType.hpp"
#include "SexyAppFramework/EnumUtils.hpp"
#include "TodLib/TodCommon.hpp"
#include "TodLib/TodFoley.hpp"

namespace Sexy {
class Image;
}

enum class PlantTraits : unsigned long long {
  NONE = 0,
  NOCTURNAL = 1ull << 0U,
  AQUATIC = 1ull << 1U,
  FLYING = 1ull << 2U,
  UPGRADE = 1ull << 3U,
  BIG_TIME_GROWTH = 1ull << 4U,
  SPECIAL_WHEN_SQUISHED = 1ull << 5U,
  SLOW_BLINK = 1ull << 6U,
  SHAKES_BEFORE_SPECIAL = 1ull << 7U,
  SPIKY = 1ull << 8U,
  SHOOTS_THROUGH_PORTALS = 1ull << 9U,
  TARGETS_LIVE_UNGRABBED_ZOMBIES = 1ull << 10U,
  SKIPS_ZOMBIE_PEA_COLLISION = 1ull << 11U,
  DRIVE_OVER_IGNORED = 1ull << 12U,
  DRIVE_OVER_ONLY_ASLEEP = 1ull << 13U,
  TOUGH_DEFENSE = 1ull << 14U,
  CHEW_IMMUNE_WHEN_AWAKE = 1ull << 15U,
  BUNGEE_CANNOT_STEAL = 1ull << 16U,
  BLOCKS_VAULT = 1ull << 17U,
  SURVIVES_CRUSHING = 1ull << 18U,
  IS_PLANTING_BASE = 1ull << 19U,
  FAST_GARDEN_IDLE = 1ull << 20U,
  REPAIRABLE_NUT = 1ull << 21U,
  FACES_LEFT = 1ull << 22U,
  TARGETS_ANY_ROW = 1ull << 23U,
  TARGETS_ADJACENT_ROWS = 1ull << 24U,
  KEEPS_PUMPKIN_AFLOAT = 1ull << 25U,
  ARMOR_OVERLAY = 1ull << 26U,
  COLLECTS_MULTIPLE_MAGNET_ITEMS = 1ull << 27U,
  BIG_SLEEP_PREVIEW = 1ull << 28U,
  PRIMARY_BASE_IS_GROUND = 1ull << 29U,
  PRIMARY_BASE_IS_WATER = 1ull << 30U,
  GIANT_BOWLING = 1ull << 31U,
  CANNOT_BE_ZOMBIE_TARGET = 1ull << 32U,
  OCCUPIES_TWO_COLUMNS = 1ull << 33U,
  HEATS_PEAS = 1ull << 34U,
  EXPLOSIVE_BOWLING = 1ull << 35U,
  IMITATED_LESS_WASHED_OUT = 1ull << 36U,
};
template <>
inline constexpr bool Sexy::ENABLE_BITMASK_OPERATORS<PlantTraits> = true;

struct PlantCollision {
  int mX = 10;
  int mWidthDelta = -20;
  int mFixedWidth = 0;
  int mFixedHeight = 0;
};

struct PlantBodyTransform {
  float mScale = 1.0f;
  float mX = 0.0f;
  float mY = 0.0f;
};

// How a plant looks as it is eaten
struct PlantCracks {
  const char *mTrack;
  Sexy::Image **mCracked1;
  Sexy::Image **mCracked2;
  int mParticleY = 0;
};

// The image with which a plant does not blink
struct PlantBlinkBlock {
  const char *mTrack;
  Sexy::Image **mImage;
};

struct PlantShotTiming {
  float mHeadRate = 35.0f;
  int mHeadCounter = 33;
  float mBodyRate = 35.0f;
  int mBodyCounter = 29;
  bool mAlwaysAnimateBody = false;
  int mRepeatCounter = 0;
  bool mRepeatRearShot = false;
  std::array<int, 4> mFireCounters{};
  bool mRetarget = false;
  std::array<int, 4> mParticleCounters{};
  ParticleEffect mParticle = ParticleEffect::PARTICLE_NONE;
  int mParticleX = 0;
  int mParticleY = 0;
};

struct PlantAttackArea {
  int mX = 60;
  int mY = 0;
  int mWidth = BOARD_WIDTH;
  int mHeight = 0;
  bool mUsePlantWidth = false;
  bool mBehind = false;
  bool mAbsolute = false;
};

// What a plant shoots and where the shot starts, relative to the plant
struct PlantShot {
  ProjectileType mProjectileType;
  int mOriginX;
  int mOriginY;
  // The shot also follows the movement of a pea plant's head.
  bool mFollowsPeaHead = false;
  std::optional<FoleyType> mExtraLaunchSound = std::nullopt;
};

struct PlantMuzzle {
  ParticleEffect mEffect;
  int mOffsetX;
};

struct PlantProduction {
  int mSunCount = 0;
  bool mProducesCoins = false;
  CoinType mBigTimeBonus = CoinType::FromIndex(-1);
  int mIZombieSunHealthStep = 0;
};

struct PlantShadow {
  float mOffsetX = -3.0f;
  float mOffsetY = 51.0f;
  float mScale = 1.0f;
  bool mVisible = true;
};

// How a plant stands in a pot, with a part that depends on the size of the pot
struct PlantPotOffset {
  float mY = 0.0f;
  float mScaleFix = 0.0f;
};

// What the player is told about planting an upgrade
struct PlantUpgrade {
  SeedType mBase;
  const char *mWarning;
  AdviceType mNeedsAdvice;
  const char *mNeedsText;
  AdviceType mOnlyOnAdvice;
  const char *mOnlyOnText;
};

inline constexpr unsigned int DAMAGES_LOBBED_AT = GetBit(DamageRangeFlags::DAMAGES_GROUND) | GetBit(DamageRangeFlags::DAMAGES_SUBMERGED) | GetBit(DamageRangeFlags::DAMAGES_DOG);
inline constexpr unsigned int DAMAGES_ALL_AROUND = GetBit(DamageRangeFlags::DAMAGES_GROUND) | GetBit(DamageRangeFlags::DAMAGES_FLYING) |
                                                   GetBit(DamageRangeFlags::DAMAGES_DOG) | GetBit(DamageRangeFlags::DAMAGES_SUBMERGED) |
                                                   GetBit(DamageRangeFlags::DAMAGES_DYING) | GetBit(DamageRangeFlags::DAMAGES_UNDERGROUND) |
                                                   GetBit(DamageRangeFlags::DAMAGES_OFF_GROUND);

// What the plants of a class have in common, and what their seed packets are like. The seed packets that are not of plants
// use only the latter.
struct PlantDefinition {
  ReanimationType mReanimationType = ReanimationType::REANIM_NONE;
  int mPacketIndex = 0;
  int mSeedCost = 0;
  int mRefreshTime = 0;
  bool mIsShooter = false;
  int mLaunchRate = 0;
  const char *mPlantName = "";
  PlantTraits mTraits = PlantTraits::NONE;

  int mHealth = 300;
  int mWidth = 80;
  std::optional<std::array<int, 2>> mBowlingAnimRate = std::nullopt;
  std::array<float, 2> mSleepOffset{};
  int mPlantingEffectY = 0;
  int mFogClearRadius = 0;
  PlantCollision mCollision{};
  std::optional<PlantUpgrade> mUpgrade = std::nullopt;
  PlantBodyTransform mBodyTransform{};
  std::optional<PlantCracks> mCracks = std::nullopt;
  std::optional<PlantBlinkBlock> mBlinkBlock = std::nullopt;
  PlantShotTiming mShotTiming{};
  unsigned int mDamageRanges = GetBit(DamageRangeFlags::DAMAGES_GROUND);
  PlantAttackArea mAttackArea{};
  std::optional<PlantShot> mShot = std::nullopt;
  // If the secondary weapon differs from the primary one
  std::optional<PlantShot> mSecondaryShot = std::nullopt;
  std::optional<PlantMuzzle> mMuzzle = std::nullopt;
  PlantProduction mProduction{};
  PlantShadow mShadow{};
  float mHeightOffset = 0.0f;
  PlantPotOffset mPotOffset{};
  float mSquishedOffsetY = 0.0f;
  // Reanimations it needs apart from its own
  std::array<ReanimationType, 2> mExtraReanims{ReanimationType::REANIM_NONE, ReanimationType::REANIM_NONE};

  PacketLayout mPacketLayout{};
  // Cel in the pictures of plants that are too large for the packet
  std::optional<int> mPacketPicture = std::nullopt;
  // Cel of the background of the packet
  std::optional<int> mPacketBackground = std::nullopt;
  // The packet shows nothing but its background.
  bool mHasPictureInBackground = false;
  const char *mPacketLabel = nullptr;
  std::optional<int> mBeghouledCost = std::nullopt;
  const char *mBeghouledLabel = nullptr;
  // The zombie that a packet places
  ZombieType mZombieType = ZombieType::FromIndex(-1);
};
