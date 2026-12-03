#include "Save/PlayerInfo.hpp"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <ctime>
#include <filesystem>
#include <format>
#include <fstream>
#include <limits>
#include <numeric>
#include <utility>

#include "Common/ConstEnums.hpp"
#include "Common/LawnCommon.hpp"
#include "Gameplay/ZenGarden.hpp"
#include "Objects/PlantType.hpp"
#include "Objects/ZombieType.hpp"
#include "Save/ProfileSyncer.hpp"
#include "SexyAppFramework/Common.hpp"
#include "SexyAppFramework/EnumUtils.hpp"
#include "SexyAppFramework/SexyAppBase.hpp"
#include "TodLib/TodCommon.hpp"
#include "TodLib/TodDebug.hpp"
#include "Widget/ChallengeScreen.hpp"

using namespace Sexy;

PlayerInfo::PlayerInfo() {
  Reset();
}

namespace {
void ReadPottedPlant(const nlohmann::json &j, PottedPlant &p);
void WritePottedPlant(nlohmann::json &j, const PottedPlant &p);
void ReadZombatar(const nlohmann::json &j, Zombatar &z);
void WriteZombatar(nlohmann::json &j, const Zombatar &z);

void SanitizePottedPlant(PottedPlant &thePottedPlant) {
  if (!IsPlantType(thePottedPlant.mSeedType)) {
    thePottedPlant.mSeedType = SeedType::Of<Plants::Marigold>();
  }
  if (thePottedPlant.mWhichZenGarden < GardenType::GARDEN_MAIN ||
      thePottedPlant.mWhichZenGarden >= GardenType::GARDEN_TOTAL) {
    thePottedPlant.mWhichZenGarden = GardenType::GARDEN_MAIN;
  }
  if (thePottedPlant.mFacing != PottedPlant::FacingDirection::FACING_RIGHT &&
      thePottedPlant.mFacing != PottedPlant::FacingDirection::FACING_LEFT) {
    thePottedPlant.mFacing = PottedPlant::FacingDirection::FACING_RIGHT;
  }
  if (thePottedPlant.mDrawVariation < DrawVariation::VARIATION_NORMAL ||
      thePottedPlant.mDrawVariation > DrawVariation::VARIATION_AQUARIUM) {
    thePottedPlant.mDrawVariation = DrawVariation::VARIATION_NORMAL;
  }
  thePottedPlant.mPlantAge = static_cast<PottedPlantAge>(ClampInt(static_cast<int>(thePottedPlant.mPlantAge),
                                                                  static_cast<int>(PottedPlantAge::PLANTAGE_SPROUT),
                                                                  static_cast<int>(PottedPlantAge::PLANTAGE_FULL)));
  thePottedPlant.mPlantNeed = static_cast<PottedPlantNeed>(ClampInt(static_cast<int>(thePottedPlant.mPlantNeed),
                                                                    static_cast<int>(PottedPlantNeed::PLANTNEED_NONE),
                                                                    static_cast<int>(PottedPlantNeed::PLANTNEED_PHONOGRAPH)));
  thePottedPlant.mX = ClampInt(thePottedPlant.mX, 0, ZEN_MAX_GRIDSIZE_X - 1);
  thePottedPlant.mY = ClampInt(thePottedPlant.mY, 0, ZEN_MAX_GRIDSIZE_Y - 1);
}
} // namespace

void PlayerInfo::SyncSummary(ProfileSyncer &theSync) {
  theSync.SyncString("name", mName);
  theSync.SyncUnsignedLong("use_seq", mUseSeq);
  theSync.SyncUnsignedLong("id", mId);
}

