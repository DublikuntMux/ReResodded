#include "LawnApp.hpp"

#include <algorithm>
#include <array>
#include <atomic>
#include <cstdint>
#include <format>
#include <memory>
#include <random>
#include <utility>

#include "Common/ConstEnums.hpp"
#include "Common/GameConstants.hpp"
#include "Common/LawnCommon.hpp"
#include "Common/Resources.hpp"
#include "Gameplay/AdventureLevels.hpp"
#include "Gameplay/Board.hpp"
#include "Gameplay/Challenge.hpp"
#include "Gameplay/Cutscene.hpp"
#include "Gameplay/GameModes.hpp"
#include "Gameplay/ZenGarden.hpp"
#include "Graphics/PoolEffect.hpp"
#include "Graphics/ReanimationLawn.hpp"
#include "Objects/Plant.hpp"
#include "Objects/PlantType.hpp"
#include "Objects/Zombie.hpp"
#include "Objects/ZombieType.hpp"
#include "Save/PlayerInfo.hpp"
#include "Save/ProfileMgr.hpp"
#include "Save/SaveGame.hpp"
#include "SexyAppFramework/Checkbox.hpp"
#include "SexyAppFramework/Color.hpp"
#include "SexyAppFramework/Common.hpp"
#include "SexyAppFramework/Dialog.hpp"
#include "SexyAppFramework/EnumUtils.hpp"
#include "SexyAppFramework/Graphics.hpp"
#include "SexyAppFramework/Insets.hpp"
#include "SexyAppFramework/KeyCodes.hpp"
#include "SexyAppFramework/PerfTimer.hpp"
#include "SexyAppFramework/Rect.hpp"
#include "SexyAppFramework/Registry.hpp"
#include "SexyAppFramework/ResourceManager.hpp"
#include "SexyAppFramework/SEHCatcher.hpp"
#include "SexyAppFramework/SexyAppBase.hpp"
#include "SexyAppFramework/Version.hpp"
#include "SexyAppFramework/WidgetManager.hpp"
#include "System/Achievements.hpp"
#include "System/Music.hpp"
#include "System/TypingCheck.hpp"
#include "TodLib/Attachment.hpp"
#include "TodLib/EffectSystem.hpp"
#include "TodLib/FilterEffect.hpp"
#include "TodLib/Reanimator.hpp"
#include "TodLib/TodCommon.hpp"
#include "TodLib/TodDebug.hpp"
#include "TodLib/TodFoley.hpp"
#include "TodLib/TodParticle.hpp"
#include "TodLib/TodStringFile.hpp"
#include "TodLib/Trail.hpp"
#include "Widget/AlmanacDialog.hpp"
#include "Widget/AwardScreen.hpp"
#include "Widget/ChallengeScreen.hpp"
#include "Widget/CheatDialog.hpp"
#include "Widget/ContinueDialog.hpp"
#include "Widget/CreditScreen.hpp"
#include "Widget/GameButton.hpp"
#include "Widget/GameSelector.hpp"
#include "Widget/LawnDialog.hpp"
#include "Widget/NewOptionsDialog.hpp"
#include "Widget/NewUserDialog.hpp"
#include "Widget/SeedChooserScreen.hpp"
#include "Widget/StoreScreen.hpp"
#include "Widget/TitleScreen.hpp"
#include "Widget/UserDialog.hpp"
#include "Widget/ZombatarTOS.hpp"
#include "Widget/ZombatarWidget.hpp"

#if LAWN_DEBUG_TOOLS
#include "ResoddedFramework/DebuggerWindow.hpp"
#endif
#include <ctime>

#include "ResoddedFramework/SettingsDialog.hpp"
#include "ResoddedFramework/UpdateChecker.hpp"

using namespace Sexy;

bool gIsPartnerBuild = false;
bool gSlowMo = false;
bool gFastMo = false;
LawnApp *gLawnApp = nullptr;
int gSlowMoCounter = 0;

bool LawnGetCloseRequest() {
  if (gLawnApp == nullptr) {
    return false;
  }

  return gLawnApp->mCloseRequest;
}

bool LawnHasUsedCheatKeys() {
  return (gLawnApp != nullptr) && (gLawnApp->mPlayerInfo != nullptr) && gLawnApp->mPlayerInfo->mHasUsedCheatKeys;
}

LawnApp::LawnApp() : mAppRandSeed(static_cast<unsigned int>(std::time(nullptr))) {
  mWidth = BOARD_WIDTH;
  mHeight = BOARD_HEIGHT;
  mSideWidth = WIDE_SCREEN_SIDE;
  mMusicVolume = 0.85;
  mSfxVolume = 0.5525;
  mAutoStartLoadingThread = false;
  mDebugKeysEnabled = false;

  mProdName = "PlantsVsZombies";
  std::string aTitleName = "Plants vs. Zombies";
#ifdef _DEBUG
  aTitleName += std::format(" BETA {} ", gVersion.ToString());
#endif

  mTitle = aTitleName;
  mCustomCursorsEnabled = true;
  mLastLevelStats = std::make_unique<LevelStats>();
  mCompletedLoadingThreadTasks = 0;
  mProfileMgr = std::make_unique<ProfileMgr>();
  mResourceManager = std::make_unique<TodResourceManager>(this);

#ifdef _DEBUG
  mDebugKeysEnabled = true;
#endif
}

LawnApp::~LawnApp() {
  if (mBoard) {
    WriteCurrentUserConfig();

    mBoardResult = BoardResult::BOARDRESULT_QUIT_APP;
    mBoard->TryToSaveGame();
    mWidgetManager->RemoveWidget(mBoard);
    mBoardOwner.reset();
    mBoard = nullptr;
  }

  // Screens reach back into the app while they are destroyed, so they go before its other members.
  auto const aDestroyScreen = [this](auto &theScreen) {
    if (theScreen) {
      mWidgetManager->RemoveWidget(theScreen.get());
      theScreen.reset();
    }
  };
  aDestroyScreen(mTitleScreen);
  aDestroyScreen(mGameSelector);
  aDestroyScreen(mChallengeScreen);
  aDestroyScreen(mSeedChooserScreen);
  aDestroyScreen(mAwardScreen);
  aDestroyScreen(mCreditScreen);

  mResourceManager->DeleteResources("");
#ifdef _DEBUG
  BetaSubmit(true);
#endif
}

void LawnApp::Shutdown() {
  if (mLoadingThreadStarted && !mLoadingThreadCompleted) {
    mLoadingFailed = true;
    return;
  }

  if (!mShutdown) {
    for (int i = 0; i < static_cast<int>(Dialogs::NUM_DIALOGS); i++) {
      KillDialog(i);
    }

    if (mBoard) {
      mBoardResult = BoardResult::BOARDRESULT_QUIT_APP;
      mBoard->TryToSaveGame();
      KillBoard();
      WriteCurrentUserConfig();
    }

    ProcessSafeDeleteList();

    mPoolEffect.reset();
    mZenGarden.reset();
    mEffectSystem.reset();
    mReanimatorCache.reset();

    FilterEffectDisposeForApp();
    TodParticleFreeDefinitions();
    ReanimatorFreeDefinitions();
    TrailFreeDefinitions();
    TodFoleyDispose();
    UpdateRegisterInfo();
    SexyAppBase::Shutdown();
  }
}

void LawnApp::KillBoard() {
  FinishModelessDialogs();
  KillSeedChooserScreen();
  if (mBoard) {
#ifdef _DEBUG
    BetaRecordLevelStats();
#endif
    mBoard->DisposeBoard();
    mWidgetManager->RemoveWidget(mBoard);
    SafeDeleteWidget(std::move(mBoardOwner));
    mBoard = nullptr;
  }

  SetCursor(CURSOR_POINTER);
}

bool LawnApp::CanPauseNow() {
  if (mBoard == nullptr) {
    return false;
  }

  if (mSeedChooserScreen && mSeedChooserScreen->mMouseVisible) {
    return false;
  }

  if (mBoard->mCompletion.mBoardFadeOutCounter >= 0) {
    return false;
  }

  if (mCrazyDaveState != CrazyDaveState::CRAZY_DAVE_OFF) {
    return false;
  }

  if (HasTrait(GameModeTraits::GARDEN)) {
    return false;
  }

  return GetDialogCount() <= 0;
}

void LawnApp::GotFocus() {
}

void LawnApp::LostFocus() {
  if (!mTodCheatKeys && CanPauseNow()) {
    DoPauseDialog();
  }
}

void LawnApp::WriteToRegistry() {
  if (mPlayerInfo) {
    mRegistry->WriteString("CurUser", mPlayerInfo->mName);
    mPlayerInfo->SaveDetails();
  }

  SexyAppBase::WriteToRegistry();
}

void LawnApp::ReadFromRegistry() {
  SexyAppBase::ReadFromRegistry();
}

Insets LawnApp::GetSideInsets() {
  return {.mLeft = -mSideWidth, .mRight = -mSideWidth};
}

void LawnApp::DrawSideBars(Graphics *g) {
  Graphics aSideG(*g);
  aSideG.ClearClipRect();
  aSideG.SetColor(Color::BLACK);
  aSideG.FillRect(-mSideWidth, 0, mSideWidth, mHeight);
  aSideG.FillRect(mWidth, 0, mSideWidth, mHeight);
}

void LawnApp::DrawBackground(Graphics *g, Image *theImage) {
  DrawSideBars(g);
  Graphics aWideG(*g);
  aWideG.ClearClipRect();
  aWideG.DrawImage(theImage, (mWidth - theImage->mWidth) / 2, 0);
}

bool LawnApp::WriteCurrentUserConfig() const {
  if (mPlayerInfo) {
    mPlayerInfo->SaveDetails();
  }

  return true;
}

void LawnApp::PreNewGame(GameMode theGameMode, bool theLookForSavedGame) {
  mGameMode = theGameMode;
  if (theLookForSavedGame && TryLoadGame()) {
    return;
  }

  std::string const aFileName = GetSavedGameName(mGameMode, mPlayerInfo->mId);
  EraseFile(aFileName + ".data");
  NewGame();
}

void LawnApp::MakeNewBoard() {
  KillBoard();
  ReleaseLargeImageBits(); // of the menus
  mBoardOwner = std::make_unique<Board>(this);
  mBoard->Resize(0, 0, mWidth, mHeight);
  mWidgetManager->AddWidget(mBoard);
  mWidgetManager->BringToBack(mBoard);
  mWidgetManager->SetFocus(mBoard);
}

void LawnApp::StartPlaying() {
  KillSeedChooserScreen();
  mBoard->StartLevel();
  mGameScene = GameScenes::SCENE_PLAYING;
}

bool LawnApp::SaveFileExists() {
  std::string const aFileName = GetSavedGameName(GameMode::GAMEMODE_ADVENTURE, mPlayerInfo->mId);
  return FileExists(aFileName + ".data");
}

bool LawnApp::TryLoadGame() {
  std::string const aSaveName = GetSavedGameName(mGameMode, mPlayerInfo->mId);
  mMusic->StopAllMusic();

  if (FileExists(aSaveName + ".data")) {
    MakeNewBoard();
    if (mBoard->LoadGame(aSaveName)) {
      mFirstTimeGameSelector = false;
      DoContinueDialog();
      return true;
    }

    KillBoard();
  }

  return false;
}

void LawnApp::NewGame() {
  mFirstTimeGameSelector = false;

  MakeNewBoard();
  mBoard->InitLevel();
  mBoardResult = BoardResult::BOARDRESULT_NONE;
  mGameScene = GameScenes::SCENE_LEVEL_INTRO;

  ShowSeedChooserScreen();
  mBoard->mCutScene->StartLevelIntro();
}

void LawnApp::ShowGameSelector() {
  KillBoard();
  if (mGameSelector) {
    mWidgetManager->RemoveWidget(mGameSelector.get());
    SafeDeleteWidget(std::move(mGameSelector));
  }

  mGameScene = GameScenes::SCENE_MENU;
  mGameSelector = std::make_unique<GameSelector>(this);
  mGameSelector->Resize(0, 0, mWidth, mHeight);
  mWidgetManager->AddWidget(mGameSelector.get());
  mWidgetManager->BringToBack(mGameSelector.get());
  mWidgetManager->SetFocus(mGameSelector.get());
}

void LawnApp::KillGameSelector() {
  if (mGameSelector) {
    mWidgetManager->RemoveWidget(mGameSelector.get());
    SafeDeleteWidget(std::move(mGameSelector));
  }
}

void LawnApp::ShowAwardScreen(AwardType theAwardType) {
  mGameScene = GameScenes::SCENE_AWARD;
  mAwardScreen = std::make_unique<AwardScreen>(this, theAwardType);
  mAwardScreen->Resize(0, 0, mWidth, mHeight);
  mWidgetManager->AddWidget(mAwardScreen.get());
  mWidgetManager->BringToBack(mAwardScreen.get());
  mWidgetManager->SetFocus(mAwardScreen.get());
}

void LawnApp::KillAwardScreen() {
  if (mAwardScreen) {
    mWidgetManager->RemoveWidget(mAwardScreen.get());
    SafeDeleteWidget(std::move(mAwardScreen));
  }
}

void LawnApp::ShowCreditScreen() {
  mGameScene = GameScenes::SCENE_CREDIT;
  mCreditScreen = std::make_unique<CreditScreen>(this);
  mCreditScreen->Resize(0, 0, mWidth, mHeight);
  mWidgetManager->AddWidget(mCreditScreen.get());
  mWidgetManager->BringToBack(mCreditScreen.get());
  mWidgetManager->SetFocus(mCreditScreen.get());
}

