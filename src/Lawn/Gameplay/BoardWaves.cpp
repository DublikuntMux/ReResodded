#include "Gameplay/BoardWaves.hpp"

#include <algorithm>
#include <array>
#include <cstring>
#include <span>
#include <string>
#include <vector>

#include "Common/ConstEnums.hpp"
#include "Common/GameConstants.hpp"
#include "Common/ObjectType.hpp"
#include "Common/Resources.hpp"
#include "Gameplay/AdventureLevels.hpp"
#include "Gameplay/Board.hpp"
#include "Gameplay/Challenge.hpp"
#include "Gameplay/Cutscene.hpp"
#include "Gameplay/GameModes.hpp"
#include "Gameplay/LawnGridSize.hpp"
#include "LawnApp.hpp"
#include "Objects/ZombieDefinition.hpp"
#include "Objects/ZombieType.hpp"
#include "Objects/Zombies/AllZombies.hpp"
#include "Save/SaveContext.hpp"
#include "SexyAppFramework/Common.hpp"
#include "SexyAppFramework/Graphics.hpp"
#include "SexyAppFramework/Image.hpp"
#include "SexyAppFramework/Rect.hpp"
#include "System/Music.hpp"
#include "TodLib/Reanimator.hpp"
#include "TodLib/TodCommon.hpp"
#include "TodLib/TodDebug.hpp"

using namespace Sexy;

namespace {
constexpr int MAX_POOL_GRID_SIZE = 10;
} // namespace

int BoardWaves::GetNumWavesPerFlag() const {
  return (mBoard.mApp->IsFirstTimeAdventureMode() && mNumWaves > 0 && mNumWaves < 10) ? mNumWaves : 10;
}

bool BoardWaves::IsFlagWave(int theWaveNumber) const {
  if (mBoard.mApp->IsFirstTimeAdventureMode() && mBoard.mLevel == 1) {
    return false;
  }

  int const aWavesPerFlag = GetNumWavesPerFlag();
  return theWaveNumber % aWavesPerFlag == aWavesPerFlag - 1;
}

/// @brief memset the ZombiePicker to 0 for the next wave
/// @param theZombiePicker The picker we want reset
void ZombiePickerInitForWave(ZombiePicker *theZombiePicker) {
  memset(theZombiePicker, 0, sizeof(ZombiePicker));
}

/// @brief Reset the ZombiePicker
/// @param theZombiePicker we want reset
void ZombiePickerInit(ZombiePicker *theZombiePicker) {
  ZombiePickerInitForWave(theZombiePicker);
  theZombiePicker->mAllWavesZombieTypeCount = {};
}

void BoardWaves::PutZombieInWave(ZombieType theZombieType, int theWaveNumber, ZombiePicker *theZombiePicker) {
  TOD_ASSERT(theWaveNumber < MAX_ZOMBIE_WAVES && theZombiePicker->mZombieCount < MAX_ZOMBIES_IN_WAVE);
  if (theWaveNumber < 0 || theWaveNumber >= MAX_ZOMBIE_WAVES || theZombiePicker->mZombieCount < 0 ||
      theZombiePicker->mZombieCount >= MAX_ZOMBIES_IN_WAVE || !theZombieType) {
    return;
  }

  mZombiesInWave[theWaveNumber][theZombiePicker->mZombieCount++] = theZombieType;
  if (theZombiePicker->mZombieCount < MAX_ZOMBIES_IN_WAVE) {
    mZombiesInWave[theWaveNumber][theZombiePicker->mZombieCount] = ZombieType();
  }
  theZombiePicker->mZombiePoints -= theZombieType->mZombieValue;
  theZombiePicker->mZombieTypeCount[theZombieType]++;
  theZombiePicker->mAllWavesZombieTypeCount[theZombieType]++;
}

void BoardWaves::PutInMissingZombies(int theWaveNumber, ZombiePicker *theZombiePicker) {
  for (ZombieType const aZombieType : ZombieType::All()) {
    if (theZombiePicker->mZombieTypeCount[aZombieType] <= 0 && aZombieType != ZombieType::Of<Zombies::Yeti>() &&
        CanZombieSpawnOnLevel(aZombieType, mBoard.mLevel)) {
      PutZombieInWave(aZombieType, theWaveNumber, theZombiePicker);
    }
  }
}

int BoardWaves::PickNumWaves() const {
  if (mBoard.mApp->IsAdventureMode()) {
    if (mBoard.mApp->IsWhackAZombieLevel()) {
      return 8;
    }

    int const aNumWaves = GetAdventureLevel(mBoard.mLevel).mNumWaves;
    if (mBoard.mApp->IsFirstTimeAdventureMode() || mBoard.mApp->IsMiniBossLevel()) {
      return aNumWaves;
    }

    return aNumWaves < 10 ? 20 : aNumWaves + 10;
  }

  return mBoard.mApp->GetLevelDefinition().mNumWaves;
}

// @return The points to spend on the wave's zombies, before any multiplier
int BoardWaves::GetBaseZombiePoints(int theWave) const {
  if (mBoard.mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_LAST_STAND) {
    return mBoard.mChallenge->mSurvivalStage * GetNumWavesPerSurvivalStage() + theWave + 11;
  }

  if (mBoard.mApp->IsSurvivalMode()) {
    return mBoard.mChallenge->mSurvivalStage * GetNumWavesPerSurvivalStage() + theWave + 1;
  }

  if (mBoard.mApp->IsAdventureMode() && mBoard.mApp->HasFinishedAdventure()) {
    return theWave + 1;
  }

  return std::max(theWave, 1);
}

int BoardWaves::GetZombiePointsMultiplier() const {
  return mBoard.mApp->GetLevelDefinition().mZombiePointsMultiplier;
}

bool BoardWaves::ShouldIntroduceZombieInWave(ZombieType theIntroZombieType, int theWave) const {
  bool const aIsFinalWave = theWave == mNumWaves - 1;
  if (!theIntroZombieType || theIntroZombieType == ZombieType::Of<Zombies::DuckyTube>()) {
    return false;
  }
  if (theIntroZombieType == ZombieType::Of<Zombies::Digger>() || theIntroZombieType == ZombieType::Of<Zombies::Balloon>()) {
    return theWave + 1 == 7 || aIsFinalWave;
  }
  if (theIntroZombieType == ZombieType::Of<Zombies::Yeti>()) {
    return theWave == mNumWaves / 2 && !mBoard.mApp->mSawYeti;
  }
  return theWave == mNumWaves / 2 || aIsFinalWave;
}

