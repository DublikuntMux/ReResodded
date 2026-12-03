#pragma once

#include "Common/ObjectType.hpp"

class Zombie;
struct ZombieDefinition;

namespace Zombies {
class Normal;
class Flag;
class Conehead;
class PoleVaulter;
class Buckethead;
class Newspaper;
class ScreenDoor;
class Football;
class Dancer;
class BackupDancer;
class DuckyTube;
class Snorkel;
class Zamboni;
class Bobsled;
class DolphinRider;
class JackInTheBox;
class Balloon;
class Digger;
class Pogo;
class Yeti;
class Bungee;
class Ladder;
class Catapult;
class Gargantuar;
class Imp;
class Boss;
class PeaHead;
class WallnutHead;
class JalapenoHead;
class GatlingHead;
class SquashHead;
class TallnutHead;
class RedeyeGargantuar;
} // namespace Zombies

template <>
struct ObjectClasses<Zombie> {
  using Definition = ZombieDefinition;
  // In the order of the almanac
  using List =
      ClassList<Zombies::Normal, Zombies::Flag, Zombies::Conehead, Zombies::PoleVaulter, Zombies::Buckethead, Zombies::Newspaper,
                Zombies::ScreenDoor, Zombies::Football, Zombies::Dancer, Zombies::BackupDancer, Zombies::DuckyTube, Zombies::Snorkel,
                Zombies::Zamboni, Zombies::Bobsled, Zombies::DolphinRider, Zombies::JackInTheBox, Zombies::Balloon, Zombies::Digger,
                Zombies::Pogo, Zombies::Yeti, Zombies::Bungee, Zombies::Ladder, Zombies::Catapult, Zombies::Gargantuar, Zombies::Imp,
                Zombies::Boss, Zombies::PeaHead, Zombies::WallnutHead, Zombies::JalapenoHead, Zombies::GatlingHead, Zombies::SquashHead,
                Zombies::TallnutHead, Zombies::RedeyeGargantuar>;
};

using ZombieType = ObjectType<Zombie>;
