#pragma once

#include "Objects/PlantDefinition.hpp"
#include "Objects/ZombieType.hpp"

namespace Packets {
class BeghouledShuffle {
public:
  static const PlantDefinition DEFINITION;
};

class BeghouledCrater {
public:
  static const PlantDefinition DEFINITION;
};

class SlotMachineSun {
public:
  static const PlantDefinition DEFINITION;
};

class SlotMachineDiamond {
public:
  static const PlantDefinition DEFINITION;
};

class ZombiquariumSnorkel {
public:
  static const PlantDefinition DEFINITION;
};

class ZombiquariumTrophy {
public:
  static const PlantDefinition DEFINITION;
};

// Places a zombie
template <typename Zombie>
class ZombiePacket {
public:
  static constexpr PlantDefinition DEFINITION = {.mZombieType = ZombieType::Of<Zombie>()};
};
} // namespace Packets