void BoardWaves::PutZombiesInWave(ZombieType theZombieType, int theCount, int theWave, ZombiePicker &theZombiePicker) {
  for (int i = 0; i < theCount; i++) {
    PutZombieInWave(theZombieType, theWave, &theZombiePicker);
  }
}

// Column Like You See 'Em: adds the groups of strong zombies.
void BoardWaves::PutColumnZombiesInWave(int theWave, ZombiePicker &theZombiePicker) {
  if (theWave % 10 == 5) {
    PutZombiesInWave(ZombieType::Of<Zombies::Ladder>(), 10, theWave, theZombiePicker);
  }
  if (theWave % 10 == 8) {
    PutZombiesInWave(ZombieType::Of<Zombies::JackInTheBox>(), 10, theWave, theZombiePicker);
  }
  if (theWave == 19) {
    PutZombiesInWave(ZombieType::Of<Zombies::Gargantuar>(), 3, theWave, theZombiePicker);
  }
  if (theWave == 29) {
    PutZombiesInWave(ZombieType::Of<Zombies::Gargantuar>(), 5, theWave, theZombiePicker);
  }
}

void BoardWaves::PickZombieWaves() {
  mNumWaves = PickNumWaves();

  ZombiePicker aZombiePicker{};
  ZombiePickerInit(&aZombiePicker);
  ZombieType const aIntroZombieType = GetIntroducedZombieType();
  TOD_ASSERT(mNumWaves <= MAX_ZOMBIE_WAVES);
  mNumWaves = ClampInt(mNumWaves, 0, MAX_ZOMBIE_WAVES);

  for (int aWave = 0; aWave < mNumWaves; aWave++) {
    PickZombieWave(aWave, aIntroZombieType, aZombiePicker);
  }
}

void BoardWaves::PickZombieWave(int theWave, ZombieType theIntroZombieType, ZombiePicker &theZombiePicker) {
  ZombiePickerInitForWave(&theZombiePicker);
  mZombiesInWave[theWave][0] = ZombieType();

  bool const aIsFlagWave = IsFlagWave(theWave);
  bool const aIsFinalWave = theWave == mNumWaves - 1;

  if (mBoard.mApp->IsBungeeBlitzLevel() && aIsFlagWave) {
    PutZombiesInWave(ZombieType::Of<Zombies::Bungee>(), 5, theWave, theZombiePicker);
    if (!aIsFinalWave) {
      return;
    }
  }

  int &aZombiePoints = theZombiePicker.mZombiePoints;
  aZombiePoints = GetBaseZombiePoints(theWave);
  if (aIsFlagWave) {
    int const aPlainZombiesNum = std::min(aZombiePoints, 8);
    aZombiePoints = aZombiePoints * 5 / 2;

    if (!mBoard.mApp->HasTrait(GameModeTraits::ZOMBOTANY)) {
      PutZombiesInWave(ZombieType::Of<Zombies::Normal>(), aPlainZombiesNum, theWave, theZombiePicker);
      PutZombieInWave(ZombieType::Of<Zombies::Flag>(), theWave, &theZombiePicker);
    }
  }
  aZombiePoints *= GetZombiePointsMultiplier();

  if (ShouldIntroduceZombieInWave(theIntroZombieType, theWave)) {
    PutZombieInWave(theIntroZombieType, theWave, &theZombiePicker);
  }

  if (mBoard.mLevel == 50 && aIsFinalWave) {
    PutZombieInWave(ZombieType::Of<Zombies::Gargantuar>(), theWave, &theZombiePicker);
  }

  if (mBoard.mApp->IsAdventureMode() && aIsFinalWave) {
    PutInMissingZombies(theWave, &theZombiePicker);
  }
  if (mBoard.mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_COLUMN) {
    PutColumnZombiesInWave(theWave, theZombiePicker);
  }

  while (aZombiePoints > 0 && theZombiePicker.mZombieCount < MAX_ZOMBIES_IN_WAVE) {
    ZombieType const aZombieType = PickZombieType(aZombiePoints, theWave, &theZombiePicker);
    PutZombieInWave(aZombieType, theWave, &theZombiePicker);
  }
}

// @brief Initiate the Zombie Waves for the destination level
void BoardWaves::InitZombieWavesForLevel(int theForLevel) {
  if (mBoard.mApp->IsWhackAZombieLevel() || (mBoard.mApp->IsWallnutBowlingLevel() && !mBoard.mApp->IsFirstTimeAdventureMode())) {
    mBoard.mChallenge->InitZombieWaves();
    return;
  }

  for (ZombieType const aZombieType : ZombieType::All()) {
    mZombieAllowed[aZombieType] = CanZombieSpawnOnLevel(aZombieType, theForLevel);
  }
}

// @return Is the current Zombie Wave distribution
bool BoardWaves::IsZombieWaveDistributionOk() {
  if (!mBoard.mApp->IsAdventureMode()) {
    return true;
  }

  TypeArray<Zombie, int> aZombieTypeCount = {0};
  const int aWaveCount = ClampInt(mNumWaves, 0, MAX_ZOMBIE_WAVES);
  for (int aWave = 0; aWave < aWaveCount; aWave++) {
    for (int aIndex = 0; aIndex < MAX_ZOMBIES_IN_WAVE; aIndex++) {
      ZombieType const aZombieType = mZombiesInWave[aWave][aIndex];
      if (aZombieType == ZombieType()) {
        break;
      }

      TOD_ASSERT(aZombieType);
      if (!aZombieType) {
        continue;
      }

      aZombieTypeCount[aZombieType]++;
    }
  }

  for (ZombieType const aZombieType : ZombieType::All()) {
    if (aZombieType != ZombieType::Of<Zombies::Yeti>() && CanZombieSpawnOnLevel(aZombieType, mBoard.mLevel) &&
        aZombieTypeCount[aZombieType] == 0) {
      TodTraceAndLog("[LawnProject] - Didn't spawn required zombie {}, level {}",
                     aZombieType->mZombieName, mBoard.mLevel);
      return false;
    }
  }
  return true;
}

