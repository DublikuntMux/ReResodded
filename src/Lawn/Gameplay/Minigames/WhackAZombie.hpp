#pragma once

#include "Gameplay/Minigames/Minigame.hpp"

// Zombies come out of graves and have to be hit with a hammer
class WhackAZombie : public Minigame {
public:
  using Minigame::Minigame;

  void StartLevel() override;
  void Update() override;
  bool MouseDown(int x, int y, int theClickCount, HitResult *theHitResult) override;
  void ClearCursor() override;
  bool UpdateZombieSpawning() override;

  /// @brief Place graves for the Whack-a-Zombie challenge mode
  /// @param theGraveCount Number of graves to place
  void PlaceGraves(int theGraveCount);

private:
  /// @brief Handle mouse down for Whack-a-Zombie challenge
  /// @param theX The screen X coordinate
  /// @param theY The screen Y coordinate
  void Whack(int theX, int theY);

  /// @brief Handle zombie spawning logic for the Whack-a-Zombie challenge
  void SpawnZombies();
};
