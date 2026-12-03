#include "Widget/GameSelector.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <format>
#include <memory>

#include "Common/ConstEnums.hpp"
#include "Common/GameConstants.hpp"
#include "Common/LawnCommon.hpp"
#include "Common/Resources.hpp"
#include "Gameplay/Board.hpp"
#include "Gameplay/BoardTutorial.hpp"
#include "Gameplay/ToolTipWidget.hpp"
#include "Gameplay/ZenGarden.hpp"
#include "LawnApp.hpp"
#include "ResoddedFramework/UpdateChecker.hpp"
#include "Save/PlayerInfo.hpp"
#include "Save/ProfileMgr.hpp"
#include "SexyAppFramework/Common.hpp"
#include "SexyAppFramework/Dialog.hpp"
#include "SexyAppFramework/Font.hpp"
#include "SexyAppFramework/KeyCodes.hpp"
#include "SexyAppFramework/Rect.hpp"
#include "SexyAppFramework/SexyAppBase.hpp"
#include "SexyAppFramework/SexyMatrix.hpp"
#include "SexyAppFramework/SexyVector.hpp"
#include "SexyAppFramework/WidgetManager.hpp"
#include "StringCompare.hpp"
#include "System/Achievements.hpp"
#include "System/Music.hpp"
#include "System/TypingCheck.hpp"
#include "TodLib/Reanimator.hpp"
#include "TodLib/TodCommon.hpp"
#include "TodLib/TodDebug.hpp"
#include "TodLib/TodFoley.hpp"
#include "TodLib/TodParticle.hpp"
#include "TodLib/TodStringFile.hpp"
#include "Widget/AchievementsWidget.hpp"
#include "Widget/AlmanacDialog.hpp"
#include "Widget/GameButton.hpp"
#include "Widget/StatsHouseWidget.hpp"
#include "Widget/StoreScreen.hpp"
#include "Widget/ZombatarWidget.hpp"

using namespace Sexy;

namespace {
constexpr std::array<std::array<float, 2>, 3> FLOWER_CENTER = {
    {
        {765.0f, 483.0f},
        {663.0f, 455.0f},
        {701.0f, 439.0f},
    },
};

int gSlideStartTime = 75;

constexpr int OPTIONS_BUTTON_OFFSET_Y = 15;
constexpr int HELP_BUTTON_OFFSET_Y = 30;
constexpr int QUIT_BUTTON_OFFSET = 5;
constexpr float MAILBOX_SCALE = 0.56f;
constexpr float ZEN_GARDEN_SCALE = 0.92f;
constexpr int ZEN_GARDEN_HITBOX_OFFSET_X = 38;
constexpr int ZEN_GARDEN_HITBOX_OFFSET_Y = 13;
constexpr int ZEN_GARDEN_HITBOX_WIDTH = 74;
constexpr int ZEN_GARDEN_HITBOX_HEIGHT = 106;

} // namespace

void GameSelectorOverlay::Draw(Graphics *g) {
  mParent->DrawOverlay(g);
}

GameSelectorOverlay::GameSelectorOverlay(GameSelector *theGameSelector) : mParent(theGameSelector) {
  mMouseVisible = false;
  mHasAlpha = true;
}

GameSelector::GameSelector(LawnApp *theApp) : mApp(theApp) {
  TodHesitationBracket const aPregameSelector("GameSelector Init");

  mApp->mAchievements->SyncAchievements();

  mToolTip = std::make_unique<ToolTipWidget>();

  CreateModeButtons();
  CreateOptionButtons();
  mOverlayWidget = std::make_unique<GameSelectorOverlay>(this);
  mOverlayWidget->Resize(0, 0, BOARD_WIDTH, BOARD_HEIGHT);
  CreateShopButtons();

  mApp->mMusic->MakeSureMusicIsPlaying(MusicTune::MUSIC_TUNE_TITLE_CRAZY_DAVE_MAIN_THEME);

  Reanimation *aSelectorReanim = CreateSelectorReanim();
  CreateCloudReanims();
  CreateFlowerReanims(aSelectorReanim);
  CreateLeafReanim();

  mAchievementsWidget = std::make_unique<AchievementsWidget>(mApp);
  mAchievementsWidget->Move(0, mApp->mHeight);

  SyncProfile(false);
  mApp->PlaySample(Sexy::SOUND_ROLL_IN);

  if (UpdateChecker::gIsOutdated) {
    ShowUpdateNotice();
  }
}

std::unique_ptr<NewLawnButton> GameSelector::MakeMenuButton(int theId, Image *theImage, Image *theOverImage, const Rect &theRect) {
  std::unique_ptr<NewLawnButton> aButton = MakeNewButton(theId, this, "", nullptr, theImage, theOverImage, theOverImage);
  aButton->Resize(theRect);
  aButton->mClip = false;
  aButton->mMouseVisible = false;
  return aButton;
}

std::unique_ptr<NewLawnButton> GameSelector::MakeTombstoneButton(int theId, Image *theImage, Image *theHighlightImage, const std::array<SexyVector2, 4> &theShape, int theHeight) {
  std::unique_ptr<NewLawnButton> aButton = MakeMenuButton(theId, theImage, theHighlightImage, Rect(0, 0, theImage->mWidth, theHeight));
  aButton->mBtnNoDraw = true;
  aButton->mPolygonShape = theShape;
  aButton->mUsePolygonShape = true;
  return aButton;
}

void GameSelector::CreateModeButtons() {
  mAdventureButton = MakeTombstoneButton(GAME_SELECTOR_ADVENTURE, IMAGE_REANIM_SELECTORSCREEN_ADVENTURE_BUTTON, IMAGE_REANIM_SELECTORSCREEN_ADVENTURE_HIGHLIGHT,
                                         {SexyVector2(7.0f, 1.0f), SexyVector2(328.0f, 30.0f), SexyVector2(314.0f, 125.0f), SexyVector2(1.0f, 78.0f)}, 125);
  mMinigameButton = MakeTombstoneButton(GAME_SELECTOR_MINIGAME, IMAGE_REANIM_SELECTORSCREEN_SURVIVAL_BUTTON, IMAGE_REANIM_SELECTORSCREEN_SURVIVAL_HIGHLIGHT,
                                        {SexyVector2(4.0f, 2.0f), SexyVector2(312.0f, 51.0f), SexyVector2(296.0f, 130.0f), SexyVector2(7.0f, 77.0f)}, 130);
  mPuzzleButton = MakeTombstoneButton(GAME_SELECTOR_PUZZLE, IMAGE_REANIM_SELECTORSCREEN_CHALLENGES_BUTTON, IMAGE_REANIM_SELECTORSCREEN_CHALLENGES_HIGHLIGHT,
                                      {SexyVector2(2.0f, 0.0f), SexyVector2(281.0f, 55.0f), SexyVector2(268.0f, 121.0f), SexyVector2(3.0f, 60.0f)}, 121);
  mSurvivalButton = MakeTombstoneButton(GAME_SELECTOR_SURVIVAL, IMAGE_REANIM_SELECTORSCREEN_VASEBREAKER_BUTTON, IMAGE_REANIM_SELECTORSCREEN_VASEBREAKER_HIGHLIGHT,
                                        {SexyVector2(7.0f, 1.0f), SexyVector2(267.0f, 62.0f), SexyVector2(257.0f, 124.0f), SexyVector2(7.0f, 57.0f)}, 124);
}

void GameSelector::CreateOptionButtons() {
  Image *aPedestal = IMAGE_SELECTORSCREEN_ACHIEVEMENTS_PEDESTAL;
  mAchievementsButton = MakeMenuButton(GAME_SELECTOR_ACHIEVEMENTS, aPedestal, IMAGE_SELECTORSCREEN_ACHIEVEMENTS_PEDESTAL_PRESS,
                                       Rect(0, mApp->mHeight - aPedestal->mHeight - 35, aPedestal->mWidth, aPedestal->mHeight));
  mAchievementsButton->mBtnNoDraw = mHasTrophy;

  Image const *aZombatarSign = IMAGE_REANIM_SELECTORSCREEN_WOODSIGN3_PRESS;
  mZombatarButton = MakeMenuButton(GAME_SELECTOR_ZOMBATAR, IMAGE_BLANK, IMAGE_BLANK, Rect(327, 428, aZombatarSign->mWidth, aZombatarSign->mHeight));

  mZenGardenButton = MakeMenuButton(GAME_SELECTOR_ZEN_GARDEN, IMAGE_SELECTORSCREEN_ZENGARDEN, IMAGE_SELECTORSCREEN_ZENGARDENHIGHLIGHT,
                                    Rect(0, 0, ZEN_GARDEN_HITBOX_WIDTH, ZEN_GARDEN_HITBOX_HEIGHT));
  mZenGardenButton->mBtnNoDraw = true;
  mMailboxButton = MakeMenuButton(GAME_SELECTOR_STATS_HOUSE, IMAGE_SELECTOR_MAIL_POT, IMAGE_SELECTOR_MAIL_POT_SELECTED, Rect(0, 0, 82, 91));
  mMailboxButton->mBtnNoDraw = true;

  mOptionsButton = MakeMenuButton(GAME_SELECTOR_OPTIONS, IMAGE_SELECTORSCREEN_OPTIONS1, IMAGE_SELECTORSCREEN_OPTIONS2,
                                  Rect(0, 0, IMAGE_SELECTORSCREEN_OPTIONS1->mWidth, IMAGE_SELECTORSCREEN_OPTIONS1->mHeight + 23));
  mOptionsButton->mBtnNoDraw = true;
  mOptionsButton->mButtonOffsetY = OPTIONS_BUTTON_OFFSET_Y;

  mHelpButton = MakeMenuButton(GAME_SELECTOR_HELP, IMAGE_SELECTORSCREEN_HELP1, IMAGE_SELECTORSCREEN_HELP2,
                               Rect(0, 0, IMAGE_SELECTORSCREEN_HELP1->mWidth, IMAGE_SELECTORSCREEN_HELP1->mHeight + 33));
  mHelpButton->mBtnNoDraw = true;
  mHelpButton->mButtonOffsetY = HELP_BUTTON_OFFSET_Y;

  mQuitButton = MakeMenuButton(GAME_SELECTOR_QUIT, IMAGE_SELECTORSCREEN_QUIT1, IMAGE_SELECTORSCREEN_QUIT2,
                               Rect(0, 0, IMAGE_SELECTORSCREEN_QUIT1->mWidth + 10, IMAGE_SELECTORSCREEN_QUIT1->mHeight + 10));
  mQuitButton->mBtnNoDraw = true;
  mQuitButton->mButtonOffsetX = QUIT_BUTTON_OFFSET;
  mQuitButton->mButtonOffsetY = QUIT_BUTTON_OFFSET;

  mChangeUserButton = MakeMenuButton(GAME_SELECTOR_CHANGE_USER, IMAGE_BLANK, IMAGE_BLANK, Rect(0, 0, 250, 30));
  mChangeUserButton->mBtnNoDraw = true;
}

