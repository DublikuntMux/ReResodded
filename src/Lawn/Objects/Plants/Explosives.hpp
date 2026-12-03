#pragma once

#include "Common/ObjectType.hpp"
#include "Objects/Plant.hpp"
#include "Objects/PlantDefinition.hpp"
#include "SexyAppFramework/Rect.hpp"

namespace Plants {
// Plants that explode soon after they are planted.
class InstantExplosive : public Plant {
protected:
  void Setup(Reanimation *theBodyReanim) override;
};

class CherryBomb : public ClassOf<CherryBomb, Plant, InstantExplosive> {
public:
  static const PlantDefinition DEFINITION;

  void DoSpecial() override;
};

class Jalapeno : public ClassOf<Jalapeno, Plant, InstantExplosive> {
public:
  static const PlantDefinition DEFINITION;

  void DoSpecial() override;

private:
  void BurnRow(int theRow);
};

class PotatoMine : public ClassOf<PotatoMine, Plant> {
public:
  static const PlantDefinition DEFINITION;

  void DoSpecial() override;

protected:
  void Setup(Reanimation *theBodyReanim) override;
  void UpdateBehavior() override;
  bool AdjustReach(Zombie *theZombie, Sexy::Rect &theAttackRect, int &theExtraRange) override;
  bool SpecialWhenSquished() const override;
  bool CanBlink() override;

private:
  int DistanceToClosestZombie();
};

class IceShroom : public ClassOf<IceShroom, Plant> {
public:
  static const PlantDefinition DEFINITION;

  void DoSpecial() override;

protected:
  void UpdateBehavior() override;

private:
  void IceZombies();
};

class DoomShroom : public ClassOf<DoomShroom, Plant> {
public:
  static const PlantDefinition DEFINITION;

  void DoSpecial() override;

protected:
  void UpdateBehavior() override;

private:
  void KillAllPlantsNearDoom();
};

class Squash : public ClassOf<Squash, Plant> {
public:
  static const PlantDefinition DEFINITION;

  bool NotOnGround() override;

protected:
  void UpdateBehavior() override;
  bool CanBeSquished() const override;
  PlantShadow GetShadow() override;

private:
  Zombie *FindTarget();
  void DoDamage();
};

} // namespace Plants
