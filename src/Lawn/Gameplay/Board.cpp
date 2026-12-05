#include "Gameplay/Board.hpp"

#include <algorithm>
#include <array>
#include <cstddef>
#include <ctime>
#include <format>
#include <memory>
#include <span>
#include <string>
#include <vector>

#include "Common/ConstEnums.hpp"
#include "Common/GameConstants.hpp"
#include "Common/LawnCommon.hpp"
#include "Common/Resources.hpp"
#include "Gameplay/Challenge.hpp"
#include "Gameplay/CursorObject.hpp"
#include "Gameplay/Cutscene.hpp"
#include "Gameplay/GameModes.hpp"
#include "Gameplay/LawnGridSize.hpp"
#include "Gameplay/MessageWidget.hpp"
#include "Gameplay/ToolTipWidget.hpp"
#include "Gameplay/ZenGarden.hpp"
#include "LawnApp.hpp"
#include "Objects/Coin.hpp"
#include "Objects/CoinType.hpp"
#include "Objects/LawnMower.hpp"
#include "Objects/PlantType.hpp"
#include "Objects/Plants/Attackers.hpp"
#include "Objects/Projectile.hpp"
#include "Objects/ProjectileType.hpp"
#include "Objects/SeedPacket.hpp"
#include "Objects/ZombieType.hpp"
#include "Objects/Zombies/AllZombies.hpp"
#include "Save/PlayerInfo.hpp"
#include "Save/SaveGame.hpp"
#include "SexyAppFramework/Common.hpp"
#include "SexyAppFramework/Image.hpp"
#include "SexyAppFramework/Rect.hpp"
#include "SexyAppFramework/SysFont.hpp"
#include "SexyAppFramework/WidgetManager.hpp"
#include "System/Achievements.hpp"
#include "System/Music.hpp"
#include "TodLib/Attachment.hpp"
#include "TodLib/DataArray.hpp"
#include "TodLib/EffectSystem.hpp"
#include "TodLib/ObjectPool.hpp"
#include "TodLib/Reanimator.hpp"
#include "TodLib/TodCommon.hpp"
#include "TodLib/TodDebug.hpp"
#include "TodLib/TodFoley.hpp"
#include "TodLib/TodParticle.hpp"
#include "Widget/GameButton.hpp"

using namespace Sexy;

// #define SEXY_MEMTRACE

Board::Board(LawnApp *theApp) : mApp(theApp), mBoardRandSeed(theApp->mRandSeed) {
  mApp->mBoard = this;
  TodHesitationBracket const aPreBoardTrace("[LawnProject] - Preboard Init");
  {
    TodHesitationBracket const aDataArrayTrace("[LawnProject] - Board DataArrays");

    mLawnMowers.DataArrayInitialize(MAX_LAWN_MOWER_SIZE, "lawnmowers");
    mGridItems.DataArrayInitialize(MAX_GRID_ITEM_SIZE, "griditems");
  }

  mApp->mEffectSystem->EffectSystemFreeAll();
  if (mApp->IsSurvivalMode()) {
    mBoardRandSeed = Rand();
  }
  mTools.mCursorObject = std::make_unique<CursorObject>();
  mTools.mCursorPreview = std::make_unique<CursorPreview>();
  mSeedBank = std::make_unique<SeedBank>();
  mCutScene = std::make_unique<CutScene>();
  mGrid.InitCellAppearance();
  mGameID = time(nullptr);
  mDebug.mMustacheMode = mApp->mMustacheMode;
  mDebug.mSuperMowerMode = mApp->mSuperMowerMode;
  mDebug.mFutureMode = mApp->mFutureMode;
  mDebug.mPinataMode = mApp->mPinataMode;
  mDebug.mDanceMode = mApp->mDanceMode;
  mDebug.mDaisyMode = mApp->mDaisyMode;
  mDebug.mSukhbirMode = mApp->mSukhbirMode;
  mTools.mToolTip = std::make_unique<ToolTipWidget>();
  mDebug.mDebugFont = std::make_unique<SysFont>("arial", 10, true, false, false);
  mTutorial.mAdvice = std::make_unique<MessageWidget>(mApp);
  mChallenge = std::make_unique<Challenge>(*this);
  mClip = false;
  mMouseInsets = mApp->GetSideInsets();
  mMenuButton = std::make_unique<GameButton>(0);
  mMenuButton->mDrawStoneButton = true;

  if (mApp->HasTrait(GameModeTraits::GARDEN)) {
    mMenuButton->SetLabel("[MAIN_MENU_BUTTON]");
    mMenuButton->Resize(628 + mApp->mSideWidth, -10, 163, 46);

    mStoreButton = std::make_unique<GameButton>(1);
    mStoreButton->mButtonImage = IMAGE_ZENSHOPBUTTON;
    mStoreButton->mOverImage = IMAGE_ZENSHOPBUTTON_HIGHLIGHT;
    mStoreButton->mDownImage = IMAGE_ZENSHOPBUTTON_HIGHLIGHT;
    mStoreButton->mParentWidget = this;
    mStoreButton->Resize(678 + mApp->mSideWidth, 33, IMAGE_ZENSHOPBUTTON->mWidth, 40);
  } else {
    mMenuButton->SetLabel("[MENU_BUTTON]");
    mMenuButton->Resize(681, MENU_BUTTON_Y, 117, 46);

    mSpeedButton = std::make_unique<GameButton>(2);
    mSpeedButton->mDrawStoneButton = true;
    mSpeedButton->mBtnNoDraw = true;
    mSpeedButton->Resize(681 + 117 - SPEED_BUTTON_SIZE, MENU_BUTTON_Y + 46, SPEED_BUTTON_SIZE, SPEED_BUTTON_SIZE);
  }

  if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_LAST_STAND) {
    mStoreButton = std::make_unique<GameButton>(1);
    mStoreButton->mDrawStoneButton = true;
    mStoreButton->mBtnNoDraw = true;
    mStoreButton->mDisabled = true;
  }
}

