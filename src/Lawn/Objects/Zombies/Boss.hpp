#pragma once

#include <array>
#include <optional>

#include "Common/ConstEnums.hpp"
#include "Common/ObjectType.hpp"
#include "Objects/Zombie.hpp"
#include "Objects/ZombieDefinition.hpp"
#include "Objects/ZombieRenderer.hpp"
#include "Objects/ZombieType.hpp"
#include "SexyAppFramework/Graphics.hpp"

namespace Zombies {
inline constexpr int NUM_BOSS_BUNGEES = 3;
inline constexpr int BOSS_FLASH_HEALTH_FRACTION = 10;

// Zombies the final boss can spawn, in the order they become available.
inline constexpr auto BOSS_ZOMBIE_LIST = std::to_array<ZombieType>({
    ZombieType::Of<Conehead>(),
    ZombieType::Of<Buckethead>(),
    ZombieType::Of<Football>(),
    ZombieType::Of<PoleVaulter>(),
    ZombieType::Of<JackInTheBox>(),
    ZombieType::Of<Ladder>(),
    ZombieType::Of<Zamboni>(),
    ZombieType::Of<Catapult>(),
    ZombieType::Of<Pogo>(),
    ZombieType::Of<Newspaper>(),
    ZombieType::Of<ScreenDoor>(),
    ZombieType::Of<Gargantuar>(),
});

class Boss : public ClassOf<Boss, Zombie> {
public:
  static const ZombieDefinition DEFINITION;

  int mMode = 0;
  int mTargetRow = -1;
  int mBungeeCounter = -1;
  int mStompCounter = -1;
  int mHeadCounter = -1;
  ReanimationID mFireballReanimID = ReanimationID::REANIMATIONID_NULL;
  int mFireballRow = -1;
  bool mIsFireBall = false;
  int mTargetCol = -1;

  bool CanBeChilled() const override;
  void StartRVAttack();
  void DestroyFireball();
  void DestroyIceballInRow(int theRow);
  void DrawPart(Sexy::Graphics *theGraphics, BossPart theBossPart);
  void Sync(SaveContext &theContext) override;

protected:
  void Setup(ZombieSetup &theSetup) override;
  void UpdateOnBoard() override;
  void OnDeath() override;
  void OnBodyDamage(unsigned int theDamageFlags, std::optional<int> theNewDamageIndex, int theHealthBeforeDamage) override;
  void OnStartDying(float theAnimRate) override;
  bool UpdateDying(Reanimation *theBodyReanim) override;
  bool IsOutOfReach() override;

private:
  std::array<ZombieID, NUM_BOSS_BUNGEES> mBungeeIDs{};

  void PlayIdle();
  void RVLanding();
  void StompContact();
  bool AreBungeesDone();
  void BungeeSpawn();
  void SpawnAttack();
  void BungeeAttack();
  void SpawnContact();
  void BungeeLeave();
  void StompAttack();
  bool CanStompRow(int theRow);
  void HeadAttack();
  void HeadSpitContact();
  void HeadSpit();
  void UpdateFireball();
  void SetupReanim();
  void DrawBackArm(Sexy::Graphics *theGraphics, const ZombieDrawPosition &theDrawPos);
  void StartDeath();
  void HeadSpitEffect();
  void DrawFireBall(Sexy::Graphics *theGraphics, const ZombieDrawPosition &theDrawPos);
  void ApplySmokeParticles(bool theEnable);
  // Steps of UpdateOnBoard.
  void UpdateCounters(Reanimation *theHeadReanim);
  void IdleWhenAnimDone(const Reanimation *theBodyReanim);
  void UpdateIdle();
  void UpdateHead(Reanimation *theBodyReanim);
  void UpdateHeadSpit(Reanimation *theBodyReanim);
};
} // namespace Zombies
