#include "Widget/AwardScreen.hpp"

#include <array>
#include <memory>
#include <string>
#include <variant>

#include "Common/ConstEnums.hpp"
#include "Common/GameConstants.hpp"
#include "Common/Resources.hpp"
#include "Gameplay/AdventureLevels.hpp"
#include "Gameplay/Board.hpp"
#include "Gameplay/ZenGarden.hpp"
#include "LawnApp.hpp"
#include "Objects/Plant.hpp"
#include "Objects/PlantType.hpp"
#include "Objects/SeedPacket.hpp"
#include "Save/PlayerInfo.hpp"
#include "SexyAppFramework/Color.hpp"
#include "SexyAppFramework/Common.hpp"
#include "SexyAppFramework/Font.hpp"
#include "SexyAppFramework/Rect.hpp"
#include "SexyAppFramework/SexyAppBase.hpp"
#include "SexyAppFramework/Widget.hpp"
#include "System/Achievements.hpp"
#include "System/Music.hpp"
#include "TodLib/TodCommon.hpp"
#include "TodLib/TodFoley.hpp"
#include "TodLib/TodStringFile.hpp"
#include "Widget/AlmanacDialog.hpp"
#include "Widget/GameButton.hpp"
#include "Widget/StoreScreen.hpp"

using namespace Sexy;

namespace {

// Achievement list layout: one entry (icon + text) per achievement, inside the scrollable view.
constexpr int ACHIEVEMENT_VIEW_TOP = 90;
constexpr int ACHIEVEMENT_VIEW_HEIGHT = 420;
constexpr int ACHIEVEMENT_ROW_HEIGHT = 100;
constexpr int ACHIEVEMENT_ENTRY_HEIGHT = 92;
constexpr int ACHIEVEMENT_ENTRY_X = 90;
constexpr int ACHIEVEMENT_ENTRY_WIDTH = 620;
constexpr int ACHIEVEMENT_ENTRY_PADDING = 15;
constexpr int ACHIEVEMENT_ICON_SIZE = 70;
constexpr int ACHIEVEMENT_ICON_TEXT_GAP = 20;
constexpr int ACHIEVEMENT_TEXT_X = ACHIEVEMENT_ENTRY_X + ACHIEVEMENT_ENTRY_PADDING + ACHIEVEMENT_ICON_SIZE + ACHIEVEMENT_ICON_TEXT_GAP;
constexpr int ACHIEVEMENT_TEXT_WIDTH = ACHIEVEMENT_ENTRY_X + ACHIEVEMENT_ENTRY_WIDTH - ACHIEVEMENT_ENTRY_PADDING - ACHIEVEMENT_TEXT_X;

// What the level before the current one gave
const LevelAward &GetLastAward(const LawnApp &theApp) {
  return GetAdventureLevel(theApp.mPlayerInfo->GetLevel() - 1).mAward;
}

// The position is for an image as wide as the original.
void DrawMagnifiedLawn(Graphics *g, Image *theImage, int theX, int theY) {
  g->DrawImage(theImage, theX - (theImage->mWidth - BACKDROP_WIDTH), theY, theImage->mWidth * 2, theImage->mHeight * 2);
}

void DrawFoundNote(Graphics *g, const ZombieNote &theNote) {
  DrawMagnifiedLawn(g, *theNote.mBackground, -700, -300);
  g->DrawImage(Sexy::IMAGE_ZOMBIE_NOTE, 80, 80);
  g->DrawImage(*theNote.mNote, theNote.mNoteX, theNote.mNoteY);
  TodDrawString(g, "[FOUND_NOTE]", BOARD_WIDTH / 2, 70, Sexy::FONT_DWARVENTODCRAFT24,
                Color(255, 200, 0, 255), DrawStringJustification::DS_ALIGN_CENTER);
}

std::unique_ptr<GameButton> MakeStoneButton(int theId, int theX, int theY) {
  std::unique_ptr<GameButton> aButton = std::make_unique<GameButton>(theId);
  aButton->mButtonImage = Sexy::IMAGE_SEEDCHOOSER_BUTTON;
  aButton->mOverImage = nullptr;
  aButton->mDownImage = nullptr;
  aButton->mDisabledImage = Sexy::IMAGE_SEEDCHOOSER_BUTTON_DISABLED;
  aButton->mOverOverlayImage = Sexy::IMAGE_SEEDCHOOSER_BUTTON_GLOW;
  aButton->SetFont(Sexy::FONT_DWARVENTODCRAFT15);
  aButton->mColors[ButtonWidget::COLOR_LABEL] = Color(213, 159, 43);
  aButton->mColors[ButtonWidget::COLOR_LABEL_HILITE] = Color(213, 159, 43);
  aButton->Resize(theX, theY, 156, 42);
  aButton->mTextOffsetY = -1;
  return aButton;
}

} // namespace

