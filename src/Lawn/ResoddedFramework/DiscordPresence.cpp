#include "ResoddedFramework/DiscordPresence.hpp"

#include <algorithm>
#include <chrono>
#include <cstdlib>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>

#include <SDL3/SDL_log.h>
#include <discord_rpc.h>

#include "Common/ConstEnums.hpp"
#include "Gameplay/Board.hpp"
#include "Gameplay/Cutscene.hpp"
#include "LawnApp.hpp"
#include "ResoddedFramework/SettingsDialog.hpp"
#include "TodLib/TodStringFile.hpp"
#include "Widget/AlmanacDialog.hpp"
#include "Widget/AwardScreen.hpp"
#include "Widget/ChallengeScreen.hpp"
#include "Widget/ContinueDialog.hpp"
#include "Widget/CreditScreen.hpp"
#include "Widget/GameSelector.hpp"
#include "Widget/LawnDialog.hpp"
#include "Widget/NewOptionsDialog.hpp"
#include "Widget/NewUserDialog.hpp"
#include "Widget/StoreScreen.hpp"
#include "Widget/UserDialog.hpp"

namespace {
constexpr auto UPDATE_INTERVAL = std::chrono::milliseconds(250);
constexpr auto ART_BASE_URL = "https://media.githubusercontent.com/media/DublikuntMux/ReResodded/refs/heads/main/assets/";
constexpr auto LOGO_ART = "images/PvZ_Logo.jpg";
constexpr auto MENU_ART = "reanim/SelectorScreen_BG_Center.jpg";
constexpr auto SURVIVAL_ART = "reanim/SelectorScreen_Vasebreaker_button.png";
constexpr auto MINIGAMES_ART = "reanim/SelectorScreen_Survival_button.png";
constexpr auto PUZZLE_ART = "reanim/SelectorScreen_Challenges_button.png";
constexpr auto LIMBO_ART = "images/Challenge_Background.png";
constexpr auto GAME_OVER_ART = "reanim/ZombiesWon.jpg";
constexpr auto TROPHY_ART = "images/trophy_hi_res.png";
constexpr auto ACHIEVEMENTS_ART = "images/Achievements_pedestal.png";
constexpr auto NOTE_ART = "images/ZombieNoteSmall.png";

void LogDiscordError(int theCode, const char *theMessage) {
  SDL_LogWarn(SDL_LOG_CATEGORY_APPLICATION, "Discord Rich Presence error %d: %s", theCode, theMessage);
}

std::string_view GetAlmanacState(AlmanacPage thePage) {
  switch (thePage) {
  case AlmanacPage::ALMANAC_PAGE_INDEX:
    return "Almanac (Index)";
  case AlmanacPage::ALMANAC_PAGE_PLANTS:
    return "Almanac (Plants)";
  case AlmanacPage::ALMANAC_PAGE_ZOMBIES:
    return "Almanac (Zombies)";
  }
  return "Almanac";
}

std::string_view GetPlayingState(const Board *theBoard) {
  if (theBoard) {
    if (theBoard->mCompletion.mBoardFadeOutCounter >= 0) {
      return "Finishing";
    }
    if (theBoard->mCompletion.HasLevelAwardDropped()) {
      return "Finished";
    }
    if (theBoard->mPaused) {
      return "Paused";
    }
  }
  return "Playing";
}
} // namespace

DiscordPresence::~DiscordPresence() {
  Shutdown();
}

void DiscordPresence::Initialize() {
  if (mInitialized) {
    return;
  }

  const char *anOverride = std::getenv("LAWN_DISCORD_APPLICATION_ID");
  const char *anApplicationId = anOverride ? anOverride : LAWN_DISCORD_APPLICATION_ID;
  const std::string_view anId(anApplicationId);
  if (anId.empty()) {
    return;
  }
  if (!std::ranges::all_of(anId, [](char c) { return c >= '0' && c <= '9'; })) {
    SDL_LogWarn(SDL_LOG_CATEGORY_APPLICATION, "Discord Rich Presence requires a numeric application ID");
    return;
  }

  DiscordEventHandlers aHandlers{};
  aHandlers.errored = LogDiscordError;
  try {
    Discord_Initialize(anApplicationId, &aHandlers, 0, nullptr);
    mInitialized = true;
  } catch (const std::system_error &anError) {
    Discord_Shutdown();
    SDL_LogWarn(SDL_LOG_CATEGORY_APPLICATION, "Could not start Discord Rich Presence: %s", anError.what());
  }
}