/// @brief Dispose of the Board Widget
Board::~Board() = default;

void Board::DisposeBoard() const {
  mChallenge->GetMinigame().Leave();

  mApp->mSoundSystem->StopFoley(FoleyType::FOLEY_RAIN);
  mApp->mZenGarden->mBoard = nullptr;
  mApp->CrazyDaveDie();
  mApp->mEffectSystem->EffectSystemFreeAll();
}

bool Board::AreEnemyZombiesOnScreen() {
  return std::ranges::any_of(Zombies(), [](const Zombie *theZombie) {
    return theZombie->mHasHead && !theZombie->IsDeadOrDying() && !theZombie->mStatus.mMindControlled;
  });
}

int Board::CountZombiesOnScreen() {
  int aCount = 0;
  for (Zombie *aZombie : Zombies()) {
    if (aZombie->mHasHead && !aZombie->IsDeadOrDying() && !aZombie->mStatus.mMindControlled && aZombie->IsOnBoard()) {
      aCount++;
    }
  }
  return aCount;
}

int Board::CountUntriggerLawnMowers() {
  int aCount = 0;
  for (LawnMower const *aLawnMower : LawnMowers()) {
    if (aLawnMower->mMowerState != LawnMowerState::MOWER_TRIGGERED &&
        aLawnMower->mMowerState != LawnMowerState::MOWER_SQUISHED) {
      aCount++;
    }
  }
  return aCount;
}

void Board::TryToSaveGame() {
  std::string const aFileName = GetSavedGameName(mApp->mGameMode, mApp->mPlayerInfo->mId);

  if (NeedSaveGame()) {
    if (mCompletion.mBoardFadeOutCounter > 0) {
      mCompletion.CompleteEndLevelSequenceForSaving();
      return;
    }

    MkDir(GetAppDataFolder() + std::format("savefiles/{}", mApp->mPlayerInfo->mId));
    mApp->mMusic->GameMusicPause(true);
    LawnSaveGame(this, aFileName);
    mApp->ClearUpdateBacklog();
    mCompletion.SurvivalSaveScore();
  }
}

bool Board::NeedSaveGame() const {
  return !mApp->HasTrait(GameModeTraits::NOT_SAVED) && mApp->mGameScene == GameScenes::SCENE_PLAYING;
}

void Board::SaveGame(const std::string &theFileName) {
  LawnSaveGame(this, theFileName);
}

bool Board::LoadGame(const std::string &theFileName) {
  if (!LawnLoadGame(this, theFileName)) {
    return false;
  }

  mScenery.LoadBackgroundImages();
  mApp->ClearUpdateBacklog();
  mDebug.ResetFPSStats();
  UpdateLayers();
  return true;
}

// @brief Toggle the freeze state all effects and reanimations for a cutscene
void Board::FreezeEffectsForCutscene(bool theFreeze) const {
  for (TodParticleSystem *aParticle : Particles()) {
    if ((aParticle->mEffectType == ParticleEffect::PARTICLE_GRAVE_BUSTER) && (aParticle->mEffectType == ParticleEffect::PARTICLE_POOL_SPARKLY && mIce.mIceTrapCounter == 0)) {
      aParticle->mDontUpdate = theFreeze;
    }
  }

  for (Reanimation *aReanim : Reanimations()) {
    if (aReanim->mReanimationType == ReanimationType::REANIM_SLEEPING) {
      aReanim->mAnimRate = theFreeze ? 0.0f : RandRangeFloat(6, 8);
    }
  }
}

// @brief Initiate the Survival State, Music, Seed Selection Scene
void Board::InitSurvivalStage() {
  mTools.RefreshSeedPacketFromCursor();
  mApp->mSoundSystem->GamePause(true);
  FreezeEffectsForCutscene(true);
  mCompletion.mLevelComplete = false;
  mWaves.InitZombieWaves();
  mApp->mGameScene = GameScenes::SCENE_LEVEL_INTRO;
  mApp->ShowSeedChooserScreen();
  mCutScene->StartLevelIntro();
  mSeedBank->UpdateWidth();

  for (int i = 0; i < SEEDBANK_MAX; i++) {
    SeedPacket *aPacket = &mSeedBank->mSeedPackets[i];
    aPacket->mX = GetSeedPacketPositionX(i);
    aPacket->mPacketType = SeedType();
  }

  if (mScenery.StageHasFog()) {
    mFog.mFogBlownCountDown = FOG_BLOW_RETURN_TIME;
  }
  for (int j = 0; j < MAX_GRID_SIZE_Y; j++) {
    mWaves.mWaveRowGotLawnMowered[j] = -100;
  }
}

// @brief Initiate the level (Background, Waves, Level Index, etc)
namespace {
} // namespace