AwardScreen::AwardScreen(LawnApp *theApp, AwardType theAwardType)
    : mApp(theApp), mAwardType(theAwardType), mHasAchievementsToShow(theApp->mAchievements->HasUnshownAchievements()) {
  mClip = false;
  if (theAwardType == AwardType::AWARD_HELP_ZOMBIENOTE || theAwardType == AwardType::AWARD_CREDITS_ZOMBIENOTE) {
    mHasAchievementsToShow = false;
  }
  TodLoadResources("DelayLoad_AwardScreen");
  if (mHasAchievementsToShow) {
    TodLoadResources("DelayLoad_ChallengeScreen");
    CollectAchievements();
    if (!mAchievementItems.empty()) {
      LayOutAchievements();
    }
  }

  LoadNoteResources();
  CreateButtons();
  SetUpButtons();

  if (IsPaperNote()) {
    mApp->mMusic->StopAllMusic();
    mStartButton->mY += 20;
    mApp->PlayFoley(FoleyType::FOLEY_PAPER);
  } else {
    mApp->mMusic->MakeSureMusicIsPlaying(MusicTune::MUSIC_TUNE_ZEN_GARDEN);
  }

  if (mApp->EarnedGoldTrophy()) {
    mApp->mAchievements->GiveAchievement(AchievementID::ACHIEVEMENT_NOBEL_PEAS_PRIZE);
  }
}

void AwardScreen::CollectAchievements() {
  for (int i = 0; i < static_cast<int>(AchievementID::NUM_ACHIEVEMENT_TYPES); i++) {
    if (mApp->mPlayerInfo->mEarnedAchievements[i] && !mApp->mPlayerInfo->mShownAchievements[i]) {
      mApp->mPlayerInfo->mShownAchievements[i] = true;

      AchievementScreenItem aAchievementItem{};
      aAchievementItem.mAchievement = static_cast<AchievementID>(i);
      aAchievementItem.mStartAnimTime = 100 * static_cast<int>(mAchievementItems.size()) + 150;
      aAchievementItem.mEndAnimTime = aAchievementItem.mStartAnimTime + 100;
      aAchievementItem.mStartY = BOARD_HEIGHT + 80;
      aAchievementItem.mY = aAchievementItem.mStartY;
      mAchievementItems.push_back(aAchievementItem);
    }
  }
}

