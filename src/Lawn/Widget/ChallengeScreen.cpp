#include "Widget/ChallengeScreen.hpp"

#include <algorithm>
#include <array>
#include <cstddef>
#include <memory>
#include <string>

#include "Common/ConstEnums.hpp"
#include "Common/GameConstants.hpp"
#include "Common/LawnCommon.hpp"
#include "Common/Resources.hpp"
#include "Gameplay/GameModes.hpp"
#include "Gameplay/ToolTipWidget.hpp"
#include "LawnApp.hpp"
#include "Save/PlayerInfo.hpp"
#include "SexyAppFramework/Color.hpp"
#include "SexyAppFramework/Common.hpp"
#include "SexyAppFramework/EnumUtils.hpp"
#include "SexyAppFramework/KeyCodes.hpp"
#include "SexyAppFramework/Point.hpp"
#include "SexyAppFramework/Rect.hpp"
#include "SexyAppFramework/WidgetManager.hpp"
#include "System/Music.hpp"
#include "TodLib/TodCommon.hpp"
#include "TodLib/TodDebug.hpp"
#include "TodLib/TodFoley.hpp"
#include "TodLib/TodStringFile.hpp"
#include "Widget/GameButton.hpp"

using namespace Sexy;

namespace {
constexpr int GRID_TOP = 84;
constexpr int GRID_BOTTOM = 564;
constexpr int GRID_VIEWPORT_HEIGHT = GRID_BOTTOM - GRID_TOP;
constexpr int BUTTON_WIDTH = 104;
constexpr int BUTTON_HEIGHT = 115;
constexpr int CARD_FRAME_TOP_OFFSET = 2;
constexpr int CARD_FRAME_HEIGHT = 120;
constexpr int STANDARD_TOP_PAD = 6;
constexpr int STANDARD_BOTTOM_PAD = 8;
constexpr int STANDARD_ROW_STRIDE = 118;
constexpr int SURVIVAL_TOP_OFFSET = 125;
constexpr int SURVIVAL_ROW_STRIDE = 145;
constexpr int DEFAULT_COL_START_X = 38;
constexpr int DEFAULT_COL_STRIDE = 155;
constexpr int SCROLLABLE_COL_START_X = 32;
constexpr int SCROLLABLE_COL_STRIDE = 148;
constexpr int SCROLLBAR_X = 772;
constexpr int SCROLLBAR_WIDTH = 12;
constexpr int SCROLLBAR_PAD_Y = 6;
constexpr float SCROLL_STEP = 60.0f;

constexpr Rect GRID_VIEWPORT(0, GRID_TOP, BOARD_WIDTH, GRID_VIEWPORT_HEIGHT);

bool IsStandardGridPage(ChallengePage thePage) {
  return thePage == ChallengePage::CHALLENGE_PAGE_CHALLENGE || thePage == ChallengePage::CHALLENGE_PAGE_LIMBO ||
         thePage == ChallengePage::CHALLENGE_PAGE_PUZZLE;
}
} // namespace

