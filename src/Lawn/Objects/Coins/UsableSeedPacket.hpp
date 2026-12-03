#pragma once

#include "Common/ObjectType.hpp"
#include "Objects/Coin.hpp"
#include "Objects/PlantType.hpp"

namespace Coins {
// A seed packet lying on the lawn that the player picks up to plant once.
class UsableSeedPacket : public ClassOf<UsableSeedPacket, Coin> {
public:
  static const CoinDefinition DEFINITION;

  SeedType mUsableSeedType;
  int mTimesDropped = 0;

  /// @brief Handle the SeedPacket dropping
  void DroppedUsableSeed();
  int GetDisappearTime() const override;
  void Sync(SaveContext &theContext) override;

protected:
  void SetupSizeAndRenderOrder() override;
  void UpdateCollected() override;
  void DrawContent(Sexy::Graphics *g) override;
  void OnCollect() override;
  bool CanBeClicked() const override;
};
} // namespace Coins