void AwardScreen::LayOutAchievements() {
  const int aTotalHeight = ACHIEVEMENT_ROW_HEIGHT * static_cast<int>(mAchievementItems.size()) - (ACHIEVEMENT_ROW_HEIGHT - ACHIEVEMENT_ENTRY_HEIGHT);
  bool const anIsScrolling = aTotalHeight > ACHIEVEMENT_VIEW_HEIGHT;
  int aTopY = anIsScrolling ? ACHIEVEMENT_VIEW_TOP : ACHIEVEMENT_VIEW_TOP + (ACHIEVEMENT_VIEW_HEIGHT - aTotalHeight) / 2;
  for (auto &anAchievementItem : mAchievementItems) {
    anAchievementItem.mDestY = aTopY;
    if (anIsScrolling) {
      anAchievementItem.mStartY = aTotalHeight + 100;
      anAchievementItem.mY = anAchievementItem.mStartY;
    }
    aTopY += ACHIEVEMENT_ROW_HEIGHT;
  }
  if (anIsScrolling) {
    mScrollBar = std::make_unique<LawnScrollbar>(mApp);
    mScrollBar->mAllowedMouseZone = Rect(20, ACHIEVEMENT_VIEW_TOP, 780, ACHIEVEMENT_VIEW_HEIGHT);
    mScrollBar->mThumbColor = Color(131, 69, 32);
    mScrollBar->mBaseColor = Color(233, 149, 88);
    int const aScrollableRange = aTotalHeight - ACHIEVEMENT_VIEW_HEIGHT;
    mScrollBar->mSliderHeightPercent = static_cast<float>(ACHIEVEMENT_VIEW_HEIGHT) / static_cast<float>(aTotalHeight);
    mScrollBar->SetMaxValue(aScrollableRange);
    mScrollBar->Resize(770, 90, 8, 480);
  }
}

void AwardScreen::LoadNoteResources() const {
  if (mAwardType == AwardType::AWARD_CREDITS_ZOMBIENOTE) {
    TodLoadResources("DelayLoad_Background6");
    TodLoadResources("DelayLoad_ZombieNote");
    TodLoadResources("DelayLoad_Credits");
  } else if (mAwardType == AwardType::AWARD_HELP_ZOMBIENOTE) {
    TodLoadResources("DelayLoad_Background1");
    TodLoadResources("DelayLoad_ZombieNote");
    TodLoadResources("DelayLoad_ZombieNoteHelp");
  } else if (mApp->IsAdventureMode()) {
    if (const auto *aNote = std::get_if<ZombieNote>(&GetLastAward(*mApp))) {
      TodLoadResources(aNote->mBackgroundResources);
      TodLoadResources("DelayLoad_ZombieNote");
      TodLoadResources(aNote->mNoteResources);
    }
  }
}

void AwardScreen::CreateButtons() {
  mStartButton = MakeStoneButton(AWARD_SCREEN_START, 324, 500);
  CreateMenuButton();
  mAchievementButton = MakeStoneButton(AWARD_SCREEN_START, 324, 515);
  mAchievementButton->SetLabel("[CONTINUE_BUTTON]");
  mAchievementButton->Hide();
}

void AwardScreen::CreateMenuButton() {
  mMenuButton = std::make_unique<GameButton>(AWARD_SCREEN_MENU);
  mMenuButton->SetLabel("[AWARD_MAIN_MENU_BUTTON]");
  mMenuButton->mButtonImage = Sexy::IMAGE_SEEDCHOOSER_BUTTON2;
  mMenuButton->mOverImage = Sexy::IMAGE_SEEDCHOOSER_BUTTON2_GLOW;
  mMenuButton->mDownImage = nullptr;
  mMenuButton->SetFont(Sexy::FONT_BRIANNETOD12);
  mMenuButton->mColors[ButtonWidget::COLOR_LABEL] = Color(42, 42, 90);
  mMenuButton->mColors[ButtonWidget::COLOR_LABEL_HILITE] = Color(42, 42, 90);
  mMenuButton->mParentWidget = this;
  mMenuButton->Resize(677, 16, 111, 26);
  mMenuButton->mTextOffsetY = 1;
}

void AwardScreen::SetUpButtons() {
  int const aLevel = mApp->mPlayerInfo->GetLevel();
  if (!mApp->HasFinishedAdventure() && aLevel <= 3) {
    mMenuButton->Hide();
  }

  if (mHasAchievementsToShow) {
    mStartButton->Hide();
    mMenuButton->Hide();
  }

  SetUpStartButton();
}

