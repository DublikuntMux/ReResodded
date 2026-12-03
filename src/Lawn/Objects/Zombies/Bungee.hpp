#pragma once

#include "Common/ConstEnums.hpp"
#include "Common/ObjectType.hpp"
#include "Objects/Zombie.hpp"
#include "Objects/ZombieDefinition.hpp"
#include "Objects/ZombieRenderer.hpp"
#include "SexyAppFramework/Graphics.hpp"

namespace Zombies {
class Bungee : public ClassOf<Bungee, Zombie> {
public:
  static const ZombieDefinition DEFINITION;

  int mTargetCol = -1;
  bool mHitUmbrella = false;
  PlantID mTargetPlantID = PlantID::PLANTID_NULL;

  bool CanBeFrozen() const override;
  void PickTarget(int theColumn);
  void DropZombie(Zombie *theDroppedZombie, int theGridX, int theGridY);
  void DrawTarget(Sexy::Graphics *theGraphics);
  void Sync(SaveContext &theContext) override;
  void CheckForHighGround() override;
  bool CastsShadow() override;
  bool IsAboveGround() override;
  ZombieShadow GetShadow() override;
  float GetShadowScale(const ZombieShadow &theShadow) override;
  bool AdjustDrawPos(ZombieDrawPosition &theDrawPos) override;
  void DrawBody(Sexy::Graphics *theGraphics, const ZombieDrawPosition &theDrawPos, Reanimation *theBodyReanim, int theRenderGroup) override;

protected:
  void Setup(ZombieSetup &theSetup) override;
  void UpdateEveryFrame() override;
  void OnDeath() override;
  void OnBurning() override;
  bool IsOutOfReach() override;

private:
  void DropPlant();
  void DrawCord(Sexy::Graphics *theGraphics, int theOffsetX);
  void Land();
  int CountBungeesTargetingSunFlowers();
  void StealTarget();
  void LiftTarget();
};
} // namespace Zombies
