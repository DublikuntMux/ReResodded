#pragma once

#include "Gameplay/Minigames/Minigame.hpp"

class GridItem;

inline constexpr int MAX_PORTALS = 4;

// Portals lead zombies and projectiles to other places of the lawn
class PortalCombat : public Minigame {
public:
  using Minigame::Minigame;

  void StartLevel() override;
  void Update() override;

  /// @brief Update a portal's entity teleportation logic
  /// @param thePortal The portal grid item to update
  void UpdatePortal(GridItem *thePortal);

  GridItem *GetOtherPortal(GridItem *thePortal);

  GridItem *GetPortalAt(int theGridX, int theGridY);

  /// @brief Relocate a random portal to a new valid position
  void MoveAPortal();

  /// @brief Calculate zombie spawn weight for a row in Portal Combat
  /// @param theGridY The row to calculate weight for
  /// @return The spawn weight multiplier for this row
  float GetRowSpawnWeight(int theGridY);

  GridItem *GetPortalToLeft(int theGridX, int theGridY);

  /// @brief Calculate the distance from a row to the nearest lawn mower through portals
  /// @param theGridY The row to measure from
  /// @return The portal traversal distance to the mower
  int GetDistanceToMower(int theGridY);

  GridItem *GetPortalToRight(int theGridX, int theGridY);

  GridItem *GetPortalLeftRight(int theGridX, int theGridY, bool theToLeft = true);

  /// @brief Check if a plant can target a zombie through the portal system
  /// @param thePlant The plant attempting to target
  /// @param theZombie The zombie being targeted
  /// @return True if the zombie is within the plant's portal-augmented range
  bool CanTargetZombieWithPortals(Plant *thePlant, Zombie *theZombie);
};
