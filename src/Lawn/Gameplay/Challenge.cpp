#include "Gameplay/Challenge.hpp"

#include <algorithm>
#include <array>
#include <span>
#include <string>

#include "Common/ConstEnums.hpp"
#include "Common/GameConstants.hpp"
#include "Common/LawnCommon.hpp"
#include "Common/Resources.hpp"
#include "Gameplay/Board.hpp"
#include "Gameplay/BoardWaves.hpp"
#include "Gameplay/Cutscene.hpp"
#include "Gameplay/GameModes.hpp"
#include "Gameplay/LawnGridSize.hpp"
#include "Gameplay/MessageWidget.hpp"
#include "Gameplay/Minigames/Minigame.hpp"
#include "Gameplay/ZenGarden.hpp"
#include "LawnApp.hpp"
#include "Objects/Coin.hpp"
#include "Objects/CoinType.hpp"
#include "Objects/Coins/UsableSeedPacket.hpp"
#include "Objects/GridItem.hpp"
#include "Objects/LawnMower.hpp"
#include "Objects/Plant.hpp"
#include "Objects/PlantType.hpp"
#include "Objects/Projectile.hpp"
#include "Objects/SeedPacket.hpp"
#include "Objects/Zombie.hpp"
#include "Objects/ZombieType.hpp"
#include "SexyAppFramework/Common.hpp"
#include "SexyAppFramework/MTRand.hpp"
#include "SexyAppFramework/WidgetManager.hpp"
#include "System/Achievements.hpp"
#include "System/Music.hpp"
#include "TodLib/Reanimator.hpp"
#include "TodLib/TodCommon.hpp"
#include "TodLib/TodFoley.hpp"
#include "TodLib/TodParticle.hpp"
#include "Widget/GameButton.hpp"
#include "Widget/StoreScreen.hpp"

using namespace Sexy;

Challenge::Challenge(Board &theBoard) : mApp(theBoard.mApp), mBoard(&theBoard) {
}

void Challenge::InitLevel() {
  mConveyorBelt.InitLevel();

  GetMinigame().InitLevel();
}

void Challenge::StartLevel() {
  StartZombieCountDown();
  mConveyorBelt.StartLevel();

  if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_BOBSLED_BONANZA) {
    CoverLandRowsWithIce();
  }

  if (mApp->IsShovelLevel() || mApp->IsSquirrelLevel()) {
    ShovelAddWallnuts();
  }

  if (LawnApp::IsSurvivalEndless(mApp->mGameMode) && mBoard->mCompletion.GetSurvivalFlagsCompleted() >= 20) {
    mApp->mAchievements->GiveAchievement(AchievementID::ACHIEVEMENT_IMMORTAL);
  }
  DisplayGoalAdvice();

  GetMinigame().StartLevel();
}

Minigame &Challenge::GetMinigame() {
  switch (mApp->GetLevelDefinition().mMinigame) {
  case MinigameType::BEGHOULED:
    return mBeghouled;
  case MinigameType::SCARY_POTTER:
    return mScaryPotter;
  case MinigameType::I_ZOMBIE:
    return mIZombie;
  case MinigameType::WHACK_A_ZOMBIE:
    return mWhackAZombie;
  case MinigameType::TREE_OF_WISDOM:
    return mTreeOfWisdom;
  case MinigameType::SLOT_MACHINE:
    return mSlotMachine;
  case MinigameType::ZOMBIQUARIUM:
    return mZombiquarium;
  case MinigameType::SQUIRREL:
    return mSquirrel;
  case MinigameType::PORTAL_COMBAT:
    return mPortalCombat;
  case MinigameType::WEATHER:
    return mWeather;
  case MinigameType::WALLNUT_BOWLING:
    return mWallnutBowling;
  case MinigameType::ART_CHALLENGE:
    return mArtChallenge;
  case MinigameType::LAST_STAND:
    return mLastStand;
  case MinigameType::ZEN_GARDEN:
    return mZenGardenLevel;
  case MinigameType::FINAL_BOSS:
    return mFinalBoss;
  default:
    return mOrdinaryLevel;
  }
}

