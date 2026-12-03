#include "Gameplay/Cutscene.hpp"

#include <algorithm>
#include <array>
#include <charconv>
#include <cstddef>
#include <format>
#include <memory>
#include <optional>
#include <span>
#include <string_view>
#include <system_error>

#include "Common/ConstEnums.hpp"
#include "Common/GameConstants.hpp"
#include "Common/ObjectType.hpp"
#include "Common/Resources.hpp"
#include "Gameplay/AdventureLevels.hpp"
#include "Gameplay/Board.hpp"
#include "Gameplay/BoardWaves.hpp"
#include "Gameplay/Challenge.hpp"
#include "Gameplay/GameModes.hpp"
#include "Gameplay/LawnGridSize.hpp"
#include "Gameplay/MessageWidget.hpp"
#include "LawnApp.hpp"
#include "Objects/GridItem.hpp"
#include "Objects/LawnMower.hpp"
#include "Objects/Plant.hpp"
#include "Objects/PlantType.hpp"
#include "Objects/SeedPacket.hpp"
#include "Objects/Zombie.hpp"
#include "Objects/ZombieDefinition.hpp"
#include "Objects/ZombieType.hpp"
#include "Save/PlayerInfo.hpp"
#include "SexyAppFramework/Common.hpp"
#include "SexyAppFramework/EnumUtils.hpp"
#include "SexyAppFramework/KeyCodes.hpp"
#include "SexyAppFramework/PerfTimer.hpp"
#include "SexyAppFramework/SexyAppBase.hpp"
#include "SexyAppFramework/WidgetManager.hpp"
#include "System/Music.hpp"
#include "TodLib/Attachment.hpp"
#include "TodLib/Reanimator.hpp"
#include "TodLib/TodCommon.hpp"
#include "TodLib/TodDebug.hpp"
#include "TodLib/TodFoley.hpp"
#include "TodLib/TodParticle.hpp"
#include "TodLib/TodStringFile.hpp"
#include "Widget/ChallengeScreen.hpp"
#include "Widget/GameButton.hpp"
#include "Widget/LawnDialog.hpp"
#include "Widget/SeedChooserScreen.hpp"
#include "Widget/StoreScreen.hpp"

using namespace Sexy;

static const int TIME_PAN_RIGHT_START = 1500;
static const int TIME_PAN_RIGHT_END = 3500;
static const int TIME_EARLY_DAVE_ENTER_START = 2000;
static const int TIME_EARLY_DAVE_ENTER_END = 2750;
static const int TIME_EARLY_DAVE_LEAVE_START = 3250;
static const int TIME_EARLY_DAVE_LEAVE_END = 4000;
static const int TIME_SEED_CHOSER_SLIDE_ON_START = 4000;
static const int TIME_SEED_CHOSER_SLIDE_ON_END = 4250;
static const int TIME_SEED_CHOSER_SLIDE_OFF_START = 4500;
static const int TIME_SEED_CHOSER_SLIDE_OFF_END = 4750;
static const int TIME_SEED_BANK_ON_START = 4000;
static const int TIME_SEED_BANK_ON_END = 4250;
static const int TIME_PAN_LEFT_START = 4500;
static const int TIME_PAN_LEFT_END = 6000;
static const int TIME_SEED_BANK_RIGHT_START = 4750;
static const int TIME_SEED_BANK_RIGHT_END = 6000;
static const int TIME_ROLL_SOD_START = 6000;
static const int TIME_ROLL_SOD_END = 8000;
static const int TIME_GRAVE_STONE_START = 6000;
static const int TIME_GRAVE_STONE_END = 7000;
static const int TIME_READY_SET_PLANT_START = 6000;
static const int TIME_READY_SET_PLANT_END = 7830;
static const int TIME_FOG_ROLL_IN = 5950;
static const int TIME_CRAZY_DAVE_ENTER_START = 6500;
static const int TIME_CRAZY_DAVE_ENTER_END = 7250;
static const int TIME_CRAZY_DAVE_LEAVE_START = 7750;
static const int TIME_CRAZY_DAVE_LEAVE_END = 8500;
static const int TIME_INTRO_END = 6000;
static const int LOST_TIME_PAN_RIGHT_START = 1500;
static const int LOST_TIME_PAN_RIGHT_END = 3500;
static const int LOST_TIME_BRAIN_GRAPHIC_START = 6000;
static const int LOST_TIME_BRAIN_GRAPHIC_SHAKE = 7000;
static const int LOST_TIME_BRAIN_GRAPHIC_CANCEL_SHAKE = 8000;
static const int LOST_TIME_BRAIN_GRAPHIC_END = 11000;
static const int LOST_TIME_END = 11000;
static const int TIME_INTRO_PRESENTS_FADE_IN = 1000;
static const int TIME_INTRO_LOGO_START = 5500;
static const int TIME_INTRO_LOGO_END = 5900;
static const int TIME_INTRO_PAN_RIGHT_START = 5890;
static const int TIME_INTRO_PAN_RIGHT_END = 11890;
static const int TIME_INTRO_FADE_OUT = 10890;
static const int TIME_INTRO_FADE_OUT_END = 11890;
static const int TIME_INTRO_SEQUENCE_END = 13890;
static const int TIME_LAWN_MOWER_DURATION = 250;
static constexpr std::array<int, 6> TIME_LAWN_MOWER_START = {6300, 6250, 6200, 6150, 6100, 6050};

CutScene::CutScene() : mApp(static_cast<LawnApp *>(gSexyAppBase)), mBoard(mApp->mBoard) {
}

CutScene::~CutScene() {
  mApp->mMuteSoundsForCutscene = false;
}

constexpr int STREET_X = 1022;

void CutScene::PlaceAZombie(ZombieType theZombieType, int theGridX, int theGridY) const {
  bool aPutOnDuckyTube = false;
  if (theZombieType == ZombieType::Of<Zombies::DuckyTube>() &&
      mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_WAR_AND_PEAS_2) {
    theZombieType = ZombieType::Of<Zombies::PeaHead>();
    aPutOnDuckyTube = true;
  }

  Zombie *aZombie = mBoard->AddZombieInRow(theZombieType, theGridY, Zombie::ZOMBIE_WAVE_CUTSCENE);
  TOD_ASSERT(aZombie);
  if (aZombie == nullptr) {
    return;
  }
  // The bushes are in front of the left side of the street
  aZombie->mPosX = theGridX * 44 + STREET_X;
  aZombie->mPosY = theGridY * 90 + 70;
  if (theGridX % 2 == 1) {
    aZombie->mPosY += 30.0f;
  }

  if (aPutOnDuckyTube) {
    Reanimation *aBodyReanim = mApp->ReanimationTryToGet(aZombie->mBodyReanimID);
    if (aBodyReanim) {
      aBodyReanim->AssignRenderGroupToTrack("Zombie_duckytube", RENDER_GROUP_NORMAL);
    }
  }
  if (mBoard->mScenery.StageHasRoof()) {
    aZombie->mPosY -= theGridY * 2 - theGridX * 7 + 30; // 7 * (5 - theGridX) - 2 * (5 - theGridY) + 5;
    aZombie->mPosX -= 5.0f;
  }
  if (theZombieType == ZombieType::Of<Zombies::Zamboni>()) {
    aZombie->mPosY -= 10.0f;
    aZombie->mPosX -= 30.0f;
  } else if (mApp->IsLittleTroubleLevel()) {
    aZombie->mPosY += Rand(50) - 25; // RandRangeInt(-25, 24);
    aZombie->mPosX += Rand(50) - 25; // RandRangeInt(-25, 24);
  } else if (Is2x2Zombie(theZombieType)) {
    aZombie->mPosX += Rand(15) - 20; // RandRangeInt(-20, -6);
  } else if (theGridY == 4 && (mApp->CanShowAlmanac() || mApp->CanShowStore())) {
    aZombie->mPosX += Rand(15); // RandRangeInt(0, 14);
  } else {
    aZombie->mPosY += Rand(15); // RandRangeInt(0, 14);
    aZombie->mPosX += Rand(15); // RandRangeInt(0, 14);
  }
  aZombie->mRenderOrder =
      Board::MakeRenderOrder(RenderLayer::RENDER_LAYER_LAWN, 0, (theGridX % 2) * 2 + theGridY * 4);

  if (theZombieType == ZombieType::Of<Zombies::Bungee>()) {
    aZombie->mRenderOrder = Board::MakeRenderOrder(RenderLayer::RENDER_LAYER_GROUND, 0, 0);
    aZombie->mRow = 0;
    aZombie->mPosX = theGridX * 50.0f + 950.0f + mApp->mSideWidth;
    aZombie->mPosY = 50.0f;
  } else if (theZombieType == ZombieType::Of<Zombies::Bobsled>()) {
    aZombie->mRenderOrder = Board::MakeRenderOrder(RenderLayer::RENDER_LAYER_LAWN, 0, 1000);
    aZombie->mRow = 0;
    aZombie->mPosX = 1105.0f + mApp->mSideWidth;
    aZombie->mPosY = 480.0f;
  }
}

bool CutScene::CanZombieGoInGridSpot(ZombieType theZombieType, int theGridX, int theGridY, std::array<std::array<bool, 5>, 5> &theZombieGrid) const {
  if (theGridX < 0 || theGridX >= 5 || theGridY < 0 || theGridY >= 5) {
    return false;
  }

  if (theZombieGrid[theGridX][theGridY]) {
    return false;
  }

  if (Is2x2Zombie(theZombieType)) {
    if (theGridX == 0 || theGridY == 0) {
      return false;
    }

    if (theZombieGrid[theGridX - 1][theGridY] || theZombieGrid[theGridX][theGridY - 1] ||
        theZombieGrid[theGridX - 1][theGridY - 1]) {
      return false;
    }
  }

  if (theGridX == 4) {
    if (theGridY == 0) {
      return false;
    }
  } else {
    if (theZombieType == ZombieType::Of<Zombies::Zamboni>()) {
      return false;
    }

    if (theGridX == 0 && mBoard->mScenery.StageHasPool()) {
      return false;
    }
  }

  if (mBoard->mScenery.StageHasRoof() && theGridX == 0 && theGridY == 0) {
    return false;
  }
  if (theGridX == 4 && mBoard->mScenery.StageHasFog() && theZombieType == ZombieType::Of<Zombies::Balloon>()) {
    return false;
  }

  if (Is2x2Zombie(theZombieType) || theZombieType == ZombieType::Of<Zombies::Zamboni>() ||
      theZombieType == ZombieType::Of<Zombies::Bobsled>() || theZombieType == ZombieType::Of<Zombies::PoleVaulter>()) {
    if (theGridX == 0) {
      return false;
    }
    if (theGridX == 1 && (mBoard->mScenery.StageHasPool() || theGridY == 0)) {
      return false;
    }
  }

  return true;
}

void CutScene::FindPlaceForStreetZombies(ZombieType theZombieType, std::array<std::array<bool, 5>, 5> &theZombieGrid, int &thePosX, int &thePosY) const {
  if (theZombieType == ZombieType::Of<Zombies::Bungee>()) {
    thePosX = 0;
    thePosY = 0;
    return;
  }

  int aPicksCount = 0;
  std::array<TodWeightedGridArray, 25> aPicks{};
  for (int aGridX = 0; aGridX < 5; aGridX++) {
    for (int aGridY = 0; aGridY < 5; aGridY++) {
      if (CanZombieGoInGridSpot(theZombieType, aGridX, aGridY, theZombieGrid)) {
        aPicks[aPicksCount].mX = aGridX;
        aPicks[aPicksCount].mY = aGridY;
        aPicks[aPicksCount].mWeight = 1;
        aPicksCount++;
      }
    }
  }

  if (aPicksCount == 0) {
    TodTrace("[LawnProject] - No place for street zombie!!");
    thePosX = 2;
    thePosY = 2;
  } else {
    TodWeightedGridArray const *aGrid = TodPickFromWeightedGridArray(std::span(aPicks).first(aPicksCount));
    if (!aGrid) {
      thePosX = 2;
      thePosY = 2;
      return;
    }
    thePosX = aGrid->mX;
    thePosY = aGrid->mY;
  }
}

void CutScene::FindAndPlaceZombie(ZombieType theZombieType, std::array<std::array<bool, 5>, 5> &theZombieGrid) const {
  int aGridX = 0;
  int aGridY = 0;
  FindPlaceForStreetZombies(theZombieType, theZombieGrid, aGridX, aGridY);
  if (aGridX < 0 || aGridX >= 5 || aGridY < 0 || aGridY >= 5) {
    return;
  }

  if (theZombieType != ZombieType::Of<Zombies::Bungee>()) {
    theZombieGrid[aGridX][aGridY] = true;
  }
  if (Is2x2Zombie(theZombieType) && aGridX > 0 && aGridY > 0) {
    TOD_ASSERT(aGridX > 0 && aGridY > 0);
    theZombieGrid[aGridX - 1][aGridY] = true;
    theZombieGrid[aGridX][aGridY - 1] = true;
    theZombieGrid[aGridX - 1][aGridY - 1] = true;
  }

  PlaceAZombie(theZombieType, aGridX, aGridY);
  if (theZombieType == ZombieType::Of<Zombies::Bungee>() && mApp->IsBungeeBlitzLevel()) {
    PlaceAZombie(ZombieType::Of<Zombies::Bungee>(), 1, aGridY);
    PlaceAZombie(ZombieType::Of<Zombies::Bungee>(), 2, aGridY);
  }
}

