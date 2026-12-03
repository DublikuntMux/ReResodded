#pragma once

#include "Common/ConstEnums.hpp"

class Zombie;
class SaveContext;

class ZombieArmor {
public:
  int mShieldJustGotShotCounter = 0;
  int mShieldRecoilCounter = 0;
  HelmType mHelmType = HelmType::HELMTYPE_NONE;
  int mHelmHealth = 0;
  int mHelmMaxHealth = 0;
  ShieldType mShieldType = ShieldType::SHIELDTYPE_NONE;
  int mShieldHealth = 0;
  int mShieldMaxHealth = 0;
  int mFlyingHealth = 0;
  int mFlyingMaxHealth = 0;

  void UpdateHitEffects();
  float GetShieldHitOffset() const;
  void Sync(SaveContext &theContext);

  /// @brief Returns the damage index for the Zombie's helmet
  /// @return Integer index representing the current helmet damage state
  int GetHelmDamageIndex() const;
  /// @brief Returns the damage index for the Zombie's shield
  /// @return Integer index representing the current shield damage state
  int GetShieldDamageIndex() const;
  /// @brief Applies damage to a flying Zombie
  /// @param theDamage Amount of damage to apply
  /// @param theDamageFlags Bitmask of damage type flags
  /// @return Remaining damage after applying to the flying state
  int TakeFlyingDamage(Zombie &theZombie, int theDamage, unsigned int theDamageFlags);
  /// @brief Applies damage to the Zombie's shield
  /// @param theDamage Amount of damage to apply
  /// @param theDamageFlags Bitmask of damage type flags
  /// @return Remaining damage after the shield absorbs what it can
  int TakeShieldDamage(Zombie &theZombie, int theDamage, unsigned int theDamageFlags);
  /// @brief Applies damage to the Zombie's helmet
  /// @param theDamage Amount of damage to apply
  /// @param theDamageFlags Bitmask of damage type flags
  /// @return Remaining damage after the helmet absorbs what it can
  int TakeHelmDamage(Zombie &theZombie, int theDamage, unsigned int theDamageFlags);
  /// @brief Attaches a shield to this Zombie and sets up the associated Reanimation
  void AttachShield(Zombie &theZombie) const;
  /// @brief Detaches and removes the Zombie's shield
  void DetachShield(Zombie &theZombie);
  /// @brief Shows or hides the door-holding arm tracks on this Zombie
  /// @param theShow True to show the door arms, false to hide them
  static void ShowDoorArms(Zombie &theZombie, bool theShow);
  /// @brief Detaches and drops the Zombie's helmet
  /// @param theDamageFlags Bitmask of damage type flags that caused the helm loss
  void DropHelm(Zombie &theZombie, unsigned int theDamageFlags);
  /// @brief Detaches and drops the Zombie's shield
  /// @param theDamageFlags Bitmask of damage type flags that caused the shield loss
  void DropShield(Zombie &theZombie, unsigned int theDamageFlags);
};
