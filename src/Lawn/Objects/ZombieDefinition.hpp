#pragma once

#include <array>
#include <cstdint>
#include <optional>

#include "Common/ConstEnums.hpp"
#include "Common/GameConstants.hpp"
#include "Common/Resources.hpp"
#include "SexyAppFramework/Common.hpp"
#include "SexyAppFramework/EnumUtils.hpp"
#include "SexyAppFramework/Rect.hpp"
#include "TodLib/Reanimator.hpp"

namespace Sexy {
class Image;
}

enum class FoleyType : int;

enum class ZombieTraits : std::uint64_t {
  NONE = 0,
  ZOMBOTANY = 1ULL << 0U,
  GARGANTUAR = 1ULL << 1U,
  VEHICLE = 1ULL << 2U,
  AQUATIC = 1ULL << 3U,
  CAN_ENTER_POOL = 1ULL << 4U,
  STAYS_OFF_HIGH_GROUND = 1ULL << 5U,
  NO_WALKING = 1ULL << 6U,
  CONTINUOUS_SPRITE_WALK = 1ULL << 7U,
  TARGETS_SPIKY_PLANTS = 1ULL << 8U,
  DOES_NOT_EAT = 1ULL << 9U,
  KEEPS_BODY_PARTS = 1ULL << 10U,
  MOWER_LEAVES_NO_BODY = 1ULL << 11U,
  IGNORES_NO_BODY_DAMAGE_FLAG = 1ULL << 12U,
  CHOMPER_ONLY_BITES = 1ULL << 13U,
  HAS_YUCKY_FACE = 1ULL << 14U,
  CAN_DANCE_IN_DANCE_MODE = 1ULL << 15U,
  USES_FIRST_WALK_ANIMATION = 1ULL << 16U,
  NO_DAISIES = 1ULL << 17U,
  NO_BUTTER = 1ULL << 18U,
  NO_SHADOW = 1ULL << 19U,
  SQUASH_EXTRA_TARGET_RANGE = 1ULL << 20U,
  TARGETABLE_IN_ANY_ROW = 1ULL << 21U,
  FIXED_MOVE_ANIM_RATE = 1ULL << 22U,
  WALKS_WITHOUT_CHILL_SLOWDOWN = 1ULL << 23U,
  NO_GROAN = 1ULL << 24U,
  USES_PHASE_EATING_ANIM = 1ULL << 25U,
  NO_CHILL = 1ULL << 26U,
  BURNS_IN_PLACE = 1ULL << 27U,
  MOWER_IMMUNE = 1ULL << 28U,
  UPDATES_DURING_INTRO = 1ULL << 29U,
  EXTRA_POOL_RISE_STEP = 1ULL << 30U,
  IGNORES_LADDERS = 1ULL << 31U,
  BURN_ONLY_HURTS = 1ULL << 32U,
  // Appears only in the pool
  POOL_ONLY = 1ULL << 33U,
  // Appears only along with other zombies
  SPAWNED_ONLY = 1ULL << 34U,
};
template <>
inline constexpr bool Sexy::ENABLE_BITMASK_OPERATORS<ZombieTraits> = true;

// Relative to the zombie
struct ZombieShadow {
  float mOffsetX;
  float mBackwardsOffsetX;
  float mOffsetY;
  float mScale = 1.0f;
};

// An image over the zombie
struct ZombieOverlay {
  float mOffsetX = 0.0f;
  float mOffsetY = 0.0f;
  float mScale = 1.0f;
};

struct ZombieLayerChange {
  const char *mTrack = nullptr;
  int mGroup = RENDER_GROUP_HIDDEN;
  bool mIsPrefix = true;
};

// How a zombie loses its outer arm.
struct ZombieLostArm {
  // Hidden together with all tracks that start with their name, or alone.
  std::array<const char *, 2> mHiddenTracks = {"Zombie_outerarm_lower", "Zombie_outerarm_hand"};
  bool mHiddenByPrefix = true;
  // Where the arm drops from.
  const char *mPositionTrack = "Zombie_outerarm_lower";
  // The stump, null if there is no art for it.
  const char *mStumpTrack = "Zombie_outerarm_upper";
  Sexy::Image *const *mStumpImage = &Sexy::IMAGE_REANIM_ZOMBIE_OUTERARM_UPPER2;
  // Replaces the image of the arm particle unless null.
  Sexy::Image *const *mDroppedImage = nullptr;
};

// The zombie inside a pot
struct ZombiePotAppearance {
  float mScale = 0.4f;
  float mOffsetX = 6.0f;
  float mOffsetY = 19.0f;
};

// Where and how large a plant or zombie is drawn on its packet
struct PacketLayout {
  float mScale = 0.5f;
  float mOffsetX = 5.0f;
  float mOffsetY = 8.0f;
};