void PlayerInfo::SyncDetails(ProfileSyncer &theSync) {
  if (theSync.mReading) {
    Reset();
  }

  theSync.SyncInt("level", mLevel);
  theSync.SyncInt("coins", mCoins);
  theSync.SyncInt("has_finished_adventure", mFinishedAdventure);

  theSync.SyncFixedArray("challenge_records", mChallengeRecords);
  // The Stinky slot has always stored an epoch timestamp rather than a count.
  Sexy::EnumArray<std::time_t, StoreItem::NUM_STORE_ITEM_MAX> aPurchases{};
  if (!theSync.mReading) {
    std::ranges::copy(mPurchases, aPurchases.begin());
    aPurchases[StoreItem::STORE_ITEM_STINKY_THE_SNAIL] = mLastStinkyWakeTime;
  }
  theSync.SyncFixedArray("purchases", aPurchases);
  if (theSync.mReading) {
    mLastStinkyWakeTime = aPurchases[StoreItem::STORE_ITEM_STINKY_THE_SNAIL];
    aPurchases[StoreItem::STORE_ITEM_STINKY_THE_SNAIL] = 0;
    for (std::size_t i = 0; i < aPurchases.size(); ++i) {
      if (std::in_range<int>(aPurchases[i])) {
        mPurchases[i] = static_cast<int>(aPurchases[i]);
      }
    }
  }

  theSync.SyncInt("playtime_active", mPlayTimeActivePlayer);
  theSync.SyncInt("zombies_killed", mZombiesKilled);
  theSync.SyncInt("plants_lost", mPlantsLost);
  theSync.SyncFixedArray("zombies_killed_by_type", mZombiesKilledByType);
  theSync.SyncFixedArray("plants_planted_by_type", mPlantsPlantedByType);
  theSync.SyncFixedArray("plants_lost_by_type", mPlantsLostByType);
  mZombiesKilled = std::max(0, mZombiesKilled);
  mPlantsLost = std::max(0, mPlantsLost);
  for (int &aCount : mZombiesKilledByType) {
    aCount = std::max(0, aCount);
  }
  for (int &aCount : mPlantsPlantedByType) {
    aCount = std::max(0, aCount);
  }
  for (int &aCount : mPlantsLostByType) {
    aCount = std::max(0, aCount);
  }
  theSync.SyncInt("playtime_inactive", mPlayTimeInactivePlayer);
  theSync.SyncBool("used_cheat_keys", mHasUsedCheatKeys);
  theSync.SyncBool("woken_stinky", mHasWokenStinky);
  theSync.SyncInt("didnt_purchase_seed_packet_upgrade", mDidntPurchasePacketUpgrade);
  theSync.SyncTime("last_stinky_chocolate_time", mLastStinkyChocolateTime);
  theSync.SyncInt("stinky_pos_x", mStinkyPosX);
  theSync.SyncInt("stinky_pos_y", mStinkyPosY);
  theSync.SyncBool("has_unlocked_minigames", mHasUnlockedMinigames);
  theSync.SyncBool("has_unlocked_puzzle", mHasUnlockedPuzzleMode);
  theSync.SyncBool("has_new_minigame", mHasNewMiniGame);
  theSync.SyncBool("has_new_scarypotter", mHasNewScaryPotter);
  theSync.SyncBool("has_new_izombie", mHasNewIZombie);
  theSync.SyncBool("has_new_survival", mHasNewSurvival);
  theSync.SyncBool("unlocked_survival", mHasUnlockedSurvivalMode);
  theSync.SyncBool("needs_message_on_gameselector", mNeedsMessageOnGameSelector);
  theSync.SyncBool("needs_magic_taco_reward", mNeedsMagicTacoReward);
  theSync.SyncBool("seen_stinky", mHasSeenStinky);
  theSync.SyncBool("seen_upsell", mHasSeenUpsell);
  theSync.SyncBool("accepted_zombatar_tos", mAcceptedZombatarTOS);
  theSync.SyncInt("zombatar_index", mZombatarIndex);

  theSync.SyncArray("potted_plants", mPottedPlant, mNumPottedPlants, ReadPottedPlant, WritePottedPlant);
  theSync.SyncFixedArray("achievements_shown", mShownAchievements);
  theSync.SyncFixedArray("achievements_earned", mEarnedAchievements);
  theSync.SyncArray("zombatars", mZombatars, mNumZombatars, ReadZombatar, WriteZombatar);

  TOD_ASSERT(mNumPottedPlants <= MAX_POTTED_PLANTS);
  TOD_ASSERT(mNumZombatars <= MAX_NUM_ZOMBATARS);

  if (theSync.mReading) {
    mNumPottedPlants = ClampInt(mNumPottedPlants, 0, MAX_POTTED_PLANTS);
    mNumZombatars = ClampInt(mNumZombatars, 0, MAX_NUM_ZOMBATARS);
    mZombatarIndex = ClampInt(mZombatarIndex, -1, mNumZombatars - 1);
    for (int i = 0; i < mNumPottedPlants; i++) {
      SanitizePottedPlant(mPottedPlant[i]);
    }
  }
}

