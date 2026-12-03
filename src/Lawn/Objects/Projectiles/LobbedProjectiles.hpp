#pragma once

#include "Common/ObjectType.hpp"
#include "Objects/Projectile.hpp"
#include "SexyAppFramework/Rect.hpp"

namespace Projectiles {
class Cabbage : public ClassOf<Cabbage, Projectile> {
public:
  static const ProjectileDefinition DEFINITION;
};

class Kernel : public ClassOf<Kernel, Projectile> {
public:
  static const ProjectileDefinition DEFINITION;
};

// Stops the zombie it hits for a while.
class Butter : public ClassOf<Butter, Projectile> {
public:
  static const ProjectileDefinition DEFINITION;

protected:
  void AddImpactEffects(Zombie *theZombie) override;
};

class Melon : public ClassOf<Melon, Projectile> {
public:
  static const ProjectileDefinition DEFINITION;
};

class WinterMelon : public ClassOf<WinterMelon, Projectile> {
public:
  static const ProjectileDefinition DEFINITION;
};

// Lobbed at plants by zombies.
class Basketball : public ClassOf<Basketball, Projectile> {
public:
  static const ProjectileDefinition DEFINITION;

protected:
  void CheckLobCollision() override;

private:
  void LobOntoPlant(Plant &thePlant);
};

// The cob of a cob cannon: flies off the screen and comes down on its target.
class Cob : public ClassOf<Cob, Projectile> {
public:
  static const ProjectileDefinition DEFINITION;

  float mTargetX = 0.0f;
  int mTargetRow = 0;

  Sexy::Rect GetProjectileRect() const override;
  void Sync(SaveContext &theContext) override;

protected:
  void UpdateLobMotion() override;
  void CheckLobCollision() override;
  void AddImpactEffects(Zombie *theZombie) override;

private:
  void StartDescent();
  void Explode();
};
} // namespace Projectiles
