#pragma once

#include "Common/ObjectType.hpp"

class Coin;
struct CoinDefinition;

namespace Coins {
class Silver;
class Gold;
class Diamond;
class Sun;
class SmallSun;
class LargeSun;
class FinalSeedPacket;
class Trophy;
class Shovel;
class Almanac;
class CarKeys;
class Vase;
class WateringCan;
class Taco;
class Note;
class UsableSeedPacket;
class PresentPlant;
class AwardMoneyBag;
class AwardPresent;
class AwardBagDiamond;
class AwardSilverSunflower;
class AwardGoldSunflower;
class Chocolate;
class AwardChocolate;
class PresentMinigames;
class PresentPuzzleMode;
class PresentSurvivalMode;
} // namespace Coins

template <>
struct ObjectClasses<Coin> {
  using Definition = CoinDefinition;
  using List = ClassList<Coins::Silver, Coins::Gold, Coins::Diamond, Coins::Sun, Coins::SmallSun, Coins::LargeSun,
                         Coins::FinalSeedPacket, Coins::Trophy, Coins::Shovel, Coins::Almanac, Coins::CarKeys, Coins::Vase,
                         Coins::WateringCan, Coins::Taco, Coins::Note, Coins::UsableSeedPacket, Coins::PresentPlant,
                         Coins::AwardMoneyBag, Coins::AwardPresent, Coins::AwardBagDiamond, Coins::AwardSilverSunflower,
                         Coins::AwardGoldSunflower, Coins::Chocolate, Coins::AwardChocolate, Coins::PresentMinigames,
                         Coins::PresentPuzzleMode, Coins::PresentSurvivalMode>;
};

using CoinType = ObjectType<Coin>;
