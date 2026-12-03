#pragma once

#include "Common/ObjectType.hpp"
#include "Objects/Zombie.hpp"
#include "Objects/ZombieDefinition.hpp"

namespace Zombies {
// Zombies that walk and eat, with the body of the normal zombie.
class Normal : public ClassOf<Normal, Zombie> {
public:
  static const ZombieDefinition DEFINITION;

protected:
  void Setup(ZombieSetup &theSetup) override;
};

class DuckyTube : public ClassOf<DuckyTube, Zombie> {
public:
  static const ZombieDefinition DEFINITION;

protected:
  void Setup(ZombieSetup &theSetup) override;
};

class Conehead : public ClassOf<Conehead, Zombie> {
public:
  static const ZombieDefinition DEFINITION;

protected:
  void Setup(ZombieSetup &theSetup) override;
};

class Buckethead : public ClassOf<Buckethead, Zombie> {
public:
  static const ZombieDefinition DEFINITION;

protected:
  void Setup(ZombieSetup &theSetup) override;
};

class ScreenDoor : public ClassOf<ScreenDoor, Zombie> {
public:
  static const ZombieDefinition DEFINITION;

protected:
  void Setup(ZombieSetup &theSetup) override;
};

// Walks in front of a huge wave.
class Flag : public ClassOf<Flag, Zombie> {
public:
  static const ZombieDefinition DEFINITION;

  void DropFlag();

protected:
  void Setup(ZombieSetup &theSetup) override;
  void OnDropHead(unsigned int theDamageFlags) override;
  void OnMowered() override;
  void OnArmDamage(Reanimation *theBodyReanim) override;
};

class Newspaper : public ClassOf<Newspaper, Zombie> {
public:
  static const ZombieDefinition DEFINITION;

protected:
  void Setup(ZombieSetup &theSetup) override;
  void UpdateBehavior() override;
  void OnMowered() override;
};

class Football : public ClassOf<Football, Zombie> {
public:
  static const ZombieDefinition DEFINITION;
  ZombieShadow GetShadow() override;

protected:
  void Setup(ZombieSetup &theSetup) override;
  void OnWalk(Reanimation *theBodyReanim) override;
};

class Yeti : public ClassOf<Yeti, Zombie> {
public:
  static const ZombieDefinition DEFINITION;
  void OnAddedToBoard() override;
  void DropLoot() override;

protected:
  void Setup(ZombieSetup &theSetup) override;
  void UpdateBehavior() override;
  bool WalksBackwards() const override;
  void DropCoins(int theX, int theY) override;
};

class Ladder : public ClassOf<Ladder, Zombie> {
public:
  static const ZombieDefinition DEFINITION;

protected:
  void Setup(ZombieSetup &theSetup) override;
  void UpdateBehavior() override;
};

class JackInTheBox : public ClassOf<JackInTheBox, Zombie> {
public:
  static const ZombieDefinition DEFINITION;

protected:
  void Setup(ZombieSetup &theSetup) override;
  void UpdateBehavior() override;
};
} // namespace Zombies
