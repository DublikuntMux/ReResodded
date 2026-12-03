#pragma once

#include <string>

#include "Gameplay/Minigames/Minigame.hpp"

// All the sun is there from the start, for a defense that has to last five flags
class LastStand : public Minigame {
public:
  using Minigame::Minigame;

  void StartLevel() override;
  void Update() override;
  bool UpdateZombieSpawning() override;
  void StoreButtonClicked() override;
  std::string GetGameOverMessage() override;
  void StartNextStage() override;

  /// @brief Handle Last Stand stage completion (reset plants, show message)
  void CompletedStage();
};