void AwardScreen::SetUpStartButton() {
  int const aLevel = mApp->mPlayerInfo->GetLevel();
  if (mAwardType == AwardType::AWARD_CREDITS_ZOMBIENOTE) {
    SetUpRollCreditsButton();
  } else if (mAwardType == AwardType::AWARD_HELP_ZOMBIENOTE || !mApp->IsAdventureMode()) {
    mStartButton->SetLabel("[MAIN_MENU_BUTTON]");
    mMenuButton->Hide();
  } else if (aLevel == 1) {
    mStartButton->SetLabel("[CONTINUE_BUTTON]");
    mMenuButton->Hide();
  } else if (aLevel == 15) {
    mStartButton->SetLabel("[VIEW_ALMANAC_BUTTON]");
  } else if (aLevel == 25 || aLevel == 35 || aLevel == 45) {
    mStartButton->SetLabel("[CONTINUE_BUTTON]");
  } else {
    mStartButton->SetLabel("[NEXT_LEVEL_BUTTON]");
  }
}

void AwardScreen::SetUpRollCreditsButton() {
  mStartButton->SetLabel("[ROLL_CREDITS]");
  mStartButton->mButtonImage = Sexy::IMAGE_CREDITS_PLAYBUTTON;
  mStartButton->mOverImage = nullptr;
  mStartButton->mDownImage = nullptr;
  mStartButton->mDisabledImage = nullptr;
  mStartButton->mOverOverlayImage = nullptr;
  mStartButton->SetFont(Sexy::FONT_HOUSEOFTERROR20);
  mStartButton->mColors[ButtonWidget::COLOR_LABEL] = Color(255, 255, 255);
  mStartButton->mColors[ButtonWidget::COLOR_LABEL_HILITE] = Color(213, 159, 43);
  mStartButton->Resize(325, 505, 190, 73);
  mStartButton->mTextOffsetX = 33;
  mStartButton->mTextOffsetY = -2;
  mStartButton->mButtonOffsetX = -2;
  mStartButton->mButtonOffsetY = 8;
  mStartButton->mParentWidget = this;
}

AwardScreen::~AwardScreen() = default;

bool AwardScreen::IsPaperNote() const {
  if (mAwardType == AwardType::AWARD_CREDITS_ZOMBIENOTE || mAwardType == AwardType::AWARD_HELP_ZOMBIENOTE) {
    return true;
  }

  return mApp->IsAdventureMode() && std::holds_alternative<ZombieNote>(GetLastAward(*mApp));
}

void AwardScreen::DrawBottom(Graphics *g,
                             const std::string &theTitle,
                             const std::string &theAward,
                             const std::string &theMessage) const {
  mApp->DrawBackground(g, Sexy::IMAGE_AWARDSCREEN_BACK);
  TodDrawString(g, theTitle, BOARD_WIDTH / 2, 58, Sexy::FONT_DWARVENTODCRAFT24, Color(213, 159, 43), DrawStringJustification::DS_ALIGN_CENTER);
  TodDrawString(g, theAward, BOARD_WIDTH / 2, 326, Sexy::FONT_DWARVENTODCRAFT18YELLOW, Color::WHITE, DrawStringJustification::DS_ALIGN_CENTER);
  TodDrawStringWrapped(g,
                       theMessage,
                       Rect(285, 360, 230, 90),
                       Sexy::FONT_BRIANNETOD16,
                       Color(40, 50, 90),
                       DrawStringJustification::DS_ALIGN_CENTER_VERTICAL_MIDDLE);
}

void AwardScreen::DrawAwardSeed(Graphics *g) const {
  SeedType const aSeedType = GetAdventureLevel(mApp->mPlayerInfo->GetLevel() - 1).GetAwardSeed();
  std::string const aAward = Plant::GetNameString(aSeedType, SeedType());
  std::string const aMessage = Plant::GetToolTip(aSeedType);
  DrawBottom(g, "[NEW_PLANT]", aAward, aMessage);

  g->SetScale(2, 2, 350, 129);
  DrawSeedPacket(g, 350, 129, aSeedType, SeedType(), 0, 255, true, false);
  g->SetScale(1, 1, 0, 0);
}