void LawnApp::KillCreditScreen() {
  if (mCreditScreen) {
    mWidgetManager->RemoveWidget(mCreditScreen.get());
    SafeDeleteWidget(std::move(mCreditScreen));
  }
}

void LawnApp::ShowZombatarTOS() {
  auto aNewDialog = std::make_unique<ZombatarTOS>(this);
  ZombatarTOS *aDialog = aNewDialog.get();
  CenterDialog(aDialog, aDialog->mWidth, aDialog->mHeight);
  AddDialog(static_cast<int>(Dialogs::DIALOG_ZOMBATAR_TOS), std::move(aNewDialog));
  mWidgetManager->SetFocus(aDialog);
}

void LawnApp::ShowChallengeScreen(ChallengePage thePage) {
  mGameScene = GameScenes::SCENE_CHALLENGE;
  mChallengeScreen = std::make_unique<ChallengeScreen>(this, thePage);
  mChallengeScreen->Resize(0, 0, mWidth, mHeight);
  mWidgetManager->AddWidget(mChallengeScreen.get());
  mWidgetManager->BringToBack(mChallengeScreen.get());
  mWidgetManager->SetFocus(mChallengeScreen.get());
}

void LawnApp::KillChallengeScreen() {
  if (mChallengeScreen) {
    mWidgetManager->RemoveWidget(mChallengeScreen.get());
    SafeDeleteWidget(std::move(mChallengeScreen));
  }
}

StoreScreen *LawnApp::ShowStoreScreen() {
  TOD_ASSERT(!GetDialog((int)Dialogs::DIALOG_STORE));

  auto aNewStoreScreen = std::make_unique<StoreScreen>(this);
  StoreScreen *aStoreScreen = aNewStoreScreen.get();
  AddDialog(std::move(aNewStoreScreen));
  mWidgetManager->SetFocus(aStoreScreen);

  return aStoreScreen;
}

void LawnApp::KillStoreScreen() {
  if (GetDialog(static_cast<int>(Dialogs::DIALOG_STORE))) {
    KillDialog(static_cast<int>(Dialogs::DIALOG_STORE));
    ClearUpdateBacklog(false);
  }
}

void LawnApp::ShowSeedChooserScreen() {
  TOD_ASSERT(mSeedChooserScreen == nullptr);

  mSeedChooserScreen = std::make_unique<SeedChooserScreen>(this);
  mSeedChooserScreen->Resize(0, 0, mWidth, mHeight);
  mWidgetManager->AddWidget(mSeedChooserScreen.get());
  mWidgetManager->BringToBack(mSeedChooserScreen.get());
}

void LawnApp::KillSeedChooserScreen() {
  if (mSeedChooserScreen) {
    mWidgetManager->RemoveWidget(mSeedChooserScreen.get());
    SafeDeleteWidget(std::move(mSeedChooserScreen));
  }
}

void LawnApp::EndLevel() {
  KillBoard();
  if (IsAdventureMode()) {
    NewGame();
    return;
  }

  mFirstTimeGameSelector = true;

  MakeNewBoard();
  mBoard->InitLevel();
  mBoardResult = BoardResult::BOARDRESULT_NONE;
  mGameScene = GameScenes::SCENE_LEVEL_INTRO;
  ShowSeedChooserScreen();
  mBoard->mCutScene->StartLevelIntro();
}

void LawnApp::DoBackToMain() {
  mMusic->StopAllMusic();
  mSoundSystem->CancelPausedFoley();
  WriteCurrentUserConfig();
  KillNewOptionsDialog();
  KillBoard();
  ShowGameSelector();
}

void LawnApp::DoConfirmBackToMain() {
  LawnDialog *aDialog = static_cast<LawnDialog *>(DoDialog(static_cast<int>(Dialogs::DIALOG_CONFIRM_BACK_TO_MAIN), true, "[LEAVE_GAME_HEADER]",
                                                           "[LEAVE_GAME]", "", Dialog::BUTTONS_YES_NO));

  aDialog->mLawnYesButton->mLabel = TodStringTranslate("[LEAVE_BUTTON]");
  aDialog->mLawnNoButton->mLabel = TodStringTranslate("[DIALOG_BUTTON_CANCEL]");
}

void LawnApp::DoNewOptions(bool theFromGameSelector) {
  auto aNewDialog = std::make_unique<NewOptionsDialog>(this, theFromGameSelector);
  NewOptionsDialog *aDialog = aNewDialog.get();
  CenterDialog(aDialog, IMAGE_OPTIONS_MENUBACK->mWidth, IMAGE_OPTIONS_MENUBACK->mHeight);
  AddDialog(static_cast<int>(Dialogs::DIALOG_NEWOPTIONS), std::move(aNewDialog));
  mWidgetManager->SetFocus(aDialog);
}

AlmanacDialog *LawnApp::DoAlmanacDialog(SeedType theSeedType, ZombieType theZombieType) {
  PerfTimer aTimer;
  aTimer.Start();

  auto aNewDialog = std::make_unique<AlmanacDialog>(this);
  AlmanacDialog *aDialog = aNewDialog.get();
  AddDialog(static_cast<int>(Dialogs::DIALOG_ALMANAC), std::move(aNewDialog));
  mWidgetManager->SetFocus(aDialog);

  if (theSeedType != SeedType()) {
    aDialog->ShowPlant(theSeedType);
  } else if (theZombieType != ZombieType()) {
    aDialog->ShowZombie(theZombieType);
  }

  int aDuration = static_cast<int>(aTimer.GetDuration());
  TodTraceAndLog("[LawnProject] - almanac load time: {} ms", aDuration);

  return aDialog;
}

void LawnApp::DoContinueDialog() {
  auto aNewDialog = std::make_unique<ContinueDialog>(this);
  ContinueDialog *aDialog = aNewDialog.get();
  CenterDialog(aDialog, aDialog->mWidth, aDialog->mHeight);
  AddDialog(static_cast<int>(Dialogs::DIALOG_CONTINUE), std::move(aNewDialog));
}

void LawnApp::DoPauseDialog() {
  mBoard->Pause(true);

  LawnDialog *aDialog = static_cast<LawnDialog *>(DoDialog(static_cast<int>(Dialogs::DIALOG_PAUSED), true, "[GAME_PAUSED]", "[CLICK_TO_RESUME]",
                                                           "[RESUME_GAME]", Dialog::BUTTONS_FOOTER));

  aDialog->mReanimation->AddReanimation(72.0f, 42.0f, ReanimationType::REANIM_ZOMBIE_NEWSPAPER);
  aDialog->mSpaceAfterHeader = 155;
  aDialog->CalcSize(0, 10);
  CenterDialog(aDialog, aDialog->mWidth, aDialog->mHeight);
}

int LawnApp::LawnMessageBox(int theDialogId, const std::string &theHeaderName, const std::string &theLinesName,
                            const std::string &theButton1Name, const std::string &theButton2Name, int theButtonMode) {
  Widget *aOldFocus = mWidgetManager->mFocusWidget;

  auto *aDialog =
      static_cast<LawnDialog *>(DoDialog(theDialogId, true, theHeaderName, theLinesName, theButton1Name, theButtonMode));
  if (aDialog->mLawnYesButton) {
    aDialog->mLawnYesButton->mLabel = TodStringTranslate(theButton1Name);
  }
  if (aDialog->mLawnNoButton) {
    aDialog->mLawnNoButton->mLabel = TodStringTranslate(theButton2Name);
  }

  mWidgetManager->SetFocus(aDialog);
  int const aResult = aDialog->WaitForResult(true);
  mWidgetManager->SetFocus(aOldFocus);

  return aResult;
}

Dialog *LawnApp::DoDialog(int theDialogId, bool theIsModal, const std::string &theDialogHeader,
                          const std::string &theDialogLines, const std::string &theDialogFooter, int theButtonMode) {
  std::string const aHeader = TodStringTranslate(theDialogHeader);
  std::string const aLines = TodStringTranslate(theDialogLines);
  std::string const aFooter = TodStringTranslate(theDialogFooter);

  Dialog *aDialog = SexyAppBase::DoDialog(theDialogId, theIsModal, aHeader, aLines, aFooter, theButtonMode);
  if (mWidgetManager->mFocusWidget == nullptr) {
    mWidgetManager->mFocusWidget = aDialog;
  }

  return aDialog;
}

Dialog *LawnApp::DoDialogDelay(int theDialogId, bool theIsModal, const std::string &theDialogHeader,
                               const std::string &theDialogLines, const std::string &theDialogFooter, int theButtonMode) {
  auto *aDialog = static_cast<LawnDialog *>(SexyAppBase::DoDialog(theDialogId, theIsModal, theDialogHeader, theDialogLines,
                                                                  theDialogFooter, theButtonMode));
  aDialog->SetButtonDelay(30);
  return aDialog;
}

void LawnApp::DoUserDialog() {
  KillDialog(static_cast<int>(Dialogs::DIALOG_USERDIALOG));

  auto aNewDialog = std::make_unique<UserDialog>(this);
  UserDialog *aDialog = aNewDialog.get();
  CenterDialog(aDialog, aDialog->mWidth, aDialog->mHeight);
  AddDialog(static_cast<int>(Dialogs::DIALOG_USERDIALOG), std::move(aNewDialog));
  mWidgetManager->SetFocus(aDialog);
}

void LawnApp::FinishUserDialog(bool theIsYes) {
  const auto *aUserDialog = static_cast<const UserDialog *>(GetDialog(static_cast<int>(Dialogs::DIALOG_USERDIALOG)));
  if (aUserDialog) {
    if (theIsYes) {
      PlayerInfo *aProfile = mProfileMgr->GetProfile(aUserDialog->GetSelName());
      if (aProfile) {
        mPlayerInfo = aProfile;
        mWidgetManager->MarkAllDirty();

        if (mGameSelector) {
          mGameSelector->SyncProfile(true);
        }
      }
    }

    KillDialog(static_cast<int>(Dialogs::DIALOG_USERDIALOG));
  }
}

void LawnApp::DoCreateUserDialog() {
  KillDialog(static_cast<int>(Dialogs::DIALOG_CREATEUSER));

  auto aNewDialog = std::make_unique<NewUserDialog>(this, false);
  NewUserDialog *aDialog = aNewDialog.get();
  CenterDialog(aDialog, aDialog->mWidth, aDialog->mHeight);
  AddDialog(static_cast<int>(Dialogs::DIALOG_CREATEUSER), std::move(aNewDialog));
}

void LawnApp::FinishCreateUserDialog(bool theIsYes) {
  const auto *aNewUserDialog = static_cast<const NewUserDialog *>(GetDialog(static_cast<int>(Dialogs::DIALOG_CREATEUSER)));
  if (aNewUserDialog == nullptr) {
    return;
  }

  std::string const aName = aNewUserDialog->GetName();

  if (theIsYes ? aName.empty() : mPlayerInfo == nullptr) {
    DoDialog(static_cast<int>(Dialogs::DIALOG_CREATEUSERERROR), true, "[ENTER_YOUR_NAME]", "[USER_ERROR_MESSAGE]",
             "[DIALOG_BUTTON_OK]", Dialog::BUTTONS_FOOTER);
  } else if (!theIsYes) {
    KillDialog(static_cast<int>(Dialogs::DIALOG_CREATEUSER));
  } else {
    PlayerInfo *aProfile = mProfileMgr->AddProfile(aName);
    if (aProfile == nullptr) {
      DoDialog(static_cast<int>(Dialogs::DIALOG_CREATEUSERERROR), true, "[NAME_CONFLICT]", "[ENTER_UNIQUE_PLAYER_NAME]",
               "[DIALOG_BUTTON_OK]", Dialog::BUTTONS_FOOTER);
    } else {
      mProfileMgr->Save();
      mPlayerInfo = aProfile;

      KillDialog(static_cast<int>(Dialogs::DIALOG_USERDIALOG));
      KillDialog(static_cast<int>(Dialogs::DIALOG_CREATEUSER));
      mWidgetManager->MarkAllDirty();

      if (mGameSelector) {
        mGameSelector->SyncProfile(true);
      }
    }
  }
}

void LawnApp::DoConfirmDeleteUserDialog(const std::string &theName) {
  KillDialog(static_cast<int>(Dialogs::DIALOG_CONFIRMDELETEUSER));
  DoDialog(static_cast<int>(Dialogs::DIALOG_CONFIRMDELETEUSER), true, "[ARE_YOU_SURE]",
           StrFormat(TodStringTranslate("[DELETE_USER_WARNING]").c_str(), theName.c_str()), "",
           Dialog::BUTTONS_YES_NO);
}

void LawnApp::FinishConfirmDeleteUserDialog(bool theIsYes) {
  KillDialog(static_cast<int>(Dialogs::DIALOG_CONFIRMDELETEUSER));
  auto *aUserDialog = static_cast<UserDialog *>(GetDialog(static_cast<int>(Dialogs::DIALOG_USERDIALOG)));
  if (aUserDialog == nullptr) {
    return;
  }

  mWidgetManager->SetFocus(aUserDialog);

  if (!theIsYes) {
    return;
  }

  std::string const aCurName = mPlayerInfo ? mPlayerInfo->mName : "";
  std::string const aName = aUserDialog->GetSelName();
  if (aName == aCurName) {
    mPlayerInfo = nullptr;
  }

  mProfileMgr->DeleteProfile(aName);
  aUserDialog->FinishDeleteUser();
  if (mPlayerInfo == nullptr) {
    mPlayerInfo = mProfileMgr->GetProfile(aUserDialog->GetSelName());
    if (mPlayerInfo == nullptr) {
      mPlayerInfo = mProfileMgr->GetAnyProfile();
    }
  }

  mProfileMgr->Save();
  if (mPlayerInfo == nullptr) {
    DoCreateUserDialog();
  }

  mWidgetManager->MarkAllDirty();
  if (mGameSelector != nullptr) {
    mGameSelector->SyncProfile(true);
  }
}