//@brief Initiate the zombie waves
void BoardWaves::InitZombieWaves() {
  mZombieAllowed = {};
  if (mBoard.mApp->IsAdventureMode()) {
    InitZombieWavesForLevel(mBoard.mLevel);
  } else {
    mBoard.mChallenge->InitZombieWaves();
  }
  PickZombieWaves();
  TOD_ASSERT(IsZombieWaveDistributionOk());

  mCurrentWave = 0;
  mTotalSpawnedWaves = 0;
  mBoard.mApp->mSawYeti = false;
  if (mBoard.mApp->IsFirstTimeAdventureMode() && mBoard.mLevel == 2) {
    mZombieCountDown = ZOMBIE_COUNTDOWN * 2;
  } else if (mBoard.mApp->IsSurvivalMode() && mBoard.mChallenge->mSurvivalStage > 0) {
    mZombieCountDown = ZOMBIE_COUNTDOWN_RANGE;
  } else {
    mZombieCountDown = ZOMBIE_COUNTDOWN_FIRST_WAVE;
  }

  mZombieHealthWaveStart = 0;
  mLastBungeeWave = 0;
  mProgressMeterWidth = 0;
  mHugeWaveCountDown = 0;
  mBoard.mCompletion.mLevelAwardSpawned = false;
  mZombieCountDownStart = mZombieCountDown;
  mZombieHealthToNextWave = -1;
}

bool BoardWaves::CanZombieSpawnOnLevel(ZombieType theZombieType, int theLevel) const {
  if (theZombieType == ZombieType::Of<Zombies::Yeti>()) {
    return mBoard.mApp->CanSpawnYetis();
  }
  return GetAdventureLevel(theLevel).HasZombie(theZombieType);
}

ZombieType BoardWaves::GetIntroducedZombieType() const {
  if (!mBoard.mApp->IsAdventureMode() || mBoard.mLevel == 1) {
    return {};
  }

  for (ZombieType aZombieType : GetAdventureLevel(mBoard.mLevel).mNewZombies) {
    if (aZombieType != ZombieType::Of<Zombies::Yeti>() || mBoard.mApp->CanSpawnYetis()) {
      return aZombieType;
    }
  }
  return {};
}

ZombieType BoardWaves::PickGraveRisingZombieType(int /*theZombiePoints*/) {
  std::vector<TodWeightedItem<ZombieType>> aPicks;
  const auto aDdPick = [&](ZombieType theZombieType) {
    const bool aIsTooEarly = mBoard.mApp->IsFirstTimeAdventureMode() && !HasMetZombie(theZombieType, mBoard.mLevel);
    const bool aIsAllowed = theZombieType == ZombieType::Of<Zombies::Normal>() || mZombieAllowed[theZombieType];
    aPicks.push_back({theZombieType, aIsAllowed && !aIsTooEarly ? theZombieType->mPickWeight : 0});
  };
  aDdPick(ZombieType::Of<Zombies::Normal>());
  aDdPick(ZombieType::Of<Zombies::Conehead>());
  if (!mBoard.mScenery.StageHasGraveStones()) {
    aDdPick(ZombieType::Of<Zombies::Buckethead>());
  }
  return TodPickFromWeightedArray(std::span(aPicks));
}

ZombieType BoardWaves::PickZombieType(int theZombiePoints, int theWaveIndex, ZombiePicker *theZombiePicker) {
  const bool aIsFlagWave = IsFlagWave(theWaveIndex);
  std::vector<TodWeightedItem<ZombieType>> aPicks;
  for (ZombieType const aZombieType : ZombieType::All()) {
    if (!mZombieAllowed[aZombieType]) {
      continue;
    }

    const ZombieDefinition &aZombieDef = *aZombieType;

    const bool aIsSurvivalEndless = LawnApp::IsSurvivalEndless(mBoard.mApp->mGameMode);
    if (aZombieType == ZombieType::Of<Zombies::Bungee>() && aIsSurvivalEndless) {
      if (!aIsFlagWave) {
        continue;
      }
    } else if (!mBoard.mApp->HasTrait(GameModeTraits::ALL_ZOMBIES_FROM_START)) {
      int aFirstAllowedWave = aZombieDef.mFirstAllowedWave;
      if (aIsSurvivalEndless) {
        int const aFlags = mBoard.mCompletion.GetSurvivalFlagsCompleted();
        int const aAllowedWave = aFirstAllowedWave - TodAnimateCurve(18, 50, aFlags, 0, 15, TodCurves::CURVE_LINEAR);
        aFirstAllowedWave = std::max(aAllowedWave, 1);
      }
      if (theWaveIndex + 1 < aFirstAllowedWave || theZombiePoints < aZombieDef.mZombieValue) {
        continue;
      }
    }

    const bool aIsGigaGargantuar = aZombieType == ZombieType::Of<Zombies::RedeyeGargantuar>();
    int aPickWeight = aIsGigaGargantuar && aIsFlagWave ? 6000 : aZombieDef.mPickWeight;
    if (mBoard.mApp->IsSurvivalMode()) {
      int const aFlags = mBoard.mCompletion.GetSurvivalFlagsCompleted();
      if (aZombieType == ZombieType::Of<Zombies::Gargantuar>() || aZombieType == ZombieType::Of<Zombies::Zamboni>()) {
        if (theZombiePicker->mZombieTypeCount[aZombieType] >=
            TodAnimateCurve(10, 50, aFlags, 2, 50, TodCurves::CURVE_LINEAR)) {
          continue;
        }
      } else if (aIsGigaGargantuar) {
        if (aIsFlagWave) {
          if (theZombiePicker->mZombieTypeCount[aZombieType] >=
              TodAnimateCurve(14, 100, aFlags, 1, 50, TodCurves::CURVE_LINEAR)) {
            continue;
          }
        } else {
          if (theZombiePicker->mAllWavesZombieTypeCount[aZombieType] >=
              TodAnimateCurve(10, 110, aFlags, 1, 50, TodCurves::CURVE_LINEAR)) {
            continue;
          }
        }
      } else if (aZombieType == ZombieType::Of<Zombies::Normal>()) {
        aPickWeight = TodAnimateCurve(10, 50, aFlags, aPickWeight, aPickWeight / 10, TodCurves::CURVE_LINEAR);
      } else if (aZombieType == ZombieType::Of<Zombies::Conehead>()) {
        aPickWeight = TodAnimateCurve(10, 50, aFlags, aPickWeight, aPickWeight / 4, TodCurves::CURVE_LINEAR);
      }
    }
    if (aPickWeight <= 0) {
      continue;
    }

    aPicks.push_back({aZombieType, aPickWeight});
  }

  if (aPicks.empty()) {
    return ZombieType::Of<Zombies::Normal>();
  }

  return TodPickFromWeightedArray(std::span(aPicks));
}

