#pragma once

#include "Common/ObjectType.hpp"
#include "Objects/Plant.hpp"
#include "Objects/PlantDefinition.hpp"
#include "SexyAppFramework/Point.hpp"

namespace Plants {
class SmallMushroom : public Plant {
protected:
  void Setup(Reanimation *theBodyReanim) override;
  void LaunchProjectile(Projectile &theProjectile, Sexy::Point theOrigin, Zombie *theTargetZombie, int theRow, PlantWeapon thePlantWeapon) override;
};

class PuffShroom : public ClassOf<PuffShroom, Plant, SmallMushroom> {
public:
  static const PlantDefinition DEFINITION;
};

class SeaShroom : public ClassOf<SeaShroom, Plant, SmallMushroom> {
public:
  static const PlantDefinition DEFINITION;
};

// Hits all zombies in front of it.
class FumeShroom : public ClassOf<FumeShroom, Plant> {
public:
  static const PlantDefinition DEFINITION;

  void Fire(Zombie *theTargetZombie, int theRow, PlantWeapon thePlantWeapon) override;
};

// Hits all zombies around it.
class GloomShroom : public ClassOf<GloomShroom, Plant> {
public:
  static const PlantDefinition DEFINITION;

  void Fire(Zombie *theTargetZombie, int theRow, PlantWeapon thePlantWeapon) override;
};

// Hides when zombies are near.
class ScaredyShroom : public ClassOf<ScaredyShroom, Plant> {
public:
  static const PlantDefinition DEFINITION;

protected:
  void Setup(Reanimation *theBodyReanim) override;
  void UpdateBehavior() override;
};

class HypnoShroom : public ClassOf<HypnoShroom, Plant> {
public:
  static const PlantDefinition DEFINITION;
};

} // namespace Plants