void LawnApp::DoRenameUserDialog(const std::string &theName) {
  KillDialog(static_cast<int>(Dialogs::DIALOG_RENAMEUSER));

  auto aNewDialog = std::make_unique<NewUserDialog>(this, true);
  NewUserDialog *aDialog = aNewDialog.get();
  CenterDialog(aDialog, aDialog->mWidth, aDialog->mHeight);
  aDialog->SetName(theName);
  AddDialog(static_cast<int>(Dialogs::DIALOG_RENAMEUSER), std::move(aNewDialog));
}

void LawnApp::FinishRenameUserDialog(bool theIsYes) {
  auto *aUserDialog = static_cast<UserDialog *>(GetDialog(static_cast<int>(Dialogs::DIALOG_USERDIALOG)));
  if (!theIsYes) {
    KillDialog(static_cast<int>(Dialogs::DIALOG_RENAMEUSER));
    mWidgetManager->SetFocus(aUserDialog);
    return;
  }

  const auto *aNewUserDialog = static_cast<const NewUserDialog *>(GetDialog(static_cast<int>(Dialogs::DIALOG_RENAMEUSER)));
  if (aUserDialog == nullptr || aNewUserDialog == nullptr) {
    return;
  }

  std::string const anOldName = aUserDialog->GetSelName();
  std::string const aNewName = aNewUserDialog->GetName();
  if (aNewName.empty()) {
    return;
  }

  bool const aIsCurrentUser = mProfileMgr->GetProfile(anOldName) == mPlayerInfo;
  if (!mProfileMgr->RenameProfile(anOldName, aNewName)) {
    DoDialog(static_cast<int>(Dialogs::DIALOG_RENAMEUSERERROR), true, "[NAME_CONFLICT]", "[ENTER_UNIQUE_PLAYER_NAME]",
             "[DIALOG_BUTTON_OK]", Dialog::BUTTONS_FOOTER);
    return;
  }

  mProfileMgr->Save();
  if (aIsCurrentUser) {
    mPlayerInfo = mProfileMgr->GetProfile(aNewName);
  }

  aUserDialog->FinishRenameUser(aNewName);
  mWidgetManager->MarkAllDirty();
  KillDialog(static_cast<int>(Dialogs::DIALOG_RENAMEUSER));
  mWidgetManager->SetFocus(aUserDialog);
}

void LawnApp::FinishNameError(int theId) {
  KillDialog(theId);

  auto const *aNewUserDialog = static_cast<NewUserDialog *>(GetDialog(
      static_cast<int>(theId == static_cast<int>(Dialogs::DIALOG_CREATEUSERERROR) ? Dialogs::DIALOG_CREATEUSER : Dialogs::DIALOG_RENAMEUSER)));
  if (aNewUserDialog) {
    mWidgetManager->SetFocus(aNewUserDialog->mNameEditWidget.get());
  }
}

void LawnApp::FinishRestartConfirmDialog() {
  mSawYeti = mBoard->mStats.mKilledYeti;

  KillDialog(static_cast<int>(Dialogs::DIALOG_CONTINUE));
  KillDialog(static_cast<int>(Dialogs::DIALOG_RESTARTCONFIRM));
  KillBoard();

  PreNewGame(mGameMode, false);
}

void LawnApp::DoCheatDialog() {
  KillDialog(static_cast<int>(Dialogs::DIALOG_CHEAT));

  auto aNewDialog = std::make_unique<CheatDialog>(this);
  CheatDialog *aDialog = aNewDialog.get();
  CenterDialog(aDialog, aDialog->mWidth, aDialog->mHeight);
  AddDialog(static_cast<int>(Dialogs::DIALOG_CHEAT), std::move(aNewDialog));
}

void LawnApp::FinishCheatDialog(bool theIsYes) {
  auto *aCheatDialog = static_cast<CheatDialog *>(GetDialog(static_cast<int>(Dialogs::DIALOG_CHEAT)));
  if (aCheatDialog == nullptr) {
    return;
  }

  if (theIsYes && !aCheatDialog->ApplyCheat()) {
    return;
  }

  KillDialog(static_cast<int>(Dialogs::DIALOG_CHEAT));
  if (theIsYes) {
    mMusic->StopAllMusic();
    mBoardResult = BoardResult::BOARDRESULT_CHEAT;
    PreNewGame(mGameMode, false);
  }
}

void LawnApp::FinishTimesUpDialog() {
  KillDialog(static_cast<int>(Dialogs::DIALOG_TIMESUP));
}

void LawnApp::DoConfirmSellDialog(const std::string &theMessage) {
  LawnDialog *aConfirmDialog = static_cast<LawnDialog *>(DoDialog(static_cast<int>(Dialogs::DIALOG_ZEN_SELL), true, "[ZEN_SELL_HEADER]",
                                                                  theMessage, "", Dialog::BUTTONS_YES_NO));
  aConfirmDialog->mLawnYesButton->mLabel = TodStringTranslate("[DIALOG_BUTTON_YES]");
  aConfirmDialog->mLawnNoButton->mLabel = TodStringTranslate("[DIALOG_BUTTON_NO]");
}

void LawnApp::DoConfirmPurchaseDialog(const std::string &theMessage) {
  LawnDialog *aComfirmDialog = static_cast<LawnDialog *>(DoDialog(static_cast<int>(Dialogs::DIALOG_STORE_PURCHASE), true, "Buy this item?",
                                                                  theMessage, "", Dialog::BUTTONS_YES_NO));
  aComfirmDialog->mLawnYesButton->mLabel = TodStringTranslate("[DIALOG_BUTTON_YES]");
  aComfirmDialog->mLawnNoButton->mLabel = TodStringTranslate("[DIALOG_BUTTON_NO]");
}

std::unique_ptr<Dialog> LawnApp::NewDialog(int theDialogId, bool theIsModal, const std::string &theDialogHeader,
                                           const std::string &theDialogLines, const std::string &theDialogFooter, int theButtonMode) {
  auto aDialog =
      std::make_unique<LawnDialog>(this, theDialogId, theIsModal, theDialogHeader, theDialogLines, theDialogFooter, theButtonMode);

  CenterDialog(aDialog.get(), aDialog->mWidth, aDialog->mHeight);
  return aDialog;
}

bool LawnApp::KillNewOptionsDialog() {
  auto const *aNewOptionsDialog = static_cast<NewOptionsDialog *>(GetDialog(static_cast<int>(Dialogs::DIALOG_NEWOPTIONS)));
  if (aNewOptionsDialog == nullptr) {
    return false;
  }

  KillDialog(static_cast<int>(Dialogs::DIALOG_NEWOPTIONS));
  ClearUpdateBacklog();
  return true;
}

bool LawnApp::KillAlmanacDialog() {
  if (GetDialog(static_cast<int>(Dialogs::DIALOG_ALMANAC))) {
    KillDialog(static_cast<int>(Dialogs::DIALOG_ALMANAC));
    ClearUpdateBacklog(false);
    return true;
  }

  return false;
}

bool LawnApp::NeedPauseGame() {
  if (mDialogList.empty()) {
    return false;
  }

  if (mDialogList.size() == 1 && mDialogList.front()->mId != static_cast<int>(Dialogs::DIALOG_NEW_GAME)) {
    int const anId = mDialogList.front()->mId;
    if (anId == static_cast<int>(Dialogs::DIALOG_CHOOSER_WARNING) || anId == static_cast<int>(Dialogs::DIALOG_PURCHASE_PACKET_SLOT) ||
        anId == static_cast<int>(Dialogs::DIALOG_IMITATER)) {
      return false;
    }
  }

  return mBoard == nullptr || !HasTrait(GameModeTraits::GARDEN);
}

void LawnApp::ModalOpen() {
  if (mBoard && NeedPauseGame()) {
    mBoard->Pause(true);
  }
}

void LawnApp::ModalClose() {
}

bool LawnApp::KillDialog(int theDialogId) {
  if (SexyAppBase::KillDialog(theDialogId)) {
    if (mDialogMap.empty()) {
      if (mBoard) {
        mWidgetManager->SetFocus(mBoard);
      } else if (mGameSelector) {
        mWidgetManager->SetFocus(mGameSelector.get());
      }
    }

    if (mBoard && !NeedPauseGame()) {
      mBoard->Pause(false);
    }

    return true;
  }

  return false;
}

void BetaSubmitFunc() {
  if (gLawnApp) {
    gLawnApp->BetaSubmit(false);
  }
}

namespace {
void TraceLoadingTime([[maybe_unused]] const char *theStep, PerfTimer &theTimer) {
#ifdef _DEBUG
  int aDuration = static_cast<int>(theTimer.GetDuration());
  TodTraceAndLog("[LawnProject] - loading: '{}' {} ms", theStep, aDuration);
#endif
  theTimer.Start();
}

} // namespace

void LawnApp::Init() {
  DoParseCmdLine();
  if (!mTodCheatKeys) {
    mOnlyAllowOneCopyToRun = true;
  }

  mSessionID = std::time(nullptr);
  mPlayTimeActiveSession = 0;
  mPlayTimeInactiveSession = 0;
  mBoardResult = BoardResult::BOARDRESULT_NONE;
  mSawYeti = false;

  SexyAppBase::Init();
  TodAssertInitForApp();
  gBetaSubmitFunc = BetaSubmitFunc;
  TodTraceAndLog("[LawnProject] - session id: {}", mSessionID);

  CheckForNewVersion();

  Sexy::SEHCatcher::gSubmitHost = "https://github.com/LawnProject/ResoddedFramework";

  if (!mResourceManager->ParseResourcesFile("properties/resources.xml")) {
    ShowResourceError(true);
    return;
  }

  if (!TodLoadResources("Init")) {
    return;
  }

  PerfTimer aTimer;
  aTimer.Start();

  LoadProfiles();
  ShowTitleScreen();
  TraceLoadingTime("profiles", aTimer);

  CreateSystems();
  CreateTypingChecks();
  TraceLoadingTime("system", aTimer);

  LoadFirstDefinitions();
  TraceLoadingTime("loaderbar", aTimer);
}

void LawnApp::CheckForNewVersion() {
  // [SETUP] - Here you (can) add a link that contains the LATEST version of your mod. I recommend Github as it's free and easy to setup. (And you are probably using it now)

  UpdateChecker::gUpdateHost =
      "https://raw.githubusercontent.com/LawnProject/ResoddedFramework/refs/heads/main/LawnVersion.txt";

  UpdateChecker::Check();

  if (UpdateChecker::gIsOutdated) {
    TodTraceAndLog("[LawnProject] - OUTDATED: Current Version: {} | Latest Version: {}",
                   gVersion.ToString(), UpdateChecker::gLatestVersion.ToString());
  } else {
    TodTraceAndLog("[LawnProject] - UP TO DATE: Version : {}", gVersion.ToString());
  }
}

void LawnApp::LoadProfiles() {
  mProfileMgr->Load();

  std::string aCurUser;
  if (mPlayerInfo == nullptr && mRegistry->ReadString("CurUser", aCurUser)) {
    mPlayerInfo = mProfileMgr->GetProfile(aCurUser);
  }
  if (mPlayerInfo == nullptr) {
    mPlayerInfo = mProfileMgr->GetAnyProfile();
  }

  mMaxExecutions = mProperties.GetInteger("MaxExecutions", 0);
  mMaxPlays = mProperties.GetInteger("MaxPlays", 0);
  mMaxTime = mProperties.GetInteger("MaxTime", 60);
}

void LawnApp::ShowTitleScreen() {
  mTitleScreen = std::make_unique<TitleScreen>(this);
  mTitleScreen->Resize(0, 0, mWidth, mHeight);
  mWidgetManager->AddWidget(mTitleScreen.get());
  mWidgetManager->SetFocus(mTitleScreen.get());
}

void LawnApp::CreateSystems() {
  mMusic = std::make_unique<Music>(this);
  mAchievements = std::make_unique<Achievements>(this);
  mSoundSystem = std::make_unique<TodFoley>();
  mEffectSystem = std::make_unique<EffectSystem>();
  mEffectSystem->EffectSystemInitialize();
}

