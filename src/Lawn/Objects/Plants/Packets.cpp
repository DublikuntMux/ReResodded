#include "Objects/Plants/Packets.hpp"

#include "Objects/PlantDefinition.hpp"

namespace Packets {
constinit const PlantDefinition BeghouledShuffle::DEFINITION = {
    .mPacketBackground = 4,
    .mHasPictureInBackground = true,
    .mBeghouledCost = 100,
    .mBeghouledLabel = "[BEGHOULED_SHUFFLE_TOOLTIP]",
};

constinit const PlantDefinition BeghouledCrater::DEFINITION = {
    .mPacketBackground = 3,
    .mHasPictureInBackground = true,
    .mBeghouledCost = 200,
    .mBeghouledLabel = "[BEGHOULED_CRATER_TOOLTIP]",
};

constinit const PlantDefinition SlotMachineSun::DEFINITION = {
    .mPacketBackground = 5,
    .mHasPictureInBackground = true,
    .mPacketLabel = "[SLOT_MACHINE_SUN_TOOLTIP]",
};

constinit const PlantDefinition SlotMachineDiamond::DEFINITION = {
    .mPacketBackground = 6,
    .mHasPictureInBackground = true,
    .mPacketLabel = "[SLOT_MACHINE_DIAMOND_TOOLTIP]",
};

constinit const PlantDefinition ZombiquariumSnorkel::DEFINITION = {
    .mSeedCost = 100,
    .mPacketBackground = 7,
    .mHasPictureInBackground = true,
    .mPacketLabel = "[ZOMBIQUARIUM_SNORKEL_TOOLTIP]",
};

constinit const PlantDefinition ZombiquariumTrophy::DEFINITION = {
    .mSeedCost = 1000,
    .mPacketBackground = 8,
    .mHasPictureInBackground = true,
    .mPacketLabel = "[ZOMBIQUARIUM_TROPHY_TOOLTIP]",
};
} // namespace Packets
