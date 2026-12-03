#pragma once

#include "Common/ObjectType.hpp"
#include "Objects/Plant.hpp"
#include "Objects/PlantDefinition.hpp"
#include "SexyAppFramework/Point.hpp"

namespace Plants {
// Plants that lob projectiles over what is in front of them.
class Lobber : public Plant {
protected:
  void FireAtEndOfAnimation() override;
  void LaunchProjectile(Projectile &theProjectile, Sexy::Point theOrigin, Zombie *theTargetZombie, int theRow, PlantWeapon thePlantWeapon) override;

  void FireAtTarget(PlantWeapon thePlantWeapon);
};

class CabbagePult : public ClassOf<CabbagePult, Plant, Lobber> {
public:
  static const PlantDefinition DEFINITION;
};

class MelonPult : public ClassOf<MelonPult, Plant, Lobber> {
public:
  static const PlantDefinition DEFINITION;
};

class WinterMelon : public ClassOf<WinterMelon, Plant, Lobber> {
public:
  static const PlantDefinition DEFINITION;
};

// Lobs butter now and then.
class KernelPult : public ClassOf<KernelPult, Plant, Lobber> {
public:
  static const PlantDefinition DEFINITION;

protected:
  void Setup(Reanimation *theBodyReanim) override;
  bool StartShooting(PlantWeapon thePlantWeapon) override;
  void FireAtEndOfAnimation() override;
};

// Fires at where the player clicks.
class CobCannon : public ClassOf<CobCannon, Plant> {
public:
  static const PlantDefinition DEFINITION;

  void FireAt(int theTargetX, int theTargetY);

protected:
  void Setup(Reanimation *theBodyReanim) override;
  void UpdateBehavior() override;
  bool ReturnToIdleAfterShooting() override;
  void LaunchProjectile(Projectile &theProjectile, Sexy::Point theOrigin, Zombie *theTargetZombie, int theRow, PlantWeapon thePlantWeapon) override;
};

} // namespace Plants