bool BoardWaves::IsZombieTypePoolOnly(ZombieType theZombieType) {
  return Zombie::HasTrait(theZombieType, ZombieTraits::POOL_ONLY);
}

bool BoardWaves::RowCanHaveZombieType(int theRow, ZombieType theZombieType) {
  if (!mBoard.mGrid.RowCanHaveZombies(theRow)) {
    return false;
  }

  if (mBoard.mApp->HasTrait(GameModeTraits::UNSODDED) && mBoard.mGrid.mPlantRow[theRow] == PlantRowType::PLANTROW_DIRT &&
      mCurrentWave < 5) {
    return false;
  }
  if (mBoard.mGrid.mPlantRow[theRow] == PlantRowType::PLANTROW_POOL && !Zombie::ZombieTypeCanGoInPool(theZombieType)) {
    return false;
  }
  if (mBoard.mGrid.mPlantRow[theRow] == PlantRowType::PLANTROW_HIGH_GROUND && !Zombie::ZombieTypeCanGoOnHighGround(theZombieType)) {
    return false;
  }

  int aCurrentWave = mCurrentWave;
  if (mBoard.mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_LAST_STAND) {
    aCurrentWave += mBoard.mChallenge->mSurvivalStage * GetNumWavesPerSurvivalStage();
  }
  if (mBoard.mGrid.mPlantRow[theRow] == PlantRowType::PLANTROW_POOL) {
    if (aCurrentWave < 5 && !IsZombieTypePoolOnly(theZombieType)) {
      return false;
    }
  } else if (IsZombieTypePoolOnly(theZombieType)) {
    return false;
  }
  if (theZombieType == ZombieType::Of<Zombies::Bobsled>() && (mBoard.mIce.mIceTimer[theRow] == 0)) {
    return false;
  }
  if (theZombieType != ZombieType::Of<Zombies::Dancer>() || mBoard.mScenery.StageHasPool()) {
    return true;
  }
  return mBoard.mGrid.RowCanHaveZombies(theRow - 1) && mBoard.mGrid.RowCanHaveZombies(theRow + 1);
}

int BoardWaves::PickRowForNewZombie(ZombieType theZombieType) {
  GridItem *aRake = mBoard.mGrid.GetRake();
  if (aRake && aRake->mGridItemState == GridItemState::GRIDITEM_STATE_RAKE_ATTRACTING &&
      RowCanHaveZombieType(aRake->mGridY, theZombieType)) {
    aRake->mGridItemState = GridItemState::GRIDITEM_STATE_RAKE_WAITING;
    TodUpdateSmoothArrayPick(mRowPickingArray, aRake->mGridY);
    return aRake->mGridY;
  }

  for (int aRow = 0; aRow < MAX_GRID_SIZE_Y; aRow++) {
    if (!RowCanHaveZombieType(aRow, theZombieType) ||
        (mBoard.mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_INVISIGHOUL && mCurrentWave <= 3 && aRow == 5)) {
      mRowPickingArray[aRow].mWeight = 0;
    } else if (mBoard.mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_PORTAL_COMBAT) {
      mRowPickingArray[aRow].mWeight = mBoard.mChallenge->mPortalCombat.GetRowSpawnWeight(aRow);
    } else {
      int aWavesMowered = mCurrentWave - mWaveRowGotLawnMowered[aRow];
      if (mBoard.mApp->HasTrait(GameModeTraits::CONTINUOUS) && mCurrentWave == mNumWaves - 1) {
        aWavesMowered = 100;
      }

      if (aWavesMowered <= 1) {
        mRowPickingArray[aRow].mWeight = 0.01f;
      } else if (aWavesMowered <= 2) {
        mRowPickingArray[aRow].mWeight = 0.5f;
      } else {
        mRowPickingArray[aRow].mWeight = 1.0f;
      }
    }
  }
  return static_cast<int>(TodPickFromSmoothArray(std::span(mRowPickingArray)));
}

bool BoardWaves::CanAddBobSled() {
  for (int aRow = 0; aRow < MAX_GRID_SIZE_Y; aRow++) {
    if (mBoard.mIce.mIceTimer[aRow] > 0 && mBoard.mIce.mIceMinX[aRow] < 700) {
      return true;
    }
  }
  return false;
}

Zombie *BoardWaves::AddZombie(ZombieType theZombieType, int theFromWave) {
  return mBoard.AddZombieInRow(theZombieType, PickRowForNewZombie(theZombieType), theFromWave);
}

void BoardWaves::SpawnZombiesFromPool() {
  if (mBoard.mIce.mIceTrapCounter > 0) {
    return;
  }

  auto [aCount, aZombiePoints] = GetAdventureLevel(mBoard.mLevel).mAmbush;

  int aGridArrayCount = 0;
  std::array<TodWeightedGridArray, MAX_POOL_GRID_SIZE> aGridArray{};
  for (int aGridX = 5; aGridX < MAX_GRID_SIZE_X; aGridX++) {
    for (int aGridY = 2; aGridY <= 3; aGridY++) {
      aGridArray[aGridArrayCount].mX = aGridX;
      aGridArray[aGridArrayCount].mY = aGridY;
      aGridArray[aGridArrayCount].mWeight = 10000;
      aGridArrayCount++;
      TOD_ASSERT(aGridArrayCount <= MAX_POOL_GRID_SIZE);
    }
  }

  aGridArrayCount = std::max(aGridArrayCount, 0);
  for (int i = 0; i < aCount; i++) {
    TodWeightedGridArray *aGrid = TodPickFromWeightedGridArray(std::span(aGridArray).first(aGridArrayCount));
    if (aGrid == nullptr) {
      return;
    }
    aGrid->mWeight = 0;

    ZombieType const aZombieType = PickGraveRisingZombieType(aZombiePoints);
    Zombie *aZombie = mBoard.AddZombieInRow(aZombieType, aGrid->mY, mCurrentWave);
    if (aZombie == nullptr) {
      return;
    }

    aZombie->RiseFromGrave(aGrid->mX, aGrid->mY);
    aZombiePoints -= aZombieType->mZombieValue;
    aZombiePoints = std::max(aZombiePoints, 1);
  }
}