void LawnApp::CreateTypingChecks() {
  mKonamiCheck = std::make_unique<TypingCheck>();
  mKonamiCheck->AddKeyCode(KeyCode::KEYCODE_UP);
  mKonamiCheck->AddKeyCode(KeyCode::KEYCODE_UP);
  mKonamiCheck->AddKeyCode(KeyCode::KEYCODE_DOWN);
  mKonamiCheck->AddKeyCode(KeyCode::KEYCODE_DOWN);
  mKonamiCheck->AddKeyCode(KeyCode::KEYCODE_LEFT);
  mKonamiCheck->AddKeyCode(KeyCode::KEYCODE_RIGHT);
  mKonamiCheck->AddKeyCode(KeyCode::KEYCODE_LEFT);
  mKonamiCheck->AddKeyCode(KeyCode::KEYCODE_RIGHT);
  mKonamiCheck->AddChar('b');
  mKonamiCheck->AddChar('a');
  mMustacheCheck = std::make_unique<TypingCheck>("mustache");
  mMoustacheCheck = std::make_unique<TypingCheck>("moustache");
  mSuperMowerCheck = std::make_unique<TypingCheck>("trickedout");
  mSuperMowerCheck2 = std::make_unique<TypingCheck>("tricked out");
  mFutureCheck = std::make_unique<TypingCheck>("future");
  mPinataCheck = std::make_unique<TypingCheck>("pinata");
  mDanceCheck = std::make_unique<TypingCheck>("dance");
  mDaisyCheck = std::make_unique<TypingCheck>("daisies");
  mSukhbirCheck = std::make_unique<TypingCheck>("sukhbir");
}

void LawnApp::LoadFirstDefinitions() const {
  ReanimatorLoadDefinitions(gLawnReanimationArray);
  ReanimatorEnsureDefinitionLoaded(ReanimationType::REANIM_LOADBAR_SPROUT, true);
  ReanimatorEnsureDefinitionLoaded(ReanimationType::REANIM_LOADBAR_ZOMBIEHEAD, true);
}

bool LawnApp::ChangeDirHook(const char * /*theIntendedPath*/) {
  return false;
}

void LawnApp::Start() {
  if (mLoadingFailed) {
    return;
  }

  SexyAppBase::Start();
}

bool LawnApp::DebugKeyDown(int theKey) {
  if (theKey == static_cast<int>(KeyCode::KEYCODE_F1)) {
#if LAWN_DEBUG_TOOLS
    if (!mLoadingThreadCompleted) {
      return true;
    }

    if (mDebugWindow == nullptr) {
      mDebugWindow = std::make_unique<DebuggerWindow>(this);
    } else {
      mDebugWindow->mEnabled = !mDebugWindow->mEnabled;
    }
    mDebuggerEnabled = mDebugWindow->mEnabled;
#endif
    return true;
  }
  return SexyAppBase::DebugKeyDown(theKey);
}

void LawnApp::HandleCmdLineParam(const std::string &theParamName, const std::string &theParamValue) {
  if (theParamName == "-tod") {
#ifndef _DEBUG
    mTodCheatKeys = true;
    mDebugKeysEnabled = true;
#endif
  } else {
    SexyAppBase::HandleCmdLineParam(theParamName, theParamValue);
  }
}

bool LawnApp::UpdatePlayerProfileForFinishingLevel() const {
  bool aUnlockedNewChallenge = false;

  if (IsAdventureMode()) {
    if (mBoard->mLevel == FINAL_LEVEL) {
      mPlayerInfo->SetLevel(1);
      mPlayerInfo->mFinishedAdventure++;
      mAchievements->GiveAchievement(AchievementID::ACHIEVEMENT_HOME_SECURITY);
      if (mPlayerInfo->mFinishedAdventure == 1) {
        mPlayerInfo->mNeedsMessageOnGameSelector = true;
      }
    } else {
      mPlayerInfo->SetLevel(mBoard->mLevel + 1);
    }

    if (!HasFinishedAdventure() && mBoard->mLevel == 34) {
      mPlayerInfo->mNeedsMagicTacoReward = true;
    }
  } else if (IsSurvivalMode()) {
    if (mBoard->mCompletion.IsFinalSurvivalStage()) {
      aUnlockedNewChallenge = !HasBeatenChallenge(mGameMode);
      mBoard->mCompletion.SurvivalSaveScore();

      if (aUnlockedNewChallenge && HasFinishedAdventure()) {
        int const aNumTrophies = GetNumTrophies(ChallengePage::CHALLENGE_PAGE_SURVIVAL);
        if (aNumTrophies != 8 && aNumTrophies != 9) {
          mPlayerInfo->mHasNewSurvival = true;
        }
      }
    }
  } else if (IsPuzzleMode()) {
    aUnlockedNewChallenge = !HasBeatenChallenge(mGameMode);
    int const aChallengeIdx = GetCurrentChallengeIndex();
    if (aChallengeIdx >= 0 && aChallengeIdx < static_cast<int>(GameMode::NUM_GAME_MODES)) {
      mPlayerInfo->mChallengeRecords[aChallengeIdx]++;
    }

    if (!HasFinishedAdventure() &&
        (mGameMode == GameMode::GAMEMODE_SCARY_POTTER_3 || mGameMode == GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_3)) {
      aUnlockedNewChallenge = false;
    }

    if (aUnlockedNewChallenge) {
      if (IsScaryPotterLevel()) {
        mPlayerInfo->mHasNewScaryPotter = true;
      } else {
        mPlayerInfo->mHasNewIZombie = true;
      }
    }
  } else {
    aUnlockedNewChallenge = !HasBeatenChallenge(mGameMode);
    int const aChallengeIdx = GetCurrentChallengeIndex();
    if (aChallengeIdx >= 0 && aChallengeIdx < static_cast<int>(GameMode::NUM_GAME_MODES)) {
      mPlayerInfo->mChallengeRecords[aChallengeIdx]++;
    }

    if (aUnlockedNewChallenge && HasFinishedAdventure()) {
      int const aNumTrophies = GetNumTrophies(ChallengePage::CHALLENGE_PAGE_CHALLENGE);
      if (aNumTrophies <= 17) {
        mPlayerInfo->mHasNewMiniGame = true;
      }
    }
  }

  WriteCurrentUserConfig();

  return aUnlockedNewChallenge;
}

void LawnApp::CheckForGameEnd() {
  if (mBoard == nullptr || !mBoard->mCompletion.mLevelComplete) {
    return;
  }

  bool const aUnlockedNewChallenge = UpdatePlayerProfileForFinishingLevel();

  if (IsAdventureMode()) {
    mBoard->mStats.GiveLevelAchievements();
    FinishAdventureLevel();
  } else if (IsSurvivalMode()) {
    FinishSurvivalStage(aUnlockedNewChallenge);
  } else if (IsPuzzleMode()) {
    KillBoard();

    if (aUnlockedNewChallenge) {
      ShowAwardScreen(AwardType::AWARD_FORLEVEL);
    } else {
      ShowAchievementsOrChallengeScreen(ChallengePage::CHALLENGE_PAGE_PUZZLE);
    }
  } else {
    KillBoard();

    if (GetNumTrophies(ChallengePage::CHALLENGE_PAGE_CHALLENGE) == 20) {
      mAchievements->GiveAchievement(AchievementID::ACHIEVEMENT_BEYOND_THE_GRAVE, true);
    }

    if (aUnlockedNewChallenge && HasFinishedAdventure()) {
      ShowAwardScreen(AwardType::AWARD_FORLEVEL);
    } else {
      ShowAchievementsOrChallengeScreen(ChallengePage::CHALLENGE_PAGE_CHALLENGE);
    }
  }
}

void LawnApp::FinishAdventureLevel() {
  int const aLevel = mBoard->mLevel;
  KillBoard();

  if (aLevel == FINAL_LEVEL) {
    ShowAwardScreen(mPlayerInfo->mFinishedAdventure == 1 ? AwardType::AWARD_FORLEVEL : AwardType::AWARD_CREDITS_ZOMBIENOTE);
  } else if ((IsFirstTimeAdventureMode() && aLevel < FINAL_LEVEL) || GetAdventureLevel(aLevel).EndsWithNote()) {
    ShowAwardScreen(AwardType::AWARD_FORLEVEL);
  } else if (mAchievements->HasUnshownAchievements()) {
    ShowAwardScreen(AwardType::AWARD_ACHIEVEMENTONLY);
  } else {
    PreNewGame(mGameMode, false);
  }
}

void LawnApp::FinishSurvivalStage(bool theUnlockedNewChallenge) {
  if (!mBoard->mCompletion.IsFinalSurvivalStage()) {
    mBoard->mChallenge->mSurvivalStage++;
    KillGameSelector();
    mBoard->InitSurvivalStage();
    return;
  }

  KillBoard();

  if (theUnlockedNewChallenge && HasFinishedAdventure()) {
    ShowAwardScreen(AwardType::AWARD_FORLEVEL);
  } else {
    ShowAchievementsOrChallengeScreen(ChallengePage::CHALLENGE_PAGE_SURVIVAL);
  }
}

void LawnApp::ShowAchievementsOrChallengeScreen(ChallengePage thePage) {
  if (mAchievements->HasUnshownAchievements()) {
    ShowAwardScreen(AwardType::AWARD_ACHIEVEMENTONLY);
  } else {
    ShowChallengeScreen(thePage);
  }
}

void LawnApp::UpdatePlayTimeStats() {
  const uint64_t aTickCount = GetTicks();

  if (mPlayerInfo && !mPlayerInfo->mHasUsedCheatKeys && !mDebugKeysEnabled && mTodCheatKeys) {
    mPlayerInfo->mHasUsedCheatKeys = true;
  }

  if (!mLastPlayTimeTick) {
    mLastPlayTimeTick = aTickCount;
    return;
  }

  const auto aSession = static_cast<int>((aTickCount - *mLastPlayTimeTick) / 1000);
  if (aSession > 0) {
    mLastPlayTimeTick = aTickCount;

    if ((mBoard == nullptr || !mBoard->mPaused) && mHasFocus && mLastTimerTime - mLastUserInputTick <= 10000) {
      mPlayTimeActiveSession += aSession;

      if (mBoard) {
        mBoard->mStats.mPlayTimeActiveLevel += aSession;
      }

      if (mPlayerInfo) {
        mPlayerInfo->mPlayTimeActivePlayer += aSession;
      }
    } else {
      mPlayTimeInactiveSession += aSession;

      if (mBoard) {
        mBoard->mStats.mPlayTimeInactiveLevel += aSession;
      }

      if (mPlayerInfo) {
        mPlayerInfo->mPlayTimeInactivePlayer += aSession;
      }
    }
  }
}

void LawnApp::UpdateFrames() {
  if ((!mActive || mMinimized) && mBoard) {
    mBoard->mDebug.ResetFPSStats();
  }

#ifdef _DEBUG
  UpdatePlayTimeStats();
#endif

  int aUpdateCount = 1;
  if (gSlowMo) {
    ++gSlowMoCounter;
    if (gSlowMoCounter < 4) {
      aUpdateCount = 0;
    } else {
      gSlowMoCounter = 0;
    }
  } else if (gFastMo) {
    aUpdateCount = 20;
  }

  for (int i = 0; i < aUpdateCount; i++) {
    mAppCounter++;

    if (mBoard) {
      mBoard->ProcessDeleteQueue();
    }

    SexyAppBase::UpdateFrames();

    mMusic->MusicUpdate();
    if (mLoadingThreadCompleted && mEffectSystem) {
      mEffectSystem->ProcessDeleteQueue();
    }

    CheckForGameEnd();
  }
}

void LawnApp::ToggleSlowMo() {
  gSlowMoCounter = 0;
  gSlowMo = !gSlowMo;
  gFastMo = false;
}

void LawnApp::ToggleFastMo() {
  gSlowMo = false;
  gFastMo = !gFastMo;
}

void LawnApp::LoadGroup(const char *theGroupName, int theGroupAveMsToLoad) {
  PerfTimer aTimer;
  aTimer.Start();

  mResourceManager->LoadSounds(theGroupName, mCompletedLoadingThreadTasks);
  while (!mShutdown && !mCloseRequest && !mLoadingFailed && TodLoadNextResource()) {
    mCompletedLoadingThreadTasks++;
  }

  if (mShutdown || mCloseRequest) {
    return;
  }
  if (mResourceManager->HadError() || !ExtractResourcesByName(mResourceManager.get(), theGroupName)) {
    ShowResourceError();
    mLoadingFailed = true;
  }

  int const aTotalGroupWeight = mResourceManager->GetNumResources(theGroupName) * theGroupAveMsToLoad;
  int const aGroupTime = static_cast<int>(std::max(aTimer.GetDuration(), 0.0));
  TraceLoadGroup(theGroupName, aGroupTime, aTotalGroupWeight, theGroupAveMsToLoad);
}

void LawnApp::LoadingThreadProc() {
  if (!TodLoadResources("LoaderBar")) {
    return;
  }

  TodStringListLoad("properties/LawnStrings.txt");
  TodStringListLoad("properties/ZombatarTOS.txt");
  TodStringListLoad("properties/FrameworkStrings.txt");

  int aTotalTasks = gLawnFoleyParamArray.size() + gLawnTrailArray.size() + gLawnParticleArray.size();
  for (const char *aGroup : {"LoadingFonts", "LoadingImages", "LoadingSounds"}) {
    aTotalTasks += mResourceManager->GetNumResources(aGroup);
  }
  mNumLoadingThreadTasks = aTotalTasks;
  // Publish the loader bar assets and strings before the title screen uses them.
  mLoaderScreenIsLoaded.store(true, std::memory_order_release);

  PerfTimer aTimer;
  aTimer.Start();

  {
    TodHesitationBracket const aHesitationResources("Loading Resources");
    LoadGroup("LoadingImages", 9);
    LoadGroup("LoadingFonts", 54);
    LoadGroup("LoadingSounds", 54);
  }

  if (mLoadingFailed || mShutdown || mCloseRequest) {
    return;
  }
  TodTraceAndLog("[LawnProject] - loading '{}' {} ms", "resources", static_cast<int>(aTimer.GetDuration()));

  mPoolEffect = std::make_unique<PoolEffect>();
  mPoolEffect->PoolEffectInitialize(this);
  mZenGarden = std::make_unique<ZenGarden>();
  mReanimatorCache = std::make_unique<ReanimatorCache>();
  mReanimatorCache->ReanimatorCacheInitialize(this);

  TodFoleyInitialize(gLawnFoleyParamArray);
  mCompletedLoadingThreadTasks += gLawnFoleyParamArray.size();
  TrailLoadDefinitions(gLawnTrailArray);
  mCompletedLoadingThreadTasks += gLawnTrailArray.size();
  TodParticleLoadDefinitions(gLawnParticleArray);
  mCompletedLoadingThreadTasks += gLawnParticleArray.size();

  PreloadForUser();
  mMusic->WaitForSongs();
}

