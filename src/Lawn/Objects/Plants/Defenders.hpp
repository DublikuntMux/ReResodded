#pragma once

#include "Common/ObjectType.hpp"
#include "Objects/Plant.hpp"
#include "Objects/PlantDefinition.hpp"
#include "SexyAppFramework/Color.hpp"

namespace Plants {
class Nut : public Plant {
protected:
  void AnimateDamage() override;
  BlinkAnim PickBlinkAnim(Reanimation *theReanimBody) override;
};

class Wallnut : public ClassOf<Wallnut, Plant, Nut> {
public:
  static const PlantDefinition DEFINITION;
};

class TallNut : public ClassOf<TallNut, Plant, Nut> {
public:
  static const PlantDefinition DEFINITION;
};

// Rolls and explodes.
class ExplodeONut : public ClassOf<ExplodeONut, Plant, Nut> {
public:
  static const PlantDefinition DEFINITION;

protected:
  void Setup(Reanimation *theBodyReanim) override;
  Sexy::Color GetBodyColor() const override;
};

// Rolls over everything.
class GiantWallnut : public ClassOf<GiantWallnut, Plant, Nut> {
public:
  static const PlantDefinition DEFINITION;
};

// Goes around other plants.
class Pumpkin : public ClassOf<Pumpkin, Plant> {
public:
  static const PlantDefinition DEFINITION;

protected:
  void Setup(Reanimation *theBodyReanim) override;
  void AnimateDamage() override;
};

class Garlic : public ClassOf<Garlic, Plant> {
public:
  static const PlantDefinition DEFINITION;

protected:
  void Setup(Reanimation *theBodyReanim) override;
  void AnimateDamage() override;
};

} // namespace Plants