void BoardWaves::SetupBungeeDrop(BungeeDropGrid *theBungeeDropGrid) {
  theBungeeDropGrid->mGridArrayCount = 0;
  for (int aGridX = 4; aGridX < MAX_GRID_SIZE_X; aGridX++) {
    for (int aGridY = 0; aGridY <= 4; aGridY++) {
      int const aCount = theBungeeDropGrid->mGridArrayCount;
      theBungeeDropGrid->mGridArray[aCount].mX = aGridX;
      theBungeeDropGrid->mGridArray[aCount].mY = aGridY;
      theBungeeDropGrid->mGridArray[aCount].mWeight = 10000;
      theBungeeDropGrid->mGridArrayCount++;
      TOD_ASSERT(theBungeeDropGrid->mGridArrayCount <= static_cast<int>(theBungeeDropGrid->mGridArray.size()));
    }
  }
}

void BoardWaves::BungeeDropZombie(BungeeDropGrid *theBungeeDropGrid, ZombieType theZombieType) {
  TodWeightedGridArray *aGrid =
      TodPickFromWeightedGridArray(std::span(theBungeeDropGrid->mGridArray).first(theBungeeDropGrid->mGridArrayCount));
  if (aGrid == nullptr) {
    return;
  }

  aGrid->mWeight = 1;

  Zombie *aBungeeZombie = AddZombie(ZombieType::Of<Zombies::Bungee>(), mCurrentWave);
  Zombie *aZombie = AddZombie(theZombieType, mCurrentWave);
  TOD_ASSERT(aBungeeZombie && aZombie);
  if (aBungeeZombie == nullptr || aZombie == nullptr) {
    if (aBungeeZombie) {
      aBungeeZombie->DieNoLoot();
    }
    if (aZombie) {
      aZombie->DieNoLoot();
    }
    return;
  }

  static_cast<Zombies::Bungee *>(aBungeeZombie)->DropZombie(aZombie, aGrid->mX, aGrid->mY);
}

void BoardWaves::SpawnZombiesFromSky() {
  if (mBoard.mIce.mIceTrapCounter > 0) {
    return;
  }

  auto [aCount, aZombiePoints] = GetAdventureLevel(mBoard.mLevel).mAmbush;

  BungeeDropGrid aBungeeDropGrid{};
  SetupBungeeDrop(&aBungeeDropGrid);
  aCount = std::min(aCount, aBungeeDropGrid.mGridArrayCount);

  if (aBungeeDropGrid.mGridArrayCount == 0 || aCount <= 0) {
    return;
  }

  for (int i = 0; i < aCount; i++) {
    ZombieType const aZombieType = PickGraveRisingZombieType(aZombiePoints);
    BungeeDropZombie(&aBungeeDropGrid, aZombieType);
    aZombiePoints -= aZombieType->mZombieValue;
    aZombiePoints = std::max(aZombiePoints, 1);
  }
}

void BoardWaves::SpawnZombiesFromGraves() {
  if (mBoard.mApp->HasTrait(GameModeTraits::ZOMBOTANY)) {
    return;
  }

  if (mBoard.mScenery.StageHasRoof()) {
    SpawnZombiesFromSky();
  } else if (mBoard.mScenery.StageHasPool()) {
    SpawnZombiesFromPool();
    return;
  }

  int aZombiePoints = mBoard.mGrid.GetGraveStonesCount();
  for (GridItem const *aGridItem : mBoard.GridItems()) {
    if (aGridItem->mGridItemType != GridItemType::GRIDITEM_GRAVESTONE || aGridItem->mGridItemCounter < 100) {
      continue;
    }
    if (mBoard.mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_GRAVE_DANGER && Rand(mNumWaves) > mCurrentWave) {
      continue;
    }

    ZombieType const aZombieType = PickGraveRisingZombieType(aZombiePoints);
    Zombie *aZombie = AddZombie(aZombieType, mCurrentWave);
    if (aZombie == nullptr) {
      return;
    }

    aZombie->RiseFromGrave(aGridItem->mGridX, aGridItem->mGridY);
    aZombiePoints -= aZombieType->mZombieValue;
    if (aZombieType <= ZombieType::Of<Zombies::Normal>()) {
      aZombiePoints = 1;
    }
  }
}

int BoardWaves::TotalZombiesHealthInWave(int theWaveIndex) const {
  int aTotalHealth = 0;
  for (const Zombie *aZombie : mBoard.Zombies()) {
    if (aZombie->mFromWave == theWaveIndex && !aZombie->mStatus.mMindControlled && !aZombie->IsDeadOrDying() &&
        !aZombie->Is<Zombies::Bungee>() && aZombie->mRelatedZombieID == ZombieID::ZOMBIEID_NULL) {
      aTotalHealth = static_cast<int>(aTotalHealth + (aZombie->mBodyHealth + aZombie->mArmor.mHelmHealth + aZombie->mArmor.mShieldHealth * 0.2f + aZombie->mArmor.mFlyingHealth));
    }
  }
  return aTotalHealth;
}

void BoardWaves::AddWalkingZombie(ZombieType theZombieType) {
  const Zombie *aZombie = AddZombie(theZombieType, mCurrentWave);
  if (aZombie != nullptr && theZombieType != ZombieType::Of<Zombies::Bungee>()) {
    mBoard.mScenery.RustleBush(aZombie->mRow);
  }
}