void LawnApp::FastLoad(GameMode theGameMode) {
  if (!mShutdown) {
    mWidgetManager->RemoveWidget(mTitleScreen.get());
    SafeDeleteWidget(std::move(mTitleScreen));

    PreNewGame(theGameMode, false);
  }
}

void LawnApp::LoadingCompleted() {
  mWidgetManager->RemoveWidget(mTitleScreen.get());
  SafeDeleteWidget(std::move(mTitleScreen));

  mResourceManager->DeleteImage("IMAGE_TITLESCREEN");

  ShowGameSelector();
}

void LawnApp::URLOpenFailed(const std::string &theURL) {
  SexyAppBase::URLOpenFailed(theURL);
  KillDialog(static_cast<int>(Dialogs::DIALOG_OPENURL_WAIT));
  CopyToClipboard(theURL);

  std::string const aString = "Please open the following URL in your browser\n\n" + theURL +
                              "\n\nFor your convenience, this URL has already been copied to your clipboard.";

  DoDialog(static_cast<int>(Dialogs::DIALOG_OPENURL_WAIT), true, "Open Browser", aString, "OK", Dialog::BUTTONS_FOOTER);
}

void LawnApp::URLOpenSucceeded(const std::string &theURL) {
  SexyAppBase::URLOpenSucceeded(theURL);
  KillDialog(static_cast<int>(Dialogs::DIALOG_OPENURL_WAIT));
}

bool LawnApp::OpenURL(const std::string &theURL, bool theShutdownOnOpen) {
  DoDialog(static_cast<int>(Dialogs::DIALOG_OPENURL_WAIT), true, "Opening Browser", "Opening Browser", "", Dialog::BUTTONS_NONE);

  DrawDirtyStuff();

  return SexyAppBase::OpenURL(theURL, theShutdownOnOpen);
}

void LawnApp::ConfirmQuit() {
  std::string const aBody = TodStringTranslate("[QUIT_MESSAGE]");
  std::string const aHeader = TodStringTranslate("[QUIT_HEADER]");
  LawnDialog *aDialog =
      static_cast<LawnDialog *>(DoDialog(static_cast<int>(Dialogs::DIALOG_QUIT), true, aHeader, aBody, "", Dialog::BUTTONS_OK_CANCEL));
  aDialog->mLawnYesButton->mLabel = TodStringTranslate("[QUIT_BUTTON]");
  CenterDialog(aDialog, aDialog->mWidth, aDialog->mHeight);
}

void LawnApp::PreDisplayHook() {
  SexyAppBase::PreDisplayHook();
}

void LawnApp::ButtonPress(int theId) {
}

void LawnApp::ButtonDepress(int theId) {
  if (theId % 10000 >= 2000 && theId % 10000 < 3000) {
    DialogAccepted(theId - 2000);
  } else if (theId % 10000 >= 3000 && theId < 4000) {
    DialogDeclined(theId - 3000);
  }
}

void LawnApp::DialogAccepted(int theDialogId) {
  switch (theDialogId) {
  case static_cast<int>(Dialogs::DIALOG_NEW_GAME):
    KillDialog(static_cast<int>(Dialogs::DIALOG_NEW_GAME));
    ShowGameSelector();
    return;

  case static_cast<int>(Dialogs::DIALOG_NEWOPTIONS):
    KillNewOptionsDialog();
    return;

  case static_cast<int>(Dialogs::DIALOG_PREGAME_NAG):
    DoRegister();
    return;

  case static_cast<int>(Dialogs::DIALOG_LOAD_GAME):
    return;

  case static_cast<int>(Dialogs::DIALOG_CONFIRM_UPDATE_CHECK):
    KillDialog(static_cast<int>(Dialogs::DIALOG_CONFIRM_UPDATE_CHECK));
    CheckForUpdates();
    return;

  case static_cast<int>(Dialogs::DIALOG_ZOMBATAR_DELETE):
    KillDialog(static_cast<int>(Dialogs::DIALOG_ZOMBATAR_DELETE));
    mGameSelector->mZombatarWidget->DeleteCurrentZombatar();
    return;

  case static_cast<int>(Dialogs::DIALOG_QUIT): {
    KillDialog(static_cast<int>(Dialogs::DIALOG_QUIT));
    SDL_Event aEvent = {SDL_EVENT_QUIT};
    SDL_PushEvent(&aEvent);
    return;
  }

  case static_cast<int>(Dialogs::DIALOG_NAG):
    KillDialog(static_cast<int>(Dialogs::DIALOG_NAG));
    DoRegister();
    return;

  case static_cast<int>(Dialogs::DIALOG_NO_MORE_MONEY):
    KillDialog(static_cast<int>(Dialogs::DIALOG_NO_MORE_MONEY));
    mBoard->mBank.AddSunMoney(100);
    return;

  case static_cast<int>(Dialogs::DIALOG_CONFIRM_BACK_TO_MAIN):
    KillDialog(static_cast<int>(Dialogs::DIALOG_CONFIRM_BACK_TO_MAIN));
    mBoardResult = BoardResult::BOARDRESULT_QUIT;
    mBoard->TryToSaveGame();
    DoBackToMain();
    return;

  case static_cast<int>(Dialogs::DIALOG_USERDIALOG):
    FinishUserDialog(true);
    return;

  case static_cast<int>(Dialogs::DIALOG_CREATEUSER):
    FinishCreateUserDialog(true);
    return;

  case static_cast<int>(Dialogs::DIALOG_CONFIRMDELETEUSER):
    FinishConfirmDeleteUserDialog(true);
    return;

  case static_cast<int>(Dialogs::DIALOG_RENAMEUSER):
    FinishRenameUserDialog(true);
    return;

  case static_cast<int>(Dialogs::DIALOG_CREATEUSERERROR):
  case static_cast<int>(Dialogs::DIALOG_RENAMEUSERERROR):
    FinishNameError(theDialogId);
    return;

  case static_cast<int>(Dialogs::DIALOG_CHEAT):
    FinishCheatDialog(true);
    return;

  case static_cast<int>(Dialogs::DIALOG_RESTARTCONFIRM):
    FinishRestartConfirmDialog();
    return;

  case static_cast<int>(Dialogs::DIALOG_TIMESUP):
    FinishTimesUpDialog();
    return;

  case 20008:
    KillDialog(20008);
    KillDialog(static_cast<int>(Dialogs::DIALOG_CHECKING_UPDATES));
    return;

  default:
    KillDialog(theDialogId);
    return;
  }
}

void LawnApp::DialogDeclined(int theDialogId) {
  switch (theDialogId) {
  case static_cast<int>(Dialogs::DIALOG_PREGAME_NAG):
    KillDialog(static_cast<int>(Dialogs::DIALOG_PREGAME_NAG));
    Shutdown();
    return;

  case static_cast<int>(Dialogs::DIALOG_USERDIALOG):
    FinishUserDialog(false);
    return;

  case static_cast<int>(Dialogs::DIALOG_CREATEUSER):
    FinishCreateUserDialog(false);
    return;

  case static_cast<int>(Dialogs::DIALOG_CONFIRMDELETEUSER):
    FinishConfirmDeleteUserDialog(false);
    return;

  case static_cast<int>(Dialogs::DIALOG_RENAMEUSER):
    FinishRenameUserDialog(false);
    return;

  case static_cast<int>(Dialogs::DIALOG_CHEAT):
    FinishCheatDialog(false);
    return;

  case static_cast<int>(Dialogs::DIALOG_TIMESUP):
    FinishTimesUpDialog();
    return;

  case 10008:
    KillDialog(10008);
    KillDialog(static_cast<int>(Dialogs::DIALOG_CHECKING_UPDATES));
    return;

  default:
    KillDialog(theDialogId);
    return;
  }
}

void LawnApp::CenterDialog(Dialog *theDialog, int theWidth, int theHeight) {
  theDialog->Resize((BOARD_WIDTH - theWidth) / 2, (BOARD_HEIGHT - theHeight) / 2, theWidth, theHeight);
}

void LawnApp::PlayFoley(FoleyType theFoleyType) const {
  if (!mMuteSoundsForCutscene) {
    mSoundSystem->PlayFoley(theFoleyType);
  }
}

void LawnApp::PlayFoleyPitch(FoleyType theFoleyType, float thePitch) const {
  if (!mMuteSoundsForCutscene) {
    mSoundSystem->PlayFoleyPitch(theFoleyType, thePitch);
  }
}

std::string LawnApp::GetStageString(int theLevel) {
  int aArea = ClampInt((theLevel - 1) / LEVELS_PER_AREA + 1, 1, ADVENTURE_AREAS + 1);
  int aSub = theLevel - (aArea - 1) * LEVELS_PER_AREA;
  return std::format(" {}-{}", aArea, aSub);
}

const GameModeDefinition &LawnApp::GetLevelDefinition() const {
  if (!IsAdventureMode()) {
    return GetGameModeDefinition(mGameMode);
  }

  return GetAdventureLevelDefinition(mPlayerInfo ? mPlayerInfo->mLevel : 0);
}

bool LawnApp::HasTrait(GameModeTraits theTraits) const {
  return HasFlag(GetLevelDefinition().mTraits, theTraits);
}

bool LawnApp::IsAdventureMode() const {
  return mGameMode == GameMode::GAMEMODE_ADVENTURE;
}

bool LawnApp::IsSurvivalMode() const {
  return HasTrait(GameModeTraits::SURVIVAL);
}

bool LawnApp::IsPuzzleMode() const {
  return HasTrait(GameModeTraits::PUZZLE);
}

bool LawnApp::IsChallengeMode() const {
  return !IsAdventureMode() && !IsPuzzleMode() && !IsSurvivalMode();
}

bool LawnApp::IsSurvivalNormal(GameMode theGameMode) {
  return HasFlag(GetGameModeDefinition(theGameMode).mTraits, GameModeTraits::SURVIVAL_NORMAL);
}

bool LawnApp::IsSurvivalHard(GameMode theGameMode) {
  return HasFlag(GetGameModeDefinition(theGameMode).mTraits, GameModeTraits::SURVIVAL_HARD);
}

bool LawnApp::IsSurvivalEndless(GameMode theGameMode) {
  const GameModeTraits aTraits = GetGameModeDefinition(theGameMode).mTraits;
  return HasFlag(aTraits, GameModeTraits::SURVIVAL) && HasFlag(aTraits, GameModeTraits::ENDLESS);
}

bool LawnApp::IsEndlessScaryPotter(GameMode theGameMode) {
  return theGameMode == GameMode::GAMEMODE_SCARY_POTTER_ENDLESS;
}

bool LawnApp::IsEndlessIZombie(GameMode theGameMode) {
  return theGameMode == GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_ENDLESS;
}

bool LawnApp::IsArtChallenge() const {
  return (mBoard != nullptr) && (GetLevelDefinition().mArtLayout != nullptr);
}

bool LawnApp::IsSquirrelLevel() const {
  return (mBoard != nullptr) && GetLevelDefinition().mMinigame == MinigameType::SQUIRREL;
}

bool LawnApp::IsIZombieLevel() const {
  return (mBoard != nullptr) && HasTrait(GameModeTraits::I_ZOMBIE);
}

bool LawnApp::IsShovelLevel() const {
  return (mBoard != nullptr) && mGameMode == GameMode::GAMEMODE_CHALLENGE_SHOVEL;
}

bool LawnApp::IsWallnutBowlingLevel() const {
  return (mBoard != nullptr) && HasTrait(GameModeTraits::WALLNUT_BOWLING);
}

bool LawnApp::IsSlotMachineLevel() const {
  return (mBoard != nullptr) && GetLevelDefinition().mMinigame == MinigameType::SLOT_MACHINE;
}

bool LawnApp::IsWhackAZombieLevel() const {
  return (mBoard != nullptr) && HasTrait(GameModeTraits::WHACK_A_ZOMBIE);
}

bool LawnApp::IsLittleTroubleLevel() const {
  return (mBoard != nullptr) && HasTrait(GameModeTraits::LITTLE_TROUBLE);
}

bool LawnApp::IsScaryPotterLevel() const {
  return HasTrait(GameModeTraits::SCARY_POTTER);
}

bool LawnApp::IsStormyNightLevel() const {
  return (mBoard != nullptr) && HasTrait(GameModeTraits::STORMY_NIGHT);
}

bool LawnApp::IsBungeeBlitzLevel() const {
  return (mBoard != nullptr) && HasTrait(GameModeTraits::BUNGEE_BLITZ);
}

bool LawnApp::IsMiniBossLevel() const {
  return (mBoard != nullptr) && HasTrait(GameModeTraits::MINI_BOSS);
}

bool LawnApp::IsFinalBossLevel() const {
  return (mBoard != nullptr) && HasTrait(GameModeTraits::FINAL_BOSS);
}

