#pragma once

#include <array>
#include <cstdint>
#include <ctime>
#include <string>

#include "Common/ConstEnums.hpp"
#include "Objects/PlantType.hpp"
#include "SexyAppFramework/EnumUtils.hpp"

class ProfileSyncer;
class SaveContext;

inline constexpr int MAX_POTTED_PLANTS = 200;
inline constexpr int MAX_NUM_ZOMBATARS = 100;
inline constexpr int PURCHASE_COUNT_OFFSET = 1000;

class PottedPlant {
public:
  enum class FacingDirection : int {
    FACING_RIGHT,
    FACING_LEFT,
  };

  SeedType mSeedType;
  GardenType mWhichZenGarden{};
  int mX{};
  int mY{};
  FacingDirection mFacing{};

  int64_t mLastWateredTime{};
  DrawVariation mDrawVariation{};
  PottedPlantAge mPlantAge{};
  int mTimesFed{};
  int mFeedingsPerGrow{};
  PottedPlantNeed mPlantNeed{};

  int64_t mLastNeedFulfilledTime{};
  int64_t mLastFertilizedTime{};
  int64_t mLastChocolateTime{};

  void InitializePottedPlant(SeedType theSeedType);

  void Sync(SaveContext &theContext);
};

class Zombatar {
public:
  int mSkinColor;
  int mClothes;
  int mClothesColor;
  int mTidbits;
  int mTidbitsColor;
  int mAccessories;
  int mAccessoriesColor;
  int mFacialHair;
  int mFacialHairColor;
  int mHair;
  int mHairColor;
  int mEyewear;
  int mEyewearColor;
  int mHat;
  int mHatColor;
  int mBackdrop;
  int mBackdropColor;

  void Sync(SaveContext &theContext);
};

class PlayerInfo {
public:
  std::string mName;
  unsigned long mUseSeq = 0;
  unsigned long mId = 0;
  int mLevel = 0;
  int mCoins = 0;
  int mFinishedAdventure = 0;
  Sexy::EnumArray<int, GameMode::NUM_GAME_MODES> mChallengeRecords{};
  Sexy::EnumArray<int, StoreItem::NUM_STORE_ITEM_MAX> mPurchases{};
  int mPlayTimeActivePlayer = 0;
  int mZombiesKilled = 0;
  int mPlantsLost = 0;
  std::array<int, ZombieType::GetCount()> mZombiesKilledByType{};
  std::array<int, NUM_PLANT_TYPES> mPlantsPlantedByType{};
  std::array<int, NUM_PLANT_TYPES> mPlantsLostByType{};
  int mPlayTimeInactivePlayer = 0;
  bool mHasUsedCheatKeys = false;
  bool mHasWokenStinky = false;
  int mDidntPurchasePacketUpgrade = 0;
  std::time_t mLastStinkyWakeTime = 0;
  std::time_t mLastStinkyChocolateTime = 0;
  int mStinkyPosX = 0;
  int mStinkyPosY = 0;
  bool mHasUnlockedMinigames = false;
  bool mHasUnlockedPuzzleMode = false;
  bool mHasNewMiniGame = false;
  bool mHasNewScaryPotter = false;
  bool mHasNewIZombie = false;
  bool mHasNewSurvival = false;
  bool mHasUnlockedSurvivalMode = false;
  bool mNeedsMessageOnGameSelector = false;
  bool mNeedsMagicTacoReward = false;
  bool mHasSeenStinky = false;
  bool mHasSeenUpsell = false;
  bool mAcceptedZombatarTOS = false;
  int mNumPottedPlants = 0;
  int mZombatarIndex = 0;
  int mNumZombatars = 0;
  std::array<PottedPlant, MAX_POTTED_PLANTS> mPottedPlant{};
  Sexy::EnumArray<bool, AchievementID::NUM_ACHIEVEMENT_TYPES> mEarnedAchievements{};
  Sexy::EnumArray<bool, AchievementID::NUM_ACHIEVEMENT_TYPES> mShownAchievements{};
  std::array<Zombatar, MAX_NUM_ZOMBATARS> mZombatars{};

  PlayerInfo();

  void Reset();
  void AddCoins(int theAmount);
  void SyncSummary(ProfileSyncer &theSync);
  void SyncDetails(ProfileSyncer &theSync);
  void DeleteUserFiles();
  void LoadDetails();
  void SaveDetails();
  int GetLevel() const {
    return mLevel;
  }
  void SetLevel(int theLevel) {
    mLevel = theLevel;
  }
  void ResetChallengeRecord(GameMode theGameMode);
  void RecordZombieKill(ZombieType theZombieType);
  void RecordPlantPlanted(SeedType theSeedType);
  void RecordPlantLost(SeedType theSeedType);
  int GetZombieKills(ZombieType theZombieType) const;
  int GetPlantPlanted(SeedType theSeedType) const;
  int GetPlantLost(SeedType theSeedType) const;
  int GetTotalPlantsPlanted() const;
};
