#pragma once

#include <string>

#include "Gameplay/Minigames/Minigame.hpp"

class GridItem;

inline constexpr int MAX_SQUIRRELS = 7;

// Squirrels hide behind wall-nuts and have to be found
class Squirrel : public Minigame {
public:
  using Minigame::Minigame;

  void StartLevel() override;
  void Update() override;
  std::string GetProgressText() override;

  /// @brief Count the number of uncought squirrels remaining
  /// @return The number of squirrels still not caught or turned zombie
  int CountUncaught();

  /// @brief Handle squirrel chewing animation and plant damage
  /// @param theSquirrel The squirrel grid item
  void Chew(GridItem *theSquirrel);

  /// @brief Make a squirrel peek out from its hiding position
  /// @param theSquirrel The squirrel grid item
  static void Peek(GridItem *theSquirrel);

  /// @brief Handle squirrel found event (turn zombie or run away)
  /// @param theSquirrel The squirrel grid item that was found
  void Found(GridItem *theSquirrel);

  /// @brief Update a single squirrel (timers, state transitions)
  /// @param theSquirrel The squirrel grid item to update
  void UpdateOne(GridItem *theSquirrel);
};
