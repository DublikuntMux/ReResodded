#pragma once

class Zombie;
class SaveContext;
class ZombieDrawPosition;
namespace Sexy {
class Graphics;
}
class ZombieStatus {
public:
  int mChilledCounter = 0;
  int mButteredCounter = 0;
  int mIceTrapCounter = 0;
  bool mMindControlled = false;

  void Update(Zombie &theZombie);
  void Sync(SaveContext &theContext);

  /// @brief Apply the chill effect onto the Zombie
  /// @param theIsIceTrap Should the Zombie freeze in place
  void ApplyChill(Zombie &theZombie, bool theIsIceTrap);
  /// @brief Draw the Zombie's Ice Trap
  /// @param theGraphics Graphics object
  /// @param theDrawPos Offsets for the limbs
  /// @brief theFront Should it draw top version
  static void DrawIceTrap(Zombie &theZombie, Sexy::Graphics *theGraphics, const ZombieDrawPosition &theDrawPos, bool theFront);
  /// @brief Damage the Zombie and apply an IceTrap
  void HitIceTrap(Zombie &theZombie);
  /// @brief Puts the Zombie into a mind-controlled state, switching its allegiance
  void StartMindControlled(Zombie &theZombie);
  /// @brief Checks whether the Zombie is currently moving at the reduced chilled speed
  /// @return True if moving at chilled speed, false otherwise
  bool IsMovingAtChilledSpeed(Zombie &theZombie) const;
  /// @brief Draws the butter immobilization effect on the Zombie
  /// @param theGraphics Graphics context to draw to
  /// @param theDrawPos The position data used to place the effect on screen
  static void DrawButter(Zombie &theZombie, Sexy::Graphics *theGraphics, const ZombieDrawPosition &theDrawPos);
  /// @brief Checks whether the Zombie is currently immobilized (eg by butter or ice)
  /// @return True if the Zombie cannot move, false otherwise
  bool IsImmobilized() const;
  /// @brief Applies the butter effect to this Zombie, immobilizing it
  void ApplyButter(Zombie &theZombie);
  /// @brief Removes any ice trap placed on or near this Zombie
  void RemoveIceTrap(Zombie &theZombie);
  /// @brief Checks whether this Zombie can be frozen
  /// @return True if the Zombie is susceptible to freezing, false otherwise
  bool CanBeFrozen(Zombie &theZombie) const;
  /// @brief Checks whether this Zombie can be chilled (slowed)
  /// @return True if the Zombie can be chilled, false otherwise
  bool CanBeChilled(Zombie &theZombie) const;
  /// @brief Removes all cold/chill/freeze effects currently applied to this Zombie
  void RemoveColdEffects(Zombie &theZombie);
  /// @brief Removes the butter immobilization effect from this Zombie
  static void RemoveButter(Zombie &theZombie);
};