bool LawnApp::IsNight() const {
  if (IsIceDemo() || mPlayerInfo == nullptr) {
    return false;
  }

  return (mPlayerInfo->mLevel >= 11 && mPlayerInfo->mLevel <= 20) ||
         (mPlayerInfo->mLevel >= 31 && mPlayerInfo->mLevel <= 40) || mPlayerInfo->mLevel == 50;
}

int LawnApp::GetCurrentChallengeIndex() const {
  return static_cast<int>(mGameMode) - static_cast<int>(GameMode::GAMEMODE_SURVIVAL_NORMAL_STAGE_1);
}

ChallengeDefinition &LawnApp::GetCurrentChallengeDef() const {
  return GetChallengeDefinition(GetCurrentChallengeIndex());
}

PottedPlant *LawnApp::GetPottedPlantByIndex(int thePottedPlantIndex) const {
  TOD_ASSERT(thePottedPlantIndex >= 0 && thePottedPlantIndex < mPlayerInfo->mNumPottedPlants);
  if (thePottedPlantIndex < 0 || thePottedPlantIndex >= mPlayerInfo->mNumPottedPlants ||
      thePottedPlantIndex >= MAX_POTTED_PLANTS) {
    return nullptr;
  }

  return &mPlayerInfo->mPottedPlant[thePottedPlantIndex];
}

bool LawnApp::UpdateApp() {
  if (mCloseRequest) {
    Shutdown();
    return false;
  }

  bool const aUpdated = SexyAppBase::UpdateApp();

  return aUpdated;
}

void LawnApp::CloseRequestAsync() {
  mDeferredMessages.clear();
  mExitToTop = true;
  mCloseRequest = true;
}

// @return How many of the seeds, in their order, the player has got
int LawnApp::GetSeedsAvailable() const {
  const int aLevel = mPlayerInfo->GetLevel();
  if (HasFinishedAdventure() || aLevel > NUM_LEVELS) {
    return NUM_CHOOSER_SEEDS;
  }

  return static_cast<int>(std::ranges::count_if(AllChooserSeeds(), [=](SeedType theSeedType) { return IsSeedAwardedBefore(theSeedType, aLevel); }));
}

bool LawnApp::HasSeedType(SeedType theSeedType) const {
  if (IsTrialStageLocked() && theSeedType >= SeedType::Of<Plants::Jalapeno>()) {
    return false;
  }

  if (theSeedType >= SeedType::Of<Plants::GatlingPea>() && theSeedType <= SeedType::Of<Plants::Imitater>()) {
    return mPlayerInfo->mPurchases[theSeedType.GetIndex() - SeedType::Of<Plants::GatlingPea>().GetIndex()] != 0;
  }

  if (HasFinishedAdventure() || mPlayerInfo->GetLevel() > NUM_LEVELS) {
    return theSeedType < SeedType::Of<Plants::ExplodeONut>();
  }
  return IsSeedAwardedBefore(theSeedType, mPlayerInfo->GetLevel());
}

bool LawnApp::SeedTypeAvailable(SeedType theSeedType) const {
  return HasSeedType(theSeedType);
}

Reanimation *LawnApp::AddReanimation(float theX, float theY, int theRenderOrder, ReanimationType theReanimationType) const {
  return mEffectSystem->mReanimationHolder->AllocReanimation(theX, theY, theRenderOrder, theReanimationType);
}

TodParticleSystem *LawnApp::AddTodParticle(float theX, float theY, int theRenderOrder, ParticleEffect theEffect) const {
  return mEffectSystem->mParticleHolder->AllocParticleSystem(theX, theY, theRenderOrder, theEffect);
}

ParticleSystemID LawnApp::ParticleGetID(TodParticleSystem *theParticle) const {
  return mEffectSystem->mParticleHolder->mParticleSystems.DataArrayGetID(theParticle);
}

ReanimationID LawnApp::ReanimationGetID(Reanimation *theReanimation) const {
  return mEffectSystem->mReanimationHolder->mReanimations.DataArrayGetID(theReanimation);
}

TodParticleSystem *LawnApp::ParticleGet(ParticleSystemID theParticleID) const {
  return mEffectSystem->mParticleHolder->mParticleSystems.DataArrayGet(static_cast<ParticleSystemID>(static_cast<unsigned int>(theParticleID)));
}

TodParticleSystem *LawnApp::ParticleTryToGet(ParticleSystemID theParticleID) const {
  return mEffectSystem->mParticleHolder->mParticleSystems.DataArrayTryToGet(static_cast<ParticleSystemID>(static_cast<unsigned int>(theParticleID)));
}

Reanimation *LawnApp::ReanimationGet(ReanimationID theReanimationID) const {
  return mEffectSystem->mReanimationHolder->mReanimations.DataArrayGet(static_cast<ReanimationID>(static_cast<unsigned int>(theReanimationID)));
}

Reanimation *LawnApp::ReanimationTryToGet(ReanimationID theReanimationID) const {
  return mEffectSystem->mReanimationHolder->mReanimations.DataArrayTryToGet(static_cast<ReanimationID>(static_cast<unsigned int>(theReanimationID)));
}

void LawnApp::RemoveReanimation(ReanimationID theReanimationID) const {
  Reanimation *aReanim = ReanimationTryToGet(theReanimationID);
  if (aReanim) {
    aReanim->ReanimationDie();
  }
}

void LawnApp::RemoveParticle(ParticleSystemID theParticleID) const {
  TodParticleSystem *aParticle = ParticleTryToGet(theParticleID);
  if (aParticle) {
    aParticle->ParticleSystemDie();
  }
}

bool LawnApp::AdvanceCrazyDaveText() {
  std::string const aMessageName = std::format("[CRAZY_DAVE_{}]", mCrazyDaveMessageIndex + 1);
  if (!TodStringListExists(aMessageName)) {
    return false;
  }

  CrazyDaveTalkIndex(mCrazyDaveMessageIndex + 1);
  return true;
}

std::string LawnApp::GetCrazyDaveText(int theMessageIndex) const {
  std::string aMessage = std::format("[CRAZY_DAVE_{}]", theMessageIndex);
  aMessage = TodReplaceString(aMessage, "{PLAYER_NAME}", mPlayerInfo->mName);
  aMessage = TodReplaceString(aMessage, "{MONEY}", GetMoneyString(mPlayerInfo->mCoins));
  int const aCost = StoreScreen::GetItemCost(*mPlayerInfo, StoreItem::STORE_ITEM_PACKET_UPGRADE);
  aMessage = TodReplaceString(aMessage, "{UPGRADE_COST}", GetMoneyString(aCost));
  return aMessage;
}

bool LawnApp::CanShowAlmanac() const {
  if (IsIceDemo()) {
    return false;
  }

  if (mPlayerInfo == nullptr) {
    return false;
  }

  return HasFinishedAdventure() || mPlayerInfo->mLevel >= 15;
}

bool LawnApp::CanShowStore() const {
  if (IsIceDemo()) {
    return false;
  }

  if (mPlayerInfo == nullptr) {
    return false;
  }

  return HasFinishedAdventure() || mPlayerInfo->mHasSeenUpsell || mPlayerInfo->mLevel >= 25;
}

bool LawnApp::CanShowZenGarden() const {
  if (mPlayerInfo == nullptr) {
    return false;
  }

  if (IsTrialStageLocked()) {
    return false;
  }

  return HasFinishedAdventure() || mPlayerInfo->mLevel >= 45;
}

bool LawnApp::CanSpawnYetis() const {
  return HasFinishedAdventure() &&
         (mPlayerInfo->mFinishedAdventure >= 2 || HasMetZombie(ZombieType::Of<Zombies::Yeti>(), mPlayerInfo->mLevel));
}

bool LawnApp::HasBeatenChallenge(GameMode theGameMode) const {
  if (mPlayerInfo == nullptr) {
    return false;
  }

  int const aChallengeIndex = static_cast<int>(theGameMode) - static_cast<int>(GameMode::GAMEMODE_SURVIVAL_NORMAL_STAGE_1);
  TOD_ASSERT(aChallengeIndex >= 0 && aChallengeIndex < NUM_CHALLENGE_MODES);
  if (aChallengeIndex < 0 || aChallengeIndex >= static_cast<int>(GameMode::NUM_GAME_MODES)) {
    return false;
  }

  if (IsSurvivalNormal(theGameMode)) {
    return mPlayerInfo->mChallengeRecords[aChallengeIndex] >= SURVIVAL_NORMAL_FLAGS;
  }
  if (IsSurvivalHard(theGameMode)) {
    return mPlayerInfo->mChallengeRecords[aChallengeIndex] >= SURVIVAL_HARD_FLAGS;
  }
  if (HasFlag(GetGameModeDefinition(theGameMode).mTraits, GameModeTraits::ENDLESS)) {
    return false;
  }
  return mPlayerInfo->mChallengeRecords[aChallengeIndex] > 0;
}

bool LawnApp::HasFinishedAdventure() const {
  return (mPlayerInfo != nullptr) && mPlayerInfo->mFinishedAdventure > 0;
}

bool LawnApp::IsFirstTimeAdventureMode() const {
  return IsAdventureMode() && !HasFinishedAdventure();
}

void LawnApp::CrazyDaveEnter() {
  TOD_ASSERT(mCrazyDaveState == CrazyDaveState::CRAZY_DAVE_OFF);
  TOD_ASSERT(!ReanimationTryToGet(mCrazyDaveReanimID));

  Reanimation *aCrazyDaveReanim = AddReanimation(0.0f, 0.0f, 0, ReanimationType::REANIM_CRAZY_DAVE);
  aCrazyDaveReanim->mIsAttachment = true;
  aCrazyDaveReanim->SetBasePoseFromAnim("anim_idle_handing");
  mCrazyDaveReanimID = ReanimationGetID(aCrazyDaveReanim);
  aCrazyDaveReanim->PlayReanim("anim_enter", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 0, 24.0f);

  mCrazyDaveState = CrazyDaveState::CRAZY_DAVE_ENTERING;
  mCrazyDaveMessageIndex = -1;
  mCrazyDaveMessageText.clear();
  mCrazyDaveBlinkCounter = RandRangeInt(400, 800);

  if (mGameScene == GameScenes::SCENE_LEVEL_INTRO && IsStormyNightLevel()) {
    aCrazyDaveReanim->mColorOverride = Color(64, 64, 64);
  }
}

void LawnApp::CrazyDaveDie() {
  Reanimation *aCrazyDaveReanim = ReanimationTryToGet(mCrazyDaveReanimID);
  if (aCrazyDaveReanim) {
    aCrazyDaveReanim->ReanimationDie();

    mCrazyDaveState = CrazyDaveState::CRAZY_DAVE_OFF;
    mCrazyDaveReanimID = ReanimationID::REANIMATIONID_NULL;
    mCrazyDaveMessageIndex = -1;
    mCrazyDaveMessageText.clear();

    CrazyDaveStopSound();
  }
}

void LawnApp::CrazyDaveLeave() {
  Reanimation *aCrazyDaveReanim = ReanimationTryToGet(mCrazyDaveReanimID);
  if (aCrazyDaveReanim) {
    if (mCrazyDaveState == CrazyDaveState::CRAZY_DAVE_HANDING_TALKING ||
        mCrazyDaveState == CrazyDaveState::CRAZY_DAVE_HANDING_IDLING) {
      CrazyDaveDoneHanding();
    }

    aCrazyDaveReanim->PlayReanim("anim_leave", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 20, 24.0f);
    aCrazyDaveReanim->SetImageOverride("Dave_mouths", nullptr);

    mCrazyDaveState = CrazyDaveState::CRAZY_DAVE_LEAVING;
    mCrazyDaveMessageIndex = -1;
    mCrazyDaveMessageText.clear();

    CrazyDaveStopSound();
  }
}

void LawnApp::CrazyDaveTalkIndex(int theMessageIndex) {
  mCrazyDaveMessageIndex = theMessageIndex;
  std::string const aMessageText = GetCrazyDaveText(theMessageIndex);
  CrazyDaveTalkMessage(aMessageText);
}

void LawnApp::CrazyDaveDoneHanding() const {
  Reanimation *aCrazyDaveReanim = ReanimationTryToGet(mCrazyDaveReanimID);
  ReanimatorTrackInstance *aHandTrackInstance =
      aCrazyDaveReanim ? aCrazyDaveReanim->GetTrackInstanceByName("Dave_handinghand") : nullptr;
  if (aHandTrackInstance) {
    AttachmentDie(aHandTrackInstance->mAttachmentID);
  }
}

void LawnApp::CrazyDaveStopSound() const {
  mSoundSystem->StopFoley(FoleyType::FOLEY_CRAZY_DAVE_SHORT);
  mSoundSystem->StopFoley(FoleyType::FOLEY_CRAZY_DAVE_LONG);
  mSoundSystem->StopFoley(FoleyType::FOLEY_CRAZY_DAVE_EXTRA_LONG);
  mSoundSystem->StopFoley(FoleyType::FOLEY_CRAZY_DAVE_CRAZY);
}

// A message can make Crazy Dave talk in a special way
namespace {
struct CrazyDaveTalk {
  const char *mTag;
  const char *mAnimName;
  FoleyType mFoleyType;
};

constexpr auto CRAZY_DAVE_TALKS = std::to_array<CrazyDaveTalk>({
    {"{SHAKE}", "anim_crazy", FoleyType::FOLEY_CRAZY_DAVE_CRAZY},
    {"{SCREAM}", "anim_smalltalk", FoleyType::FOLEY_CRAZY_DAVE_SCREAM},
    {"{SCREAM2}", "anim_mediumtalk", FoleyType::FOLEY_CRAZY_DAVE_SCREAM_2},
});

} // namespace

