#pragma once

#include "Common/ObjectType.hpp"
#include "Objects/Coin.hpp"
#include "SexyAppFramework/Color.hpp"

namespace Coins {
// Sun drops of different sizes and values.
class SunCoin : public Coin {
public:
  void ScoreCoin() override;
  Sexy::Color GetColor() override;

protected:
  void SetupReanim() override;
  void UpdateCollected() override;
  void DrawContent(Sexy::Graphics *g) override;
  bool CanAutoCollectAfterLevelAward() const override;
  void OnCollect() override;

private:
  void FlashNewlyAffordableSeeds();
};

class Sun : public ClassOf<Sun, Coin, SunCoin> {
public:
  static const CoinDefinition DEFINITION;
};

class SmallSun : public ClassOf<SmallSun, Coin, SunCoin> {
public:
  static const CoinDefinition DEFINITION;
};

class LargeSun : public ClassOf<LargeSun, Coin, SunCoin> {
public:
  static const CoinDefinition DEFINITION;
};
} // namespace Coins
