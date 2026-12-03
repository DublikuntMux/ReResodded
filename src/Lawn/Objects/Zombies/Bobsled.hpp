#pragma once

#include <array>

#include "Common/ConstEnums.hpp"
#include "Common/ObjectType.hpp"
#include "Objects/Zombie.hpp"
#include "Objects/ZombieDefinition.hpp"
#include "Objects/ZombieRenderer.hpp"
#include "SexyAppFramework/Graphics.hpp"

namespace Zombies {
// One of a team of four on a bobsled. The first of them leads the others.
class Bobsled : public ClassOf<Bobsled, Zombie> {
public:
  static const ZombieDefinition DEFINITION;

  static constexpr int NUM_FOLLOWERS = 3;

  bool IsBobsledTeamWithSled() const override;
  // 0 for the leader, the place among the followers for the others, and -1 without a sled
  int GetPosition() const;
  bool CanBeChilled() const override;
  void Sync(SaveContext &theContext) override;
  void OnHelmLost() override;
  void OnAddedToBoard() override;
  void DrawBody(Sexy::Graphics *theGraphics, const ZombieDrawPosition &theDrawPos, Reanimation *theBodyReanim, int theRenderGroup) override;

protected:
  void Setup(ZombieSetup &theSetup) override;
  void UpdateBehavior() override;
  void OnDeath() override;
  void OnBurned() override;
  bool IsOutOfReach() override;
  bool CanBeHitOffScreen() const override;

private:
  struct SledParts {
    bool mFront = false;
    bool mBack = false;
  };

  std::array<ZombieID, NUM_FOLLOWERS> mFollowerIDs{};

  // Null if there is none
  Bobsled *GetRelated() const;
  Bobsled *GetFollower(int theIndex) const;
  // Who is at the front of the sled, null without one
  Bobsled *GetLeader();
  Bobsled *GetLeaderOfTeam();
  void Crash();
  SledParts GetPartsToDraw(bool theBeforeZombie);
  static void DrawParts(Sexy::Graphics *theGraphics, SledParts theParts, int theDamageStatus, float theOffsetX, float theOffsetY);
  void DrawSled(Sexy::Graphics *theGraphics, const ZombieDrawPosition &theDrawPos, bool theBeforeZombie);
};
} // namespace Zombies