void Challenge::StartZombieCountDown() const {
  const GameModeDefinition &aDefinition = mApp->GetLevelDefinition();
  if (aDefinition.mFirstWave > 0) {
    mBoard->mWaves.mCurrentWave = aDefinition.mFirstWave;
  }
  if (aDefinition.mZombieCountDown > 0) {
    mBoard->mWaves.mZombieCountDown = aDefinition.mZombieCountDown;
  }
  if (aDefinition.mZombieCountDownStart > 0) {
    mBoard->mWaves.mZombieCountDownStart = aDefinition.mZombieCountDownStart;
  }
}

void Challenge::CoverLandRowsWithIce() const {
  for (int i = 0; i < MAX_GRID_SIZE_Y; i++) {
    if (mBoard->mGrid.mPlantRow[i] != PlantRowType::PLANTROW_POOL) {
      mBoard->mIce.mIceMinX[i] = 400;
      mBoard->mIce.mIceTimer[i] = 0x7FFFFFFF;
    }
  }
}

// Tells the player what it takes to win, where that is not obvious.
void Challenge::DisplayGoalAdvice() const {
  GameMode const aGameMode = mApp->mGameMode;
  if (mApp->IsSurvivalMode() && mSurvivalStage == 0) {
    bool const aNormal = LawnApp::IsSurvivalNormal(aGameMode);
    bool const aHard = LawnApp::IsSurvivalHard(aGameMode);
    std::string aMessage = "[ADVICE_SURVIVE_ENDLESS]";
    if (aNormal || aHard) {
      aMessage = TodReplaceNumberString("[ADVICE_SURVIVE_FLAGS]", "{FLAGS}", aNormal ? SURVIVAL_NORMAL_FLAGS : SURVIVAL_HARD_FLAGS);
    }
    mBoard->mTutorial.DisplayAdvice(aMessage, MessageStyle::MESSAGE_STYLE_HINT_FAST, AdviceType::ADVICE_SURVIVE_FLAGS);
  }
}

bool Challenge::MouseDown(int x, int y, int theClickCount, HitResult *theHitResult) {
  if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_ZEN_GARDEN) {
    return mApp->mZenGarden->MouseDownZenGarden(x, y, theClickCount, theHitResult);
  }

  if (mApp->mGameScene != GameScenes::SCENE_PLAYING) {
    return false;
  }

  if (mBoard->IsScaryPotterDaveTalking() && mApp->mCrazyDaveMessageIndex != -1) {
    mScaryPotter.AdvanceCrazyDaveDialog();
    return true;
  }

  if (theHitResult->mObjectType == GameObjectType::OBJECT_TYPE_COIN && theClickCount >= 0) {
    return false;
  }

  return GetMinigame().MouseDown(x, y, theClickCount, theHitResult);
}

void Challenge::Update() {
  if (mApp->IsStormyNightLevel()) {
    mWeather.UpdateStorm();
  }

  if (mBoard->mPaused) {
    GetMinigame().UpdatePaused();
    return;
  }

  if (mApp->HasTrait(GameModeTraits::RAIN)) {
    mWeather.UpdateRain();
  }

  if (mApp->mGameScene != GameScenes::SCENE_PLAYING && mApp->mGameMode != GameMode::GAMEMODE_TREE_OF_WISDOM) {
    return;
  }

  if (mBoard->HasConveyorBeltSeedBank()) {
    mConveyorBelt.Update();
  }
  GetMinigame().Update();

  if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_SPEED) {
    mBoard->UpdateGame();
  }

  if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_ICE && mBoard->mMainCounter == 3000) {
    mApp->PlayFoley(FoleyType::FOLEY_FLOOP);
    mApp->PlaySample(Sexy::SOUND_LOSEMUSIC);
  }
}

