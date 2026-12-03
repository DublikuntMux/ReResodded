#pragma once

#include "Common/ObjectType.hpp"
#include "Objects/Projectile.hpp"

namespace Projectiles {
class Puff : public ClassOf<Puff, Projectile> {
public:
  static const ProjectileDefinition DEFINITION;
};

class Star : public ClassOf<Star, Projectile> {
public:
  static const ProjectileDefinition DEFINITION;

protected:
  bool PassesZombie(const Zombie &theZombie) const override;
};

class Spike : public ClassOf<Spike, Projectile> {
public:
  static const ProjectileDefinition DEFINITION;
};
} // namespace Projectiles