// @brief Initiate the level (Background, Waves, Level Index, etc)
void Board::InitLevel() {
  mMainCounter = 0;
  mGrid.mEnableGraveStones = false;
  mScenery.mSodPosition = 0;
  mCompletion.mPrevBoardResult = mApp->mBoardResult;

  if (!mApp->HasTrait(GameModeTraits::GARDEN)) {
    mApp->mMusic->StopAllMusic();
  }
  mLevel = mApp->IsAdventureMode() ? mApp->mPlayerInfo->mLevel : 0;
  mScenery.PickBackground();
  mWaves.InitZombieWaves();
  mBank.mSunMoney = mBank.GetStartingSunMoney();

  mWaves.mRowPickingArray = {};
  for (int aRow = 0; aRow < MAX_GRID_SIZE_Y; aRow++) {
    mWaves.mWaveRowGotLawnMowered[aRow] = -100;
    mIce.mIceMinX[aRow] = BOARD_ICE_START;
    mIce.mIceTimer[aRow] = 0;
    mIce.mIceParticleID[aRow] = ParticleSystemID::PARTICLESYSTEMID_NULL;
    mWaves.mRowPickingArray[aRow].mItem = aRow;
  }
  mBank.mNumSunsFallen = 0;
  if (!mScenery.StageIsNight()) {
    mBank.mSunCountDown = RandRangeInt(425, 700);
  }
  mTutorial.mHelpDisplayed = {};
  InitSeedBank();
  MarkAllDirty();

  mPaused = false;
  mBank.mOutOfMoneyCounter = 0;
  if (mScenery.StageHasFog()) {
    mFog.mFogBlownCountDown = 200;
    mFog.mFogOffset = 1065 - mFog.LeftFogColumn() * 80;
  }
  mChallenge->InitLevel();
}

void Board::InitSeedBank() {
  mSeedBank->mNumPackets = GetNumSeedsInBank();
  mSeedBank->UpdateWidth();
  for (int i = 0; i < SEEDBANK_MAX; i++) {
    SeedPacket *aPacket = &mSeedBank->mSeedPackets[i];
    aPacket->mIndex = i;
    aPacket->mX = GetSeedPacketPositionX(i);
    aPacket->mY = 8;
    aPacket->mPacketType = SeedType();
  }

  const std::span<const SeedType> aSeeds = mApp->GetLevelDefinition().mSeeds;
  if (!aSeeds.empty()) {
    FillSeedBank(aSeeds);
  } else if (!ChooseSeedsOnCurrentLevel() && !HasConveyorBeltSeedBank()) {
    mSeedBank->mNumPackets = ClampInt(GetNumSeedsInBank(), 0, SEEDBANK_MAX);
    for (int i = 0; i < mSeedBank->mNumPackets; i++) {
      mSeedBank->mSeedPackets[i].SetPacketType(SeedType::FromIndex(i));
    }
  }
}

void Board::FillSeedBank(std::span<const SeedType> theSeeds) const {
  TOD_ASSERT(mSeedBank->mNumPackets == static_cast<int>(theSeeds.size()));
  for (size_t i = 0; i < theSeeds.size(); i++) {
    mSeedBank->mSeedPackets[i].SetPacketType(theSeeds[i]);
  }
}

void Board::InitLawnMowers() {
  if (mApp->HasTrait(GameModeTraits::NO_LAWN_MOWERS) ||
      (mScenery.StageHasRoof() && (mApp->mPlayerInfo->mPurchases[StoreItem::STORE_ITEM_ROOF_CLEANER] == 0))) {
    return;
  }

  for (int aRow = 0; aRow < MAX_GRID_SIZE_Y; aRow++) {
    if ((mApp->HasTrait(GameModeTraits::UNSODDED) && aRow <= 4) ||
        (mApp->IsAdventureMode() && mLevel == 35) ||
        (!mApp->IsScaryPotterLevel() && mGrid.mPlantRow[aRow] != PlantRowType::PLANTROW_DIRT)) {
      LawnMower *aLawnMower = mLawnMowers.DataArrayAlloc();
      if (aLawnMower == nullptr) {
        break;
      }

      aLawnMower->LawnMowerInitialize(aRow);
      aLawnMower->mVisible = false;
    }
  }
}

bool Board::ChooseSeedsOnCurrentLevel() const {
  if (mApp->HasTrait(GameModeTraits::NO_SEED_BANK | GameModeTraits::FIXED_SEEDS) || HasConveyorBeltSeedBank()) {
    return false;
  }

  return (!mApp->IsFirstTimeAdventureMode() || mLevel > 7);
}

void Board::StartLevel() {
  mBank.mCoinBankFadeCount = 0;
  mApp->mLastLevelStats->Reset();
  mChallenge->StartLevel();

  if (mApp->IsSurvivalMode() && mChallenge->mSurvivalStage > 0) {
    mApp->EraseFile(GetSavedGameName(mApp->mGameMode, mApp->mPlayerInfo->mId) + ".data");
    FreezeEffectsForCutscene(false);
    mApp->mSoundSystem->GamePause(false);
  }

  if (mApp->HasTrait(GameModeTraits::NO_START_MUSIC)) {
    return;
  }

  mApp->mMusic->StartGameMusic();
}

LawnMower *Board::GetBottomLawnMower() {
  LawnMower *aBottomMower = nullptr;
  for (LawnMower *aLawnMower : LawnMowers()) {
    if (aLawnMower->mMowerState == LawnMowerState::MOWER_TRIGGERED ||
        aLawnMower->mMowerState == LawnMowerState::MOWER_SQUISHED) {
      continue;
    }

    if (aBottomMower == nullptr || aBottomMower->mRow < aLawnMower->mRow) {
      aBottomMower = aLawnMower;
    }
  }
  return aBottomMower;
}