void PlayerInfo::LoadDetails() {
  try {
    std::string aFileName = GetAppDataFolder() + std::format("profiles/user{}.json", mId);
    if (std::filesystem::exists(aFileName)) {
      ProfileSyncer aSync(aFileName);
      if (aSync.mCanRead) {
        aSync.mReading = true;
        SyncDetails(aSync);
      } else {
        TodTraceAndLog("[LawnProject] - Couldn't read profile : {}\nResetting it", aFileName);
        Reset();
      }
    }
  } catch (const nlohmann::json::exception &anError) {
    TodTraceAndLog("[LawnProject] - Failed to parse profile data, resetting it\n");
    TodTraceAndLog("[LawnProject] - JSON Reading Error: {}", anError.what());
    Reset();
  }
}

void PlayerInfo::SaveDetails() {
  MkDir(GetAppDataFolder() + "profiles");
  std::string const aFileName = GetAppDataFolder() + std::format("profiles/user{}.json", mId);
  ProfileSyncer aSync;
  SyncDetails(aSync);
  std::ofstream aOutFile(aFileName);
  if (aOutFile) {
    aOutFile << aSync.mJSON.dump(4);
  }
}

void PlayerInfo::DeleteUserFiles() {
  std::string const aFilename = GetAppDataFolder() + std::format("profiles/user{}.json", mId);
  if (std::filesystem::exists(aFilename)) {
    gSexyAppBase->EraseFile(aFilename);

    for (int i = 0; i < static_cast<int>(GameMode::NUM_GAME_MODES); i++) {
      std::string const aFileName = GetSavedGameName(static_cast<GameMode>(i), mId);
      gSexyAppBase->EraseFile(aFileName + ".data");
    }
  }
}

void PlayerInfo::Reset() {
  mLevel = 1;
  mCoins = 0;
  mFinishedAdventure = 0;
  mChallengeRecords = {};
  mPurchases = {};
  mPlayTimeActivePlayer = 0;
  mZombiesKilled = 0;
  mPlantsLost = 0;
  mZombiesKilledByType = {};
  mPlantsPlantedByType = {};
  mPlantsLostByType = {};
  mPlayTimeInactivePlayer = 0;
  mHasUsedCheatKeys = false;
  mHasWokenStinky = false;
  mDidntPurchasePacketUpgrade = 0;
  mLastStinkyWakeTime = 0;
  mLastStinkyChocolateTime = 0;
  mStinkyPosX = 0;
  mStinkyPosY = 0;
  mHasUnlockedMinigames = false;
  mHasUnlockedPuzzleMode = false;
  mHasNewMiniGame = false;
  mHasNewScaryPotter = false;
  mHasNewIZombie = false;
  mHasNewSurvival = false;
  mHasUnlockedSurvivalMode = false;
  mNeedsMessageOnGameSelector = false;
  mNeedsMagicTacoReward = false;
  mHasSeenStinky = false;
  mHasSeenUpsell = false;
  mAcceptedZombatarTOS = false;
  mPottedPlant = {};
  mEarnedAchievements = {};
  mShownAchievements = {};
  mZombatars = {};
  mNumPottedPlants = 0;
  mNumZombatars = 0;
  mZombatarIndex = -1;
}

void PlayerInfo::AddCoins(int theAmount) {
  mCoins += theAmount;
  if (mCoins > 99999) {
    mCoins = 99999;
  } else if (mCoins < 0) {
    mCoins = 0;
  }
}

void PlayerInfo::ResetChallengeRecord(GameMode theGameMode) {
  int const aGameMode = static_cast<int>(theGameMode) - static_cast<int>(GameMode::GAMEMODE_SURVIVAL_NORMAL_STAGE_1);
  TOD_ASSERT(aGameMode >= 0 && aGameMode <= NUM_CHALLENGE_MODES);
  if (aGameMode < 0 || aGameMode >= static_cast<int>(GameMode::NUM_GAME_MODES)) {
    return;
  }

  mChallengeRecords[aGameMode] = 0;
}