void AwardScreen::Draw(Graphics *g) {
  if (mHasAchievementsToShow) {
    DrawAchievements(g);
  } else {
    DrawAward(g);
    mStartButton->Draw(g);
    mMenuButton->Draw(g);
  }

  int const aFadeInAlpha = TodAnimateCurve(180, 0, mFadeInCounter, 255, 0, TodCurves::CURVE_LINEAR);
  g->SetColor(IsPaperNote() ? Color(0, 0, 0, aFadeInAlpha) : Color(255, 255, 255, aFadeInAlpha));
  g->FillRect(mApp->mScreenBounds);
}

void AwardScreen::DrawAchievements(Graphics *g) {
  mApp->DrawBackground(g, Sexy::IMAGE_CHALLENGE_BACKGROUND);
  TodDrawString(g, "[ACHIEVEMENTS_TITLE]", 400, 58, Sexy::FONT_HOUSEOFTERROR28, Color(220, 220, 220), DrawStringJustification::DS_ALIGN_CENTER);
  g->SetClipRect(Rect(20, ACHIEVEMENT_VIEW_TOP, 780, ACHIEVEMENT_VIEW_HEIGHT));

  if (mScrollBar) {
    g->Translate(0, -static_cast<int>(mScrollBar->GetValue()));
  }
  for (auto const &anAchievementItem : mAchievementItems) {
    AchievementDefinition const aDefinition = Achievements::GetAchievementDefinition(anAchievementItem.mAchievement);

    std::string const aAchievementText = TodReplaceString("[ACHIEVEMENT_EARNED]", "{ACHIEVEMENT}", TodStringTranslate(aDefinition.mName));

    int const aY = anAchievementItem.mY;

    g->DrawImage(IMAGE_ACHEESEMENTS_ICONS,
                 ACHIEVEMENT_ENTRY_X + ACHIEVEMENT_ENTRY_PADDING,
                 aY + (ACHIEVEMENT_ENTRY_HEIGHT - ACHIEVEMENT_ICON_SIZE) / 2,
                 Achievements::GetIconRect(anAchievementItem.mAchievement));

    // Long translated titles fall back to the smaller font so they stay inside the entry.
    Font *aTitleFont = FONT_DWARVENTODCRAFT18->StringWidth(aAchievementText) <= ACHIEVEMENT_TEXT_WIDTH ? FONT_DWARVENTODCRAFT18 : FONT_DWARVENTODCRAFT15;
    TodDrawString(g, aAchievementText, ACHIEVEMENT_TEXT_X, aY + 34, aTitleFont, Color(255, 220, 60), DrawStringJustification::DS_ALIGN_LEFT);
    TodDrawStringWrapped(g,
                         TodStringTranslate(aDefinition.mDescription),
                         Rect(ACHIEVEMENT_TEXT_X, aY + 42, ACHIEVEMENT_TEXT_WIDTH, ACHIEVEMENT_ENTRY_HEIGHT - 46),
                         FONT_BRIANNETOD16,
                         Color(40, 50, 90),
                         DrawStringJustification::DS_ALIGN_LEFT);
  }
  g->ClearClipRect();

  if (mScrollBar) {
    g->Translate(0, static_cast<int>(mScrollBar->GetValue()));
    g->Translate(mScrollBar->mX, mScrollBar->mY);
    mScrollBar->Draw(g);
    g->Translate(-mScrollBar->mX, -mScrollBar->mY);
  }

  mAchievementButton->Draw(g);
}