Coin *Board::AddCoin(int theX, int theY, CoinType theCoinType, CoinMotion theCoinMotion) {
  Coin *aCoin = mCoins.Add(theCoinType.Create());
  if (aCoin == nullptr) {
    return nullptr;
  }

  aCoin->CoinInitialize(theX, theY, theCoinMotion);
  if (mApp->IsFirstTimeAdventureMode() && mLevel == 1) {
    mTutorial.DisplayAdvice("[ADVICE_CLICK_ON_SUN]", MessageStyle::MESSAGE_STYLE_TUTORIAL_LEVEL1_STAY,
                            AdviceType::ADVICE_CLICK_ON_SUN);
  }
  return aCoin;
}

Plant *Board::NewPlant(int theGridX, int theGridY, SeedType theSeedType, SeedType theImitaterType) {
  Plant *aPlant = mPlants.Add(theSeedType.Create());
  if (aPlant == nullptr) {
    return nullptr;
  }

  aPlant->mIsOnBoard = true;
  aPlant->PlantInitialize(theGridX, theGridY, theImitaterType);
  mGrid.InvalidatePlantGrid();
  return aPlant;
}

void Board::DoPlantingEffects(int theGridX, int theGridY, Plant *thePlant) {
  int const aXPos = mGrid.GridToPixelX(theGridX, theGridY) + 41;
  int aYPos = mGrid.GridToPixelY(theGridX, theGridY) + 74;
  if (thePlant) {
    aYPos += thePlant->GetPlantingEffectOffsetY();
  }

  if (mScenery.mBackground == BackgroundType::BACKGROUND_GREENHOUSE) {
    mApp->PlayFoley(FoleyType::FOLEY_CERAMIC);
    return;
  }
  if (mScenery.mBackground == BackgroundType::BACKGROUND_ZOMBIQUARIUM) {
    mApp->PlayFoley(FoleyType::FOLEY_PLANT_WATER);
    return;
  }
  if (thePlant && Plant::IsFlying(thePlant->GetType())) {
    mApp->PlayFoley(FoleyType::FOLEY_PLANT);
    return;
  }

  if (mGrid.IsPoolSquare(theGridX, theGridY)) {
    mApp->PlayFoley(FoleyType::FOLEY_PLANT_WATER);
    mApp->AddTodParticle(aXPos, aYPos, static_cast<int>(RenderLayer::RENDER_LAYER_TOP), ParticleEffect::PARTICLE_PLANTING_POOL);
  } else {
    mApp->PlayFoley(FoleyType::FOLEY_PLANT);
    mApp->AddTodParticle(aXPos, aYPos, static_cast<int>(RenderLayer::RENDER_LAYER_TOP), ParticleEffect::PARTICLE_PLANTING);
  }
}

Plant *Board::AddPlant(int theGridX, int theGridY, SeedType theSeedType, SeedType theImitaterType) {
  if (theSeedType == SeedType::Of<Plants::Imitater>() && !Plant::IsValidImitaterType(theImitaterType)) {
    theImitaterType = SeedType::Of<Plants::Sunflower>();
  }

  SeedType aActualType = theSeedType;
  if (theSeedType == SeedType::Of<Plants::Imitater>()) {
    aActualType = theImitaterType;
  }

  mStats.TrackPlantForAchievements(aActualType);

  Plant *aPlant = NewPlant(theGridX, theGridY, theSeedType, theImitaterType);
  if (aPlant == nullptr) {
    return nullptr;
  }

  if (mApp->mPlayerInfo && mApp->mGameScene == GameScenes::SCENE_PLAYING && !mApp->HasTrait(GameModeTraits::GARDEN) &&
      !mApp->IsIZombieLevel()) {
    mApp->mPlayerInfo->RecordPlantPlanted(theSeedType);
  }

  DoPlantingEffects(theGridX, theGridY, aPlant);
  mChallenge->GetMinigame().PlantAdded(aPlant);
  mStats.TrackPlantAdded();

  return aPlant;
}

int Board::CountSunFlowers() {
  int aCount = 0;
  for (const Plant *aPlant : Plants()) {
    if (aPlant->MakesSun()) {
      aCount++;
    }
  }
  return aCount;
}

int Board::CountPlantByType(SeedType theSeedType) {
  int aCount = 0;
  for (Plant const *aPlant : Plants()) {
    if (aPlant->GetType() == theSeedType) {
      aCount++;
    }
  }
  return aCount;
}

Projectile *Board::AddProjectile(int theX, int theY, int theRenderOrder, int theRow, ProjectileType theProjectileType) {
  Projectile *aProjectile = mProjectiles.Add(theProjectileType.Create());
  if (aProjectile == nullptr) {
    return nullptr;
  }

  aProjectile->ProjectileInitialize(theX, theY, theRenderOrder, theRow);
  return aProjectile;
}

void Board::Pause(bool thePause) {
  if (mPaused == thePause) {
    return;
  }

  mPaused = thePause;
  if (thePause && mApp->mPlayerInfo->mCoins > 0) {
    mBank.ShowCoinBank();
  }

  if (!thePause || mApp->mGameScene != GameScenes::SCENE_LEVEL_INTRO) {
    mApp->mSoundSystem->GamePause(thePause);
    mApp->mMusic->GameMusicPause(thePause);
  }
}