void PlayerInfo::RecordZombieKill(ZombieType theZombieType) {
  if (mZombiesKilled < std::numeric_limits<int>::max()) {
    ++mZombiesKilled;
  }
  int const anIndex = theZombieType.GetIndex();
  if (anIndex >= 0 && static_cast<size_t>(anIndex) < mZombiesKilledByType.size() &&
      mZombiesKilledByType[anIndex] < std::numeric_limits<int>::max()) {
    ++mZombiesKilledByType[anIndex];
  }
}

void PlayerInfo::RecordPlantPlanted(SeedType theSeedType) {
  if (IsPlantType(theSeedType)) {
    int const anIndex = theSeedType.GetIndex();
    if (mPlantsPlantedByType[anIndex] < std::numeric_limits<int>::max()) {
      ++mPlantsPlantedByType[anIndex];
    }
  }
}

void PlayerInfo::RecordPlantLost(SeedType theSeedType) {
  if (mPlantsLost < std::numeric_limits<int>::max()) {
    ++mPlantsLost;
  }
  if (IsPlantType(theSeedType)) {
    int const anIndex = theSeedType.GetIndex();
    if (mPlantsLostByType[anIndex] < std::numeric_limits<int>::max()) {
      ++mPlantsLostByType[anIndex];
    }
  }
}

int PlayerInfo::GetZombieKills(ZombieType theZombieType) const {
  int const anIndex = theZombieType.GetIndex();
  if (anIndex < 0 || static_cast<size_t>(anIndex) >= mZombiesKilledByType.size()) {
    return 0;
  }
  return mZombiesKilledByType[anIndex];
}

int PlayerInfo::GetPlantPlanted(SeedType theSeedType) const {
  if (!IsPlantType(theSeedType)) {
    return 0;
  }
  return mPlantsPlantedByType[theSeedType.GetIndex()];
}

int PlayerInfo::GetPlantLost(SeedType theSeedType) const {
  if (!IsPlantType(theSeedType)) {
    return 0;
  }
  return mPlantsLostByType[theSeedType.GetIndex()];
}

int PlayerInfo::GetTotalPlantsPlanted() const {
  int64_t const aTotal = std::accumulate(mPlantsPlantedByType.begin(), mPlantsPlantedByType.end(), int64_t{0});
  return static_cast<int>(std::min<int64_t>(aTotal, std::numeric_limits<int>::max()));
}

void PottedPlant::InitializePottedPlant(SeedType theSeedType) {
  *this = PottedPlant();
  mSeedType = theSeedType;
  mDrawVariation = DrawVariation::VARIATION_NORMAL;
  mLastWateredTime = 0LL;
  mFacing = static_cast<FacingDirection>(RandRangeInt(static_cast<int>(FacingDirection::FACING_RIGHT), static_cast<int>(FacingDirection::FACING_LEFT)));
  mPlantAge = PottedPlantAge::PLANTAGE_SPROUT;
  mTimesFed = 0;
  mWhichZenGarden = GardenType::GARDEN_MAIN;
  mFeedingsPerGrow = RandRangeInt(3, 5);
  mPlantNeed = PottedPlantNeed::PLANTNEED_NONE;
  mLastNeedFulfilledTime = 0LL;
  mLastFertilizedTime = 0LL;
  mLastChocolateTime = 0LL;
}

ProfileSyncer::ProfileSyncer() {
  mJSON = nlohmann::json::object();
}

ProfileSyncer::ProfileSyncer(const std::string &thePath) {
  mJSON = nlohmann::json::object();
  std::ifstream aInFile(thePath);
  if (aInFile) {
    try {
      aInFile >> mJSON;
      mCanRead = true;
    } catch (...) {
      mCanRead = false;
    }
  } else {
    mCanRead = false;
  }
}

namespace {
bool JsonHasKey(const nlohmann::json &j, const std::string &theKey) {
  return j.contains(theKey);
}
} // namespace

void ProfileSyncer::SyncBool(const std::string &theName, bool &theBool) {
  if (mReading) {
    if (JsonHasKey(mJSON, theName) && mJSON[theName].is_boolean()) {
      theBool = mJSON[theName].get<nlohmann::json::boolean_t>();
    } else {
      theBool = false;
      TodTraceAndLog("[LawnProject] - Missing Boolean in Save File: {}", theName);
    }
  } else {
    mJSON[theName] = theBool;
  }
}

