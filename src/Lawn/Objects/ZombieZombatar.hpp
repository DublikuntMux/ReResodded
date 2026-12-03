#pragma once

#include "Common/ConstEnums.hpp"
#include "Save/PlayerInfo.hpp"

class Zombie;
class SaveContext;

class ZombieZombatar {
public:
  bool mHasSetupZombatar = false;
  Zombatar mZombatar{};
  ReanimationID mBaseHeadReanimID = ReanimationID::REANIMATIONID_NULL;
  ReanimationID mTidbitsReanimID = ReanimationID::REANIMATIONID_NULL;
  ReanimationID mAccessoriesReanimID = ReanimationID::REANIMATIONID_NULL;
  ReanimationID mFacialHairReanimID = ReanimationID::REANIMATIONID_NULL;
  ReanimationID mHairReanimID = ReanimationID::REANIMATIONID_NULL;
  ReanimationID mEyewearReanimID = ReanimationID::REANIMATIONID_NULL;
  ReanimationID mHatReanimID = ReanimationID::REANIMATIONID_NULL;

  void Sync(SaveContext &theContext);

  /// @brief Setup the Zombatar accessories
  void SetupZombatar(Zombie &theZombie);
  /// @brief Update the Zombatar accessories
  void UpdateZombatar(Zombie &theZombie, Zombatar &theZombatar);
  /// @brief Reset the Zombatar accessories
  void ResetZombatar(Zombie &theZombie) const;
  // Steps of DropHead.
  void RemoveZombatar(Zombie &theZombie);
  void ColorZombatarCosmetics(Zombie &theZombie) const;
};
