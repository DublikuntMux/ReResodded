#pragma once

#include "Common/ObjectType.hpp"
#include "Objects/Coin.hpp"
#include "Objects/PlantType.hpp"
#include "Save/PlayerInfo.hpp"

namespace Coins {
// A present holding a potted plant for the Zen Garden.
class PlantPresent : public Coin {
public:
  PottedPlant mPottedPlantSpec{};

  void Sync(SaveContext &theContext) override;

protected:
  void Setup() override;
  void UpdateCollected() override;
  void DrawContent(Sexy::Graphics *g) override;
  void OnCollect() override;

private:
  SeedType PickPresentSeedType();
};

class PresentPlant : public ClassOf<PresentPlant, Coin, PlantPresent> {
public:
  static const CoinDefinition DEFINITION;

protected:
  bool CanAutoCollectAfterLevelAward() const override;
};

class AwardPresent : public ClassOf<AwardPresent, Coin, PlantPresent> {
public:
  static const CoinDefinition DEFINITION;
};

// A piece of chocolate for Stinky the Snail or Zen Garden plants.
class ChocolateCoin : public Coin {
protected:
  void OnCollect() override;
};

class Chocolate : public ClassOf<Chocolate, Coin, ChocolateCoin> {
public:
  static const CoinDefinition DEFINITION;

protected:
  bool CanAutoCollectAfterLevelAward() const override;
};

class AwardChocolate : public ClassOf<AwardChocolate, Coin, ChocolateCoin> {
public:
  static const CoinDefinition DEFINITION;
};

// A present that unlocks a game mode and displays advice when collected.
class UnlockPresent : public Coin {
public:
  bool IsPresentWithAdvice() const override;
  bool CoinGetsBouncyArrow() override;

protected:
  bool CanDisappear() const override;
  void UpdateCollected() override;
  void DrawContent(Sexy::Graphics *g) override;
  bool CanAutoCollectAfterLevelAward() const override;
  void OnCollect() override;

  virtual void UnlockMode() = 0;
  virtual const char *GetUnlockAdvice() const;

private:
  void UpdateUnlockAdvice();
};

class PresentMinigames : public ClassOf<PresentMinigames, Coin, UnlockPresent> {
public:
  static const CoinDefinition DEFINITION;

protected:
  void UnlockMode() override;
  const char *GetUnlockAdvice() const override;
};

class PresentPuzzleMode : public ClassOf<PresentPuzzleMode, Coin, UnlockPresent> {
public:
  static const CoinDefinition DEFINITION;

protected:
  void UnlockMode() override;
  const char *GetUnlockAdvice() const override;
};

class PresentSurvivalMode : public ClassOf<PresentSurvivalMode, Coin, UnlockPresent> {
public:
  static const CoinDefinition DEFINITION;

protected:
  void UnlockMode() override;
};
} // namespace Coins