bool CutScene::Is2x2Zombie(ZombieType theZombieType) {
  return Zombie::HasTrait(theZombieType, ZombieTraits::GARGANTUAR);
}

void CutScene::PreloadResources() {
  TodHesitationBracket const aPreloadTrace("[LawnProject] - PreCutscene PreloadResources");

  if (mPreloaded) {
    return;
  }
  mPreloaded = true;

  PerfTimer aTimer;
  aTimer.Start();

  PreloadWaveZombies();
  PreloadPlants();
  PreloadLevelReanims();
  if (mApp->mGameMode == GameMode::GAMEMODE_UPSELL) {
    PreloadUpsellResources();
  }
  if (mApp->mGameMode == GameMode::GAMEMODE_INTRO) {
    PreloadIntroResources();
  }

  PlaceStreetZombies();
}

void CutScene::PreloadWaveZombies() const {
  for (int aWave = 0; aWave < mBoard->mWaves.mNumWaves && aWave < MAX_ZOMBIE_WAVES; aWave++) {
    for (ZombieType const aZombieType : mBoard->mWaves.mZombiesInWave[aWave]) {
      if (aZombieType == ZombieType()) {
        break;
      }
      if (!aZombieType) {
        continue;
      }
      Zombie::PreloadZombieResources(aZombieType);
    }
  }
}

void CutScene::PreloadPlants() const {
  for (SeedType const aSeedType : AllPlants()) {
    if (mApp->SeedTypeAvailable(aSeedType)) {
      Plant::PreloadPlantResources(aSeedType);
    }
  }

  const SeedType anAwardSeed = GetAdventureLevel(mBoard->mLevel).GetAwardSeed();
  if (mApp->IsFirstTimeAdventureMode() && anAwardSeed != SeedType()) {
    Plant::PreloadPlantResources(anAwardSeed);
  }
  if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_ZEN_GARDEN) {
    Plant::PreloadPlantResources(SeedType::Of<Plants::Sprout>());
    Plant::PreloadPlantResources(SeedType::Of<Plants::Marigold>());
  }
}

void CutScene::PreloadLevelReanims() const {
  if (mCrazyDaveDialogStart != -1) {
    ReanimatorEnsureDefinitionLoaded(ReanimationType::REANIM_CRAZY_DAVE, true);
  }
  if (mApp->mPlayerInfo->mPurchases[static_cast<int>(StoreItem::STORE_ITEM_RAKE)] != 0) {
    ReanimatorEnsureDefinitionLoaded(ReanimationType::REANIM_RAKE, true);
  }

  if (mBoard->mScenery.StageHasRoof()) {
    ReanimatorEnsureDefinitionLoaded(ReanimationType::REANIM_ROOF_CLEANER, true);
  } else {
    ReanimatorEnsureDefinitionLoaded(ReanimationType::REANIM_LAWNMOWER, true);
  }
  if (mBoard->mScenery.StageHasPool()) {
    ReanimatorEnsureDefinitionLoaded(ReanimationType::REANIM_SPLASH, true);
    ReanimatorEnsureDefinitionLoaded(ReanimationType::REANIM_POOL_CLEANER, true);
  }

  if (mBoard->mBank.CanDropLoot()) {
    ReanimatorEnsureDefinitionLoaded(ReanimationType::REANIM_COIN_SILVER, true);
    ReanimatorEnsureDefinitionLoaded(ReanimationType::REANIM_COIN_GOLD, true);
    ReanimatorEnsureDefinitionLoaded(ReanimationType::REANIM_DIAMOND, true);
  }

  if (mSodTime > 0) {
    ReanimatorEnsureDefinitionLoaded(ReanimationType::REANIM_SODROLL, true);
  }
  for (ReanimationType const aReanim : mApp->GetLevelDefinition().mReanims) {
    ReanimatorEnsureDefinitionLoaded(aReanim, true);
  }
}

void CutScene::PreloadUpsellResources() {
  for (const char *aGroup : {
           "DelayLoad_Background3",
           "DelayLoad_Background4",
           "DelayLoad_Background5",
           "DelayLoad_ChallengeScreen",
       }) {
    TodLoadResources(aGroup);
  }
  for (ZombieType const aZombieType : {
           ZombieType::Of<Zombies::Normal>(),
           ZombieType::Of<Zombies::Conehead>(),
           ZombieType::Of<Zombies::Buckethead>(),
           ZombieType::Of<Zombies::Zamboni>(),
           ZombieType::Of<Zombies::Pogo>(),
           ZombieType::Of<Zombies::Balloon>(),
           ZombieType::Of<Zombies::Catapult>(),
       }) {
    Zombie::PreloadZombieResources(aZombieType);
  }
  for (SeedType const aSeedType : {
           SeedType::Of<Plants::Squash>(),
           SeedType::Of<Plants::Threepeater>(),
           SeedType::Of<Plants::MagnetShroom>(),
           SeedType::Of<Plants::LilyPad>(),
           SeedType::Of<Plants::Torchwood>(),
           SeedType::Of<Plants::Spikeweed>(),
           SeedType::Of<Plants::TangleKelp>(),
           SeedType::Of<Plants::Sunflower>(),
           SeedType::Of<Plants::Peashooter>(),
           SeedType::Of<Plants::SunShroom>(),
           SeedType::Of<Plants::FlowerPot>(),
           SeedType::Of<Plants::Plantern>(),
           SeedType::Of<Plants::FumeShroom>(),
           SeedType::Of<Plants::Cactus>(),
           SeedType::Of<Plants::PuffShroom>(),
           SeedType::Of<Plants::SeaShroom>(),
           SeedType::Of<Plants::CabbagePult>(),
           SeedType::Of<Plants::Wallnut>(),
           SeedType::Of<Plants::Chomper>(),
       }) {
    Plant::PreloadPlantResources(aSeedType);
  }
}

void CutScene::PreloadIntroResources() {
  TodLoadResources("DelayLoad_Background3");
  TodLoadResources("DelayLoad_Credits");
  for (ZombieType const aZombieType : {
           ZombieType::Of<Zombies::Normal>(),
           ZombieType::Of<Zombies::Conehead>(),
           ZombieType::Of<Zombies::Buckethead>(),
           ZombieType::Of<Zombies::Zamboni>(),
       }) {
    Zombie::PreloadZombieResources(aZombieType);
  }
  for (SeedType const aSeedType : {
           SeedType::Of<Plants::Sunflower>(),
           SeedType::Of<Plants::Peashooter>(),
           SeedType::Of<Plants::Squash>(),
           SeedType::Of<Plants::Threepeater>(),
           SeedType::Of<Plants::LilyPad>(),
           SeedType::Of<Plants::Torchwood>(),
           SeedType::Of<Plants::Spikeweed>(),
           SeedType::Of<Plants::TangleKelp>(),
       }) {
    Plant::PreloadPlantResources(aSeedType);
  }
}

void CutScene::PlaceStreetZombies() {
  if (mPlacedZombies) {
    return;
  }

  mPlacedZombies = true;
  if (mApp->IsFinalBossLevel()) {
    return;
  }

  int aTotalZombieCount = 0;
  TypeArray<Zombie, int> aZombieTypeCount = {0};
  TOD_ASSERT(mBoard->mWaves.mNumWaves <= MAX_ZOMBIE_WAVES);

  for (int aWave = 0; aWave < mBoard->mWaves.mNumWaves && aWave < MAX_ZOMBIE_WAVES; aWave++) {
    for (int aZombieIndex = 0; aZombieIndex < MAX_ZOMBIES_IN_WAVE; aZombieIndex++) {
      ZombieType const aZombieType = mBoard->mWaves.mZombiesInWave[aWave][aZombieIndex];
      if (aZombieType == ZombieType()) {
        break;
      }
      if (aZombieType == ZombieType::Of<Zombies::Flag>() ||
          (aZombieType == ZombieType::Of<Zombies::Yeti>() && !mApp->IsStormyNightLevel()) ||
          (aZombieType == ZombieType::Of<Zombies::Bobsled>() && mApp->mGameMode != GameMode::GAMEMODE_CHALLENGE_BOBSLED_BONANZA)) {
        continue;
      }

      TOD_ASSERT(aZombieType);

      ++aZombieTypeCount[aZombieType];
      ++aTotalZombieCount;
      if (aZombieType == ZombieType::Of<Zombies::Bungee>() || aZombieType == ZombieType::Of<Zombies::Bobsled>()) {
        aZombieTypeCount[aZombieType] = 1;
      }
    }
  }

  if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_LAST_STAND) {
    for (ZombieType const aZombieType : ZombieType::All()) {
      if (aZombieType != ZombieType::Of<Zombies::Yeti>() && mBoard->mWaves.mZombieAllowed[aZombieType]) {
        aZombieTypeCount[aZombieType] = std::max(aZombieTypeCount[aZombieType], 1);
      }
    }
  }
  if (mBoard->mScenery.StageHasPool()) {
    aZombieTypeCount[ZombieType::Of<Zombies::DuckyTube>()] = 1;
  }

  std::array<std::array<bool, 5>, 5> aZombieGrid = {false};
  int aPreviewCapacity = 10;
  if (mApp->IsLittleTroubleLevel()) {
    aPreviewCapacity = 15;
  } else if ((mApp->IsStormyNightLevel() && mApp->IsAdventureMode()) || mApp->IsMiniBossLevel()) {
    aPreviewCapacity = 18;
  }

  for (ZombieType const aZombieType : ZombieType::All()) {
    if ((aZombieTypeCount[aZombieType] != 0) &&
        (Is2x2Zombie(aZombieType) || aZombieType == ZombieType::Of<Zombies::Zamboni>())) {
      FindAndPlaceZombie(aZombieType, aZombieGrid);
    }
  }
  for (ZombieType const aZombieType : ZombieType::All()) {
    if ((aZombieTypeCount[aZombieType] != 0) && !Is2x2Zombie(aZombieType) &&
        aZombieType != ZombieType::Of<Zombies::Zamboni>()) {
      int const aZombieNumInWave = aZombieTypeCount[aZombieType];
      int aZombiePreviewNum = aZombieNumInWave * aPreviewCapacity / std::max(aTotalZombieCount, 1);
      aZombiePreviewNum = ClampInt(aZombiePreviewNum, 1, aZombieNumInWave);
      for (int i = 0; i < aZombiePreviewNum; i++) {
        FindAndPlaceZombie(aZombieType, aZombieGrid);
      }
    }
  }
}

void CutScene::PlaceLawnItems() {
  if (mPlacedLawnItems) {
    return;
  }
  mPlacedLawnItems = true;

  if (!IsSurvivalRepick()) {
    mBoard->InitLawnMowers();
    AddFlowerPots();
  }

  if (!IsSurvivalRepick()) {
    mBoard->mGrid.PlaceRake();
  }
}

bool CutScene::IsSurvivalRepick() const {
  return (mApp->IsSurvivalMode() && mBoard->mChallenge->mSurvivalStage > 0 &&
          mApp->mGameScene == GameScenes::SCENE_LEVEL_INTRO);
}

bool CutScene::IsNonScrollingCutscene() const {
  return mApp->HasTrait(GameModeTraits::NO_STREET_INTRO);
}

bool CutScene::IsScrolledLeftAtStart() const {
  if (mBoard->mChallenge->mSurvivalStage > 0 && mApp->IsSurvivalMode()) {
    return false;
  }

  return !IsNonScrollingCutscene();
}

bool CutScene::CanGetPacketUpgrade() const {
  int const aCost = StoreScreen::GetItemCost(*mApp->mPlayerInfo, StoreItem::STORE_ITEM_PACKET_UPGRADE);

  return mApp->mPlayerInfo->mPurchases[StoreItem::STORE_ITEM_PACKET_UPGRADE] == 0 &&
         mApp->mPlayerInfo->mCoins >= aCost && mApp->mPlayerInfo->mDidntPurchasePacketUpgrade < 2;
}

bool CutScene::CanGetSecondPacketUpgrade() const {
  int const aCost = StoreScreen::GetItemCost(*mApp->mPlayerInfo, StoreItem::STORE_ITEM_PACKET_UPGRADE);

  return mApp->mPlayerInfo->mPurchases[StoreItem::STORE_ITEM_PACKET_UPGRADE] == 1 &&
         mApp->mPlayerInfo->mCoins >= aCost && mApp->mPlayerInfo->mDidntPurchasePacketUpgrade < 2;
}

bool CutScene::CanGetPacketUpgrade(int theUpgradeIndex) const {
  int const aCost = StoreScreen::GetItemCost(*mApp->mPlayerInfo, StoreItem::STORE_ITEM_PACKET_UPGRADE);

  return mApp->mPlayerInfo->mPurchases[StoreItem::STORE_ITEM_PACKET_UPGRADE] == theUpgradeIndex &&
         mApp->mPlayerInfo->mCoins >= aCost && mApp->mPlayerInfo->mDidntPurchasePacketUpgrade < 2;
}

