#pragma once

#include "Common/ConstEnums.hpp"
#include "Common/ObjectType.hpp"
#include "Objects/GameObject.hpp"
#include "Objects/Zombie.hpp"
#include "Objects/ZombieDefinition.hpp"

namespace Zombies {
// Zombies with the head of a plant.
class PlantHead : public Zombie {
public:
  static ReanimationID AttachPlant(Reanimation &theBody, LawnApp &theApp, const ZombiePlantHead &thePlantHead);
  void OnButtered() override;
  void OnButterRemoved() override;

protected:
  void SetupPlantHead();
};

class PeaHead : public ClassOf<PeaHead, Zombie, PlantHead> {
public:
  static const ZombieDefinition DEFINITION;

protected:
  void Setup(ZombieSetup &theSetup) override;
  void UpdateBehavior() override;
};

class GatlingHead : public ClassOf<GatlingHead, Zombie, PlantHead> {
public:
  static const ZombieDefinition DEFINITION;

protected:
  void Setup(ZombieSetup &theSetup) override;
  void UpdateBehavior() override;
};

class WallnutHead : public ClassOf<WallnutHead, Zombie, PlantHead> {
public:
  static const ZombieDefinition DEFINITION;

protected:
  void Setup(ZombieSetup &theSetup) override;
};

class TallnutHead : public ClassOf<TallnutHead, Zombie, PlantHead> {
public:
  static const ZombieDefinition DEFINITION;

protected:
  void Setup(ZombieSetup &theSetup) override;
};

class JalapenoHead : public ClassOf<JalapenoHead, Zombie, PlantHead> {
public:
  static const ZombieDefinition DEFINITION;

protected:
  void Setup(ZombieSetup &theSetup) override;
  void UpdateBehavior() override;

private:
  void BurnRow(int theRow);
};

class SquashHead : public ClassOf<SquashHead, Zombie, PlantHead> {
public:
  static const ZombieDefinition DEFINITION;

protected:
  void Setup(ZombieSetup &theSetup) override;
  void UpdateBehavior() override;
  void OnBurning() override;
  void OnDying() override;

private:
  int GetDestX();
  void RemoveLostHead();
};
} // namespace Zombies