// ... or hold something in his hand
struct CrazyDaveItem {
  const char *mTag;
  ReanimationType mReanimType;
  const char *mAnimName = "bag";
  ReanimLoopType mLoopType = ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD;
  float mAnimRate = 24.0f;
  bool mIsFrozen = false;
  bool mStartsAtEnd = false;
  Image **mBagImage = nullptr;
  float mOffsetX;
  float mOffsetY;
  float mScale = 1.0f;
  FoleyType mFoleyType = FoleyType::FOLEY_CRAZY_DAVE_LONG;
};

namespace {
constexpr auto CRAZY_DAVE_ITEMS = std::to_array<CrazyDaveItem>({
    {
        .mTag = "{SHOW_WALLNUT}",
        .mReanimType = ReanimationType::REANIM_WALLNUT,
        .mAnimName = "anim_idle",
        .mLoopType = ReanimLoopType::REANIM_LOOP,
        .mAnimRate = 12.0f,
        .mOffsetX = 100.0f,
        .mOffsetY = 393.0f,
        .mScale = 1.2f,
        .mFoleyType = FoleyType::FOLEY_CRAZY_DAVE_SCREAM_2,
    },
    {
        .mTag = "{SHOW_HAMMER}",
        .mReanimType = ReanimationType::REANIM_HAMMER,
        .mAnimName = "anim_whack_zombie",
        .mStartsAtEnd = true,
        .mOffsetX = 62.0f,
        .mOffsetY = 445.0f,
        .mScale = 1.5f,
    },
    {.mTag = "{SHOW_FERTILIZER}", .mReanimType = ReanimationType::REANIM_ZENGARDEN_FERTILIZER, .mIsFrozen = true, .mOffsetX = 102.0f, .mOffsetY = 412.0f},
    {.mTag = "{SHOW_TREE_FOOD}", .mReanimType = ReanimationType::REANIM_TREEOFWISDOM_TREEFOOD, .mIsFrozen = true, .mOffsetX = 102.0f, .mOffsetY = 412.0f},
    {.mTag = "{SHOW_MONEYBAG}", .mReanimType = ReanimationType::REANIM_ZENGARDEN_FERTILIZER, .mIsFrozen = true, .mBagImage = &IMAGE_MONEYBAG, .mOffsetX = 90.0f, .mOffsetY = 405.0f},
});

// The number of characters of a message that are not part of a {CONTROL_WORD}
int CountSpokenCharacters(const std::string &theMessage) {
  int aCount = 0;
  bool aIsControlWord = false;
  for (char const aChar : theMessage) {
    if (aChar == '{') {
      aIsControlWord = true;
    } else if (aChar == '}') {
      aIsControlWord = false;
    } else if (!aIsControlWord) {
      aCount++;
    }
  }
  return aCount;
}

FoleyType GetCrazyDaveHandingFoley(const std::string &theMessage) {
  if (theMessage.contains("{SHORT_SOUND}")) {
    return FoleyType::FOLEY_CRAZY_DAVE_SHORT;
  }
  if (theMessage.contains("{SCREAM}")) {
    return FoleyType::FOLEY_CRAZY_DAVE_SCREAM;
  }
  return FoleyType::FOLEY_CRAZY_DAVE_LONG;
}

} // namespace

void LawnApp::CrazyDaveTalkMessage(const std::string &theMessage) {
  Reanimation *aCrazyDaveReanim = ReanimationTryToGet(mCrazyDaveReanimID);
  if (aCrazyDaveReanim == nullptr) {
    mCrazyDaveMessageText = theMessage;
    return;
  }

  if ((mCrazyDaveState == CrazyDaveState::CRAZY_DAVE_HANDING_TALKING ||
       mCrazyDaveState == CrazyDaveState::CRAZY_DAVE_HANDING_IDLING) &&
      !theMessage.contains("{HANDING}")) {
    CrazyDaveDoneHanding();
  }

  bool const aDoSound = !theMessage.contains("{NO_SOUND}");
  if (aDoSound) {
    CrazyDaveStopSound();
  }

  aCrazyDaveReanim->SetImageOverride("Dave_mouths", nullptr);

  if (mCrazyDaveState != CrazyDaveState::CRAZY_DAVE_TALKING || aDoSound) {
    CrazyDaveSpeak(*aCrazyDaveReanim, theMessage, aDoSound);
  }

  mCrazyDaveMessageText = theMessage;
}

void LawnApp::CrazyDaveSpeak(Reanimation &theCrazyDaveReanim, const std::string &theMessage, bool theDoSound) {
  if (theMessage.contains("{HANDING}")) {
    theCrazyDaveReanim.PlayReanim("anim_talk_handing", ReanimLoopType::REANIM_LOOP, 50, 12.0f);
    if (theDoSound) {
      PlayFoley(GetCrazyDaveHandingFoley(theMessage));
    }
    mCrazyDaveState = CrazyDaveState::CRAZY_DAVE_HANDING_TALKING;
    return;
  }

  for (const CrazyDaveTalk &aTalk : CRAZY_DAVE_TALKS) {
    if (theMessage.contains(aTalk.mTag)) {
      CrazyDavePlayTalk(theCrazyDaveReanim, aTalk.mAnimName, aTalk.mFoleyType, theDoSound);
      return;
    }
  }

  for (const CrazyDaveItem &anItem : CRAZY_DAVE_ITEMS) {
    if (theMessage.contains(anItem.mTag)) {
      CrazyDaveShowItem(theCrazyDaveReanim, anItem, theDoSound);
      return;
    }
  }

  int const aLength = CountSpokenCharacters(theMessage);
  if (aLength < 23) {
    CrazyDavePlayTalk(theCrazyDaveReanim, "anim_smalltalk", FoleyType::FOLEY_CRAZY_DAVE_SHORT, theDoSound);
  } else if (aLength < 52) {
    CrazyDavePlayTalk(theCrazyDaveReanim, "anim_mediumtalk", FoleyType::FOLEY_CRAZY_DAVE_LONG, theDoSound);
  } else {
    CrazyDavePlayTalk(theCrazyDaveReanim, "anim_blahblah", FoleyType::FOLEY_CRAZY_DAVE_EXTRA_LONG, theDoSound);
  }
}

void LawnApp::CrazyDavePlayTalk(Reanimation &theCrazyDaveReanim, const char *theAnimName, FoleyType theFoleyType, bool theDoSound) {
  theCrazyDaveReanim.PlayReanim(theAnimName, ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 50, 12.0f);
  if (theDoSound) {
    PlayFoley(theFoleyType);
  }
  mCrazyDaveState = CrazyDaveState::CRAZY_DAVE_TALKING;
}

void LawnApp::CrazyDaveShowItem(Reanimation &theCrazyDaveReanim, const CrazyDaveItem &theItem, bool theDoSound) {
  theCrazyDaveReanim.PlayReanim("anim_talk_handing", ReanimLoopType::REANIM_LOOP, 50, 12.0f);

  Reanimation *aItemReanim = AddReanimation(0.0f, 0.0f, 0, theItem.mReanimType);
  aItemReanim->PlayReanim(theItem.mAnimName, theItem.mLoopType, 0, theItem.mAnimRate);
  if (theItem.mIsFrozen) {
    aItemReanim->mAnimRate = 0.0f;
  }
  if (theItem.mStartsAtEnd) {
    aItemReanim->mAnimTime = 1.0f;
  }
  if (theItem.mBagImage != nullptr) {
    aItemReanim->SetImageOverride("bag", *theItem.mBagImage);
  }

  ReanimatorTrackInstance *aHandTrackInstance = theCrazyDaveReanim.GetTrackInstanceByName("Dave_handinghand");
  AttachEffect *aAttachEffect =
      aHandTrackInstance ? AttachReanim(aHandTrackInstance->mAttachmentID, aItemReanim, theItem.mOffsetX, theItem.mOffsetY)
                         : nullptr;
  if (aAttachEffect) {
    aAttachEffect->mOffset.m00 = theItem.mScale;
    aAttachEffect->mOffset.m11 = theItem.mScale;
  }

  theCrazyDaveReanim.Update();

  if (theDoSound) {
    PlayFoley(theItem.mFoleyType);
  }

  mCrazyDaveState = CrazyDaveState::CRAZY_DAVE_HANDING_TALKING;
}

void LawnApp::CrazyDaveStopTalking() {
  bool aDoneHanding = true;
  if (mGameMode == GameMode::GAMEMODE_UPSELL) {
    aDoneHanding = false;
  }
  if (aDoneHanding && mCrazyDaveState == CrazyDaveState::CRAZY_DAVE_HANDING_TALKING) {
    CrazyDaveDoneHanding();
  }

  Reanimation *aCrazyDaveReanim = ReanimationTryToGet(mCrazyDaveReanimID);
  if (aCrazyDaveReanim) {
    aCrazyDaveReanim->SetImageOverride("Dave_mouths", nullptr);
  }
  if (mCrazyDaveState == CrazyDaveState::CRAZY_DAVE_HANDING_TALKING && !aDoneHanding) {
    if (aCrazyDaveReanim) {
      aCrazyDaveReanim->PlayReanim("anim_idle_handing", ReanimLoopType::REANIM_LOOP, 20, 12.0f);
    }
    mCrazyDaveState = CrazyDaveState::CRAZY_DAVE_HANDING_IDLING;
  } else if (mCrazyDaveState == CrazyDaveState::CRAZY_DAVE_TALKING ||
             mCrazyDaveState == CrazyDaveState::CRAZY_DAVE_HANDING_TALKING) {
    if (aCrazyDaveReanim) {
      aCrazyDaveReanim->PlayReanim("anim_idle", ReanimLoopType::REANIM_LOOP, 20, 12.0f);
    }
    mCrazyDaveState = CrazyDaveState::CRAZY_DAVE_IDLING;
  }

  mCrazyDaveMessageIndex = -1;
  mCrazyDaveMessageText.clear();
  CrazyDaveStopSound();
}

void LawnApp::UpdateCrazyDave() {
  Reanimation *aCrazyDaveReanim = ReanimationTryToGet(mCrazyDaveReanimID);
  if (aCrazyDaveReanim == nullptr) {
    return;
  }

  if (mCrazyDaveState == CrazyDaveState::CRAZY_DAVE_ENTERING || mCrazyDaveState == CrazyDaveState::CRAZY_DAVE_TALKING) {
    if (aCrazyDaveReanim->mLoopCount > 0) {
      aCrazyDaveReanim->PlayReanim("anim_idle", ReanimLoopType::REANIM_LOOP, 20, 12.0f);
      mCrazyDaveState = CrazyDaveState::CRAZY_DAVE_IDLING;
    }
  } else if (mCrazyDaveState == CrazyDaveState::CRAZY_DAVE_HANDING_TALKING) {
    if (aCrazyDaveReanim->mLoopCount > 0) {
      aCrazyDaveReanim->PlayReanim("anim_idle_handing", ReanimLoopType::REANIM_LOOP, 20, 12.0f);
      mCrazyDaveState = CrazyDaveState::CRAZY_DAVE_HANDING_IDLING;
    }
  } else if (mCrazyDaveState == CrazyDaveState::CRAZY_DAVE_LEAVING && aCrazyDaveReanim->mLoopCount > 0) {
    CrazyDaveDie();
  }

  if (mCrazyDaveState == CrazyDaveState::CRAZY_DAVE_IDLING ||
      mCrazyDaveState == CrazyDaveState::CRAZY_DAVE_HANDING_IDLING) {
    if (mCrazyDaveMessageText.contains("{MOUTH_BIG_SMILE}")) {
      aCrazyDaveReanim->SetImageOverride("Dave_mouths", IMAGE_REANIM_CRAZYDAVE_MOUTH1);
    } else if (mCrazyDaveMessageText.contains("{MOUTH_SMALL_SMILE}")) {
      aCrazyDaveReanim->SetImageOverride("Dave_mouths", IMAGE_REANIM_CRAZYDAVE_MOUTH5);
    } else if (mCrazyDaveMessageText.contains("{MOUTH_BIG_OH}")) {
      aCrazyDaveReanim->SetImageOverride("Dave_mouths", IMAGE_REANIM_CRAZYDAVE_MOUTH4);
    } else if (mCrazyDaveMessageText.contains("{MOUTH_SMALL_OH}")) {
      aCrazyDaveReanim->SetImageOverride("Dave_mouths", IMAGE_REANIM_CRAZYDAVE_MOUTH6);
    }
  }

  if (mCrazyDaveState == CrazyDaveState::CRAZY_DAVE_IDLING || mCrazyDaveState == CrazyDaveState::CRAZY_DAVE_TALKING ||
      mCrazyDaveState == CrazyDaveState::CRAZY_DAVE_HANDING_TALKING ||
      mCrazyDaveState == CrazyDaveState::CRAZY_DAVE_HANDING_IDLING) {
    mCrazyDaveBlinkCounter--;
    if (mCrazyDaveBlinkCounter <= 0) {
      mCrazyDaveBlinkCounter = RandRangeInt(400, 800);
      Reanimation *aBlinkReanim = AddReanimation(0.0f, 0.0f, 0, ReanimationType::REANIM_CRAZY_DAVE);
      aBlinkReanim->SetFramesForLayer("anim_blink");
      aBlinkReanim->mLoopType = ReanimLoopType::REANIM_PLAY_ONCE_FULL_LAST_FRAME_AND_HOLD;
      aBlinkReanim->mAnimRate = 15.0f;
      aBlinkReanim->AttachToAnotherReanimation(aCrazyDaveReanim, "Dave_head");
      aBlinkReanim->mColorOverride = aCrazyDaveReanim->mColorOverride;
      aCrazyDaveReanim->AssignRenderGroupToTrack("Dave_eye", RENDER_GROUP_HIDDEN);
      mCrazyDaveBlinkReanimID = ReanimationGetID(aBlinkReanim);
    }
  }

  Reanimation const *aBlinkReanim = ReanimationTryToGet(mCrazyDaveBlinkReanimID);
  if (aBlinkReanim && aBlinkReanim->mLoopCount > 0) {
    aCrazyDaveReanim->AssignRenderGroupToTrack("Dave_eye", RENDER_GROUP_NORMAL);
    RemoveReanimation(mCrazyDaveBlinkReanimID);
    mCrazyDaveBlinkReanimID = ReanimationID::REANIMATIONID_NULL;
  }

  aCrazyDaveReanim->Update();
}