void DiscordPresence::Shutdown() {
  if (mInitialized) {
    Discord_ClearPresence();
    Discord_Shutdown();
    mInitialized = false;
    mLastActivity.reset();
    mNextUpdate = std::chrono::steady_clock::time_point::min();
  }
}

void DiscordPresence::Update(const LawnApp &theApp) {
  if (!mInitialized) {
    return;
  }

  const auto aNow = std::chrono::steady_clock::now();
  if (aNow < mNextUpdate) {
    return;
  }
  mNextUpdate = aNow + UPDATE_INTERVAL;
  Discord_RunCallbacks();

  Activity anActivity = DescribeScene(theApp);
  DescribeDialog(theApp, anActivity);
  if (mLastActivity == anActivity) {
    return;
  }

  static const std::string aLogoUrl = std::string(ART_BASE_URL) + LOGO_ART;
  static const std::string aVersion = "ReResodded v" + LawnApp::gVersion.ToString();
  std::string aBadgeUrl(ART_BASE_URL);
  aBadgeUrl += anActivity.mBadgePath;

  DiscordRichPresence aPresence{};
  aPresence.state = anActivity.mState.empty() ? nullptr : anActivity.mState.data();
  aPresence.details = anActivity.mDetails.c_str();
  aPresence.startTimestamp = theApp.mSessionID;
  aPresence.largeImageKey = aLogoUrl.c_str();
  aPresence.largeImageText = aVersion.c_str();
  aPresence.smallImageKey = aBadgeUrl.c_str();
  aPresence.smallImageText = anActivity.mState.empty() ? aPresence.details : aPresence.state;
  Discord_UpdatePresence(&aPresence);
  mLastActivity = std::move(anActivity);
}

DiscordPresence::Activity DiscordPresence::DescribeScene(const LawnApp &theApp) {
  switch (theApp.mGameScene) {
  case GameScenes::SCENE_LOADING:
    return {"Starting the game", "Loading", "images/titlescreen.jpg"};
  case GameScenes::SCENE_MENU:
    if (theApp.mGameSelector && theApp.mGameSelector->mDestY < 0) {
      return {"Main Menu", "Achievements", ACHIEVEMENTS_ART};
    }
    return {"Main Menu", "Game Selector", MENU_ART};
  case GameScenes::SCENE_LEVEL_INTRO: {
    if (theApp.mGameMode == GameMode::GAMEMODE_INTRO) {
      return {"Game Intro", "Cutscene", "images/titlescreen.jpg"};
    }
    const bool aChoosingSeeds = theApp.mBoard && theApp.mBoard->mCutScene->mSeedChoosing;
    Activity anActivity = DescribeLevel(theApp, aChoosingSeeds ? "Choosing Plants" : "Cutscene");
    if (aChoosingSeeds) {
      anActivity.mBadgePath = "images/SeedPacket_Larger.png";
    }
    return anActivity;
  }
  case GameScenes::SCENE_PLAYING:
    return DescribeLevel(theApp, GetPlayingState(theApp.mBoard));
  case GameScenes::SCENE_ZOMBIES_WON: {
    Activity anActivity = DescribeLevel(theApp, "Game Over");
    anActivity.mBadgePath = GAME_OVER_ART;
    return anActivity;
  }
  case GameScenes::SCENE_AWARD:
    if (const auto *anAward = theApp.mAwardScreen.get()) {
      if (anAward->mHasAchievementsToShow || anAward->mAwardType == AwardType::AWARD_ACHIEVEMENTONLY) {
        return {"Award Screen", "Achievements", ACHIEVEMENTS_ART};
      }
      if (anAward->mAwardType == AwardType::AWARD_CREDITS_ZOMBIENOTE) {
        return {"Award Screen", "Credits Note", NOTE_ART};
      }
      if (anAward->mAwardType == AwardType::AWARD_HELP_ZOMBIENOTE) {
        return {"Award Screen", "Help Note", NOTE_ART};
      }
      if (theApp.mPlayerInfo && anAward->IsPaperNote()) {
        return {"Award Screen", "Zombie Note", NOTE_ART};
      }
    }
    return {"Award Screen", "Level Reward", TROPHY_ART};
  case GameScenes::SCENE_CREDIT:
    return {"Watching the Credits", theApp.mCreditScreen && theApp.mCreditScreen->mCreditsPaused ? "Paused" : "Playing",
            "reanim/Credits_stage.png"};
  case GameScenes::SCENE_CHALLENGE:
    if (theApp.mChallengeScreen) {
      switch (theApp.mChallengeScreen->mPageIndex) {
      case ChallengePage::CHALLENGE_PAGE_SURVIVAL:
        return {"Challenge Screen", "Survival", SURVIVAL_ART};
      case ChallengePage::CHALLENGE_PAGE_CHALLENGE:
        return {"Challenge Screen", "Mini-Games", MINIGAMES_ART};
      case ChallengePage::CHALLENGE_PAGE_PUZZLE:
        return {"Challenge Screen", "Puzzles", PUZZLE_ART};
      case ChallengePage::CHALLENGE_PAGE_LIMBO:
        return {"Challenge Screen", "Limbo Page", LIMBO_ART};
      case ChallengePage::MAX_CHALLANGE_PAGES:
        break;
      }
    }
    return {"Challenge Screen", {}, MINIGAMES_ART};
  }
  return {"In ReResodded", {}, MENU_ART};
}