void GameSelector::CreateShopButtons() {
  mStoreButton = MakeMenuButton(GAME_SELECTOR_STORE, IMAGE_SELECTORSCREEN_STORE, IMAGE_SELECTORSCREEN_STOREHIGHLIGHT,
                                Rect(405, 484, IMAGE_SELECTORSCREEN_STORE->mWidth, IMAGE_SELECTORSCREEN_STORE->mHeight));
  mAlmanacButton = MakeMenuButton(GAME_SELECTOR_ALMANAC, IMAGE_SELECTORSCREEN_ALMANAC, IMAGE_SELECTORSCREEN_ALMANACHIGHLIGHT,
                                  Rect(327, 428, IMAGE_SELECTORSCREEN_ALMANAC->mWidth, IMAGE_SELECTORSCREEN_ALMANAC->mHeight));
}

Reanimation *GameSelector::CreateSelectorReanim() {
  Reanimation *aSelectorReanim = mApp->AddReanimation(0.5f, 0.5f, 0, ReanimationType::REANIM_SELECTOR_SCREEN);
  aSelectorReanim->PlayReanim("anim_open", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 0, 30.0f);
  aSelectorReanim->AssignRenderGroupToPrefix("flower", RENDER_GROUP_HIDDEN);
  aSelectorReanim->AssignRenderGroupToPrefix("leaf", RENDER_GROUP_HIDDEN);

  ReanimatorTrackInstance *anAdventureTrack = aSelectorReanim->GetTrackInstanceByName("SelectorScreen_Adventure_button");
  anAdventureTrack->mImageOverride = Sexy::IMAGE_REANIM_SELECTORSCREEN_ADVENTURE_BUTTON;

  aSelectorReanim->AssignRenderGroupToTrack("SelectorScreen_BG", 1);
  mSelectorReanimID = mApp->ReanimationGetID(aSelectorReanim);
  int aFrameStart = 0;
  int aFrameCount = 0;
  aSelectorReanim->GetFramesForLayer("anim_sign", aFrameStart, aFrameCount);
  aSelectorReanim->mFrameBasePose = aFrameStart + aFrameCount - 1;
  return aSelectorReanim;
}

void GameSelector::CreateCloudReanims() {
  for (int i = 0; i < 6; i++) {
    Reanimation *aCloudReanim = mApp->AddReanimation(0.5f, 0.5f, 0, ReanimationType::REANIM_SELECTOR_SCREEN);
    std::string const aAnimName = std::format("anim_cloud{}", (i > 1 ? i + 2 : i + 1));
    aCloudReanim->PlayReanim(aAnimName.c_str(), ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 0, 0.0f);
    mCloudReanimID[i] = mApp->ReanimationGetID(aCloudReanim);
    mCloudCounter[i] = RandRangeInt(-6000, 2000);
    if (mCloudCounter[i] < 0) {
      aCloudReanim->mAnimTime = -mCloudCounter[i] / 6000.0f;
      aCloudReanim->mAnimRate = 0.5f;
      mCloudCounter[i] = 0;
    } else {
      aCloudReanim->mAnimRate = 0.0f;
    }
  }
}

void GameSelector::CreateFlowerReanims(Reanimation *theSelectorReanim) {
  for (int i = 0; i < 3; i++) {
    Reanimation *aFlowerReanim = mApp->AddReanimation(0.5f, 0.5f, 0, ReanimationType::REANIM_SELECTOR_SCREEN);
    std::string const aAnimName = std::format("anim_flower{}", i + 1);
    aFlowerReanim->PlayReanim(aAnimName.c_str(), ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 0, 0.0f);
    aFlowerReanim->mAnimRate = 0.0f;
    aFlowerReanim->AttachToAnotherReanimation(theSelectorReanim, "SelectorScreen_BG_Right");
    aFlowerReanim->mIsAttachment = false;
    mFlowerReanimID[i] = mApp->ReanimationGetID(aFlowerReanim);
  }
}

void GameSelector::CreateLeafReanim() {
  Reanimation *aLeafReanim = mApp->AddReanimation(0.5f, 0.5f, 0, ReanimationType::REANIM_SELECTOR_SCREEN);
  aLeafReanim->PlayReanim("anim_grass", ReanimLoopType::REANIM_LOOP, 0, 6.0f);
  aLeafReanim->mAnimRate = 0.0f;
  mLeafReanimID = mApp->ReanimationGetID(aLeafReanim);
}

void GameSelector::ShowUpdateNotice() const {
  std::string const aDialogText =
      StrFormat(TodStringTranslate("[UPDATE_OUTDATED_MESSAGE]").c_str(), LawnApp::gVersion.ToString().c_str(), UpdateChecker::gLatestVersion.ToString().c_str());
  mApp->DoDialog(static_cast<int>(Dialogs::DIALOG_VERSION_NOTICE), true, "[UPDATE_OUTDATED_HEADER]", aDialogText, "[DIALOG_BUTTON_OK]", Dialog::BUTTONS_FOOTER);
}

GameSelector::~GameSelector() = default;

void GameSelector::SyncButtons() const {
  bool const aAlmanacAvailable = mApp->CanShowAlmanac() || mUnlockSelectorCheat;
  bool const aStoreOpen = mApp->CanShowStore() || mUnlockSelectorCheat;
  bool const aZenGardenOpen = mApp->CanShowZenGarden() || mUnlockSelectorCheat;

  mAlmanacButton->mDisabled = !aAlmanacAvailable;
  mAlmanacButton->mVisible = aAlmanacAvailable;
  mStoreButton->mDisabled = !aStoreOpen;
  mStoreButton->mVisible = aStoreOpen;

  Reanimation *aSelectorReanim = mApp->ReanimationGet(mSelectorReanimID);
  if (aAlmanacAvailable) {
    aSelectorReanim->AssignRenderGroupToPrefix("almanac_key_shadow", RENDER_GROUP_NORMAL);
    if (aStoreOpen) {
      aSelectorReanim->SetImageOverride("almanac_key_shadow", nullptr);
    } else {
      aSelectorReanim->SetImageOverride("almanac_key_shadow", Sexy::IMAGE_REANIM_SELECTORSCREEN_ALMANAC_SHADOW);
    }
  } else if (aStoreOpen) {
    aSelectorReanim->AssignRenderGroupToPrefix("almanac_key_shadow", RENDER_GROUP_NORMAL);
    aSelectorReanim->SetImageOverride("almanac_key_shadow", Sexy::IMAGE_REANIM_SELECTORSCREEN_KEY_SHADOW);
  } else {
    aSelectorReanim->AssignRenderGroupToPrefix("almanac_key_shadow", RENDER_GROUP_HIDDEN);
  }

  mZenGardenButton->mDisabled = !aZenGardenOpen;
  mZenGardenButton->mVisible = aZenGardenOpen;

  if (mMinigamesLocked) {
    mMinigameButton->mOverImage = Sexy::IMAGE_REANIM_SELECTORSCREEN_SURVIVAL_BUTTON;
    mMinigameButton->mDownImage = Sexy::IMAGE_REANIM_SELECTORSCREEN_SURVIVAL_BUTTON;
    mMinigameButton->SetColor(ButtonWidget::COLOR_BKG, Color(128, 128, 128));
  } else {
    mMinigameButton->mOverImage = Sexy::IMAGE_REANIM_SELECTORSCREEN_SURVIVAL_HIGHLIGHT;
    mMinigameButton->mDownImage = Sexy::IMAGE_REANIM_SELECTORSCREEN_SURVIVAL_HIGHLIGHT;
    mMinigameButton->SetColor(ButtonWidget::COLOR_BKG, Color::WHITE);
  }
  if (mPuzzleLocked) {
    mPuzzleButton->mOverImage = Sexy::IMAGE_REANIM_SELECTORSCREEN_CHALLENGES_BUTTON;
    mPuzzleButton->mDownImage = Sexy::IMAGE_REANIM_SELECTORSCREEN_CHALLENGES_BUTTON;
    mPuzzleButton->SetColor(ButtonWidget::COLOR_BKG, Color(128, 128, 128));
  } else {
    mPuzzleButton->mOverImage = Sexy::IMAGE_REANIM_SELECTORSCREEN_CHALLENGES_HIGHLIGHT;
    mPuzzleButton->mDownImage = Sexy::IMAGE_REANIM_SELECTORSCREEN_CHALLENGES_HIGHLIGHT;
    mPuzzleButton->SetColor(ButtonWidget::COLOR_BKG, Color::WHITE);
  }
  if (mSurvivalLocked) {
    mSurvivalButton->mOverImage = Sexy::IMAGE_REANIM_SELECTORSCREEN_VASEBREAKER_BUTTON;
    mSurvivalButton->mDownImage = Sexy::IMAGE_REANIM_SELECTORSCREEN_VASEBREAKER_BUTTON;
    mSurvivalButton->SetColor(ButtonWidget::COLOR_BKG, Color(128, 128, 128));
  } else {
    mSurvivalButton->mOverImage = Sexy::IMAGE_REANIM_SELECTORSCREEN_VASEBREAKER_HIGHLIGHT;
    mSurvivalButton->mDownImage = Sexy::IMAGE_REANIM_SELECTORSCREEN_VASEBREAKER_HIGHLIGHT;
    mSurvivalButton->SetColor(ButtonWidget::COLOR_BKG, Color::WHITE);
  }

  ReanimatorTrackInstance *aMinigameTrack = aSelectorReanim->GetTrackInstanceByName("SelectorScreen_Survival_button");
  ReanimatorTrackInstance *aPuzzleTrack = aSelectorReanim->GetTrackInstanceByName("SelectorScreen_Challenges_button");
  ReanimatorTrackInstance *aSurvivalTrack =
      aSelectorReanim->GetTrackInstanceByName("SelectorScreen_ZenGarden_button");
  aMinigameTrack->mTrackColor = mMinigameButton->GetColor(ButtonWidget::COLOR_BKG);
  aPuzzleTrack->mTrackColor = mPuzzleButton->GetColor(ButtonWidget::COLOR_BKG);
  aSurvivalTrack->mTrackColor = mSurvivalButton->GetColor(ButtonWidget::COLOR_BKG);

  if (mShowStartButton) {
    aSelectorReanim->AssignRenderGroupToPrefix("SelectorScreen_Adventure_", RENDER_GROUP_HIDDEN);
    aSelectorReanim->AssignRenderGroupToTrack("SelectorScreen_StartAdventure_shadow", RENDER_GROUP_NORMAL);
    mAdventureButton->mButtonImage = Sexy::IMAGE_REANIM_SELECTORSCREEN_STARTADVENTURE_BUTTON;
    mAdventureButton->mOverImage = Sexy::IMAGE_REANIM_SELECTORSCREEN_STARTADVENTURE_HIGHLIGHT;
    mAdventureButton->mDownImage = Sexy::IMAGE_REANIM_SELECTORSCREEN_STARTADVENTURE_HIGHLIGHT;
  } else {
    aSelectorReanim->AssignRenderGroupToPrefix("SelectorScreen_StartAdventure_", RENDER_GROUP_HIDDEN);
    aSelectorReanim->AssignRenderGroupToTrack("SelectorScreen_Adventure_shadow", RENDER_GROUP_NORMAL);
    mAdventureButton->mButtonImage = Sexy::IMAGE_REANIM_SELECTORSCREEN_ADVENTURE_BUTTON;
    mAdventureButton->mOverImage = Sexy::IMAGE_REANIM_SELECTORSCREEN_ADVENTURE_HIGHLIGHT;
    mAdventureButton->mDownImage = Sexy::IMAGE_REANIM_SELECTORSCREEN_ADVENTURE_HIGHLIGHT;
  }
}

