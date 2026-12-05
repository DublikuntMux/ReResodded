#pragma once

#include "Objects/CoinType.hpp"
#include "Objects/PlantType.hpp"

class Board;
class SaveContext;

namespace Sexy {
class Graphics;
}

class BoardBank {
public:
  explicit BoardBank(Board &theBoard) : mBoard(theBoard) {
  }

  int mSunCountDown = 0;
  int mNumSunsFallen = 0;
  int mSunMoney = 0;
  int mOutOfMoneyCounter = 0;
  int mCoinBankFadeCount = 0;
  bool mDroppedFirstCoin = false;

  /// @return Total value of the Sun that is being collected
  int CountSunBeingCollected();
  void AddSunMoney(int theAmount);
  /// @brief Try to take an amount of Sun from the Bank
  /// @param theAmount The amount of Sun to get
  /// @return True if there is enough Sun, false otherwise
  bool TakeSunMoney(int theAmount);
  /// @brief Can we take an amount of Sun from the Bank
  /// @param theAmount The amount of Sun to get
  /// @return True if there is enough Sun, false otherwise
  bool CanTakeSunMoney(int theAmount);
  /// @brief Update the natural sun spawning
  void UpdateSunSpawning();
  void UpdateSunWarning();
  void UpdateCoinBank();
  /// @brief Draw the CoinBank
  /// @param g Graphics object
  void DrawUICoinBank(Sexy::Graphics *g);
  /// @brief Show the CoinBank for a time duration
  /// @param theDuration The amount of time to keep the CoinBank on screen
  void ShowCoinBank(int theDuration = 1000);
  /// @brief Try to drop a loot piece
  /// @param thePosX World-Space X coordinate
  /// @param thePosY World-Space Y coordinate
  /// @param theDropFactor Rarity multiplier, higher values make drops rarer
  void DropLootPiece(int thePosX, int thePosY, int theDropFactor);
  /// @return True if we can drop loot, false otherwise
  bool CanDropLoot() const;
  /// @return Total value of the Coins that are being collected
  int CountCoinsBeingCollected();
  /// @return The SeedType's Cost
  /// @param theSeedType The SeedType to check
  /// @param theSeedType The theImitaterType to check incase theSeedType == SeedType::Of<Plants::Imitater>()
  int GetCurrentPlantCost(SeedType theSeedType, SeedType theImitaterType);
  /// @brief Does the Plant's price increase dynamically
  /// @param theSeedType The SeedType to check
  /// @return True if the Plant's price increase, false otherwise
  bool PlantUsesAcceleratedPricing(SeedType theSeedType) const;
  /// @return Amount of Coin Objects of a type
  /// @param CoinType The CoinType to count
  int CountCoinByType(CoinType theCoinType);
  int GetStartingSunMoney() const;
  void Sync(SaveContext &theContext);

private:
  Board &mBoard;
  bool DropUnlockPresent(int thePosX, int thePosY);
  CoinType PickLootCoinType(int theDropHit, int theDropFactor) const;
};