DiscordPresence::Activity DiscordPresence::DescribeLevel(const LawnApp &theApp, std::string_view theState) {
  if (theApp.IsAdventureMode()) {
    std::string aLevel = "Adventure";
    if (theApp.mBoard) {
      aLevel += LawnApp::GetStageString(theApp.mBoard->mLevel);
    }
    return {std::move(aLevel), theState, "images/background1.png"};
  }

  switch (theApp.mGameMode) {
  case GameMode::GAMEMODE_CHALLENGE_ZEN_GARDEN:
    return {TodStringTranslate("[ZEN_GARDEN]"), theState, "images/Background_Greenhouse.png"};
  case GameMode::GAMEMODE_TREE_OF_WISDOM:
    return {TodStringTranslate("[TREE_OF_WISDOM]"), theState, "images/Store_TreeOfWisdomIcon.png"};
  default:
    break;
  }

  const int aChallengeIndex = theApp.GetCurrentChallengeIndex();
  if (aChallengeIndex < 0 || aChallengeIndex >= NUM_CHALLENGE_MODES) {
    return {"Challenge", theState, MINIGAMES_ART};
  }

  const ChallengeDefinition &aChallenge = theApp.GetCurrentChallengeDef();
  std::string_view anArtPath = MINIGAMES_ART;
  if (theApp.IsSurvivalMode()) {
    anArtPath = SURVIVAL_ART;
  } else if (theApp.IsPuzzleMode()) {
    anArtPath = PUZZLE_ART;
  } else if (aChallenge.mPage == ChallengePage::CHALLENGE_PAGE_LIMBO) {
    anArtPath = LIMBO_ART;
  }
  return {TodStringTranslate(aChallenge.mChallengeName), theState, anArtPath};
}

void DiscordPresence::DescribeDialog(const LawnApp &theApp, Activity &theActivity) {
  if (const auto *anAlmanac = static_cast<const AlmanacDialog *>(theApp.GetDialog(AlmanacDialog::KEY))) {
    theActivity.mState = GetAlmanacState(anAlmanac->mOpenPage);
    theActivity.mBadgePath = "images/SelectorScreen_Almanac.png";
  } else if (theApp.GetDialog(StoreScreen::KEY)) {
    theActivity.mState = "Store";
    theActivity.mBadgePath = "images/SelectorScreen_Store.png";
  } else if (const bool aSettingsOpen = theApp.GetDialog(SettingsDialog::KEY); aSettingsOpen || theApp.GetDialog(NewOptionsDialog::KEY)) {
    theActivity.mState = aSettingsOpen ? "Settings" : "Options";
    theActivity.mBadgePath = "images/options_checkbox1.png";
  } else if (theApp.GetDialog(UserDialog::KEY) || theApp.GetDialog(NewUserDialog::CREATE_KEY) || theApp.GetDialog(NewUserDialog::RENAME_KEY)) {
    theActivity.mState = "Profiles";
    theActivity.mBadgePath = "reanim/SelectorScreen_WoodSign1.png";
  } else if (theApp.GetDialog(ContinueDialog::KEY)) {
    theActivity.mState = "Continue?";
  } else if (theApp.GetDialog(GameOverDialog::KEY)) {
    theActivity.mState = "Game Over";
    theActivity.mBadgePath = GAME_OVER_ART;
  }
}