void GameSelector::AddTrophySparkle() {
  TOD_ASSERT(mTrophyParticleID == ParticleSystemID::PARTICLESYSTEMID_NULL);
  TodParticleSystem *aTrophyParticle =
      mApp->AddTodParticle(85.0f, 290.0f, static_cast<int>(RenderLayer::RENDER_LAYER_TOP), ParticleEffect::PARTICLE_TROPHY_SPARKLE);
  mTrophyParticleID = mApp->ParticleGetID(aTrophyParticle);
}

void GameSelector::SyncProfile(bool theShowLoading) {
  if (theShowLoading) {
    mLoading = true;

    mApp->DoDialog(static_cast<int>(Dialogs::DIALOG_MESSAGE), true, "Loading...", "", "", Dialog::BUTTONS_NONE);
    mApp->DrawDirtyStuff();
    mApp->PreloadForUser();
    mApp->KillDialog(static_cast<int>(Dialogs::DIALOG_MESSAGE));

    mLoading = false;
  }

  TodParticleSystem *aTrophyParticle = mApp->ParticleTryToGet(mTrophyParticleID);
  if (aTrophyParticle) {
    aTrophyParticle->ParticleSystemDie();
    mTrophyParticleID = ParticleSystemID::PARTICLESYSTEMID_NULL;
  }

  mLevel = 1;
  if (mApp->mPlayerInfo) {
    mLevel = mApp->mPlayerInfo->GetLevel();
  }
  mShowStartButton = true;
  mMinigamesLocked = true;
  mPuzzleLocked = true;
  mSurvivalLocked = true;
  if (mApp->mPlayerInfo && !LawnApp::IsIceDemo()) {
    if (mLevel >= 2) {
      mShowStartButton = false;
    }

    if (mApp->HasFinishedAdventure()) {
      mMinigamesLocked = false;
      mSurvivalLocked = false;
      mPuzzleLocked = false;
      mShowStartButton = false;
    }

    if (mApp->mPlayerInfo->mHasUnlockedMinigames) {
      mMinigamesLocked = false;
    }
    if (mApp->mPlayerInfo->mHasUnlockedPuzzleMode) {
      mPuzzleLocked = false;
    }
    if (mApp->mPlayerInfo->mHasUnlockedSurvivalMode) {
      mSurvivalLocked = false;
    }

    if (mApp->IsTrialStageLocked()) {
      mPuzzleLocked = true;
      mSurvivalLocked = true;
    }
  }

  mHasTrophy = mApp->HasFinishedAdventure() && !mApp->IsTrialStageLocked();
  if (mHasTrophy && mSelectorState != SelectorAnimState::SELECTOR_OPEN) {
    AddTrophySparkle();
  }

  if (mApp->mPlayerInfo != nullptr && mZombatarWidget != nullptr) {
    mZombatarWidget->mZombie->mCosmetics.ResetZombatar(*mZombatarWidget->mZombie);

    if (mApp->mPlayerInfo->mNumZombatars <= 0) {
      mZombatarWidget->ChangeState(ZombatarState::STATE_AVATAR_CREATION);
    } else {
      mZombatarWidget->ChangeState(ZombatarState::STATE_AVATAR_LIST);
    }
  }

  SyncButtons();
  AlmanacInitForPlayer();
  BoardInitForPlayer();
  if (mStatsHouseWidget) {
    mStatsHouseWidget->SyncStats();
  }
}

void GameSelector::Draw(Graphics *g) {
  if (mApp->GetDialog(static_cast<int>(Dialogs::DIALOG_STORE)) || mApp->GetDialog(static_cast<int>(Dialogs::DIALOG_ALMANAC))) {
    return;
  }

  Graphics aWideG(*g);
  aWideG.ClearClipRect();
  Reanimation *aSelectorReanim = mApp->ReanimationGet(mSelectorReanimID);
  aSelectorReanim->DrawRenderGroup(&aWideG, 1); // "SelectorScreen_BG"
  for (int i = 0; i < 6; i++) {
    if (Reanimation *aCloud = mApp->ReanimationTryToGet(mCloudReanimID[i])) {
      aCloud->Draw(&aWideG);
    }
  }
  aSelectorReanim->DrawRenderGroup(&aWideG, RENDER_GROUP_NORMAL);
  DrawZenGardenButton(g);
  DrawMailbox(g);

  if (mSelectorState == SelectorAnimState::SELECTOR_OPEN) {
    int const aBGIdx = aSelectorReanim->FindTrackIndex("SelectorScreen_BG_Right");
    ReanimatorTransform aTransform;
    aSelectorReanim->GetCurrentTransform(aBGIdx, &aTransform);
    float const aFractionalOffsetX = std::fmod(aTransform.mTransX, 1.0f);
    float const aFractionalOffsetY = std::fmod(aTransform.mTransY, 1.0f);
    g->DrawImageF(mOptionsButton->mButtonImage,
                  mOptionsButton->mX + mOptionsButton->mButtonOffsetX + aFractionalOffsetX,
                  mOptionsButton->mY + mOptionsButton->mButtonOffsetY + aFractionalOffsetY);
    g->DrawImageF(mQuitButton->mButtonImage,
                  mQuitButton->mX + mQuitButton->mButtonOffsetX + aFractionalOffsetX,
                  mQuitButton->mY + mQuitButton->mButtonOffsetY + aFractionalOffsetY);
    g->DrawImageF(mHelpButton->mButtonImage,
                  mHelpButton->mX + mHelpButton->mButtonOffsetX + aFractionalOffsetX,
                  mHelpButton->mY + mHelpButton->mButtonOffsetY + aFractionalOffsetY);
  }

  if (mApp->mPlayerInfo && (static_cast<unsigned int>(!mApp->mPlayerInfo->mName.empty()) != 0u) && mSelectorState != SelectorAnimState::SELECTOR_OPEN &&
      mSelectorState != SelectorAnimState::SELECTOR_NEW_USER) {
    std::string const aWelcomeStr = mApp->mPlayerInfo->mName + '!';

    int const aSignIdx = aSelectorReanim->FindTrackIndex("woodsign1");
    SexyTransform2D aOverlayMatrix;
    aSelectorReanim->GetAttachmentOverlayMatrix(aSignIdx, aOverlayMatrix);
    float const aStringWidth = Sexy::FONT_BRIANNETOD16->StringWidth(aWelcomeStr);
    SexyTransform2D aOffsetMatrix;
    aOffsetMatrix.Translate(170.5f - static_cast<int>(aStringWidth * 0.5f) + g->mTransX, 102.5f + g->mTransY);
    TodDrawStringMatrix(
        g, Sexy::FONT_BRIANNETOD16, aOverlayMatrix * aOffsetMatrix, aWelcomeStr, Color(255, 245, 200));
  }
}

void GameSelector::DrawOverlay(Graphics *g) {
  if (mApp->mPlayerInfo == nullptr) {
    return;
  }

  if (!LawnApp::IsIceDemo() && !mShowStartButton) {
    DrawLevelNumber(g);
  }

  DrawGardenNeeds(g);
  DrawPlantsAndHand(g);

  if (mApp->mBetaValidate) {
    DrawPreviewNotice(g);
  }

  if (mHasTrophy) {
    DrawTrophy(g);
  }

  mToolTip->Draw(g);
}