void CutScene::StartLevelIntro() {
  mCutsceneTime = 0;
  mBoard->mSeedBank->Move(SEED_BANK_OFFSET_X, -IMAGE_SEEDBANK->GetHeight());
  mBoard->mMenuButton->mBtnNoDraw = true;
  mApp->mSeedChooserScreen->mMouseVisible = false;
  mApp->mSeedChooserScreen->Move(0, SEED_CHOOSER_OFFSET_Y);
  mApp->mSeedChooserScreen->mMenuButton->mBtnNoDraw = true;
  mBoard->mTools.mShowShovel = false;
  mBoard->mSeedBank->mCutSceneDarken = 255;
  mPlacedZombies = false;
  mPreloaded = false;
  mPlacedLawnItems = false;
  mApp->mWidgetManager->SetFocus(mBoard);

  InitSod();
  mBoard->mGrid.mEnableGraveStones = false;
  mGraveStoneTime = GetGraveStoneDuration();
  mReadySetPlantTime = GetReadySetPlantDuration();
  mLawnMowerTime = IsSurvivalRepick() ? 0 : 550;
  InitCrazyDaveDialog();
  mFogTime = mBoard->mScenery.StageHasFog()
                 ? TIME_FOG_ROLL_IN - mSodTime - mLawnMowerTime - TIME_READY_SET_PLANT_START + 2000
                 : 0;
  mBossTime = mApp->IsFinalBossLevel() ? 4000 : 0;

  if (IsScrolledLeftAtStart()) {
    mBoard->Move(mBoard->GetHouseCameraX(), 0);
  }
  if (IsNonScrollingCutscene() && mCrazyDaveTime == 0) {
    CancelIntro();
    return;
  }

  if (mApp->HasTrait(GameModeTraits::FINAL_BOSS | GameModeTraits::SCARY_POTTER | GameModeTraits::WALLNUT_BOWLING)) {
    PreloadResources();
    PlaceLawnItems();
  }

  std::string const aHouseMessage = TodReplaceString(GetHouseMessage(), "{PLAYER}", mApp->mPlayerInfo->mName);
  if (!aHouseMessage.empty()) {
    mBoard->mTutorial.DisplayAdvice(aHouseMessage, MessageStyle::MESSAGE_STYLE_HOUSE_NAME, AdviceType::ADVICE_NONE);
  }

  StartIntroMusic();
}

void CutScene::InitSod() {
  int const aLevel = mBoard->mLevel;
  if (mApp->IsFirstTimeAdventureMode() && (aLevel == 1 || aLevel == 2 || aLevel == 4)) {
    mSodTime = TIME_ROLL_SOD_END - TIME_ROLL_SOD_START;
    mBoard->mScenery.mSodPosition = 0;
  } else {
    mSodTime = 0;
    mBoard->mScenery.mSodPosition = 1000;
  }
}

int CutScene::GetGraveStoneDuration() const {
  if (!mBoard->mScenery.StageHasGraveStones() || IsSurvivalRepick() ||
      (mApp->IsAdventureMode() && mApp->IsWhackAZombieLevel())) {
    return 0;
  }

  return TIME_GRAVE_STONE_END - TIME_GRAVE_STONE_START;
}

int CutScene::GetReadySetPlantDuration() const {
  if (mApp->IsFirstTimeAdventureMode() && mBoard->mLevel <= 2) {
    return 0;
  }

  if (mApp->HasTrait(GameModeTraits::NO_READY_SET_PLANT)) {
    return 0;
  }

  return TIME_READY_SET_PLANT_END - TIME_READY_SET_PLANT_START;
}

// Decides what Crazy Dave says before the level and prepares the board for it.
void CutScene::InitCrazyDaveDialog() {
  int const aDialogStart = mApp->IsAdventureMode() ? GetAdventureDaveDialog() : GetChallengeDaveDialog();
  if (aDialogStart != -1) {
    mCrazyDaveDialogStart = aDialogStart;
  }

  if (mApp->IsWallnutBowlingLevel() && mApp->IsAdventureMode()) {
    if (!mApp->IsFirstTimeAdventureMode()) {
      mBoard->mChallenge->mWallnutBowling.mShowLine = true;
    }
    mBoard->mTools.mShowShovel = true;
  } else if (mApp->mGameMode == GameMode::GAMEMODE_UPSELL) {
    mUpsellHideBoard = true;
    mBoard->mMenuButton->mBtnNoDraw = false;
  } else if (mApp->mGameMode == GameMode::GAMEMODE_TREE_OF_WISDOM && aDialogStart != -1) {
    mBoard->mStoreButton->mBtnNoDraw = true;
  }

  if (mCrazyDaveDialogStart != -1) {
    mCrazyDaveTime = TIME_EARLY_DAVE_LEAVE_END - TIME_PAN_RIGHT_START;
    if (mApp->IsFinalBossLevel() && mApp->IsAdventureMode()) {
      mCrazyDaveTime += 4000;
    }
  }
}

// @return The index of Crazy Dave's first message, or -1 if Dave does not show up
int CutScene::GetAdventureDaveDialog() const {
  int const aLevel = mBoard->mLevel;
  bool const aIsFirstTime = mApp->IsFirstTimeAdventureMode();
  bool const aIsRestart = mBoard->mCompletion.mPrevBoardResult == BoardResult::BOARDRESULT_LOST ||
                          mBoard->mCompletion.mPrevBoardResult == BoardResult::BOARDRESULT_RESTART;

  if (aIsFirstTime && aLevel == 11) {
    return 201;
  }
  if (aIsFirstTime && aLevel == 12) {
    return 1401;
  }
  if (aIsFirstTime && aLevel >= 13 && aLevel <= 24 && aLevel != 15 && aLevel != 20 && aLevel != 21 && CanGetPacketUpgrade()) {
    return 1501;
  }
  if (aIsFirstTime && aLevel >= 16 && aLevel <= 24 && aLevel != 20 && aLevel != 21 && CanGetSecondPacketUpgrade()) {
    return 1551;
  }
  if (mApp->IsWallnutBowlingLevel()) {
    return aIsFirstTime ? 2400 : 2411;
  }
  if (aIsFirstTime && aLevel == 21) {
    return 501;
  }
  if (mApp->IsWhackAZombieLevel()) {
    return 401;
  }
  if (mApp->IsLittleTroubleLevel()) {
    return 701;
  }
  if (aIsFirstTime && aLevel == 31) {
    return 801;
  }
  if (mApp->IsScaryPotterLevel()) {
    return 2500;
  }
  if (mApp->IsStormyNightLevel()) {
    return 1101;
  }
  if (aIsFirstTime && aLevel == 41) {
    return 1201;
  }
  if (mApp->IsBungeeBlitzLevel()) {
    return aIsFirstTime ? 1301 : 1304;
  }
  if (!aIsFirstTime && aLevel == 1) {
    return 1601;
  }
  if (mApp->IsFinalBossLevel() && !aIsRestart) {
    return 2300;
  }
  return -1;
}

// @return The index of Crazy Dave's first message, or -1 if Dave does not show up
int CutScene::GetChallengeDaveDialog() const {
  switch (mApp->mGameMode) {
  case GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_1:
    return 2200;

  case GameMode::GAMEMODE_UPSELL:
    return 3300;

  case GameMode::GAMEMODE_SCARY_POTTER_1:
    return mApp->HasBeatenChallenge(GameMode::GAMEMODE_SCARY_POTTER_1) ? -1 : 3000;

  case GameMode::GAMEMODE_TREE_OF_WISDOM:
    return mApp->mPlayerInfo->mPurchases[static_cast<int>(StoreItem::STORE_ITEM_TREE_FOOD)] < PURCHASE_COUNT_OFFSET ? 3200 : -1;

  default:
    return -1;
  }
}

// @return The title shown while the street is, still with a placeholder for the player's name
std::string CutScene::GetHouseMessage() const {
  if (mCrazyDaveTime > 0 || mApp->mGameMode == GameMode::GAMEMODE_INTRO) {
    return "";
  }

  if (!mApp->IsAdventureMode()) {
    return mApp->GetCurrentChallengeDef().mChallengeName;
  }

  switch (mBoard->mScenery.mBackground) {
  case BackgroundType::BACKGROUND_1_DAY:
  case BackgroundType::BACKGROUND_2_NIGHT:
    return TodStringTranslate("[PLAYERS_HOUSE]");

  case BackgroundType::BACKGROUND_3_POOL:
  case BackgroundType::BACKGROUND_4_FOG:
    return TodStringTranslate("[PLAYERS_BACKYARD]");

  case BackgroundType::BACKGROUND_5_ROOF:
  case BackgroundType::BACKGROUND_6_BOSS:
    return TodStringTranslate("[PLAYERS_ROOF]");

  default:
    TOD_ASSERT(false);
    return "";
  }
}

void CutScene::StartIntroMusic() const {
  const std::optional<MusicTune> aLevelTune = mApp->GetLevelDefinition().mIntroMusic;
  if (aLevelTune == MusicTune::MUSIC_TUNE_NONE || (!aLevelTune && mCrazyDaveTime <= 0 && mApp->IsFinalBossLevel())) {
    mApp->mMusic->StopAllMusic();
  } else if (aLevelTune) {
    mApp->mMusic->MakeSureMusicIsPlaying(*aLevelTune);
  } else if (mCrazyDaveTime > 0) {
    mApp->mMusic->MakeSureMusicIsPlaying(MusicTune::MUSIC_TUNE_TITLE_CRAZY_DAVE_MAIN_THEME);
  } else {
    mApp->mMusic->MakeSureMusicIsPlaying(MusicTune::MUSIC_TUNE_CHOOSE_YOUR_SEEDS);
  }
}

bool CutScene::IsBeforePreloading() const {
  return mApp->mGameScene == GameScenes::SCENE_LEVEL_INTRO && !mPreloaded;
}

void CutScene::CancelIntro() {
  PreloadResources();
  PlaceStreetZombies();
  if (mCutsceneTime < mCrazyDaveTime + TIME_PAN_RIGHT_END) {
    mCutsceneTime = TIME_SEED_CHOSER_SLIDE_ON_END + mCrazyDaveTime - 20;
    if (!IsNonScrollingCutscene()) {
      mBoard->Move(mBoard->GetStreetCameraX(), 0);
    }
    if (mBoard->mTutorial.mAdvice->mMessageStyle == MessageStyle::MESSAGE_STYLE_HOUSE_NAME) {
      mBoard->mTutorial.ClearAdvice(AdviceType::ADVICE_NONE);
    }

    if (mCrazyDaveDialogStart != -1) {
      if (mApp->mCrazyDaveState == CrazyDaveState::CRAZY_DAVE_OFF) {
        mApp->CrazyDaveEnter();
      }
      mApp->mCrazyDaveMessageIndex = mCrazyDaveDialogStart;
    }
    while (mApp->mCrazyDaveMessageIndex != -1) {
      AdvanceCrazyDaveDialog(true);
    }

    if (mBoard->mLevel == 5) {
      for (Plant *aPlant : mBoard->Plants()) {
        aPlant->Die();
      }
      mBoard->mChallenge->mWallnutBowling.mShowLine = true;
    }
  }
  mApp->CrazyDaveDie();

  if (mCutsceneTime > mCrazyDaveTime + TIME_PAN_LEFT_START || !mBoard->ChooseSeedsOnCurrentLevel()) {
    mCutsceneTime = TIME_INTRO_END + mLawnMowerTime + mSodTime + mGraveStoneTime + mCrazyDaveTime + mFogTime +
                    mBossTime + mReadySetPlantTime - 20;

    PlaceLawnItems();
    if (mApp->IsStormyNightLevel()) {
      mBoard->mChallenge->mChallengeStateCounter = 0;
    }
    if (mApp->IsFinalBossLevel()) {
      mBoard->mChallenge->mFinalBoss.Enter();
    }
    if (!mApp->HasTrait(GameModeTraits::NO_SEED_BANK)) {
      mBoard->mSeedBank->Move(SEED_BANK_OFFSET_X_END, 0);
    }

    mBoard->mGrid.mEnableGraveStones = true;
    ShowShovel();

    if (mApp->IsFinalBossLevel()) {
      mApp->mMusic->StartGameMusic();
    }

    if (mBoard->mFog.mFogBlownCountDown > 0) {
      mBoard->mFog.mFogBlownCountDown = 0;
      mBoard->mFog.mFogOffset = 0;
    }

    if (mBoard->mTutorial.mTutorialState != TutorialState::TUTORIAL_ZEN_GARDEN_PICKUP_WATER) {
      mBoard->mMenuButton->mBtnNoDraw = false;
    }
    mApp->mSoundSystem->StopFoley(FoleyType::FOLEY_DIGGER);
  }
}

void CutScene::AddGraveStoneParticles() const {
  for (GridItem const *aGridItem : mBoard->GridItems()) {
    if (aGridItem->mGridItemType == GridItemType::GRIDITEM_GRAVESTONE) {
      aGridItem->AddGraveStoneParticles();
    }
  }
}

void CutScene::AddFlowerPots() const {
  int aPotColumns = GetAdventureLevel(mBoard->mLevel).mFlowerPotColumns;
  if (aPotColumns == 0 && mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_COLUMN) {
    aPotColumns = 8;
  } else if (aPotColumns == 0 && mBoard->mScenery.StageHasRoof()) {
    aPotColumns = 3;
  }

  for (int x = 0; x < aPotColumns; x++) {
    for (int y = 0; y < MAX_GRID_SIZE_Y; y++) {
      if (mBoard->mGrid.CanPlantAt(x, y, SeedType::Of<Plants::FlowerPot>()) == PlantingReason::PLANTING_OK) {
        mBoard->NewPlant(x, y, SeedType::Of<Plants::FlowerPot>(), SeedType());
      }
    }
  }
}