std::array<ChallengeDefinition, NUM_CHALLENGE_MODES> gChallengeDefs = {
    {
        {GameMode::GAMEMODE_SURVIVAL_NORMAL_STAGE_1, 0, ChallengePage::CHALLENGE_PAGE_SURVIVAL, 0, 0, "[SURVIVAL_DAY_NORMAL]"},
        {GameMode::GAMEMODE_SURVIVAL_NORMAL_STAGE_2, 1, ChallengePage::CHALLENGE_PAGE_SURVIVAL, 0, 1, "[SURVIVAL_NIGHT_NORMAL]"},
        {GameMode::GAMEMODE_SURVIVAL_NORMAL_STAGE_3, 2, ChallengePage::CHALLENGE_PAGE_SURVIVAL, 0, 2, "[SURVIVAL_POOL_NORMAL]"},
        {GameMode::GAMEMODE_SURVIVAL_NORMAL_STAGE_4, 3, ChallengePage::CHALLENGE_PAGE_SURVIVAL, 0, 3, "[SURVIVAL_FOG_NORMAL]"},
        {GameMode::GAMEMODE_SURVIVAL_NORMAL_STAGE_5, 4, ChallengePage::CHALLENGE_PAGE_SURVIVAL, 0, 4, "[SURVIVAL_ROOF_NORMAL]"},
        {GameMode::GAMEMODE_SURVIVAL_HARD_STAGE_1, 5, ChallengePage::CHALLENGE_PAGE_SURVIVAL, 1, 0, "[SURVIVAL_DAY_HARD]"},
        {GameMode::GAMEMODE_SURVIVAL_HARD_STAGE_2, 6, ChallengePage::CHALLENGE_PAGE_SURVIVAL, 1, 1, "[SURVIVAL_NIGHT_HARD]"},
        {GameMode::GAMEMODE_SURVIVAL_HARD_STAGE_3, 7, ChallengePage::CHALLENGE_PAGE_SURVIVAL, 1, 2, "[SURVIVAL_POOL_HARD]"},
        {GameMode::GAMEMODE_SURVIVAL_HARD_STAGE_4, 8, ChallengePage::CHALLENGE_PAGE_SURVIVAL, 1, 3, "[SURVIVAL_FOG_HARD]"},
        {GameMode::GAMEMODE_SURVIVAL_HARD_STAGE_5, 9, ChallengePage::CHALLENGE_PAGE_SURVIVAL, 1, 4, "[SURVIVAL_ROOF_HARD]"},
        {GameMode::GAMEMODE_SURVIVAL_ENDLESS_STAGE_1, 10, ChallengePage::CHALLENGE_PAGE_LIMBO, 3, 0, "[SURVIVAL_DAY_ENDLESS]"},
        {GameMode::GAMEMODE_SURVIVAL_ENDLESS_STAGE_2, 10, ChallengePage::CHALLENGE_PAGE_LIMBO, 3, 1, "[SURVIVAL_NIGHT_ENDLESS]"},
        {GameMode::GAMEMODE_SURVIVAL_ENDLESS_STAGE_3, 10, ChallengePage::CHALLENGE_PAGE_SURVIVAL, 2, 2, "[SURVIVAL_POOL_ENDLESS]"},
        {GameMode::GAMEMODE_SURVIVAL_ENDLESS_STAGE_4, 10, ChallengePage::CHALLENGE_PAGE_LIMBO, 3, 2, "[SURVIVAL_FOG_ENDLESS]"},
        {GameMode::GAMEMODE_SURVIVAL_ENDLESS_STAGE_5, 10, ChallengePage::CHALLENGE_PAGE_LIMBO, 3, 3, "[SURVIVAL_ROOF_ENDLESS]"},
        {GameMode::GAMEMODE_CHALLENGE_WAR_AND_PEAS, 0, ChallengePage::CHALLENGE_PAGE_CHALLENGE, 0, 0, "[WAR_AND_PEAS]"},
        {GameMode::GAMEMODE_CHALLENGE_WALLNUT_BOWLING, 6, ChallengePage::CHALLENGE_PAGE_CHALLENGE, 0, 1, "[WALL_NUT_BOWLING]"},
        {GameMode::GAMEMODE_CHALLENGE_SLOT_MACHINE, 2, ChallengePage::CHALLENGE_PAGE_CHALLENGE, 0, 2, "[SLOT_MACHINE]"},
        {GameMode::GAMEMODE_CHALLENGE_RAINING_SEEDS, 3, ChallengePage::CHALLENGE_PAGE_CHALLENGE, 0, 3, "[ITS_RAINING_SEEDS]"},
        {GameMode::GAMEMODE_CHALLENGE_BEGHOULED, 1, ChallengePage::CHALLENGE_PAGE_CHALLENGE, 0, 4, "[BEGHOULED]"},
        {GameMode::GAMEMODE_CHALLENGE_INVISIGHOUL, 8, ChallengePage::CHALLENGE_PAGE_CHALLENGE, 1, 0, "[INVISIGHOUL]"},
        {GameMode::GAMEMODE_CHALLENGE_SEEING_STARS, 5, ChallengePage::CHALLENGE_PAGE_CHALLENGE, 1, 1, "[SEEING_STARS]"},
        {GameMode::GAMEMODE_CHALLENGE_ZOMBIQUARIUM, 7, ChallengePage::CHALLENGE_PAGE_CHALLENGE, 1, 2, "[ZOMBIQUARIUM]"},
        {GameMode::GAMEMODE_CHALLENGE_BEGHOULED_TWIST, 20, ChallengePage::CHALLENGE_PAGE_CHALLENGE, 1, 3, "[BEGHOULED_TWIST]"},
        {GameMode::GAMEMODE_CHALLENGE_LITTLE_TROUBLE, 12, ChallengePage::CHALLENGE_PAGE_CHALLENGE, 1, 4, "[LITTLE_TROUBLE]"},
        {GameMode::GAMEMODE_CHALLENGE_PORTAL_COMBAT, 15, ChallengePage::CHALLENGE_PAGE_CHALLENGE, 2, 0, "[PORTAL_COMBAT]"},
        {GameMode::GAMEMODE_CHALLENGE_COLUMN, 4, ChallengePage::CHALLENGE_PAGE_CHALLENGE, 2, 1, "[COLUMN_AS_YOU_SEE_EM]"},
        {GameMode::GAMEMODE_CHALLENGE_BOBSLED_BONANZA, 17, ChallengePage::CHALLENGE_PAGE_CHALLENGE, 2, 2, "[BOBSLED_BONANZA]"},
        {GameMode::GAMEMODE_CHALLENGE_SPEED, 18, ChallengePage::CHALLENGE_PAGE_CHALLENGE, 2, 3, "[ZOMBIES_ON_SPEED]"},
        {GameMode::GAMEMODE_CHALLENGE_WHACK_A_ZOMBIE, 16, ChallengePage::CHALLENGE_PAGE_CHALLENGE, 2, 4, "[WHACK_A_ZOMBIE]"},
        {GameMode::GAMEMODE_CHALLENGE_LAST_STAND, 21, ChallengePage::CHALLENGE_PAGE_CHALLENGE, 3, 0, "[LAST_STAND]"},
        {GameMode::GAMEMODE_CHALLENGE_WAR_AND_PEAS_2, 0, ChallengePage::CHALLENGE_PAGE_CHALLENGE, 3, 1, "[WAR_AND_PEAS_2]"},
        {GameMode::GAMEMODE_CHALLENGE_WALLNUT_BOWLING_2, 6, ChallengePage::CHALLENGE_PAGE_CHALLENGE, 3, 2, "[WALL_NUT_BOWLING_EXTREME]"},
        {GameMode::GAMEMODE_CHALLENGE_POGO_PARTY, 14, ChallengePage::CHALLENGE_PAGE_CHALLENGE, 3, 3, "[POGO_PARTY]"},
        {GameMode::GAMEMODE_CHALLENGE_FINAL_BOSS, 19, ChallengePage::CHALLENGE_PAGE_CHALLENGE, 3, 4, "[FINAL_BOSS]"},
        {GameMode::GAMEMODE_CHALLENGE_ART_CHALLENGE_WALLNUT, 0, ChallengePage::CHALLENGE_PAGE_LIMBO, 0, 0, "[ART_CHALLENGE_WALL_NUT]"},
        {GameMode::GAMEMODE_CHALLENGE_SUNNY_DAY, 1, ChallengePage::CHALLENGE_PAGE_LIMBO, 0, 1, "[SUNNY_DAY]"},
        {GameMode::GAMEMODE_CHALLENGE_RESODDED, 23, ChallengePage::CHALLENGE_PAGE_CHALLENGE, 4, 1, "[UNSODDED]"},
        {GameMode::GAMEMODE_CHALLENGE_BIG_TIME, 3, ChallengePage::CHALLENGE_PAGE_LIMBO, 0, 3, "[BIG_TIME]"},
        {GameMode::GAMEMODE_CHALLENGE_ART_CHALLENGE_SUNFLOWER, 4, ChallengePage::CHALLENGE_PAGE_LIMBO, 0, 4, "[ART_CHALLENGE_SUNFLOWER]"},
        {GameMode::GAMEMODE_CHALLENGE_AIR_RAID, 5, ChallengePage::CHALLENGE_PAGE_LIMBO, 1, 0, "[AIR_RAID]"},
        {GameMode::GAMEMODE_CHALLENGE_ICE, 6, ChallengePage::CHALLENGE_PAGE_LIMBO, 1, 1, "[ICE_LEVEL]"},
        {GameMode::GAMEMODE_CHALLENGE_ZEN_GARDEN, 7, ChallengePage::CHALLENGE_PAGE_LIMBO, 1, 2, "[ZEN_GARDEN]"},
        {GameMode::GAMEMODE_CHALLENGE_HIGH_GRAVITY, 25, ChallengePage::CHALLENGE_PAGE_CHALLENGE, 4, 3, "[HIGH_GRAVITY]"},
        {GameMode::GAMEMODE_CHALLENGE_GRAVE_DANGER, 24, ChallengePage::CHALLENGE_PAGE_CHALLENGE, 4, 2, "[GRAVE_DANGER]"},
        {GameMode::GAMEMODE_CHALLENGE_SHOVEL, 10, ChallengePage::CHALLENGE_PAGE_LIMBO, 2, 0, "[CAN_YOU_DIG_IT]"},
        {GameMode::GAMEMODE_CHALLENGE_STORMY_NIGHT, 26, ChallengePage::CHALLENGE_PAGE_CHALLENGE, 4, 4, "[DARK_STORMY_NIGHT]"},
        {GameMode::GAMEMODE_CHALLENGE_BUNGEE_BLITZ, 9, ChallengePage::CHALLENGE_PAGE_LIMBO, 2, 2, "[BUNGEE_BLITZ]"},
        {GameMode::GAMEMODE_CHALLENGE_SQUIRREL, 10, ChallengePage::CHALLENGE_PAGE_LIMBO, 2, 3, "[SQUIRREL]"},
        {GameMode::GAMEMODE_TREE_OF_WISDOM, 10, ChallengePage::CHALLENGE_PAGE_LIMBO, 2, 4, "[TREE_OF_WISDOM]"},
        {GameMode::GAMEMODE_SCARY_POTTER_1, 10, ChallengePage::CHALLENGE_PAGE_PUZZLE, 0, 0, "[SCARY_POTTER_1]"},
        {GameMode::GAMEMODE_SCARY_POTTER_2, 10, ChallengePage::CHALLENGE_PAGE_PUZZLE, 0, 1, "[SCARY_POTTER_2]"},
        {GameMode::GAMEMODE_SCARY_POTTER_3, 10, ChallengePage::CHALLENGE_PAGE_PUZZLE, 0, 2, "[SCARY_POTTER_3]"},
        {GameMode::GAMEMODE_SCARY_POTTER_4, 10, ChallengePage::CHALLENGE_PAGE_PUZZLE, 0, 3, "[SCARY_POTTER_4]"},
        {GameMode::GAMEMODE_SCARY_POTTER_5, 10, ChallengePage::CHALLENGE_PAGE_PUZZLE, 0, 4, "[SCARY_POTTER_5]"},
        {GameMode::GAMEMODE_SCARY_POTTER_6, 10, ChallengePage::CHALLENGE_PAGE_PUZZLE, 1, 0, "[SCARY_POTTER_6]"},
        {GameMode::GAMEMODE_SCARY_POTTER_7, 10, ChallengePage::CHALLENGE_PAGE_PUZZLE, 1, 1, "[SCARY_POTTER_7]"},
        {GameMode::GAMEMODE_SCARY_POTTER_8, 10, ChallengePage::CHALLENGE_PAGE_PUZZLE, 1, 2, "[SCARY_POTTER_8]"},
        {GameMode::GAMEMODE_SCARY_POTTER_9, 10, ChallengePage::CHALLENGE_PAGE_PUZZLE, 1, 3, "[SCARY_POTTER_9]"},
        {GameMode::GAMEMODE_SCARY_POTTER_ENDLESS, 10, ChallengePage::CHALLENGE_PAGE_PUZZLE, 1, 4, "[SCARY_POTTER_ENDLESS]"},
        {GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_1, 11, ChallengePage::CHALLENGE_PAGE_PUZZLE, 2, 0, "[I_ZOMBIE_1]"},
        {GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_2, 11, ChallengePage::CHALLENGE_PAGE_PUZZLE, 2, 1, "[I_ZOMBIE_2]"},
        {GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_3, 11, ChallengePage::CHALLENGE_PAGE_PUZZLE, 2, 2, "[I_ZOMBIE_3]"},
        {GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_4, 11, ChallengePage::CHALLENGE_PAGE_PUZZLE, 2, 3, "[I_ZOMBIE_4]"},
        {GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_5, 11, ChallengePage::CHALLENGE_PAGE_PUZZLE, 2, 4, "[I_ZOMBIE_5]"},
        {GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_6, 11, ChallengePage::CHALLENGE_PAGE_PUZZLE, 3, 0, "[I_ZOMBIE_6]"},
        {GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_7, 11, ChallengePage::CHALLENGE_PAGE_PUZZLE, 3, 1, "[I_ZOMBIE_7]"},
        {GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_8, 11, ChallengePage::CHALLENGE_PAGE_PUZZLE, 3, 2, "[I_ZOMBIE_8]"},
        {GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_9, 11, ChallengePage::CHALLENGE_PAGE_PUZZLE, 3, 3, "[I_ZOMBIE_9]"},
        {GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_ENDLESS, 11, ChallengePage::CHALLENGE_PAGE_PUZZLE, 3, 4, "[I_ZOMBIE_ENDLESS]"},
        {GameMode::GAMEMODE_INTRO, 10, ChallengePage::CHALLENGE_PAGE_LIMBO, 2, 3, "[INTRO]"},
        {GameMode::GAMEMODE_CHALLENGE_ZOMBIE_MUTINY, 22, ChallengePage::CHALLENGE_PAGE_CHALLENGE, 4, 0, "[ZOMBIE_MUTINY]"},
    },
};