struct ZombiePlantHead {
  ReanimationType mReanimationType;
  const char *mIdleTrack;
  float mOffsetX;
  float mOffsetY;
  float mScale = 1.0f;
  bool mReplacesUpperBody = false;
};

// What the zombies of a class have in common.
struct ZombieDefinition {
  ReanimationType mReanimationType = ReanimationType::REANIM_NONE;
  int mZombieValue{};
  int mFirstAllowedWave{};
  int mPickWeight{};
  const SexyCharByte *mZombieName{};
  ZombieTraits mTraits = ZombieTraits::NONE;
  const char *mSeaweedHeadTrack = "anim_head1";
  Sexy::Image *const *mHeadImage = nullptr;
  Sexy::Image *const *mInjuredHeadImage = nullptr;
  const char *mHeadTrack = nullptr;
  const char *mCharredTrack = nullptr;
  std::array<ZombieLayerChange, 3> mLayerChanges{};
  ZombieLostArm mLostArm{};
  const char *mFaceDecoration = nullptr;
  // The image of a head that differs from the one in the particle effect, or null
  Sexy::Image *const *mDroppedHeadImage = nullptr;
  // The animation shown on a seed packet and in the almanac
  const char *mIconTrack = "anim_idle";
  const char *mAlmanacIconTrack = nullptr;
  std::optional<ZombiePlantHead> mPlantHead = std::nullopt;
  int mBoardEdgeX = BOARD_EDGE;
  float mFixedWalkSpeed = 0.0f;
  std::array<float, 2> mFastWalkSpeed{};
  float mIZombieWalkSpeed = 0.0f;
  std::optional<FoleyType> mAppearSound = std::nullopt;
  std::optional<FoleyType> mLoopSound = std::nullopt;
  std::optional<FoleyType> mGroanSound = std::nullopt;
  float mRowOffsetY = 0.0f;
  int mDyingDamage = 1;
  float mSeaweedHeadX = 30.0f;
  float mEatAnimRate = 36.0f;
  std::array<float, 2> mDaisiesOffset{20.0f, 100.0f};
  int mMowerMinOverlap = 0;
  int mSquashMinOverlap = 0;
  float mShootingHeadAnimRate = 0.0f;
  int mBodyHealth = 270;
  int mHelmHealth = 0;
  int mShieldHealth = 0;
  int mFlyingHealth = 0;
  Sexy::Rect mBodyRect{36, 0, 42, 115};
  Sexy::Rect mAttackRect{50, 0, 20, 115};
  std::array<float, 2> mChewEvents{0.14f, 0.68f};
  std::array<float, 2> mChewParticleOffset{};
  ParticleEffect mHeadParticle = ParticleEffect::PARTICLE_NONE;
  int mHeadParticleLayer = 1;
  ParticleEffect mMowerExplosion = ParticleEffect::PARTICLE_NONE;
  float mDeathAnimRate = 0.0f;
  std::optional<FoleyType> mDeathSound = std::nullopt;
  std::optional<float> mDeathFallTime = std::nullopt;
  std::optional<float> mDeath2FallTime = std::nullopt;
  std::optional<float> mSuperlongDeathFallTime = std::nullopt;
  CoinMotion mAwardMotion = CoinMotion::COIN_MOTION_COIN;
  float mPoolHouseBacktrack = 80.0f;
  float mLawnHouseYOffset = 0.0f;
  std::array<float, 2> mRoofHouseOffset{};
  float mMiniatureReanimOffsetY = 0.0f;
  float mSpriteOffsetY = 0.0f;
  float mShadowOffsetY = 0.0f;
  int mFlashHealthFraction = 0;
  ReanimationType mCharredType = ReanimationType::REANIM_ZOMBIE_CHARRED;
  std::array<float, 2> mCharredOffset{};
  float mBackwardsCharredOffsetX = 0.0f;
  int mBodyBrokenDivisor = 3;
  std::array<int, 2> mBodyWornFraction{2, 3};
  std::array<int, 2> mImageOffset{};
  std::optional<ZombieShadow> mShadow = std::nullopt;
  std::optional<ZombieOverlay> mIceTrap = ZombieOverlay{46.0f, 0.0f, 1.0f};
  ZombieOverlay mButter{};
  // Reanimations it needs apart from its own
  std::array<ReanimationType, 3> mExtraReanims{ReanimationType::REANIM_NONE, ReanimationType::REANIM_NONE, ReanimationType::REANIM_NONE};
  ZombiePotAppearance mPotAppearance{};
  float mIconY = 40.0f;
  // What it takes to center it in its small window in the almanac, and in front of the big picture
  std::array<int, 2> mAlmanacWindowOffset{};
  std::array<int, 2> mAlmanacPortraitOffset{};
  // In I, Zombie
  int mPacketCost = 0;
  PacketLayout mPacketLayout{};
  bool mHasDoorArms = false;
  bool mIdlesInChimney = true;
};