void Challenge::SpawnLevelAward(int theGridX, int theGridY) {
  if (mBoard->mCompletion.HasLevelAwardDropped()) {
    return;
  }

  int const aPosX = mBoard->mGrid.GridToPixelX(theGridX, theGridY) + 40;
  int const aPosY = mBoard->mGrid.GridToPixelY(theGridX, theGridY) + 40;
  CoinType aCoinType = CoinType::Of<Coins::Trophy>();
  if (mApp->IsFirstTimeAdventureMode()) {
    aCoinType = CoinType::Of<Coins::FinalSeedPacket>();
  } else if (mApp->IsAdventureMode() || mApp->HasBeatenChallenge(mApp->mGameMode)) {
    aCoinType = CoinType::Of<Coins::AwardMoneyBag>();
  }

  mBoard->mCompletion.mLevelAwardSpawned = true;
  mApp->mBoardResult = BoardResult::BOARDRESULT_WON;
  mApp->PlayFoley(FoleyType::FOLEY_SPAWN_SUN);
  Coin *aCoin = mBoard->AddCoin(aPosX, aPosY, aCoinType, CoinMotion::COIN_MOTION_COIN);
  mApp->AddTodParticle(BOARD_WIDTH / 2.0f, BOARD_HEIGHT / 2.0f, static_cast<int>(RenderLayer::RENDER_LAYER_TOP), ParticleEffect::PARTICLE_SCREEN_FLASH);

  GetMinigame().LevelAwardSpawned(aCoin);
}

void Challenge::InitZombieWavesSurvival() const {
  mBoard->mWaves.mZombieAllowed[ZombieType::Of<Zombies::Normal>()] = true;
  auto aLevelRNG = MTRand(mBoard->GetLevelRandSeed());

  if (aLevelRNG.Next(5) == 0) {
    mBoard->mWaves.mZombieAllowed[ZombieType::Of<Zombies::Newspaper>()] = true;
  } else {
    mBoard->mWaves.mZombieAllowed[ZombieType::Of<Zombies::Conehead>()] = true;
  }

  int aCapacity = std::min(mSurvivalStage + 1, 9);
  while (aCapacity > 0) {
    ZombieType const aRandZombie = ZombieType::FromIndex(aLevelRNG.Next(ZombieType::GetCount()));
    if (mBoard->mWaves.mZombieAllowed[aRandZombie]) {
      continue;
    }
    if (BoardWaves::IsZombieTypePoolOnly(aRandZombie) && !mBoard->mScenery.StageHasPool()) {
      continue;
    }
    if (mBoard->mScenery.StageHasRoof() && (aRandZombie == ZombieType::Of<Zombies::Digger>() || aRandZombie == ZombieType::Of<Zombies::Dancer>())) {
      continue;
    }
    if (mBoard->mScenery.StageHasGraveStones() && aRandZombie == ZombieType::Of<Zombies::Zamboni>()) {
      continue;
    }
    if (!mBoard->mScenery.StageHasRoof() && !LawnApp::IsSurvivalEndless(mApp->mGameMode) && aRandZombie == ZombieType::Of<Zombies::Bungee>()) {
      continue;
    }
    if (mBoard->mCompletion.GetSurvivalFlagsCompleted() < 10 && aRandZombie == ZombieType::Of<Zombies::RedeyeGargantuar>()) {
      continue;
    }
    if (LawnApp::IsSurvivalNormal(mApp->mGameMode) && aRandZombie > ZombieType::Of<Zombies::Snorkel>()) {
      continue;
    }
    if (BoardWaves::IsZombieTypeSpawnedOnly(aRandZombie) || Zombie::IsZombotany(aRandZombie) ||
        aRandZombie == ZombieType::Of<Zombies::DuckyTube>() || aRandZombie == ZombieType::Of<Zombies::Yeti>()) {
      continue;
    }

    mBoard->mWaves.mZombieAllowed[aRandZombie] = true;
    aCapacity--;
  }
}

void Challenge::AllowZombies(std::span<const ZombieType> theZombieTypes) const {
  for (ZombieType const aZombieType : theZombieTypes) {
    mBoard->mWaves.mZombieAllowed[aZombieType] = true;
  }
}

void Challenge::InitZombieWaves() {
  if (mApp->IsSurvivalMode() && mSurvivalStage > 0) {
    InitZombieWavesSurvival();
  } else {
    AllowZombies(mApp->GetLevelDefinition().mZombies);
  }

  if (mApp->CanSpawnYetis() && !mApp->IsWhackAZombieLevel() && !mApp->IsLittleTroubleLevel()) {
    mBoard->mWaves.mZombieAllowed[ZombieType::Of<Zombies::Yeti>()] = true;
  }
}