void AwardScreen::DrawAward(Graphics *g) {
  if (mAwardType == AwardType::AWARD_CREDITS_ZOMBIENOTE) {
    DrawCreditsNote(g);
  } else if (mAwardType == AwardType::AWARD_HELP_ZOMBIENOTE) {
    DrawHelpNote(g);
  } else if (mApp->IsAdventureMode()) {
    DrawAdventureAward(g);
  } else {
    DrawTrophy(g);
  }
}

void AwardScreen::DrawCreditsNote(Graphics *g) const {
  g->SetColor(Color(125, 200, 255, 255));
  g->SetColorizeImages(true);
  DrawMagnifiedLawn(g, Sexy::IMAGE_BACKGROUND6BOSS, -900, -400);
  g->SetColorizeImages(false);
  g->SetColor(Color(0, 0, 0, 64));
  g->FillRect(mApp->mScreenBounds.mX, 525, mApp->mScreenBounds.mWidth, BOARD_HEIGHT);
  g->DrawImage(Sexy::IMAGE_ZOMBIE_NOTE, 75, 60);
  g->DrawImage(Sexy::IMAGE_CREDITS_ZOMBIENOTE, 149, 103, 475, 325);
}

void AwardScreen::DrawHelpNote(Graphics *g) {
  DrawMagnifiedLawn(g, Sexy::IMAGE_BACKGROUND1, -700, -300);
  g->DrawImage(Sexy::IMAGE_ZOMBIE_NOTE, 80, 80);
  g->DrawImage(Sexy::IMAGE_ZOMBIE_NOTE_HELP, 131, 132);
}

void AwardScreen::DrawTrophy(Graphics *g) {
  if (mApp->EarnedGoldTrophy()) {
    DrawBottom(g, "[BEAT_GAME_MESSAGE1]", "[GOLD_SUNFLOWER_TROPHY]", "[BEAT_GAME_MESSAGE2]");
    TodDrawImageCelCenterScaledF(g, Sexy::IMAGE_SUNFLOWER_TROPHY, 325, 65, 1, 0, 0.7f, 0.7f);
    return;
  }

  DrawBottom(g, "[GOT_TROPHY]", "[TROPHY]", GetTrophyMessage());
  g->DrawImage(Sexy::IMAGE_TROPHY_HI_RES, BOARD_WIDTH / 2 - Sexy::IMAGE_TROPHY_HI_RES->mWidth / 2, 137);
}

const char *AwardScreen::GetTrophyMessage() const {
  if (mApp->IsSurvivalMode()) {
    int const aNumTrophies = mApp->GetNumTrophies(ChallengePage::CHALLENGE_PAGE_SURVIVAL);
    if (aNumTrophies <= 7) {
      return "[YOU_UNLOCKED_A_SURVIVAL]";
    }
    return aNumTrophies == 10 ? "[YOU_UNLOCKED_ENDLESS_SURVIVAL]" : "[EARN_MORE_TROPHIES_FOR_ENDLESS_SURVIVAL]";
  }
  if (mApp->IsScaryPotterLevel()) {
    return "[UNLOCKED_VASEBREAKER_LEVEL]";
  }
  if (mApp->IsPuzzleMode()) {
    return "[UNLOCKED_I_ZOMBIE_LEVEL]";
  }
  return mApp->GetNumTrophies(ChallengePage::CHALLENGE_PAGE_CHALLENGE) <=
                 LawnApp::GetTotalTrophies(ChallengePage::CHALLENGE_PAGE_CHALLENGE) - 3
             ? "[CHALLENGE_UNLOCKED]"
             : "[GET_MORE_TROPHIES]";
}

