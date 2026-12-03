#pragma once

#include <optional>

#include "Common/ConstEnums.hpp"
#include "Common/ObjectType.hpp"
#include "Objects/Zombie.hpp"
#include "Objects/ZombieDefinition.hpp"

namespace Zombies {
class Vehicle : public Zombie {
public:
  bool mFlatTires = false;

  bool SquishesPlants() const override;
  void Sync(SaveContext &theContext) override;

protected:
  void Explode(ParticleEffect theEffect);
};

class Zamboni : public ClassOf<Zamboni, Zombie, Vehicle> {
public:
  static const ZombieDefinition DEFINITION;

protected:
  void Setup(ZombieSetup &theSetup) override;
  void UpdateBehavior() override;
  void OnBodyDamage(unsigned int theDamageFlags, std::optional<int> theNewDamageIndex, int theHealthBeforeDamage) override;
  bool UpdateDying(Reanimation *theBodyReanim) override;

private:
  void StartDeath(unsigned int theDamageFlags);
};

class Catapult : public ClassOf<Catapult, Zombie, Vehicle> {
public:
  static const ZombieDefinition DEFINITION;

protected:
  void Setup(ZombieSetup &theSetup) override;
  void UpdateBehavior() override;
  void OnBodyDamage(unsigned int theDamageFlags, std::optional<int> theNewDamageIndex, int theHealthBeforeDamage) override;
  bool UpdateDying(Reanimation *theBodyReanim) override;
  void UpdateBodyReanim(Reanimation *theBodyReanim) override;

private:
  Plant *FindTarget();
  void Fire(Plant *thePlant);
  void StartDeath(unsigned int theDamageFlags);
};
} // namespace Zombies
