#pragma once

#include <array>

#include "Common/ConstEnums.hpp"
#include "Common/ObjectType.hpp"
#include "Objects/Zombie.hpp"
#include "Objects/ZombieDefinition.hpp"
#include "Objects/ZombieRenderer.hpp"
#include "SexyAppFramework/Graphics.hpp"

namespace Zombies {
// The dancer and its backup dancers. They move as a group: they stop when one of them does, and are as slow as the slowest.
class DanceGroup : public Zombie {
public:
  static constexpr int NUM_BACKUP_DANCERS = 4;

  DanceGroup() = default;
  DanceGroup(const DanceGroup &) = delete;
  DanceGroup &operator=(const DanceGroup &) = delete;
  ~DanceGroup() override;

  bool ZombieNotWalking() override;
  bool IsChilledByGroup() override;
  void StopZombieSound() override;

protected:
  virtual Dancer *GetLeader() = 0;
  int GetDancerFrame() const;
  ZombiePhase GetDancerPhase() const;
  void Dance();

private:
  void StopMusic();
};

class Dancer : public ClassOf<Dancer, Zombie, DanceGroup> {
public:
  static const ZombieDefinition DEFINITION;

  void RemoveBackupDancer(ZombieID theDancerID);
  std::array<Zombie *, NUM_BACKUP_DANCERS> GetBackupDancers() const;
  void OnMindControlled() override;
  void Sync(SaveContext &theContext) override;
  void DrawBody(Sexy::Graphics *theGraphics, const ZombieDrawPosition &theDrawPos, Reanimation *theBodyReanim, int theRenderGroup) override;

protected:
  Dancer *GetLeader() override;
  void Setup(ZombieSetup &theSetup) override;
  void UpdateBehavior() override;
  void OnArmDropped() override;

private:
  std::array<ZombieID, NUM_BACKUP_DANCERS> mBackupDancerIDs{};

  ZombieID SummonBackupDancer(int theRow, int thePosX);
  void SummonBackupDancers();
  bool NeedsMoreBackupDancers();
};

class BackupDancer : public ClassOf<BackupDancer, Zombie, DanceGroup> {
public:
  static const ZombieDefinition DEFINITION;

  void OnMindControlled() override;

protected:
  Dancer *GetLeader() override;
  void Setup(ZombieSetup &theSetup) override;
  void UpdateBehavior() override;
};
} // namespace Zombies