void BoardWaves::SpawnZombieWave() {
  mBoard.mChallenge->SpawnZombieWave();
  if (mCurrentWave < 0 || mCurrentWave >= MAX_ZOMBIE_WAVES) {
    TOD_ASSERT(false);
  } else if (mBoard.mApp->IsBungeeBlitzLevel()) {
    BungeeDropGrid aBungeeDropGrid{};
    SetupBungeeDrop(&aBungeeDropGrid);
    for (int i = 0; i < MAX_ZOMBIES_IN_WAVE; i++) {
      ZombieType const aZombieType = mZombiesInWave[mCurrentWave][i];
      if (aZombieType == ZombieType()) {
        break;
      }

      if (aZombieType == ZombieType::Of<Zombies::Bungee>() || aZombieType == ZombieType::Of<Zombies::Zamboni>()) {
        AddZombie(aZombieType, mCurrentWave);
      } else {
        BungeeDropZombie(&aBungeeDropGrid, aZombieType);
      }
    }
  } else {
    TOD_ASSERT(mCurrentWave >= 0 && mCurrentWave < MAX_ZOMBIE_WAVES && mCurrentWave < mNumWaves);
    for (int i = 0; i < MAX_ZOMBIES_IN_WAVE; i++) {
      ZombieType const aZombieType = mZombiesInWave[mCurrentWave][i];
      if (aZombieType == ZombieType()) {
        break;
      }

      if (aZombieType == ZombieType::Of<Zombies::Bobsled>() && !CanAddBobSled()) {
        for (int i = 0; i <= Zombies::Bobsled::NUM_FOLLOWERS; i++) {
          AddWalkingZombie(ZombieType::Of<Zombies::Normal>());
        }
      } else {
        AddWalkingZombie(aZombieType);
      }
    }
  }

  if (mCurrentWave == mNumWaves - 1 && !mBoard.mApp->HasTrait(GameModeTraits::CONTINUOUS)) {
    mRiseFromGraveCounter = 210;
  }
  if (IsFlagWave(mCurrentWave)) {
    mFlagRaiseCounter = FLAG_RAISE_TIME;
  }
  mCurrentWave++;
  mTotalSpawnedWaves++;
}

void BoardWaves::NextWaveComing() {
  if (mCurrentWave + 1 == mNumWaves) {
    bool const anIsLastStandFinal = mBoard.mCompletion.IsLastStandFinalStage();

    if ((!mBoard.mCompletion.IsSurvivalStageWithRepick() || anIsLastStandFinal) && !mBoard.mApp->HasTrait(GameModeTraits::CONTINUOUS)) {
      mBoard.mApp->AddReanimation(0, 30, Board::MakeRenderOrder(RenderLayer::RENDER_LAYER_ABOVE_UI, 0, 0),
                                  ReanimationType::REANIM_FINAL_WAVE);
      mFinalWaveSoundCounter = 60;
    }
  }

  if (mCurrentWave == 0) {
    mBoard.mApp->PlaySample(Sexy::SOUND_AWOOGA);
  }

  if (mBoard.mApp->IsWhackAZombieLevel() && mCurrentWave != mNumWaves - 1) {
    return;
  }

  if (!IsFlagWave(mCurrentWave)) {
    return;
  }

  mBoard.mApp->PlaySample(Sexy::SOUND_SIREN);
}

void BoardWaves::UpdateZombieSpawning() {
  if (mBoard.mApp->HasTrait(GameModeTraits::SCRIPTED_CUTSCENE)) {
    return;
  }

  if (mFinalWaveSoundCounter > 0) {
    mFinalWaveSoundCounter--;
    if (mFinalWaveSoundCounter == 0) {
      mBoard.mApp->PlaySample(Sexy::SOUND_FINALWAVE);
    }
  }

  if (mBoard.mTutorial.mTutorialState == TutorialState::TUTORIAL_LEVEL_1_PICK_UP_PEASHOOTER ||
      mBoard.mTutorial.mTutorialState == TutorialState::TUTORIAL_LEVEL_1_PLANT_PEASHOOTER ||
      mBoard.mTutorial.mTutorialState == TutorialState::TUTORIAL_LEVEL_1_REFRESH_PEASHOOTER ||
      mBoard.mTutorial.mTutorialState == TutorialState::TUTORIAL_SLOT_MACHINE_PULL) {
    return;
  }

  if (mBoard.mCompletion.HasLevelAwardDropped()) {
    return;
  }

  if (mRiseFromGraveCounter > 0) {
    mRiseFromGraveCounter--;
    if (mRiseFromGraveCounter == 0) {
      SpawnZombiesFromGraves();
    }
  }

  if (UpdateHugeWaveCountDown()) {
    return;
  }

  if (mBoard.mChallenge->GetMinigame().UpdateZombieSpawning()) {
    return;
  }

  if (mCurrentWave == mNumWaves) {
    if (mBoard.mCompletion.IsFinalSurvivalStage() || mBoard.mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_LAST_STAND) {
      return;
    }

    if (!mBoard.mApp->IsSurvivalMode() && !mBoard.mApp->HasTrait(GameModeTraits::CONTINUOUS)) {
      return;
    }
  }

  mZombieCountDown--;
  if (mCurrentWave == mNumWaves && mBoard.mApp->IsSurvivalMode()) {
    if (mZombieCountDown == 0) {
      mBoard.mCompletion.FadeOutLevel();
    }
    return;
  }

  const bool aLittleTrouble = mBoard.mApp->IsLittleTroubleLevel();
  const int anEarlyWaveCountDown = aLittleTrouble ? 90 : 200;
  const int aMinTimeBeforeEarlyWave = aLittleTrouble ? 180 : 400;
  if (mZombieCountDown > anEarlyWaveCountDown && mZombieCountDownStart - mZombieCountDown > aMinTimeBeforeEarlyWave &&
      TotalZombiesHealthInWave(mCurrentWave - 1) <= mZombieHealthToNextWave) {
    mZombieCountDown = anEarlyWaveCountDown;
  }
  if (mZombieCountDown == 5) {
    if (IsFlagWave(mCurrentWave)) {
      mBoard.mTutorial.ClearAdviceImmediately();
      mBoard.mTutorial.DisplayAdviceAgain("[ADVICE_HUGE_WAVE]", MessageStyle::MESSAGE_STYLE_HUGE_WAVE,
                                          AdviceType::ADVICE_HUGE_WAVE);
      mHugeWaveCountDown = 750;
      return;
    }
    NextWaveComing();
  }
  if (mZombieCountDown == 0) {
    SpawnZombieWave();
    StartZombieCountDown();
  }
}