void Board::UpdateGameObjects() {
  mMayHaveTangleKelpTargets = std::ranges::any_of(Plants(), [](const Plant *thePlant) {
    return thePlant->Is<Plants::TangleKelp>() && thePlant->mTargetZombieID != ZombieID::ZOMBIEID_NULL;
  });
  for (Plant *aPlant : Plants()) {
    aPlant->Update();
  }

  mMayHaveMindControlledZombies = std::ranges::any_of(Zombies(), [](const Zombie *theZombie) {
    return theZombie->mStatus.mMindControlled;
  });
  for (Zombie *aZombie : Zombies()) {
    aZombie->Update();
  }

  for (Projectile *aProjectile : Projectiles()) {
    aProjectile->Update();
  }

  for (Coin *aCoin : Coins()) {
    aCoin->Update();
  }

  for (LawnMower *aLawnMower : LawnMowers()) {
    aLawnMower->Update();
  }

  mTools.mCursorPreview->Update();
  mTools.mCursorObject->Update();

  const int aNumPackets = ClampInt(mSeedBank->mNumPackets, 0, SEEDBANK_MAX);
  for (int i = 0; i < aNumPackets; i++) {
    mSeedBank->mSeedPackets[i].Update();
  }
}

void Board::StopAllZombieSounds() {
  for (Zombie *aZombie : Zombies()) {
    aZombie->StopZombieSound();
  }
}

void Board::UpdateGame() {
  UpdateGameObjects();
  mFog.UpdateFogOffset();

  if (mApp->mGameScene != GameScenes::SCENE_PLAYING && !mApp->HasTrait(GameModeTraits::SCRIPTED_CUTSCENE)) {
    return;
  }

  mMainCounter++;
  mBank.UpdateSunSpawning();
  mWaves.UpdateZombieSpawning();
  mIce.UpdateIce();

  mFog.UpdateFogCountDown();

  mTutorial.UpdateFirstFrameTutorial();

  mWaves.UpdateProgressMeter();
}

void Board::Update() {
  TodHesitationBracket const aHesitation("Board::Update");

  Widget::Update();
  MarkDirty();

  mCutScene->Update();
  mTools.UpdateMousePosition();
  if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_ZEN_GARDEN) {
    mApp->mZenGarden->ZenGardenUpdate();
  }
  if (IsScaryPotterDaveTalking()) {
    mApp->UpdateCrazyDave();
  }

  if (mPaused) {
    mChallenge->Update();
    mTools.mCursorPreview->mVisible = false;
    mTools.mCursorObject->mVisible = false;
    return;
  }

  bool const aDisabled = !CanInteractWithBoardButtons() || mIgnoreMouseUp;
  if (!mMenuButton->mBtnNoDraw) {
    mMenuButton->mDisabled = aDisabled;
  }
  mMenuButton->Update();
  if (mStoreButton) {
    mStoreButton->mDisabled = aDisabled;
    mStoreButton->Update();
  }
  if (mSpeedButton) {
    mSpeedButton->mBtnNoDraw = mMenuButton->mBtnNoDraw || mApp->mGameScene != GameScenes::SCENE_PLAYING;
    mSpeedButton->mDisabled = aDisabled;
    mSpeedButton->mInverted = mApp->mSpeedUp;
    mSpeedButton->Update();
  }

  mApp->mEffectSystem->Update();
  mTutorial.mAdvice->Update();
  mTutorial.UpdateTutorial();

  mTools.UpdateCobCannonCursorDelay();
  mBank.UpdateSunWarning();
  if (mShakeCounter > 0) {
    mShakeCounter--;
    if (mShakeCounter == 0) {
      mX = 0;
      mY = 0;
    } else {
      if (Rand(3) == 0) {
        mShakeAmountX = -mShakeAmountX;
      }
      mX = TodAnimateCurve(12, 0, mShakeCounter, 0, mShakeAmountX, TodCurves::CURVE_BOUNCE);
      mY = TodAnimateCurve(12, 0, mShakeCounter, 0, mShakeAmountY, TodCurves::CURVE_BOUNCE);
    }
  }
  mBank.UpdateCoinBank();
  UpdateLayers();

  if (mTimeStopCounter > 0) {
    return;
  }

  mEffectCounter++;
  mScenery.UpdatePool();
  mScenery.UpdateBushes();

  mGrid.UpdateGridItems();
  UpdateFwoosh();
  UpdateGame();
  mFog.UpdateFog();
  mChallenge->Update();
  mCompletion.UpdateLevelEndSequence();
  mTools.mPrevMouseX = mApp->mWidgetManager->mLastMouseX;
  mTools.mPrevMouseY = mApp->mWidgetManager->mLastMouseY;
}

void Board::ProcessDeleteQueue() {
  {
    for (Plant *aPlant : PoolObjects(mPlants)) {
      if (aPlant->mDead) {
        mPlants.Remove(aPlant);
        mGrid.InvalidatePlantGrid();
      }
    }
  }
  {
    for (Zombie *aZombie : PoolObjects(mZombies)) {
      if (aZombie->mDead) {
        mZombies.Remove(aZombie);
      }
    }
  }
  {
    for (Projectile *aProjectile : PoolObjects(mProjectiles)) {
      if (aProjectile->mDead) {
        mProjectiles.Remove(aProjectile);
      }
    }
    mProjectiles.ReleaseReplaced();
  }
  {
    for (Coin *aCoin : PoolObjects(mCoins)) {
      if (aCoin->mDead) {
        mCoins.Remove(aCoin);
      }
    }
  }
  {
    for (LawnMower *aLawnMower : DataArrayObjects(mLawnMowers)) {
      if (aLawnMower->mDead) {
        mLawnMowers.DataArrayFree(aLawnMower);
      }
    }
  }
  {
    for (GridItem *aGridItem : DataArrayObjects(mGridItems)) {
      if (aGridItem->mDead) {
        mGridItems.DataArrayFree(aGridItem);
      }
    }
  }
}

