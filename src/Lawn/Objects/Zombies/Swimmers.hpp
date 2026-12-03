#pragma once

#include "Common/ObjectType.hpp"
#include "Objects/Zombie.hpp"
#include "Objects/ZombieDefinition.hpp"
#include "Objects/ZombieRenderer.hpp"

namespace Zombies {
class Snorkel : public ClassOf<Snorkel, Zombie> {
public:
  static const ZombieDefinition DEFINITION;

  bool IsSubmerged() const override;
  bool AdjustDrawPos(ZombieDrawPosition &theDrawPos) override;

protected:
  void Setup(ZombieSetup &theSetup) override;
  void UpdateBehavior() override;
  bool LeavesBody() const override;
};

class DolphinRider : public ClassOf<DolphinRider, Zombie> {
public:
  static const ZombieDefinition DEFINITION;
  bool AdjustDrawPos(ZombieDrawPosition &theDrawPos) override;

protected:
  void Setup(ZombieSetup &theSetup) override;
  void UpdateBehavior() override;
  bool LeavesBody() const override;

private:
  void AddDolphinSplash(int theX);
};
} // namespace Zombies