void LawnApp::DrawCrazyDave(Graphics *g) {
  Reanimation *aCrazyDaveReanim = ReanimationTryToGet(mCrazyDaveReanimID);
  if (aCrazyDaveReanim == nullptr) {
    return;
  }

  if (static_cast<unsigned int>(!mCrazyDaveMessageText.empty()) != 0u) {
    Image *aBubbleImage = IMAGE_STORE_SPEECHBUBBLE2;
    int aPosX = 285;
    int aPosY = 20;
    if (GetDialog(static_cast<int>(Dialogs::DIALOG_STORE))) {
      aBubbleImage = IMAGE_STORE_SPEECHBUBBLE;
      aPosX -= 180;
      aPosY -= 78;
    } else if (mGameMode == GameMode::GAMEMODE_UPSELL) {
      aPosX += 130;
      aPosY += 70;
    }
    g->DrawImage(aBubbleImage, aPosX, aPosY);

    std::string aBubbleText = mCrazyDaveMessageText;
    Rect aRect(aPosX + 25, aPosY + 6, 233, 144);
    if (aBubbleText.contains("{SHAKE}")) {
      aBubbleText = TodReplaceString(aBubbleText, "{SHAKE}", "");
      static std::minstd_rand aShakeRandom(mAppRandSeed);
      std::uniform_int_distribution<int> anOffset(0, 1);
      aRect.mX += anOffset(aShakeRandom);
      aRect.mY += anOffset(aShakeRandom);
    }

    bool aClickToContinue = true;
    if (mGameMode == GameMode::GAMEMODE_UPSELL) {
      aClickToContinue = false;
    } else if (aBubbleText.contains("{NO_CLICK}")) {
      aBubbleText = TodReplaceString(aBubbleText, "{NO_CLICK}", "");
      aClickToContinue = false;
    }

    TodDrawStringWrapped(g, aBubbleText, aRect, FONT_BRIANNETOD16, Color::BLACK,
                         DrawStringJustification::DS_ALIGN_CENTER_VERTICAL_MIDDLE);
    if (aClickToContinue) {
      TodDrawString(g, "[CLICK_TO_CONTINUE]", aPosX + 139, aPosY + 140, FONT_PICO129, Color::BLACK,
                    DrawStringJustification::DS_ALIGN_CENTER);
    }
  }

  aCrazyDaveReanim->Draw(g);
}

int LawnApp::GetNumPreloadingTasks() const {
  int aTaskCount = 0;
  if (mPlayerInfo) {
    for (SeedType const aSeedType : AllPlants()) {
      if (SeedTypeAvailable(aSeedType) || HasFinishedAdventure()) {
        aTaskCount++;
      }
    }

    for (ZombieType const aZombieType : ZombieType::All()) {
      if (HasFinishedAdventure() || HasMetZombie(aZombieType, mPlayerInfo->mLevel)) {
        aTaskCount++;
      }
    }
  }
  return aTaskCount;
}

void LawnApp::PreloadForUser() {
  const bool aStartup = !mLoadingThreadCompleted;
  if (!aStartup) {
    mNumLoadingThreadTasks = 0;
    mCompletedLoadingThreadTasks = 0;
  }

  auto const aPreloadCanceled = [this, aStartup] {
    if (aStartup && mQuickLoadRequested.load(std::memory_order_relaxed)) {
      TodTraceAndLog("[LawnProject] - preload canceled\n");
      return true;
    }
    return mShutdown || mCloseRequest || mLoadingFailed;
  };
  if (aPreloadCanceled()) {
    return;
  }

  mNumLoadingThreadTasks += GetNumPreloadingTasks() + 12;
  ReanimatorEnsureDefinitionLoaded(ReanimationType::REANIM_PUFF, true);
  ReanimatorEnsureDefinitionLoaded(ReanimationType::REANIM_LAWN_MOWERED_ZOMBIE, true);
  ReanimatorEnsureDefinitionLoaded(ReanimationType::REANIM_READYSETPLANT, true);
  ReanimatorEnsureDefinitionLoaded(ReanimationType::REANIM_FINAL_WAVE, true);
  ReanimatorEnsureDefinitionLoaded(ReanimationType::REANIM_SUN, true);
  ReanimatorEnsureDefinitionLoaded(ReanimationType::REANIM_TEXT_FADE_ON, true);
  ReanimatorEnsureDefinitionLoaded(ReanimationType::REANIM_ZOMBIE, true);
  ReanimatorEnsureDefinitionLoaded(ReanimationType::REANIM_ZOMBIE_NEWSPAPER, true);
  ReanimatorEnsureDefinitionLoaded(ReanimationType::REANIM_SELECTOR_SCREEN, true);
  ReanimatorEnsureDefinitionLoaded(ReanimationType::REANIM_ZOMBIE_HAND, true);

  // Zombatar assets
  ReanimatorEnsureDefinitionLoaded(ReanimationType::REANIM_ZOMBATAR_HEAD, true);
  ReanimatorEnsureDefinitionLoaded(ReanimationType::REANIM_FLAG, true);
  mCompletedLoadingThreadTasks += 12;

  if (mPlayerInfo) {
    for (SeedType const aSeedType : AllPlants()) {
      if (SeedTypeAvailable(aSeedType) || HasFinishedAdventure()) {
        Plant::PreloadPlantResources(aSeedType);
        mCompletedLoadingThreadTasks++;

        if (aPreloadCanceled()) {
          return;
        }
      }
    }

    for (ZombieType const aZombieType : ZombieType::All()) {
      if (!HasFinishedAdventure() && !HasMetZombie(aZombieType, mPlayerInfo->mLevel)) {
        continue;
      }

      Zombie::PreloadZombieResources(aZombieType);
      mCompletedLoadingThreadTasks++;

      if (aPreloadCanceled()) {
        return;
      }
    }
  }

  const int aTotalTasks = mNumLoadingThreadTasks.load();
  const int aCompletedTasks = mCompletedLoadingThreadTasks.load();
  if (aCompletedTasks != aTotalTasks) {
    TodErrorMessageBox(std::format("[LawnProject] - num preload tasks wasn't calculated correctly\nQueued: {} | Completed: {}", aTotalTasks, aCompletedTasks), "[LawnProject] - Loading Error");
    TodTraceAndLog("[LawnProject] - num preload tasks wasn't calculated correctly");
  }
}

std::string LawnApp::Pluralize(int theCount, const std::string &theSingular, const std::string &thePlural) {
  if (theCount == 1) {
    return TodReplaceNumberString(theSingular, "{COUNT}", theCount);
  }

  return TodReplaceNumberString(thePlural, "{COUNT}", theCount);
}

int LawnApp::GetNumTrophies(ChallengePage thePage) const {
  int aNumTrophies = 0;

  for (int i = 0; i < NUM_CHALLENGE_MODES; i++) {
    const ChallengeDefinition &aDef = GetChallengeDefinition(i);
    if (aDef.mPage == thePage && HasBeatenChallenge(aDef.mChallengeMode)) {
      aNumTrophies++;
    }
  }

  return aNumTrophies;
}

int LawnApp::TrophiesNeedForGoldSunflower() const {
  return 48 - GetNumTrophies(ChallengePage::CHALLENGE_PAGE_SURVIVAL) - GetNumTrophies(ChallengePage::CHALLENGE_PAGE_CHALLENGE) -
         GetNumTrophies(ChallengePage::CHALLENGE_PAGE_PUZZLE);
}

bool LawnApp::EarnedGoldTrophy() const {
  return HasFinishedAdventure() && TrophiesNeedForGoldSunflower() <= 0;
}

void LawnApp::FinishZenGardenToturial() {
  mBoardResult = BoardResult::BOARDRESULT_WON;
  KillBoard();
  PreNewGame(GameMode::GAMEMODE_ADVENTURE, false);
}

bool LawnApp::IsTrialStageLocked() const {
  if (mDebugTrialLocked) {
    return true;
  }

  return mTrialType == TrialType::TRIALTYPE_STAGELOCKED;
}

void LawnApp::InitHook() {
}

std::string LawnApp::GetMoneyString(int theAmount) {
  int aValue = theAmount * 10;
  if (aValue > 999999) {
    return std::format("${},{:03},{:03}", aValue / 1000000, (aValue - aValue / 1000000 * 1000000) / 1000,
                       aValue - aValue / 1000 * 1000);
  }
  if (aValue > 9999) {
    return std::format("${},{:03}", aValue / 1000, aValue - aValue / 1000 * 1000);
  }
  return std::format("${}", aValue);
}

std::string LawnGetCurrentLevelName() {
  return gLawnApp != nullptr ? gLawnApp->GetCurrentLevelName() : "Before App";
}

std::string LawnApp::GetCurrentLevelName() const {
  if (mGameScene == GameScenes::SCENE_LOADING) {
    return "Game Loading";
  }
  if (mGameScene == GameScenes::SCENE_MENU) {
    return "Game Selector";
  }
  if (mGameScene == GameScenes::SCENE_AWARD) {
    return "Award Screen";
  }
  if (mGameScene == GameScenes::SCENE_CHALLENGE) {
    return "Challenge Screen";
  }
  if (mGameScene == GameScenes::SCENE_CREDIT) {
    return "Credits";
  }
  if (mBoard == nullptr) {
    return "Not Playing";
  }

  if (IsFirstTimeAdventureMode()) {
    return GetStageString(mBoard->mLevel);
  }
  if (IsAdventureMode()) {
    return std::format("F{}", GetStageString(mBoard->mLevel));
  }

  return GetCurrentChallengeDef().mChallengeName;
}

bool LawnApp::CanDoPinataMode() const {
  if (mPlayerInfo == nullptr) {
    return false;
  }

  return mPlayerInfo->mChallengeRecords[static_cast<int>(GameMode::GAMEMODE_TREE_OF_WISDOM) -
                                        static_cast<int>(GameMode::GAMEMODE_SURVIVAL_NORMAL_STAGE_1)] >= 1000;
}

bool LawnApp::CanDoDanceMode() const {
  if (mPlayerInfo == nullptr) {
    return false;
  }

  return mPlayerInfo->mChallengeRecords[static_cast<int>(GameMode::GAMEMODE_TREE_OF_WISDOM) -
                                        static_cast<int>(GameMode::GAMEMODE_SURVIVAL_NORMAL_STAGE_1)] >= 500;
}

bool LawnApp::CanDoDaisyMode() const {
  if (mPlayerInfo == nullptr) {
    return false;
  }

  return mPlayerInfo->mChallengeRecords[static_cast<int>(GameMode::GAMEMODE_TREE_OF_WISDOM) -
                                        static_cast<int>(GameMode::GAMEMODE_SURVIVAL_NORMAL_STAGE_1)] >= 100;
}

void LawnApp::PlaySample(int theSoundNum) {
  if (!mMuteSoundsForCutscene) {
    SexyAppBase::PlaySample(theSoundNum);
  }
}

void LawnApp::SwitchScreenMode(bool theWantWindowed, bool theForce) {
  SexyAppBase::SwitchScreenMode(theWantWindowed, theForce);

  auto *aSettingsDialog = static_cast<SettingsDialog *>(GetDialog(static_cast<int>(Dialogs::DIALOG_SETTINGS)));
  if (aSettingsDialog) {
    aSettingsDialog->mFullscreenCheckbox->SetChecked(!mIsWindowed, false);
  }
}

void LawnApp::TraceLoadGroup(const char *theGroupName, int theGroupTime, int theTotalGroupWeigth, int theTaskWeight) {
  TodTraceAndLog("[LawnProject] - Loaded Group \"{}\" (Containing {} Resources) in {} ms", theGroupName, theTotalGroupWeigth / theTaskWeight, theGroupTime);
}

/* #################################################################################################### */

// Unimplemented features from beta versions of PvZ
// Used the PopCap BetaSupport server. Useless for modders

void LawnApp::BetaSubmit(bool theAskForComments) {
}

void LawnApp::BetaRecordLevelStats() {
}

/* #################################################################################################### */

void LawnApp::DoRegister() {
}

bool LawnApp::CanDoRegisterDialog() {
  return false;
}

void LawnApp::FinishModelessDialogs() {
}

bool LawnApp::NeedRegister() {
  return false;
}

void LawnApp::UpdateRegisterInfo() {
}