ChallengeScreen::ChallengeScreen(LawnApp *theApp, ChallengePage thePage) : mApp(theApp), mPageIndex(thePage) {
  mClip = false;
  TodLoadResources("DelayLoad_ChallengeScreen");

  mBackButton = MakeNewButton(ChallengeScreen::CHALLENGE_SCREEN_BACK, this, "[BACK_TO_MENU]", nullptr,
                              Sexy::IMAGE_SEEDCHOOSER_BUTTON2, Sexy::IMAGE_SEEDCHOOSER_BUTTON2_GLOW,
                              Sexy::IMAGE_SEEDCHOOSER_BUTTON2_GLOW);
  mBackButton->mTextDownOffsetX = 1;
  mBackButton->mTextDownOffsetY = 1;
  mBackButton->mColors[ButtonWidget::COLOR_LABEL] = Color(42, 42, 90);
  mBackButton->mColors[ButtonWidget::COLOR_LABEL_HILITE] = Color(42, 42, 90);
  mBackButton->Resize(18, 568, 111, 26);

  mScrollbar = std::make_unique<LawnScrollbar>(mApp);
  mScrollbar->mThumbColor = Color(115, 118, 146);
  mScrollbar->mBaseColor = Color(176, 141, 95);

  for (int aPageIdx = static_cast<int>(ChallengePage::CHALLENGE_PAGE_SURVIVAL); aPageIdx < static_cast<int>(ChallengePage::MAX_CHALLANGE_PAGES); aPageIdx++) {
    mPageButton[aPageIdx] = std::make_unique<ButtonWidget>(ChallengeScreen::CHALLENGE_SCREEN_PAGE + aPageIdx, this);
    ButtonWidget *aPageButton = mPageButton[aPageIdx].get();
    aPageButton->mDoFinger = true;
    if (aPageIdx == static_cast<int>(ChallengePage::CHALLENGE_PAGE_LIMBO)) {
      aPageButton->mLabel = TodStringTranslate("[LIMBO_PAGE_BUTTON]");
    } else {
      aPageButton->mLabel = TodReplaceNumberString("[PAGE_X]", "{PAGE}", aPageIdx);
    }
    aPageButton->mButtonImage = Sexy::IMAGE_BLANK;
    aPageButton->mOverImage = Sexy::IMAGE_BLANK;
    aPageButton->mDownImage = Sexy::IMAGE_BLANK;
    aPageButton->SetFont(Sexy::FONT_BRIANNETOD12);
    aPageButton->mColors[ButtonWidget::COLOR_LABEL] = Color(255, 240, 0);
    aPageButton->mColors[ButtonWidget::COLOR_LABEL_HILITE] = Color(220, 220, 0);
    aPageButton->Resize(200 + 100 * aPageIdx, 540, 100, 75);
    if (!ShowPageButtons() || aPageIdx == static_cast<int>(ChallengePage::CHALLENGE_PAGE_SURVIVAL) || aPageIdx == static_cast<int>(ChallengePage::CHALLENGE_PAGE_PUZZLE)) {
      aPageButton->mVisible = false;
    }
  }

  for (int aChallengeMode = 0; aChallengeMode < NUM_CHALLENGE_MODES; aChallengeMode++) {
    mChallengeButtons[aChallengeMode] = std::make_unique<ButtonWidget>(ChallengeScreen::CHALLENGE_SCREEN_MODE + aChallengeMode, this);
    ButtonWidget *aChallengeButton = mChallengeButtons[aChallengeMode].get();
    aChallengeButton->mDoFinger = true;
    aChallengeButton->mFrameNoDraw = true;
    if (AccomplishmentsNeeded(aChallengeMode) != 0) {
      aChallengeButton->mDoFinger = false;
      aChallengeButton->mDisabled = true;
    }
  }

  mToolTip = std::make_unique<ToolTipWidget>();
  mToolTip->mCenter = true;
  mToolTip->mVisible = false;
  UpdateButtons();

  mApp->mMusic->MakeSureMusicIsPlaying(MusicTune::MUSIC_TUNE_CHOOSE_YOUR_SEEDS);

  if (mPageIndex == ChallengePage::CHALLENGE_PAGE_SURVIVAL && mApp->mPlayerInfo->mHasNewSurvival) {
    SetUnlockChallengeIndex(mPageIndex, false);
    mApp->mPlayerInfo->mHasNewSurvival = false;
  } else if (mPageIndex == ChallengePage::CHALLENGE_PAGE_CHALLENGE && mApp->mPlayerInfo->mHasNewMiniGame) {
    SetUnlockChallengeIndex(mPageIndex, false);
    mApp->mPlayerInfo->mHasNewMiniGame = false;
  } else if (mPageIndex == ChallengePage::CHALLENGE_PAGE_PUZZLE) {
    if (mApp->mPlayerInfo->mHasNewScaryPotter) {
      SetUnlockChallengeIndex(mPageIndex, false);
      mApp->mPlayerInfo->mHasNewScaryPotter = false;
    } else if (mApp->mPlayerInfo->mHasNewIZombie) {
      SetUnlockChallengeIndex(mPageIndex, true);
      mApp->mPlayerInfo->mHasNewIZombie = false;
    }
  }

  if (mUnlockChallengeIndex >= 0) {
    ScrollToChallenge(mUnlockChallengeIndex);
  }
}

