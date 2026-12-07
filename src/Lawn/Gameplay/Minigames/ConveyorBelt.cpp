#include "Gameplay/Minigames/ConveyorBelt.hpp"

#include <span>
#include <vector>

#include "Common/ConstEnums.hpp"
#include "Gameplay/Board.hpp"
#include "Gameplay/Challenge.hpp"
#include "Gameplay/GameModes.hpp"
#include "LawnApp.hpp"
#include "Objects/PlantType.hpp"
#include "Objects/SeedPacket.hpp"
#include "Objects/Zombies/AllZombies.hpp"
#include "TodLib/TodCommon.hpp"

using namespace Sexy;

void ConveyorBelt::Update() {
  if (mBoard->mCompletion.HasLevelAwardDropped()) {
    return;
  }

  mBoard->mSeedBank->UpdateConveyorBelt();
  mCounter--;
  if (mCounter > 0) {
    return;
  }

  mCounter = GetDelay();

  std::span<const ConveyorSeed> const aSeeds = mApp->GetLevelDefinition().mConveyorSeeds;
  if (aSeeds.empty()) {
    return;
  }

  std::vector<TodWeightedItem<SeedType>> aSeedPicks;
  for (const ConveyorSeed &aSeed : aSeeds) {
    int const aWeight = GetSeedWeight(aSeed.mSeedType, aSeed.mWeight, aSeeds.size() > 2);
    aSeedPicks.push_back({aSeed.mSeedType, aWeight});
  }

  SeedType const aSeedType = TodPickFromWeightedArray(std::span(aSeedPicks));
  mBoard->mSeedBank->AddSeed(aSeedType);
  mLastSeedType = aSeedType;
}

// @return How long until the next seed comes down the belt
int ConveyorBelt::GetDelay() {
  int const aNumSeedsOnConveyor = mBoard->mSeedBank->GetNumSeedsOnConveyorBelt();
  int aBaseDelay = 400;
  if (aNumSeedsOnConveyor > 8) {
    aBaseDelay = 1000;
  } else if (aNumSeedsOnConveyor > 6) {
    aBaseDelay = 500;
  } else if (aNumSeedsOnConveyor > 4) {
    aBaseDelay = 425;
  }
  return static_cast<int>(mApp->GetLevelDefinition().mConveyorDelayMultiplier * aBaseDelay);
}

// Adjusts how likely a seed is for what is already on the lawn and the belt.
int ConveyorBelt::GetSeedWeight(SeedType theSeedType, int theBaseWeight, bool theAvoidRepeats) {
  int aWeight = theBaseWeight;
  int const aCountInBank = mBoard->mSeedBank->CountOfTypeOnConveyorBelt(theSeedType);
  int const aTotalCount = mBoard->CountPlantByType(theSeedType) + aCountInBank;

  if (theSeedType == SeedType::Of<Plants::GraveBuster>()) {
    if (mBoard->mGrid.GetGraveStonesCount() <= aTotalCount) {
      return 0;
    }
  } else if (theSeedType == SeedType::Of<Plants::LilyPad>()) {
    aWeight = TodAnimateCurve(0, 18, aTotalCount, aWeight, 1, TodCurves::CURVE_LINEAR);
  } else if (theSeedType == SeedType::Of<Plants::FlowerPot>()) {
    aWeight = TodAnimateCurve(0, mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_COLUMN ? 45 : 35, aTotalCount,
                              aWeight, 1, TodCurves::CURVE_LINEAR);
  }

  if (mApp->IsFinalBossLevel()) {
    if (theSeedType == SeedType::Of<Plants::MelonPult>() || theSeedType == SeedType::Of<Plants::KernelPult>() || theSeedType == SeedType::Of<Plants::CabbagePult>()) {
      int const aEmptyPots = mBoard->mGrid.CountEmptyPotsOrLilies(SeedType::Of<Plants::FlowerPot>());
      if (aEmptyPots <= 2) {
        aWeight /= 5;
      } else if (aEmptyPots <= 5) {
        aWeight /= 3;
      }
    }

    Zombies::Boss const *aBossZombie = mBoard->GetBossZombie();
    if (theSeedType == SeedType::Of<Plants::FlowerPot>() && aBossZombie && aBossZombie->mZombiePhase == ZombiePhase::PHASE_BOSS_DROP_RV) {
      aWeight = 500;
    }
  }

  if (mApp->HasTrait(GameModeTraits::ZOMBIE_MUTINY)) {
    if (theSeedType == SeedType::Of<Plants::HypnoShroom>() && aCountInBank == 0 &&
        mBoard->CountPlantByType(SeedType::Of<Plants::HypnoShroom>()) < 2) {
      aWeight *= 3;
    } else if (theSeedType == SeedType::Of<Plants::FlowerPot>() &&
               mBoard->mGrid.CountEmptyPotsOrLilies(SeedType::Of<Plants::FlowerPot>()) <= 2) {
      aWeight *= 2;
    } else if (theSeedType == SeedType::Of<Plants::MagnetShroom>() && aTotalCount >= 4) {
      aWeight = 1;
    } else if (theSeedType == SeedType::Of<Plants::Garlic>() && aTotalCount >= 6) {
      aWeight = 2;
    } else if (theSeedType == SeedType::Of<Plants::DoomShroom>() && aCountInBank >= 1) {
      return 0;
    }
  }

  if (theAvoidRepeats) {
    if (aCountInBank >= 4) {
      aWeight = 1;
    } else if (aCountInBank >= 3) {
      aWeight = 5;
    } else if (theSeedType == mLastSeedType) {
      aWeight /= 2;
    }
  }
  return aWeight;
}

void ConveyorBelt::InitLevel() {
  const std::span<const SeedType> aFirstSeeds = mApp->GetLevelDefinition().mFirstConveyorSeeds;
  if (aFirstSeeds.empty()) {
    return;
  }

  for (SeedType const aSeedType : aFirstSeeds) {
    mBoard->mSeedBank->AddSeed(aSeedType);
  }
  mCounter = 1000;
}

void ConveyorBelt::StartLevel() {
  const int aCountDown = mApp->GetLevelDefinition().mConveyorCountDown;
  if (aCountDown > 0) {
    mCounter = aCountDown;
  }
}