int CutScene::CalcPosition(int theTimeStart, int theTimeEnd, int thePositionStart, int thePositionEnd) const {
  return TodAnimateCurve(theTimeStart, theTimeEnd, mCutsceneTime, thePositionStart, thePositionEnd,
                         TodCurves::CURVE_EASE_IN_OUT);
}

void CutScene::AnimateBoard() {
  int const aTimePanRightEnd = TIME_PAN_RIGHT_END + mCrazyDaveTime;
  int const aTimePanLeftStart = TIME_PAN_LEFT_START + mCrazyDaveTime;
  int const aTimePanLeftEnd = TIME_PAN_LEFT_END + mCrazyDaveTime;

  if (mCrazyDaveTime > 0) {
    AnimateCrazyDave(aTimePanLeftEnd);
  }
  PanToStreet();
  if (mBoard->ChooseSeedsOnCurrentLevel()) {
    AnimateSeedChooser();
  }
  if (mCutsceneTime > aTimePanLeftStart) {
    mBoard->Move(CalcPosition(aTimePanLeftStart, aTimePanLeftEnd, mBoard->GetStreetCameraX(), 0), 0);
  }
  AnimateSeedBank();
  if (mSodTime > 0) {
    AnimateSod();
  }

  if (mGraveStoneTime > 0 && mCutsceneTime == mSodTime + TIME_GRAVE_STONE_START + mCrazyDaveTime) {
    mBoard->mGrid.mEnableGraveStones = true;
    AddGraveStoneParticles();
  }

  if (mCutsceneTime == aTimePanLeftStart) {
    PlaceLawnItems();
  }

  if (!IsSurvivalRepick()) {
    AnimateLawnMowers();
  }

  if (mBoard->mFog.mFogBlownCountDown > 0) {
    int const aTimeFogRollIn = TIME_FOG_ROLL_IN + mSodTime + mGraveStoneTime + mCrazyDaveTime;
    if (mCutsceneTime > aTimeFogRollIn) {
      mBoard->mFog.mFogBlownCountDown = std::min(mBoard->mFog.mFogBlownCountDown, 200);
      mBoard->mFog.mFogBlownCountDown--;
    }
  }

  if (mApp->IsStormyNightLevel() && (mCutsceneTime == aTimePanRightEnd - 1000 || mCutsceneTime == aTimePanLeftEnd)) {
    mBoard->mChallenge->mChallengeState = ChallengeState::STATECHALLENGE_STORM_FLASH_2;
    mBoard->mChallenge->mChallengeStateCounter = 310;
  }

  if (mBossTime > 0) {
    int const aTimeBossEnter = TIME_READY_SET_PLANT_START + mLawnMowerTime + mCrazyDaveTime;
    if (mCutsceneTime == aTimeBossEnter) {
      mBoard->mChallenge->mFinalBoss.Enter();
    }
  }

  if (mApp->IsFinalBossLevel() && mCutsceneTime == TIME_SEED_BANK_ON_START + GetSeedBankDelay()) {
    mApp->mMusic->StartGameMusic();
  }

  AnnounceReadySetPlant();
  mApp->mSeedChooserScreen->mParent->BringToFront(mApp->mSeedChooserScreen.get());
}

void CutScene::AnimateCrazyDave(int theTimePanLeftEnd) {
  if (mCutsceneTime == TIME_EARLY_DAVE_ENTER_START) {
    mApp->CrazyDaveEnter();
    if (mApp->mGameMode == GameMode::GAMEMODE_UPSELL) {
      Reanimation *aDaveReanim = mApp->ReanimationTryToGet(mApp->mCrazyDaveReanimID);
      if (aDaveReanim) {
        aDaveReanim->PlayReanim("anim_enterup", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 0, 12);
        aDaveReanim->SetPosition(150, 70);
      }
    }
  }

  if (mCutsceneTime == TIME_EARLY_DAVE_ENTER_END && mCrazyDaveDialogStart != -1) {
    mApp->CrazyDaveTalkIndex(mCrazyDaveDialogStart);
    mCrazyDaveDialogStart = -1;
  }

  if (mCutsceneTime == TIME_EARLY_DAVE_LEAVE_END && IsNonScrollingCutscene()) {
    mCutsceneTime = theTimePanLeftEnd;
  }
}

void CutScene::PanToStreet() const {
  int const aTimePanRightStart = TIME_PAN_RIGHT_START + mCrazyDaveTime;
  int const aTimePanRightEnd = TIME_PAN_RIGHT_END + mCrazyDaveTime;
  int const aStartX = IsScrolledLeftAtStart() ? mBoard->GetHouseCameraX() : 0;
  if (mCutsceneTime <= aTimePanRightStart) {
    mBoard->Move(aStartX, 0);
  } else if (mCutsceneTime <= aTimePanRightEnd) {
    mBoard->Move(CalcPosition(aTimePanRightStart, aTimePanRightEnd, aStartX, mBoard->GetStreetCameraX()), 0);
  }
}

void CutScene::AnimateSeedChooser() const {
  int const aTimeSeedChoserSlideOnStart = TIME_SEED_CHOSER_SLIDE_ON_START + mCrazyDaveTime;
  int const aTimeSeedChoserSlideOnEnd = TIME_SEED_CHOSER_SLIDE_ON_END + mCrazyDaveTime;
  SeedChooserScreen *aSeedChoser = mApp->mSeedChooserScreen.get();

  if (mCutsceneTime > aTimeSeedChoserSlideOnStart && mCutsceneTime <= aTimeSeedChoserSlideOnEnd) {
    aSeedChoser->Move(
        0, CalcPosition(aTimeSeedChoserSlideOnStart, aTimeSeedChoserSlideOnEnd, SEED_CHOOSER_OFFSET_Y, 0));
    aSeedChoser->mMenuButton->mY =
        CalcPosition(aTimeSeedChoserSlideOnStart, aTimeSeedChoserSlideOnEnd, -50, -10);
    aSeedChoser->mMenuButton->mBtnNoDraw = false;
  }

  int const aTimeSeedChoserSlideOffStart = TIME_SEED_CHOSER_SLIDE_OFF_START + mCrazyDaveTime;
  int const aTimeSeedChoserSlideOffEnd = TIME_SEED_CHOSER_SLIDE_OFF_END + mCrazyDaveTime;
  if (mCutsceneTime > aTimeSeedChoserSlideOffStart && mCutsceneTime <= aTimeSeedChoserSlideOffEnd) {
    aSeedChoser->Move(
        0, CalcPosition(aTimeSeedChoserSlideOffStart, aTimeSeedChoserSlideOffEnd, 0, SEED_CHOOSER_OFFSET_Y));
    aSeedChoser->mMenuButton->mDisabled = true;
  }
}

// @return How much later than usual the seed bank slides on
int CutScene::GetSeedBankDelay() const {
  if (mBoard->ChooseSeedsOnCurrentLevel()) {
    return mCrazyDaveTime;
  }

  return mBossTime + mFogTime + mGraveStoneTime + mSodTime - TIME_SEED_CHOSER_SLIDE_ON_START + TIME_PAN_LEFT_END +
         mCrazyDaveTime;
}

void CutScene::AnimateSeedBank() {
  int const aTimeSeedBankOnStart = TIME_SEED_BANK_ON_START + GetSeedBankDelay();
  int const aTimeSeedBankOnEnd = TIME_SEED_BANK_ON_END + GetSeedBankDelay();
  if (!mApp->HasTrait(GameModeTraits::NO_SEED_BANK) && mCutsceneTime > aTimeSeedBankOnStart &&
      mCutsceneTime <= aTimeSeedBankOnEnd) {
    int const aSeedBankY = CalcPosition(aTimeSeedBankOnStart, aTimeSeedBankOnEnd, -IMAGE_SEEDBANK->GetHeight(), 0);
    mBoard->mSeedBank->Move(SEED_BANK_OFFSET_X, aSeedBankY);
  }
  int const aTimeSeedBankRightStart = TIME_SEED_BANK_RIGHT_START + mCrazyDaveTime;
  int const aTimeSeedBankRightEnd = TIME_SEED_BANK_RIGHT_END + mCrazyDaveTime;
  if (mCutsceneTime > aTimeSeedBankRightStart) {
    int const aSeedBankX =
        CalcPosition(aTimeSeedBankRightStart, aTimeSeedBankRightEnd, SEED_BANK_OFFSET_X, SEED_BANK_OFFSET_X_END);
    int const aDarken = TodAnimateCurve(aTimeSeedBankRightStart, aTimeSeedBankRightEnd, mCutsceneTime, 255, 128,
                                        TodCurves::CURVE_EASE_OUT);
    mBoard->mSeedBank->mCutSceneDarken = aDarken;
    mBoard->mSeedBank->Move(aSeedBankX, mBoard->mSeedBank->mY);
  }
}

void CutScene::AnimateSod() {
  int const aTimeRollSodStart = TIME_ROLL_SOD_START + mCrazyDaveTime;
  int const aTimeRollSodEnd = TIME_ROLL_SOD_END + mCrazyDaveTime;
  mBoard->mScenery.mSodPosition =
      TodAnimateCurve(aTimeRollSodStart, aTimeRollSodEnd, mCutsceneTime, 0, 1000, TodCurves::CURVE_LINEAR);

  if (mCutsceneTime == aTimeRollSodStart) {
    mApp->PlayFoley(FoleyType::FOLEY_DIGGER);
    if (mBoard->mLevel == 1) {
      AddSodRollReanim(0, 0);
      AddSodRollParticle(35, 348);
    } else if (mBoard->mLevel == 2) {
      AddSodRollReanim(0, -102);
      AddSodRollReanim(0, 111);
      AddSodRollParticle(35, 246);
      AddSodRollParticle(35, 459);
    } else if (mBoard->mLevel == 4) {
      AddSodRollReanim(-3, -198);
      AddSodRollReanim(-3, 203);
      AddSodRollParticle(32, 150);
      AddSodRollParticle(32, 511);
    }
  }

  if (mCutsceneTime == aTimeRollSodEnd) {
    mApp->mSoundSystem->StopFoley(FoleyType::FOLEY_DIGGER);
  }
}

void CutScene::AddSodRollReanim(int theX, int theY) const {
  mApp->AddReanimation(theX, theY, Board::MakeRenderOrder(RenderLayer::RENDER_LAYER_TOP, 0, 0),
                       ReanimationType::REANIM_SODROLL);
}

void CutScene::AddSodRollParticle(int theX, int theY) const {
  mApp->AddTodParticle(theX, theY, Board::MakeRenderOrder(RenderLayer::RENDER_LAYER_TOP, 0, 1),
                       ParticleEffect::PARTICLE_SOD_ROLL);
}

void CutScene::AnimateLawnMowers() const {
  for (int aGridY = 0; aGridY < MAX_GRID_SIZE_Y; aGridY++) {
    int const aTimeLawnMowerStart = TIME_LAWN_MOWER_START[aGridY] + mSodTime + mGraveStoneTime + mCrazyDaveTime;
    if (mCutsceneTime <= aTimeLawnMowerStart) {
      continue;
    }

    LawnMower *aLawnMower = mBoard->FindLawnMowerInRow(aGridY);
    if (aLawnMower) {
      aLawnMower->mVisible = true;
      aLawnMower->mPosX =
          CalcPosition(aTimeLawnMowerStart, aTimeLawnMowerStart + TIME_LAWN_MOWER_DURATION, -80, -21);
    }
  }
}

// Shows "Ready... Set... PLANT!", or just fades the music out on levels without it.
void CutScene::AnnounceReadySetPlant() const {
  int const aTimeReadySetPlant =
      TIME_READY_SET_PLANT_START + mLawnMowerTime + mSodTime + mGraveStoneTime + mCrazyDaveTime + mFogTime + mBossTime;
  if (mReadySetPlantTime > 0 && mCutsceneTime == aTimeReadySetPlant) {
    mApp->AddReanimation(400, 324, Board::MakeRenderOrder(RenderLayer::RENDER_LAYER_SCREEN_FADE, 0, 0),
                         ReanimationType::REANIM_READYSETPLANT);
    mApp->PlaySample(SOUND_READYSETPLANT);
    if (!mApp->IsFinalBossLevel()) {
      mApp->mMusic->FadeOut(150);
    }
  }
  if ((mReadySetPlantTime == 0 && mCutsceneTime == aTimeReadySetPlant - 2000) && (!mApp->IsFinalBossLevel())) {
    mApp->mMusic->FadeOut(200);
  }
}

void CutScene::ShowShovel() const {
  if (mApp->HasTrait(GameModeTraits::NO_SHOVEL)) {
    return;
  }

  if (!mApp->IsFirstTimeAdventureMode() || mBoard->mLevel > 4) {
    mBoard->mTools.mShowShovel = true;
  }
}

bool CutScene::IsInShovelTutorial() const {
  return mBoard->mTutorial.mTutorialState == TutorialState::TUTORIAL_SHOVEL_PICKUP ||
         mBoard->mTutorial.mTutorialState == TutorialState::TUTORIAL_SHOVEL_DIG ||
         mBoard->mTutorial.mTutorialState == TutorialState::TUTORIAL_SHOVEL_KEEP_DIGGING;
}