void Challenge::GraveDangerSpawnGraveAt(int theGridX, int theGridY) const {
  for (Plant *aPlant : mBoard->Plants()) {
    if (aPlant->mPlantCol == theGridX && aPlant->mRow == theGridY) {
      aPlant->Die();
    }
  }

  mBoard->mGrid.mEnableGraveStones = true;
  const GridItem *aGraveStone = mBoard->mGrid.AddAGraveStone(theGridX, theGridY);
  if (aGraveStone) {
    aGraveStone->AddGraveStoneParticles();
  }
}

void Challenge::GraveDangerSpawnRandomGrave() const {
  int aPickCount = 0;
  std::array<TodWeightedGridArray, 30> aPicks{};

  for (int aCol = 4; aCol < MAX_GRID_SIZE_X; aCol++) {
    for (int aRow = 0; aRow < MAX_GRID_SIZE_Y; aRow++) {
      if (mBoard->mGrid.CanAddGraveStoneAt(aCol, aRow)) {
        aPicks[aPickCount].mWeight = mBoard->mGrid.GetTopPlantAt(aCol, aRow, PlantPriority::TOPPLANT_ANY) ? 1 : 100000;
        aPicks[aPickCount].mX = aCol;
        aPicks[aPickCount].mY = aRow;
        aPickCount++;
      }
    }
  }

  if (aPickCount != 0) {
    TodWeightedGridArray const *aPick = TodPickFromWeightedGridArray(std::span(aPicks).first(aPickCount));
    if (aPick) {
      GraveDangerSpawnGraveAt(aPick->mX, aPick->mY);
    }
  }
}

void Challenge::SpawnZombieWave() const {
  if (mApp->HasTrait(GameModeTraits::CONTINUOUS) && mBoard->mWaves.mCurrentWave == mBoard->mWaves.mNumWaves && mBoard->mWaves.mNumWaves > 0 &&
      mBoard->mWaves.mNumWaves <= MAX_ZOMBIE_WAVES) {
    mBoard->mWaves.mCurrentWave = mBoard->mWaves.mNumWaves - 1;
    for (int i = 0; i < MAX_ZOMBIES_IN_WAVE; i++) {
      ZombieType const aWaveZombie = mBoard->mWaves.mZombiesInWave[mBoard->mWaves.mCurrentWave][i];
      if (aWaveZombie == ZombieType()) {
        break;
      }
      if (aWaveZombie == ZombieType::Of<Zombies::Flag>()) {
        mBoard->mWaves.mZombiesInWave[mBoard->mWaves.mCurrentWave][i] = ZombieType::Of<Zombies::Normal>();
      }
    }
  }

  bool const aIsFlagWave = mBoard->mWaves.IsFlagWave(mBoard->mWaves.mCurrentWave);
  if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_GRAVE_DANGER && mBoard->mWaves.mCurrentWave != mBoard->mWaves.mNumWaves - 1) {
    if (aIsFlagWave) {
      mBoard->mWaves.SpawnZombiesFromGraves();
    } else if (mBoard->mWaves.mCurrentWave > 5) {
      GraveDangerSpawnRandomGrave();
    }
  }
  if (mApp->IsSurvivalMode() && mBoard->mScenery.mBackground == BackgroundType::BACKGROUND_2_NIGHT &&
      mBoard->mWaves.mCurrentWave == mBoard->mWaves.mNumWaves - 1) {
    int const aNumGraves = mBoard->mGrid.GetGraveStonesCount();
    if ((LawnApp::IsSurvivalNormal(mApp->mGameMode) && aNumGraves < 8) || aNumGraves < 12) {
      GraveDangerSpawnRandomGrave();
    }
  }
  if (mApp->IsBungeeBlitzLevel() && aIsFlagWave) {
    mBoard->mTutorial.DisplayAdvice("[ADVICE_BUNGEES_INCOMING]", MessageStyle::MESSAGE_STYLE_HINT_FAST, AdviceType::ADVICE_NONE);
  }
}