bool Board::HasConveyorBeltSeedBank() const {
  return !mApp->GetLevelDefinition().mConveyorSeeds.empty();
}

int Board::GetNumSeedsInBank() const {
  const std::span<const SeedType> aSeeds = mApp->GetLevelDefinition().mSeeds;
  if (!aSeeds.empty()) {
    return static_cast<int>(aSeeds.size());
  }
  if (mApp->HasTrait(GameModeTraits::NO_SEED_BANK | GameModeTraits::FIXED_SEEDS)) {
    return 0;
  }
  if (HasConveyorBeltSeedBank()) {
    return 10;
  }
  int const aNumSeeds = mApp->mPlayerInfo->mPurchases[static_cast<int>(StoreItem::STORE_ITEM_PACKET_UPGRADE)] + 6;
  int const aSeedsAvailable = mApp->GetSeedsAvailable();
  return std::max(std::min({aNumSeeds, aSeedsAvailable, SEEDBANK_MAX}), 0);
}

int Board::GetSeedPacketPositionX(int theIndex) const {
  if (mApp->IsSlotMachineLevel()) {
    return theIndex * 59 + 247;
  }
  if (HasConveyorBeltSeedBank()) {
    return theIndex * 50 + 91;
  }

  if (mSeedBank->mNumPackets <= 7) {
    return theIndex * 59 + 85;
  }
  if (mSeedBank->mNumPackets == 8) {
    return theIndex * 54 + 81;
  }
  if (mSeedBank->mNumPackets == 9) {
    return theIndex * 52 + 80;
  }
  return theIndex * 51 + 79;
}

int Board::GetSeedBankExtraWidth() const {
  constexpr std::array EXTRA_WIDTHS{0, 60, 76, 112, 153};
  return EXTRA_WIDTHS[std::clamp(mSeedBank->mNumPackets, 6, 10) - 6];
}

ZombieID Board::ZombieGetID(const Zombie *theZombie) const {
  return mZombies.GetId(theZombie);
}

Zombie *Board::ZombieGet(ZombieID theZombieID) const {
  return mZombies.Get(static_cast<ZombieID>(static_cast<unsigned int>(theZombieID)));
}

Zombie *Board::ZombieTryToGet(ZombieID theZombieID) const {
  return mZombies.TryGet(static_cast<ZombieID>(static_cast<unsigned int>(theZombieID)));
}

/// @return The overlap between the 2 rectangles
/// @param rect1 Rectangle 1
/// @param rect2 Rectangle 2
int GetRectOverlap(const Rect &theRect1, const Rect &theRect2) {
  int aXmax = 0;
  int aRmin = 0;
  int aRmax = 0;

  if (theRect1.mX < theRect2.mX) {
    aRmin = theRect1.mX + theRect1.mWidth;
    aRmax = theRect2.mX + theRect2.mWidth;
    aXmax = theRect2.mX;
  } else {
    aRmin = theRect2.mX + theRect2.mWidth;
    aRmax = theRect1.mX + theRect1.mWidth;
    aXmax = theRect1.mX;
  }

  if (aRmin > aXmax && aRmin > aRmax) {
    aRmin = aRmax;
  }

  return aRmin - aXmax;
}

bool GetCircleRectOverlap(int theCircleX, int theCircleY, int theRadius, const Rect &theRect) {
  int dx = 0;
  int dy = 0;
  bool aXOut = false;
  bool aYOut = false;

  if (theCircleX < theRect.mX) {
    aXOut = true;
    dx = theRect.mX - theCircleX;
  } else if (theCircleX > theRect.mX + theRect.mWidth) {
    aXOut = true;
    dx = theCircleX - theRect.mX - theRect.mWidth;
  }
  if (theCircleY < theRect.mY) {
    aYOut = true;
    dy = theRect.mY - theCircleY;
  } else if (theCircleY > theRect.mY + theRect.mHeight) {
    aYOut = true;
    dy = theCircleY - theRect.mY - theRect.mHeight;
  }

  if (!aXOut && !aYOut) {
    return true;
  }
  if (aXOut && aYOut) {
    return dx * dx + dy * dy <= theRadius * theRadius;
  }
  if (aXOut) {
    return dx <= theRadius;
  }
  return dy <= theRadius;
}

DataArrayPointerRange<DataArray<TodParticleSystem, ParticleSystemID>, true> Board::Particles() const {
  return DataArrayLiveObjects(mApp->mEffectSystem->mParticleHolder->mParticleSystems);
}

DataArrayPointerRange<DataArray<Reanimation, ReanimationID>, true> Board::Reanimations() const {
  return DataArrayLiveObjects(mApp->mEffectSystem->mReanimationHolder->mReanimations);
}

void Board::KillAllPlantsInRadius(int theX, int theY, int theRadius) {
  for (Plant *aPlant : Plants()) {
    if (GetCircleRectOverlap(theX, theY, theRadius, aPlant->GetPlantRect())) {
      mStats.mPlantsEaten++;
      aPlant->Die();
    }
  }
}

