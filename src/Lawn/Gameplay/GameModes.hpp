#pragma once

#include <array>
#include <cstdint>
#include <optional>
#include <span>

#include "Common/ConstEnums.hpp"
#include "Objects/CoinType.hpp"
#include "Objects/PlantType.hpp"
#include "Objects/ZombieType.hpp"
#include "SexyAppFramework/EnumUtils.hpp"

enum class MusicTune : int;

// The rules in which a game mode, or an adventure level that plays like one, differs from an ordinary level
enum class
#ifdef __clang__
    [[clang::flag_enum]]
#endif
    GameModeTraits : std::uint64_t {
      NONE = 0,
      // What kind of level it is
      SURVIVAL = 1ULL << 0U,
      SURVIVAL_NORMAL = 1ULL << 1U,
      SURVIVAL_HARD = 1ULL << 2U,
      PUZZLE = 1ULL << 3U,
      ENDLESS = 1ULL << 4U,
      SCARY_POTTER = 1ULL << 5U,
      I_ZOMBIE = 1ULL << 6U,
      BEGHOULED = 1ULL << 7U,
      WALLNUT_BOWLING = 1ULL << 8U,
      WHACK_A_ZOMBIE = 1ULL << 9U,
      LITTLE_TROUBLE = 1ULL << 10U,
      STORMY_NIGHT = 1ULL << 11U,
      BUNGEE_BLITZ = 1ULL << 12U,
      ZOMBIE_MUTINY = 1ULL << 42U,
      MINI_BOSS = 1ULL << 13U,
      FINAL_BOSS = 1ULL << 14U,
      // A garden to tend: garden tools and a store button instead of the shovel and the game menu
      GARDEN = 1ULL << 15U,
      // A story played by the cut scene, with zombies only for show
      SCRIPTED_CUTSCENE = 1ULL << 16U,
      // Saving and menus
      NOT_SAVED = 1ULL << 17U,
      NO_RESTART = 1ULL << 18U,
      // The intro
      NO_STREET_INTRO = 1ULL << 19U,
      NO_READY_SET_PLANT = 1ULL << 20U,
      NO_START_MUSIC = 1ULL << 21U,
      // What the board has
      NO_LAWN_MOWERS = 1ULL << 22U,
      NO_SHOVEL = 1ULL << 23U,
      NO_RAKE = 1ULL << 24U,
      NO_GRAVE_STONES = 1ULL << 25U,
      NO_FOG = 1ULL << 26U,
      RAIN = 1ULL << 27U,
      UNSODDED = 1ULL << 28U,   // Only the middle rows have grass
      GOAL_METER = 1ULL << 29U, // The progress meter shows how near the goal is instead of the waves
      // Seeds and sun
      NO_SEED_BANK = 1ULL << 30U,
      PLANT_WHOLE_COLUMNS = 1ULL << 31U,
      FIXED_SEEDS = 1ULL << 32U, // The player does not choose the seeds
      READY_SEEDS = 1ULL << 33U, // Seed packets do not have to recharge first
      NO_SUN_PLANTS = 1ULL << 34U,
      NO_SUN_FROM_SKY = 1ULL << 35U,
      // Zombies and waves
      ZOMBOTANY = 1ULL << 36U,
      NO_WALK_IN_ZOMBIES = 1ULL << 37U,
      ALL_ZOMBIES_FROM_START = 1ULL << 38U, // Zombies ignore the first wave they are allowed in
      CONTINUOUS = 1ULL << 39U,             // The waves go on until the goal is reached
      FAST_WAVES = 1ULL << 40U,
      LONG_FLAG_PAUSE = 1ULL << 41U,
    };
template <>
inline constexpr bool Sexy::ENABLE_BITMASK_OPERATORS<GameModeTraits> = true;

// The part of Challenge that plays the level
enum class MinigameType : int {
  NONE,
  BEGHOULED,
  I_ZOMBIE,
  SCARY_POTTER,
  WHACK_A_ZOMBIE,
  TREE_OF_WISDOM,
  SLOT_MACHINE,
  ZOMBIQUARIUM,
  SQUIRREL,
  PORTAL_COMBAT,
  WEATHER,
  WALLNUT_BOWLING,
  ART_CHALLENGE,
  LAST_STAND,
  ZEN_GARDEN,
  FINAL_BOSS,
  NUM_MINIGAME_TYPES,
};

struct ConveyorSeed {
  SeedType mSeedType;
  int mWeight{};
};

inline constexpr int ART_CHALLENGE_SIZE_X = 9;
inline constexpr int ART_CHALLENGE_SIZE_Y = 6;
using ArtLayout = std::array<std::array<SeedType, ART_CHALLENGE_SIZE_X>, ART_CHALLENGE_SIZE_Y>;

inline constexpr auto DEFAULT_ZOMBIES = std::to_array<ZombieType>({
    ZombieType::Of<Zombies::Normal>(),
    ZombieType::Of<Zombies::Conehead>(),
    ZombieType::Of<Zombies::Buckethead>(),
});

// What makes a game mode or an adventure level special
struct GameModeDefinition {
  GameModeTraits mTraits = GameModeTraits::NONE;
  MinigameType mMinigame = MinigameType::NONE;
  // Missing for adventure mode, where it depends on the level
  std::optional<BackgroundType> mBackground = std::nullopt;
  // Missing where it depends on the background, MUSIC_TUNE_NONE for silence
  std::optional<MusicTune> mMusic = std::nullopt;
  // Missing where it depends on Crazy Dave
  std::optional<MusicTune> mIntroMusic = std::nullopt;
  int mNumWaves = 40;
  int mZombiePointsMultiplier = 1;
  int mFirstWave = 0;
  // The time until the first wave, 0 to leave it as it is
  int mZombieCountDown = 0;
  int mZombieCountDownStart = 0;
  int mStartingSun = 50;
  CoinType mSunFromSky = CoinType::Of<Coins::Sun>();
  std::span<const ZombieType> mZombies = DEFAULT_ZOMBIES;
  // The seeds the player is given instead of choosing them
  std::span<const SeedType> mSeeds = std::span<const SeedType, 0>{};
  // Empty without a conveyor belt
  std::span<const ConveyorSeed> mConveyorSeeds = std::span<const ConveyorSeed, 0>{};
  std::span<const SeedType> mFirstConveyorSeeds = std::span<const SeedType, 0>{};
  int mConveyorCountDown = 0;
  float mConveyorDelayMultiplier = 1.0f;
  // The plants to place to win, and how the player is told
  const ArtLayout *mArtLayout = nullptr;
  const char *mGoalAdvice = nullptr;
  // Every how many stages there is a prize
  int mStagesPerAward = 1;
  std::span<const ReanimationType> mReanims = std::span<const ReanimationType, 0>{};
  // The number of columns in which the plants of I, Zombie stand
  int mIZombiePlantColumns = 0;
};

const GameModeDefinition &GetGameModeDefinition(GameMode theGameMode);
const GameModeDefinition &GetAdventureLevelDefinition(int theLevel);
