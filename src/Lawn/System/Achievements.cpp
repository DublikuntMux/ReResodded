#include "System/Achievements.hpp"

#include <algorithm>
#include <array>
#include <format>

#include "Common/ConstEnums.hpp"
#include "Common/Resources.hpp"
#include "Gameplay/Board.hpp"
#include "LawnApp.hpp"
#include "Objects/PlantType.hpp"
#include "Save/PlayerInfo.hpp"
#include "SexyAppFramework/EnumUtils.hpp"
#include "SexyAppFramework/Rect.hpp"
#include "TodLib/TodStringFile.hpp"
#include "Widget/GameSelector.hpp"

using namespace Sexy;

Sexy::EnumArray<AchievementDefinition, AchievementID::NUM_ACHIEVEMENT_TYPES> gAchievementDefs = {
    {
        {
            {"[ACHIEVEMENT_HOME_SECURITY_TITLE]", "[ACHIEVEMENT_HOME_SECURITY_DESCRIPTION]"},
            {"[ACHIEVEMENT_NOBEL_PEAS_PRIZE_TITLE]", "[ACHIEVEMENT_NOBEL_PEAS_PRIZE_DESCRIPTION]"},
            {"[ACHIEVEMENT_BETTER_OFF_DEAD_TITLE]", "[ACHIEVEMENT_BETTER_OFF_DEAD_DESCRIPTION]"},
            {"[ACHIEVEMENT_CHINA_SHOP_TITLE]", "[ACHIEVEMENT_CHINA_SHOP_DESCRIPTION]"},
            {"[ACHIEVEMENT_SPUDOW_TITLE]", "[ACHIEVEMENT_SPUDOW_DESCRIPTION]"},
            {"[ACHIEVEMENT_EXPLODONATOR_TITLE]", "[ACHIEVEMENT_EXPLODONATOR_DESCRIPTION]"},
            {"[ACHIEVEMENT_MORTICULTURALIST_TITLE]", "[ACHIEVEMENT_MORTICULTURALIST_DESCRIPTION]"},
            {"[ACHIEVEMENT_DONT_PEA_IN_POOL_TITLE]", "[ACHIEVEMENT_DONT_PEA_IN_POOL_DESCRIPTION]"},
            {"[ACHIEVEMENT_ROLL_SOME_HEADS_TITLE]", "[ACHIEVEMENT_ROLL_SOME_HEADS_DESCRIPTION]"},
            {"[ACHIEVEMENT_GROUNDED_TITLE]", "[ACHIEVEMENT_GROUNDED_DESCRIPTION]"},
            {"[ACHIEVEMENT_ZOMBOLOGIST_TITLE]", "[ACHIEVEMENT_ZOMBOLOGIST_DESCRIPTION]"},
            {"[ACHIEVEMENT_PENNY_PINCHER_TITLE]", "[ACHIEVEMENT_PENNY_PINCHER_DESCRIPTION]"},
            {"[ACHIEVEMENT_SUNNY_DAYS_TITLE]", "[ACHIEVEMENT_SUNNY_DAYS_DESCRIPTION]"},
            {"[ACHIEVEMENT_POPCORN_PARTY_TITLE]", "[ACHIEVEMENT_POPCORN_PARTY_DESCRIPTION]"},
            {"[ACHIEVEMENT_GOOD_MORNING_TITLE]", "[ACHIEVEMENT_GOOD_MORNING_DESCRIPTION]"},
            {"[ACHIEVEMENT_NO_FUNGUS_AMONG_US_TITLE]", "[ACHIEVEMENT_NO_FUNGUS_AMONG_US_DESCRIPTION]"},
            {"[ACHIEVEMENT_BEYOND_THE_GRAVE_TITLE]", "[ACHIEVEMENT_BEYOND_THE_GRAVE_DESCRIPTION]"},
            {"[ACHIEVEMENT_IMMORTAL_TITLE]", "[ACHIEVEMENT_IMMORTAL_DESCRIPTION]"},
            {"[ACHIEVEMENT_TOWERING_WISDOM_TITLE]", "[ACHIEVEMENT_TOWERING_WISDOM_DESCRIPTION]"},
            {"[ACHIEVEMENT_MUSTACHE_MODE_TITLE]", "[ACHIEVEMENT_MUSTACHE_MODE_DESCRIPTION]"},
            {"[ACHIEVEMENT_DISCO_IS_UNDEAD_TITLE]", "[ACHIEVEMENT_DISCO_IS_UNDEAD_DESCRIPTION]"},
        },
    },
};

