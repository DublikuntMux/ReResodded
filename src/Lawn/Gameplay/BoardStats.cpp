#include "Gameplay/BoardStats.hpp"

#include <algorithm>

#include "Common/ConstEnums.hpp"
#include "Gameplay/Board.hpp"
#include "Gameplay/GameModes.hpp"
#include "LawnApp.hpp"
#include "Objects/PlantType.hpp"
#include "Save/SaveContext.hpp"
#include "System/Achievements.hpp"

using namespace Sexy;

void BoardStats::TrackPlantForAchievements(SeedType theSeedType) {
  if ((mBoard.mScenery.StageHasPool() && !mBoard.mScenery.StageIsNight()) && (theSeedType == SeedType::Of<Plants::Peashooter>() || theSeedType == SeedType::Of<Plants::Repeater>() ||
                                                                              theSeedType == SeedType::Of<Plants::Threepeater>() || theSeedType == SeedType::Of<Plants::GatlingPea>() ||
                                                                              theSeedType == SeedType::Of<Plants::SnowPea>() || theSeedType == SeedType::Of<Plants::SplitPea>())) {
    mDontPeaUsedPeashooter = true;
  }

  if ((mBoard.mScenery.StageHasRoof() && !mBoard.mScenery.StageIsNight()) && (theSeedType == SeedType::Of<Plants::CabbagePult>() || theSeedType == SeedType::Of<Plants::KernelPult>() ||
                                                                              theSeedType == SeedType::Of<Plants::MelonPult>() || theSeedType == SeedType::Of<Plants::WinterMelon>())) {
    mGroundedUsedCatapult = true;
  }

  bool const aIsMushroom = (theSeedType == SeedType::Of<Plants::PuffShroom>() || theSeedType == SeedType::Of<Plants::SunShroom>() ||
                            theSeedType == SeedType::Of<Plants::FumeShroom>() || theSeedType == SeedType::Of<Plants::HypnoShroom>() ||
                            theSeedType == SeedType::Of<Plants::ScaredyShroom>() || theSeedType == SeedType::Of<Plants::IceShroom>() ||
                            theSeedType == SeedType::Of<Plants::DoomShroom>() || theSeedType == SeedType::Of<Plants::SeaShroom>() ||
                            theSeedType == SeedType::Of<Plants::GloomShroom>() || theSeedType == SeedType::Of<Plants::MagnetShroom>());

  if ((!mBoard.mScenery.StageIsNight() && !mBoard.mScenery.StageHasPool() && !mBoard.mScenery.StageHasRoof()) && (!aIsMushroom && theSeedType != SeedType::Of<Plants::CoffeeBean>())) {
    mGoodMorningUsedNonFungus = true;
  }

  if ((mBoard.mScenery.StageIsNight() && !mBoard.mScenery.StageHasPool() && !mBoard.mScenery.StageHasRoof()) && aIsMushroom) {
    mNoFungusUsedFungus = true;
  }
}

void BoardStats::TrackPlantAdded() {
  mPlantsPlaced++;

  int const aSunPlantsCount = mBoard.CountPlantByType(SeedType::Of<Plants::SunShroom>()) + mBoard.CountPlantByType(SeedType::Of<Plants::Sunflower>());
  mMaxSunPlants = std::max(aSunPlantsCount, mMaxSunPlants);
}

void BoardStats::Sync(SaveContext &theContext) {
  SYNC(mKilledYeti);
  SYNC(mTriggeredLawnMowers);
  SYNC(mPlayTimeActiveLevel);
  SYNC(mPlayTimeInactiveLevel);
  SYNC(mMaxSunPlants);
  SYNC(mGravesCleared);
  SYNC(mPlantsEaten);
  SYNC(mPlantsShoveled);
  SYNC(mCoinsCollected);
  SYNC(mDiamondsCollected);
  SYNC(mPottedPlantsCollected);
  SYNC(mChocolateCollected);
  SYNC(mPlantsPlaced);
  SYNC(mPennyPincherStreak);
  SYNC(mDontPeaUsedPeashooter);
  SYNC(mGroundedUsedCatapult);
  SYNC(mGoodMorningUsedNonFungus);
  SYNC(mNoFungusUsedFungus);
  SYNC(mGargantuarsKillsByCornCob);
}

void BoardStats::GiveLevelAchievements() {
  if (mPlantsPlaced <= 0 || mBoard.mApp->HasTrait(GameModeTraits::BUNGEE_BLITZ | GameModeTraits::NO_SEED_BANK)) {
    return;
  }

  if (mBoard.mScenery.StageHasPool() && !mBoard.mScenery.StageIsNight() && !mDontPeaUsedPeashooter) {
    mBoard.mApp->mAchievements->GiveAchievement(AchievementID::ACHIEVEMENT_DONT_PEA);
  }
  if (mBoard.mScenery.StageHasRoof() && !mBoard.HasConveyorBeltSeedBank() && !mGroundedUsedCatapult) {
    mBoard.mApp->mAchievements->GiveAchievement(AchievementID::ACHIEVEMENT_GROUNDED);
  }
  if (!mBoard.mScenery.StageIsNight() && !mBoard.mScenery.StageHasPool() && !mBoard.mScenery.StageHasRoof() &&
      !mGoodMorningUsedNonFungus) {
    mBoard.mApp->mAchievements->GiveAchievement(AchievementID::ACHIEVEMENT_GOOD_MORNING);
  }
  if (mBoard.mScenery.StageIsNight() && !mNoFungusUsedFungus) {
    mBoard.mApp->mAchievements->GiveAchievement(AchievementID::ACHIEVEMENT_NO_FUNGUS_AMONG_US);
  }
}
