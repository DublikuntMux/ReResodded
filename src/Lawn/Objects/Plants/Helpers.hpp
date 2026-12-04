#pragma once

#include "Common/ObjectType.hpp"
#include "Objects/Plant.hpp"
#include "Objects/PlantDefinition.hpp"

namespace Plants {
class LilyPad : public ClassOf<LilyPad, Plant> {
public:
  static const PlantDefinition DEFINITION;

protected:
  void Setup(Reanimation *theBodyReanim) override;
  void UpdateBehavior() override;
};

class FlowerPot : public ClassOf<FlowerPot, Plant> {
public:
  static const PlantDefinition DEFINITION;

protected:
  void Setup(Reanimation *theBodyReanim) override;
  void UpdateBehavior() override;
};

// Sets passing peas on fire.
class Torchwood : public ClassOf<Torchwood, Plant> {
public:
  static const PlantDefinition DEFINITION;

protected:
  void UpdateBehavior() override;
};

class Plantern : public ClassOf<Plantern, Plant> {
public:
  static const PlantDefinition DEFINITION;

protected:
  void Setup(Reanimation *theBodyReanim) override;
};

class Blover : public ClassOf<Blover, Plant> {
public:
  static const PlantDefinition DEFINITION;

  void DoSpecial() override;

protected:
  void Setup(Reanimation *theBodyReanim) override;
  void UpdateBehavior() override;

private:
  void BlowAwayFliers();
};

class GraveBuster : public ClassOf<GraveBuster, Plant> {
public:
  static const PlantDefinition DEFINITION;

protected:
  void Setup(Reanimation *theBodyReanim) override;
  void UpdateBehavior() override;
};

// Wakes up a mushroom.
class CoffeeBean : public ClassOf<CoffeeBean, Plant> {
public:
  static const PlantDefinition DEFINITION;

  void DoSpecial() override;

protected:
  void Setup(Reanimation *theBodyReanim) override;
  void UpdateBehavior() override;
};

class UmbrellaLeaf : public ClassOf<UmbrellaLeaf, Plant> {
public:
  static const PlantDefinition DEFINITION;

  void DoSpecial() override;
  void TakeBlockDamage(int theDamage);

protected:
  void UpdateBehavior() override;
};

// Turns into another plant.
class Imitater : public ClassOf<Imitater, Plant> {
public:
  static const PlantDefinition DEFINITION;

protected:
  void Setup(Reanimation *theBodyReanim) override;
  void UpdateBehavior() override;

private:
  void Morph();
};

// A plant of the Zen Garden that has not grown yet.
class Sprout : public ClassOf<Sprout, Plant> {
public:
  static const PlantDefinition DEFINITION;
};

} // namespace Plants
