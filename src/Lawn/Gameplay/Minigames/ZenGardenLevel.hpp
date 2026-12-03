#pragma once

#include "Common/ConstEnums.hpp"
#include "Gameplay/Minigames/Minigame.hpp"

// The level in which the Zen Garden is tended
class ZenGardenLevel : public Minigame {
public:
  using Minigame::Minigame;

  void InitLevel() override;
  void DrawBackdrop(Sexy::Graphics *g) override;
  bool MouseMove(int x, int y) override;
  void Leave() override;
  void UseTool(int x, int y, CursorType theCursorType) override;
  void GotoNextGarden() override;
  void StoreButtonClicked() override;
};