AchievementDefinition Achievements::GetAchievementDefinition(AchievementID theAchievement) {
  if (static_cast<int>(theAchievement) < 0 || theAchievement >= AchievementID::NUM_ACHIEVEMENT_TYPES) {
    return gAchievementDefs[AchievementID::ACHIEVEMENT_HOME_SECURITY];
  }

  return gAchievementDefs[theAchievement];
}

Rect Achievements::GetIconRect(AchievementID theAchievement) {
  constexpr int ICON_SIZE = 70;
  const int aColumnCount = IMAGE_ACHEESEMENTS_ICONS->mWidth / ICON_SIZE;
  const int anIndex = static_cast<int>(theAchievement);
  return {anIndex % aColumnCount * ICON_SIZE, anIndex / aColumnCount * ICON_SIZE, ICON_SIZE, ICON_SIZE};
}

Achievements::Achievements(LawnApp *theApp) : mApp(theApp) {
}

void Achievements::GiveAchievement(AchievementID theAchievement, bool theForceGive) const {
  if (mApp->mPlayerInfo == nullptr || static_cast<int>(theAchievement) < 0 || theAchievement >= AchievementID::NUM_ACHIEVEMENT_TYPES) {
    return;
  }
  if (!theForceGive && mApp->mPlayerInfo->mEarnedAchievements[theAchievement]) {
    return;
  }

  mApp->mPlayerInfo->mEarnedAchievements[theAchievement] = true;

  if (mApp->mBoard == nullptr) {
    return;
  }

  mApp->PlaySample(Sexy::SOUND_ACHIEVEMENT);

  mApp->mBoard->mTutorial.DisplayAdvice(
      std::format("{}{}", TodStringTranslate(Achievements::GetAchievementDefinition(theAchievement).mName), TodStringTranslate("[ACHIEVEMENT_ACHIEVED]")),
      MessageStyle::MESSAGE_STYLE_ACHIEVEMENT, AdviceType::ADVICE_NONE);
}

void Achievements::SyncAchievements() {
  if (mApp->mPlayerInfo == nullptr) {
    return;
  }

  if (mApp->HasFinishedAdventure()) {
    GiveAchievement(AchievementID::ACHIEVEMENT_HOME_SECURITY, true);
  }

  if (mApp->EarnedGoldTrophy()) {
    GiveAchievement(AchievementID::ACHIEVEMENT_NOBEL_PEAS_PRIZE, true);
  }

  if (mApp->CanSpawnYetis()) {
    GiveAchievement(AchievementID::ACHIEVEMENT_ZOMBOLOGIST, true);
  }

  if (mApp->mPlayerInfo->mChallengeRecords[static_cast<int>(GameMode::GAMEMODE_TREE_OF_WISDOM) - 1] >= 100) {
    GiveAchievement(AchievementID::ACHIEVEMENT_TOWERING_WISDOM, true);
  }

  if (std::ranges::all_of(AllChooserSeeds(), [this](SeedType theSeedType) { return mApp->SeedTypeAvailable(theSeedType); })) {
    GiveAchievement(AchievementID::ACHIEVEMENT_MORTICULTURALIST, true);
  }
}

bool Achievements::HasUnshownAchievements() const {
  if (mApp->mPlayerInfo == nullptr) {
    return false;
  }
  for (int i = 0; i < static_cast<int>(AchievementID::NUM_ACHIEVEMENT_TYPES); i++) {
    if (!mApp->mPlayerInfo->mShownAchievements[i] && mApp->mPlayerInfo->mEarnedAchievements[i]) {
      return true;
    }
  }
  return false;
}