void AwardScreen::DrawAdventureAward(Graphics *g) const {
  if (mApp->mPlayerInfo->GetLevel() == 1 && mApp->HasFinishedAdventure()) {
    DrawBottom(g, "[WIN_MESSAGE1]", "[SILVER_SUNFLOWER_TROPHY]", "[WIN_MESSAGE2]");
    TodDrawImageCelCenterScaledF(g, Sexy::IMAGE_SUNFLOWER_TROPHY, 325, 65, 0, 0, 0.7f, 0.7f);
    return;
  }

  const auto anAward = GetLastAward(*mApp);
  if (const auto *aNote = std::get_if<ZombieNote>(&anAward)) {
    DrawFoundNote(g, *aNote);
  } else if (const auto *anItem = std::get_if<FoundItem>(&anAward)) {
    DrawBottom(g, anItem->mTitle, anItem->mName, anItem->mDescription);
    g->DrawImage(*anItem->mImage, BOARD_WIDTH / 2 - (*anItem->mImage)->mWidth / 2, anItem->mImageY);
  } else if (std::holds_alternative<SeedType>(anAward)) {
    DrawAwardSeed(g);
  }
}

void AwardScreen::Update() {
  Widget::Update();
  if (mApp->GetDialogCount() > 0) {
    return;
  }
  mStartButton->Update();
  mMenuButton->Update();
  mAchievementButton->Update();
  if (mScrollBar) {
    mScrollBar->Update();
  }
  if (mHasAchievementsToShow) {
    mAchievementTime++;

    for (auto &anAchievementItem : mAchievementItems) {
      if (mAchievementTime >= anAchievementItem.mStartAnimTime) {
        anAchievementItem.mY = TodAnimateCurve(
            anAchievementItem.mStartAnimTime, anAchievementItem.mEndAnimTime, mAchievementTime,
            anAchievementItem.mStartY, anAchievementItem.mDestY, TodCurves::CURVE_EASE_IN_OUT);
      }

      if (mAchievementItems[mAchievementItems.size() - 1].mY == mAchievementItems[mAchievementItems.size() - 1].mDestY) {
        mAchievementButton->mBtnNoDraw = false;
        mAchievementButton->mDisabled = false;
      }
    }
  }
  mApp->SetCursor(mStartButton->IsMouseOver() || mMenuButton->IsMouseOver() || mAchievementButton->IsMouseOver() ? CURSOR_HAND : CURSOR_POINTER);
  MarkDirty();
  if (mFadeInCounter > 0) {
    mFadeInCounter--;
  }
}

void AwardScreen::KeyChar(SexyChar theChar) {
  if (theChar == ' ' || theChar == '\r' || theChar == '\u001B') {
    StartButtonPressed();
  }
}

void AwardScreen::StartButtonPressed() const {
  if (mApp->GetDialog(StoreScreen::KEY)) {
    return;
  }

  if (mAwardType == AwardType::AWARD_CREDITS_ZOMBIENOTE) {
    mApp->KillAwardScreen();
    mApp->ShowCreditScreen();
  } else if (mAwardType == AwardType::AWARD_HELP_ZOMBIENOTE) {
    mApp->KillAwardScreen();
    mApp->ShowGameSelector();
  } else if (mApp->IsSurvivalMode()) {
    mApp->KillAwardScreen();
    mApp->ShowChallengeScreen(ChallengePage::CHALLENGE_PAGE_SURVIVAL);
  } else if (mApp->IsPuzzleMode()) {
    mApp->KillAwardScreen();
    mApp->ShowChallengeScreen(ChallengePage::CHALLENGE_PAGE_PUZZLE);
  } else if (mApp->IsChallengeMode()) {
    mApp->KillAwardScreen();
    mApp->ShowChallengeScreen(ChallengePage::CHALLENGE_PAGE_CHALLENGE);
  } else {
    int const aLevel = mApp->mPlayerInfo->GetLevel();
    if (aLevel == 1) {
      mApp->KillAwardScreen();
      if (mApp->HasFinishedAdventure()) {
        mApp->ShowAwardScreen(AwardType::AWARD_CREDITS_ZOMBIENOTE);
      } else {
        mApp->PreNewGame(GameMode::GAMEMODE_ADVENTURE, false);
      }
    } else {
      if (aLevel == 15) {
        mApp->DoAlmanacDialog()->WaitForResult(true);
      } else if (aLevel == 25) {
        StoreScreen *aStore = mApp->ShowStoreScreen();
        aStore->SetupForIntro(301);
        aStore->WaitForResult(true);
      } else if (aLevel == 35) {
        StoreScreen *aStore = mApp->ShowStoreScreen();
        aStore->SetupForIntro(601);
        aStore->WaitForResult(true);
      } else if (aLevel == 42) {
        StoreScreen *aStore = mApp->ShowStoreScreen();
        aStore->SetupForIntro(3100);
        aStore->WaitForResult(true);
      } else if (aLevel == 45) {
        mApp->KillAwardScreen();
        mApp->PreNewGame(GameMode::GAMEMODE_CHALLENGE_ZEN_GARDEN, false);
        mApp->mZenGarden->SetupForZenTutorial();
        return;
      }

      mApp->KillAwardScreen();
      mApp->PreNewGame(GameMode::GAMEMODE_ADVENTURE, false);
    }
  }
}
void AwardScreen::MouseWheel(int theDelta) {
  if (mScrollBar) {
    mScrollBar->MouseWheel(theDelta);
  }
}