ChallengeScreen::~ChallengeScreen() = default;

ChallengeDefinition &GetChallengeDefinition(int theChallengeMode) {
  TOD_ASSERT(theChallengeMode >= 0 && theChallengeMode < NUM_CHALLENGE_MODES);
  if (theChallengeMode < 0 || theChallengeMode >= NUM_CHALLENGE_MODES) {
    return gChallengeDefs[0];
  }

  ChallengeDefinition const &aDef = gChallengeDefs[theChallengeMode];
  TOD_ASSERT(static_cast<int>(aDef.mChallengeMode) == theChallengeMode + static_cast<int>(GameMode::GAMEMODE_SURVIVAL_NORMAL_STAGE_1));

  return gChallengeDefs[theChallengeMode];
}

bool ChallengeScreen::IsScaryPotterLevel(GameMode theGameMode) {
  return HasFlag(GetGameModeDefinition(theGameMode).mTraits, GameModeTraits::SCARY_POTTER);
}

bool ChallengeScreen::IsIZombieLevel(GameMode theGameMode) {
  return HasFlag(GetGameModeDefinition(theGameMode).mTraits, GameModeTraits::I_ZOMBIE);
}

void ChallengeScreen::SetUnlockChallengeIndex(ChallengePage thePage, bool theIsIZombie) {
  mUnlockState = UnlockingState::UNLOCK_SHAKING;
  mUnlockStateCounter = 100;
  mUnlockChallengeIndex = 0;
  for (int aChallengeMode = 0; aChallengeMode < NUM_CHALLENGE_MODES; aChallengeMode++) {
    ChallengeDefinition const &aDef = GetChallengeDefinition(aChallengeMode);
    if ((aDef.mPage == thePage) && (thePage != ChallengePage::CHALLENGE_PAGE_PUZZLE || (!theIsIZombie && IsScaryPotterLevel(aDef.mChallengeMode)) || (theIsIZombie && IsIZombieLevel(aDef.mChallengeMode))) && (AccomplishmentsNeeded(aChallengeMode) <= 0))

    {
      mUnlockChallengeIndex = aChallengeMode;
    }
  }
}

int ChallengeScreen::MoreTrophiesNeeded(int theChallengeIndex) {
  ChallengeDefinition const &aDef = GetChallengeDefinition(theChallengeIndex);
  if (aDef.mPage == ChallengePage::CHALLENGE_PAGE_PUZZLE) {
    if (IsScaryPotterLevel(aDef.mChallengeMode)) {
      return PuzzleTrophiesNeeded(aDef.mChallengeMode, GameMode::GAMEMODE_SCARY_POTTER_1,
                                  GameMode::GAMEMODE_SCARY_POTTER_4, IsScaryPotterLevel);
    }
    if (IsIZombieLevel(aDef.mChallengeMode)) {
      return PuzzleTrophiesNeeded(aDef.mChallengeMode, GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_1,
                                  GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_4, IsIZombieLevel);
    }
    return 0;
  }

  const int anIndex = aDef.mRow * 5 + aDef.mCol;
  const bool aHasAdventureLock = aDef.mPage == ChallengePage::CHALLENGE_PAGE_CHALLENGE ||
                                 aDef.mPage == ChallengePage::CHALLENGE_PAGE_SURVIVAL;
  if (aHasAdventureLock && !mApp->HasFinishedAdventure()) {
    if (anIndex < 3) {
      return 0;
    }
    return anIndex == 3 ? 1 : 2;
  }
  if (aDef.mPage == ChallengePage::CHALLENGE_PAGE_LIMBO) {
    return 0;
  }
  int aNumTrophies = mApp->GetNumTrophies(aDef.mPage);
  if (LawnApp::IsSurvivalEndless(aDef.mChallengeMode)) {
    return 10 - aNumTrophies;
  }
  if (aHasAdventureLock) {
    aNumTrophies += 3;
  } else {
    TOD_ASSERT(false);
  }
  return std::max(0, anIndex - aNumTrophies + 1);
}

