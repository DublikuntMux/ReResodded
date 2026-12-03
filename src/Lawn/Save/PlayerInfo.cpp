#include "Save/PlayerInfo.hpp"

#include <algorithm>
#include <array>
#include <charconv>
#include <cstddef>
#include <cstdint>
#include <ctime>
#include <filesystem>
#include <format>
#include <fstream>
#include <limits>
#include <numeric>
#include <span>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>

#include <nlohmann/json.hpp>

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

namespace {
constexpr int DEFAULT_LEVEL = 1;

struct ProfileFlag {
  std::string_view mName;
  bool PlayerInfo::*mMember;
};

constexpr auto PROFILE_FLAGS = std::to_array<ProfileFlag>({
    {"used_cheat_keys", &PlayerInfo::mHasUsedCheatKeys},
    {"woken_stinky", &PlayerInfo::mHasWokenStinky},
    {"unlocked_minigames", &PlayerInfo::mHasUnlockedMinigames},
    {"unlocked_puzzle", &PlayerInfo::mHasUnlockedPuzzleMode},
    {"unlocked_survival", &PlayerInfo::mHasUnlockedSurvivalMode},
    {"new_minigame", &PlayerInfo::mHasNewMiniGame},
    {"new_scarypotter", &PlayerInfo::mHasNewScaryPotter},
    {"new_izombie", &PlayerInfo::mHasNewIZombie},
    {"new_survival", &PlayerInfo::mHasNewSurvival},
    {"needs_message_on_gameselector", &PlayerInfo::mNeedsMessageOnGameSelector},
    {"needs_magic_taco_reward", &PlayerInfo::mNeedsMagicTacoReward},
    {"seen_stinky", &PlayerInfo::mHasSeenStinky},
    {"seen_upsell", &PlayerInfo::mHasSeenUpsell},
    {"accepted_zombatar_tos", &PlayerInfo::mAcceptedZombatarTOS},
});

struct ZombatarPart {
  std::string_view mItemKey;
  std::string_view mColorKey;
  int Zombatar::*mItem;
  int Zombatar::*mColor;
};

constexpr auto ZOMBATAR_PARTS = std::to_array<ZombatarPart>({
    {"clothes", "clothes_color", &Zombatar::mClothes, &Zombatar::mClothesColor},
    {"tidbits", "tidbits_color", &Zombatar::mTidbits, &Zombatar::mTidbitsColor},
    {"accessories", "accessories_color", &Zombatar::mAccessories, &Zombatar::mAccessoriesColor},
    {"facial_hair", "facial_hair_color", &Zombatar::mFacialHair, &Zombatar::mFacialHairColor},
    {"hair", "hair_color", &Zombatar::mHair, &Zombatar::mHairColor},
    {"eyewear", "eyewear_color", &Zombatar::mEyewear, &Zombatar::mEyewearColor},
    {"hat", "hat_color", &Zombatar::mHat, &Zombatar::mHatColor},
});

int SumCounts(std::span<const int> theCounts) {
  int64_t const aTotal = std::accumulate(theCounts.begin(), theCounts.end(), int64_t{0});
  return static_cast<int>(std::clamp<int64_t>(aTotal, 0, std::numeric_limits<int>::max()));
}

void IncrementSaturating(int &theCount) {
  if (theCount < std::numeric_limits<int>::max()) {
    ++theCount;
  }
}

template <typename T>
bool TryReadInteger(const nlohmann::json &theNode, T &theValue) {
  if (theNode.is_number_unsigned()) {
    const auto aNumber = theNode.get<nlohmann::json::number_unsigned_t>();
    if (std::in_range<T>(aNumber)) {
      theValue = static_cast<T>(aNumber);
      return true;
    }
  } else if (theNode.is_number_integer()) {
    const auto aNumber = theNode.get<nlohmann::json::number_integer_t>();
    if (std::in_range<T>(aNumber)) {
      theValue = static_cast<T>(aNumber);
      return true;
    }
  }
  return false;
}

template <typename T>
void ReadOptionalInt(const nlohmann::json &theObject, std::string_view theKey, T &theValue) {
  auto const anItr = theObject.find(theKey);
  if (anItr != theObject.end()) {
    TryReadInteger(*anItr, theValue);
  }
}

template <typename EnumType>
void ReadOptionalEnum(const nlohmann::json &theObject, std::string_view theKey, EnumType &theValue) {
  int aRaw = static_cast<int>(theValue);
  ReadOptionalInt(theObject, theKey, aRaw);
  theValue = static_cast<EnumType>(aRaw);
}

template <typename T>
void WriteIfNotDefault(nlohmann::json &theObject, std::string_view theKey, T theValue, T theDefault = T{}) {
  if (theValue != theDefault) {
    theObject[theKey] = theValue;
  }
}

bool TryParseIndexKey(std::string_view theKey, std::size_t theLimit, std::size_t &theIndex) {
  if (theKey.empty()) {
    return false;
  }
  std::size_t aParsed = 0;
  auto const [aPtr, anError] = std::from_chars(theKey.data(), theKey.data() + theKey.size(), aParsed);
  if (anError != std::errc{} || aPtr != theKey.data() + theKey.size() || aParsed >= theLimit) {
    return false;
  }
  theIndex = aParsed;
  return true;
}

template <std::size_t N>
void WriteSparseIntMap(nlohmann::json &theParent, std::string_view theKey, const std::array<int, N> &theArray,
                       std::size_t theSkipIndex = N) {
  nlohmann::json aMap = nlohmann::json::object();
  for (std::size_t i = 0; i < N; ++i) {
    if (i != theSkipIndex && theArray[i] != 0) {
      aMap[std::to_string(i)] = theArray[i];
    }
  }
  if (!aMap.empty()) {
    theParent[theKey] = std::move(aMap);
  }
}

template <std::size_t N>
void ReadSparseIntMap(const nlohmann::json &theParent, std::string_view theKey, std::array<int, N> &theArray,
                      std::size_t theSkipIndex = N) {
  auto const anItr = theParent.find(theKey);
  if (anItr == theParent.end() || !anItr->is_object()) {
    return;
  }
  for (auto const &[aKey, aNode] : anItr->items()) {
    std::size_t anIndex = 0;
    int aValue = 0;
    if (TryParseIndexKey(aKey, N, anIndex) && anIndex != theSkipIndex && TryReadInteger(aNode, aValue)) {
      theArray[anIndex] = aValue;
    }
  }
}

template <typename ObjectTypeT, std::size_t N>
void WriteTypeCounts(nlohmann::json &theParent, std::string_view theKey, const std::array<int, N> &theCounts) {
  nlohmann::json aMap = nlohmann::json::object();
  for (std::size_t i = 0; i < N; ++i) {
    if (theCounts[i] > 0) {
      std::string_view const aName = ObjectTypeT::FromIndex(static_cast<int>(i)).GetName();
      if (!aName.empty()) {
        aMap[aName] = theCounts[i];
      }
    }
  }
  if (!aMap.empty()) {
    theParent[theKey] = std::move(aMap);
  }
}

template <typename ObjectTypeT, std::size_t N>
void ReadTypeCounts(const nlohmann::json &theParent, std::string_view theKey, std::array<int, N> &theCounts) {
  auto const anItr = theParent.find(theKey);
  if (anItr == theParent.end() || !anItr->is_object()) {
    return;
  }
  for (auto const &[aName, aNode] : anItr->items()) {
    ObjectTypeT const aType = ObjectTypeT::FromName(aName);
    int const anIndex = aType.GetIndex();
    int aCount = 0;
    if (anIndex >= 0 && static_cast<std::size_t>(anIndex) < N && TryReadInteger(aNode, aCount)) {
      theCounts[static_cast<std::size_t>(anIndex)] = std::max(0, aCount);
    }
  }
}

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

void WritePottedPlant(nlohmann::json &j, const PottedPlant &p) {
  j = nlohmann::json::object();
  j["seed"] = p.mSeedType.GetName();
  WriteIfNotDefault(j, "garden", static_cast<int>(p.mWhichZenGarden), 0);
  WriteIfNotDefault(j, "x", p.mX, 0);
  WriteIfNotDefault(j, "y", p.mY, 0);
  WriteIfNotDefault(j, "facing", static_cast<int>(p.mFacing), 0);
  WriteIfNotDefault(j, "last_watered", p.mLastWateredTime, int64_t{0});
  WriteIfNotDefault(j, "variation", static_cast<int>(p.mDrawVariation), 0);
  WriteIfNotDefault(j, "age", static_cast<int>(p.mPlantAge), 0);
  WriteIfNotDefault(j, "times_fed", p.mTimesFed, 0);
  WriteIfNotDefault(j, "feedings_per_grow", p.mFeedingsPerGrow, 0);
  WriteIfNotDefault(j, "need", static_cast<int>(p.mPlantNeed), 0);
  WriteIfNotDefault(j, "last_need_fulfilled", p.mLastNeedFulfilledTime, int64_t{0});
  WriteIfNotDefault(j, "last_fertilized", p.mLastFertilizedTime, int64_t{0});
  WriteIfNotDefault(j, "last_chocolate", p.mLastChocolateTime, int64_t{0});
}

void ReadPottedPlant(const nlohmann::json &j, PottedPlant &p) {
  p = PottedPlant{};
  if (!j.is_object()) {
    return;
  }

  if (auto const aSeed = j.find("seed"); aSeed != j.end() && aSeed->is_string()) {
    p.mSeedType = SeedType::FromName(aSeed->get<std::string>());
  }

  ReadOptionalEnum(j, "garden", p.mWhichZenGarden);
  ReadOptionalInt(j, "x", p.mX);
  ReadOptionalInt(j, "y", p.mY);
  ReadOptionalEnum(j, "facing", p.mFacing);
  ReadOptionalInt(j, "last_watered", p.mLastWateredTime);
  ReadOptionalEnum(j, "variation", p.mDrawVariation);
  ReadOptionalEnum(j, "age", p.mPlantAge);
  ReadOptionalInt(j, "times_fed", p.mTimesFed);
  ReadOptionalInt(j, "feedings_per_grow", p.mFeedingsPerGrow);
  ReadOptionalEnum(j, "need", p.mPlantNeed);
  ReadOptionalInt(j, "last_need_fulfilled", p.mLastNeedFulfilledTime);
  ReadOptionalInt(j, "last_fertilized", p.mLastFertilizedTime);
  ReadOptionalInt(j, "last_chocolate", p.mLastChocolateTime);
}

void WriteZombatar(nlohmann::json &j, const Zombatar &z) {
  j = nlohmann::json::object();
  WriteIfNotDefault(j, "skin_color", z.mSkinColor, 0);
  for (auto const &aPart : ZOMBATAR_PARTS) {
    int const anItem = z.*aPart.mItem;
    if (anItem != -1) {
      j[aPart.mItemKey] = anItem;
      WriteIfNotDefault(j, aPart.mColorKey, z.*aPart.mColor, Zombatar::DEFAULT_COLOR);
    }
  }
  WriteIfNotDefault(j, "backdrop", z.mBackdrop, 0);
  WriteIfNotDefault(j, "backdrop_color", z.mBackdropColor, Zombatar::DEFAULT_COLOR);
}

void ReadZombatar(const nlohmann::json &j, Zombatar &z) {
  z = Zombatar{};
  if (!j.is_object()) {
    return;
  }

  ReadOptionalInt(j, "skin_color", z.mSkinColor);
  for (auto const &aPart : ZOMBATAR_PARTS) {
    ReadOptionalInt(j, aPart.mItemKey, z.*aPart.mItem);
    ReadOptionalInt(j, aPart.mColorKey, z.*aPart.mColor);
  }
  ReadOptionalInt(j, "backdrop", z.mBackdrop);
  ReadOptionalInt(j, "backdrop_color", z.mBackdropColor);
}

void WriteProfile(nlohmann::json &j, const PlayerInfo &thePlayer) {
  j = nlohmann::json::object();

  WriteIfNotDefault(j, "level", thePlayer.mLevel, DEFAULT_LEVEL);
  WriteIfNotDefault(j, "coins", thePlayer.mCoins, 0);
  WriteIfNotDefault(j, "finished_adventure", thePlayer.mFinishedAdventure, 0);
  WriteIfNotDefault(j, "playtime_active", thePlayer.mPlayTimeActivePlayer, 0);
  WriteIfNotDefault(j, "playtime_inactive", thePlayer.mPlayTimeInactivePlayer, 0);
  WriteIfNotDefault(j, "didnt_purchase_packet_upgrade", thePlayer.mDidntPurchasePacketUpgrade, 0);

  nlohmann::json aFlags = nlohmann::json::array();
  for (auto const &aFlag : PROFILE_FLAGS) {
    if (thePlayer.*aFlag.mMember) {
      aFlags.push_back(aFlag.mName);
    }
  }
  if (!aFlags.empty()) {
    j["flags"] = std::move(aFlags);
  }

  nlohmann::json aStinky = nlohmann::json::object();
  WriteIfNotDefault(aStinky, "wake_time", thePlayer.mLastStinkyWakeTime, std::time_t{0});
  WriteIfNotDefault(aStinky, "chocolate_time", thePlayer.mLastStinkyChocolateTime, std::time_t{0});
  WriteIfNotDefault(aStinky, "x", thePlayer.mStinkyPosX, 0);
  WriteIfNotDefault(aStinky, "y", thePlayer.mStinkyPosY, 0);
  if (!aStinky.empty()) {
    j["stinky"] = std::move(aStinky);
  }

  WriteSparseIntMap(j, "challenge_records", thePlayer.mChallengeRecords);
  WriteSparseIntMap(j, "purchases", thePlayer.mPurchases, static_cast<std::size_t>(StoreItem::STORE_ITEM_STINKY_THE_SNAIL));

  nlohmann::json anEarned = nlohmann::json::array();
  nlohmann::json anUnshown = nlohmann::json::array();
  for (std::size_t i = 0; i < thePlayer.mEarnedAchievements.size(); ++i) {
    if (thePlayer.mEarnedAchievements[i]) {
      anEarned.push_back(static_cast<int>(i));
      if (!thePlayer.mShownAchievements[i]) {
        anUnshown.push_back(static_cast<int>(i));
      }
    }
  }
  if (!anEarned.empty()) {
    j["achievements"] = std::move(anEarned);
  }
  if (!anUnshown.empty()) {
    j["unshown_achievements"] = std::move(anUnshown);
  }

  WriteTypeCounts<ZombieType>(j, "zombies_killed", thePlayer.mZombiesKilledByType);
  WriteTypeCounts<SeedType>(j, "plants_planted", thePlayer.mPlantsPlantedByType);
  WriteTypeCounts<SeedType>(j, "plants_lost", thePlayer.mPlantsLostByType);

  int const aNumPottedPlants = ClampInt(thePlayer.mNumPottedPlants, 0, MAX_POTTED_PLANTS);
  if (aNumPottedPlants > 0) {
    nlohmann::json aPlants = nlohmann::json::array();
    for (int i = 0; i < aNumPottedPlants; ++i) {
      WritePottedPlant(aPlants.emplace_back(), thePlayer.mPottedPlant[static_cast<std::size_t>(i)]);
    }
    j["potted_plants"] = std::move(aPlants);
  }

  int const aNumZombatars = ClampInt(thePlayer.mNumZombatars, 0, MAX_NUM_ZOMBATARS);
  if (aNumZombatars > 0) {
    int const aZombatarIndex = ClampInt(thePlayer.mZombatarIndex, -1, aNumZombatars - 1);
    if (aZombatarIndex >= 0) {
      j["zombatar_index"] = aZombatarIndex;
    }
    nlohmann::json aZombatars = nlohmann::json::array();
    for (int i = 0; i < aNumZombatars; ++i) {
      WriteZombatar(aZombatars.emplace_back(), thePlayer.mZombatars[static_cast<std::size_t>(i)]);
    }
    j["zombatars"] = std::move(aZombatars);
  }
}

void ReadProfile(const nlohmann::json &j, PlayerInfo &thePlayer) {
  ReadOptionalInt(j, "level", thePlayer.mLevel);
  ReadOptionalInt(j, "coins", thePlayer.mCoins);
  ReadOptionalInt(j, "finished_adventure", thePlayer.mFinishedAdventure);
  ReadOptionalInt(j, "playtime_active", thePlayer.mPlayTimeActivePlayer);
  ReadOptionalInt(j, "playtime_inactive", thePlayer.mPlayTimeInactivePlayer);
  ReadOptionalInt(j, "didnt_purchase_packet_upgrade", thePlayer.mDidntPurchasePacketUpgrade);

  if (auto const aFlags = j.find("flags"); aFlags != j.end() && aFlags->is_array()) {
    for (auto const &aFlagNode : *aFlags) {
      if (!aFlagNode.is_string()) {
        continue;
      }
      std::string const aName = aFlagNode.get<std::string>();
      const auto *const aFound = std::ranges::find(PROFILE_FLAGS, aName, &ProfileFlag::mName);
      if (aFound != PROFILE_FLAGS.end()) {
        thePlayer.*aFound->mMember = true;
      }
    }
  }

  if (auto const aStinky = j.find("stinky"); aStinky != j.end() && aStinky->is_object()) {
    ReadOptionalInt(*aStinky, "wake_time", thePlayer.mLastStinkyWakeTime);
    ReadOptionalInt(*aStinky, "chocolate_time", thePlayer.mLastStinkyChocolateTime);
    ReadOptionalInt(*aStinky, "x", thePlayer.mStinkyPosX);
    ReadOptionalInt(*aStinky, "y", thePlayer.mStinkyPosY);
  }

  ReadSparseIntMap(j, "challenge_records", thePlayer.mChallengeRecords);
  ReadSparseIntMap(j, "purchases", thePlayer.mPurchases, static_cast<std::size_t>(StoreItem::STORE_ITEM_STINKY_THE_SNAIL));

  if (auto const anEarned = j.find("achievements"); anEarned != j.end() && anEarned->is_array()) {
    for (auto const &anIdNode : *anEarned) {
      int anId = -1;
      if (TryReadInteger(anIdNode, anId) && anId >= 0 &&
          static_cast<std::size_t>(anId) < thePlayer.mEarnedAchievements.size()) {
        thePlayer.mEarnedAchievements[static_cast<std::size_t>(anId)] = true;
        thePlayer.mShownAchievements[static_cast<std::size_t>(anId)] = true;
      }
    }
  }
  if (auto const anUnshown = j.find("unshown_achievements"); anUnshown != j.end() && anUnshown->is_array()) {
    for (auto const &anIdNode : *anUnshown) {
      int anId = -1;
      if (TryReadInteger(anIdNode, anId) && anId >= 0 &&
          static_cast<std::size_t>(anId) < thePlayer.mShownAchievements.size() &&
          thePlayer.mEarnedAchievements[static_cast<std::size_t>(anId)]) {
        thePlayer.mShownAchievements[static_cast<std::size_t>(anId)] = false;
      }
    }
  }

  ReadTypeCounts<ZombieType>(j, "zombies_killed", thePlayer.mZombiesKilledByType);
  ReadTypeCounts<SeedType>(j, "plants_planted", thePlayer.mPlantsPlantedByType);
  ReadTypeCounts<SeedType>(j, "plants_lost", thePlayer.mPlantsLostByType);

  if (auto const aPlants = j.find("potted_plants"); aPlants != j.end() && aPlants->is_array()) {
    std::size_t const aCount = std::min(aPlants->size(), thePlayer.mPottedPlant.size());
    thePlayer.mNumPottedPlants = static_cast<int>(aCount);
    for (std::size_t i = 0; i < aCount; ++i) {
      ReadPottedPlant((*aPlants)[i], thePlayer.mPottedPlant[i]);
    }
  }

  ReadOptionalInt(j, "zombatar_index", thePlayer.mZombatarIndex);
  if (auto const aZombatars = j.find("zombatars"); aZombatars != j.end() && aZombatars->is_array()) {
    std::size_t const aCount = std::min(aZombatars->size(), thePlayer.mZombatars.size());
    thePlayer.mNumZombatars = static_cast<int>(aCount);
    for (std::size_t i = 0; i < aCount; ++i) {
      ReadZombatar((*aZombatars)[i], thePlayer.mZombatars[i]);
    }
  }
}

void SanitizePlayerInfo(PlayerInfo &thePlayer) {
  thePlayer.mLevel = std::max(DEFAULT_LEVEL, thePlayer.mLevel);
  thePlayer.mCoins = ClampInt(thePlayer.mCoins, 0, 99999);
  thePlayer.mFinishedAdventure = std::max(0, thePlayer.mFinishedAdventure);
  thePlayer.mPlayTimeActivePlayer = std::max(0, thePlayer.mPlayTimeActivePlayer);
  thePlayer.mPlayTimeInactivePlayer = std::max(0, thePlayer.mPlayTimeInactivePlayer);
  thePlayer.mDidntPurchasePacketUpgrade = std::max(0, thePlayer.mDidntPurchasePacketUpgrade);
  thePlayer.mPurchases[StoreItem::STORE_ITEM_STINKY_THE_SNAIL] = 0;

  for (int &aRecord : thePlayer.mChallengeRecords) {
    aRecord = std::max(0, aRecord);
  }
  for (int &aCount : thePlayer.mZombiesKilledByType) {
    aCount = std::max(0, aCount);
  }
  for (int &aCount : thePlayer.mPlantsPlantedByType) {
    aCount = std::max(0, aCount);
  }
  for (int &aCount : thePlayer.mPlantsLostByType) {
    aCount = std::max(0, aCount);
  }

  thePlayer.mNumPottedPlants = ClampInt(thePlayer.mNumPottedPlants, 0, MAX_POTTED_PLANTS);
  thePlayer.mNumZombatars = ClampInt(thePlayer.mNumZombatars, 0, MAX_NUM_ZOMBATARS);
  thePlayer.mZombatarIndex = ClampInt(thePlayer.mZombatarIndex, -1, thePlayer.mNumZombatars - 1);
  for (int i = 0; i < thePlayer.mNumPottedPlants; ++i) {
    SanitizePottedPlant(thePlayer.mPottedPlant[static_cast<std::size_t>(i)]);
  }
}
} // namespace