void ProfileSyncer::SyncFloat(const std::string &theName, float &theFloat) {
  if (mReading) {
    if (JsonHasKey(mJSON, theName) && mJSON[theName].is_number_float()) {
      theFloat = mJSON[theName].get<nlohmann::json::number_float_t>();
    } else {
      theFloat = 0.0f;
      TodTraceAndLog("[LawnProject] - Missing Float in Save File: {}", theName);
    }
  } else {
    mJSON[theName] = theFloat;
  }
}

template <typename T>
void ProfileSyncer::SyncInteger(const std::string &theName, T &theValue) {
  if (!mReading) {
    mJSON[theName] = theValue;
    return;
  }

  const auto aField = mJSON.find(theName);
  if (aField != mJSON.end()) {
    if (aField->is_number_unsigned()) {
      const auto aNumber = aField->get<nlohmann::json::number_unsigned_t>();
      if (std::in_range<T>(aNumber)) {
        theValue = static_cast<T>(aNumber);
        return;
      }
    } else if (aField->is_number_integer()) {
      const auto aNumber = aField->get<nlohmann::json::number_integer_t>();
      if (std::in_range<T>(aNumber)) {
        theValue = static_cast<T>(aNumber);
        return;
      }
    }
  }
  theValue = 0;
  TodTraceAndLog("[LawnProject] - Missing or out-of-range integer in Save File: {}", theName);
}

void ProfileSyncer::SyncInt(const std::string &theName, int &theInt) {
  SyncInteger(theName, theInt);
}

void ProfileSyncer::SyncUnsignedInt(const std::string &theName, unsigned int &theInt) {
  SyncInteger(theName, theInt);
}

void ProfileSyncer::SyncTime(const std::string &theName, std::time_t &theTime) {
  SyncInteger(theName, theTime);
}

void ProfileSyncer::SyncUnsignedLong(const std::string &theName, unsigned long &theLong) {
  SyncInteger(theName, theLong);
}

void ProfileSyncer::SyncString(const std::string &theName, std::string &theStr) {
  if (mReading) {
    if (JsonHasKey(mJSON, theName) && mJSON[theName].is_string()) {
      theStr = mJSON[theName].get<nlohmann::json::string_t>();
    } else {
      theStr = "";
      TodTraceAndLog("[LawnProject] - Missing String in Save File: {}", theName);
    }
  } else {
    mJSON[theName] = theStr;
  }
}