void GameSelector::DrawLevelNumber(Graphics *g) const {
  int const aPressedOffset = mAdventureButton->mIsDown && mAdventureButton->mIsOver ? 1 : 0;

  Reanimation *aSelectorReanim = mApp->ReanimationTryToGet(mSelectorReanimID);
  ReanimatorTransform aTransform;
  if (aSelectorReanim) {
    int const aRightIdx = aSelectorReanim->FindTrackIndex("SelectorScreen_BG_Right");
    aSelectorReanim->GetCurrentTransform(aRightIdx, &aTransform);
  }
  float aTransAreaX = aTransform.mTransX + aPressedOffset;
  float aTransAreaY = aTransform.mTransY + aPressedOffset;
  float aTransSubX = aTransAreaX;
  float const aTransSubY = aTransAreaY;

  int aStage = ClampInt((mLevel - 1) / 10 + 1, 1, 6);
  int aSub = mLevel - (aStage - 1) * 10;
  if (mApp->IsTrialStageLocked() && (mLevel >= 25 || mApp->HasFinishedAdventure())) {
    aStage = 3;
    aSub = 4;
  } else {
    if (aStage == 1) {
      aTransAreaY += 1.0f;
    } else if (aStage == 4) {
      aTransAreaX -= 1.0f;
    }
    if (aSub == 3) {
      aTransSubX -= 1.0f;
    }
  }

  g->SetColorizeImages(true);
  g->SetColor(mAdventureButton->mColors[ButtonWidget::COLOR_BKG]);
  TodDrawImageCelF(g,
                   Sexy::IMAGE_SELECTORSCREEN_LEVELNUMBERS,
                   aTransAreaX + 486.0f,
                   aTransAreaY + 47.0f,
                   aStage,
                   0);
  if (aSub < 10) {
    TodDrawImageCelF(
        g, Sexy::IMAGE_SELECTORSCREEN_LEVELNUMBERS, aTransSubX + 509.0f, aTransSubY + 50.0f, aSub, 0);
  } else if (aSub == 10) {
    TodDrawImageCelF(
        g, Sexy::IMAGE_SELECTORSCREEN_LEVELNUMBERS, aTransSubX + 509.0f, aTransSubY + 50.0f, 1, 0);
    TodDrawImageCelF(
        g, Sexy::IMAGE_SELECTORSCREEN_LEVELNUMBERS, aTransSubX + 518.0f, aTransSubY + 51.0f, 0, 0);
  }
  g->SetColorizeImages(false);
}

void GameSelector::DrawGardenNeeds(Graphics *g) const {
  if (mZenGardenButton->mVisible && mApp->mZenGarden->PlantsNeedWater()) {
    int const x = mZenGardenButton->mX - mX - ZEN_GARDEN_HITBOX_OFFSET_X;
    int const y = mZenGardenButton->mY - mY - ZEN_GARDEN_HITBOX_OFFSET_Y;
    g->DrawImage(Sexy::IMAGE_PLANTSPEECHBUBBLE, x + 106, y + 36);
    g->DrawImage(Sexy::IMAGE_WATERDROP, x + 123, y + 45);
  }
}

void GameSelector::DrawZenGardenButton(Graphics *g) const {
  if (mZenGardenButton->mVisible) {
    Image *aGarden = mZenGardenButton->mIsOver || mZenGardenButton->mIsDown
                         ? IMAGE_SELECTORSCREEN_ZENGARDENHIGHLIGHT
                         : IMAGE_SELECTORSCREEN_ZENGARDEN;
    TodDrawImageScaledF(g,
                        aGarden,
                        mZenGardenButton->mX - mX - ZEN_GARDEN_HITBOX_OFFSET_X,
                        mZenGardenButton->mY - mY - ZEN_GARDEN_HITBOX_OFFSET_Y,
                        ZEN_GARDEN_SCALE,
                        ZEN_GARDEN_SCALE);
  }
}

void GameSelector::DrawMailbox(Graphics *g) const {
  int const x = mMailboxButton->mX - mX;
  int const y = mMailboxButton->mY - mY;
  Graphics aShadow(*g);
  aShadow.SetColorizeImages(true);
  aShadow.SetColor(Color(64, 37, 19, 155));
  aShadow.DrawImage(IMAGE_PLANTSHADOW, x + 4, y + 67, 64, 24);
  aShadow.SetColor(Color(45, 26, 14, 185));
  aShadow.DrawImage(IMAGE_PLANTSHADOW, x + 14, y + 71, 41, 14);
  TodDrawImageScaledF(g, IMAGE_SELECTOR_MAIL_POT, x, y, MAILBOX_SCALE, MAILBOX_SCALE);
  if (mMailboxButton->mIsOver || mMailboxButton->mIsDown) {
    TodDrawImageScaledF(g, IMAGE_SELECTOR_MAIL_POT_SELECTED, x + 20.0f * MAILBOX_SCALE, y + 44.0f * MAILBOX_SCALE, MAILBOX_SCALE, MAILBOX_SCALE);
  }
}

void GameSelector::DrawPlantsAndHand(Graphics *g) {
  Reanimation *aHandReanim = mApp->ReanimationTryToGet(mHandReanimID);
  if (aHandReanim) {
    g->SetClipRect(0, 0, BOARD_WIDTH, BOARD_HEIGHT - 40);
    aHandReanim->Draw(g);
    g->ClearClipRect();
  }
  mApp->ReanimationGet(mLeafReanimID)->Draw(g);
  Graphics aWideG(*g);
  aWideG.ClearClipRect();
  for (int i = 0; i < 3; i++) {
    mApp->ReanimationGet(mFlowerReanimID[i])->Draw(&aWideG);
  }
}

void GameSelector::DrawPreviewNotice(Graphics *g) {
  g->SetFont(Sexy::FONT_BRIANNETOD16);
  g->SetColor(Color(200, 200, 200));

  if (gIsPartnerBuild) {
    g->DrawString("PRESS/PARTNER PREVIEW BUILD: DO NOT DISTRIBUTE", 27, 594);
  } else {
    g->DrawString("BETA BUILD: DO NOT DISTRIBUTE", 27, 594);
  }
}

void GameSelector::DrawTrophy(Graphics *g) const {
  Reanimation *aSelectorReanim = mApp->ReanimationTryToGet(mSelectorReanimID);
  ReanimatorTransform aTransformLeft;
  if (aSelectorReanim) {
    int const aLeftIdx = aSelectorReanim->FindTrackIndex("SelectorScreen_BG_Left");
    aSelectorReanim->GetCurrentTransform(aLeftIdx, &aTransformLeft);
  }

  int const aTrophyIndex = mApp->EarnedGoldTrophy() ? 1 : 0;
  TodDrawImageCelF(g, Sexy::IMAGE_SUNFLOWER_TROPHY, aTransformLeft.mTransX + 145.0f,
                   aTransformLeft.mTransY + 345.0f, aTrophyIndex, 0);

  TodParticleSystem *aTrophyParticle = mApp->ParticleTryToGet(mTrophyParticleID);
  if (aTrophyParticle) {
    aTrophyParticle->Draw(g);
  }
}

void GameSelector::UpdateTooltip() const {
  mToolTip->mVisible = false;
  mToolTip->Update();
  if (!mHasFocus || mSlideCounter > 0 || mApp->GetDialog(static_cast<int>(Dialogs::DIALOG_MESSAGE))) {
    return;
  }

  if (mMailboxButton->mIsOver && mMailboxButton->mMouseVisible) {
    mToolTip->SetTitle("[STATS_MAILBOX_TITLE]");
    mToolTip->SetLabel("[STATS_MAILBOX_HINT]");
    mToolTip->mCenter = true;
    mToolTip->SetPosition(mMailboxButton->mX + mMailboxButton->mWidth / 2, mMailboxButton->mY - mToolTip->mHeight - 12);
    mToolTip->mVisible = true;
    return;
  }

  mToolTip->SetTitle("");
  mToolTip->mCenter = false;
  if (mHasTrophy) {
    int const aMouseX = mApp->mWidgetManager->mLastMouseX;
    int const aMouseY = mApp->mWidgetManager->mLastMouseY;
    if (aMouseX > 49 && aMouseX < 135 && aMouseY > 249 && aMouseY < 475) {
      if (mApp->EarnedGoldTrophy()) {
        mToolTip->SetLabel(LawnApp::Pluralize(mApp->mPlayerInfo->mFinishedAdventure,
                                              "[GOLD_SUNFLOWER_TOOLTIP]",
                                              "[GOLD_SUNFLOWER_TOOLTIP_PLURAL]"));
        mToolTip->mX = 32;
        mToolTip->mY = 510;
        mToolTip->mVisible = true;
      } else {
        mToolTip->SetLabel("[SILVER_SUNFLOWER_TOOLTIP]");
        mToolTip->mX = 20;
        mToolTip->mY = 495;
        mToolTip->mVisible = true;
      }

      return;
    }
  }
}

void GameSelector::Update() {
  Widget::Update();
  MarkDirty();
  UpdateTooltip();
  mApp->mZenGarden->UpdatePlantNeeds();

  if (mSlideCounter > 0) {
    UpdateSlide();
  }

  TodParticleSystem *aParticle = mApp->ParticleTryToGet(mTrophyParticleID);
  if (aParticle) {
    aParticle->Update();
  }

  if (mStartingGame && UpdateStartingGame()) {
    return;
  }

  Reanimation *aSelectorReanim = mApp->ReanimationGet(mSelectorReanimID);
  UpdateSelectorState(*aSelectorReanim);
  UpdateClouds();
  aSelectorReanim->Update();
  UpdateLeaf(*aSelectorReanim);

  for (int i = 0; i < 6; i++) {
    mApp->ReanimationGet(mCloudReanimID[i])->Update();
  }
  Reanimation *aHandReanim = mApp->ReanimationTryToGet(mHandReanimID);
  if (aHandReanim) {
    aHandReanim->Update();
  }

  TrackButtons(*aSelectorReanim);

  if (mHasFocus) {
    mApp->SetCursor(IsAnyButtonHovered() ? CURSOR_HAND : CURSOR_POINTER);
  }
}