unsigned int Board::SeedNotRecommendedForLevel(SeedType theSeedType) const {
  unsigned int aNotRec = 0;
  if (Plant::IsNocturnal(theSeedType) && !mScenery.StageIsNight()) {
    SetBit(aNotRec, NotRecommend::NOT_RECOMMENDED_NOCTURNAL, true);
  }
  if (theSeedType == SeedType::Of<Plants::CoffeeBean>() && mScenery.StageIsNight()) {
    SetBit(aNotRec, NotRecommend::NOT_RECOMMENDED_AT_NIGHT, true);
  }
  if (theSeedType == SeedType::Of<Plants::GraveBuster>() && !mScenery.StageHasGraveStones()) {
    SetBit(aNotRec, NotRecommend::NOT_RECOMMENDED_NEEDS_GRAVES, true);
  }
  if (theSeedType == SeedType::Of<Plants::Plantern>() && !mScenery.StageHasFog()) {
    SetBit(aNotRec, NotRecommend::NOT_RECOMMENDED_NEEDS_FOG, true);
  }
  if (theSeedType == SeedType::Of<Plants::FlowerPot>() && !mScenery.StageHasRoof()) {
    SetBit(aNotRec, NotRecommend::NOT_RECOMMENDED_NEEDS_ROOF, true);
  }
  if (mScenery.StageHasRoof() && (theSeedType == SeedType::Of<Plants::Spikeweed>() || theSeedType == SeedType::Of<Plants::Spikerock>())) {
    SetBit(aNotRec, NotRecommend::NOT_RECOMMENDED_ON_ROOF, true);
  }
  if (!mScenery.StageHasPool() && Plant::IsAquatic(theSeedType)) {
    SetBit(aNotRec, NotRecommend::NOT_RECOMMENDED_NEEDS_POOL, true);
  }
  return aNotRec;
}

Zombies::Boss *Board::GetBossZombie() {
  for (Zombie *aZombie : Zombies()) {
    if (auto *aBoss = aZombie->As<Zombies::Boss>()) {
      return aBoss;
    }
  }
  return nullptr;
}

int Board::GetLiveGargantuarCount() {
  int aCount = 0;
  for (const Zombie *aZombie : Zombies()) {
    if (!aZombie->IsDeadOrDying() && aZombie->Is<Zombies::Gargantuar>()) {
      aCount++;
    }
  }
  return aCount;
}

void Board::DoFwoosh(int theRow) {
  if (theRow < 0 || theRow >= MAX_GRID_SIZE_Y) {
    return;
  }

  int const aRenderOrder = MakeRenderOrder(RenderLayer::RENDER_LAYER_PARTICLE, theRow, 1);
  for (int i = 0; i < 12; i++) {
    Reanimation *aOriReanim = mApp->ReanimationTryToGet(mFwooshID[theRow][i]);
    if (aOriReanim) {
      aOriReanim->ReanimationDie();
    }

    float const aPosX = 750.0f * i / 11.0f + 10.0f;
    float const aPosY = mGrid.GetPosYBasedOnRow(aPosX + 10.0f, theRow) - 10.0f;
    Reanimation *aFwoosh = mApp->AddReanimation(aPosX, aPosY, aRenderOrder, ReanimationType::REANIM_JALAPENO_FIRE);
    aFwoosh->SetFramesForLayer("anim_flame");
    aFwoosh->mLoopType = ReanimLoopType::REANIM_LOOP_FULL_LAST_FRAME;
    aFwoosh->mAnimRate *= RandRangeFloat(0.7f, 1.3f);

    float const aScale = RandRangeFloat(0.9f, 1.1f);
    float const aFlip = (Rand(2) != 0) ? 1.0f : -1.0f;
    aFwoosh->OverrideScale(aScale * aFlip, 1);

    mFwooshID[theRow][i] = mApp->ReanimationGetID(aFwoosh);
  }
  mFwooshCountDown = 100;
}

void Board::UpdateFwoosh() {
  if (mFwooshCountDown == 0) {
    return;
  }

  int const aFwooshRemaining = TodAnimateCurve(50, 0, --mFwooshCountDown, 12, 0, TodCurves::CURVE_LINEAR);
  for (int aRow = 0; aRow < MAX_GRID_SIZE_Y; aRow++) {
    for (int i = 0; i < 12 - aFwooshRemaining; i++) {
      Reanimation *aFwoosh = mApp->ReanimationTryToGet(mFwooshID[aRow][i]);
      if (aFwoosh) {
        aFwoosh->SetFramesForLayer("anim_done");
        aFwoosh->mAnimRate = 15;
        aFwoosh->mLoopType = ReanimLoopType::REANIM_PLAY_ONCE_FULL_LAST_FRAME;
      }
      mFwooshID[aRow][i] = ReanimationID::REANIMATIONID_NULL;
    }
  }
}

std::vector<Zombie *> Board::GetZombiesInRadius(int theRow, int theX, int theY, int theRadius, int theRowRange,
                                                unsigned int theDamageRangeFlags) {
  std::vector<Zombie *> aVec;
  aVec.reserve(mZombies.GetSize());
  for (Zombie *aZombie : Zombies()) {
    if (aZombie->EffectedByDamage(theDamageRangeFlags)) {
      Rect const aZombieRect = aZombie->GetZombieRect();
      int aRowDist = aZombie->mRow - theRow;
      if (aZombie->Is<Zombies::Boss>()) {
        aRowDist = 0;
      }

      if (aRowDist <= theRowRange && aRowDist >= -theRowRange &&
          GetCircleRectOverlap(theX, theY, theRadius, aZombieRect)) {
        aVec.push_back(aZombie);
      }
    }
  }
  return aVec;
}