void CutScene::StartSeedChooser() {
  mApp->mSeedChooserScreen->mMouseVisible = true;
  mSeedChoosing = true;
  mApp->mWidgetManager->SetFocus(mApp->mSeedChooserScreen.get());
}

void CutScene::EndSeedChooser() {
  mApp->mSeedChooserScreen->mMouseVisible = false;
  mSeedChoosing = false;
  mCutsceneTime = mCrazyDaveTime + TIME_SEED_CHOSER_SLIDE_ON_END + 10;
  mApp->mWidgetManager->SetFocus(mBoard);
}

bool CutScene::IsShowingCrazyDave() const {
  return mApp->mGameScene == GameScenes::SCENE_LEVEL_INTRO &&
         (mCrazyDaveTime > 0 && mCutsceneTime < TIME_PAN_RIGHT_END + mCrazyDaveTime);
}

void CutScene::Update() {
  if (mPreUpdatingBoard) {
    return;
  }

  if (IsShowingCrazyDave() && (!mBoard->mPaused || mApp->mGameMode != GameMode::GAMEMODE_UPSELL)) {
    mApp->UpdateCrazyDave();
  }

  if (mBoard->mPaused) {
    return;
  }

  if (mApp->mGameScene == GameScenes::SCENE_ZOMBIES_WON) {
    mCutsceneTime += 10;
    UpdateZombiesWon();
    return;
  }

  if (mApp->mGameScene != GameScenes::SCENE_LEVEL_INTRO || mBoard->mDrawCount == 0) {
    return;
  }

  if (!mPreloaded) {
    PreloadResources();
  }
  if (!mPlacedZombies) {
    PlaceStreetZombies();
  }
  if (IsNonScrollingCutscene() || !mBoard->ChooseSeedsOnCurrentLevel()) {
    PlaceLawnItems();
  }

  bool aCutsceneTimeStop = false;
  if (mSeedChoosing || mApp->mCrazyDaveMessageIndex != -1 || IsInShovelTutorial()) {
    aCutsceneTimeStop = true;
  }
  if (mApp->mGameMode == GameMode::GAMEMODE_UPSELL) {
    UpdateUpsell();
    if (mApp->mCrazyDaveState != CrazyDaveState::CRAZY_DAVE_OFF &&
        mApp->mCrazyDaveState != CrazyDaveState::CRAZY_DAVE_ENTERING) {
      aCutsceneTimeStop = true;
    }
  }
  if (mApp->mGameMode == GameMode::GAMEMODE_INTRO) {
    mCutsceneTime += 10;
    UpdateIntro();
    return;
  }
  if (!aCutsceneTimeStop) {
    mCutsceneTime += 10;
    if (mCutsceneTime == TIME_SEED_CHOSER_SLIDE_ON_END + mCrazyDaveTime && mBoard->ChooseSeedsOnCurrentLevel()) {
      StartSeedChooser();
    }
  }

  int const aTimeStart = TIME_INTRO_END + mLawnMowerTime + mSodTime + mGraveStoneTime + mCrazyDaveTime + mFogTime +
                         mBossTime + mReadySetPlantTime;
  if (mCutsceneTime >= aTimeStart) {
    mBoard->RemoveCutsceneZombies();
    if (mBoard->mTutorial.mTutorialState != TutorialState::TUTORIAL_ZEN_GARDEN_PICKUP_WATER) {
      mBoard->mMenuButton->mBtnNoDraw = false;
    }

    ShowShovel();
    mApp->StartPlaying();
    return;
  }

  AnimateBoard();
}

void CutScene::StartZombiesWon() {
  mCutsceneTime = 0;
  mBoard->mMenuButton->mBtnNoDraw = true;
  mBoard->mTools.mShowShovel = false;
  mApp->mMusic->StopAllMusic();
  mBoard->StopAllZombieSounds();
  mApp->PlaySample(SOUND_LOSEMUSIC);
}

void CutScene::UpdateZombiesWon() {
  if (mCutsceneTime > LOST_TIME_PAN_RIGHT_START && mCutsceneTime <= LOST_TIME_PAN_RIGHT_END) {
    mBoard->Move(CalcPosition(LOST_TIME_PAN_RIGHT_START, LOST_TIME_PAN_RIGHT_END, 0, mBoard->GetHouseCameraX()), 0);
  }

  if (mCutsceneTime == LOST_TIME_BRAIN_GRAPHIC_START - 400 || mCutsceneTime == LOST_TIME_BRAIN_GRAPHIC_START - 900) {
    mApp->PlayFoley(FoleyType::FOLEY_CHOMP);
  }

  if (mCutsceneTime == LOST_TIME_BRAIN_GRAPHIC_START) {
    ReanimatorEnsureDefinitionLoaded(ReanimationType::REANIM_ZOMBIES_WON, true);
    int const aRenderPosition = Board::MakeRenderOrder(RenderLayer::RENDER_LAYER_SCREEN_FADE, 0, 0);
    Reanimation *aReanimation =
        mApp->AddReanimation(-mBoard->GetHouseCameraX(), 0, aRenderPosition, ReanimationType::REANIM_ZOMBIES_WON);
    aReanimation->mAnimRate = 12.0f;
    aReanimation->mLoopType = ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD;
    ReanimatorTrackInstance *aFullscreenTrack = aReanimation->GetTrackInstanceByName("fullscreen");
    if (aFullscreenTrack) {
      aFullscreenTrack->mTrackColor = Color::BLACK;
    }
    mZombiesWonReanimID = mApp->ReanimationGetID(aReanimation);
    aReanimation->SetFramesForLayer("ZombiesWon");
    mApp->PlayFoley(FoleyType::FOLEY_SCREAM);
  }

  Reanimation *aZombiesWonReanim = mApp->ReanimationTryToGet(mZombiesWonReanimID);
  if (aZombiesWonReanim && mCutsceneTime == LOST_TIME_BRAIN_GRAPHIC_SHAKE) {
    aZombiesWonReanim->SetShakeOverride("ZombiesWon", 1.0f);
  }
  if (aZombiesWonReanim && mCutsceneTime == LOST_TIME_BRAIN_GRAPHIC_CANCEL_SHAKE) {
    aZombiesWonReanim->SetShakeOverride("ZombiesWon", 0.0f);
  }
  if (aZombiesWonReanim && mCutsceneTime == LOST_TIME_BRAIN_GRAPHIC_END) {
    aZombiesWonReanim->SetFramesForLayer("anim_screen");
  }

  if (mCutsceneTime == LOST_TIME_END) {
    if (mApp->IsSurvivalMode()) {
      int const aFlagsCompleted = mBoard->mCompletion.GetSurvivalFlagsCompleted();
      std::string const aFlagsStr = LawnApp::Pluralize(aFlagsCompleted, "[ONE_FLAG]", "[COUNT_FLAGS]");
      std::string const aStr = TodReplaceString("[SURVIVAL_DEATH_MESSAGE]", "{FLAGS}", aFlagsStr);
      mApp->AddDialog(static_cast<int>(Dialogs::DIALOG_GAME_OVER), std::make_unique<GameOverDialog>(mApp, aStr, true));
    } else {
      mApp->AddDialog(static_cast<int>(Dialogs::DIALOG_GAME_OVER), std::make_unique<GameOverDialog>(mApp, "", false));
    }
  }
}

bool CutScene::IsCutSceneOver() const {
  TOD_ASSERT(mApp->mGameScene == GameScenes::SCENE_ZOMBIES_WON);
  return mCutsceneTime >= LOST_TIME_END;
}

void CutScene::ZombieWonClick() const {
  if (IsCutSceneOver() || mApp->mTodCheatKeys) {
    mApp->EndLevel();
  }
}

void CutScene::AdvanceCrazyDaveDialog(bool theJustSkipping) const {
  if (mApp->mGameMode == GameMode::GAMEMODE_UPSELL || mApp->mCrazyDaveMessageIndex == -1) {
    return;
  }

  if (mApp->mCrazyDaveMessageIndex == 2406 && !theJustSkipping) {
    mBoard->mTutorial.SetTutorialState(TutorialState::TUTORIAL_SHOVEL_PICKUP);
    mApp->CrazyDaveLeave();
    return;
  }
  if (mApp->mCrazyDaveMessageIndex == 3200) {
    mApp->mPlayerInfo->mPurchases[static_cast<int>(StoreItem::STORE_ITEM_TREE_FOOD)] = PURCHASE_COUNT_OFFSET + 5;
    mBoard->mMenuButton->mBtnNoDraw = false;
    mBoard->mStoreButton->mBtnNoDraw = false;
  }

  if (!mApp->AdvanceCrazyDaveText()) {
    mApp->CrazyDaveLeave();
    if (mApp->IsFinalBossLevel() && mApp->IsAdventureMode()) {
      Reanimation *aCrazyDaveReanim = mApp->ReanimationTryToGet(mApp->mCrazyDaveReanimID);
      if (aCrazyDaveReanim) {
        aCrazyDaveReanim->PlayReanim("anim_grab", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 0, 18.0f);
      }

      mApp->mMusic->FadeOut(50);
      if (!theJustSkipping) {
        mApp->PlaySample(SOUND_BUNGEE_SCREAM);
      }
    } else if (mApp->mGameMode == GameMode::GAMEMODE_TREE_OF_WISDOM) {
      mApp->mMusic->MakeSureMusicIsPlaying(MusicTune::MUSIC_TUNE_ZEN_GARDEN);
    } else {
      if (mBoard->ChooseSeedsOnCurrentLevel()) {
        mApp->mMusic->MakeSureMusicIsPlaying(MusicTune::MUSIC_TUNE_CHOOSE_YOUR_SEEDS);
      } else if (IsNonScrollingCutscene()) {
        mApp->mMusic->FadeOut(50);
      }
    }
    return;
  }

  int const aMessageIndex = mApp->mCrazyDaveMessageIndex;
  if (aMessageIndex == 107 || aMessageIndex == 2407) {
    mBoard->mChallenge->ShovelAddWallnuts();
  }
  if (aMessageIndex == 405 || aMessageIndex == 2411) {
    mBoard->mChallenge->mWallnutBowling.mShowLine = true;
  }
  if ((aMessageIndex == 1503 || aMessageIndex == 1553) && !theJustSkipping) {
    int const aCost = StoreScreen::GetItemCost(*mApp->mPlayerInfo, StoreItem::STORE_ITEM_PACKET_UPGRADE);
    int const aNumPackets = mApp->mPlayerInfo->mPurchases[static_cast<int>(StoreItem::STORE_ITEM_PACKET_UPGRADE)];
    std::string const aBodyString = TodReplaceNumberString("[UPGRADE_DIALOG_BODY]", "{SLOTS}", aNumPackets + 1);
    std::string const aAmountString = LawnApp::GetMoneyString(aCost);
    Dialog *aDialog = mApp->DoDialog(static_cast<int>(Dialogs::DIALOG_PURCHASE_PACKET_SLOT), true, aAmountString, aBodyString, "",
                                     Dialog::BUTTONS_YES_NO);
    aDialog->mX += 120;
    aDialog->mY += 130;
    mBoard->mBank.ShowCoinBank(100);
    int const aResult = aDialog->WaitForResult(true);
    if (aResult == Dialog::ID_YES) {
      mApp->mPlayerInfo->AddCoins(-aCost);
      mApp->mPlayerInfo->mPurchases[static_cast<int>(StoreItem::STORE_ITEM_PACKET_UPGRADE)]++;
      mApp->WriteCurrentUserConfig();
      mBoard->mSeedBank->UpdateWidth();

      if (aMessageIndex == 1503) {
        mApp->CrazyDaveTalkIndex(1510);
      } else if (aMessageIndex == 1553) {
        mApp->CrazyDaveTalkIndex(1560);
      }
    } else {
      mApp->mPlayerInfo->mDidntPurchasePacketUpgrade++;
      if (aMessageIndex == 1503) {
        mApp->CrazyDaveTalkIndex(1520);
      } else if (aMessageIndex == 1553) {
        mApp->CrazyDaveTalkIndex(1570);
      }
    }
  }
  if (aMessageIndex == 406) {
    mBoard->mGrid.mEnableGraveStones = true;
    AddGraveStoneParticles();
  }
}

void CutScene::MouseDown(int /*theX*/, int /*theY*/) {
  if (mApp->mTodCheatKeys && mApp->mGameMode == GameMode::GAMEMODE_UPSELL) {
    mCrazyDaveCountDown = std::min(mCrazyDaveCountDown, 1);
  } else {
    if (IsShowingCrazyDave()) {
      AdvanceCrazyDaveDialog(false);
    } else if (mApp->mTodCheatKeys) {
      CancelIntro();
    }
  }
}