void GameSelector::UpdateSlide() {
  --mSlideCounter;
  int aNewX = TodAnimateCurve(gSlideStartTime, 0, mSlideCounter, mStartX, mDestX, TodCurves::CURVE_EASE_IN_OUT);
  int aNewY = TodAnimateCurve(gSlideStartTime, 0, mSlideCounter, mStartY, mDestY, TodCurves::CURVE_EASE_IN_OUT);
  Move(aNewX, aNewY);

  mOverlayWidget->Move(aNewX, aNewY);
  if (mZombatarWidget) {
    mZombatarWidget->Move(aNewX + mApp->GetScreenWidth(), aNewY);
  }
  if (mStatsHouseWidget) {
    mStatsHouseWidget->Move(aNewX - mApp->GetScreenWidth(), aNewY);
  }

  auto const aMoveButton = [&](NewLawnButton &theButton, int theOffsetX = 0, int theOffsetY = 0) {
    theButton.mButtonOffsetX = aNewX + theOffsetX;
    theButton.mButtonOffsetY = aNewY + theOffsetY;
  };
  aMoveButton(*mAchievementsButton);
  aMoveButton(*mZombatarButton);
  aMoveButton(*mAdventureButton);
  aMoveButton(*mMinigameButton);
  aMoveButton(*mPuzzleButton);
  aMoveButton(*mSurvivalButton);
  aMoveButton(*mOptionsButton, 0, OPTIONS_BUTTON_OFFSET_Y);
  aMoveButton(*mHelpButton, 0, HELP_BUTTON_OFFSET_Y);
  aMoveButton(*mQuitButton, QUIT_BUTTON_OFFSET, QUIT_BUTTON_OFFSET);
  aMoveButton(*mChangeUserButton);
  aMoveButton(*mStoreButton);
  aMoveButton(*mAlmanacButton);

  mAchievementsWidget->Move(aNewX, aNewY + mApp->mHeight);

  mAchievementsButton->MarkDirty();
  mZombatarButton->MarkDirty();
  mMailboxButton->MarkDirty();
  mZenGardenButton->MarkDirty();
  mOptionsButton->MarkDirty();
  mHelpButton->MarkDirty();
  mQuitButton->MarkDirty();
  mStoreButton->MarkDirty();
}

// Returns true once the game has started and the selector is gone
bool GameSelector::UpdateStartingGame() {
  mStartingGameCounter++;
  if (mStartingGameCounter > 450) {
    mApp->KillGameSelector();
    StartAdventure();
    return true;
  }

  mAdventureButton->SetColor(ButtonWidget::COLOR_BKG,
                             mStartingGameCounter % 20 < 10 ? Color(80, 80, 80) : Color::WHITE);
  if (mStartingGameCounter == 125) {
    mApp->PlaySample(Sexy::SOUND_EVILLAUGH);
  }
  return false;
}

void GameSelector::StartAdventure() const {
  if (LawnApp::IsIceDemo()) {
    mApp->PreNewGame(GameMode::GAMEMODE_CHALLENGE_ICE, false);
    return;
  }
  if (mApp->IsFirstTimeAdventureMode() && mLevel == 0 && mApp->SaveFileExists()) {
    mApp->PreNewGame(GameMode::GAMEMODE_INTRO, false);
    return;
  }
  if (mApp->IsFirstTimeAdventureMode() && mLevel == 1 && !mApp->SaveFileExists()) {
    mApp->PreNewGame(GameMode::GAMEMODE_INTRO, false);
    return;
  }
  if (mApp->mPlayerInfo->mNeedsMagicTacoReward && mLevel == 35) {
    StoreScreen *aStore = mApp->ShowStoreScreen();
    aStore->SetupForIntro(601);
    aStore->WaitForResult(true);
    mApp->PreNewGame(GameMode::GAMEMODE_ADVENTURE, false);
    return;
  }
  if (ShouldDoZenTuturialBeforeAdventure()) {
    mApp->PreNewGame(GameMode::GAMEMODE_CHALLENGE_ZEN_GARDEN, false);
    mApp->mZenGarden->SetupForZenTutorial();
    return;
  }
  mApp->PreNewGame(GameMode::GAMEMODE_ADVENTURE, true);
}

void GameSelector::UpdateSelectorState(Reanimation &theSelectorReanim) {
  switch (mSelectorState) {
  case SelectorAnimState::SELECTOR_OPEN:
    if (mWidgetManager) {
      mWidgetManager->RehupMouse();
    }
    if (theSelectorReanim.mLoopCount > 0) {
      FinishOpening(theSelectorReanim);
    }
    break;
  case SelectorAnimState::SELECTOR_NEW_USER:
    if (mApp->GetDialog(static_cast<int>(Dialogs::DIALOG_CREATEUSER)) == nullptr) {
      theSelectorReanim.PlayReanim("anim_sign", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 0, 30.0f);
      mSelectorState = SelectorAnimState::SELECTOR_SHOW_SIGN;
    }
    break;
  case SelectorAnimState::SELECTOR_SHOW_SIGN:
    if (theSelectorReanim.mLoopCount > 0) {
      mSelectorState = SelectorAnimState::SELECTOR_IDLE;
    }
    break;
  default:
    break;
  }
}

void GameSelector::FinishOpening(Reanimation &theSelectorReanim) {
  theSelectorReanim.AssignRenderGroupToTrack("SelectorScreen_Adventure_button", RENDER_GROUP_HIDDEN);
  theSelectorReanim.AssignRenderGroupToTrack("SelectorScreen_StartAdventure_button", RENDER_GROUP_HIDDEN);
  theSelectorReanim.AssignRenderGroupToTrack("SelectorScreen_Survival_button", RENDER_GROUP_HIDDEN);
  theSelectorReanim.AssignRenderGroupToTrack("SelectorScreen_Challenges_button", RENDER_GROUP_HIDDEN);
  theSelectorReanim.AssignRenderGroupToTrack("SelectorScreen_ZenGarden_button", RENDER_GROUP_HIDDEN);

  for (NewLawnButton *aButton : {
           mAdventureButton.get(),
           mMinigameButton.get(),
           mPuzzleButton.get(),
           mSurvivalButton.get(),
           mAchievementsButton.get(),
           mZombatarButton.get(),
           mHelpButton.get(),
           mOptionsButton.get(),
           mQuitButton.get(),
       }) {
    aButton->mBtnNoDraw = false;
    aButton->mMouseVisible = true;
  }
  mZenGardenButton->mMouseVisible = true;
  mMailboxButton->mMouseVisible = true;
  mStoreButton->mMouseVisible = true;
  mAlmanacButton->mMouseVisible = true;
  mChangeUserButton->mMouseVisible = true;

  if (mApp->mPlayerInfo == nullptr) {
    mApp->DoCreateUserDialog();

    mSelectorState = SelectorAnimState::SELECTOR_NEW_USER;
  } else {
    theSelectorReanim.PlayReanim("anim_sign", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 0, 30.0f);
    mSelectorState = SelectorAnimState::SELECTOR_IDLE;
  }

  if (mHasTrophy) {
    AddTrophySparkle();
  }

  if (mApp->mPlayerInfo && mApp->mPlayerInfo->mNeedsMessageOnGameSelector) {
    mApp->mPlayerInfo->mNeedsMessageOnGameSelector = false;
    mApp->WriteCurrentUserConfig();
    mApp->LawnMessageBox(static_cast<int>(Dialogs::DIALOG_MESSAGE),
                         "[ADVENTURE_COMPLETE_HEADER]",
                         "[ADVENTURE_COMPLETE_BODY]",
                         "[DIALOG_BUTTON_OK]",
                         "",
                         Dialog::BUTTONS_FOOTER);
  }
}

void GameSelector::UpdateClouds() {
  for (int i = 0; i < 6; i++) {
    Reanimation *aCloudReanim = mApp->ReanimationGet(mCloudReanimID[i]);
    if (mCloudCounter[i] > 0) {
      if (--mCloudCounter[i] == 0) {
        aCloudReanim->mLoopCount = 0;
        aCloudReanim->mAnimTime = 0.0f;
        aCloudReanim->mAnimRate = 0.5f;
      }
    } else if (aCloudReanim->mLoopCount > 0) {
      mCloudCounter[i] = RandRangeInt(2000, 4000);
    }
  }
}

void GameSelector::UpdateLeaf(Reanimation &theSelectorReanim) {
  Reanimation *aLeafReanim = mApp->ReanimationTryToGet(mLeafReanimID);
  if (aLeafReanim == nullptr) {
    return;
  }

  aLeafReanim->Update();
  int const aLeafTrackIndex = theSelectorReanim.FindTrackIndex("SelectorScreen_BG_Right");
  ReanimatorTransform aLeafTransform;
  theSelectorReanim.GetCurrentTransform(aLeafTrackIndex, &aLeafTransform);
  aLeafReanim->SetPosition(aLeafTransform.mTransX - 71.0f, aLeafTransform.mTransY - 41.0f);
  if (--mLeafCounter == 0) {
    float const aRate = RandRangeFloat(3.0f, 12.0f);
    aLeafReanim->PlayReanim("anim_grass", ReanimLoopType::REANIM_LOOP, 20, aRate);
    mLeafCounter = RandRangeInt(200, 400);
  }
}