void Challenge::ShovelAddWallnuts() const {
  for (int aCol = 0; aCol < MAX_GRID_SIZE_X; aCol++) {
    for (int aRow = 0; aRow < MAX_GRID_SIZE_Y - 1; aRow++) {
      mBoard->AddPlant(aCol, aRow, SeedType::Of<Plants::Wallnut>(), SeedType());
    }
  }
}

bool Challenge::PuzzleIsAwardStage() const {
  if (mApp->IsAdventureMode()) {
    return false;
  }

  return (mSurvivalStage + 1) % mApp->GetLevelDefinition().mStagesPerAward == 0;
}

void Challenge::PuzzlePhaseComplete(int theGridX, int theGridY) const {
  if (PuzzleIsAwardStage()) {
    CoinType aCoinType;
    int const aHit = Rand(100);
    if (aHit < 15) {
      aCoinType = mApp->mZenGarden->CanDropPottedPlantLoot() ? CoinType::Of<Coins::AwardPresent>() : CoinType::Of<Coins::AwardMoneyBag>();
    } else if (aHit < 30) {
      aCoinType = mApp->mZenGarden->CanDropChocolate() ? CoinType::Of<Coins::Chocolate>() : CoinType::Of<Coins::AwardMoneyBag>();
    } else {
      aCoinType = CoinType::Of<Coins::AwardBagDiamond>();
    }

    int const aPosX = mBoard->mGrid.GridToPixelX(theGridX, theGridY) + 40;
    int const aPosY = mBoard->mGrid.GridToPixelY(theGridX, theGridY) + 40;
    mBoard->AddCoin(static_cast<int>(aPosX), static_cast<int>(aPosY), aCoinType, CoinMotion::COIN_MOTION_COIN);
  } else {
    mBoard->mCompletion.FadeOutLevel();
  }
}

void Challenge::PuzzleNextStageClear() {
  mApp->PlaySample(Sexy::SOUND_HUGE_WAVE);
  mBoard->mCompletion.mNextSurvivalStageCounter = 0;
  mBoard->mWaves.mProgressMeterWidth = 0;

  {
    for (Zombie *aZombie : mBoard->Zombies()) {
      if (aZombie->IsOnBoard()) {
        aZombie->DieNoLoot();
      }
    }
  }
  {
    for (Plant *aPlant : mBoard->Plants()) {
      if (aPlant->IsOnBoard()) {
        aPlant->Die();
      }
    }
  }
  mBoard->mTools.RefreshSeedPacketFromCursor();
  {
    for (Coin *aCoin : mBoard->Coins()) {
      if (aCoin->Is<Coins::UsableSeedPacket>()) {
        aCoin->Die();
      } else {
        aCoin->TryAutoCollectAfterLevelAward();
      }
    }
  }
  {
    for (GridItem *aGridItem : mBoard->GridItems()) {
      aGridItem->GridItemDie();
    }
  }

  mSurvivalStage++;

  mBoard->mTutorial.ClearAdviceImmediately();

  if (LawnApp::IsEndlessIZombie(mApp->mGameMode) && mSurvivalStage >= 10) {
    mApp->mAchievements->GiveAchievement(AchievementID::ACHIEVEMENT_BETTER_OFF_DEAD);
  } else if (LawnApp::IsEndlessScaryPotter(mApp->mGameMode) && mSurvivalStage >= 15) {
    mApp->mAchievements->GiveAchievement(AchievementID::ACHIEVEMENT_CHINA_SHOP);
  }

  mBoard->mCompletion.mLevelAwardSpawned = false;
  mApp->AddTodParticle(BOARD_WIDTH / 2.0f, BOARD_HEIGHT / 2.0f, static_cast<int>(RenderLayer::RENDER_LAYER_TOP), ParticleEffect::PARTICLE_SCREEN_FLASH);
}

// Shows the seed bank once there is sun to spend
void Challenge::SlideInSeedBank() const {
  if (mBoard->mSeedBank->mY >= 0) {
    return;
  }

  if (mBoard->mBank.mSunMoney + mBoard->mBank.CountSunBeingCollected() > 0 ||
      mBoard->mSeedBank->mY > Sexy::IMAGE_SEEDBANK->mWidth) {
    mBoard->mSeedBank->mY += 2;
    mBoard->mSeedBank->mY = std::min(mBoard->mSeedBank->mY, 0);
  }
}
