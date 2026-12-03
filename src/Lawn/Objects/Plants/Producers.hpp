#pragma once

#include "Common/ObjectType.hpp"
#include "Objects/CoinType.hpp"
#include "Objects/Plant.hpp"
#include "Objects/PlantDefinition.hpp"

namespace Plants {
// Plants that produce sun or coins.
class Producer : public Plant {
protected:
  void UpdateBehavior() override;
  virtual CoinType GetSunType() const;
};

class Sunflower : public ClassOf<Sunflower, Plant, Producer> {
public:
  static const PlantDefinition DEFINITION;
};

class TwinSunflower : public ClassOf<TwinSunflower, Plant, Producer> {
public:
  static const PlantDefinition DEFINITION;

protected:
  BlinkAnim PickBlinkAnim(Reanimation *theReanimBody) override;
};

// Grows before it produces full suns.
class SunShroom : public ClassOf<SunShroom, Plant, Producer> {
public:
  static const PlantDefinition DEFINITION;

protected:
  void Setup(Reanimation *theBodyReanim) override;
  void UpdateBehavior() override;
  CoinType GetSunType() const override;
  PlantShadow GetShadow() override;
};

class Marigold : public ClassOf<Marigold, Plant, Producer> {
public:
  static const PlantDefinition DEFINITION;

protected:
  void Setup(Reanimation *theBodyReanim) override;
};

} // namespace Plants
