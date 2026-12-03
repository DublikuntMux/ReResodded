#pragma once

#include <optional>

#include "Common/ObjectType.hpp"
#include "Objects/Projectile.hpp"
#include "TodLib/TodFoley.hpp"

namespace Projectiles {
// A pea that a torchwood sets on fire.
class Pea : public ClassOf<Pea, Projectile> {
public:
  static const ProjectileDefinition DEFINITION;

  bool ReactsToTorchwood() const override;
  void PassTorchwood(int theGridX) override;
};

// A pea that a torchwood melts.
class SnowPea : public ClassOf<SnowPea, Projectile> {
public:
  static const ProjectileDefinition DEFINITION;

  bool ReactsToTorchwood() const override;
  void PassTorchwood(int theGridX) override;
};

// What a torchwood makes of a pea.
class Fireball : public ClassOf<Fireball, Projectile> {
public:
  static const ProjectileDefinition DEFINITION;

  void Ignite();

protected:
  bool IsSplashDamage(Zombie *theZombie) const override;
  bool IsZombieHitBySplash(Zombie &theZombie) const override;
  int GetMaxSplashDamage() const override;
  void DoSplashDamage(Zombie *theZombie) override;
  std::optional<FoleyType> GetImpactSound(Zombie *theZombie) const override;
  void AddImpactEffects(Zombie *theZombie) override;
};

// A pea shot by a zombie, which hits plants and hypnotized zombies.
class ZombiePea : public ClassOf<ZombiePea, Projectile> {
public:
  static const ProjectileDefinition DEFINITION;

protected:
  void HitTargets() override;
  bool PassesPlant(const Plant &thePlant) const override;
  bool CanHit(const Zombie &theZombie) const override;
};
} // namespace Projectiles
