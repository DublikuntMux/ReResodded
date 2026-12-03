#pragma once

#include "Gameplay/Minigames/Minigame.hpp"

inline constexpr int STORM_FLASH_TIME = 150;

// Rain, the storm of Dark Stormy Night and the seeds of It's Raining Seeds
class Weather : public Minigame {
public:
  int mRainCounter = 0;

  using Minigame::Minigame;

  void InitLevel() override;
  void StartLevel() override;
  void Update() override;

  /// @brief Update the stormy night challenge (lightning flashes and rain)
  void UpdateStorm();

  /// @brief Draw weather effects (rain and storm)
  /// @param g The graphics context to draw with
  void Draw(Sexy::Graphics *g);

  /// @brief Update rain splash effects for Raining Seeds/Stormy Night
  void UpdateRain();

  void Sync(SaveContext &theContext);

private:
  /// @brief Draw a storm flash effect overlay
  /// @param g The graphics context to draw with
  /// @param theTime The current flash timer value
  /// @param theMaxAmount The maximum flash intensity
  void DrawStormFlash(Sexy::Graphics *g, int theTime, int theMaxAmount);

  /// @brief Draw the rain effect overlay
  /// @param g The graphics context to draw with
  void DrawRain(Sexy::Graphics *g);

  /// @brief Draw the stormy night overlay effect
  /// @param g The graphics context to draw with
  void DrawStorm(Sexy::Graphics *g);
};
