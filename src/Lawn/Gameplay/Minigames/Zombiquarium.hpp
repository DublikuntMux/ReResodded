#pragma once

#include <string>

#include "Gameplay/Minigames/Minigame.hpp"

class SeedPacket;

inline constexpr int ZOMBIQUARIUM_WINNING_SCORE = 1000;

// Zombies in an aquarium drop sun as long as they are fed
class Zombiquarium : public Minigame {
public:
  using Minigame::Minigame;

  void StartLevel() override;
  void Update() override;
  bool MouseDown(int x, int y, int theClickCount, HitResult *theHitResult) override;
  std::string GetProgressText() override;
  std::string GetGameOverMessage() override;
  void LevelAwardSpawned(Coin *theAward) override;

  Zombie *SpawnSnorkle();

  /// @brief Handle seed packet clicks in Zombiquarium mode (buy snorkel or trophy)
  /// @param theSeedPacket The seed packet that was clicked
  void PacketClicked(SeedPacket *theSeedPacket);

private:
  /// @brief Drop a brain item at the given screen position for Zombiquarium
  /// @param x The screen X coordinate
  /// @param y The screen Y coordinate
  void DropBrain(int x, int y);

  /// @brief Handle mouse down in Zombiquarium mode (drop brain or feed zombie)
  /// @param x The screen X coordinate
  /// @param y The screen Y coordinate
  /// @param theClickCount The number of clicks
  void FeedAt(int x, int y, int theClickCount);
};
