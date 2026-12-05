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
#include <ios>
#include <iterator>
#include <limits>
#include <numeric>
#include <span>
#include <string>
#include <string_view>
#include <system_error>
#include <type_traits>
#include <utility>
#include <vector>

#include <rapidjson/allocators.h>
#include <rapidjson/document.h>
#include <rapidjson/encodings.h>
#include <rapidjson/prettywriter.h>
#include <rapidjson/rapidjson.h>
#include <rapidjson/reader.h>
#include <rapidjson/stringbuffer.h>
#include <rapidjson/writer.h>

#include "Common/ConstEnums.hpp"
#include "Common/GameConstants.hpp"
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
bool TryReadInteger(const rapidjson::Value &theNode, T &theValue) {
  if (theNode.IsUint64() && std::in_range<T>(theNode.GetUint64())) {
    theValue = static_cast<T>(theNode.GetUint64());
    return true;
  }
  if (theNode.IsInt64() && std::in_range<T>(theNode.GetInt64())) {
    theValue = static_cast<T>(theNode.GetInt64());
    return true;
  }
  return false;
}

using JsonAllocator = rapidjson::Document::AllocatorType;

const rapidjson::Value *FindMember(const rapidjson::Value &theObject, std::string_view theKey) {
  const rapidjson::Value aKey(rapidjson::StringRef(theKey.data(), static_cast<rapidjson::SizeType>(theKey.size())));
  const auto anItr = theObject.FindMember(aKey);
  return anItr != theObject.MemberEnd() ? &anItr->value : nullptr;
}

std::string_view ReadString(const rapidjson::Value &theValue) {
  return {theValue.GetString(), theValue.GetStringLength()};
}

rapidjson::Value CopyString(std::string_view theString, JsonAllocator &theAllocator) {
  return rapidjson::Value(theString.data(), static_cast<rapidjson::SizeType>(theString.size()), theAllocator);
}

void WriteMember(rapidjson::Value &theObject, JsonAllocator &theAllocator, std::string_view theKey,
                 rapidjson::Value theValue) {
  theObject.AddMember(CopyString(theKey, theAllocator), theValue, theAllocator);
}

template <typename T>
rapidjson::Value JsonInteger(T theValue) {
  if constexpr (std::is_signed_v<T>) {
    return rapidjson::Value(static_cast<int64_t>(theValue));
  } else {
    return rapidjson::Value(static_cast<uint64_t>(theValue));
  }
}

template <typename T>
void ReadOptionalInt(const rapidjson::Value &theObject, std::string_view theKey, T &theValue) {
  if (const auto *aValue = FindMember(theObject, theKey)) {
    TryReadInteger(*aValue, theValue);
  }
}

template <typename EnumType>
void ReadOptionalEnum(const rapidjson::Value &theObject, std::string_view theKey, EnumType &theValue) {
  int aRaw = static_cast<int>(theValue);
  ReadOptionalInt(theObject, theKey, aRaw);
  theValue = static_cast<EnumType>(aRaw);
}

