#pragma once

#include "Common/ConstEnums.hpp"
#include "Common/ObjectType.hpp"
#include "Objects/Coin.hpp"
#include "SexyAppFramework/Color.hpp"
#include "SexyAppFramework/Point.hpp"

namespace Coins {
// Coins and diamonds that fly into the coin bank when collected.
class Money : public Coin {
public:
  void ScoreCoin() override;
  Sexy::Color GetColor() override;

protected:
  bool IsOfClass(ClassId theClass) const override;
  void OnFadeComplete() override;
  void UpdateCollected() override;
  bool CanAutoCollectAfterLevelAward() const override;
  void OnCollect() override;

private:
  Sexy::Point GetCollectDestination() const;
};

// Silver and gold coins backed by a spinning coin reanimation while on the ground.
class MetalCoin : public Money {
public:
  bool CoinGetsBouncyArrow() override;

protected:
  virtual ReanimationType GetReanimType() const = 0;

  void SetupReanim() override;
  void UpdateAttachment() override;
  void DrawContent(Sexy::Graphics *g) override;
  void OnCollect() override;
};

class Silver : public ClassOf<Silver, Coin, MetalCoin> {
public:
  static const CoinDefinition DEFINITION;

protected:
  ReanimationType GetReanimType() const override;
};

class Gold : public ClassOf<Gold, Coin, MetalCoin> {
public:
  static const CoinDefinition DEFINITION;

protected:
  ReanimationType GetReanimType() const override;
};

class Diamond : public ClassOf<Diamond, Coin, Money> {
public:
  static const CoinDefinition DEFINITION;

  void ScoreCoin() override;

protected:
  void SetupReanim() override;
  void UpdateAttachment() override;
  void DrawContent(Sexy::Graphics *g) override;
};
} // namespace Coins
