#pragma once

#include <optional>

#include "Common/ObjectType.hpp"
#include "Objects/Zombie.hpp"
#include "Objects/ZombieDefinition.hpp"

namespace Zombies {
class Gargantuar : public ClassOf<Gargantuar, Zombie> {
public:
  static const ZombieDefinition DEFINITION;

protected:
  void Setup(ZombieSetup &theSetup) override;
  void UpdateBehavior() override;
  void OnBodyDamage(unsigned int theDamageFlags, std::optional<int> theNewDamageIndex, int theHealthBeforeDamage) override;

private:
  bool HasSmashTarget();
  void UpdateSmashing();
  void Smash();
  void UpdateThrowing();
  void ThrowImp(Zombie *theZombieImp);
};

class RedeyeGargantuar : public ClassOf<RedeyeGargantuar, Zombie, Gargantuar> {
public:
  static const ZombieDefinition DEFINITION;
};

class Imp : public ClassOf<Imp, Zombie> {
public:
  static const ZombieDefinition DEFINITION;

protected:
  void Setup(ZombieSetup &theSetup) override;
  void UpdateBehavior() override;
};
} // namespace Zombies
