#pragma once

#include "Common/ObjectType.hpp"
#include "Objects/Coin.hpp"
#include "Objects/PlantType.hpp"

namespace Coins {
// Level-ending rewards that fly to the center of the screen and end the level when picked up.
class Award : public Coin {
protected:
  bool IsOfClass(ClassId theClass) const override;
  void UpdateCollected() override;
  void OnCollect() override;

  virtual void PayOut();
  virtual void OnAwardCollected();

  void PayOutDiamond();
  void PayOutGold();

private:
  void MoveAwardToCenter();
};

class FinalSeedPacket : public ClassOf<FinalSeedPacket, Coin, Award> {
public:
  static const CoinDefinition DEFINITION;

protected:
  void DrawContent(Sexy::Graphics *g) override;

private:
  SeedType GetFinalSeedPacketType() const;
};

class Trophy : public ClassOf<Trophy, Coin, Award> {
public:
  static const CoinDefinition DEFINITION;

protected:
  void PayOut() override;
};

class Shovel : public ClassOf<Shovel, Coin, Award> {
public:
  static const CoinDefinition DEFINITION;
};

class Almanac : public ClassOf<Almanac, Coin, Award> {
public:
  static const CoinDefinition DEFINITION;
};

class CarKeys : public ClassOf<CarKeys, Coin, Award> {
public:
  static const CoinDefinition DEFINITION;
};

class Vase : public ClassOf<Vase, Coin, Award> {
public:
  static const CoinDefinition DEFINITION;
};

class WateringCan : public ClassOf<WateringCan, Coin, Award> {
public:
  static const CoinDefinition DEFINITION;
};

class Taco : public ClassOf<Taco, Coin, Award> {
public:
  static const CoinDefinition DEFINITION;
};

class Note : public ClassOf<Note, Coin, Award> {
public:
  static const CoinDefinition DEFINITION;

protected:
  bool CanFade() const override;
  void OnAwardCollected() override;
};

class AwardMoneyBag : public ClassOf<AwardMoneyBag, Coin, Award> {
public:
  static const CoinDefinition DEFINITION;

protected:
  void PayOut() override;
};

class AwardBagDiamond : public ClassOf<AwardBagDiamond, Coin, Award> {
public:
  static const CoinDefinition DEFINITION;

protected:
  void PayOut() override;
};

// Silver and gold sunflower trophies, which toss slightly higher from the ground.
class SunflowerTrophy : public Award {
protected:
  void SetupCoinToss() override;
};

class AwardSilverSunflower : public ClassOf<AwardSilverSunflower, Coin, SunflowerTrophy> {
public:
  static const CoinDefinition DEFINITION;
};

class AwardGoldSunflower : public ClassOf<AwardGoldSunflower, Coin, SunflowerTrophy> {
public:
  static const CoinDefinition DEFINITION;

protected:
  void PayOut() override;
};
} // namespace Coins