void CutScene::KeyDown(KeyCode theKey) {
  if (mApp->mGameMode == GameMode::GAMEMODE_UPSELL) {
    if (mApp->mTodCheatKeys && theKey == KeyCode::KEYCODE_ESCAPE) {
      mCrazyDaveLastTalkIndex = 3316;
      mCrazyDaveCountDown = 1;
    } else if (theKey == KeyCode::KEYCODE_SPACE || theKey == KeyCode::KEYCODE_RETURN ||
               theKey == KeyCode::KEYCODE_ESCAPE) {
      mApp->CrazyDaveStopSound();
      mApp->PlaySample(SOUND_PAUSE);
      mApp->mMusic->GameMusicPause(true);

      int const aResult = mApp->LawnMessageBox(static_cast<int>(Dialogs::DIALOG_MESSAGE), "[UPSELL_PAUSE_HEADER]", "[UPSELL_PAUSE_BODY]",
                                               "[UPSELL_RESUME_BUTTON]", "[MAIN_MENU_BUTTON]", Dialog::BUTTONS_YES_NO);
      if (aResult == Dialog::ID_NO) {
        mApp->KillCreditScreen();
        mApp->DoBackToMain();
      }

      mApp->mMusic->GameMusicPause(false);
    }
  } else {
    if ((theKey == KeyCode::KEYCODE_SPACE || theKey == KeyCode::KEYCODE_RETURN) && IsShowingCrazyDave()) {
      AdvanceCrazyDaveDialog(false);
    } else if (mApp->mTodCheatKeys && (theKey == KeyCode::KEYCODE_SPACE || theKey == KeyCode::KEYCODE_RETURN ||
                                       theKey == KeyCode::KEYCODE_ESCAPE)) {
      CancelIntro();
    }
  }
}

int CutScene::GetMessageDuration(std::string_view theTag) const {
  constexpr int DEFAULT_DURATION = 100;
  std::string const aCrazyDaveText = mApp->GetCrazyDaveText(mCrazyDaveLastTalkIndex);
  size_t const aTagStart = aCrazyDaveText.find(theTag);
  if (aTagStart == std::string::npos) {
    return DEFAULT_DURATION;
  }
  size_t const aValueStart = aTagStart + theTag.size();
  size_t const aValueEnd = aCrazyDaveText.find('}', aValueStart);
  if (aValueEnd == std::string::npos) {
    return DEFAULT_DURATION;
  }

  int aDuration = DEFAULT_DURATION;
  const char *aValueEndPtr = aCrazyDaveText.data() + aValueEnd;
  const auto aParseResult = std::from_chars(aCrazyDaveText.data() + aValueStart, aValueEndPtr, aDuration);
  return aParseResult.ec == std::errc{} && aParseResult.ptr == aValueEndPtr && aDuration > 0 ? aDuration : DEFAULT_DURATION;
}

void CutScene::ClearUpsellBoard() {
  for (int i = 0; i < MAX_GRID_SIZE_Y; i++) {
    mBoard->mIce.mIceTimer[i] = 0;
    mBoard->mIce.mIceMinX[i] = BOARD_WIDTH;
  }

  mBoard->mZombies.Clear();
  mBoard->mPlants.Clear();
  mBoard->mGrid.InvalidatePlantGrid();
  mBoard->mCoins.Clear();
  mBoard->mProjectiles.Clear();
  mBoard->mGridItems.DataArrayFreeAll();
  mBoard->mLawnMowers.DataArrayFreeAll();

  for (TodParticleSystem *aParticle : mBoard->Particles()) {
    aParticle->ParticleSystemDie();
  }
  for (Reanimation *aReanim : mBoard->Reanimations()) {
    if (aReanim->mReanimationType != ReanimationType::REANIM_CRAZY_DAVE) {
      aReanim->ReanimationDie();
    }
  }
  mBoard->mScenery.mPoolSparklyParticleID = ParticleSystemID::PARTICLESYSTEMID_NULL;

  mUpsellChallengeScreen.reset();
}

void CutScene::AddUpsellZombie(ZombieType theZombieType, int thePixelX, int theGridY) const {
  Zombie *aZombie = mBoard->AddZombieInRow(theZombieType, theGridY, 0);
  if (aZombie == nullptr) {
    return;
  }

  aZombie->mPosX = thePixelX;
  aZombie->mPosY = aZombie->GetPosYBasedOnRow(theGridY);
  aZombie->SetRow(theGridY);
  aZombie->mX = static_cast<int>(aZombie->mPosX);
  aZombie->mY = static_cast<int>(aZombie->mPosY);
}

void CutScene::LoadIntroBoard() {
  ClearUpsellBoard();
  mApp->mMuteSoundsForCutscene = true;

  mBoard->NewPlant(0, 1, SeedType::Of<Plants::Threepeater>(), SeedType());
  mBoard->NewPlant(0, 2, SeedType::Of<Plants::LilyPad>(), SeedType());
  mBoard->NewPlant(0, 2, SeedType::Of<Plants::Peashooter>(), SeedType());
  mBoard->NewPlant(0, 3, SeedType::Of<Plants::LilyPad>(), SeedType());
  mBoard->NewPlant(0, 3, SeedType::Of<Plants::Peashooter>(), SeedType());
  mBoard->NewPlant(0, 4, SeedType::Of<Plants::Sunflower>(), SeedType());
  mBoard->NewPlant(1, 0, SeedType::Of<Plants::Threepeater>(), SeedType());
  mBoard->NewPlant(1, 1, SeedType::Of<Plants::Sunflower>(), SeedType());
  mBoard->NewPlant(1, 2, SeedType::Of<Plants::LilyPad>(), SeedType());
  mBoard->NewPlant(1, 2, SeedType::Of<Plants::Sunflower>(), SeedType());
  mBoard->NewPlant(1, 4, SeedType::Of<Plants::Threepeater>(), SeedType());
  mBoard->NewPlant(1, 5, SeedType::Of<Plants::Threepeater>(), SeedType());
  mBoard->NewPlant(2, 0, SeedType::Of<Plants::Sunflower>(), SeedType());
  mBoard->NewPlant(2, 1, SeedType::Of<Plants::Peashooter>(), SeedType());
  mBoard->NewPlant(2, 3, SeedType::Of<Plants::LilyPad>(), SeedType());
  mBoard->NewPlant(2, 3, SeedType::Of<Plants::Peashooter>(), SeedType());
  mBoard->NewPlant(2, 4, SeedType::Of<Plants::Sunflower>(), SeedType());
  mBoard->NewPlant(2, 5, SeedType::Of<Plants::Sunflower>(), SeedType());
  mBoard->NewPlant(3, 0, SeedType::Of<Plants::Torchwood>(), SeedType());
  mBoard->NewPlant(3, 4, SeedType::Of<Plants::Threepeater>(), SeedType());
  mBoard->NewPlant(4, 2, SeedType::Of<Plants::LilyPad>(), SeedType());
  mBoard->NewPlant(4, 2, SeedType::Of<Plants::Torchwood>(), SeedType());
  mBoard->NewPlant(5, 1, SeedType::Of<Plants::Torchwood>(), SeedType());
  mBoard->NewPlant(5, 4, SeedType::Of<Plants::Torchwood>(), SeedType());
  mBoard->NewPlant(5, 5, SeedType::Of<Plants::Torchwood>(), SeedType());
  mBoard->NewPlant(6, 0, SeedType::Of<Plants::Spikeweed>(), SeedType());
  mBoard->NewPlant(6, 4, SeedType::Of<Plants::Spikeweed>(), SeedType());
  mBoard->NewPlant(7, 1, SeedType::Of<Plants::Spikeweed>(), SeedType());
  AddUpsellZombie(ZombieType::Of<Zombies::Normal>(), 460, 0);
  AddUpsellZombie(ZombieType::Of<Zombies::Football>(), 680, 0);
  AddUpsellZombie(ZombieType::Of<Zombies::Conehead>(), 730, 0);
  AddUpsellZombie(ZombieType::Of<Zombies::Normal>(), 810, 0);
  AddUpsellZombie(ZombieType::Of<Zombies::Conehead>(), 670, 1);
  AddUpsellZombie(ZombieType::Of<Zombies::Normal>(), 740, 1);
  AddUpsellZombie(ZombieType::Of<Zombies::Normal>(), 880, 1);
  AddUpsellZombie(ZombieType::Of<Zombies::Normal>(), 500, 2);
  AddUpsellZombie(ZombieType::Of<Zombies::Conehead>(), 680, 2);
  AddUpsellZombie(ZombieType::Of<Zombies::Buckethead>(), 604, 3);
  AddUpsellZombie(ZombieType::Of<Zombies::Snorkel>(), 880, 3);
  AddUpsellZombie(ZombieType::Of<Zombies::Normal>(), 600, 4);
  AddUpsellZombie(ZombieType::Of<Zombies::Buckethead>(), 690, 4);
  AddUpsellZombie(ZombieType::Of<Zombies::Normal>(), 780, 4);
  AddUpsellZombie(ZombieType::Of<Zombies::Catapult>(), 730, 5);
  AddUpsellZombie(ZombieType::Of<Zombies::Normal>(), 590, 5);

  mPreUpdatingBoard = true;
  for (int i = 0; i < 100; i++) {
    mBoard->Update();
  }
  mPreUpdatingBoard = false;
}

void CutScene::LoadUpsellBoardPool() {
  ClearUpsellBoard();
  mApp->mMuteSoundsForCutscene = true;

  mBoard->NewPlant(0, 1, SeedType::Of<Plants::Threepeater>(), SeedType());
  mBoard->NewPlant(0, 2, SeedType::Of<Plants::LilyPad>(), SeedType());
  mBoard->NewPlant(0, 2, SeedType::Of<Plants::Peashooter>(), SeedType());
  mBoard->NewPlant(0, 3, SeedType::Of<Plants::LilyPad>(), SeedType());
  mBoard->NewPlant(0, 3, SeedType::Of<Plants::Peashooter>(), SeedType());
  mBoard->NewPlant(0, 4, SeedType::Of<Plants::Sunflower>(), SeedType());
  mBoard->NewPlant(1, 0, SeedType::Of<Plants::Threepeater>(), SeedType());
  mBoard->NewPlant(1, 1, SeedType::Of<Plants::Sunflower>(), SeedType());
  mBoard->NewPlant(1, 2, SeedType::Of<Plants::LilyPad>(), SeedType());
  mBoard->NewPlant(1, 2, SeedType::Of<Plants::Sunflower>(), SeedType());
  mBoard->NewPlant(1, 4, SeedType::Of<Plants::Threepeater>(), SeedType());
  mBoard->NewPlant(1, 5, SeedType::Of<Plants::Threepeater>(), SeedType());
  mBoard->NewPlant(2, 0, SeedType::Of<Plants::Sunflower>(), SeedType());
  mBoard->NewPlant(2, 1, SeedType::Of<Plants::Peashooter>(), SeedType());
  mBoard->NewPlant(2, 3, SeedType::Of<Plants::LilyPad>(), SeedType());
  mBoard->NewPlant(2, 3, SeedType::Of<Plants::Peashooter>(), SeedType());
  mBoard->NewPlant(2, 4, SeedType::Of<Plants::Sunflower>(), SeedType());
  mBoard->NewPlant(2, 5, SeedType::Of<Plants::Sunflower>(), SeedType());
  mBoard->NewPlant(3, 4, SeedType::Of<Plants::Threepeater>(), SeedType());
  mBoard->NewPlant(4, 0, SeedType::Of<Plants::Torchwood>(), SeedType());
  mBoard->NewPlant(4, 2, SeedType::Of<Plants::LilyPad>(), SeedType());
  mBoard->NewPlant(4, 2, SeedType::Of<Plants::Torchwood>(), SeedType());
  mBoard->NewPlant(5, 1, SeedType::Of<Plants::Torchwood>(), SeedType());
  mBoard->NewPlant(5, 4, SeedType::Of<Plants::Torchwood>(), SeedType());
  mBoard->NewPlant(5, 5, SeedType::Of<Plants::Torchwood>(), SeedType());
  mBoard->NewPlant(6, 0, SeedType::Of<Plants::Spikeweed>(), SeedType());
  mBoard->NewPlant(6, 3, SeedType::Of<Plants::TangleKelp>(), SeedType());
  mBoard->NewPlant(6, 4, SeedType::Of<Plants::Spikeweed>(), SeedType());
  mBoard->NewPlant(6, 5, SeedType::Of<Plants::Squash>(), SeedType());
  mBoard->NewPlant(7, 1, SeedType::Of<Plants::Spikeweed>(), SeedType());
  AddUpsellZombie(ZombieType::Of<Zombies::Normal>(), 460, 0);
  AddUpsellZombie(ZombieType::Of<Zombies::Zamboni>(), 680, 0);
  AddUpsellZombie(ZombieType::Of<Zombies::Conehead>(), 670, 1);
  AddUpsellZombie(ZombieType::Of<Zombies::Normal>(), 740, 1);
  AddUpsellZombie(ZombieType::Of<Zombies::Normal>(), 500, 2);
  AddUpsellZombie(ZombieType::Of<Zombies::Conehead>(), 680, 2);
  AddUpsellZombie(ZombieType::Of<Zombies::Normal>(), 604, 3);
  AddUpsellZombie(ZombieType::Of<Zombies::Normal>(), 690, 4);
  AddUpsellZombie(ZombieType::Of<Zombies::Normal>(), 740, 4);
  AddUpsellZombie(ZombieType::Of<Zombies::Buckethead>(), 730, 5);
  AddUpsellZombie(ZombieType::Of<Zombies::Normal>(), 590, 5);

  mPreUpdatingBoard = true;
  for (int i = 0; i < 100; i++) {
    mBoard->Update();
  }
  mPreUpdatingBoard = false;
  mApp->mMuteSoundsForCutscene = false;
}