// @return True if the huge wave announcement still holds back the zombies
bool BoardWaves::UpdateHugeWaveCountDown() {
  if (mHugeWaveCountDown <= 0) {
    return false;
  }

  mHugeWaveCountDown--;
  if (mHugeWaveCountDown == 0) {
    mBoard.mTutorial.ClearAdvice(AdviceType::ADVICE_HUGE_WAVE);
    NextWaveComing();
    mZombieCountDown = 1;
    return false;
  }

  if (mHugeWaveCountDown == 725) {
    mBoard.mApp->PlaySample(Sexy::SOUND_HUGE_WAVE);
    return false;
  }

  if (mBoard.mApp->mMusic->mCurMusicTune == MusicTune::MUSIC_TUNE_DAY_GRASSWALK ||
      mBoard.mApp->mMusic->mCurMusicTune == MusicTune::MUSIC_TUNE_POOL_WATERYGRAVES ||
      mBoard.mApp->mMusic->mCurMusicTune == MusicTune::MUSIC_TUNE_FOG_RIGORMORMIST ||
      mBoard.mApp->mMusic->mCurMusicTune == MusicTune::MUSIC_TUNE_ROOF_GRAZETHEROOF) {
    if (mHugeWaveCountDown == 400) {
      mBoard.mApp->mMusic->StartBurst();
    }
  } else if ((mBoard.mApp->mMusic->mCurMusicTune == MusicTune::MUSIC_TUNE_NIGHT_MOONGRAINS) && (mHugeWaveCountDown == 700)) {
    mBoard.mApp->mMusic->StartBurst();
  }

  return true;
}

// Decides when the next wave follows the one that just spawned.
void BoardWaves::StartZombieCountDown() {
  mZombieHealthWaveStart = TotalZombiesHealthInWave(mCurrentWave - 1);

  if (mCurrentWave == mNumWaves && mBoard.mApp->IsSurvivalMode()) {
    mZombieHealthToNextWave = 0;
    mZombieCountDown = ZOMBIE_COUNTDOWN_BEFORE_REPICK + 1;
  } else if (IsFlagWave(mCurrentWave) && mBoard.mApp->HasTrait(GameModeTraits::LONG_FLAG_PAUSE)) {
    mZombieHealthToNextWave = 0;
    mZombieCountDown = ZOMBIE_COUNTDOWN_BEFORE_FLAG;
  } else {
    mZombieHealthToNextWave = static_cast<int>(RandRangeFloat(0.5f, 0.65f) * mZombieHealthWaveStart);
    if (mBoard.mApp->HasTrait(GameModeTraits::FAST_WAVES)) {
      mZombieCountDown = mBoard.mApp->IsLittleTroubleLevel() ? 320 : 750;
    } else {
      mZombieCountDown = ZOMBIE_COUNTDOWN + Rand(ZOMBIE_COUNTDOWN_RANGE);
    }
  }
  mZombieCountDownStart = mZombieCountDown;
}

int BoardWaves::GetNumWavesPerSurvivalStage() const {
  TOD_ASSERT(mBoard.mApp->IsSurvivalMode() || mBoard.mApp->GetLevelDefinition().mMinigame == MinigameType::LAST_STAND);
  return mBoard.mApp->GetLevelDefinition().mNumWaves;
}

int BoardWaves::NumberZombiesInWave(int theWaveIndex) {
  TOD_ASSERT(theWaveIndex >= 0 && theWaveIndex < MAX_ZOMBIE_WAVES && theWaveIndex < mNumWaves);
  if (theWaveIndex < 0 || theWaveIndex >= MAX_ZOMBIE_WAVES) {
    return 0;
  }

  for (int i = 0; i < MAX_ZOMBIES_IN_WAVE; i++) {
    if (mZombiesInWave[theWaveIndex][i] == ZombieType()) {
      return i;
    }
  }

  return MAX_ZOMBIES_IN_WAVE;
}

bool BoardWaves::IsZombieTypeSpawnedOnly(ZombieType theZombieType) {
  return Zombie::HasTrait(theZombieType, ZombieTraits::SPAWNED_ONLY);
}

void BoardWaves::UpdateProgressMeter() {
  if (mBoard.mApp->IsFinalBossLevel()) {
    const Zombies::Boss *aBoss = mBoard.GetBossZombie();
    if (aBoss && !aBoss->IsDeadOrDying()) {
      mProgressMeterWidth = 150 * (aBoss->mBodyMaxHealth - aBoss->mBodyHealth) / aBoss->mBodyMaxHealth;
    } else {
      mProgressMeterWidth = 150;
    }
  } else if (mCurrentWave != 0) {
    if (mFlagRaiseCounter > 0) {
      mFlagRaiseCounter--;
    }

    int aTotalWidth = 150;
    int const aNumWavesPerFlag = GetNumWavesPerFlag();
    bool const aHasFlags = ProgressMeterHasFlags();
    if (aHasFlags) {
      aTotalWidth -= 12 * mNumWaves / aNumWavesPerFlag;
    }

    int const aWaveDivisor = std::max(mNumWaves - 1, 1);
    int const aWaveLength = aTotalWidth / aWaveDivisor;
    int aCurrentWaveLength = (mCurrentWave - 1) * aTotalWidth / aWaveDivisor;
    int aNextWaveLength = mCurrentWave * aTotalWidth / aWaveDivisor;
    if (aHasFlags) {
      int const anExtraLength = mCurrentWave / aNumWavesPerFlag * 12;
      aCurrentWaveLength += anExtraLength;
      aNextWaveLength += anExtraLength;
    }

    float aFraction = (mZombieCountDownStart - mZombieCountDown) / static_cast<float>(mZombieCountDownStart);
    if (mZombieHealthToNextWave != -1) {
      int const aHealthCurrent = TotalZombiesHealthInWave(mCurrentWave - 1);
      int aDamageTarget = mZombieHealthWaveStart - mZombieHealthToNextWave;
      aDamageTarget = std::max(aDamageTarget, 1);
      float const aHealthFraction = (aDamageTarget - aHealthCurrent + mZombieHealthToNextWave) / static_cast<float>(aDamageTarget);
      aFraction = std::max(aHealthFraction, aFraction);
    }

    int const aLength =
        ClampInt(aCurrentWaveLength + FloatRoundToInt((aNextWaveLength - aCurrentWaveLength) * aFraction), 1, 150);
    int const aDelta = aLength - mProgressMeterWidth;
    if ((aDelta > aWaveLength && (mBoard.mMainCounter % 5 == 0)) || (aDelta > 0 && (mBoard.mMainCounter % 20 == 0))) {
      mProgressMeterWidth++;
    }
  }
}

