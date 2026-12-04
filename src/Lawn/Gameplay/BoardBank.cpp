#include "Gameplay/BoardBank.hpp"

#include <algorithm>
#include <string>

#include "Common/ConstEnums.hpp"
#include "Common/GameConstants.hpp"
#include "Common/Resources.hpp"
#include "Gameplay/Board.hpp"
#include "Gameplay/Cutscene.hpp"
#include "Gameplay/GameModes.hpp"
#include "Gameplay/ZenGarden.hpp"
#include "LawnApp.hpp"
#include "Objects/CoinType.hpp"
#include "Objects/PlantType.hpp"
#include "Save/PlayerInfo.hpp"
#include "Save/SaveContext.hpp"
#include "SexyAppFramework/Common.hpp"
#include "SexyAppFramework/Graphics.hpp"
#include "SexyAppFramework/Image.hpp"
#include "System/Achievements.hpp"
#include "TodLib/TodCommon.hpp"
#include "TodLib/TodFoley.hpp"
#include "Widget/StoreScreen.hpp"

using namespace Sexy;

int BoardBank::GetStartingSunMoney() const {
  if (mBoard.mApp->IsFirstTimeAdventureMode() && mBoard.mLevel == 1) {
    return 150;
  }

  return mBoard.mApp->GetLevelDefinition().mStartingSun;
}

void BoardBank::ShowCoinBank(int theDuration) {
  mCoinBankFadeCount = theDuration;
}

void BoardBank::UpdateSunSpawning() {
  if (mBoard.mScenery.StageIsNight() || mBoard.mCompletion.HasLevelAwardDropped() || mBoard.mApp->HasTrait(GameModeTraits::NO_SUN_FROM_SKY) || mBoard.HasConveyorBeltSeedBank() ||
      mBoard.mTutorial.mTutorialState == TutorialState::TUTORIAL_SLOT_MACHINE_PULL) {
    return;
  }

  if ((mBoard.mTutorial.mTutorialState == TutorialState::TUTORIAL_LEVEL_1_PICK_UP_PEASHOOTER ||
       mBoard.mTutorial.mTutorialState == TutorialState::TUTORIAL_LEVEL_1_PLANT_PEASHOOTER) &&
      (mBoard.mPlants.GetSize() == 0)) {
    return;
  }

  mSunCountDown--;
  if (mSunCountDown != 0) {
    return;
  }

  mNumSunsFallen++;
  mSunCountDown = std::min(SUN_COUNTDOWN_MAX, SUN_COUNTDOWN + mNumSunsFallen * 10) + Rand(SUN_COUNTDOWN_RANGE);
  mBoard.AddCoin(RandRangeInt(100, 649), 60, mBoard.mApp->GetLevelDefinition().mSunFromSky, CoinMotion::COIN_MOTION_FROM_SKY);
}

void BoardBank::AddSunMoney(int theAmount) {
  mSunMoney += theAmount;
  if (mSunMoney >= 8000) {
    mBoard.mApp->mAchievements->GiveAchievement(AchievementID::ACHIEVEMENT_SUNNY_DAYS);
  }

  mSunMoney = std::min(mSunMoney, 9990);
}

int BoardBank::CountSunBeingCollected() {
  int aCount = 0;
  for (Coin const *aCoin : mBoard.Coins()) {
    if (aCoin->mIsBeingCollected && aCoin->IsSun()) {
      aCount += aCoin->GetSunValue();
    }
  }
  return aCount;
}

int BoardBank::CountCoinsBeingCollected() {
  int aCount = 0;
  for (Coin const *aCoin : mBoard.Coins()) {
    if (aCoin->mIsBeingCollected && aCoin->IsMoney()) {
      aCount += Coin::GetCoinValue(aCoin->GetType());
    }
  }
  return aCount;
}

bool BoardBank::TakeSunMoney(int theAmount) {
  if (CanTakeSunMoney(theAmount)) {
    mSunMoney -= theAmount;
    return true;
  }

  mBoard.mApp->PlaySample(Sexy::SOUND_BUZZER);
  mOutOfMoneyCounter = 70;
  return false;
}

bool BoardBank::CanTakeSunMoney(int theAmount) {
  return theAmount <= mSunMoney + CountSunBeingCollected();
}

int BoardBank::CountCoinByType(CoinType theCoinType) {
  int aCount = 0;

  for (Coin const *aCoin : mBoard.Coins()) {
    if (aCoin->GetType() == theCoinType) {
      aCount++;
    }
  }

  return aCount;
}