template <typename T>
void WriteIfNotDefault(rapidjson::Value &theObject, JsonAllocator &theAllocator, std::string_view theKey, T theValue,
                       T theDefault = T{}) {
  if (theValue != theDefault) {
    WriteMember(theObject, theAllocator, theKey, JsonInteger(theValue));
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
void WriteSparseIntMap(rapidjson::Value &theParent, JsonAllocator &theAllocator, std::string_view theKey,
                       const std::array<int, N> &theArray, std::size_t theSkipIndex = N) {
  rapidjson::Value aMap(rapidjson::kObjectType);
  for (std::size_t i = 0; i < N; ++i) {
    if (i != theSkipIndex && theArray[i] != 0) {
      WriteMember(aMap, theAllocator, std::to_string(i), rapidjson::Value(theArray[i]));
    }
  }
  if (!aMap.ObjectEmpty()) {
    WriteMember(theParent, theAllocator, theKey, std::move(aMap));
  }
}

template <std::size_t N>
void ReadSparseIntMap(const rapidjson::Value &theParent, std::string_view theKey, std::array<int, N> &theArray,
                      std::size_t theSkipIndex = N) {
  const auto *aMap = FindMember(theParent, theKey);
  if (!aMap || !aMap->IsObject()) {
    return;
  }
  for (auto anItr = aMap->MemberBegin(); anItr != aMap->MemberEnd(); ++anItr) {
    std::size_t anIndex = 0;
    int aValue = 0;
    if (TryParseIndexKey(ReadString(anItr->name), N, anIndex) && anIndex != theSkipIndex &&
        TryReadInteger(anItr->value, aValue)) {
      theArray[anIndex] = aValue;
    }
  }
}

template <typename ObjectTypeT, std::size_t N>
void WriteTypeCounts(rapidjson::Value &theParent, JsonAllocator &theAllocator, std::string_view theKey,
                     const std::array<int, N> &theCounts) {
  rapidjson::Value aMap(rapidjson::kObjectType);
  for (std::size_t i = 0; i < N; ++i) {
    if (theCounts[i] > 0) {
      std::string_view const aName = ObjectTypeT::FromIndex(static_cast<int>(i)).GetName();
      if (!aName.empty()) {
        WriteMember(aMap, theAllocator, aName, rapidjson::Value(theCounts[i]));
      }
    }
  }
  if (!aMap.ObjectEmpty()) {
    WriteMember(theParent, theAllocator, theKey, std::move(aMap));
  }
}

template <typename ObjectTypeT, std::size_t N>
void ReadTypeCounts(const rapidjson::Value &theParent, std::string_view theKey, std::array<int, N> &theCounts) {
  const auto *aMap = FindMember(theParent, theKey);
  if (!aMap || !aMap->IsObject()) {
    return;
  }
  for (auto anItr = aMap->MemberBegin(); anItr != aMap->MemberEnd(); ++anItr) {
    ObjectTypeT const aType = ObjectTypeT::FromName(ReadString(anItr->name));
    int const anIndex = aType.GetIndex();
    int aCount = 0;
    if (anIndex >= 0 && static_cast<std::size_t>(anIndex) < N && TryReadInteger(anItr->value, aCount)) {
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

rapidjson::Value WritePottedPlant(const PottedPlant &p, JsonAllocator &theAllocator) {
  rapidjson::Value j(rapidjson::kObjectType);
  WriteMember(j, theAllocator, "seed", CopyString(p.mSeedType.GetName(), theAllocator));
  WriteIfNotDefault(j, theAllocator, "garden", static_cast<int>(p.mWhichZenGarden), 0);
  WriteIfNotDefault(j, theAllocator, "x", p.mX, 0);
  WriteIfNotDefault(j, theAllocator, "y", p.mY, 0);
  WriteIfNotDefault(j, theAllocator, "facing", static_cast<int>(p.mFacing), 0);
  WriteIfNotDefault(j, theAllocator, "last_watered", p.mLastWateredTime, int64_t{0});
  WriteIfNotDefault(j, theAllocator, "variation", static_cast<int>(p.mDrawVariation), 0);
  WriteIfNotDefault(j, theAllocator, "age", static_cast<int>(p.mPlantAge), 0);
  WriteIfNotDefault(j, theAllocator, "times_fed", p.mTimesFed, 0);
  WriteIfNotDefault(j, theAllocator, "feedings_per_grow", p.mFeedingsPerGrow, 0);
  WriteIfNotDefault(j, theAllocator, "need", static_cast<int>(p.mPlantNeed), 0);
  WriteIfNotDefault(j, theAllocator, "last_need_fulfilled", p.mLastNeedFulfilledTime, int64_t{0});
  WriteIfNotDefault(j, theAllocator, "last_fertilized", p.mLastFertilizedTime, int64_t{0});
  WriteIfNotDefault(j, theAllocator, "last_chocolate", p.mLastChocolateTime, int64_t{0});
  return j;
}

void ReadPottedPlant(const rapidjson::Value &j, PottedPlant &p) {
  p = PottedPlant{};
  if (!j.IsObject()) {
    return;
  }

  if (const auto *aSeed = FindMember(j, "seed"); aSeed && aSeed->IsString()) {
    p.mSeedType = SeedType::FromName(ReadString(*aSeed));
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

rapidjson::Value WriteZombatar(const Zombatar &z, JsonAllocator &theAllocator) {
  rapidjson::Value j(rapidjson::kObjectType);
  WriteIfNotDefault(j, theAllocator, "skin_color", z.mSkinColor, 0);
  for (auto const &aPart : ZOMBATAR_PARTS) {
    int const anItem = z.*aPart.mItem;
    if (anItem != -1) {
      WriteMember(j, theAllocator, aPart.mItemKey, rapidjson::Value(anItem));
      WriteIfNotDefault(j, theAllocator, aPart.mColorKey, z.*aPart.mColor, Zombatar::DEFAULT_COLOR);
    }
  }
  WriteIfNotDefault(j, theAllocator, "backdrop", z.mBackdrop, 0);
  WriteIfNotDefault(j, theAllocator, "backdrop_color", z.mBackdropColor, Zombatar::DEFAULT_COLOR);
  return j;
}

void ReadZombatar(const rapidjson::Value &j, Zombatar &z) {
  z = Zombatar{};
  if (!j.IsObject()) {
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

void WriteProfile(rapidjson::Document &j, const PlayerInfo &thePlayer) {
  j.SetObject();
  auto &anAllocator = j.GetAllocator();

  WriteIfNotDefault(j, anAllocator, "level", thePlayer.mLevel, DEFAULT_LEVEL);
  WriteIfNotDefault(j, anAllocator, "coins", thePlayer.mCoins, 0);
  WriteIfNotDefault(j, anAllocator, "finished_adventure", thePlayer.mFinishedAdventure, 0);
  WriteIfNotDefault(j, anAllocator, "playtime_active", thePlayer.mPlayTimeActivePlayer, 0);
  WriteIfNotDefault(j, anAllocator, "playtime_inactive", thePlayer.mPlayTimeInactivePlayer, 0);
  WriteIfNotDefault(j, anAllocator, "didnt_purchase_packet_upgrade", thePlayer.mDidntPurchasePacketUpgrade, 0);

  rapidjson::Value aFlags(rapidjson::kArrayType);
  for (auto const &aFlag : PROFILE_FLAGS) {
    if (thePlayer.*aFlag.mMember) {
      aFlags.PushBack(CopyString(aFlag.mName, anAllocator), anAllocator);
    }
  }
  if (!aFlags.Empty()) {
    WriteMember(j, anAllocator, "flags", std::move(aFlags));
  }

  rapidjson::Value aStinky(rapidjson::kObjectType);
  WriteIfNotDefault(aStinky, anAllocator, "wake_time", thePlayer.mLastStinkyWakeTime, std::time_t{0});
  WriteIfNotDefault(aStinky, anAllocator, "chocolate_time", thePlayer.mLastStinkyChocolateTime, std::time_t{0});
  WriteIfNotDefault(aStinky, anAllocator, "x", thePlayer.mStinkyPosX, 0);
  WriteIfNotDefault(aStinky, anAllocator, "y", thePlayer.mStinkyPosY, 0);
  if (!aStinky.ObjectEmpty()) {
    WriteMember(j, anAllocator, "stinky", std::move(aStinky));
  }

  WriteSparseIntMap(j, anAllocator, "challenge_records", thePlayer.mChallengeRecords);
  WriteSparseIntMap(j, anAllocator, "purchases", thePlayer.mPurchases,
                    static_cast<std::size_t>(StoreItem::STORE_ITEM_STINKY_THE_SNAIL));

  rapidjson::Value anEarned(rapidjson::kArrayType);
  rapidjson::Value anUnshown(rapidjson::kArrayType);
  for (std::size_t i = 0; i < thePlayer.mEarnedAchievements.size(); ++i) {
    if (thePlayer.mEarnedAchievements[i]) {
      anEarned.PushBack(static_cast<int>(i), anAllocator);
      if (!thePlayer.mShownAchievements[i]) {
        anUnshown.PushBack(static_cast<int>(i), anAllocator);
      }
    }
  }
  if (!anEarned.Empty()) {
    WriteMember(j, anAllocator, "achievements", std::move(anEarned));
  }
  if (!anUnshown.Empty()) {
    WriteMember(j, anAllocator, "unshown_achievements", std::move(anUnshown));
  }

  WriteTypeCounts<ZombieType>(j, anAllocator, "zombies_killed", thePlayer.mZombiesKilledByType);
  WriteTypeCounts<SeedType>(j, anAllocator, "plants_planted", thePlayer.mPlantsPlantedByType);
  WriteTypeCounts<SeedType>(j, anAllocator, "plants_lost", thePlayer.mPlantsLostByType);

  int const aNumPottedPlants = ClampInt(thePlayer.mNumPottedPlants, 0, MAX_POTTED_PLANTS);
  if (aNumPottedPlants > 0) {
    rapidjson::Value aPlants(rapidjson::kArrayType);
    for (int i = 0; i < aNumPottedPlants; ++i) {
      aPlants.PushBack(WritePottedPlant(thePlayer.mPottedPlant[static_cast<std::size_t>(i)], anAllocator), anAllocator);
    }
    WriteMember(j, anAllocator, "potted_plants", std::move(aPlants));
  }

  int const aNumZombatars = ClampInt(thePlayer.mNumZombatars, 0, MAX_NUM_ZOMBATARS);
  if (aNumZombatars > 0) {
    int const aZombatarIndex = ClampInt(thePlayer.mZombatarIndex, -1, aNumZombatars - 1);
    if (aZombatarIndex >= 0) {
      WriteMember(j, anAllocator, "zombatar_index", rapidjson::Value(aZombatarIndex));
    }
    rapidjson::Value aZombatars(rapidjson::kArrayType);
    for (int i = 0; i < aNumZombatars; ++i) {
      aZombatars.PushBack(WriteZombatar(thePlayer.mZombatars[static_cast<std::size_t>(i)], anAllocator), anAllocator);
    }
    WriteMember(j, anAllocator, "zombatars", std::move(aZombatars));
  }

  if (!thePlayer.mLastChosenSeeds.empty()) {
    rapidjson::Value aSeeds(rapidjson::kArrayType);
    for (SeedType const aSeedType : thePlayer.mLastChosenSeeds) {
      aSeeds.PushBack(CopyString(aSeedType.GetName(), anAllocator), anAllocator);
    }
    WriteMember(j, anAllocator, "last_seeds", std::move(aSeeds));
    if (thePlayer.mLastImitaterType != SeedType()) {
      WriteMember(j, anAllocator, "last_imitater", CopyString(thePlayer.mLastImitaterType.GetName(), anAllocator));
    }
  }
}

void ReadProfile(const rapidjson::Value &j, PlayerInfo &thePlayer) {
  ReadOptionalInt(j, "level", thePlayer.mLevel);
  ReadOptionalInt(j, "coins", thePlayer.mCoins);
  ReadOptionalInt(j, "finished_adventure", thePlayer.mFinishedAdventure);
  ReadOptionalInt(j, "playtime_active", thePlayer.mPlayTimeActivePlayer);
  ReadOptionalInt(j, "playtime_inactive", thePlayer.mPlayTimeInactivePlayer);
  ReadOptionalInt(j, "didnt_purchase_packet_upgrade", thePlayer.mDidntPurchasePacketUpgrade);

  if (const auto *aFlags = FindMember(j, "flags"); aFlags && aFlags->IsArray()) {
    for (auto const &aFlagNode : aFlags->GetArray()) {
      if (!aFlagNode.IsString()) {
        continue;
      }
      std::string_view const aName = ReadString(aFlagNode);
      const auto aFound = std::ranges::find(PROFILE_FLAGS, aName, &ProfileFlag::mName);
      if (aFound != PROFILE_FLAGS.end()) {
        thePlayer.*aFound->mMember = true;
      }
    }
  }

  if (const auto *aStinky = FindMember(j, "stinky"); aStinky && aStinky->IsObject()) {
    ReadOptionalInt(*aStinky, "wake_time", thePlayer.mLastStinkyWakeTime);
    ReadOptionalInt(*aStinky, "chocolate_time", thePlayer.mLastStinkyChocolateTime);
    ReadOptionalInt(*aStinky, "x", thePlayer.mStinkyPosX);
    ReadOptionalInt(*aStinky, "y", thePlayer.mStinkyPosY);
  }

  ReadSparseIntMap(j, "challenge_records", thePlayer.mChallengeRecords);
  ReadSparseIntMap(j, "purchases", thePlayer.mPurchases, static_cast<std::size_t>(StoreItem::STORE_ITEM_STINKY_THE_SNAIL));

  if (const auto *anEarned = FindMember(j, "achievements"); anEarned && anEarned->IsArray()) {
    for (auto const &anIdNode : anEarned->GetArray()) {
      int anId = -1;
      if (TryReadInteger(anIdNode, anId) && anId >= 0 &&
          static_cast<std::size_t>(anId) < thePlayer.mEarnedAchievements.size()) {
        thePlayer.mEarnedAchievements[static_cast<std::size_t>(anId)] = true;
        thePlayer.mShownAchievements[static_cast<std::size_t>(anId)] = true;
      }
    }
  }
  if (const auto *anUnshown = FindMember(j, "unshown_achievements"); anUnshown && anUnshown->IsArray()) {
    for (auto const &anIdNode : anUnshown->GetArray()) {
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

  if (const auto *aPlants = FindMember(j, "potted_plants"); aPlants && aPlants->IsArray()) {
    std::size_t const aCount = std::min<std::size_t>(aPlants->Size(), thePlayer.mPottedPlant.size());
    thePlayer.mNumPottedPlants = static_cast<int>(aCount);
    for (std::size_t i = 0; i < aCount; ++i) {
      ReadPottedPlant((*aPlants)[static_cast<rapidjson::SizeType>(i)], thePlayer.mPottedPlant[i]);
    }
  }

  ReadOptionalInt(j, "zombatar_index", thePlayer.mZombatarIndex);
  if (const auto *aZombatars = FindMember(j, "zombatars"); aZombatars && aZombatars->IsArray()) {
    std::size_t const aCount = std::min<std::size_t>(aZombatars->Size(), thePlayer.mZombatars.size());
    thePlayer.mNumZombatars = static_cast<int>(aCount);
    for (std::size_t i = 0; i < aCount; ++i) {
      ReadZombatar((*aZombatars)[static_cast<rapidjson::SizeType>(i)], thePlayer.mZombatars[i]);
    }
  }

  if (const auto *aSeeds = FindMember(j, "last_seeds"); aSeeds && aSeeds->IsArray()) {
    for (auto const &aSeedNode : aSeeds->GetArray()) {
      if (aSeedNode.IsString()) {
        thePlayer.mLastChosenSeeds.push_back(SeedType::FromName(ReadString(aSeedNode)));
      }
    }
  }
  if (const auto *anImitater = FindMember(j, "last_imitater"); anImitater && anImitater->IsString()) {
    thePlayer.mLastImitaterType = SeedType::FromName(ReadString(*anImitater));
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

  std::erase_if(thePlayer.mLastChosenSeeds, [](SeedType theSeedType) { return !IsChooserSeed(theSeedType); });
  if (thePlayer.mLastChosenSeeds.size() > static_cast<std::size_t>(SEEDBANK_MAX)) {
    thePlayer.mLastChosenSeeds.resize(SEEDBANK_MAX);
  }
  if (!IsChooserSeed(thePlayer.mLastImitaterType)) {
    thePlayer.mLastImitaterType = SeedType();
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
  if (!theSync.mJSON.IsObject()) {
    return;
  }

  ReadProfile(theSync.mJSON, *this);
  TOD_ASSERT(mNumPottedPlants <= MAX_POTTED_PLANTS);
  TOD_ASSERT(mNumZombatars <= MAX_NUM_ZOMBATARS);
  SanitizePlayerInfo(*this);
}

void PlayerInfo::LoadDetails() {
  std::string const aFileName = GetAppDataFolder() + std::format("profiles/user{}.json", mId);
  if (!std::filesystem::exists(aFileName)) {
    return;
  }

  ProfileSyncer aSync(aFileName);
  if (aSync.mCanRead) {
    aSync.mReading = true;
    SyncDetails(aSync);
  } else {
    TodTraceAndLog("[LawnProject] - Couldn't read profile : {}\nResetting it", aFileName);
    Reset();
  }
}

void PlayerInfo::SaveDetails() {
  MkDir(GetAppDataFolder() + "profiles");
  std::string const aFileName = GetAppDataFolder() + std::format("profiles/user{}.json", mId);
  ProfileSyncer aSync;
  SyncDetails(aSync);
  aSync.Save(aFileName);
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
  mAcceptedZombatarTOS = false;
  mPottedPlant = {};
  mEarnedAchievements = {};
  mShownAchievements = {};
  mZombatars = {};
  mNumPottedPlants = 0;
  mNumZombatars = 0;
  mZombatarIndex = -1;
  mLastChosenSeeds.clear();
  mLastImitaterType = SeedType();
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

ProfileSyncer::ProfileSyncer(const std::string &thePath) {
  std::ifstream aInFile(thePath, std::ios::binary);
  if (!aInFile) {
    return;
  }

  try {
    const std::string aText{std::istreambuf_iterator<char>(aInFile), std::istreambuf_iterator<char>()};
    if (aText.find('\0') != std::string::npos) {
      return;
    }
    mJSON.Parse<rapidjson::kParseValidateEncodingFlag | rapidjson::kParseIterativeFlag>(aText.data(), aText.size());
    mCanRead = !mJSON.HasParseError() && mJSON.IsObject();
  } catch (const std::ios_base::failure &) {
    // Leave the profile unreadable when the stream buffer fails during a read.
  }
}

void ProfileSyncer::Save(const std::string &thePath) const {
  rapidjson::StringBuffer aBuffer;
  rapidjson::PrettyWriter<rapidjson::StringBuffer, rapidjson::UTF8<>, rapidjson::UTF8<>, rapidjson::CrtAllocator,
                          rapidjson::kWriteValidateEncodingFlag>
      aWriter(aBuffer);
  aWriter.SetIndent(' ', 2);
  if (mJSON.Accept(aWriter)) {
    std::ofstream aOutFile(thePath);
    if (aOutFile) {
      aOutFile << aBuffer.GetString();
    }
  }
}

void ProfileSyncer::SyncUnsignedLong(const std::string &theName, unsigned long &theLong) {
  if (!mReading) {
    WriteMember(mJSON, mJSON.GetAllocator(), theName, JsonInteger(theLong));
    return;
  }

  if (const auto *aField = FindMember(mJSON, theName); aField && TryReadInteger(*aField, theLong)) {
    return;
  }
  theLong = 0;
  TodTraceAndLog("[LawnProject] - Missing or out-of-range integer in Save File: {}", theName);
}

void ProfileSyncer::SyncString(const std::string &theName, std::string &theStr) {
  if (mReading) {
    if (const auto *aField = FindMember(mJSON, theName); aField && aField->IsString()) {
      theStr = ReadString(*aField);
    } else {
      theStr.clear();
      TodTraceAndLog("[LawnProject] - Missing String in Save File: {}", theName);
    }
  } else {
    auto &anAllocator = mJSON.GetAllocator();
    WriteMember(mJSON, anAllocator, theName, CopyString(theStr, anAllocator));
  }
}