int ChallengeScreen::PuzzleTrophiesNeeded(GameMode theMode, GameMode theFirstMode, GameMode theFourthMode,
                                          bool (*theIsPuzzle)(GameMode)) const {
  int aLevelsCompleted = 0;
  for (const ChallengeDefinition &aDef : gChallengeDefs) {
    if (theIsPuzzle(aDef.mChallengeMode) && mApp->HasBeatenChallenge(aDef.mChallengeMode)) {
      ++aLevelsCompleted;
    }
  }
  if (theMode >= theFourthMode && !mApp->HasFinishedAdventure() && aLevelsCompleted >= 3) {
    return theMode == theFourthMode ? 1 : 2;
  }
  return ClampInt(static_cast<int>(theMode) - static_cast<int>(theFirstMode) - aLevelsCompleted, 0, 9);
}

bool ChallengeScreen::ShowPageButtons() const {
  return mApp->mTodCheatKeys && mPageIndex != ChallengePage::CHALLENGE_PAGE_SURVIVAL && mPageIndex != ChallengePage::CHALLENGE_PAGE_PUZZLE;
}

bool ChallengeScreen::IsScrollablePage() const {
  return mScrollbar && !mScrollbar->mDisabled;
}

int ChallengeScreen::GetScrollY() const {
  return IsScrollablePage() ? static_cast<int>(mScrollbar->GetValue()) : 0;
}

int ChallengeScreen::GetContentHeight() const {
  int aMaxRow = -1;
  for (int aChallengeMode = 0; aChallengeMode < NUM_CHALLENGE_MODES; aChallengeMode++) {
    ChallengeDefinition const &aDef = GetChallengeDefinition(aChallengeMode);
    if (aDef.mPage == mPageIndex) {
      aMaxRow = std::max(aMaxRow, aDef.mRow);
    }
  }
  if (aMaxRow < 0) {
    return 0;
  }

  if (IsStandardGridPage(mPageIndex)) {
    return STANDARD_TOP_PAD + aMaxRow * STANDARD_ROW_STRIDE + CARD_FRAME_HEIGHT - CARD_FRAME_TOP_OFFSET + STANDARD_BOTTOM_PAD;
  }
  return (SURVIVAL_TOP_OFFSET - GRID_TOP) + aMaxRow * SURVIVAL_ROW_STRIDE + CARD_FRAME_HEIGHT - CARD_FRAME_TOP_OFFSET +
         STANDARD_BOTTOM_PAD;
}

Point ChallengeScreen::GetButtonPos(int theChallengeIndex) const {
  ChallengeDefinition const &aChlDef = GetChallengeDefinition(theChallengeIndex);
  int const aColStart = IsScrollablePage() ? SCROLLABLE_COL_START_X : DEFAULT_COL_START_X;
  int const aColStride = IsScrollablePage() ? SCROLLABLE_COL_STRIDE : DEFAULT_COL_STRIDE;
  int const aPosX = aColStart + aChlDef.mCol * aColStride;
  int const aBaseY = IsStandardGridPage(aChlDef.mPage)
                         ? (GRID_TOP + STANDARD_TOP_PAD + aChlDef.mRow * STANDARD_ROW_STRIDE)
                         : (SURVIVAL_TOP_OFFSET + aChlDef.mRow * SURVIVAL_ROW_STRIDE);
  return {aPosX, aBaseY - GetScrollY()};
}

void ChallengeScreen::UpdateScrollbarRange() {
  int const aContentHeight = GetContentHeight();
  float const aMaxScroll = static_cast<float>(std::max(0, aContentHeight - GRID_VIEWPORT_HEIGHT));
  mScrollbar->SetMaxValue(aMaxScroll);
  mScrollbar->SetValue(0.0f);
  mScrollbar->mDisabled = aMaxScroll <= 0.0f;
  mScrollbar->mVisible = !mScrollbar->mDisabled;
  mScrollbar->mSliderHeightPercent =
      aContentHeight > 0
          ? std::clamp(static_cast<float>(GRID_VIEWPORT_HEIGHT) / static_cast<float>(aContentHeight), 0.15f, 1.0f)
          : 1.0f;
  mScrollbar->Resize(SCROLLBAR_X, GRID_TOP + SCROLLBAR_PAD_Y, SCROLLBAR_WIDTH,
                     GRID_VIEWPORT_HEIGHT - SCROLLBAR_PAD_Y * 2);
  mScrollbar->mAllowedMouseZone = GRID_VIEWPORT;
  mLastScrollY = GetScrollY();
}

void ChallengeScreen::UpdateButtonPositions() {
  for (int aChallengeMode = 0; aChallengeMode < NUM_CHALLENGE_MODES; aChallengeMode++) {
    ChallengeDefinition const &aDef = GetChallengeDefinition(aChallengeMode);
    ButtonWidget *aButton = mChallengeButtons[aChallengeMode].get();
    if (aDef.mPage != mPageIndex) {
      aButton->mVisible = false;
      continue;
    }

    Point const aPos = GetButtonPos(aChallengeMode);
    Rect const aButtonRect(aPos.mX, aPos.mY, BUTTON_WIDTH, BUTTON_HEIGHT);
    Rect const aClipped = aButtonRect.Intersection(GRID_VIEWPORT);
    if (aClipped.mWidth <= 0 || aClipped.mHeight <= 0) {
      aButton->mVisible = false;
    } else {
      aButton->mVisible = true;
      aButton->Resize(aClipped.mX, aClipped.mY, aClipped.mWidth, aClipped.mHeight);
    }
  }
  mLastScrollY = GetScrollY();
}

void ChallengeScreen::ScrollToChallenge(int theChallengeIndex) {
  if (!IsScrollablePage() || theChallengeIndex < 0 || theChallengeIndex >= NUM_CHALLENGE_MODES) {
    return;
  }

  ChallengeDefinition const &aDef = GetChallengeDefinition(theChallengeIndex);
  if (aDef.mPage != mPageIndex) {
    return;
  }

  int const aTopY = IsStandardGridPage(aDef.mPage)
                        ? (STANDARD_TOP_PAD + aDef.mRow * STANDARD_ROW_STRIDE - CARD_FRAME_TOP_OFFSET)
                        : (SURVIVAL_TOP_OFFSET - GRID_TOP + aDef.mRow * SURVIVAL_ROW_STRIDE - CARD_FRAME_TOP_OFFSET);
  int const aBottomY = aTopY + CARD_FRAME_HEIGHT + STANDARD_BOTTOM_PAD;
  float aScrollY = mScrollbar->GetValue();
  if (static_cast<float>(aTopY) < aScrollY) {
    aScrollY = static_cast<float>(aTopY);
  } else if (static_cast<float>(aBottomY) > aScrollY + static_cast<float>(GRID_VIEWPORT_HEIGHT)) {
    aScrollY = static_cast<float>(aBottomY - GRID_VIEWPORT_HEIGHT);
  }
  mScrollbar->SetValue(aScrollY);
  UpdateButtonPositions();
}