void Board::KillAllZombiesInRadius(int theRow, int theX, int theY, int theRadius, int theRowRange, bool theBurn,
                                   unsigned int theDamageRangeFlags) {
  for (Zombie *aZombie : Zombies()) {
    if (aZombie->EffectedByDamage(theDamageRangeFlags)) {
      Rect const aZombieRect = aZombie->GetZombieRect();
      int aRowDist = aZombie->mRow - theRow;
      if (aZombie->Is<Zombies::Boss>()) {
        aRowDist = 0;
      }

      if (aRowDist <= theRowRange && aRowDist >= -theRowRange &&
          GetCircleRectOverlap(theX, theY, theRadius, aZombieRect)) {
        if (theBurn) {
          aZombie->ApplyBurn();
        } else {
          aZombie->TakeDamage(1800, GetBit(DamageFlags::DAMAGE_HITS_SHIELD_AND_BODY) |
                                        GetBit(DamageFlags::DAMAGE_DOESNT_LEAVE_BODY));
        }
      }
    }
  }

  int const aGridX = mGrid.PixelToGridXKeepOnBoard(theX, theY);
  int const aGridY = mGrid.PixelToGridYKeepOnBoard(theX, theY);
  for (GridItem *aGridItem : GridItems()) {
    if (aGridItem->mGridItemType == GridItemType::GRIDITEM_LADDER &&
        GridInRange(aGridItem->mGridX, aGridItem->mGridY, aGridX, aGridY, theRowRange, theRowRange)) {
      aGridItem->GridItemDie();
    }
  }
}

void Board::RemoveParticleByType(ParticleEffect theEffectType) const {
  for (TodParticleSystem *aParticle : Particles()) {
    if (aParticle->mEffectType == theEffectType) {
      aParticle->ParticleSystemDie();
    }
  }
}

void Board::ShakeBoard(int theShakeAmountX, int theShakeAmountY) {
  mShakeCounter = 12;
  mShakeAmountX = theShakeAmountX;
  mShakeAmountY = theShakeAmountY;
}

LawnMower *Board::FindLawnMowerInRow(int theRow) {
  for (LawnMower *aLawnMower : LawnMowers()) {
    if (aLawnMower->mRow == theRow) {
      return aLawnMower;
    }
  }
  return nullptr;
}

int Board::CountZombieByType(ZombieType theZombieType) {
  int aCount = 0;

  for (Zombie const *aZombie : Zombies()) {
    if (aZombie->GetType() == theZombieType) {
      aCount++;
    }
  }

  return aCount;
}

unsigned int Board::GetLevelRandSeed() const {
  unsigned int aRndSeed = static_cast<unsigned int>(mApp->mPlayerInfo->mId) + mBoardRandSeed;
  if (mApp->IsAdventureMode()) {
    aRndSeed += mApp->mPlayerInfo->mFinishedAdventure * 101 + mLevel;
  } else {
    aRndSeed += mChallenge->mSurvivalStage * 101 + static_cast<int>(mApp->mGameMode);
  }
  return aRndSeed;
}

Zombie *Board::AddZombieInRow(ZombieType theZombieType, int theRow, int theFromWave) {
  if (!theZombieType || theRow < 0 || theRow >= MAX_GRID_SIZE_Y) {
    TodTrace("[LawnProject] - Invalid zombie type {} or row {}", theZombieType.GetName(), theRow);
    return nullptr;
  }
  if (!HasRoomForZombie()) {
    return nullptr;
  }

  bool const aVariant = Rand(5) == 0;
  Zombie *aZombie = mZombies.Add(theZombieType.Create());
  aZombie->ZombieInitialize(theRow, aVariant, nullptr, theFromWave);
  aZombie->OnAddedToBoard();
  return aZombie;
}

Zombie *Board::AddFollower(Zombie &theLeader) {
  if (!HasRoomForZombie()) {
    return nullptr;
  }

  Zombie *aFollower = mZombies.Add(theLeader.GetType().Create());
  aFollower->ZombieInitialize(theLeader.mRow, false, &theLeader, theLeader.mFromWave);
  return aFollower;
}

bool Board::HasRoomForZombie() const {
  if (mZombies.GetSize() < mZombies.GetCapacity() - 1) {
    return true;
  }
  TodTrace("[LawnProject] - Too many zombies!!");
  return false;
}

void Board::RemoveAllZombies() {
  for (Zombie *aZombie : Zombies()) {
    if (!aZombie->IsDeadOrDying()) {
      aZombie->DieNoLoot();
    }
  }
}

void Board::RemoveZombiesForRepick() {
  for (Zombie *aZombie : Zombies()) {
    if (!aZombie->IsDeadOrDying() && aZombie->mStatus.mMindControlled && aZombie->mPosX > 720) {
      aZombie->DieNoLoot();
    }
  }
}

void Board::RemoveCutsceneZombies() {
  for (Zombie *aZombie : Zombies()) {
    if (aZombie->mFromWave == Zombie::ZOMBIE_WAVE_CUTSCENE) {
      aZombie->DieNoLoot();
    }
  }
}