void CutScene::LoadUpsellBoardFog() {
  ClearUpsellBoard();
  mApp->mMuteSoundsForCutscene = true;

  mBoard->mScenery.mBackground = BackgroundType::BACKGROUND_4_FOG;
  mBoard->mScenery.LoadBackgroundImages();

  mBoard->NewPlant(0, 1, SeedType::Of<Plants::SunShroom>(), SeedType());
  mBoard->NewPlant(0, 4, SeedType::Of<Plants::SunShroom>(), SeedType());
  mBoard->NewPlant(1, 0, SeedType::Of<Plants::SunShroom>(), SeedType());
  mBoard->NewPlant(1, 1, SeedType::Of<Plants::SunShroom>(), SeedType());
  mBoard->NewPlant(1, 2, SeedType::Of<Plants::LilyPad>(), SeedType());
  mBoard->NewPlant(1, 2, SeedType::Of<Plants::Cactus>(), SeedType());
  mBoard->NewPlant(1, 4, SeedType::Of<Plants::SunShroom>(), SeedType());
  mBoard->NewPlant(1, 5, SeedType::Of<Plants::SunShroom>(), SeedType());
  mBoard->NewPlant(2, 0, SeedType::Of<Plants::Cactus>(), SeedType());
  mBoard->NewPlant(2, 4, SeedType::Of<Plants::Cactus>(), SeedType());
  mBoard->NewPlant(2, 5, SeedType::Of<Plants::FumeShroom>(), SeedType());
  mBoard->NewPlant(3, 1, SeedType::Of<Plants::FumeShroom>(), SeedType());
  mBoard->NewPlant(3, 2, SeedType::Of<Plants::LilyPad>(), SeedType());
  mBoard->NewPlant(3, 3, SeedType::Of<Plants::LilyPad>(), SeedType());
  mBoard->NewPlant(3, 3, SeedType::Of<Plants::Cactus>(), SeedType());
  mBoard->NewPlant(3, 5, SeedType::Of<Plants::PuffShroom>(), SeedType());
  mBoard->NewPlant(4, 0, SeedType::Of<Plants::PuffShroom>(), SeedType());
  mBoard->NewPlant(4, 1, SeedType::Of<Plants::MagnetShroom>(), SeedType());
  mBoard->NewPlant(4, 2, SeedType::Of<Plants::SeaShroom>(), SeedType());
  mBoard->NewPlant(4, 5, SeedType::Of<Plants::PuffShroom>(), SeedType());
  mBoard->NewPlant(5, 1, SeedType::Of<Plants::PuffShroom>(), SeedType());
  mBoard->NewPlant(5, 2, SeedType::Of<Plants::LilyPad>(), SeedType());
  mBoard->NewPlant(5, 2, SeedType::Of<Plants::Plantern>(), SeedType());
  mBoard->NewPlant(5, 3, SeedType::Of<Plants::SeaShroom>(), SeedType());
  mBoard->NewPlant(6, 2, SeedType::Of<Plants::SeaShroom>(), SeedType());
  mBoard->NewPlant(6, 3, SeedType::Of<Plants::SeaShroom>(), SeedType());
  AddUpsellZombie(ZombieType::Of<Zombies::Normal>(), 460, 0);
  AddUpsellZombie(ZombieType::Of<Zombies::Normal>(), 680, 0);
  AddUpsellZombie(ZombieType::Of<Zombies::Balloon>(), 780, 0);
  AddUpsellZombie(ZombieType::Of<Zombies::Conehead>(), 670, 1);
  AddUpsellZombie(ZombieType::Of<Zombies::Balloon>(), 640, 1);
  AddUpsellZombie(ZombieType::Of<Zombies::Buckethead>(), 640, 2);
  AddUpsellZombie(ZombieType::Of<Zombies::Conehead>(), 780, 3);
  AddUpsellZombie(ZombieType::Of<Zombies::Balloon>(), 704, 4);
  AddUpsellZombie(ZombieType::Of<Zombies::Normal>(), 690, 4);
  AddUpsellZombie(ZombieType::Of<Zombies::Buckethead>(), 590, 5);
  AddUpsellZombie(ZombieType::Of<Zombies::Normal>(), 740, 5);

  mPreUpdatingBoard = true;
  for (int i = 0; i < 100; i++) {
    mBoard->Update();
  }
  mPreUpdatingBoard = false;
  mApp->mMuteSoundsForCutscene = false;
}

void CutScene::LoadUpsellChallengeScreen() {
  ClearUpsellBoard();
  mUpsellChallengeScreen = std::make_unique<ChallengeScreen>(mApp, ChallengePage::CHALLENGE_PAGE_CHALLENGE);
  mUpsellChallengeScreen->mWidgetManager = mApp->mWidgetManager.get();
}

void CutScene::LoadUpsellBoardRoof() {
  ClearUpsellBoard();
  mApp->mMuteSoundsForCutscene = true;

  mBoard->mScenery.mBackground = BackgroundType::BACKGROUND_5_ROOF;
  mBoard->mScenery.LoadBackgroundImages();
  mBoard->mGrid.mPlantRow[0] = PlantRowType::PLANTROW_NORMAL;
  mBoard->mGrid.mPlantRow[1] = PlantRowType::PLANTROW_NORMAL;
  mBoard->mGrid.mPlantRow[2] = PlantRowType::PLANTROW_NORMAL;
  mBoard->mGrid.mPlantRow[3] = PlantRowType::PLANTROW_NORMAL;
  mBoard->mGrid.mPlantRow[4] = PlantRowType::PLANTROW_NORMAL;
  mBoard->mGrid.mPlantRow[5] = PlantRowType::PLANTROW_DIRT;
  for (int x = 0; x < MAX_GRID_SIZE_X; x++) {
    for (int y = 0; y < MAX_GRID_SIZE_Y; y++) {
      if (mBoard->mGrid.mPlantRow[y] == PlantRowType::PLANTROW_DIRT) {
        mBoard->mGrid.mGridSquareType[x][y] = GridSquareType::GRIDSQUARE_DIRT;
      } else {
        mBoard->mGrid.mGridSquareType[x][y] = GridSquareType::GRIDSQUARE_GRASS;
      }
    }
  }

  mBoard->NewPlant(0, 0, SeedType::Of<Plants::FlowerPot>(), SeedType());
  mBoard->NewPlant(0, 0, SeedType::Of<Plants::CabbagePult>(), SeedType());
  mBoard->NewPlant(0, 1, SeedType::Of<Plants::FlowerPot>(), SeedType());
  mBoard->NewPlant(0, 1, SeedType::Of<Plants::CabbagePult>(), SeedType());
  mBoard->NewPlant(0, 2, SeedType::Of<Plants::FlowerPot>(), SeedType());
  mBoard->NewPlant(0, 2, SeedType::Of<Plants::Sunflower>(), SeedType());
  mBoard->NewPlant(0, 3, SeedType::Of<Plants::FlowerPot>(), SeedType());
  mBoard->NewPlant(0, 3, SeedType::Of<Plants::Sunflower>(), SeedType());
  mBoard->NewPlant(0, 4, SeedType::Of<Plants::FlowerPot>(), SeedType());
  mBoard->NewPlant(0, 4, SeedType::Of<Plants::CabbagePult>(), SeedType());
  mBoard->NewPlant(1, 0, SeedType::Of<Plants::FlowerPot>(), SeedType());
  mBoard->NewPlant(1, 0, SeedType::Of<Plants::CabbagePult>(), SeedType());
  mBoard->NewPlant(1, 1, SeedType::Of<Plants::FlowerPot>(), SeedType());
  mBoard->NewPlant(1, 1, SeedType::Of<Plants::Sunflower>(), SeedType());
  mBoard->NewPlant(1, 2, SeedType::Of<Plants::FlowerPot>(), SeedType());
  mBoard->NewPlant(1, 2, SeedType::Of<Plants::CabbagePult>(), SeedType());
  mBoard->NewPlant(1, 3, SeedType::Of<Plants::FlowerPot>(), SeedType());
  mBoard->NewPlant(1, 3, SeedType::Of<Plants::CabbagePult>(), SeedType());
  mBoard->NewPlant(1, 4, SeedType::Of<Plants::FlowerPot>(), SeedType());
  mBoard->NewPlant(1, 4, SeedType::Of<Plants::Sunflower>(), SeedType());
  mBoard->NewPlant(2, 0, SeedType::Of<Plants::FlowerPot>(), SeedType());
  mBoard->NewPlant(2, 0, SeedType::Of<Plants::CabbagePult>(), SeedType());
  mBoard->NewPlant(2, 1, SeedType::Of<Plants::FlowerPot>(), SeedType());
  mBoard->NewPlant(2, 1, SeedType::Of<Plants::CabbagePult>(), SeedType());
  mBoard->NewPlant(2, 2, SeedType::Of<Plants::FlowerPot>(), SeedType());
  mBoard->NewPlant(2, 2, SeedType::Of<Plants::CabbagePult>(), SeedType());
  mBoard->NewPlant(2, 3, SeedType::Of<Plants::FlowerPot>(), SeedType());
  mBoard->NewPlant(2, 3, SeedType::Of<Plants::Sunflower>(), SeedType());
  mBoard->NewPlant(2, 4, SeedType::Of<Plants::FlowerPot>(), SeedType());
  mBoard->NewPlant(2, 4, SeedType::Of<Plants::CabbagePult>(), SeedType());
  mBoard->NewPlant(3, 1, SeedType::Of<Plants::FlowerPot>(), SeedType());
  mBoard->NewPlant(3, 1, SeedType::Of<Plants::CabbagePult>(), SeedType());
  mBoard->NewPlant(3, 2, SeedType::Of<Plants::FlowerPot>(), SeedType());
  mBoard->NewPlant(3, 2, SeedType::Of<Plants::CabbagePult>(), SeedType());
  mBoard->NewPlant(3, 3, SeedType::Of<Plants::FlowerPot>(), SeedType());
  mBoard->NewPlant(3, 3, SeedType::Of<Plants::Sunflower>(), SeedType());
  mBoard->NewPlant(3, 4, SeedType::Of<Plants::FlowerPot>(), SeedType());
  mBoard->NewPlant(3, 4, SeedType::Of<Plants::CabbagePult>(), SeedType());
  mBoard->NewPlant(4, 0, SeedType::Of<Plants::FlowerPot>(), SeedType());
  mBoard->NewPlant(4, 0, SeedType::Of<Plants::Chomper>(), SeedType());
  mBoard->NewPlant(4, 1, SeedType::Of<Plants::FlowerPot>(), SeedType());
  mBoard->NewPlant(4, 1, SeedType::Of<Plants::Chomper>(), SeedType());
  mBoard->NewPlant(4, 2, SeedType::Of<Plants::FlowerPot>(), SeedType());
  mBoard->NewPlant(4, 2, SeedType::Of<Plants::Repeater>(), SeedType());
  mBoard->NewPlant(4, 3, SeedType::Of<Plants::FlowerPot>(), SeedType());
  mBoard->NewPlant(5, 2, SeedType::Of<Plants::FlowerPot>(), SeedType());
  mBoard->NewPlant(5, 2, SeedType::Of<Plants::Wallnut>(), SeedType());
  mBoard->NewPlant(5, 3, SeedType::Of<Plants::FlowerPot>(), SeedType());
  mBoard->NewPlant(5, 3, SeedType::Of<Plants::Threepeater>(), SeedType());
  mBoard->NewPlant(5, 4, SeedType::Of<Plants::FlowerPot>(), SeedType());
  mBoard->NewPlant(5, 4, SeedType::Of<Plants::Wallnut>(), SeedType());
  AddUpsellZombie(ZombieType::Of<Zombies::Normal>(), 460, 0);
  AddUpsellZombie(ZombieType::Of<Zombies::Normal>(), 680, 0);
  AddUpsellZombie(ZombieType::Of<Zombies::Catapult>(), 780, 1);
  AddUpsellZombie(ZombieType::Of<Zombies::Conehead>(), 670, 1);
  AddUpsellZombie(ZombieType::Of<Zombies::Normal>(), 580, 0);
  AddUpsellZombie(ZombieType::Of<Zombies::Normal>(), 540, 1);
  AddUpsellZombie(ZombieType::Of<Zombies::Buckethead>(), 500, 1);
  AddUpsellZombie(ZombieType::Of<Zombies::Buckethead>(), 640, 2);
  AddUpsellZombie(ZombieType::Of<Zombies::Conehead>(), 780, 3);
  AddUpsellZombie(ZombieType::Of<Zombies::Normal>(), 380, 3);
  AddUpsellZombie(ZombieType::Of<Zombies::Catapult>(), 704, 4);
  AddUpsellZombie(ZombieType::Of<Zombies::Normal>(), 690, 4);
  AddUpsellZombie(ZombieType::Of<Zombies::Normal>(), 590, 4);

  mPreUpdatingBoard = true;
  for (int k = 0; k < 100; k++) {
    mBoard->Update();
  }
  mPreUpdatingBoard = false;
  mApp->mMuteSoundsForCutscene = false;
}

