#include "Gameplay/AdventureLevels.hpp"

#include <algorithm>
#include <array>
#include <concepts>
#include <iterator>
#include <optional>
#include <variant>

#include "Common/ConstEnums.hpp"
#include "Common/GameConstants.hpp"
#include "Common/Resources.hpp"
#include "Objects/CoinType.hpp"
#include "Objects/PlantType.hpp"
#include "Objects/ZombieType.hpp"
#include "Objects/Zombies/Swimmers.hpp"
#include "Objects/Zombies/Walkers.hpp"

namespace {
using namespace Sexy;
using namespace Zombies;

template <typename... Classes>
constexpr std::array ZOMBIES = {ZombieType::Of<Classes>()...};

constexpr auto LEVEL_11_GRAVES = std::to_array<GraveStoneColumn>({
    {6, 1},
    {7, 1},
    {8, 2},
});
constexpr auto LEVEL_14_GRAVES = std::to_array<GraveStoneColumn>({
    {5, 1},
    {6, 1},
    {7, 2},
    {8, 3},
});
constexpr auto LEVEL_17_GRAVES = std::to_array<GraveStoneColumn>({
    {4, 1},
    {5, 2},
    {6, 2},
    {7, 3},
    {8, 3},
});
constexpr auto LEVEL_20_GRAVES = std::to_array<GraveStoneColumn>({
    {3, 1},
    {4, 2},
    {5, 2},
    {6, 2},
    {7, 3},
    {8, 3},
});

constexpr auto ADVENTURE_LEVELS = std::to_array<AdventureLevel>({
    // Level 1-1
    {
        .mBackground = BackgroundType::BACKGROUND_1_DAY,
        .mNumWaves = 4,
        .mZombies = ZOMBIES<Normal>,
        .mNewZombies = ZOMBIES<Normal, Flag>,
        .mUnsoddedRows = 2,
        .mAward = SeedType::Of<Plants::Sunflower>(),
    },
    // Level 1-2
    {
        .mBackground = BackgroundType::BACKGROUND_1_DAY,
        .mNumWaves = 6,
        .mZombies = ZOMBIES<Normal>,
        .mUnsoddedRows = 1,
        .mAward = SeedType::Of<Plants::CherryBomb>(),
    },
    // Level 1-3
    {
        .mBackground = BackgroundType::BACKGROUND_1_DAY,
        .mNumWaves = 8,
        .mZombies = ZOMBIES<Normal, Conehead>,
        .mNewZombies = ZOMBIES<Conehead>,
        .mUnsoddedRows = 1,
        .mAward = SeedType::Of<Plants::Wallnut>(),
    },
    // Level 1-4
    {
        .mBackground = BackgroundType::BACKGROUND_1_DAY,
        .mNumWaves = 10,
        .mZombies = ZOMBIES<Normal, Conehead>,
        .mAward = FoundItem{CoinType::Of<Coins::Shovel>(), "[GOT_SHOVEL]", "[SHOVEL]", "[SHOVEL_DESCRIPTION]", &IMAGE_SHOVEL_HI_RES, 137, &SOUND_SHOVEL},
    },
    // Level 1-5
    {
        .mBackground = BackgroundType::BACKGROUND_1_DAY,
        .mNumWaves = 8,
        .mZombies = ZOMBIES<Normal, Conehead>,
        .mAward = SeedType::Of<Plants::PotatoMine>(),
    },
    // Level 1-6
    {
        .mBackground = BackgroundType::BACKGROUND_1_DAY,
        .mNumWaves = 10,
        .mZombies = ZOMBIES<Normal, Conehead, PoleVaulter>,
        .mNewZombies = ZOMBIES<PoleVaulter>,
        .mAward = SeedType::Of<Plants::SnowPea>(),
    },
    // Level 1-7
    {
        .mBackground = BackgroundType::BACKGROUND_1_DAY,
        .mNumWaves = 20,
        .mZombies = ZOMBIES<Normal, Conehead, PoleVaulter>,
        .mAward = SeedType::Of<Plants::Chomper>(),
    },
    // Level 1-8
    {
        .mBackground = BackgroundType::BACKGROUND_1_DAY,
        .mNumWaves = 10,
        .mZombies = ZOMBIES<Normal, Conehead, Buckethead>,
        .mNewZombies = ZOMBIES<Buckethead>,
        .mAward = SeedType::Of<Plants::Repeater>(),
    },
    // Level 1-9
    {
        .mBackground = BackgroundType::BACKGROUND_1_DAY,
        .mNumWaves = 20,
        .mZombies = ZOMBIES<Normal, Conehead, PoleVaulter, Buckethead>,
        .mAward = ZombieNote{"DelayLoad_Background1", "DelayLoad_ZombieNote1", &IMAGE_BACKGROUND1, &IMAGE_ZOMBIE_NOTE1, 131, 132},
    },
    // Level 1-10
    {
        .mBackground = BackgroundType::BACKGROUND_1_DAY,
        .mNumWaves = 20,
        .mZombies = ZOMBIES<Normal, Conehead, PoleVaulter, Buckethead>,
        .mAward = SeedType::Of<Plants::PuffShroom>(),
    },
    // Level 2-1
    {
        .mBackground = BackgroundType::BACKGROUND_2_NIGHT,
        .mNumWaves = 10,
        .mZombies = ZOMBIES<Normal, Newspaper>,
        .mNewZombies = ZOMBIES<Newspaper>,
        .mGraves = LEVEL_11_GRAVES,
        .mAward = SeedType::Of<Plants::SunShroom>(),
    },
    // Level 2-2
    {
        .mBackground = BackgroundType::BACKGROUND_2_NIGHT,
        .mNumWaves = 20,
        .mZombies = ZOMBIES<Normal, Conehead, Buckethead, Newspaper>,
        .mGraves = LEVEL_11_GRAVES,
        .mAward = SeedType::Of<Plants::FumeShroom>(),
    },
    // Level 2-3
    {
        .mBackground = BackgroundType::BACKGROUND_2_NIGHT,
        .mNumWaves = 10,
        .mZombies = ZOMBIES<Normal, Conehead, ScreenDoor>,
        .mNewZombies = ZOMBIES<ScreenDoor>,
        .mGraves = LEVEL_11_GRAVES,
        .mAward = SeedType::Of<Plants::GraveBuster>(),
    },
    // Level 2-4
    {
        .mBackground = BackgroundType::BACKGROUND_2_NIGHT,
        .mNumWaves = 20,
        .mZombies = ZOMBIES<Normal, Conehead, PoleVaulter, ScreenDoor>,
        .mGraves = LEVEL_14_GRAVES,
        .mAward = FoundItem{CoinType::Of<Coins::Almanac>(), "[FOUND_SUBURBAN_ALMANAC]", "[SUBURBAN_ALMANAC]", "[SUBURBAN_ALMANAC_DESCRIPTION]", &IMAGE_ALMANAC, 160},
    },
    // Level 2-5
    {
        .mBackground = BackgroundType::BACKGROUND_2_NIGHT,
        .mNumWaves = 10,
        .mZombies = ZOMBIES<Normal, Conehead, PoleVaulter, Buckethead, Newspaper>,
        .mAward = SeedType::Of<Plants::HypnoShroom>(),
    },
    // Level 2-6
    {
        .mBackground = BackgroundType::BACKGROUND_2_NIGHT,
        .mNumWaves = 10,
        .mZombies = ZOMBIES<Normal, Conehead, Football>,
        .mNewZombies = ZOMBIES<Football>,
        .mGraves = LEVEL_14_GRAVES,
        .mAward = SeedType::Of<Plants::ScaredyShroom>(),
    },
    // Level 2-7
    {
        .mBackground = BackgroundType::BACKGROUND_2_NIGHT,
        .mNumWaves = 20,
        .mZombies = ZOMBIES<Normal, Conehead, ScreenDoor, Football>,
        .mGraves = LEVEL_17_GRAVES,
        .mAward = SeedType::Of<Plants::IceShroom>(),
    },
    // Level 2-8
    {
        .mBackground = BackgroundType::BACKGROUND_2_NIGHT,
        .mNumWaves = 10,
        .mZombies = ZOMBIES<Normal, Conehead, Dancer>,
        .mNewZombies = ZOMBIES<Dancer, BackupDancer>,
        .mGraves = LEVEL_14_GRAVES,
        .mAward = SeedType::Of<Plants::DoomShroom>(),
    },
    // Level 2-9
    {
        .mBackground = BackgroundType::BACKGROUND_2_NIGHT,
        .mNumWaves = 30,
        .mZombies = ZOMBIES<Normal, Conehead, ScreenDoor, Football, Dancer>,
        .mGraves = LEVEL_17_GRAVES,
        .mAward = ZombieNote{"DelayLoad_Background2", "DelayLoad_ZombieNote2", &IMAGE_BACKGROUND2, &IMAGE_ZOMBIE_NOTE2, 133, 127},
    },
    // Level 2-10
    {
        .mBackground = BackgroundType::BACKGROUND_2_NIGHT,
        .mNumWaves = 20,
        .mZombies = ZOMBIES<Normal, Conehead, ScreenDoor, Football, Dancer>,
        .mGraves = LEVEL_20_GRAVES,
        .mAward = SeedType::Of<Plants::LilyPad>(),
    },
    // Level 3-1
    {
        .mBackground = BackgroundType::BACKGROUND_3_POOL,
        .mNumWaves = 10,
        .mZombies = ZOMBIES<Normal, Conehead>,
        .mNewZombies = ZOMBIES<DuckyTube>,
        .mAmbush = {.mCount = 2, .mPoints = 3},
        .mAward = SeedType::Of<Plants::Squash>(),
    },
    // Level 3-2
    {
        .mBackground = BackgroundType::BACKGROUND_3_POOL,
        .mNumWaves = 20,
        .mZombies = ZOMBIES<Normal, Conehead, Buckethead, Newspaper, Football>,
        .mAmbush = {.mCount = 2, .mPoints = 3},
        .mAward = SeedType::Of<Plants::Threepeater>(),
    },
    // Level 3-3
    {
        .mBackground = BackgroundType::BACKGROUND_3_POOL,
        .mNumWaves = 20,
        .mZombies = ZOMBIES<Normal, Conehead, Snorkel>,
        .mNewZombies = ZOMBIES<Snorkel>,
        .mAmbush = {.mCount = 3, .mPoints = 5},
        .mAward = SeedType::Of<Plants::TangleKelp>(),
    },
    // Level 3-4
    {
        .mBackground = BackgroundType::BACKGROUND_3_POOL,
        .mNumWaves = 30,
        .mZombies = ZOMBIES<Normal, Conehead, PoleVaulter, Buckethead, Newspaper, Dancer, Snorkel>,
        .mAmbush = {.mCount = 3, .mPoints = 5},
        .mAward = FoundItem{CoinType::Of<Coins::CarKeys>(), "[FOUND_KEYS]", "[KEYS]", "[KEYS_DESCRIPTION]", &IMAGE_CARKEYS, 160, &SOUND_TAP2},
    },
    // Level 3-5
    {
        .mBackground = BackgroundType::BACKGROUND_3_POOL,
        .mNumWaves = 20,
        .mZombies = ZOMBIES<Normal, Conehead, Football, Snorkel>,
        .mAmbush = {.mCount = 3, .mPoints = 5},
        .mAward = SeedType::Of<Plants::Jalapeno>(),
    },
    // Level 3-6
    {
        .mBackground = BackgroundType::BACKGROUND_3_POOL,
        .mNumWaves = 20,
        .mZombies = ZOMBIES<Normal, Conehead, Zamboni, Bobsled>,
        .mNewZombies = ZOMBIES<Zamboni, Bobsled>,
        .mAward = SeedType::Of<Plants::Spikeweed>(),
    },
    // Level 3-7
    {
        .mBackground = BackgroundType::BACKGROUND_3_POOL,
        .mNumWaves = 30,
        .mZombies = ZOMBIES<Normal, Conehead, Buckethead, ScreenDoor, Snorkel, Zamboni, Bobsled>,
        .mAward = SeedType::Of<Plants::Torchwood>(),
    },
    // Level 3-8
    {
        .mBackground = BackgroundType::BACKGROUND_3_POOL,
        .mNumWaves = 20,
        .mZombies = ZOMBIES<Normal, Conehead, DolphinRider>,
        .mNewZombies = ZOMBIES<DolphinRider>,
        .mAward = SeedType::Of<Plants::TallNut>(),
    },
    // Level 3-9
    {
        .mBackground = BackgroundType::BACKGROUND_3_POOL,
        .mNumWaves = 30,
        .mZombies = ZOMBIES<Normal, Conehead, PoleVaulter, Buckethead, Snorkel, Zamboni, Bobsled, DolphinRider>,
        .mAward = ZombieNote{"DelayLoad_Background1", "DelayLoad_ZombieNote3", &IMAGE_BACKGROUND1, &IMAGE_ZOMBIE_NOTE3, 120, 117},
    },
    // Level 3-10
    {
        .mBackground = BackgroundType::BACKGROUND_3_POOL,
        .mNumWaves = 30,
        .mZombies = ZOMBIES<Normal, Conehead, Buckethead, Snorkel, Zamboni, Bobsled, DolphinRider>,
        .mAward = SeedType::Of<Plants::SeaShroom>(),
    },
    // Level 4-1
    {
        .mBackground = BackgroundType::BACKGROUND_4_FOG,
        .mNumWaves = 10,
        .mZombies = ZOMBIES<Normal, Conehead, JackInTheBox>,
        .mNewZombies = ZOMBIES<JackInTheBox>,
        .mAmbush = {.mCount = 2, .mPoints = 3},
        .mLeftFogColumn = 6,
        .mAward = SeedType::Of<Plants::Plantern>(),
    },
    // Level 4-2
    {
        .mBackground = BackgroundType::BACKGROUND_4_FOG,
        .mNumWaves = 20,
        .mZombies = ZOMBIES<Normal, Conehead, PoleVaulter, Football, JackInTheBox>,
        .mAmbush = {.mCount = 2, .mPoints = 3},
        .mAward = SeedType::Of<Plants::Cactus>(),
    },
    // Level 4-3
    {
        .mBackground = BackgroundType::BACKGROUND_4_FOG,
        .mNumWaves = 10,
        .mZombies = ZOMBIES<Normal, Conehead, Balloon>,
        .mNewZombies = ZOMBIES<Balloon>,
        .mAmbush = {.mCount = 3, .mPoints = 5},
        .mAward = SeedType::Of<Plants::Blover>(),
    },
    // Level 4-4
    {
        .mBackground = BackgroundType::BACKGROUND_4_FOG,
        .mNumWaves = 20,
        .mZombies = ZOMBIES<Normal, Conehead, Buckethead, DolphinRider, Balloon>,
        .mAmbush = {.mCount = 3, .mPoints = 5},
        .mAward = FoundItem{CoinType::Of<Coins::Taco>(), "[FOUND_TACO]", "[TACO]", "[TACO_DESCRIPTION]", &IMAGE_TACO, 160, &SOUND_TAP2},
    },
    // Level 4-5
    {
        .mBackground = BackgroundType::BACKGROUND_2_NIGHT,
        .mNumWaves = 20,
        .mZombies = ZOMBIES<Normal, Conehead>,
        .mAmbush = {.mCount = 3, .mPoints = 5},
        .mAward = SeedType::Of<Plants::SplitPea>(),
    },
    // Level 4-6
    {
        .mBackground = BackgroundType::BACKGROUND_4_FOG,
        .mNumWaves = 10,
        .mZombies = ZOMBIES<Normal, Conehead, Digger>,
        .mNewZombies = ZOMBIES<Digger>,
        .mAward = SeedType::Of<Plants::Starfruit>(),
    },
    // Level 4-7
    {
        .mBackground = BackgroundType::BACKGROUND_4_FOG,
        .mNumWaves = 20,
        .mZombies = ZOMBIES<Normal, Conehead, Buckethead, JackInTheBox, Snorkel, Digger>,
        .mLeftFogColumn = 4,
        .mAward = SeedType::Of<Plants::Pumpkin>(),
    },
    // Level 4-8
    {
        .mBackground = BackgroundType::BACKGROUND_4_FOG,
        .mNumWaves = 10,
        .mZombies = ZOMBIES<Normal, Conehead, Pogo>,
        .mNewZombies = ZOMBIES<Pogo>,
        .mLeftFogColumn = 4,
        .mAward = SeedType::Of<Plants::MagnetShroom>(),
    },
    // Level 4-9
    {
        .mBackground = BackgroundType::BACKGROUND_4_FOG,
        .mNumWaves = 30,
        .mZombies = ZOMBIES<Normal, Conehead, Buckethead, JackInTheBox, Balloon, Digger, Pogo>,
        .mLeftFogColumn = 4,
        .mAward = ZombieNote{"DelayLoad_Background2", "DelayLoad_ZombieNote4", &IMAGE_BACKGROUND2, &IMAGE_ZOMBIE_NOTE4, 102, 117},
    },
    // Level 4-10
    {
        .mBackground = BackgroundType::BACKGROUND_4_FOG,
        .mNumWaves = 20,
        .mZombies = ZOMBIES<Normal, Conehead, Buckethead, JackInTheBox, Balloon, Digger, Pogo>,
        .mNewZombies = ZOMBIES<Yeti>,
        .mLeftFogColumn = 4,
        .mAward = SeedType::Of<Plants::CabbagePult>(),
    },
    // Level 5-1
    {
        .mBackground = BackgroundType::BACKGROUND_5_ROOF,
        .mNumWaves = 10,
        .mZombies = ZOMBIES<Normal, Conehead, Bungee>,
        .mNewZombies = ZOMBIES<Bungee>,
        .mAmbush = {.mCount = 2, .mPoints = 3},
        .mFlowerPotColumns = 5,
        .mAward = SeedType::Of<Plants::FlowerPot>(),
    },
    // Level 5-2
    {
        .mBackground = BackgroundType::BACKGROUND_5_ROOF,
        .mNumWaves = 20,
        .mZombies = ZOMBIES<Normal, Conehead, PoleVaulter, Buckethead, Bungee>,
        .mAmbush = {.mCount = 2, .mPoints = 3},
        .mFlowerPotColumns = 4,
        .mAward = SeedType::Of<Plants::KernelPult>(),
    },
    // Level 5-3
    {
        .mBackground = BackgroundType::BACKGROUND_5_ROOF,
        .mNumWaves = 20,
        .mZombies = ZOMBIES<Normal, Conehead, Ladder>,
        .mNewZombies = ZOMBIES<Ladder>,
        .mAmbush = {.mCount = 3, .mPoints = 5},
        .mFlowerPotColumns = 3,
        .mAward = SeedType::Of<Plants::CoffeeBean>(),
    },
    // Level 5-4
    {
        .mBackground = BackgroundType::BACKGROUND_5_ROOF,
        .mNumWaves = 30,
        .mZombies = ZOMBIES<Normal, Conehead, Buckethead, Football, JackInTheBox, Pogo, Ladder>,
        .mAmbush = {.mCount = 3, .mPoints = 5},
        .mFlowerPotColumns = 3,
        .mAward = FoundItem{CoinType::Of<Coins::WateringCan>(), "[FOUND_WATERING_CAN]", "[WATERING_CAN]", "[WATERING_CAN_DESCRIPTION]", &IMAGE_WATERINGCAN, 160, &SOUND_TAP2},
    },
    // Level 5-5
    {
        .mBackground = BackgroundType::BACKGROUND_5_ROOF,
        .mNumWaves = 20,
        .mZombies = ZOMBIES<Normal, Conehead, Buckethead, Ladder>,
        .mAmbush = {.mCount = 3, .mPoints = 5},
        .mFlowerPotColumns = 3,
        .mAward = SeedType::Of<Plants::Garlic>(),
    },
    // Level 5-6
    {
        .mBackground = BackgroundType::BACKGROUND_5_ROOF,
        .mNumWaves = 20,
        .mZombies = ZOMBIES<Normal, Conehead, Catapult>,
        .mNewZombies = ZOMBIES<Catapult>,
        .mFlowerPotColumns = 3,
        .mAward = SeedType::Of<Plants::UmbrellaLeaf>(),
    },
    // Level 5-7
    {
        .mBackground = BackgroundType::BACKGROUND_5_ROOF,
        .mNumWaves = 30,
        .mZombies = ZOMBIES<Normal, Conehead, Bungee, Ladder, Catapult>,
        .mFlowerPotColumns = 3,
        .mAward = SeedType::Of<Plants::Marigold>(),
    },
    // Level 5-8
    {
        .mBackground = BackgroundType::BACKGROUND_5_ROOF,
        .mNumWaves = 20,
        .mZombies = ZOMBIES<Normal, Conehead, Gargantuar>,
        .mNewZombies = ZOMBIES<Gargantuar, Imp, RedeyeGargantuar>,
        .mFlowerPotColumns = 3,
        .mAward = SeedType::Of<Plants::MelonPult>(),
    },
    // Level 5-9
    {
        .mBackground = BackgroundType::BACKGROUND_5_ROOF,
        .mNumWaves = 30,
        .mZombies = ZOMBIES<Normal, Conehead, Buckethead, JackInTheBox, Bungee, Ladder, Catapult, Gargantuar>,
        .mFlowerPotColumns = 3,
    },
    // Level 5-10
    {
        .mBackground = BackgroundType::BACKGROUND_5_ROOF,
        .mNumWaves = 30,
        .mZombies = ZOMBIES<Normal, Conehead, Buckethead, JackInTheBox, Bungee, Ladder, Catapult, Gargantuar>,
        .mFlowerPotColumns = 3,
    },
    // Level 6-1
    {
        .mBackground = BackgroundType::BACKGROUND_6_BOSS,
        .mNumWaves = 10,
        .mZombies = ZOMBIES<Normal>,
        .mAmbush = {.mCount = 2, .mPoints = 3},
        .mFlowerPotColumns = 3,
    },
    // Level 6-2
    {
        .mBackground = BackgroundType::BACKGROUND_6_BOSS,
        .mNumWaves = 20,
        .mZombies = ZOMBIES<Normal>,
        .mAmbush = {.mCount = 2, .mPoints = 3},
        .mFlowerPotColumns = 3,
    },
    // Level 6-3
    {
        .mBackground = BackgroundType::BACKGROUND_6_BOSS,
        .mNumWaves = 20,
        .mZombies = ZOMBIES<Normal>,
        .mAmbush = {.mCount = 3, .mPoints = 5},
        .mFlowerPotColumns = 3,
    },
    // Level 6-4
    {
        .mBackground = BackgroundType::BACKGROUND_6_BOSS,
        .mNumWaves = 30,
        .mZombies = ZOMBIES<Normal>,
        .mAmbush = {.mCount = 3, .mPoints = 5},
        .mFlowerPotColumns = 3,
    },
    // Level 6-5
    {
        .mBackground = BackgroundType::BACKGROUND_6_BOSS,
        .mNumWaves = 20,
        .mZombies = ZOMBIES<Normal, Conehead, Buckethead, Newspaper, ScreenDoor, Football, JackInTheBox, Ladder>,
        .mAmbush = {.mCount = 3, .mPoints = 5},
        .mFlowerPotColumns = 3,
    },
    // Level 6-6
    {
        .mBackground = BackgroundType::BACKGROUND_6_BOSS,
        .mNumWaves = 20,
        .mZombies = ZOMBIES<Normal>,
        .mFlowerPotColumns = 3,
    },
    // Level 6-7
    {
        .mBackground = BackgroundType::BACKGROUND_6_BOSS,
        .mNumWaves = 30,
        .mZombies = ZOMBIES<Normal>,
        .mFlowerPotColumns = 3,
    },
    // Level 6-8
    {
        .mBackground = BackgroundType::BACKGROUND_6_BOSS,
        .mNumWaves = 20,
        .mZombies = ZOMBIES<Normal>,
        .mFlowerPotColumns = 3,
    },
    // Level 6-9
    {
        .mBackground = BackgroundType::BACKGROUND_6_BOSS,
        .mNumWaves = 30,
        .mZombies = ZOMBIES<Normal>,
        .mFlowerPotColumns = 3,
        .mAward = ZombieNote{"DelayLoad_Background1", "DelayLoad_ZombieFinalNote", &IMAGE_BACKGROUND1, &IMAGE_ZOMBIE_FINAL_NOTE, 114, 138},
    },
    // Level 6-10
    {
        .mBackground = BackgroundType::BACKGROUND_6_BOSS,
        .mNumWaves = 30,
        .mZombies = ZOMBIES<Normal, Conehead, Buckethead, JackInTheBox, Bungee, Ladder, Catapult, Gargantuar>,
        .mNewZombies = ZOMBIES<Boss>,
        .mFlowerPotColumns = 3,
        .mAward = SilverSunflower{},
    },
});
static_assert(ADVENTURE_LEVELS.size() == NUM_LEVELS);

constexpr AdventureLevel NO_LEVEL{};

std::optional<int> FindLevel(std::predicate<const AdventureLevel &> auto thePredicate) {
  const auto aLevel = std::ranges::find_if(ADVENTURE_LEVELS, thePredicate);
  if (aLevel == ADVENTURE_LEVELS.end()) {
    return std::nullopt;
  }
  return static_cast<int>(std::ranges::distance(ADVENTURE_LEVELS.begin(), aLevel)) + 1;
}
} // namespace

