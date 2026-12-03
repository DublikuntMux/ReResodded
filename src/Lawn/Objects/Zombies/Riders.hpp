#pragma once

#include "Common/ObjectType.hpp"
#include "Objects/Zombie.hpp"
#include "Objects/ZombieDefinition.hpp"

namespace Zombies {
class PoleVaulter : public ClassOf<PoleVaulter, Zombie> {
public:
  static const ZombieDefinition DEFINITION;

protected:
  void Setup(ZombieSetup &theSetup) override;
  void UpdateBehavior() override;
  void OnDropHead(unsigned int theDamageFlags) override;
  void OnMowered() override;

private:
  void DropPole();
};

class Digger : public ClassOf<Digger, Zombie> {
public:
  static const ZombieDefinition DEFINITION;

  void LoseAxe();

protected:
  void Setup(ZombieSetup &theSetup) override;
  void UpdateBehavior() override;
  bool WalksBackwards() const override;
};

class Pogo : public ClassOf<Pogo, Zombie> {
public:
  static const ZombieDefinition DEFINITION;

  bool IsBouncing() const override;
  bool CanBeFrozen() const override;
  void Break(unsigned int theDamageFlags);
  void UpdateZombieHighGround() override;
  void OnButtered() override;

protected:
  void Setup(ZombieSetup &theSetup) override;
  void UpdateEveryFrame() override;
  void OnDropHead(unsigned int theDamageFlags) override;
  void OnMowered() override;
  void OnArmDamage(Reanimation *theBodyReanim) override;
  void OnDying() override;
};

class Balloon : public ClassOf<Balloon, Zombie> {
public:
  static const ZombieDefinition DEFINITION;

  void LandFlyer(unsigned int theDamageFlags) override;
  void OnFrozen() override;
  void OnThawed() override;
  void OnButtered() override;
  void OnButterRemoved() override;

protected:
  void Setup(ZombieSetup &theSetup) override;
  void UpdateBehavior() override;
  void OnDropHead(unsigned int theDamageFlags) override;
  void OnMowered() override;
  void OnBurnInPlace() override;

private:
  void SpinPropeller(bool theSpinning);
};
} // namespace Zombies
