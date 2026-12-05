#pragma once

#include "Common/ObjectType.hpp"
#include "Objects/Plant.hpp"
#include "Objects/PlantDefinition.hpp"
#include "SexyAppFramework/Point.hpp"
#include "SexyAppFramework/Rect.hpp"

namespace Plants {
// Rises to shoot at what flies.
class Cactus : public ClassOf<Cactus, Plant> {
public:
  static const PlantDefinition DEFINITION;

  unsigned int GetDamageRangeFlags(PlantWeapon thePlantWeapon) override;

protected:
  void Setup(Reanimation *theBodyReanim) override;
  void UpdateBehavior() override;
  void Launch() override;
  bool StartShooting(PlantWeapon thePlantWeapon) override;
  void FireAtEndOfAnimation() override;
  bool ReturnToIdleAfterShooting() override;
};

// Shoots spikes that home in on zombies.
class Cattail : public ClassOf<Cattail, Plant> {
public:
  static const PlantDefinition DEFINITION;

protected:
  void LaunchProjectile(Projectile &theProjectile, Sexy::Point theOrigin, Zombie *theTargetZombie, int theRow, PlantWeapon thePlantWeapon) override;
};

// Shoots in five directions.
class Starfruit : public ClassOf<Starfruit, Plant> {
public:
  static const PlantDefinition DEFINITION;

  void Fire(Zombie *theTargetZombie, int theRow, PlantWeapon thePlantWeapon) override;

protected:
  void Launch() override;

private:
  bool FindTarget();
};

// Plants that hurt the zombies that walk over them.
class SpikePlant : public Plant {
protected:
  void UpdateBehavior() override;
  virtual bool IsAttackFrame() const = 0;
  void Attack();
};

class Spikeweed : public ClassOf<Spikeweed, Plant, SpikePlant> {
public:
  static const PlantDefinition DEFINITION;

protected:
  bool IsAttackFrame() const override;
};

class Spikerock : public ClassOf<Spikerock, Plant, SpikePlant> {
public:
  static const PlantDefinition DEFINITION;

  void OnVehicleHit() override;
  void TakeSpikeDamage();

protected:
  bool IsAttackFrame() const override;
};

class Chomper : public ClassOf<Chomper, Plant> {
public:
  static const PlantDefinition DEFINITION;

protected:
  void Setup(Reanimation *theBodyReanim) override;
  void UpdateBehavior() override;
  bool AdjustReach(Zombie *theZombie, Sexy::Rect &theAttackRect, int &theExtraRange) override;
  int GetTargetWeight(Zombie *theZombie) override;
};

class TangleKelp : public ClassOf<TangleKelp, Plant> {
public:
  static const PlantDefinition DEFINITION;

  void Die() override;

protected:
  void Setup(Reanimation *theBodyReanim) override;
  void UpdateBehavior() override;
  bool AdjustReach(Zombie *theZombie, Sexy::Rect &theAttackRect, int &theExtraRange) override;
};

} // namespace Plants