PlayerInfo::PlayerInfo() {
  Reset();
}

void PlayerInfo::SyncSummary(ProfileSyncer &theSync) {
  theSync.SyncString("name", mName);
  theSync.SyncUnsignedLong("use_seq", mUseSeq);
  theSync.SyncUnsignedLong("id", mId);
}

void PlayerInfo::SyncDetails(ProfileSyncer &theSync) {
  if (!theSync.mReading) {
    TOD_ASSERT(mNumPottedPlants <= MAX_POTTED_PLANTS);
    TOD_ASSERT(mNumZombatars <= MAX_NUM_ZOMBATARS);
    WriteProfile(theSync.mJSON, *this);
    return;
  }

  Reset();
  if (!theSync.mJSON.is_object()) {
    return;
  }

  ReadProfile(theSync.mJSON, *this);
  TOD_ASSERT(mNumPottedPlants <= MAX_POTTED_PLANTS);
  TOD_ASSERT(mNumZombatars <= MAX_NUM_ZOMBATARS);
  SanitizePlayerInfo(*this);
}

void PlayerInfo::LoadDetails() {
  try {
    std::string const aFileName = GetAppDataFolder() + std::format("profiles/user{}.json", mId);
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
    aOutFile << aSync.mJSON.dump(2);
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
  mLevel = DEFAULT_LEVEL;
  mCoins = 0;
  mFinishedAdventure = 0;
  mChallengeRecords = {};
  mPurchases = {};
  mPlayTimeActivePlayer = 0;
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
  int const anIndex = theZombieType.GetIndex();
  if (anIndex >= 0 && static_cast<std::size_t>(anIndex) < mZombiesKilledByType.size()) {
    IncrementSaturating(mZombiesKilledByType[static_cast<std::size_t>(anIndex)]);
  }
}

void PlayerInfo::RecordPlantPlanted(SeedType theSeedType) {
  if (IsPlantType(theSeedType)) {
    IncrementSaturating(mPlantsPlantedByType[static_cast<std::size_t>(theSeedType.GetIndex())]);
  }
}

void PlayerInfo::RecordPlantLost(SeedType theSeedType) {
  if (IsPlantType(theSeedType)) {
    IncrementSaturating(mPlantsLostByType[static_cast<std::size_t>(theSeedType.GetIndex())]);
  }
}

int PlayerInfo::GetZombieKills(ZombieType theZombieType) const {
  int const anIndex = theZombieType.GetIndex();
  if (anIndex < 0 || static_cast<std::size_t>(anIndex) >= mZombiesKilledByType.size()) {
    return 0;
  }
  return mZombiesKilledByType[static_cast<std::size_t>(anIndex)];
}

int PlayerInfo::GetPlantPlanted(SeedType theSeedType) const {
  if (!IsPlantType(theSeedType)) {
    return 0;
  }
  return mPlantsPlantedByType[static_cast<std::size_t>(theSeedType.GetIndex())];
}

int PlayerInfo::GetPlantLost(SeedType theSeedType) const {
  if (!IsPlantType(theSeedType)) {
    return 0;
  }
  return mPlantsLostByType[static_cast<std::size_t>(theSeedType.GetIndex())];
}

int PlayerInfo::GetTotalZombiesKilled() const {
  return SumCounts(mZombiesKilledByType);
}

int PlayerInfo::GetTotalPlantsPlanted() const {
  return SumCounts(mPlantsPlantedByType);
}

int PlayerInfo::GetTotalPlantsLost() const {
  return SumCounts(mPlantsLostByType);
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
      mCanRead = mJSON.is_object();
    } catch (...) {
      mCanRead = false;
    }
  } else {
    mCanRead = false;
  }
}

template <typename T>
void ProfileSyncer::SyncInteger(const std::string &theName, T &theValue) {
  if (!mReading) {
    mJSON[theName] = theValue;
    return;
  }

  const auto aField = mJSON.find(theName);
  if (aField != mJSON.end() && TryReadInteger(*aField, theValue)) {
    return;
  }
  theValue = 0;
  TodTraceAndLog("[LawnProject] - Missing or out-of-range integer in Save File: {}", theName);
}

void ProfileSyncer::SyncUnsignedLong(const std::string &theName, unsigned long &theLong) {
  SyncInteger(theName, theLong);
}

void ProfileSyncer::SyncString(const std::string &theName, std::string &theStr) {
  if (mReading) {
    auto const aField = mJSON.find(theName);
    if (aField != mJSON.end() && aField->is_string()) {
      theStr = aField->get<nlohmann::json::string_t>();
    } else {
      theStr = "";
      TodTraceAndLog("[LawnProject] - Missing String in Save File: {}", theName);
    }
  } else {
    mJSON[theName] = theStr;
  }
}