void GameSelector::TrackButtons(Reanimation &theSelectorReanim) const {
  TrackButton(mAdventureButton.get(),
              mShowStartButton ? "SelectorScreen_StartAdventure_button" : "SelectorScreen_Adventure_button",
              0.0f,
              0.0f);
  TrackButton(mMinigameButton.get(), "SelectorScreen_Survival_button", 0.0f, 0.0f);
  TrackButton(mPuzzleButton.get(), "SelectorScreen_Challenges_button", 0.0f, 0.0f);
  TrackButton(mSurvivalButton.get(), "SelectorScreen_ZenGarden_button", 0.0f, 0.0f);
  TrackButton(mZenGardenButton.get(),
              "SelectorScreen_BG_Right",
              144.0f + ZEN_GARDEN_HITBOX_OFFSET_X,
              384.0f + ZEN_GARDEN_HITBOX_OFFSET_Y);
  mZenGardenButton->mX += mX;
  mZenGardenButton->mY += mY;
  TrackButton(mMailboxButton.get(), "SelectorScreen_BG_Right", 103.0f, 417.0f);
  mMailboxButton->mX += mX;
  mMailboxButton->mY += mY;
  mMailboxButton->mMouseVisible = mSelectorState != SelectorAnimState::SELECTOR_OPEN &&
                                  mHasFocus && mSlideCounter == 0 && mApp->mPlayerInfo != nullptr;
  TrackButton(mOptionsButton.get(), "SelectorScreen_BG_Right", 494.0f, 434.0f);
  TrackButton(mQuitButton.get(), "SelectorScreen_BG_Right", 644.0f, 469.0f);
  TrackButton(mHelpButton.get(), "SelectorScreen_BG_Right", 576.0f, 458.0f);
  TrackButton(mAlmanacButton.get(), "SelectorScreen_BG_Right", 256.0f, 387.0f);
  TrackButton(mStoreButton.get(), "SelectorScreen_BG_Right", 334.0f, 441.0f);
  TrackButton(mAchievementsButton.get(), "SelectorScreen_BG_Left", 153.0f, 480.0f);
  TrackButton(mZombatarButton.get(), "woodsign3", 0.0f, 0.0f);
  TrackButton(mChangeUserButton.get(), "woodsign2", 24.0f, 10.0f);
  theSelectorReanim.SetImageOverride("woodsign2",
                                     (mChangeUserButton->mIsOver || mChangeUserButton->mIsDown)
                                         ? Sexy::IMAGE_REANIM_SELECTORSCREEN_WOODSIGN2_PRESS
                                         : nullptr);
  theSelectorReanim.SetImageOverride("woodsign3",
                                     (mZombatarButton->mIsOver || mZombatarButton->mIsDown)
                                         ? Sexy::IMAGE_REANIM_SELECTORSCREEN_WOODSIGN3_PRESS
                                         : nullptr);
}

bool GameSelector::IsAnyButtonHovered() const {
  return std::ranges::any_of(std::to_array({
                                 mMinigameButton.get(),
                                 mPuzzleButton.get(),
                                 mSurvivalButton.get(),
                                 mZenGardenButton.get(),
                                 mOptionsButton.get(),
                                 mQuitButton.get(),
                                 mHelpButton.get(),
                                 mAlmanacButton.get(),
                                 mStoreButton.get(),
                                 mAchievementsButton.get(),
                                 mZombatarButton.get(),
                                 mMailboxButton.get(),
                                 mChangeUserButton.get(),
                             }),
                             [](const NewLawnButton *theButton) { return theButton->mIsOver && !theButton->mDisabled; });
}

void GameSelector::TrackButton(DialogButton *theButton, const char *theTrackName, float theOffsetX, float theOffsetY) const {
  Reanimation *aSelectorReanim = mApp->ReanimationTryToGet(mSelectorReanimID);
  if (!aSelectorReanim) {
    return;
  }
  int const aTrackIndex = aSelectorReanim->FindTrackIndex(theTrackName);
  ReanimatorTransform aTransform;
  aSelectorReanim->GetCurrentTransform(aTrackIndex, &aTransform);

  theButton->mX = static_cast<int>(aTransform.mTransX + theOffsetX);
  theButton->mY = static_cast<int>(aTransform.mTransY + theOffsetY);
}

void GameSelector::AddedToManager(WidgetManager *theWidgetManager) {
  Widget::AddedToManager(theWidgetManager);

  theWidgetManager->AddWidget(mAdventureButton.get());
  theWidgetManager->AddWidget(mMinigameButton.get());
  theWidgetManager->AddWidget(mPuzzleButton.get());
  theWidgetManager->AddWidget(mOptionsButton.get());
  theWidgetManager->AddWidget(mQuitButton.get());
  theWidgetManager->AddWidget(mHelpButton.get());
  theWidgetManager->AddWidget(mStoreButton.get());
  theWidgetManager->AddWidget(mAlmanacButton.get());
  theWidgetManager->AddWidget(mSurvivalButton.get());
  theWidgetManager->AddWidget(mAchievementsButton.get());
  theWidgetManager->AddWidget(mZombatarButton.get());
  theWidgetManager->AddWidget(mZenGardenButton.get());
  theWidgetManager->AddWidget(mMailboxButton.get());
  theWidgetManager->AddWidget(mChangeUserButton.get());
  theWidgetManager->AddWidget(mOverlayWidget.get());
  theWidgetManager->AddWidget(mAchievementsWidget.get());
  if (mStatsHouseWidget) {
    theWidgetManager->AddWidget(mStatsHouseWidget.get());
  }
}

void GameSelector::RemovedFromManager(WidgetManager *theWidgetManager) {
  Widget::RemovedFromManager(theWidgetManager);

  theWidgetManager->RemoveWidget(mAdventureButton.get());
  theWidgetManager->RemoveWidget(mMinigameButton.get());
  theWidgetManager->RemoveWidget(mPuzzleButton.get());
  theWidgetManager->RemoveWidget(mOptionsButton.get());
  theWidgetManager->RemoveWidget(mQuitButton.get());
  theWidgetManager->RemoveWidget(mHelpButton.get());
  theWidgetManager->RemoveWidget(mStoreButton.get());
  theWidgetManager->RemoveWidget(mAlmanacButton.get());
  theWidgetManager->RemoveWidget(mSurvivalButton.get());
  theWidgetManager->RemoveWidget(mAchievementsButton.get());
  theWidgetManager->RemoveWidget(mZombatarButton.get());
  theWidgetManager->RemoveWidget(mZenGardenButton.get());
  theWidgetManager->RemoveWidget(mMailboxButton.get());
  theWidgetManager->RemoveWidget(mChangeUserButton.get());
  theWidgetManager->RemoveWidget(mOverlayWidget.get());
  theWidgetManager->RemoveWidget(mAchievementsWidget.get());
  if (mZombatarWidget) {
    theWidgetManager->RemoveWidget(mZombatarWidget.get());
  }
  if (mStatsHouseWidget) {
    theWidgetManager->RemoveWidget(mStatsHouseWidget.get());
  }
}

void GameSelector::OrderInManagerChanged() {
  if (mZombatarWidget) {
    mWidgetManager->PutInfront(mZombatarWidget.get(), this);
  }
  if (mStatsHouseWidget) {
    mWidgetManager->PutInfront(mStatsHouseWidget.get(), this);
  }
  mWidgetManager->PutInfront(mAchievementsWidget.get(), this);
  mWidgetManager->PutInfront(mOverlayWidget.get(), this);
  mWidgetManager->PutInfront(mAlmanacButton.get(), this);
  mWidgetManager->PutInfront(mStoreButton.get(), this);
  mWidgetManager->PutInfront(mHelpButton.get(), this);
  mWidgetManager->PutInfront(mQuitButton.get(), this);
  mWidgetManager->PutInfront(mOptionsButton.get(), this);
  mWidgetManager->PutInfront(mAdventureButton.get(), this);
  mWidgetManager->PutInfront(mMinigameButton.get(), this);
  mWidgetManager->PutInfront(mPuzzleButton.get(), this);
  mWidgetManager->PutInfront(mMailboxButton.get(), this);
  mWidgetManager->PutInfront(mZenGardenButton.get(), this);
  mWidgetManager->PutInfront(mSurvivalButton.get(), this);
  mWidgetManager->PutInfront(mAchievementsButton.get(), this);
  mWidgetManager->PutInfront(mZombatarButton.get(), this);
  mWidgetManager->PutInfront(mChangeUserButton.get(), this);
}

void GameSelector::KeyDown(KeyCode theKey) {
  if (mApp->mKonamiCheck->Check(theKey)) {
    mApp->PlayFoley(FoleyType::FOLEY_DROP);
    return;
  }
  if (mApp->mMustacheCheck->Check(theKey) || mApp->mMoustacheCheck->Check(theKey)) {
    mApp->PlayFoley(FoleyType::FOLEY_POLEVAULT);
    mApp->mMustacheMode = !mApp->mMustacheMode;
    return;
  }
  if (mApp->mSuperMowerCheck->Check(theKey) || mApp->mSuperMowerCheck2->Check(theKey)) {
    mApp->PlayFoley(FoleyType::FOLEY_ZAMBONI);
    mApp->mSuperMowerMode = !mApp->mSuperMowerMode;
    return;
  }
  if (mApp->mFutureCheck->Check(theKey)) {
    mApp->PlaySample(Sexy::SOUND_BOING);
    mApp->mFutureMode = !mApp->mFutureMode;
    return;
  }
  if (mApp->mPinataCheck->Check(theKey)) {
    if (mApp->CanDoPinataMode()) {
      mApp->PlayFoley(FoleyType::FOLEY_JUICY);
      mApp->mPinataMode = !mApp->mPinataMode;
      return;
    }
    mApp->PlaySample(Sexy::SOUND_BUZZER);
    return;
  }
  if (mApp->mDanceCheck->Check(theKey)) {
    if (mApp->CanDoDanceMode()) {
      mApp->PlayFoley(FoleyType::FOLEY_DANCER);
      mApp->mDanceMode = !mApp->mDanceMode;
      return;
    }
    mApp->PlaySample(Sexy::SOUND_BUZZER);
    return;
  }
  if (mApp->mDaisyCheck->Check(theKey)) {
    if (mApp->CanDoDaisyMode()) {
      mApp->PlaySample(Sexy::SOUND_LOADINGBAR_FLOWER);
      mApp->mDaisyMode = !mApp->mDaisyMode;
      return;
    }
    mApp->PlaySample(Sexy::SOUND_BUZZER);
    return;
  }
  if (mApp->mSukhbirCheck->Check(theKey)) {
    mApp->PlaySample(Sexy::SOUND_SUKHBIR);
    mApp->mSukhbirMode = !mApp->mSukhbirMode;
    return;
  }
}