void ChallengeScreen::UpdateButtons() {
  UpdateScrollbarRange();
  UpdateButtonPositions();
  for (int aPage = 0; aPage < static_cast<int>(ChallengePage::MAX_CHALLANGE_PAGES); aPage++) {
    ButtonWidget *aPageButton = mPageButton[aPage].get();
    if (aPage == static_cast<int>(mPageIndex)) {
      aPageButton->mColors[ButtonWidget::COLOR_LABEL] = Color(64, 64, 64);
      aPageButton->mDisabled = true;
    } else {
      aPageButton->mColors[ButtonWidget::COLOR_LABEL] = Color(255, 240, 0);
      aPageButton->mDisabled = false;
    }
  }
}

void ChallengeScreen::RefreshFromProfile() {
  for (int aChallengeMode = 0; aChallengeMode < NUM_CHALLENGE_MODES; aChallengeMode++) {
    ButtonWidget *aChallengeButton = mChallengeButtons[aChallengeMode].get();
    bool const aLocked = AccomplishmentsNeeded(aChallengeMode) != 0;
    aChallengeButton->mDoFinger = !aLocked;
    aChallengeButton->mDisabled = aLocked;
  }
  if (mUnlockChallengeIndex >= 0 &&
      (mCheatEnableChallenges || mApp->HasBeatenChallenge(GetChallengeDefinition(mUnlockChallengeIndex).mChallengeMode))) {
    mUnlockState = UnlockingState::UNLOCK_OFF;
    mUnlockStateCounter = 0;
    mUnlockChallengeIndex = -1;
  }
  UpdateButtonPositions();
  MarkDirty();
}

int ChallengeScreen::AccomplishmentsNeeded(int theChallengeIndex) {
  int aTrophiesNeeded = MoreTrophiesNeeded(theChallengeIndex);
  GameMode const aGameMode = GetChallengeDefinition(theChallengeIndex).mChallengeMode;
  if (LawnApp::IsSurvivalEndless(aGameMode) && aTrophiesNeeded <= 3 &&
      mApp->GetNumTrophies(ChallengePage::CHALLENGE_PAGE_SURVIVAL) < 10 && mApp->HasFinishedAdventure()) {
    aTrophiesNeeded = 1;
  }
  return mCheatEnableChallenges ? 0 : aTrophiesNeeded;
}

void ChallengeScreen::DrawButton(Graphics *g, int theChallengeIndex) {
  if (GetChallengeDefinition(theChallengeIndex).mPage != mPageIndex) {
    return;
  }

  Point const aPos = GetButtonPos(theChallengeIndex);
  int aPosX = aPos.mX;
  int aPosY = aPos.mY;
  if (aPosY + CARD_FRAME_HEIGHT - CARD_FRAME_TOP_OFFSET <= GRID_TOP || aPosY - CARD_FRAME_TOP_OFFSET >= GRID_BOTTOM) {
    return;
  }

  ButtonWidget const *aChallengeButton = mChallengeButtons[theChallengeIndex].get();
  if (aChallengeButton->mIsDown) {
    aPosX++;
    aPosY++;
  }

  if (AccomplishmentsNeeded(theChallengeIndex) > 1) {
    g->DrawImage(Sexy::IMAGE_CHALLENGE_BLANK, aPosX, aPosY);
    return;
  }

  DrawThumbnail(g, theChallengeIndex, aPosX, aPosY);

  bool const aHighLight = aChallengeButton->mIsOver && theChallengeIndex != mUnlockChallengeIndex;
  g->DrawImage(aHighLight ? Sexy::IMAGE_CHALLENGE_WINDOW_HIGHLIGHT : Sexy::IMAGE_CHALLENGE_WINDOW, aPosX - 6,
               aPosY - 2);

  Color const aTextColor = aHighLight ? Color(250, 40, 40) : Color(42, 42, 90);
  DrawName(g, theChallengeIndex, aPosX, aPosY, aTextColor);
  DrawStatus(g, theChallengeIndex, aPosX, aPosY);
}

void ChallengeScreen::DrawThumbnail(Graphics *g, int theChallengeIndex, int theX, int theY) {
  if (mChallengeButtons[theChallengeIndex]->mDisabled) {
    g->SetColor(Color(92, 92, 92));
    g->SetColorizeImages(true);
  }
  if (theChallengeIndex == mUnlockChallengeIndex) {
    if (mUnlockState == UnlockingState::UNLOCK_SHAKING) {
      g->SetColor(Color(92, 92, 92));
    } else if (mUnlockState == UnlockingState::UNLOCK_FADING) {
      int const aColor = TodAnimateCurve(50, 25, mUnlockStateCounter, 92, 255, TodCurves::CURVE_LINEAR);
      g->SetColor(Color(aColor, aColor, aColor));
    }
    g->SetColorizeImages(true);
  }

  Image *aThumbnails = mPageIndex == ChallengePage::CHALLENGE_PAGE_SURVIVAL ? Sexy::IMAGE_SURVIVAL_THUMBNAILS : Sexy::IMAGE_CHALLENGE_THUMBNAILS;
  g->DrawImageCel(aThumbnails, theX + 13, theY + 4, GetChallengeDefinition(theChallengeIndex).mChallengeIconIndex);
  g->SetColorizeImages(false);
}

void ChallengeScreen::DrawName(Graphics *g, int theChallengeIndex, int theX, int theY, const Color &theColor) {
  ButtonWidget const *aChallengeButton = mChallengeButtons[theChallengeIndex].get();
  std::string aName = TodStringTranslate(GetChallengeDefinition(theChallengeIndex).mChallengeName);
  if (aChallengeButton->mDisabled ||
      (theChallengeIndex == mUnlockChallengeIndex && mUnlockState == UnlockingState::UNLOCK_SHAKING)) {
    aName = "?";
  }

  const auto aNameLen = static_cast<int>(aName.size());
  if (aNameLen < 13) {
    TodDrawString(g, aName, theX + 52, theY + 96, Sexy::FONT_BRIANNETOD12, theColor, DrawStringJustification::DS_ALIGN_CENTER);
    return;
  }

  int const aHalfPos =
      (mPageIndex == ChallengePage::CHALLENGE_PAGE_SURVIVAL && !aChallengeButton->mDisabled) ? 7 : (aNameLen / 2 - 1);
  size_t aSpacePos = aName.find(' ', aHalfPos);

  if (aSpacePos == std::string::npos) {
    aSpacePos = aName.find(' ');
  }

  auto const aTopStr = aName.substr(0, aSpacePos);
  auto const aBotStr = aName.substr(aSpacePos + 1);
  if (aBotStr.empty()) {
    TodDrawString(g, aName, theX + 52, theY + 96, Sexy::FONT_BRIANNETOD12, theColor, DrawStringJustification::DS_ALIGN_CENTER);
    return;
  }

  TodDrawString(g, aTopStr, theX + 52, theY + 88, Sexy::FONT_BRIANNETOD12, theColor,
                DrawStringJustification::DS_ALIGN_CENTER);
  TodDrawString(g, aBotStr, theX + 52, theY + 102, Sexy::FONT_BRIANNETOD12, theColor,
                DrawStringJustification::DS_ALIGN_CENTER);
}

