#pragma once

#include "Objects/PlantType.hpp"

class Board;
class SaveContext;

class BoardStats {
public:
  explicit BoardStats(Board &theBoard) : mBoard(theBoard) {
  }

  bool mKilledYeti = false;
  int mTriggeredLawnMowers = 0;
  int mPlayTimeActiveLevel = 0;
  int mPlayTimeInactiveLevel = 0;
  int mMaxSunPlants = 0;
  int mGravesCleared = 0;
  int mPlantsEaten = 0;
  int mPlantsShoveled = 0;
  int mPlantsPlaced = 0;
  int mCoinsCollected = 0;
  int mDiamondsCollected = 0;
  int mPottedPlantsCollected = 0;
  int mChocolateCollected = 0;
  int mPennyPincherStreak = 0;
  bool mDontPeaUsedPeashooter = false;
  bool mGroundedUsedCatapult = false;
  bool mGoodMorningUsedNonFungus = false;
  bool mNoFungusUsedFungus = false;
  int mGargantuarsKillsByCornCob = 0;

  void TrackPlantForAchievements(SeedType theSeedType);
  void TrackPlantAdded();
  void GiveLevelAchievements();
  void Sync(SaveContext &theContext);

private:
  Board &mBoard;
};