namespace {
void WritePottedPlant(nlohmann::json &j, const PottedPlant &p) {
  j = {
      {"seed_type", p.mSeedType.GetName()},
      {"garden", static_cast<int>(p.mWhichZenGarden)},

      {"x", p.mX},
      {"y", p.mY},

      {"facing", static_cast<int>(p.mFacing)},

      {"last_watered", p.mLastWateredTime},

      {"draw_variation", static_cast<int>(p.mDrawVariation)},
      {"age", static_cast<int>(p.mPlantAge)},

      {"times_fed", p.mTimesFed},
      {"feedings_per_grow", p.mFeedingsPerGrow},

      {"plant_need", static_cast<int>(p.mPlantNeed)},

      {"last_need_fulfilled_time", p.mLastNeedFulfilledTime},
      {"last_fertilized_time", p.mLastFertilizedTime},
      {"last_chocolate_time", p.mLastChocolateTime},
  };
}

void ReadPottedPlant(const nlohmann::json &j, PottedPlant &p) {
  p.mSeedType = SeedType::FromName(j.value("seed_type", ""));
  p.mWhichZenGarden = static_cast<GardenType>(j.value("garden", 0));

  p.mX = j.value("x", 0);
  p.mY = j.value("y", 0);

  p.mFacing = static_cast<PottedPlant::FacingDirection>(j.value("facing", 0));

  p.mLastWateredTime = j.value("last_watered", 0LL);

  p.mDrawVariation = static_cast<DrawVariation>(j.value("draw_variation", 0));
  p.mPlantAge = static_cast<PottedPlantAge>(j.value("age", 0));

  p.mTimesFed = j.value("times_fed", 0);
  p.mFeedingsPerGrow = j.value("feedings_per_grow", 0);

  p.mPlantNeed = static_cast<PottedPlantNeed>(j.value("plant_need", 0));

  p.mLastNeedFulfilledTime = j.value("last_need_fulfilled_time", 0LL);
  p.mLastFertilizedTime = j.value("last_fertilized_time", 0LL);
  p.mLastChocolateTime = j.value("last_chocolate_time", 0LL);
}

void WriteZombatar(nlohmann::json &j, const Zombatar &z) {
  j = {
      {"skin_color", z.mSkinColor},

      {"clothes", z.mClothes},
      {"clothes_color", z.mClothesColor},

      {"tidbits", z.mTidbits},
      {"tidbits_color", z.mTidbitsColor},

      {"accessories", z.mAccessories},
      {"accessories_color", z.mAccessoriesColor},

      {"facial_hair", z.mFacialHair},
      {"facial_hair_color", z.mFacialHairColor},

      {"hair", z.mHair},
      {"hair_color", z.mHairColor},

      {"eyewear", z.mEyewear},
      {"eyewear_color", z.mEyewearColor},

      {"hat", z.mHat},
      {"hat_color", z.mHatColor},

      {"backdrop", z.mBackdrop},
      {"backdrop_color", z.mBackdropColor},
  };
}

void ReadZombatar(const nlohmann::json &j, Zombatar &z) {
  z.mSkinColor = static_cast<int>(j.value("skin_color", 0));

  z.mClothes = static_cast<int>(j.value("clothes", -1));
  z.mClothesColor = static_cast<int>(j.value("clothes_color", 17));

  z.mTidbits = static_cast<int>(j.value("tidbits", -1));
  z.mTidbitsColor = static_cast<int>(j.value("tidbits_color", 17));

  z.mAccessories = static_cast<int>(j.value("accessories", -1));
  z.mAccessoriesColor = static_cast<int>(j.value("accessories_color", 17));

  z.mFacialHair = static_cast<int>(j.value("facial_hair", -1));
  z.mFacialHairColor = static_cast<int>(j.value("facial_hair_color", 17));

  z.mHair = static_cast<int>(j.value("hair", -1));
  z.mHairColor = static_cast<int>(j.value("hair_color", 17));

  z.mEyewear = static_cast<int>(j.value("eyewear", -1));
  z.mEyewearColor = static_cast<int>(j.value("eyewear_color", 17));

  z.mHat = static_cast<int>(j.value("hat", -1));
  z.mHatColor = static_cast<int>(j.value("hat_color", 17));

  z.mBackdrop = static_cast<int>(j.value("backdrop", 0));
  z.mBackdropColor = static_cast<int>(j.value("backdrop_color", 17));
}
} // namespace

template <typename T, size_t N>
void ProfileSyncer::SyncArray(const std::string &theName, std::array<T, N> &theArray, int &theRealSize,
                              void (*theRead)(const nlohmann::json &, T &), void (*theWrite)(nlohmann::json &, const T &)) {
  static_assert(N <= std::numeric_limits<int>::max());
  if (mReading) {
    if (JsonHasKey(mJSON, theName) && mJSON[theName].is_array()) {
      const auto &aJsonArray = mJSON[theName];

      size_t const aCount = std::min(aJsonArray.size(), N);
      theRealSize = static_cast<int>(aCount);
      for (size_t i = 0; i < aCount; i++) {
        theRead(aJsonArray[i], theArray[i]);
      }
    } else {
      theArray = {};
      theRealSize = 0;
      TodTraceAndLog("[LawnProject] - Missing Array in Save File: {}", theName);
    }
  } else {
    nlohmann::json aArray = nlohmann::json::array();

    for (size_t i = 0; i < static_cast<size_t>(theRealSize) && i < N; i++) {
      theWrite(aArray.emplace_back(), theArray[i]);
    }

    mJSON[theName] = std::move(aArray);
  }
}

template <typename T, size_t N>
void ProfileSyncer::SyncFixedArray(const std::string &theName, std::array<T, N> &theArray) {
  if (mReading) {
    if (JsonHasKey(mJSON, theName) && mJSON[theName].is_array()) {
      const auto &aJsonArray = mJSON[theName];

      size_t const aCount = std::min(aJsonArray.size(), N);
      for (size_t i = 0; i < aCount; i++) {
        theArray[i] = aJsonArray[i].get<T>();
      }
    } else {
      theArray = {};
      TodTraceAndLog("[LawnProject] - Missing Array in Save File: {}", theName);
    }
  } else {
    mJSON[theName] = nlohmann::json(theArray);
  }
}