void ChallengeScreen::DrawStatus(Graphics *g, int theChallengeIndex, int theX, int theY) {
  int const aRecord = mApp->mPlayerInfo->mChallengeRecords[theChallengeIndex];
  if (theChallengeIndex == mUnlockChallengeIndex) {
    DrawUnlockingLock(g, theX, theY);
  } else if (aRecord > 0) {
    DrawRecord(g, GetChallengeDefinition(theChallengeIndex).mChallengeMode, aRecord, theX, theY);
  } else if (mChallengeButtons[theChallengeIndex]->mDisabled) {
    TodDrawImageScaledF(g, Sexy::IMAGE_LOCK, theX + 24, theY + 9, 0.7f, 0.7f);
  }
}

void ChallengeScreen::DrawUnlockingLock(Graphics *g, int theX, int theY) const {
  Image *aLockImage = Sexy::IMAGE_LOCK;
  if (mUnlockState == UnlockingState::UNLOCK_FADING) {
    aLockImage = Sexy::IMAGE_LOCK_OPEN;
    g->SetColor(
        Color(255, 255, 255, TodAnimateCurve(25, 0, mUnlockStateCounter, 255, 0, TodCurves::CURVE_LINEAR)));
    g->SetColorizeImages(true);
  }
  TodDrawImageScaledF(g, aLockImage, theX + 24 + mLockShakeX, theY + 9 + mLockShakeY, 0.7f, 0.7f);
  g->SetColorizeImages(false);
}

void ChallengeScreen::DrawRecord(Graphics *g, GameMode theGameMode, int theRecord, int theX, int theY) const {
  if (mApp->HasBeatenChallenge(theGameMode)) {
    g->DrawImage(Sexy::IMAGE_MINIGAME_TROPHY, theX - 6, theY - 2);
  } else if (LawnApp::IsEndlessScaryPotter(theGameMode) || LawnApp::IsEndlessIZombie(theGameMode)) {
    std::string const aAchievement = TodReplaceNumberString("[LONGEST_STREAK]", "{STREAK}", theRecord);
    Rect const aRect(theX, theY + 15, 96, 200);
    TodDrawStringWrapped(g, aAchievement, aRect, Sexy::FONT_CONTINUUMBOLD14OUTLINE, Color::WHITE,
                         DrawStringJustification::DS_ALIGN_CENTER);
    TodDrawStringWrapped(g, aAchievement, aRect, Sexy::FONT_CONTINUUMBOLD14, Color(255, 0, 0),
                         DrawStringJustification::DS_ALIGN_CENTER);
  } else if (LawnApp::IsSurvivalEndless(theGameMode)) {
    std::string const aAchievement = LawnApp::Pluralize(theRecord, "[ONE_FLAG]", "[COUNT_FLAGS]");
    TodDrawString(g, aAchievement, theX + 48, theY + 48, Sexy::FONT_CONTINUUMBOLD14OUTLINE,
                  Color::WHITE, DrawStringJustification::DS_ALIGN_CENTER);
    TodDrawString(g, aAchievement, theX + 48, theY + 48, Sexy::FONT_CONTINUUMBOLD14, Color(255, 0, 0),
                  DrawStringJustification::DS_ALIGN_CENTER);
  }
}

void ChallengeScreen::Draw(Graphics *g) {
  mApp->DrawBackground(g, Sexy::IMAGE_CHALLENGE_BACKGROUND);

  const char *aTitle = "[PICK_CHALLENGE]";
  int aTrophiesTotal = 0;
  switch (mPageIndex) {
  case ChallengePage::CHALLENGE_PAGE_SURVIVAL:
    aTitle = "[PICK_AREA]";
    aTrophiesTotal = LawnApp::GetTotalTrophies(ChallengePage::CHALLENGE_PAGE_SURVIVAL);
    break;
  case ChallengePage::CHALLENGE_PAGE_PUZZLE:
    aTitle = "[SCARY_POTTER]";
    aTrophiesTotal = LawnApp::GetTotalTrophies(ChallengePage::CHALLENGE_PAGE_PUZZLE);
    break;
  case ChallengePage::CHALLENGE_PAGE_CHALLENGE:
    aTrophiesTotal = LawnApp::GetTotalTrophies(ChallengePage::CHALLENGE_PAGE_CHALLENGE);
    break;
  default:
    break;
  }
  TodDrawString(g, aTitle, 400, 58, FONT_HOUSEOFTERROR28, Color(220, 220, 220), DrawStringJustification::DS_ALIGN_CENTER);

  const int aTrophiesGot = mApp->GetNumTrophies(mPageIndex);
  if (aTrophiesTotal > 0) {
    std::string const aTrophyString = StrFormat(TodStringTranslate("[NUMBER_OF_TROPHIES]").c_str(), aTrophiesGot, aTrophiesTotal);
    TodDrawString(g, aTrophyString, 739, 73, Sexy::FONT_DWARVENTODCRAFT15, Color(255, 240, 0), DrawStringJustification::DS_ALIGN_CENTER);
  }
  TodDrawImageScaledF(g, Sexy::IMAGE_TROPHY, 718, 26, 0.5f, 0.5f);

  Graphics aGridG(*g);
  aGridG.ClipRect(GRID_VIEWPORT);
  for (int aChallengeMode = 0; aChallengeMode < NUM_CHALLENGE_MODES; aChallengeMode++) {
    DrawButton(&aGridG, aChallengeMode);
  }

  mToolTip->Draw(g);
}

void ChallengeScreen::Update() {
  Widget::Update();
  if (GetScrollY() != mLastScrollY) {
    UpdateButtonPositions();
    if (mApp->mWidgetManager && !mScrollbar->IsThumbDown()) {
      mApp->mWidgetManager->RehupMouse();
    }
  }
  UpdateToolTip();

  if (mUnlockStateCounter > 0) {
    mUnlockStateCounter--;
  }
  if (mUnlockState == UnlockingState::UNLOCK_SHAKING) {
    if (mUnlockStateCounter == 0) {
      mApp->PlayFoley(FoleyType::FOLEY_PAPER);
      mUnlockState = UnlockingState::UNLOCK_FADING;
      mUnlockStateCounter = 50;
      mLockShakeX = 0;
      mLockShakeY = 0;
    } else {
      mLockShakeX = RandRangeFloat(-2, 2);
      mLockShakeY = RandRangeFloat(-2, 2);
    }
  } else if (mUnlockState == UnlockingState::UNLOCK_FADING && mUnlockStateCounter == 0) {
    mUnlockState = UnlockingState::UNLOCK_OFF;
    mUnlockStateCounter = 0;
    mUnlockChallengeIndex = -1;
  }

  MarkDirty();
}