void AwardScreen::MouseDown(int x, int y, int theClickCount) {
  if (mScrollBar) {
    mScrollBar->MouseDown(x - mScrollBar->mX, y - mScrollBar->mY, theClickCount);
  }
  if (theClickCount == 1 && (mStartButton->IsMouseOver() || mMenuButton->IsMouseOver())) {
    mApp->PlaySample(Sexy::SOUND_TAP);
  }
}

void AwardScreen::MouseUp(int x, int y, int theClickCount) {
  if (mScrollBar) {
    mScrollBar->MouseUp(x - mScrollBar->mX, y - mScrollBar->mY, theClickCount);
  }

  if (theClickCount == 1) {
    if (mStartButton->IsMouseOver()) {
      StartButtonPressed();
    }
    if (mMenuButton->IsMouseOver()) {
      mApp->KillAwardScreen();
      mApp->ShowGameSelector();
    }
    if (mAchievementButton->IsMouseOver()) {
      mFadeInCounter = 180;
      mHasAchievementsToShow = false;
      for (int i = 0; i < static_cast<int>(AchievementID::NUM_ACHIEVEMENT_TYPES); i++) {
        if (mApp->mPlayerInfo->mEarnedAchievements[i]) {
          mApp->mPlayerInfo->mShownAchievements[i] = true;
        }
      }

      // Reinit the buttons.
      int const aLevel = mApp->mPlayerInfo->GetLevel();
      mStartButton->mBtnNoDraw = false;
      mStartButton->mDisabled = false;
      mMenuButton->mBtnNoDraw = false;
      mMenuButton->mDisabled = false;
      if (mAwardType == AwardType::AWARD_HELP_ZOMBIENOTE) {
        mMenuButton->mBtnNoDraw = true;
        mMenuButton->mDisabled = true;
      } else if (!mApp->IsAdventureMode()) {
        mStartButton->SetLabel("[MAIN_MENU_BUTTON]");
        mMenuButton->mBtnNoDraw = true;
        mMenuButton->mDisabled = true;
      } else if (aLevel == 1) {
        mStartButton->SetLabel("[CONTINUE_BUTTON]");
        mMenuButton->mBtnNoDraw = true;
        mMenuButton->mDisabled = true;
      } else if (aLevel == 15) {
        mStartButton->SetLabel("[VIEW_ALMANAC_BUTTON]");
      } else if (aLevel == 25 || aLevel == 35 || aLevel == 45) {
        mStartButton->SetLabel("[CONTINUE_BUTTON]");
      } else {
        mStartButton->SetLabel("[NEXT_LEVEL_BUTTON]");
      }

      if (mAwardType == AwardType::AWARD_ACHIEVEMENTONLY) {
        StartButtonPressed();
      }
    }
  }
}
