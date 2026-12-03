#pragma once

#include "Common/ObjectType.hpp"
#include "Objects/ZombieType.hpp"

class Plant;
struct PlantDefinition;

namespace Plants {
class Peashooter;
class Sunflower;
class CherryBomb;
class Wallnut;
class PotatoMine;
class SnowPea;
class Chomper;
class Repeater;
class PuffShroom;
class SunShroom;
class FumeShroom;
class GraveBuster;
class HypnoShroom;
class ScaredyShroom;
class IceShroom;
class DoomShroom;
class LilyPad;
class Squash;
class Threepeater;
class TangleKelp;
class Jalapeno;
class Spikeweed;
class Torchwood;
class TallNut;
class SeaShroom;
class Plantern;
class Cactus;
class Blover;
class SplitPea;
class Starfruit;
class Pumpkin;
class MagnetShroom;
class CabbagePult;
class FlowerPot;
class KernelPult;
class CoffeeBean;
class Garlic;
class UmbrellaLeaf;
class Marigold;
class MelonPult;
class GatlingPea;
class TwinSunflower;
class GloomShroom;
class Cattail;
class WinterMelon;
class GoldMagnet;
class Spikerock;
class CobCannon;
class Imitater;
class ExplodeONut;
class GiantWallnut;
class Sprout;
class LeftPeater;
} // namespace Plants

// What seed packets hold that is not a plant
namespace Packets {
class BeghouledShuffle;
class BeghouledCrater;
class SlotMachineSun;
class SlotMachineDiamond;
class ZombiquariumSnorkel;
class ZombiquariumTrophy;
template <typename Zombie>
class ZombiePacket;
} // namespace Packets

template <>
struct ObjectClasses<Plant> {
  using Definition = PlantDefinition;
  // The plants in the order of the almanac and the seed chooser, followed by what is in neither of them
  using List =
      ClassList<Plants::Peashooter, Plants::Sunflower, Plants::CherryBomb, Plants::Wallnut, Plants::PotatoMine, Plants::SnowPea,
                Plants::Chomper, Plants::Repeater, Plants::PuffShroom, Plants::SunShroom, Plants::FumeShroom, Plants::GraveBuster,
                Plants::HypnoShroom, Plants::ScaredyShroom, Plants::IceShroom, Plants::DoomShroom, Plants::LilyPad, Plants::Squash,
                Plants::Threepeater, Plants::TangleKelp, Plants::Jalapeno, Plants::Spikeweed, Plants::Torchwood, Plants::TallNut,
                Plants::SeaShroom, Plants::Plantern, Plants::Cactus, Plants::Blover, Plants::SplitPea, Plants::Starfruit,
                Plants::Pumpkin, Plants::MagnetShroom, Plants::CabbagePult, Plants::FlowerPot, Plants::KernelPult, Plants::CoffeeBean,
                Plants::Garlic, Plants::UmbrellaLeaf, Plants::Marigold, Plants::MelonPult, Plants::GatlingPea, Plants::TwinSunflower,
                Plants::GloomShroom, Plants::Cattail, Plants::WinterMelon, Plants::GoldMagnet, Plants::Spikerock, Plants::CobCannon,
                Plants::Imitater, Plants::ExplodeONut, Plants::GiantWallnut, Plants::Sprout, Plants::LeftPeater,
                Packets::BeghouledShuffle, Packets::BeghouledCrater, Packets::SlotMachineSun, Packets::SlotMachineDiamond,
                Packets::ZombiquariumSnorkel, Packets::ZombiquariumTrophy, Packets::ZombiePacket<Zombies::Normal>,
                Packets::ZombiePacket<Zombies::Conehead>, Packets::ZombiePacket<Zombies::PoleVaulter>,
                Packets::ZombiePacket<Zombies::Buckethead>, Packets::ZombiePacket<Zombies::Ladder>,
                Packets::ZombiePacket<Zombies::Digger>, Packets::ZombiePacket<Zombies::Bungee>, Packets::ZombiePacket<Zombies::Football>,
                Packets::ZombiePacket<Zombies::Balloon>, Packets::ZombiePacket<Zombies::ScreenDoor>, Packets::ZombiePacket<Zombies::Zamboni>,
                Packets::ZombiePacket<Zombies::Pogo>, Packets::ZombiePacket<Zombies::Dancer>, Packets::ZombiePacket<Zombies::Gargantuar>,
                Packets::ZombiePacket<Zombies::Imp>>;
};

// A kind of plant, or something else that is in a seed packet
using SeedType = ObjectType<Plant>;

// The kinds of plants
constexpr auto AllPlants() {
  return SeedType::Range(SeedType::Of<Plants::Peashooter>(), SeedType::Of<Packets::BeghouledShuffle>());
}

// The seeds a player can have in the seed chooser
constexpr auto AllChooserSeeds() {
  return SeedType::Range(SeedType::Of<Plants::Peashooter>(), SeedType::Of<Plants::ExplodeONut>());
}

inline constexpr int NUM_PLANT_TYPES = SeedType::Of<Packets::BeghouledShuffle>().GetIndex();
inline constexpr int NUM_CHOOSER_SEEDS = SeedType::Of<Plants::ExplodeONut>().GetIndex();

constexpr bool IsPlantType(SeedType theSeedType) {
  return theSeedType.GetIndex() >= 0 && theSeedType.GetIndex() < NUM_PLANT_TYPES;
}

constexpr bool IsChooserSeed(SeedType theSeedType) {
  return theSeedType.GetIndex() >= 0 && theSeedType.GetIndex() < NUM_CHOOSER_SEEDS;
}