bool BoardWaves::BungeeIsTargetingCell(int theGridX, int theGridY) {
  return std::ranges::any_of(mBoard.Zombies(), [=](Zombie *theZombie) {
    const auto *aBungee = theZombie->IsDeadOrDying() ? nullptr : theZombie->As<Zombies::Bungee>();
    return aBungee && aBungee->mRow == theGridY && aBungee->mTargetCol == theGridX;
  });
}

bool BoardWaves::HasProgressMeter() const {
  if (mBoard.mApp->HasTrait(GameModeTraits::GOAL_METER)) {
    return true;
  }

  if (mProgressMeterWidth == 0) {
    return false;
  }

  if (mBoard.mApp->HasTrait(GameModeTraits::CONTINUOUS | GameModeTraits::GARDEN | GameModeTraits::SCARY_POTTER)) {
    return false;
  }

  return true;
}

bool BoardWaves::ProgressMeterHasFlags() const {
  if (mBoard.mApp->IsFirstTimeAdventureMode() && mBoard.mLevel == 1) {
    return false;
  }

  if (mBoard.mApp->HasTrait(GameModeTraits::WHACK_A_ZOMBIE | GameModeTraits::GOAL_METER)) {
    return false;
  }

  return true;
}

void BoardWaves::DrawProgressMeter(Graphics *g) const {
  if (!HasProgressMeter()) {
    return;
  }

  g->DrawImageCel(Sexy::IMAGE_FLAGMETER, 600, 575, 0);
  int const aCelWidth = Sexy::IMAGE_FLAGMETER->GetCelWidth();
  int const aCelHeight = Sexy::IMAGE_FLAGMETER->GetCelHeight();
  int const aClipWidth = TodAnimateCurve(0, PROGRESS_METER_COUNTER, mProgressMeterWidth, 0, 143, TodCurves::CURVE_LINEAR);
  Rect const aSrcRect(aCelWidth - aClipWidth - 7, aCelHeight, aClipWidth, aCelHeight);
  Rect const aDstRect(aCelWidth - aClipWidth + 593, 575, aClipWidth, aCelHeight);
  g->DrawImage(Sexy::IMAGE_FLAGMETER, aDstRect, aSrcRect);

  int const aPosX = aCelWidth / 2 + 600;
  Color const aColor(224, 187, 98);
  const std::string aProgressText = mBoard.mChallenge->GetMinigame().GetProgressText();
  if (!aProgressText.empty()) {
    TodDrawString(g, aProgressText, aPosX, 589, Sexy::FONT_DWARVENTODCRAFT12, aColor,
                  DrawStringJustification::DS_ALIGN_CENTER);
  } else if (ProgressMeterHasFlags()) {
    int const aNumWavesPerFlag = GetNumWavesPerFlag();
    int const aNumFlagWaves = mNumWaves / aNumWavesPerFlag;
    int const aFlagsPosEnd = 590 + aCelWidth;
    for (int aFlagWave = 1; aFlagWave <= aNumFlagWaves; aFlagWave++) {

      int aHeight = 0;
      int const aTotalWavesAtFlag = aFlagWave * aNumWavesPerFlag;
      if (aTotalWavesAtFlag < mCurrentWave) {
        aHeight = 14;
      } else if (aTotalWavesAtFlag == mCurrentWave) {
        aHeight = TodAnimateCurve(100, 0, mFlagRaiseCounter, 0, 14, TodCurves::CURVE_LINEAR);
      }

      int const aPosX = TodAnimateCurve(0, mNumWaves, aTotalWavesAtFlag, aFlagsPosEnd, 606, TodCurves::CURVE_LINEAR);

      g->DrawImageCel(Sexy::IMAGE_FLAGMETERPARTS, aPosX, 571, 1, 0);
      g->DrawImageCel(Sexy::IMAGE_FLAGMETERPARTS, aPosX, 572 - aHeight, 2, 0);
    }
  }

  g->DrawImage(Sexy::IMAGE_FLAGMETERLEVELPROGRESS, 638, 589);
  if (mBoard.mApp->HasTrait(GameModeTraits::GOAL_METER) || !aProgressText.empty()) {
    return;
  }
  int const aHeadProgress = TodAnimateCurve(0, 150, mProgressMeterWidth, 0, 135, TodCurves::CURVE_LINEAR);
  g->DrawImageCel(Sexy::IMAGE_FLAGMETERPARTS, aCelWidth - aHeadProgress + 580, 572, 0, 0);
}

void BoardWaves::Sync(SaveContext &theContext) {
  SYNC(mWaveRowGotLawnMowered);
  SYNC(mRowPickingArray);
  SYNC(mZombiesInWave);
  SYNC(mZombieAllowed);
  SYNC(mNumWaves);
  SYNC(mRiseFromGraveCounter);
  SYNC(mCurrentWave);
  SYNC(mTotalSpawnedWaves);
  SYNC(mLastBungeeWave);
  SYNC(mZombieHealthToNextWave);
  SYNC(mZombieHealthWaveStart);
  SYNC(mZombieCountDown);
  SYNC(mZombieCountDownStart);
  SYNC(mHugeWaveCountDown);
  SYNC(mProgressMeterWidth);
  SYNC(mFlagRaiseCounter);
  SYNC(mFinalWaveSoundCounter);
}