void CutScene::UpdateUpsell() {
  if (!mBoard->mMenuButton->mIsOver && !mBoard->mStoreButton->mIsOver) {
    mApp->SetCursor(CURSOR_POINTER);
  }
  if (mApp->mCrazyDaveState == CrazyDaveState::CRAZY_DAVE_OFF ||
      mApp->mCrazyDaveState == CrazyDaveState::CRAZY_DAVE_ENTERING) {
    return;
  }

  if (mCrazyDaveLastTalkIndex == -1) {
    mApp->CrazyDaveTalkIndex(mCrazyDaveDialogStart);
    mCrazyDaveLastTalkIndex = mCrazyDaveDialogStart;
    mCrazyDaveCountDown = GetMessageDuration("{TIME_");
    return;
  }

  if (mCrazyDaveCountDown > 0) {
    mCrazyDaveCountDown--;
  }

  if (mCrazyDaveLastTalkIndex == 3317) {
    if (mCrazyDaveCountDown == 0) {
      mBoard->mStoreButton->Resize(510, 420, 210, 46);
      mBoard->mMenuButton->Resize(510, 480, 210, 46);
      mBoard->mMenuButton->mBtnNoDraw = false;
      mBoard->mStoreButton->mBtnNoDraw = false;
    }
    return;
  }
  if (mCrazyDaveLastTalkIndex == 3311 && mCrazyDaveCountDown == 90) {
    mApp->mMusic->MakeSureMusicIsPlaying(MusicTune::MUSIC_TUNE_MINIGAME_LOONBOON);
  }

  if (mCrazyDaveCountDown != 0) {
    return;
  }

  if (mApp->mCrazyDaveMessageIndex != -1) {
    mCrazyDaveCountDown = GetMessageDuration("{DELAY_");
    mApp->CrazyDaveStopTalking();
    return;
  }

  mApp->CrazyDaveTalkIndex(mCrazyDaveLastTalkIndex + 1);
  ++mCrazyDaveLastTalkIndex;
  mCrazyDaveCountDown = GetMessageDuration("{TIME_");

  if (Reanimation *aCrazyDaveReanim = mApp->ReanimationTryToGet(mApp->mCrazyDaveReanimID)) {
    UpdateUpsellDaveProps(*aCrazyDaveReanim);
  }
  UpdateUpsellScene();
}

// Puts plants in Crazy Dave's hands as they are mentioned.
void CutScene::UpdateUpsellDaveProps(Reanimation &theDaveReanim) {
  switch (mCrazyDaveLastTalkIndex) {
  case 3305:
    AttachSquashToDave(theDaveReanim);
    break;

  case 3306:
    AttachThreepeaterToDave(theDaveReanim);
    break;

  case 3307:
    AttachMagnetshroomToDave(theDaveReanim);
    break;

  case 3309:
    theDaveReanim.FindSubReanim(ReanimationType::REANIM_THREEPEATER)->ReanimationDie();
    theDaveReanim.FindSubReanim(ReanimationType::REANIM_MAGNETSHROOM)->ReanimationDie();
    break;
  }
}

void CutScene::AttachSquashToDave(Reanimation &theDaveReanim) const {
  Reanimation *aReanimSquash = mApp->AddReanimation(0, 0, 0, ReanimationType::REANIM_SQUASH);
  aReanimSquash->PlayReanim("anim_idle", ReanimLoopType::REANIM_LOOP, 0, 15.0f);
  AttachEffect *anAttachEffect = AttachReanim(
      theDaveReanim.GetTrackInstanceByName("Dave_handinghand")->mAttachmentID, aReanimSquash, 92.0f, 387.0f);
  anAttachEffect->mOffset.m11 = 1.2f;
  anAttachEffect->mOffset.m22 = 1.2f;
  theDaveReanim.Update();
}

void CutScene::AttachThreepeaterToDave(Reanimation &theDaveReanim) const {
  Reanimation *aReanimThreepeater = mApp->AddReanimation(0, 0, 0, ReanimationType::REANIM_THREEPEATER);
  aReanimThreepeater->PlayReanim("anim_idle", ReanimLoopType::REANIM_LOOP, 0, 15.0f);
  for (int i = 1; i < 4; i++) {
    Reanimation *aReanimHead = mApp->AddReanimation(0, 0, 0, ReanimationType::REANIM_THREEPEATER);
    aReanimHead->mLoopType = ReanimLoopType::REANIM_LOOP;
    aReanimHead->mAnimRate = aReanimThreepeater->mAnimRate;
    aReanimHead->SetFramesForLayer(std::format("anim_head_idle{}", i).c_str());
    aReanimHead->AttachToAnotherReanimation(aReanimThreepeater, std::format("anim_head{}", i).c_str());
  }
  AttachEffect *anAttachEffect = AttachReanim(
      theDaveReanim.GetTrackInstanceByName("Dave_body1")->mAttachmentID, aReanimThreepeater, 0.0f, 0.0f);
  TodScaleRotateTransformMatrix(anAttachEffect->mOffset, -50, 230, 0.5f, 1.2f, 1.2f);
  theDaveReanim.Update();
  aReanimThreepeater->Update();
}

void CutScene::AttachMagnetshroomToDave(Reanimation &theDaveReanim) const {
  Reanimation *aReanimMagnet = mApp->AddReanimation(0, 0, 0, ReanimationType::REANIM_MAGNETSHROOM);
  aReanimMagnet->PlayReanim("anim_idle", ReanimLoopType::REANIM_LOOP, 0, 15.0f);
  TodScaleRotateTransformMatrix(aReanimMagnet->mOverlayMatrix, 0, 0, 0.3f, 1, 1);
  AttachEffect *anAttachEffect = AttachReanim(theDaveReanim.GetTrackInstanceByName("Dave_pot")->mAttachmentID,
                                              aReanimMagnet, 49.0f, 25.0f);
  anAttachEffect->mOffset.m11 = 1.2f;
  anAttachEffect->mOffset.m22 = 1.2f;
  theDaveReanim.Update();
}

// Switches to the board or screen that Crazy Dave is talking about.
void CutScene::UpdateUpsellScene() {
  switch (mCrazyDaveLastTalkIndex) {
  case 3312:
    mApp->mMusic->MakeSureMusicIsPlaying(MusicTune::MUSIC_TUNE_MINIGAME_LOONBOON);
    LoadUpsellBoardPool();
    mApp->PlaySample(SOUND_FINALWAVE);
    mUpsellHideBoard = false;
    break;

  case 3313:
    LoadUpsellBoardFog();
    mApp->PlaySample(SOUND_HUGE_WAVE);
    mUpsellHideBoard = false;
    break;

  case 3314:
    LoadUpsellChallengeScreen();
    mApp->PlaySample(SOUND_FINALWAVE);
    mUpsellHideBoard = false;
    break;

  case 3315:
    ClearUpsellBoard();
    mApp->PlaySample(SOUND_FINALWAVE);
    mUpsellHideBoard = true;
    mApp->AddTodParticle(592, 240, Board::MakeRenderOrder(RenderLayer::RENDER_LAYER_SCREEN_FADE, 0, 0),
                         ParticleEffect::PARTICLE_PERSENT_PICK_UP_ARROW);
    break;

  case 3316:
    LoadUpsellBoardRoof();
    mApp->PlaySample(SOUND_HUGE_WAVE);
    mUpsellHideBoard = false;
    break;

  case 3317:
    ClearUpsellBoard();
    mBoard->mMenuButton->mBtnNoDraw = true;
    mUpsellHideBoard = true;
    break;
  }
}

void CutScene::DrawUpsell(Graphics *g) const {
  if (mCrazyDaveLastTalkIndex == 3315) {
    Reanimation aReanim;
    aReanim.ReanimationInitializeType(565, 360, ReanimationType::REANIM_FLOWER_POT);
    aReanim.SetFramesForLayer("anim_zengarden");
    aReanim.OverrideScale(1.3f, 1.3f);
    aReanim.Draw(g);
    mBoard->mMenuButton->Draw(g);
    aReanim.ReanimationDie();
  }

  if (mUpsellChallengeScreen) {
    mUpsellChallengeScreen->Draw(g);
    mBoard->mMenuButton->Draw(g);
  }
}

void CutScene::UpdateIntro() {
  mBoard->Move(TodAnimateCurve(TIME_INTRO_PAN_RIGHT_START, TIME_INTRO_PAN_RIGHT_END, mCutsceneTime,
                               std::min(100, mBoard->GetHouseCameraX()), -100,
                               TodCurves::CURVE_LINEAR),
               0);

  if (mCutsceneTime == 10) {
    LoadIntroBoard();
  }
  if (mCutsceneTime == TIME_INTRO_FADE_OUT) {
    mApp->mMusic->FadeOut(250);
  }
  if (mCutsceneTime == TIME_INTRO_LOGO_END) {
    int const aRenderPosition = Board::MakeRenderOrder(RenderLayer::RENDER_LAYER_TOP, 0, 0);
    mApp->AddTodParticle(400, 300, aRenderPosition, ParticleEffect::PARTICLE_SCREEN_FLASH);

    mApp->mMuteSoundsForCutscene = false;
    mApp->PlaySample(SOUND_HUGE_WAVE);
    mApp->mMuteSoundsForCutscene = true;
  }
  if (mCutsceneTime == TIME_INTRO_FADE_OUT - 200) {
    mApp->mMuteSoundsForCutscene = false;
    mApp->PlaySample(SOUND_SIREN);
    mApp->mMuteSoundsForCutscene = true;
  }
  if (mCutsceneTime == TIME_INTRO_SEQUENCE_END) {
    mApp->PreNewGame(GameMode::GAMEMODE_ADVENTURE, false);
  }
}

void CutScene::DrawIntro(Graphics *g) const {
  if (mCutsceneTime <= TIME_INTRO_PAN_RIGHT_START || mCutsceneTime > TIME_INTRO_FADE_OUT_END) {
    g->SetColor(Color::BLACK);
    g->FillRect(mApp->mScreenBounds.mX - mBoard->mX, -mBoard->mY, mApp->mScreenBounds.mWidth, BOARD_HEIGHT);
  }

  int const aTimePanRightStart = TIME_INTRO_PAN_RIGHT_START - TIME_INTRO_PRESENTS_FADE_IN;
  if (mCutsceneTime > TIME_INTRO_PRESENTS_FADE_IN && mCutsceneTime <= aTimePanRightStart) {
    int const anAlpha = mCutsceneTime < aTimePanRightStart - 600
                            ? TodAnimateCurve(TIME_INTRO_PRESENTS_FADE_IN, TIME_INTRO_PRESENTS_FADE_IN + 300, mCutsceneTime, 0,
                                              255, TodCurves::CURVE_LINEAR)
                            : TodAnimateCurve(aTimePanRightStart - 600, aTimePanRightStart - 300, mCutsceneTime, 255, 0,
                                              TodCurves::CURVE_LINEAR);

    TodDrawString(g, "[INTRO_PRESENTS]", BOARD_WIDTH / 2 - mBoard->mX, 310 - mBoard->mY, FONT_BRIANNETOD32,
                  Color(255, 255, 255, anAlpha), DrawStringJustification::DS_ALIGN_CENTER);
  }

  if (mCutsceneTime > TIME_INTRO_LOGO_START && mCutsceneTime <= TIME_INTRO_PAN_RIGHT_END) {
    float const aScale = TodAnimateCurveFloat(TIME_INTRO_LOGO_START, TIME_INTRO_LOGO_END, mCutsceneTime, 5, 1,
                                              TodCurves::CURVE_EASE_OUT);
    float const aCenter = aScale * 0.5;
    int const aOffsetX = BOARD_WIDTH / 2 - mBoard->mX;
    int const aOffsetY = BOARD_HEIGHT / 2 - mBoard->mY;
    int const aWidth = mApp->mScreenBounds.mWidth;
    Rect const aRect(static_cast<int>(aOffsetX - aWidth * aCenter), static_cast<int>(aOffsetY - 75 * aScale), static_cast<int>(aWidth * aScale), static_cast<int>(150 * aScale));
    g->SetColor(Color(0, 0, 0, 128));
    g->FillRect(aRect);
    Image *aImage = IMAGE_PVZ_LOGO;
    TodDrawImageScaledF(g, aImage, aOffsetX - aImage->GetWidth() * aCenter,
                        aOffsetY - aImage->GetHeight() * aCenter, aScale, aScale);
  }

  if (mCutsceneTime > TIME_INTRO_FADE_OUT && mCutsceneTime <= TIME_INTRO_FADE_OUT_END) {
    g->SetColor(Color(
        0, 0, 0,
        TodAnimateCurve(TIME_INTRO_FADE_OUT, TIME_INTRO_FADE_OUT_END, mCutsceneTime, 0, 255, TodCurves::CURVE_LINEAR)));
    g->FillRect(mApp->mScreenBounds.mX - mBoard->mX, -mBoard->mY, mApp->mScreenBounds.mWidth, BOARD_HEIGHT);
  }
}

bool CutScene::ShouldRunUpsellBoard() const {
  return mApp->HasTrait(GameModeTraits::SCRIPTED_CUTSCENE) &&
         !mUpsellHideBoard;
}

bool CutScene::IsAfterSeedChooser() const {
  return mCutsceneTime > TIME_SEED_CHOSER_SLIDE_OFF_START + mCrazyDaveTime;
}

bool CutScene::ShowZombieWalking() const {
  return mCutsceneTime > LOST_TIME_PAN_RIGHT_START;
}