SeedType AdventureLevel::GetAwardSeed() const {
  const SeedType *aSeed = std::get_if<SeedType>(&mAward);
  return aSeed ? *aSeed : SeedType();
}

CoinType AdventureLevel::GetAwardCoin() const {
  if (const auto *aFoundItem = std::get_if<FoundItem>(&mAward)) {
    return aFoundItem->mCoin;
  }
  if (const auto *aSeed = std::get_if<SeedType>(&mAward)) {
    return *aSeed ? CoinType::Of<Coins::FinalSeedPacket>() : CoinType::Of<Coins::AwardMoneyBag>();
  }
  if (std::holds_alternative<ZombieNote>(mAward)) {
    return CoinType::Of<Coins::Note>();
  }
  if (std::holds_alternative<SilverSunflower>(mAward)) {
    return CoinType::Of<Coins::AwardSilverSunflower>();
  }
  return CoinType::Of<Coins::AwardMoneyBag>();
}

bool AdventureLevel::HasAwardScreen() const {
  return !std::holds_alternative<MoneyBag>(mAward);
}

bool AdventureLevel::EndsWithNote() const {
  return std::holds_alternative<ZombieNote>(mAward);
}

bool AdventureLevel::HasZombie(ZombieType theZombieType) const {
  return std::ranges::contains(mZombies, theZombieType);
}

const AdventureLevel &GetAdventureLevel(int theLevel) {
  return theLevel >= 1 && theLevel <= NUM_LEVELS ? ADVENTURE_LEVELS[theLevel - 1] : NO_LEVEL;
}

std::optional<int> GetFirstLevelWithZombie(ZombieType theZombieType) {
  return FindLevel([=](const AdventureLevel &theLevel) { return std::ranges::contains(theLevel.mNewZombies, theZombieType); });
}

bool HasMetZombie(ZombieType theZombieType, int theLevel) {
  return GetFirstLevelWithZombie(theZombieType).transform([=](int theFirstLevel) { return theLevel >= theFirstLevel; }).value_or(false);
}

bool IsSeedAwardedBefore(SeedType theSeedType, int theLevel) {
  if (theSeedType == SeedType::Of<Plants::Peashooter>()) {
    return true;
  }
  return FindLevel([=](const AdventureLevel &theALevel) { return theALevel.GetAwardSeed() == theSeedType; })
      .transform([=](int theAwardLevel) { return theAwardLevel < theLevel; })
      .value_or(false);
}