void BoardBank::DropLootPiece(int thePosX, int thePosY, int theDropFactor) {
  if (DropUnlockPresent(thePosX, thePosY)) {
    return;
  }

  int aDropHit = Rand(30000);
  if (mBoard.mApp->IsFirstTimeAdventureMode() && mBoard.mLevel == 11 && !mDroppedFirstCoin && mBoard.mWaves.mCurrentWave > 5) {
    aDropHit = 1000;
  }
  if (mBoard.mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_COLUMN) {
    aDropHit *= 5;
  }

  if (mBoard.mApp->IsWhackAZombieLevel()) {
    int const aSunChanceMin = 2500;
    int aSunChanceMax = 5000;
    if (mSunMoney > 500) {
      aSunChanceMax = 2800;
    } else if (mSunMoney > 350) {
      aSunChanceMax = 3100;
    } else if (mSunMoney > 200) {
      aSunChanceMax = 3700;
    }
    if (aDropHit >= aSunChanceMin * theDropFactor && aDropHit <= aSunChanceMax * theDropFactor) {
      mBoard.mApp->PlayFoley(FoleyType::FOLEY_SPAWN_SUN);
      mBoard.AddCoin(thePosX - 20, thePosY, CoinType::Of<Coins::Sun>(), CoinMotion::COIN_MOTION_COIN);
      mBoard.AddCoin(thePosX - 40, thePosY, CoinType::Of<Coins::Sun>(), CoinMotion::COIN_MOTION_COIN);
      mBoard.AddCoin(thePosX - 60, thePosY, CoinType::Of<Coins::Sun>(), CoinMotion::COIN_MOTION_COIN);
      return;
    }
  }

  if (mBoard.mWaves.mTotalSpawnedWaves > 70) {
    return;
  }

  CoinType const aCoinType = PickLootCoinType(aDropHit, theDropFactor);
  if (!aCoinType) {
    return;
  }

  if (mBoard.mApp->IsWallnutBowlingLevel() && Coin::IsMoney(aCoinType)) {
    return;
  }

  if (mBoard.mApp->IsFirstTimeAdventureMode() && mBoard.mLevel == 11) {
    int aMoney = Coin::GetCoinValue(CoinType::Of<Coins::Gold>()) * static_cast<int>(mBoard.mLawnMowers.mSize);
    int const aCost = StoreScreen::GetItemCost(*mBoard.mApp->mPlayerInfo, StoreItem::STORE_ITEM_PACKET_UPGRADE);
    aMoney += mBoard.mApp->mPlayerInfo->mCoins + CountCoinsBeingCollected();
    if (Coin::GetCoinValue(aCoinType) + aMoney >= aCost) {
      return;
    }
  }

  mBoard.mApp->PlayFoley(FoleyType::FOLEY_SPAWN_SUN);
  mBoard.AddCoin(thePosX - 40, thePosY, aCoinType, CoinMotion::COIN_MOTION_COIN);
  mDroppedFirstCoin = true;
}

// @return True if the zombie dropped the present that unlocks minigames or puzzle mode
bool BoardBank::DropUnlockPresent(int thePosX, int thePosY) {
  if (!mBoard.mApp->IsFirstTimeAdventureMode() || mBoard.mWaves.mCurrentWave <= 5) {
    return false;
  }

  CoinType aPresent;
  if (mBoard.mLevel == 22 && !mBoard.mApp->mPlayerInfo->mHasUnlockedMinigames) {
    aPresent = CoinType::Of<Coins::PresentMinigames>();
  } else if (mBoard.mLevel == 36 && !mBoard.mApp->mPlayerInfo->mHasUnlockedPuzzleMode) {
    aPresent = CoinType::Of<Coins::PresentPuzzleMode>();
  } else {
    return false;
  }

  if (CountCoinByType(aPresent) != 0) {
    return false;
  }

  mBoard.mApp->PlayFoley(FoleyType::FOLEY_ART_CHALLENGE);
  mBoard.AddCoin(thePosX, thePosY, aPresent, CoinMotion::COIN_MOTION_COIN);
  return true;
}