void GameSelector::KeyChar(SexyChar theChar) {
  if (mStartingGame) {
    return;
  }

  if (mApp->mDebugKeysEnabled) {
    TodTraceAndLog("[LawnProject] - Selector cheat key '{:c}'", theChar);
    if (theChar == 'c' || theChar == 'C') {
      mMinigamesLocked = false;
      mPuzzleLocked = false;
      mSurvivalLocked = false;
      SyncButtons();
    } else if (theChar == 'u') {
      mApp->mPlayerInfo->mFinishedAdventure = 2;
      mApp->mPlayerInfo->AddCoins(50000);
      mApp->mPlayerInfo->mHasUsedCheatKeys = true;
      mApp->mPlayerInfo->mHasUnlockedMinigames = true;
      mApp->mPlayerInfo->mHasUnlockedPuzzleMode = true;
      mApp->mPlayerInfo->mHasUnlockedSurvivalMode = true;

      for (int i = 1; i < static_cast<int>(GameMode::NUM_GAME_MODES); i++) {
        if (i != static_cast<int>(GameMode::GAMEMODE_TREE_OF_WISDOM) && i != static_cast<int>(GameMode::GAMEMODE_SCARY_POTTER_ENDLESS) &&
            i != static_cast<int>(GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_ENDLESS) &&
            i != static_cast<int>(GameMode::GAMEMODE_SURVIVAL_ENDLESS_STAGE_3)) {
          mApp->mPlayerInfo->mChallengeRecords[i - 1] = 20;
        }
      }
      SyncProfile(true);

      mApp->EraseFile(GetSavedGameName(GameMode::GAMEMODE_ADVENTURE, mApp->mPlayerInfo->mId) + ".data");
    } else if (theChar == 'p' || theChar == 'P') {
      AddPreviewProfiles();
    }
  }
}

void GameSelector::MouseDown(int x, int y, int /*theClickCount*/) {
  for (int i = 0; i < 3; i++) {
    Reanimation *aFlowerReanim = mApp->ReanimationGet(mFlowerReanimID[i]);
    if (aFlowerReanim->mAnimRate <= 0.0f && Distance2D(x, y, FLOWER_CENTER[i][0], FLOWER_CENTER[i][1]) < 20.0f) {
      aFlowerReanim->mAnimRate = 24.0f;
      mApp->PlayFoley(FoleyType::FOLEY_LIMBS_POP);
    }
  }

  if (mApp->mTodCheatKeys && mStartingGame && mStartingGameCounter < 450) {
    mStartingGameCounter = 450;
  }
}

void GameSelector::ButtonMouseEnter(int theId) {
  if ((theId == GameSelector::GAME_SELECTOR_MINIGAME && mMinigamesLocked) ||
      (theId == GameSelector::GAME_SELECTOR_PUZZLE && mPuzzleLocked) ||
      (theId == GameSelector::GAME_SELECTOR_SURVIVAL && mSurvivalLocked)) {
    return;
  }

  mApp->PlayFoley(FoleyType::FOLEY_BLEEP);
}

void GameSelector::ButtonPress(int theId, int /*theClickCount*/) {
  if (theId == GAME_SELECTOR_STATS_HOUSE) {
    mApp->PlayFoley(FoleyType::FOLEY_CERAMIC);
  } else if (theId == GameSelector::GAME_SELECTOR_ADVENTURE || theId == GameSelector::GAME_SELECTOR_MINIGAME ||
             theId == GameSelector::GAME_SELECTOR_PUZZLE || theId == GameSelector::GAME_SELECTOR_SURVIVAL ||
             theId == GameSelector::GAME_SELECTOR_ZOMBATAR) {
    mApp->PlaySample(Sexy::SOUND_GRAVEBUTTON);
  } else {
    mApp->PlaySample(Sexy::SOUND_TAP);
  }
}

void GameSelector::ClickedAdventure() {
  if (mApp->IsTrialStageLocked() && (mLevel >= 25 || mApp->HasFinishedAdventure())) {
    if (mApp->LawnMessageBox(static_cast<int>(Dialogs::DIALOG_MESSAGE),
                             "[REPLAY_LEVEL_HEADER]",
                             "[REPLAY_LEVEL_BODY]",
                             "[DIALOG_BUTTON_YES]",
                             "[DIALOG_BUTTON_NO]",
                             Dialog::BUTTONS_YES_NO) == Dialog::ID_NO) {
      return;
    }

    mApp->mPlayerInfo->mLevel = 24;
    mApp->mPlayerInfo->mFinishedAdventure = 0;
    mApp->EraseFile(GetSavedGameName(GameMode::GAMEMODE_ADVENTURE, mApp->mPlayerInfo->mId));
  }

  mApp->mMusic->StopAllMusic();
  mApp->PlaySample(Sexy::SOUND_LOSEMUSIC);
  mStartingGame = true;
  mAdventureButton->SetDisabled(true);
  mMinigameButton->SetDisabled(true);
  mPuzzleButton->SetDisabled(true);
  mOptionsButton->SetDisabled(true);
  mQuitButton->SetDisabled(true);
  mHelpButton->SetDisabled(true);
  mChangeUserButton->SetDisabled(true);
  mStoreButton->SetDisabled(true);
  mAlmanacButton->SetDisabled(true);
  mSurvivalButton->SetDisabled(true);
  mAchievementsButton->SetDisabled(true);
  mZombatarButton->SetDisabled(true);
  mZenGardenButton->SetDisabled(true);
  mMailboxButton->SetDisabled(true);

  Reanimation *aHandReanim = mApp->AddReanimation(-70.0f, 10.0f, 0, ReanimationType::REANIM_ZOMBIE_HAND);
  aHandReanim->mLoopType = ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD;
  mHandReanimID = mApp->ReanimationGetID(aHandReanim);
  mApp->PlayFoley(FoleyType::FOLEY_DIRT_RISE);
  for (int i = 0; i < aHandReanim->mDefinition->mTrackCount; i++) {
    if (CompareNoCase(aHandReanim->mDefinition->mTracks[i].mName, "rock", 4) == 0) {
      aHandReanim->mTrackInstances[i].mIgnoreClipRect = true;
    }
  }
}

bool GameSelector::ShouldDoZenTuturialBeforeAdventure() const {
  return !mApp->HasFinishedAdventure() && mApp->mPlayerInfo->GetLevel() == 45 &&
         mApp->mPlayerInfo->mNumPottedPlants == 0;
}

void GameSelector::ButtonDepress(int theId) {
  if (theId == GameSelector::GAME_SELECTOR_MINIGAME && mMinigamesLocked) {
    mApp->LawnMessageBox(static_cast<int>(Dialogs::DIALOG_MESSAGE),
                         "[MODE_LOCKED]",
                         "[MINIGAME_LOCKED_MESSAGE]",
                         "[DIALOG_BUTTON_OK]",
                         "",
                         Dialog::BUTTONS_FOOTER);
    return;
  }
  if (theId == GameSelector::GAME_SELECTOR_PUZZLE && mPuzzleLocked) {
    mApp->LawnMessageBox(static_cast<int>(Dialogs::DIALOG_MESSAGE),
                         "[MODE_LOCKED]",
                         "[PUZZLE_LOCKED_MESSAGE]",
                         "[DIALOG_BUTTON_OK]",
                         "",
                         Dialog::BUTTONS_FOOTER);
    return;
  }
  if (theId == GameSelector::GAME_SELECTOR_SURVIVAL && mSurvivalLocked) {
    mApp->LawnMessageBox(static_cast<int>(Dialogs::DIALOG_MESSAGE),
                         "[MODE_LOCKED]",
                         "[SURVIVAL_LOCKED_MESSAGE]",
                         "[DIALOG_BUTTON_OK]",
                         "",
                         Dialog::BUTTONS_FOOTER);
    return;
  }

  switch (theId) {
  case GameSelector::GAME_SELECTOR_ADVENTURE:
    ClickedAdventure();
    break;
  case GameSelector::GAME_SELECTOR_MINIGAME:
    mApp->KillGameSelector();
    mApp->ShowChallengeScreen(ChallengePage::CHALLENGE_PAGE_CHALLENGE);
    break;
  case GameSelector::GAME_SELECTOR_PUZZLE:
    mApp->KillGameSelector();
    mApp->ShowChallengeScreen(ChallengePage::CHALLENGE_PAGE_PUZZLE);
    break;
  case GameSelector::GAME_SELECTOR_SURVIVAL:
    mApp->KillGameSelector();
    mApp->ShowChallengeScreen(ChallengePage::CHALLENGE_PAGE_SURVIVAL);
    break;
  case GameSelector::GAME_SELECTOR_QUIT:
    mApp->ConfirmQuit();
    break;
  case GameSelector::GAME_SELECTOR_HELP:
    mApp->KillGameSelector();
    mApp->ShowAwardScreen(AwardType::AWARD_HELP_ZOMBIENOTE);
    break;
  case GameSelector::GAME_SELECTOR_OPTIONS:
    mApp->DoNewOptions(true);
    break;
  case GameSelector::GAME_SELECTOR_CHANGE_USER:
    mApp->DoUserDialog();
    break;
  case GameSelector::GAME_SELECTOR_STORE: {
    StoreScreen *aStore = mApp->ShowStoreScreen();
    aStore->WaitForResult(true);
    if (aStore->mGoToTreeNow) {
      mApp->KillGameSelector();
      mApp->PreNewGame(GameMode::GAMEMODE_TREE_OF_WISDOM, false);
    } else {
      mApp->mMusic->MakeSureMusicIsPlaying(MusicTune::MUSIC_TUNE_TITLE_CRAZY_DAVE_MAIN_THEME);
    }

    break;
  }
  case GameSelector::GAME_SELECTOR_ALMANAC:
    mApp->DoAlmanacDialog()->WaitForResult(true);
    mApp->mMusic->MakeSureMusicIsPlaying(MusicTune::MUSIC_TUNE_TITLE_CRAZY_DAVE_MAIN_THEME);
    break;
  case GameSelector::GAME_SELECTOR_ZEN_GARDEN:
    mApp->KillGameSelector();
    mApp->PreNewGame(GameMode::GAMEMODE_CHALLENGE_ZEN_GARDEN, false);
    if (ShouldDoZenTuturialBeforeAdventure()) {
      mApp->mZenGarden->SetupForZenTutorial();
    }
    break;
  case GameSelector::GAME_SELECTOR_ACHIEVEMENTS:
    SlideTo(0, -mApp->mHeight);
    mWidgetManager->SetFocus(mAchievementsWidget.get());
    break;
  case GameSelector::GAME_SELECTOR_ZOMBATAR:
    if (mApp->mPlayerInfo->mAcceptedZombatarTOS) {
      ShowZombatar();
    } else {
      mApp->ShowZombatarTOS();
    }

    break;
  case GAME_SELECTOR_STATS_HOUSE:
    ShowStatsHouse();
    break;
  default:
    break;
  }
}

