#include "Gameplay/GameModes.hpp"

#include <array>
#include <cstddef>
#include <span>

#include "Common/ConstEnums.hpp"
#include "Common/GameConstants.hpp"
#include "Objects/CoinType.hpp"
#include "Objects/PlantType.hpp"
#include "Objects/ZombieType.hpp"
#include "SexyAppFramework/EnumUtils.hpp"
#include "System/Music.hpp"

using namespace Sexy;

namespace {
constexpr ArtLayout ART_WALLNUT = {
    {
        {SeedType(), SeedType(), SeedType(), SeedType(), SeedType::Of<Plants::Wallnut>(), SeedType::Of<Plants::Wallnut>(), SeedType::Of<Plants::Wallnut>(), SeedType(), SeedType()},
        {SeedType(), SeedType(), SeedType(), SeedType::Of<Plants::Wallnut>(), SeedType(), SeedType(), SeedType(), SeedType::Of<Plants::Wallnut>(), SeedType()},
        {SeedType(), SeedType(), SeedType(), SeedType::Of<Plants::Wallnut>(), SeedType(), SeedType(), SeedType(), SeedType::Of<Plants::Wallnut>(), SeedType()},
        {SeedType(), SeedType(), SeedType(), SeedType::Of<Plants::Wallnut>(), SeedType(), SeedType(), SeedType(), SeedType::Of<Plants::Wallnut>(), SeedType()},
        {SeedType(), SeedType(), SeedType(), SeedType(), SeedType::Of<Plants::Wallnut>(), SeedType::Of<Plants::Wallnut>(), SeedType::Of<Plants::Wallnut>(), SeedType(), SeedType()},
        {SeedType(), SeedType(), SeedType(), SeedType(), SeedType(), SeedType(), SeedType(), SeedType(), SeedType()},
    },
};

constexpr ArtLayout ART_SUNFLOWER = {
    {
        {SeedType(), SeedType(), SeedType::Of<Plants::Starfruit>(), SeedType::Of<Plants::Starfruit>(), SeedType::Of<Plants::Starfruit>(), SeedType(), SeedType(), SeedType(), SeedType()},
        {SeedType(), SeedType::Of<Plants::Starfruit>(), SeedType::Of<Plants::Wallnut>(), SeedType::Of<Plants::Wallnut>(), SeedType::Of<Plants::Wallnut>(), SeedType::Of<Plants::Starfruit>(), SeedType(), SeedType(), SeedType()},
        {SeedType(), SeedType(), SeedType::Of<Plants::Starfruit>(), SeedType::Of<Plants::Starfruit>(), SeedType::Of<Plants::Starfruit>(), SeedType(), SeedType(), SeedType(), SeedType()},
        {SeedType(), SeedType(), SeedType(), SeedType::Of<Plants::UmbrellaLeaf>(), SeedType(), SeedType(), SeedType(), SeedType(), SeedType()},
        {SeedType(), SeedType(), SeedType::Of<Plants::UmbrellaLeaf>(), SeedType::Of<Plants::UmbrellaLeaf>(), SeedType::Of<Plants::UmbrellaLeaf>(), SeedType(), SeedType(), SeedType(), SeedType()},
        {SeedType(), SeedType(), SeedType(), SeedType(), SeedType(), SeedType(), SeedType(), SeedType(), SeedType()},
    },
};

constexpr ArtLayout ART_STARFRUIT = {
    {
        {SeedType(), SeedType(), SeedType(), SeedType::Of<Plants::Starfruit>(), SeedType(), SeedType(), SeedType(), SeedType(), SeedType()},
        {SeedType(), SeedType(), SeedType(), SeedType::Of<Plants::Starfruit>(), SeedType::Of<Plants::Starfruit>(), SeedType(), SeedType(), SeedType(), SeedType()},
        {SeedType(), SeedType::Of<Plants::Starfruit>(), SeedType::Of<Plants::Starfruit>(), SeedType::Of<Plants::Starfruit>(), SeedType::Of<Plants::Starfruit>(), SeedType::Of<Plants::Starfruit>(), SeedType::Of<Plants::Starfruit>(), SeedType(), SeedType()},
        {SeedType(), SeedType(), SeedType(), SeedType::Of<Plants::Starfruit>(), SeedType::Of<Plants::Starfruit>(), SeedType::Of<Plants::Starfruit>(), SeedType(), SeedType(), SeedType()},
        {SeedType(), SeedType(), SeedType(), SeedType::Of<Plants::Starfruit>(), SeedType(), SeedType(), SeedType::Of<Plants::Starfruit>(), SeedType(), SeedType()},
        {SeedType(), SeedType(), SeedType(), SeedType(), SeedType(), SeedType(), SeedType(), SeedType(), SeedType()},
    },
};

constexpr auto SURVIVAL_NORMAL_ZOMBIES = std::to_array<ZombieType>({
    ZombieType::Of<Zombies::Normal>(),
    ZombieType::Of<Zombies::Conehead>(),
});

constexpr auto SPEED_ZOMBIES = std::to_array<ZombieType>({
    ZombieType::Of<Zombies::Normal>(),
    ZombieType::Of<Zombies::Conehead>(),
    ZombieType::Of<Zombies::DolphinRider>(),
    ZombieType::Of<Zombies::PoleVaulter>(),
});

constexpr auto POGO_PARTY_ZOMBIES = std::to_array<ZombieType>({
    ZombieType::Of<Zombies::Pogo>(),
});

constexpr auto BUNGEE_BLITZ_ZOMBIES = std::to_array<ZombieType>({
    ZombieType::Of<Zombies::Normal>(),
    ZombieType::Of<Zombies::Conehead>(),
    ZombieType::Of<Zombies::Buckethead>(),
    ZombieType::Of<Zombies::Ladder>(),
});

constexpr auto ZOMBIE_MUTINY_ZOMBIES = std::to_array<ZombieType>({
    ZombieType::Of<Zombies::Normal>(),
    ZombieType::Of<Zombies::Conehead>(),
    ZombieType::Of<Zombies::PoleVaulter>(),
    ZombieType::Of<Zombies::Buckethead>(),
    ZombieType::Of<Zombies::Newspaper>(),
    ZombieType::Of<Zombies::ScreenDoor>(),
    ZombieType::Of<Zombies::Football>(),
    ZombieType::Of<Zombies::JackInTheBox>(),
    ZombieType::Of<Zombies::Ladder>(),
});

constexpr auto SUNNY_DAY_ZOMBIES = std::to_array<ZombieType>({
    ZombieType::Of<Zombies::Normal>(),
    ZombieType::Of<Zombies::Buckethead>(),
    ZombieType::Of<Zombies::Conehead>(),
    ZombieType::Of<Zombies::Football>(),
    ZombieType::Of<Zombies::PoleVaulter>(),
    ZombieType::Of<Zombies::JackInTheBox>(),
});

constexpr auto PORTAL_COMBAT_ZOMBIES = std::to_array<ZombieType>({
    ZombieType::Of<Zombies::Normal>(),
    ZombieType::Of<Zombies::Buckethead>(),
    ZombieType::Of<Zombies::Football>(),
    ZombieType::Of<Zombies::Balloon>(),
});

constexpr auto LITTLE_TROUBLE_ZOMBIES = std::to_array<ZombieType>({
    ZombieType::Of<Zombies::Normal>(),
    ZombieType::Of<Zombies::Conehead>(),
    ZombieType::Of<Zombies::Football>(),
    ZombieType::Of<Zombies::Snorkel>(),
});

constexpr auto BIG_TIME_ZOMBIES = std::to_array<ZombieType>({
    ZombieType::Of<Zombies::Normal>(),
    ZombieType::Of<Zombies::Conehead>(),
    ZombieType::Of<Zombies::Buckethead>(),
    ZombieType::Of<Zombies::ScreenDoor>(),
    ZombieType::Of<Zombies::Football>(),
    ZombieType::Of<Zombies::JackInTheBox>(),
});

constexpr auto RAINING_SEEDS_ZOMBIES = std::to_array<ZombieType>({
    ZombieType::Of<Zombies::Normal>(),
    ZombieType::Of<Zombies::Conehead>(),
    ZombieType::Of<Zombies::Buckethead>(),
    ZombieType::Of<Zombies::ScreenDoor>(),
    ZombieType::Of<Zombies::Football>(),
    ZombieType::Of<Zombies::Newspaper>(),
    ZombieType::Of<Zombies::JackInTheBox>(),
    ZombieType::Of<Zombies::Bungee>(),
});

constexpr auto HIGH_GRAVITY_ZOMBIES = std::to_array<ZombieType>({
    ZombieType::Of<Zombies::Normal>(),
    ZombieType::Of<Zombies::Conehead>(),
    ZombieType::Of<Zombies::Buckethead>(),
    ZombieType::Of<Zombies::ScreenDoor>(),
    ZombieType::Of<Zombies::Balloon>(),
});

constexpr auto BOBSLED_BONANZA_ZOMBIES = std::to_array<ZombieType>({
    ZombieType::Of<Zombies::Bobsled>(),
    ZombieType::Of<Zombies::Zamboni>(),
});

constexpr auto AIR_RAID_ZOMBIES = std::to_array<ZombieType>({
    ZombieType::Of<Zombies::Balloon>(),
});

constexpr auto BEGHOULED_ZOMBIES = std::to_array<ZombieType>({
    ZombieType::Of<Zombies::Normal>(),
    ZombieType::Of<Zombies::Conehead>(),
    ZombieType::Of<Zombies::Buckethead>(),
    ZombieType::Of<Zombies::ScreenDoor>(),
    ZombieType::Of<Zombies::Football>(),
    ZombieType::Of<Zombies::Newspaper>(),
});

constexpr auto LAST_STAND_ZOMBIES = std::to_array<ZombieType>({
    ZombieType::Of<Zombies::Normal>(),
    ZombieType::Of<Zombies::Conehead>(),
    ZombieType::Of<Zombies::Buckethead>(),
    ZombieType::Of<Zombies::ScreenDoor>(),
    ZombieType::Of<Zombies::Football>(),
    ZombieType::Of<Zombies::Newspaper>(),
    ZombieType::Of<Zombies::JackInTheBox>(),
    ZombieType::Of<Zombies::PoleVaulter>(),
    ZombieType::Of<Zombies::DolphinRider>(),
    ZombieType::Of<Zombies::Ladder>(),
});

constexpr auto COLUMN_ZOMBIES = std::to_array<ZombieType>({
    ZombieType::Of<Zombies::Normal>(),
    ZombieType::Of<Zombies::Conehead>(),
    ZombieType::Of<Zombies::Buckethead>(),
    ZombieType::Of<Zombies::Football>(),
});

constexpr auto INVISIGHOUL_ZOMBIES = std::to_array<ZombieType>({
    ZombieType::Of<Zombies::Normal>(),
    ZombieType::Of<Zombies::Conehead>(),
    ZombieType::Of<Zombies::Buckethead>(),
    ZombieType::Of<Zombies::DolphinRider>(),
    ZombieType::Of<Zombies::Zamboni>(),
    ZombieType::Of<Zombies::JackInTheBox>(),
});

constexpr auto WAR_AND_PEAS_ZOMBIES = std::to_array<ZombieType>({
    ZombieType::Of<Zombies::PeaHead>(),
    ZombieType::Of<Zombies::WallnutHead>(),
});

constexpr auto WAR_AND_PEAS_2_ZOMBIES = std::to_array<ZombieType>({
    ZombieType::Of<Zombies::PeaHead>(),
    ZombieType::Of<Zombies::WallnutHead>(),
    ZombieType::Of<Zombies::JalapenoHead>(),
    ZombieType::Of<Zombies::GatlingHead>(),
    ZombieType::Of<Zombies::SquashHead>(),
    ZombieType::Of<Zombies::TallnutHead>(),
});

constexpr auto SHOVEL_ZOMBIES = std::to_array<ZombieType>({
    ZombieType::Of<Zombies::Normal>(),
    ZombieType::Of<Zombies::Conehead>(),
});

constexpr auto WALLNUT_BOWLING_ZOMBIES = std::to_array<ZombieType>({
    ZombieType::Of<Zombies::Normal>(),
    ZombieType::Of<Zombies::Conehead>(),
    ZombieType::Of<Zombies::Buckethead>(),
    ZombieType::Of<Zombies::PoleVaulter>(),
    ZombieType::Of<Zombies::Newspaper>(),
});

constexpr auto WALLNUT_BOWLING_2_ZOMBIES = std::to_array<ZombieType>({
    ZombieType::Of<Zombies::Normal>(),
    ZombieType::Of<Zombies::Conehead>(),
    ZombieType::Of<Zombies::Buckethead>(),
    ZombieType::Of<Zombies::PoleVaulter>(),
    ZombieType::Of<Zombies::Newspaper>(),
    ZombieType::Of<Zombies::Dancer>(),
    ZombieType::Of<Zombies::ScreenDoor>(),
});

constexpr auto STORMY_NIGHT_ZOMBIES = std::to_array<ZombieType>({
    ZombieType::Of<Zombies::Normal>(),
    ZombieType::Of<Zombies::Conehead>(),
    ZombieType::Of<Zombies::DolphinRider>(),
    ZombieType::Of<Zombies::Balloon>(),
});

constexpr auto LEVEL_10_CONVEYOR = std::to_array<ConveyorSeed>({
    {SeedType::Of<Plants::Peashooter>(), 20},
    {SeedType::Of<Plants::CherryBomb>(), 20},
    {SeedType::Of<Plants::Wallnut>(), 15},
    {SeedType::Of<Plants::Repeater>(), 20},
    {SeedType::Of<Plants::SnowPea>(), 10},
    {SeedType::Of<Plants::Chomper>(), 5},
    {SeedType::Of<Plants::PotatoMine>(), 10},
});

constexpr auto LEVEL_20_CONVEYOR = std::to_array<ConveyorSeed>({
    {SeedType::Of<Plants::GraveBuster>(), 20},
    {SeedType::Of<Plants::IceShroom>(), 15},
    {SeedType::Of<Plants::DoomShroom>(), 15},
    {SeedType::Of<Plants::HypnoShroom>(), 10},
    {SeedType::Of<Plants::ScaredyShroom>(), 15},
    {SeedType::Of<Plants::FumeShroom>(), 15},
    {SeedType::Of<Plants::PuffShroom>(), 10},
});

constexpr auto LEVEL_30_CONVEYOR = std::to_array<ConveyorSeed>({
    {SeedType::Of<Plants::LilyPad>(), 25},
    {SeedType::Of<Plants::Squash>(), 5},
    {SeedType::Of<Plants::Threepeater>(), 25},
    {SeedType::Of<Plants::TangleKelp>(), 5},
    {SeedType::Of<Plants::Jalapeno>(), 10},
    {SeedType::Of<Plants::Spikeweed>(), 10},
    {SeedType::Of<Plants::Torchwood>(), 10},
    {SeedType::Of<Plants::TallNut>(), 10},
});

constexpr auto LEVEL_40_CONVEYOR = std::to_array<ConveyorSeed>({
    {SeedType::Of<Plants::LilyPad>(), 25},
    {SeedType::Of<Plants::SeaShroom>(), 10},
    {SeedType::Of<Plants::MagnetShroom>(), 5},
    {SeedType::Of<Plants::Blover>(), 5},
    {SeedType::Of<Plants::Cactus>(), 15},
    {SeedType::Of<Plants::Starfruit>(), 25},
    {SeedType::Of<Plants::SplitPea>(), 5},
    {SeedType::Of<Plants::Pumpkin>(), 10},
});

constexpr auto LEVEL_50_CONVEYOR = std::to_array<ConveyorSeed>({
    {SeedType::Of<Plants::FlowerPot>(), 30},
    {SeedType::Of<Plants::CabbagePult>(), 15},
    {SeedType::Of<Plants::KernelPult>(), 15},
    {SeedType::Of<Plants::MelonPult>(), 15},
    {SeedType::Of<Plants::UmbrellaLeaf>(), 10},
    {SeedType::Of<Plants::Garlic>(), 5},
    {SeedType::Of<Plants::Jalapeno>(), 10},
});

constexpr auto FINAL_BOSS_CONVEYOR = std::to_array<ConveyorSeed>({
    {SeedType::Of<Plants::FlowerPot>(), 55},
    {SeedType::Of<Plants::MelonPult>(), 10},
    {SeedType::Of<Plants::Jalapeno>(), 12},
    {SeedType::Of<Plants::CabbagePult>(), 10},
    {SeedType::Of<Plants::KernelPult>(), 5},
    {SeedType::Of<Plants::IceShroom>(), 8},
});

constexpr auto SHOVEL_CONVEYOR = std::to_array<ConveyorSeed>({
    {SeedType::Of<Plants::Peashooter>(), 100},
});

constexpr auto WALLNUT_BOWLING_2_CONVEYOR = std::to_array<ConveyorSeed>({
    {SeedType::Of<Plants::Wallnut>(), 64},
    {SeedType::Of<Plants::ExplodeONut>(), 18},
    {SeedType::Of<Plants::GiantWallnut>(), 18},
});

constexpr auto WALLNUT_BOWLING_CONVEYOR = std::to_array<ConveyorSeed>({
    {SeedType::Of<Plants::Wallnut>(), 70},
    {SeedType::Of<Plants::ExplodeONut>(), 30},
});

constexpr auto LITTLE_TROUBLE_CONVEYOR = std::to_array<ConveyorSeed>({
    {SeedType::Of<Plants::LilyPad>(), 25},
    {SeedType::Of<Plants::Wallnut>(), 15},
    {SeedType::Of<Plants::Peashooter>(), 25},
    {SeedType::Of<Plants::CherryBomb>(), 35},
});

constexpr auto STORMY_NIGHT_CONVEYOR = std::to_array<ConveyorSeed>({
    {SeedType::Of<Plants::LilyPad>(), 30},
    {SeedType::Of<Plants::Cactus>(), 10},
    {SeedType::Of<Plants::Peashooter>(), 20},
    {SeedType::Of<Plants::PuffShroom>(), 15},
    {SeedType::Of<Plants::CherryBomb>(), 25},
});

constexpr auto BUNGEE_BLITZ_CONVEYOR = std::to_array<ConveyorSeed>({
    {SeedType::Of<Plants::FlowerPot>(), 50},
    {SeedType::Of<Plants::Chomper>(), 25},
    {SeedType::Of<Plants::Pumpkin>(), 15},
    {SeedType::Of<Plants::CherryBomb>(), 10},
});

constexpr auto ZOMBIE_MUTINY_CONVEYOR = std::to_array<ConveyorSeed>({
    {SeedType::Of<Plants::HypnoShroom>(), 35},
    {SeedType::Of<Plants::FlowerPot>(), 28},
    {SeedType::Of<Plants::Garlic>(), 15},
    {SeedType::Of<Plants::Pumpkin>(), 12},
    {SeedType::Of<Plants::MagnetShroom>(), 10},
    {SeedType::Of<Plants::IceShroom>(), 8},
    {SeedType::Of<Plants::DoomShroom>(), 4},
});

constexpr auto ZOMBIE_MUTINY_FIRST_SEEDS = std::to_array<SeedType>({
    SeedType::Of<Plants::HypnoShroom>(),
    SeedType::Of<Plants::HypnoShroom>(),
    SeedType::Of<Plants::Garlic>(),
});

constexpr auto PORTAL_COMBAT_CONVEYOR = std::to_array<ConveyorSeed>({
    {SeedType::Of<Plants::Peashooter>(), 25},
    {SeedType::Of<Plants::Repeater>(), 20},
    {SeedType::Of<Plants::Torchwood>(), 10},
    {SeedType::Of<Plants::Cactus>(), 15},
    {SeedType::Of<Plants::Wallnut>(), 15},
    {SeedType::Of<Plants::CherryBomb>(), 15},
});

constexpr auto COLUMN_CONVEYOR = std::to_array<ConveyorSeed>({
    {SeedType::Of<Plants::FlowerPot>(), 155},
    {SeedType::Of<Plants::MelonPult>(), 5},
    {SeedType::Of<Plants::Chomper>(), 5},
    {SeedType::Of<Plants::Pumpkin>(), 15},
    {SeedType::Of<Plants::Jalapeno>(), 10},
    {SeedType::Of<Plants::Squash>(), 10},
});

constexpr auto INVISIGHOUL_CONVEYOR = std::to_array<ConveyorSeed>({
    {SeedType::Of<Plants::Peashooter>(), 25},
    {SeedType::Of<Plants::Wallnut>(), 15},
    {SeedType::Of<Plants::KernelPult>(), 5},
    {SeedType::Of<Plants::Squash>(), 15},
    {SeedType::Of<Plants::LilyPad>(), 30},
    {SeedType::Of<Plants::IceShroom>(), 10},
});

// @return The seeds that come down the belt on this level, with how likely each is
constexpr auto ICE_SEEDS = std::to_array<SeedType>({
    SeedType::Of<Plants::Peashooter>(),
    SeedType::Of<Plants::CherryBomb>(),
    SeedType::Of<Plants::Wallnut>(),
    SeedType::Of<Plants::Repeater>(),
    SeedType::Of<Plants::SnowPea>(),
    SeedType::Of<Plants::Chomper>(),
});

constexpr auto ZOMBIQUARIUM_SEEDS = std::to_array<SeedType>({
    SeedType::Of<Packets::ZombiquariumSnorkel>(),
    SeedType::Of<Packets::ZombiquariumTrophy>(),
});

constexpr auto I_ZOMBIE_1_SEEDS = std::to_array<SeedType>({
    SeedType::Of<Packets::ZombiePacket<Zombies::Normal>>(),
    SeedType::Of<Packets::ZombiePacket<Zombies::Buckethead>>(),
    SeedType::Of<Packets::ZombiePacket<Zombies::Football>>(),
});

constexpr auto I_ZOMBIE_2_SEEDS = std::to_array<SeedType>({
    SeedType::Of<Packets::ZombiePacket<Zombies::Normal>>(),
    SeedType::Of<Packets::ZombiePacket<Zombies::ScreenDoor>>(),
    SeedType::Of<Packets::ZombiePacket<Zombies::Buckethead>>(),
});

constexpr auto I_ZOMBIE_3_SEEDS = std::to_array<SeedType>({
    SeedType::Of<Packets::ZombiePacket<Zombies::Normal>>(),
    SeedType::Of<Packets::ZombiePacket<Zombies::Buckethead>>(),
    SeedType::Of<Packets::ZombiePacket<Zombies::Digger>>(),
});

constexpr auto I_ZOMBIE_4_SEEDS = std::to_array<SeedType>({
    SeedType::Of<Packets::ZombiePacket<Zombies::Normal>>(),
    SeedType::Of<Packets::ZombiePacket<Zombies::Buckethead>>(),
    SeedType::Of<Packets::ZombiePacket<Zombies::Ladder>>(),
});

constexpr auto I_ZOMBIE_5_SEEDS = std::to_array<SeedType>({
    SeedType::Of<Packets::ZombiePacket<Zombies::Normal>>(),
    SeedType::Of<Packets::ZombiePacket<Zombies::Buckethead>>(),
    SeedType::Of<Packets::ZombiePacket<Zombies::Bungee>>(),
    SeedType::Of<Packets::ZombiePacket<Zombies::Balloon>>(),
});

constexpr auto I_ZOMBIE_6_SEEDS = std::to_array<SeedType>({
    SeedType::Of<Packets::ZombiePacket<Zombies::Normal>>(),
    SeedType::Of<Packets::ZombiePacket<Zombies::PoleVaulter>>(),
    SeedType::Of<Packets::ZombiePacket<Zombies::Buckethead>>(),
    SeedType::Of<Packets::ZombiePacket<Zombies::Gargantuar>>(),
});

constexpr auto I_ZOMBIE_7_SEEDS = std::to_array<SeedType>({
    SeedType::Of<Packets::ZombiePacket<Zombies::Normal>>(),
    SeedType::Of<Packets::ZombiePacket<Zombies::PoleVaulter>>(),
    SeedType::Of<Packets::ZombiePacket<Zombies::Buckethead>>(),
    SeedType::Of<Packets::ZombiePacket<Zombies::Dancer>>(),
});

constexpr auto I_ZOMBIE_8_SEEDS = std::to_array<SeedType>({
    SeedType::Of<Packets::ZombiePacket<Zombies::Imp>>(),
    SeedType::Of<Packets::ZombiePacket<Zombies::Conehead>>(),
    SeedType::Of<Packets::ZombiePacket<Zombies::Buckethead>>(),
    SeedType::Of<Packets::ZombiePacket<Zombies::Bungee>>(),
    SeedType::Of<Packets::ZombiePacket<Zombies::Digger>>(),
    SeedType::Of<Packets::ZombiePacket<Zombies::Ladder>>(),
});

constexpr auto I_ZOMBIE_9_SEEDS = std::to_array<SeedType>({
    SeedType::Of<Packets::ZombiePacket<Zombies::Imp>>(),
    SeedType::Of<Packets::ZombiePacket<Zombies::Conehead>>(),
    SeedType::Of<Packets::ZombiePacket<Zombies::PoleVaulter>>(),
    SeedType::Of<Packets::ZombiePacket<Zombies::Buckethead>>(),
    SeedType::Of<Packets::ZombiePacket<Zombies::Bungee>>(),
    SeedType::Of<Packets::ZombiePacket<Zombies::Digger>>(),
    SeedType::Of<Packets::ZombiePacket<Zombies::Ladder>>(),
    SeedType::Of<Packets::ZombiePacket<Zombies::Football>>(),
});

constexpr auto I_ZOMBIE_ENDLESS_SEEDS = std::to_array<SeedType>({
    SeedType::Of<Packets::ZombiePacket<Zombies::Imp>>(),
    SeedType::Of<Packets::ZombiePacket<Zombies::Conehead>>(),
    SeedType::Of<Packets::ZombiePacket<Zombies::PoleVaulter>>(),
    SeedType::Of<Packets::ZombiePacket<Zombies::Buckethead>>(),
    SeedType::Of<Packets::ZombiePacket<Zombies::Bungee>>(),
    SeedType::Of<Packets::ZombiePacket<Zombies::Digger>>(),
    SeedType::Of<Packets::ZombiePacket<Zombies::Ladder>>(),
    SeedType::Of<Packets::ZombiePacket<Zombies::Football>>(),
    SeedType::Of<Packets::ZombiePacket<Zombies::Dancer>>(),
});

constexpr auto SLOT_MACHINE_SEEDS = std::to_array<SeedType>({
    SeedType::Of<Plants::Sunflower>(),
    SeedType::Of<Plants::Peashooter>(),
    SeedType::Of<Plants::SnowPea>(),
});

constexpr auto SCARY_POTTER_SEEDS = std::to_array<SeedType>({
    SeedType::Of<Plants::CherryBomb>(),
});

constexpr auto WHACK_A_ZOMBIE_SEEDS = std::to_array<SeedType>({
    SeedType::Of<Plants::PotatoMine>(),
    SeedType::Of<Plants::GraveBuster>(),
    SeedType::Of<Plants::IceShroom>(),
});

constexpr auto LEVEL_15_SEEDS = std::to_array<SeedType>({
    SeedType::Of<Plants::PotatoMine>(),
    SeedType::Of<Plants::GraveBuster>(),
    SeedType::Of<Plants::CherryBomb>(),
});

constexpr auto FINAL_BOSS_FIRST_SEEDS = std::to_array<SeedType>({
    SeedType::Of<Plants::CabbagePult>(),
    SeedType::Of<Plants::Jalapeno>(),
    SeedType::Of<Plants::CabbagePult>(),
    SeedType::Of<Plants::IceShroom>(),
});

constexpr auto COLUMN_FIRST_SEEDS = std::to_array<SeedType>({
    SeedType::Of<Plants::PotatoMine>(),
    SeedType::Of<Plants::TallNut>(),
    SeedType::Of<Plants::MelonPult>(),
    SeedType::Of<Plants::MagnetShroom>(),
    SeedType::Of<Plants::CoffeeBean>(),
    SeedType::Of<Plants::MelonPult>(),
});

constexpr auto INVISIGHOUL_FIRST_SEEDS = std::to_array<SeedType>({
    SeedType::Of<Plants::Peashooter>(),
    SeedType::Of<Plants::IceShroom>(),
});

constexpr auto PORTAL_COMBAT_REANIMS = std::to_array<ReanimationType>({
    ReanimationType::REANIM_PORTAL_CIRCLE,
    ReanimationType::REANIM_PORTAL_SQUARE,
});

constexpr auto HAMMER_REANIMS = std::to_array<ReanimationType>({
    ReanimationType::REANIM_HAMMER,
});

constexpr auto RAIN_REANIMS = std::to_array<ReanimationType>({
    ReanimationType::REANIM_RAIN_CIRCLE,
    ReanimationType::REANIM_RAIN_SPLASH,
});

constexpr auto ZEN_GARDEN_REANIMS = std::to_array<ReanimationType>({
    ReanimationType::REANIM_ZENGARDEN_WATERINGCAN,
    ReanimationType::REANIM_ZENGARDEN_FERTILIZER,
    ReanimationType::REANIM_ZENGARDEN_BUGSPRAY,
    ReanimationType::REANIM_ZENGARDEN_PHONOGRAPH,
    ReanimationType::REANIM_STINKY,
});

constexpr auto TREE_OF_WISDOM_REANIMS = std::to_array<ReanimationType>({
    ReanimationType::REANIM_ZENGARDEN_FERTILIZER,
});

constexpr GameModeTraits GARDEN_TRAITS =
    GameModeTraits::GARDEN | GameModeTraits::NOT_SAVED | GameModeTraits::NO_RESTART | GameModeTraits::NO_STREET_INTRO |
    GameModeTraits::NO_START_MUSIC | GameModeTraits::NO_LAWN_MOWERS | GameModeTraits::NO_SHOVEL | GameModeTraits::NO_SEED_BANK |
    GameModeTraits::NO_SUN_FROM_SKY | GameModeTraits::NO_WALK_IN_ZOMBIES;

constexpr GameModeTraits STORY_TRAITS =
    GameModeTraits::SCRIPTED_CUTSCENE | GameModeTraits::NOT_SAVED | GameModeTraits::NO_START_MUSIC | GameModeTraits::NO_SEED_BANK |
    GameModeTraits::NO_SUN_FROM_SKY | GameModeTraits::CONTINUOUS;

constexpr GameModeTraits BEGHOULED_TRAITS =
    GameModeTraits::BEGHOULED | GameModeTraits::NO_LAWN_MOWERS | GameModeTraits::NO_SHOVEL | GameModeTraits::NO_RAKE |
    GameModeTraits::NO_GRAVE_STONES | GameModeTraits::GOAL_METER | GameModeTraits::FIXED_SEEDS | GameModeTraits::READY_SEEDS |
    GameModeTraits::CONTINUOUS;

constexpr GameModeTraits SCARY_POTTER_TRAITS =
    GameModeTraits::SCARY_POTTER | GameModeTraits::NO_STREET_INTRO | GameModeTraits::NO_READY_SET_PLANT | GameModeTraits::NO_GRAVE_STONES |
    GameModeTraits::NO_SEED_BANK | GameModeTraits::READY_SEEDS | GameModeTraits::NO_SUN_FROM_SKY | GameModeTraits::NO_WALK_IN_ZOMBIES;

constexpr GameModeTraits I_ZOMBIE_TRAITS =
    GameModeTraits::I_ZOMBIE | GameModeTraits::PUZZLE | GameModeTraits::NO_STREET_INTRO | GameModeTraits::NO_READY_SET_PLANT |
    GameModeTraits::NO_LAWN_MOWERS | GameModeTraits::NO_SHOVEL | GameModeTraits::NO_GRAVE_STONES | GameModeTraits::GOAL_METER |
    GameModeTraits::FIXED_SEEDS | GameModeTraits::READY_SEEDS | GameModeTraits::NO_SUN_FROM_SKY | GameModeTraits::NO_WALK_IN_ZOMBIES;

constexpr GameModeDefinition WALLNUT_BOWLING = {
    .mTraits =
        GameModeTraits::WALLNUT_BOWLING | GameModeTraits::NO_STREET_INTRO | GameModeTraits::NO_READY_SET_PLANT | GameModeTraits::NO_SHOVEL |
        GameModeTraits::NO_GRAVE_STONES | GameModeTraits::LONG_FLAG_PAUSE,
    .mMinigame = MinigameType::WALLNUT_BOWLING,
    .mBackground = BackgroundType::BACKGROUND_1_DAY,
    .mMusic = MusicTune::MUSIC_TUNE_MINIGAME_LOONBOON,
    .mNumWaves = 20,
    .mZombiePointsMultiplier = 4,
    .mZombieCountDown = 200,
    .mZombieCountDownStart = 200,
    .mZombies = WALLNUT_BOWLING_ZOMBIES,
    .mConveyorSeeds = WALLNUT_BOWLING_CONVEYOR,
    .mConveyorCountDown = 400,
};

constexpr GameModeDefinition WHACK_A_ZOMBIE = {
    .mTraits =
        GameModeTraits::WHACK_A_ZOMBIE | GameModeTraits::NO_STREET_INTRO | GameModeTraits::NO_READY_SET_PLANT | GameModeTraits::NO_SHOVEL |
        GameModeTraits::NO_SEED_BANK | GameModeTraits::READY_SEEDS | GameModeTraits::NO_WALK_IN_ZOMBIES,
    .mMinigame = MinigameType::WHACK_A_ZOMBIE,
    .mBackground = BackgroundType::BACKGROUND_2_NIGHT,
    .mMusic = MusicTune::MUSIC_TUNE_MINIGAME_LOONBOON,
    .mNumWaves = 12,
    .mZombieCountDown = 200,
    .mZombieCountDownStart = 200,
    .mStartingSun = 0,
    .mSeeds = WHACK_A_ZOMBIE_SEEDS,
    .mReanims = HAMMER_REANIMS,
};

constexpr GameModeDefinition LITTLE_TROUBLE = {
    .mTraits = GameModeTraits::LITTLE_TROUBLE | GameModeTraits::FAST_WAVES,
    .mBackground = BackgroundType::BACKGROUND_3_POOL,
    .mMusic = MusicTune::MUSIC_TUNE_MINIGAME_LOONBOON,
    .mNumWaves = 30,
    .mZombiePointsMultiplier = 4,
    .mZombieCountDown = 90,
    .mZombieCountDownStart = 90,
    .mZombies = LITTLE_TROUBLE_ZOMBIES,
    .mConveyorSeeds = LITTLE_TROUBLE_CONVEYOR,
    .mConveyorCountDown = 200,
};

constexpr GameModeDefinition SCARY_POTTER = {
    .mTraits = SCARY_POTTER_TRAITS,
    .mMinigame = MinigameType::SCARY_POTTER,
    .mBackground = BackgroundType::BACKGROUND_2_NIGHT,
    .mMusic = MusicTune::MUSIC_TUNE_PUZZLE_CEREBRAWL,
    .mStartingSun = 0,
    .mSeeds = SCARY_POTTER_SEEDS,
    .mReanims = HAMMER_REANIMS,
};

constexpr GameModeDefinition STORMY_NIGHT = {
    .mTraits = GameModeTraits::STORMY_NIGHT | GameModeTraits::NO_FOG | GameModeTraits::RAIN,
    .mMinigame = MinigameType::WEATHER,
    .mBackground = BackgroundType::BACKGROUND_4_FOG,
    .mMusic = MusicTune::MUSIC_TUNE_NONE,
    .mNumWaves = 30,
    .mZombieCountDown = 200,
    .mZombieCountDownStart = 200,
    .mZombies = STORMY_NIGHT_ZOMBIES,
    .mConveyorSeeds = STORMY_NIGHT_CONVEYOR,
    .mConveyorCountDown = 200,
    .mReanims = RAIN_REANIMS,
};

constexpr GameModeDefinition BUNGEE_BLITZ = {
    .mTraits = GameModeTraits::BUNGEE_BLITZ,
    .mBackground = BackgroundType::BACKGROUND_5_ROOF,
    .mMusic = MusicTune::MUSIC_TUNE_MINIGAME_LOONBOON,
    .mNumWaves = 30,
    .mZombiePointsMultiplier = 2,
    .mZombieCountDown = 200,
    .mZombieCountDownStart = 200,
    .mZombies = BUNGEE_BLITZ_ZOMBIES,
    .mConveyorSeeds = BUNGEE_BLITZ_CONVEYOR,
    .mConveyorCountDown = 200,
};

constexpr GameModeDefinition ZOMBIE_MUTINY = {
    .mTraits = GameModeTraits::ZOMBIE_MUTINY,
    .mBackground = BackgroundType::BACKGROUND_6_BOSS,
    .mMusic = MusicTune::MUSIC_TUNE_MINIGAME_LOONBOON,
    .mNumWaves = 30,
    .mZombiePointsMultiplier = 2,
    .mZombieCountDown = 200,
    .mZombieCountDownStart = 200,
    .mZombies = ZOMBIE_MUTINY_ZOMBIES,
    .mConveyorSeeds = ZOMBIE_MUTINY_CONVEYOR,
    .mFirstConveyorSeeds = ZOMBIE_MUTINY_FIRST_SEEDS,
    .mConveyorCountDown = 180,
    .mConveyorDelayMultiplier = 0.85f,
};

constexpr GameModeDefinition FINAL_BOSS = {
    .mTraits =
        GameModeTraits::FINAL_BOSS | GameModeTraits::NO_START_MUSIC | GameModeTraits::GOAL_METER | GameModeTraits::NO_WALK_IN_ZOMBIES |
        GameModeTraits::CONTINUOUS,
    .mMinigame = MinigameType::FINAL_BOSS,
    .mBackground = BackgroundType::BACKGROUND_6_BOSS,
    .mMusic = MusicTune::MUSIC_TUNE_FINAL_BOSS_BRAINIAC_MANIAC,
    .mConveyorSeeds = FINAL_BOSS_CONVEYOR,
    .mFirstConveyorSeeds = FINAL_BOSS_FIRST_SEEDS,
    .mConveyorDelayMultiplier = 0.875f,
};

// @brief A shared definition with some of its fields changed
template <typename Change>
constexpr GameModeDefinition With(GameModeDefinition theDefinition, Change theChange) {
  theChange(theDefinition);
  return theDefinition;
}

constexpr GameModeDefinition MiniBoss(std::span<const ConveyorSeed> theConveyorSeeds) {
  return {
      .mTraits = GameModeTraits::MINI_BOSS,
      .mMusic = MusicTune::MUSIC_TUNE_CONVEYER,
      .mZombiePointsMultiplier = 3,
      .mZombieCountDown = 100,
      .mZombieCountDownStart = 100,
      .mConveyorSeeds = theConveyorSeeds,
      .mConveyorCountDown = 200,
  };
}

constexpr GameModeDefinition IZombie(int thePlantColumns, std::span<const SeedType> theSeeds, GameModeTraits theTraits = GameModeTraits::NONE) {
  return {
      .mTraits = I_ZOMBIE_TRAITS | theTraits,
      .mMinigame = MinigameType::I_ZOMBIE,
      .mBackground = BackgroundType::BACKGROUND_2_NIGHT,
      .mMusic = MusicTune::MUSIC_TUNE_PUZZLE_CEREBRAWL,
      .mStartingSun = 150,
      .mSeeds = theSeeds,
      .mIZombiePlantColumns = thePlantColumns,
  };
}

struct GameModeRow {
  GameMode mGameMode;
  GameModeDefinition mDefinition;
};

// The modes that are not one of a series
constexpr auto GAME_MODE_ROWS = std::to_array<GameModeRow>({
    {
        .mGameMode = GameMode::GAMEMODE_CHALLENGE_WAR_AND_PEAS,
        .mDefinition = {
            .mTraits = GameModeTraits::ZOMBOTANY,
            .mBackground = BackgroundType::BACKGROUND_1_DAY,
            .mNumWaves = 20,
            .mZombies = WAR_AND_PEAS_ZOMBIES,
        },
    },
    {
        .mGameMode = GameMode::GAMEMODE_CHALLENGE_WALLNUT_BOWLING,
        .mDefinition = WALLNUT_BOWLING,
    },
    {
        .mGameMode = GameMode::GAMEMODE_CHALLENGE_SLOT_MACHINE,
        .mDefinition = {
            .mTraits = GameModeTraits::GOAL_METER | GameModeTraits::FIXED_SEEDS | GameModeTraits::CONTINUOUS,
            .mMinigame = MinigameType::SLOT_MACHINE,
            .mBackground = BackgroundType::BACKGROUND_1_DAY,
            .mSeeds = SLOT_MACHINE_SEEDS,
        },
    },
    {
        .mGameMode = GameMode::GAMEMODE_CHALLENGE_RAINING_SEEDS,
        .mDefinition = {
            .mTraits = GameModeTraits::RAIN | GameModeTraits::NO_SEED_BANK | GameModeTraits::NO_SUN_FROM_SKY,
            .mMinigame = MinigameType::WEATHER,
            .mBackground = BackgroundType::BACKGROUND_4_FOG,
            .mZombies = RAINING_SEEDS_ZOMBIES,
            .mReanims = RAIN_REANIMS,
        },
    },
    {
        .mGameMode = GameMode::GAMEMODE_CHALLENGE_BEGHOULED,
        .mDefinition = {
            .mTraits = BEGHOULED_TRAITS,
            .mMinigame = MinigameType::BEGHOULED,
            .mBackground = BackgroundType::BACKGROUND_2_NIGHT,
            .mZombieCountDown = 200,
            .mZombieCountDownStart = 200,
            .mStartingSun = 0,
            .mZombies = BEGHOULED_ZOMBIES,
        },
    },
    {
        .mGameMode = GameMode::GAMEMODE_CHALLENGE_BEGHOULED_TWIST,
        .mDefinition = {
            .mTraits = BEGHOULED_TRAITS,
            .mMinigame = MinigameType::BEGHOULED,
            .mBackground = BackgroundType::BACKGROUND_2_NIGHT,
            .mZombieCountDown = 200,
            .mZombieCountDownStart = 200,
            .mStartingSun = 0,
            .mZombies = BEGHOULED_ZOMBIES,
        },
    },
    {
        .mGameMode = GameMode::GAMEMODE_CHALLENGE_INVISIGHOUL,
        .mDefinition = {
            .mTraits = GameModeTraits::NO_FOG,
            .mBackground = BackgroundType::BACKGROUND_4_FOG,
            .mNumWaves = 20,
            .mZombiePointsMultiplier = 2,
            .mZombieCountDown = 200,
            .mZombieCountDownStart = 200,
            .mZombies = INVISIGHOUL_ZOMBIES,
            .mConveyorSeeds = INVISIGHOUL_CONVEYOR,
            .mFirstConveyorSeeds = INVISIGHOUL_FIRST_SEEDS,
            .mConveyorCountDown = 200,
            .mConveyorDelayMultiplier = 2.0f,
        },
    },
    {
        .mGameMode = GameMode::GAMEMODE_CHALLENGE_SEEING_STARS,
        .mDefinition = {
            .mTraits = GameModeTraits::CONTINUOUS,
            .mMinigame = MinigameType::ART_CHALLENGE,
            .mBackground = BackgroundType::BACKGROUND_1_DAY,
            .mArtLayout = &ART_STARFRUIT,
            .mGoalAdvice = "[ADVICE_FILL_IN_STARFRUIT]",
        },
    },
    {
        .mGameMode = GameMode::GAMEMODE_CHALLENGE_ZOMBIQUARIUM,
        .mDefinition = {
            .mTraits = GameModeTraits::NO_STREET_INTRO | GameModeTraits::NO_READY_SET_PLANT | GameModeTraits::NO_LAWN_MOWERS | GameModeTraits::NO_SHOVEL | GameModeTraits::FIXED_SEEDS | GameModeTraits::READY_SEEDS | GameModeTraits::NO_SUN_FROM_SKY | GameModeTraits::NO_WALK_IN_ZOMBIES,
            .mMinigame = MinigameType::ZOMBIQUARIUM,
            .mBackground = BackgroundType::BACKGROUND_ZOMBIQUARIUM,
            .mSeeds = ZOMBIQUARIUM_SEEDS,
        },
    },
    {
        .mGameMode = GameMode::GAMEMODE_CHALLENGE_LITTLE_TROUBLE,
        .mDefinition = LITTLE_TROUBLE,
    },
    {
        .mGameMode = GameMode::GAMEMODE_CHALLENGE_PORTAL_COMBAT,
        .mDefinition = {
            .mTraits = GameModeTraits::NO_GRAVE_STONES,
            .mMinigame = MinigameType::PORTAL_COMBAT,
            .mBackground = BackgroundType::BACKGROUND_2_NIGHT,
            .mNumWaves = 20,
            .mZombiePointsMultiplier = 2,
            .mZombieCountDown = 200,
            .mZombieCountDownStart = 200,
            .mZombies = PORTAL_COMBAT_ZOMBIES,
            .mConveyorSeeds = PORTAL_COMBAT_CONVEYOR,
            .mConveyorCountDown = 200,
            .mConveyorDelayMultiplier = 1.5f,
            .mReanims = PORTAL_COMBAT_REANIMS,
        },
    },
    {
        .mGameMode = GameMode::GAMEMODE_CHALLENGE_COLUMN,
        .mDefinition = {
            .mTraits = GameModeTraits::PLANT_WHOLE_COLUMNS | GameModeTraits::FAST_WAVES,
            .mBackground = BackgroundType::BACKGROUND_5_ROOF,
            .mMusic = MusicTune::MUSIC_TUNE_CONVEYER,
            .mNumWaves = 30,
            .mZombiePointsMultiplier = 6,
            .mFirstWave = 9,
            .mZombieCountDown = 2400,
            .mZombies = COLUMN_ZOMBIES,
            .mConveyorSeeds = COLUMN_CONVEYOR,
            .mFirstConveyorSeeds = COLUMN_FIRST_SEEDS,
            .mConveyorDelayMultiplier = 3.0f,
        },
    },
    {
        .mGameMode = GameMode::GAMEMODE_CHALLENGE_BOBSLED_BONANZA,
        .mDefinition = {
            .mTraits = GameModeTraits::NO_RAKE | GameModeTraits::ALL_ZOMBIES_FROM_START,
            .mBackground = BackgroundType::BACKGROUND_3_POOL,
            .mZombieCountDown = 4500,
            .mZombies = BOBSLED_BONANZA_ZOMBIES,
        },
    },
    {
        .mGameMode = GameMode::GAMEMODE_CHALLENGE_SPEED,
        .mDefinition = {
            .mBackground = BackgroundType::BACKGROUND_3_POOL,
            .mMusic = MusicTune::MUSIC_TUNE_MINIGAME_LOONBOON,
            .mZombies = SPEED_ZOMBIES,
        },
    },
    {
        .mGameMode = GameMode::GAMEMODE_CHALLENGE_WHACK_A_ZOMBIE,
        .mDefinition = WHACK_A_ZOMBIE,
    },
    {
        .mGameMode = GameMode::GAMEMODE_CHALLENGE_LAST_STAND,
        .mDefinition = {
            .mTraits = GameModeTraits::NO_READY_SET_PLANT | GameModeTraits::NO_LAWN_MOWERS | GameModeTraits::NO_GRAVE_STONES | GameModeTraits::READY_SEEDS | GameModeTraits::NO_SUN_FROM_SKY | GameModeTraits::NO_SUN_PLANTS | GameModeTraits::FAST_WAVES | GameModeTraits::LONG_FLAG_PAUSE,
            .mMinigame = MinigameType::LAST_STAND,
            .mBackground = BackgroundType::BACKGROUND_3_POOL,
            .mNumWaves = 10,
            .mStartingSun = 5000,
            .mZombies = LAST_STAND_ZOMBIES,
        },
    },
    {
        .mGameMode = GameMode::GAMEMODE_CHALLENGE_WAR_AND_PEAS_2,
        .mDefinition = {
            .mTraits = GameModeTraits::ZOMBOTANY,
            .mBackground = BackgroundType::BACKGROUND_3_POOL,
            .mNumWaves = 30,
            .mZombies = WAR_AND_PEAS_2_ZOMBIES,
        },
    },
    {
        .mGameMode = GameMode::GAMEMODE_CHALLENGE_WALLNUT_BOWLING_2,
        .mDefinition = With(WALLNUT_BOWLING, [](GameModeDefinition &theDefinition) {
          theDefinition.mNumWaves = 30;
          theDefinition.mZombies = WALLNUT_BOWLING_2_ZOMBIES;
          theDefinition.mConveyorSeeds = WALLNUT_BOWLING_2_CONVEYOR;
        }),
    },
    {
        .mGameMode = GameMode::GAMEMODE_CHALLENGE_POGO_PARTY,
        .mDefinition = {
            .mTraits = GameModeTraits::NO_GRAVE_STONES | GameModeTraits::ALL_ZOMBIES_FROM_START,
            .mBackground = BackgroundType::BACKGROUND_5_ROOF,
            .mNumWaves = 30,
            .mZombieCountDown = 5500,
            .mZombies = POGO_PARTY_ZOMBIES,
        },
    },
    {
        .mGameMode = GameMode::GAMEMODE_CHALLENGE_FINAL_BOSS,
        .mDefinition = FINAL_BOSS,
    },
    {
        .mGameMode = GameMode::GAMEMODE_CHALLENGE_ART_CHALLENGE_WALLNUT,
        .mDefinition = {
            .mTraits = GameModeTraits::CONTINUOUS,
            .mMinigame = MinigameType::ART_CHALLENGE,
            .mBackground = BackgroundType::BACKGROUND_1_DAY,
            .mArtLayout = &ART_WALLNUT,
            .mGoalAdvice = "[ADVICE_FILL_IN_WALLNUTS]",
        },
    },
    {
        .mGameMode = GameMode::GAMEMODE_CHALLENGE_SUNNY_DAY,
        .mDefinition = {
            .mBackground = BackgroundType::BACKGROUND_1_DAY,
            .mSunFromSky = CoinType::Of<Coins::LargeSun>(),
            .mZombies = SUNNY_DAY_ZOMBIES,
        },
    },
    {
        .mGameMode = GameMode::GAMEMODE_CHALLENGE_RESODDED,
        .mDefinition = {
            .mTraits = GameModeTraits::UNSODDED,
            .mBackground = BackgroundType::BACKGROUND_1_DAY,
        },
    },
    {
        .mGameMode = GameMode::GAMEMODE_CHALLENGE_BIG_TIME,
        .mDefinition = {
            .mBackground = BackgroundType::BACKGROUND_1_DAY,
            .mZombies = BIG_TIME_ZOMBIES,
        },
    },
    {
        .mGameMode = GameMode::GAMEMODE_CHALLENGE_ART_CHALLENGE_SUNFLOWER,
        .mDefinition = {
            .mTraits = GameModeTraits::CONTINUOUS,
            .mMinigame = MinigameType::ART_CHALLENGE,
            .mBackground = BackgroundType::BACKGROUND_1_DAY,
            .mArtLayout = &ART_SUNFLOWER,
            .mGoalAdvice = "[ADVICE_FILL_IN_SPACES]",
        },
    },
    {
        .mGameMode = GameMode::GAMEMODE_CHALLENGE_AIR_RAID,
        .mDefinition = {
            .mTraits = GameModeTraits::ALL_ZOMBIES_FROM_START,
            .mBackground = BackgroundType::BACKGROUND_4_FOG,
            .mNumWaves = 20,
            .mZombieCountDown = 4500,
            .mZombies = AIR_RAID_ZOMBIES,
        },
    },
    {
        .mGameMode = GameMode::GAMEMODE_CHALLENGE_ICE,
        .mDefinition = {
            .mTraits = GameModeTraits::NOT_SAVED | GameModeTraits::NO_RESTART | GameModeTraits::NO_STREET_INTRO | GameModeTraits::NO_START_MUSIC | GameModeTraits::FIXED_SEEDS | GameModeTraits::NO_SUN_FROM_SKY | GameModeTraits::NO_WALK_IN_ZOMBIES,
            .mBackground = BackgroundType::BACKGROUND_1_DAY,
            .mSeeds = ICE_SEEDS,
        },
    },
    {
        .mGameMode = GameMode::GAMEMODE_CHALLENGE_ZEN_GARDEN,
        .mDefinition = {
            .mTraits = GARDEN_TRAITS,
            .mMinigame = MinigameType::ZEN_GARDEN,
            .mBackground = BackgroundType::BACKGROUND_GREENHOUSE,
            .mMusic = MusicTune::MUSIC_TUNE_ZEN_GARDEN,
            .mNumWaves = 0,
            .mReanims = ZEN_GARDEN_REANIMS,
        },
    },
    {
        .mGameMode = GameMode::GAMEMODE_CHALLENGE_HIGH_GRAVITY,
        .mDefinition = {
            .mBackground = BackgroundType::BACKGROUND_5_ROOF,
            .mNumWaves = 20,
            .mZombies = HIGH_GRAVITY_ZOMBIES,
        },
    },
    {
        .mGameMode = GameMode::GAMEMODE_CHALLENGE_GRAVE_DANGER,
        .mDefinition = {
            .mBackground = BackgroundType::BACKGROUND_2_NIGHT,
            .mNumWaves = 20,
        },
    },
    {
        .mGameMode = GameMode::GAMEMODE_CHALLENGE_SHOVEL,
        .mDefinition = {
            .mTraits = GameModeTraits::NO_STREET_INTRO | GameModeTraits::NO_READY_SET_PLANT,
            .mBackground = BackgroundType::BACKGROUND_1_DAY,
            .mNumWaves = 30,
            .mZombiePointsMultiplier = 2,
            .mZombies = SHOVEL_ZOMBIES,
            .mConveyorSeeds = SHOVEL_CONVEYOR,
            .mConveyorDelayMultiplier = 1.5f,
        },
    },
    {
        .mGameMode = GameMode::GAMEMODE_CHALLENGE_STORMY_NIGHT,
        .mDefinition = STORMY_NIGHT,
    },
    {
        .mGameMode = GameMode::GAMEMODE_CHALLENGE_BUNGEE_BLITZ,
        .mDefinition = BUNGEE_BLITZ,
    },
    {
        .mGameMode = GameMode::GAMEMODE_CHALLENGE_SQUIRREL,
        .mDefinition = {
            .mTraits = GameModeTraits::NO_STREET_INTRO | GameModeTraits::NO_READY_SET_PLANT | GameModeTraits::NO_LAWN_MOWERS | GameModeTraits::GOAL_METER | GameModeTraits::NO_SEED_BANK | GameModeTraits::NO_SUN_FROM_SKY | GameModeTraits::NO_WALK_IN_ZOMBIES,
            .mMinigame = MinigameType::SQUIRREL,
            .mBackground = BackgroundType::BACKGROUND_1_DAY,
            .mNumWaves = 0,
        },
    },
    {
        .mGameMode = GameMode::GAMEMODE_TREE_OF_WISDOM,
        .mDefinition = {
            .mTraits = GARDEN_TRAITS | GameModeTraits::NO_READY_SET_PLANT,
            .mMinigame = MinigameType::TREE_OF_WISDOM,
            .mBackground = BackgroundType::BACKGROUND_TREEOFWISDOM,
            .mMusic = MusicTune::MUSIC_TUNE_ZEN_GARDEN,
            .mIntroMusic = MusicTune::MUSIC_TUNE_ZEN_GARDEN,
            .mNumWaves = 0,
            .mReanims = TREE_OF_WISDOM_REANIMS,
        },
    },
    {
        .mGameMode = GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_1,
        .mDefinition = IZombie(4, I_ZOMBIE_1_SEEDS),
    },
    {
        .mGameMode = GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_2,
        .mDefinition = IZombie(4, I_ZOMBIE_2_SEEDS),
    },
    {
        .mGameMode = GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_3,
        .mDefinition = IZombie(4, I_ZOMBIE_3_SEEDS),
    },
    {
        .mGameMode = GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_4,
        .mDefinition = IZombie(4, I_ZOMBIE_4_SEEDS),
    },
    {
        .mGameMode = GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_5,
        .mDefinition = IZombie(4, I_ZOMBIE_5_SEEDS),
    },
    {
        .mGameMode = GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_6,
        .mDefinition = IZombie(5, I_ZOMBIE_6_SEEDS),
    },
    {
        .mGameMode = GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_7,
        .mDefinition = IZombie(5, I_ZOMBIE_7_SEEDS),
    },
    {
        .mGameMode = GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_8,
        .mDefinition = IZombie(5, I_ZOMBIE_8_SEEDS),
    },
    {
        .mGameMode = GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_9,
        .mDefinition = IZombie(6, I_ZOMBIE_9_SEEDS),
    },
    {
        .mGameMode = GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_ENDLESS,
        .mDefinition = IZombie(5, I_ZOMBIE_ENDLESS_SEEDS, GameModeTraits::ENDLESS),
    },
    {
        .mGameMode = GameMode::GAMEMODE_INTRO,
        .mDefinition = {
            .mTraits = STORY_TRAITS,
            .mBackground = BackgroundType::BACKGROUND_3_POOL,
            .mIntroMusic = MusicTune::MUSIC_TUNE_POOL_WATERYGRAVES,
        },
    },
    {
        .mGameMode = GameMode::GAMEMODE_CHALLENGE_ZOMBIE_MUTINY,
        .mDefinition = ZOMBIE_MUTINY,
    },
});

constexpr EnumArray<GameModeDefinition, GameMode::NUM_GAME_MODES> GAME_MODE_DEFINITIONS = [] {
  EnumArray<GameModeDefinition, GameMode::NUM_GAME_MODES> aTable;
  constexpr auto SURVIVAL_BACKGROUNDS = std::to_array({
      BackgroundType::BACKGROUND_1_DAY,
      BackgroundType::BACKGROUND_2_NIGHT,
      BackgroundType::BACKGROUND_3_POOL,
      BackgroundType::BACKGROUND_4_FOG,
      BackgroundType::BACKGROUND_5_ROOF,
  });
  auto const aSetSurvival = [&](GameMode theFirstMode, GameModeTraits theTraits, int theNumWaves, std::span<const ZombieType> theZombies) {
    for (std::size_t i = 0; i < SURVIVAL_BACKGROUNDS.size(); i++) {
      aTable[static_cast<std::size_t>(theFirstMode) + i] = {
          .mTraits = GameModeTraits::SURVIVAL | theTraits,
          .mBackground = SURVIVAL_BACKGROUNDS[i],
          .mNumWaves = theNumWaves,
          .mZombies = theZombies,
      };
    }
  };
  aSetSurvival(GameMode::GAMEMODE_SURVIVAL_NORMAL_STAGE_1, GameModeTraits::SURVIVAL_NORMAL, 10, SURVIVAL_NORMAL_ZOMBIES);
  aSetSurvival(GameMode::GAMEMODE_SURVIVAL_HARD_STAGE_1, GameModeTraits::SURVIVAL_HARD, 20, DEFAULT_ZOMBIES);
  aSetSurvival(GameMode::GAMEMODE_SURVIVAL_ENDLESS_STAGE_1, GameModeTraits::ENDLESS, 20, DEFAULT_ZOMBIES);

  for (const GameModeRow &aRow : GAME_MODE_ROWS) {
    aTable[aRow.mGameMode] = aRow.mDefinition;
  }

  for (int i = static_cast<int>(GameMode::GAMEMODE_SCARY_POTTER_1); i <= static_cast<int>(GameMode::GAMEMODE_SCARY_POTTER_ENDLESS); i++) {
    aTable[i] = SCARY_POTTER;
    aTable[i].mTraits |= GameModeTraits::PUZZLE;
  }
  aTable[GameMode::GAMEMODE_SCARY_POTTER_ENDLESS].mTraits |= GameModeTraits::ENDLESS;
  aTable[GameMode::GAMEMODE_SCARY_POTTER_ENDLESS].mStagesPerAward = 10;
  aTable[GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_ENDLESS].mStagesPerAward = 3;
  return aTable;
}();

// The levels that differ from the other levels of their area
constexpr auto ADVENTURE_LEVEL_DEFINITIONS = [] {
  std::array<GameModeDefinition, NUM_LEVELS + 1> aTable;
  aTable[5] = WALLNUT_BOWLING;
  aTable[10] = MiniBoss(LEVEL_10_CONVEYOR);
  aTable[15] = With(WHACK_A_ZOMBIE, [](GameModeDefinition &theDefinition) { theDefinition.mSeeds = LEVEL_15_SEEDS; });
  aTable[20] = MiniBoss(LEVEL_20_CONVEYOR);
  aTable[25] = LITTLE_TROUBLE;
  aTable[30] = MiniBoss(LEVEL_30_CONVEYOR);
  aTable[35] = SCARY_POTTER;
  aTable[40] = With(STORMY_NIGHT, [](GameModeDefinition &theDefinition) {
    theDefinition.mZombiePointsMultiplier = 3;
    theDefinition.mConveyorSeeds = LEVEL_40_CONVEYOR;
  });
  aTable[45] = BUNGEE_BLITZ;
  aTable[50] = MiniBoss(LEVEL_50_CONVEYOR);
  aTable[55] = ZOMBIE_MUTINY;
  aTable[60] = FINAL_BOSS;
  return aTable;
}();
} // namespace

const GameModeDefinition &GetGameModeDefinition(GameMode theGameMode) {
  return GAME_MODE_DEFINITIONS[theGameMode];
}

const GameModeDefinition &GetAdventureLevelDefinition(int theLevel) {
  const bool aIsValid = theLevel >= 0 && theLevel < static_cast<int>(ADVENTURE_LEVEL_DEFINITIONS.size());
  return ADVENTURE_LEVEL_DEFINITIONS[aIsValid ? theLevel : 0];
}
