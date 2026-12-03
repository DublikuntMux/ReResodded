#pragma once

#include <string>

#include "Common/ConstEnums.hpp"
#include "Gameplay/Minigames/Minigame.hpp"
#include "SexyAppFramework/Rect.hpp"

inline constexpr int SLOT_MACHINE_WINNING_SCORE = 2000;

// The seeds come from a slot machine
class SlotMachine : public Minigame {
public:
  int mRollCount = 0;
  ReanimationID mHandleReanimID = ReanimationID::REANIMATIONID_NULL;

  explicit SlotMachine(Challenge &theChallenge);

  void StartLevel() override;
  void Update() override;
  void DrawBackdrop(Sexy::Graphics *g) override;
  bool MouseDown(int x, int y, int theClickCount, HitResult *theHitResult) override;
  bool UpdateToolTip(int theX, int theY) override;
  std::string GetProgressText() override;

  /// @brief Get the screen rectangle for the slot machine handle
  /// @return The rectangle covering the slot machine handle
  Sexy::Rect GetHandleRect();

  void Sync(SaveContext &theContext);

private:
  void FinishSpin();
};
