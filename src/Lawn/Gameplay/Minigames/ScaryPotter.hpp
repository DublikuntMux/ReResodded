#pragma once

#include <span>
#include <string>

#include "Common/ConstEnums.hpp"
#include "Gameplay/Minigames/Minigame.hpp"
#include "Objects/PlantType.hpp"
#include "Objects/ZombieType.hpp"

class GridItem;

inline constexpr int MAX_SCARY_POTS = 54;
struct ScaryPotterLayout;
struct TodWeightedGridArray;

// Vasebreaker: pots to break, with plants and zombies in them
class ScaryPotter : public Minigame {
public:
  int mPots = 0;
  int mMalletGridX = 0;
  int mMalletGridY = 0;
  ReanimationID mMalletReanimID = ReanimationID::REANIMATIONID_NULL;

  using Minigame::Minigame;

  void InitLevel() override;
  void StartLevel() override;
  void Update() override;
  bool MouseDown(int x, int y, int theClickCount, HitResult *theHitResult) override;
  std::string GetGameOverMessage() override;
  void StartNextStage() override;

  void PlacePot(ScaryPotType theScaryPotType, ZombieType theZombieType, SeedType theSeedType, int theCount, std::span<TodWeightedGridArray> theGridArray);

  /// @brief Change the type of existing scary pots (e.g., reveal leaf/zombie pots)
  /// @param thePotType The new pot state to apply
  /// @param theCount The number of pots to change
  void ChangePotType(GridItemState thePotType, int theCount);

  /// @brief Populate the board with scary pots for the current stage
  void Populate();

  /// @brief Check if all scary pots have been cleared and no zombies remain
  /// @return True if the Scary Potter challenge is complete, false otherwise
  bool IsCompleted();

  /// @brief Trigger the mallet animation to open a scary pot
  /// @param theScaryPot The pot grid item to open
  void MalletPot(GridItem *theScaryPot);

  /// @brief Count the number of remaining scary pots on the board
  /// @return The number of scary pots currently on the board
  int CountPots();

  /// @brief Get the sun count stored inside a scary pot
  /// @param theScaryPot The scary pot grid item
  /// @return The number of suns inside the pot
  static int CountSunInPot(const GridItem *theScaryPot);

  /// @brief Open a scary pot and spawn its contents (seed, zombie, or sun)
  /// @param theScaryPot The scary pot grid item to open
  void OpenPot(GridItem *theScaryPot);

  /// @brief Explode all scary pots in a 1-tile radius (Jack-in-the-Box effect)
  /// @param thePosX The screen X coordinate of the explosion
  /// @param thePosY The screen Y coordinate of the explosion
  void JackExplode(int thePosX, int thePosY);

  /// @brief Advance Crazy Dave dialog text during Scary Potter levels
  void AdvanceCrazyDaveDialog();

  void Sync(SaveContext &theContext);

private:
  void PlaceEndlessLayout();
  void PlaceLayout(const ScaryPotterLayout &theLayout);
};
