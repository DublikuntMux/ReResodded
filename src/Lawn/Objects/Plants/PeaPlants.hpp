#pragma once

#include "Common/ObjectType.hpp"
#include "Objects/Plant.hpp"
#include "Objects/PlantDefinition.hpp"
#include "SexyAppFramework/Point.hpp"
#include "SexyAppFramework/Rect.hpp"

namespace Plants {
// Plants with a head that shoots peas.
class PeaPlant : public Plant {
protected:
  void Setup(Reanimation *theBodyReanim) override;
  BlinkAnim PickBlinkAnim(Reanimation *theReanimBody) override;
};

class Peashooter : public ClassOf<Peashooter, Plant, PeaPlant> {
public:
  static const PlantDefinition DEFINITION;
};

class SnowPea : public ClassOf<SnowPea, Plant, PeaPlant> {
public:
  static const PlantDefinition DEFINITION;
};

class Repeater : public ClassOf<Repeater, Plant, PeaPlant> {
public:
  static const PlantDefinition DEFINITION;
};

class GatlingPea : public ClassOf<GatlingPea, Plant, PeaPlant> {
public:
  static const PlantDefinition DEFINITION;
};

// Shoots backwards.
class LeftPeater : public ClassOf<LeftPeater, Plant, PeaPlant> {
public:
  static const PlantDefinition DEFINITION;

protected:
  void LaunchProjectile(Projectile &theProjectile, Sexy::Point theOrigin, Zombie *theTargetZombie, int theRow, PlantWeapon thePlantWeapon) override;
};

// Shoots in both directions.
class SplitPea : public ClassOf<SplitPea, Plant> {
public:
  static const PlantDefinition DEFINITION;

  Sexy::Rect GetPlantAttackRect(PlantWeapon thePlantWeapon) override;

protected:
  void Setup(Reanimation *theBodyReanim) override;
  void Launch() override;
  bool StartShooting(PlantWeapon thePlantWeapon) override;
  void FireAtEndOfAnimation() override;
  bool ReturnToIdleAfterShooting() override;
  void LaunchProjectile(Projectile &theProjectile, Sexy::Point theOrigin, Zombie *theTargetZombie, int theRow, PlantWeapon thePlantWeapon) override;
  BlinkAnim PickBlinkAnim(Reanimation *theReanimBody) override;
};

// Shoots in three rows.
class Threepeater : public ClassOf<Threepeater, Plant> {
public:
  static const PlantDefinition DEFINITION;

protected:
  void Setup(Reanimation *theBodyReanim) override;
  void Launch() override;
  void FireAtEndOfAnimation() override;
  bool ReturnToIdleAfterShooting() override;
  void LaunchProjectile(Projectile &theProjectile, Sexy::Point theOrigin, Zombie *theTargetZombie, int theRow, PlantWeapon thePlantWeapon) override;
  BlinkAnim PickBlinkAnim(Reanimation *theReanimBody) override;
};

} // namespace Plants