// @return What theDropHit (lower is rarer) drops, if anything
CoinType BoardBank::PickLootCoinType(int theDropHit, int theDropFactor) const {
  bool const aIsReplayingAdventure = mBoard.mApp->IsAdventureMode() && !mBoard.mApp->IsFirstTimeAdventureMode();
  bool const aIsEndless = LawnApp::IsSurvivalEndless(mBoard.mApp->mGameMode);

  int aPottedPlantChance = 0;
  if (mBoard.mApp->mZenGarden->CanDropPottedPlantLoot()) {
    aPottedPlantChance = aIsEndless ? 3 : 12;
    if (aIsReplayingAdventure) {
      aPottedPlantChance = 24;
    }
  }

  int aChocolateChance = aPottedPlantChance;
  if (mBoard.mApp->mZenGarden->CanDropChocolate()) {
    if (aIsReplayingAdventure) {
      aChocolateChance += 72;
    } else {
      aChocolateChance += aIsEndless ? 9 : 36;
    }
  }

  int const aDiamondChance = aChocolateChance + 14;
  int const aGoldChance = aChocolateChance + 250;
  int const aSilverChance = aChocolateChance + 2500;

  if (theDropHit < aPottedPlantChance * theDropFactor) {
    return CoinType::Of<Coins::PresentPlant>();
  }
  if (theDropHit < aChocolateChance * theDropFactor) {
    return CoinType::Of<Coins::Chocolate>();
  }
  if (theDropHit < aDiamondChance * theDropFactor) {
    return mBoard.mApp->mPlayerInfo->mPurchases[StoreItem::STORE_ITEM_PACKET_UPGRADE] < 1 ? CoinType::Of<Coins::Gold>()
                                                                                          : CoinType::Of<Coins::Diamond>();
  }
  if (theDropHit < aGoldChance * theDropFactor) {
    return CoinType::Of<Coins::Gold>();
  }
  if (theDropHit < aSilverChance * theDropFactor) {
    return CoinType::Of<Coins::Silver>();
  }
  return {};
}

bool BoardBank::CanDropLoot() const {
  return !mBoard.mApp->HasTrait(GameModeTraits::SCRIPTED_CUTSCENE) && (!mBoard.mApp->IsFirstTimeAdventureMode() || mBoard.mLevel >= 11);
}

bool BoardBank::PlantUsesAcceleratedPricing(SeedType theSeedType) const {
  return Plant::IsUpgrade(theSeedType) && LawnApp::IsSurvivalEndless(mBoard.mApp->mGameMode);
}

int BoardBank::GetCurrentPlantCost(SeedType theSeedType, SeedType theImitaterType) {
  int aCost = Plant::GetCost(theSeedType, theImitaterType);
  if (PlantUsesAcceleratedPricing(theSeedType)) {
    aCost += mBoard.CountPlantByType(theSeedType) * 50;
  }
  return aCost;
}

void BoardBank::UpdateSunWarning() {
  if (mOutOfMoneyCounter > 0) {
    mOutOfMoneyCounter--;
  }
}

void BoardBank::UpdateCoinBank() {
  if (mCoinBankFadeCount > 0 && mBoard.mApp->GetDialog(LawnApp::PACKET_SLOT_DIALOG) == nullptr) {
    mCoinBankFadeCount--;
  }
}

void BoardBank::DrawUICoinBank(Graphics *g) {
  if (mBoard.mApp->mGameScene != GameScenes::SCENE_PLAYING && mBoard.mApp->mCrazyDaveState == CrazyDaveState::CRAZY_DAVE_OFF) {
    return;
  }

  if (mCoinBankFadeCount <= 0) {
    return;
  }

  int aPosX = 57 - mBoard.mApp->mSideWidth - mBoard.mX;
  int const aPosY = 599 - Sexy::IMAGE_COINBANK->GetHeight();
  if (mBoard.mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_ZEN_GARDEN ||
      mBoard.mApp->mCrazyDaveState != CrazyDaveState::CRAZY_DAVE_OFF) {
    aPosX = 450 - mBoard.mX;
  }

  g->SetColorizeImages(true);
  int const anAlpha = ClampInt(255 * mCoinBankFadeCount / 15, 0, 255);
  g->SetColor(Color(255, 255, 255, anAlpha));
  g->DrawImage(Sexy::IMAGE_COINBANK, aPosX, aPosY);

  g->SetColor(Color(180, 255, 90, anAlpha));
  g->SetFont(Sexy::FONT_CONTINUUMBOLD14);
  std::string const aCoinLabel = LawnApp::GetMoneyString(mBoard.mApp->mPlayerInfo->mCoins);
  g->DrawString(aCoinLabel, aPosX + 116 - Sexy::FONT_CONTINUUMBOLD14->StringWidth(aCoinLabel), aPosY + 24);
  g->SetColorizeImages(false);
}

void BoardBank::Sync(SaveContext &theContext) {
  SYNC(mSunCountDown);
  SYNC(mNumSunsFallen);
  SYNC(mSunMoney);
  SYNC(mOutOfMoneyCounter);
  SYNC(mCoinBankFadeCount);
  SYNC(mDroppedFirstCoin);
}