void GameSelector::AddPreviewProfiles() const {
  PlayerInfo *aProfile = nullptr;

  aProfile = mApp->mProfileMgr->AddProfile("1 Day");
  if (aProfile) {
    aProfile->mLevel = 1;
    aProfile->SaveDetails();
  }

  aProfile = mApp->mProfileMgr->AddProfile("2 Night");
  if (aProfile) {
    aProfile->mLevel = 11;
    aProfile->SaveDetails();
  }

  aProfile = mApp->mProfileMgr->AddProfile("3 Pool");
  if (aProfile) {
    aProfile->mLevel = 21;
    aProfile->mHasUnlockedMinigames = true;
    aProfile->mCoins = 400;
    aProfile->mPurchases[StoreItem::STORE_ITEM_PACKET_UPGRADE] = 1;
    aProfile->SaveDetails();
  }

  aProfile = mApp->mProfileMgr->AddProfile("4 Fog");
  if (aProfile) {
    aProfile->mLevel = 31;
    aProfile->mHasUnlockedMinigames = true;
    aProfile->mPurchases[StoreItem::STORE_ITEM_PACKET_UPGRADE] = 2;
    aProfile->mPurchases[StoreItem::STORE_ITEM_POOL_CLEANER] = 1;
    aProfile->mCoins = 400;
    aProfile->SaveDetails();
  }

  aProfile = mApp->mProfileMgr->AddProfile("5 Roof");
  if (aProfile) {
    aProfile->mLevel = 41;
    aProfile->mHasUnlockedMinigames = true;
    aProfile->mHasUnlockedPuzzleMode = true;
    aProfile->mPurchases[StoreItem::STORE_ITEM_PACKET_UPGRADE] = 2;
    aProfile->mPurchases[StoreItem::STORE_ITEM_POOL_CLEANER] = 1;
    aProfile->mCoins = 500;
    aProfile->SaveDetails();
  }

  aProfile = mApp->mProfileMgr->AddProfile("Complete");
  if (aProfile) {
    aProfile->mLevel = 1;
    aProfile->mFinishedAdventure = 1;
    aProfile->mHasUnlockedMinigames = true;
    aProfile->mHasUnlockedPuzzleMode = true;
    aProfile->mHasUnlockedSurvivalMode = true;
    aProfile->mPurchases[StoreItem::STORE_ITEM_PACKET_UPGRADE] = 2;
    aProfile->mPurchases[StoreItem::STORE_ITEM_POOL_CLEANER] = 1;
    aProfile->mPurchases[StoreItem::STORE_ITEM_ROOF_CLEANER] = 1;
    aProfile->mCoins = 1000;
    aProfile->SaveDetails();
  }

  aProfile = mApp->mProfileMgr->AddProfile("Full Unlock");
  if (aProfile) {
    aProfile->mLevel = 1;
    aProfile->mFinishedAdventure = 1;
    aProfile->AddCoins(50000);
    aProfile->mPurchases[StoreItem::STORE_ITEM_FERTILIZER] = PURCHASE_COUNT_OFFSET + 5;
    aProfile->mPurchases[StoreItem::STORE_ITEM_BUG_SPRAY] = PURCHASE_COUNT_OFFSET + 5;
    aProfile->mPurchases[StoreItem::STORE_ITEM_CHOCOLATE] = PURCHASE_COUNT_OFFSET + 5;
    aProfile->mPurchases[StoreItem::STORE_ITEM_TREE_FOOD] = PURCHASE_COUNT_OFFSET + 5;
    aProfile->mHasUnlockedMinigames = true;
    aProfile->mHasUnlockedPuzzleMode = true;
    aProfile->mPurchases[StoreItem::STORE_ITEM_PLANT_GATLINGPEA] = 1;
    aProfile->mPurchases[StoreItem::STORE_ITEM_PLANT_TWINSUNFLOWER] = 1;
    aProfile->mPurchases[StoreItem::STORE_ITEM_PLANT_GLOOMSHROOM] = 1;
    aProfile->mPurchases[StoreItem::STORE_ITEM_PLANT_CATTAIL] = 1;
    aProfile->mPurchases[StoreItem::STORE_ITEM_PLANT_WINTERMELON] = 1;
    aProfile->mPurchases[StoreItem::STORE_ITEM_PLANT_GOLD_MAGNET] = 1;
    aProfile->mPurchases[StoreItem::STORE_ITEM_PLANT_SPIKEROCK] = 1;
    aProfile->mPurchases[StoreItem::STORE_ITEM_PLANT_COBCANNON] = 1;
    aProfile->mPurchases[StoreItem::STORE_ITEM_PLANT_IMITATER] = 1;
    aProfile->mPurchases[StoreItem::STORE_ITEM_PACKET_UPGRADE] = 3;
    aProfile->mPurchases[StoreItem::STORE_ITEM_POOL_CLEANER] = 1;
    aProfile->mPurchases[StoreItem::STORE_ITEM_ROOF_CLEANER] = 1;
    aProfile->mPurchases[StoreItem::STORE_ITEM_PHONOGRAPH] = 1;
    aProfile->mPurchases[StoreItem::STORE_ITEM_GARDENING_GLOVE] = 1;
    aProfile->mPurchases[StoreItem::STORE_ITEM_MUSHROOM_GARDEN] = 1;
    aProfile->mPurchases[StoreItem::STORE_ITEM_WHEEL_BARROW] = 1;
    aProfile->mPurchases[StoreItem::STORE_ITEM_AQUARIUM_GARDEN] = 1;
    aProfile->mPurchases[StoreItem::STORE_ITEM_TREE_OF_WISDOM] = 1;

    aProfile->mChallengeRecords[static_cast<int>(GameMode::GAMEMODE_TREE_OF_WISDOM) - 1] = 1;
    for (int i = 1; i < static_cast<int>(GameMode::NUM_GAME_MODES); i++) {
      if (i != static_cast<int>(GameMode::GAMEMODE_TREE_OF_WISDOM) && i != static_cast<int>(GameMode::GAMEMODE_SCARY_POTTER_ENDLESS) &&
          i != static_cast<int>(GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_ENDLESS) &&
          i != static_cast<int>(GameMode::GAMEMODE_SURVIVAL_ENDLESS_STAGE_3)) {
        aProfile->mChallengeRecords[i - 1] = 20;
      }
    }

    for (int i = 0; i < static_cast<int>(AchievementID::NUM_ACHIEVEMENT_TYPES); i++) {
      aProfile->mShownAchievements[i] = true;
      aProfile->mEarnedAchievements[i] = true;
    }

    aProfile->SaveDetails();
  }
  mApp->mProfileMgr->Save();
  mApp->mAchievements->SyncAchievements();
}

void GameSelector::ShowZombatar() {
  if (mZombatarWidget == nullptr) {
    mZombatarWidget = std::make_unique<ZombatarWidget>(mApp);
    mZombatarWidget->Move(mX + mApp->GetScreenWidth(), mY);
    mWidgetManager->AddWidget(mZombatarWidget.get());
    OrderInManagerChanged();
  }
  SlideTo(-mApp->GetScreenWidth(), 0);
  mWidgetManager->SetFocus(mZombatarWidget.get());
}

void GameSelector::ShowStatsHouse() {
  if (!mApp->mPlayerInfo || mSlideCounter > 0) {
    return;
  }
  if (mStatsHouseWidget == nullptr) {
    if (!TodLoadResources("DelayLoad_StatsHouse")) {
      return;
    }
    mStatsHouseWidget = std::make_unique<StatsHouseWidget>(mApp);
    mStatsHouseWidget->Move(mX - mApp->GetScreenWidth(), mY);
    mWidgetManager->AddWidget(mStatsHouseWidget.get());
    OrderInManagerChanged();
  } else {
    mStatsHouseWidget->SyncStats();
  }
  SlideTo(mApp->GetScreenWidth(), 0);
  mWidgetManager->SetFocus(mStatsHouseWidget.get());
}

void GameSelector::SlideTo(int theX, int theY) {
  mSlideCounter = gSlideStartTime;
  mDestX = theX;
  mDestY = theY;
  mStartX = mX;
  mStartY = mY;
}