void ChallengeScreen::AddedToManager(WidgetManager *theWidgetManager) {
  Widget::AddedToManager(theWidgetManager);
  AddWidget(mBackButton.get());
  for (auto const &aButton : mPageButton) {
    AddWidget(aButton.get());
  }
  for (auto const &aButton : mChallengeButtons) {
    AddWidget(aButton.get());
  }
  AddWidget(mScrollbar.get());
}

void ChallengeScreen::RemovedFromManager(WidgetManager *theWidgetManager) {
  Widget::RemovedFromManager(theWidgetManager);
  RemoveWidget(mBackButton.get());
  for (auto const &aButton : mPageButton) {
    RemoveWidget(aButton.get());
  }
  for (auto const &aButton : mChallengeButtons) {
    RemoveWidget(aButton.get());
  }
  RemoveWidget(mScrollbar.get());
}

void ChallengeScreen::MouseWheel(int theDelta) {
  Widget::MouseWheel(theDelta);
  if (!IsScrollablePage()) {
    return;
  }
  mScrollbar->SetValue(mScrollbar->GetValue() - static_cast<float>(theDelta) * SCROLL_STEP);
  UpdateButtonPositions();
  if (mApp->mWidgetManager) {
    mApp->mWidgetManager->RehupMouse();
  }
  MarkDirty();
}

void ChallengeScreen::KeyDown(KeyCode theKey) {
  Widget::KeyDown(theKey);
  if (!IsScrollablePage()) {
    return;
  }

  float aDelta = 0.0f;
  switch (theKey) {
  case KeyCode::KEYCODE_UP:
    aDelta = -SCROLL_STEP;
    break;
  case KeyCode::KEYCODE_DOWN:
    aDelta = SCROLL_STEP;
    break;
  case KeyCode::KEYCODE_PAGEUP:
    aDelta = -static_cast<float>(GRID_VIEWPORT_HEIGHT) * 0.8f;
    break;
  case KeyCode::KEYCODE_PAGEDOWN:
    aDelta = static_cast<float>(GRID_VIEWPORT_HEIGHT) * 0.8f;
    break;
  case KeyCode::KEYCODE_HOME:
    aDelta = -mScrollbar->GetValue();
    break;
  case KeyCode::KEYCODE_END:
    aDelta = mScrollbar->mMaxValue - mScrollbar->GetValue();
    break;
  default:
    return;
  }

  mScrollbar->SetValue(mScrollbar->GetValue() + aDelta);
  UpdateButtonPositions();
  if (mApp->mWidgetManager) {
    mApp->mWidgetManager->RehupMouse();
  }
  MarkDirty();
}

void ChallengeScreen::ButtonPress(int /*theId*/) {
  mApp->PlaySample(Sexy::SOUND_BUTTONCLICK);
}

void ChallengeScreen::ButtonDepress(int theId) {
  if (theId == ChallengeScreen::CHALLENGE_SCREEN_BACK) {
    mApp->KillChallengeScreen();
    mApp->DoBackToMain();
  }

  int const aChallengeMode = theId - ChallengeScreen::CHALLENGE_SCREEN_MODE;
  if (aChallengeMode >= 0 && aChallengeMode < NUM_CHALLENGE_MODES) {
    mApp->KillChallengeScreen();
    mApp->PreNewGame(static_cast<GameMode>(aChallengeMode + 1), true);
  }

  int const aPageIndex = theId - ChallengeScreen::CHALLENGE_SCREEN_PAGE;
  if (aPageIndex >= 0 && aPageIndex < 4) {
    mPageIndex = static_cast<ChallengePage>(aPageIndex);
    UpdateButtons();
  }
}

void ChallengeScreen::UpdateToolTip() {
  if (!mApp->mWidgetManager->mMouseIn || !mApp->mActive ||
      !GRID_VIEWPORT.Contains(mApp->mWidgetManager->mLastMouseX, mApp->mWidgetManager->mLastMouseY)) {
    mToolTip->mVisible = false;
    return;
  }

  for (int aChallengeMode = 0; aChallengeMode < NUM_CHALLENGE_MODES; aChallengeMode++) {
    ChallengeDefinition const &aDef = GetChallengeDefinition(aChallengeMode);
    ButtonWidget *aChallengeButton = mChallengeButtons[aChallengeMode].get();
    if (aChallengeButton->mVisible && aChallengeButton->mDisabled &&
        aChallengeButton->Contains(mApp->mWidgetManager->mLastMouseX, mApp->mWidgetManager->mLastMouseY) &&
        AccomplishmentsNeeded(aChallengeMode) <= 1) {
      Point const aPos = GetButtonPos(aChallengeMode);
      mToolTip->mX = BUTTON_WIDTH / 2 + aPos.mX;
      mToolTip->mY = std::clamp(aPos.mY, GRID_TOP + 24, GRID_BOTTOM - 24);
      if (MoreTrophiesNeeded(aChallengeMode) > 0) {
        std::string aLabel;
        if (mPageIndex == ChallengePage::CHALLENGE_PAGE_PUZZLE) {
          if (IsScaryPotterLevel(aDef.mChallengeMode)) {
            if (!mApp->HasFinishedAdventure() && aDef.mChallengeMode == GameMode::GAMEMODE_SCARY_POTTER_4) {
              aLabel = "[FINISH_ADVENTURE_TOOLTIP]";
            } else {
              aLabel = "[ONE_MORE_SCARY_POTTER_TOOLTIP]";
            }
          } else if (IsIZombieLevel(aDef.mChallengeMode)) {
            if (!mApp->HasFinishedAdventure() && aDef.mChallengeMode == GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_4) {
              aLabel = "[FINISH_ADVENTURE_TOOLTIP]";
            } else {
              aLabel = "[ONE_MORE_IZOMBIE_TOOLTIP]";
            }
          }
        } else if (!mApp->HasFinishedAdventure()) {
          aLabel = "[FINISH_ADVENTURE_TOOLTIP]";
        } else if (LawnApp::IsSurvivalEndless(aDef.mChallengeMode)) {
          aLabel = "[10_SURVIVAL_TOOLTIP]";
        } else if (mPageIndex == ChallengePage::CHALLENGE_PAGE_SURVIVAL) {
          aLabel = "[ONE_MORE_SURVIVAL_TOOLTIP]";
        } else if (mPageIndex == ChallengePage::CHALLENGE_PAGE_CHALLENGE) {
          aLabel = "[ONE_MORE_CHALLENGE_TOOLTIP]";
        } else {
          continue;
        }

        mToolTip->SetLabel(aLabel);
        mToolTip->mVisible = true;
        return;
      }
    }
  }

  mToolTip->mVisible = false;
}
