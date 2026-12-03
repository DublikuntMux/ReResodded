#pragma once

#include <atomic>
#include <cstdint>
#include <list>
#include <memory>
#include <optional>
#include <string>

#include "Common/ConstEnums.hpp"
#include "Gameplay/GameModes.hpp"
#include "Objects/PlantType.hpp"
#include "Objects/ZombieType.hpp"
#include "SexyAppFramework/Insets.hpp"
#include "SexyAppFramework/SexyAppBase.hpp"

class Achievements;
class Board;
class GameSelector;
class ChallengeDefinition;
class SeedChooserScreen;
class AwardScreen;
class CreditScreen;
class TodFoley;
class PoolEffect;
class ZenGarden;
class PottedPlant;
class EffectSystem;
class TodParticleSystem;
class Reanimation;
class ReanimatorCache;
class ProfileMgr;
class PlayerInfo;
class Music;
class TitleScreen;
class ChallengeScreen;
class StoreScreen;
class AlmanacDialog;
class TypingCheck;
#if LAWN_DEBUG_TOOLS
class DebuggerWindow;
#endif

namespace Sexy {
class Dialog;
class Graphics;
class ButtonWidget;
class Version;
}; // namespace Sexy

enum class FoleyType : int;

using ButtonList = std::list<Sexy::ButtonWidget *>;
using ImageList = std::list<Sexy::Image *>;

class LevelStats {
public:
  int mUnusedLawnMowers = 0;

  LevelStats() {
    Reset();
  }
  void Reset() {
    mUnusedLawnMowers = 0;
  }
};

struct CrazyDaveItem;

class LawnApp : public Sexy::SexyAppBase {
public:
  // Set by the board itself while it is constructed, because the objects it creates look it up here.
  Board *mBoard = nullptr;
  std::unique_ptr<Board> mBoardOwner;
  std::unique_ptr<TitleScreen> mTitleScreen;
  std::unique_ptr<GameSelector> mGameSelector;
  std::unique_ptr<SeedChooserScreen> mSeedChooserScreen;
  std::unique_ptr<AwardScreen> mAwardScreen;
  std::unique_ptr<CreditScreen> mCreditScreen;
  std::unique_ptr<ChallengeScreen> mChallengeScreen;
  std::unique_ptr<TodFoley> mSoundSystem;
  ButtonList mControlButtonList;
  ImageList mCreatedImageList;
  std::string mMod;
  bool mRegisterResourcesLoaded = false;
#ifdef _DEBUG
  bool mTodCheatKeys = true;
#else
  bool mTodCheatKeys = false;
#endif
  GameMode mGameMode = GameMode::GAMEMODE_ADVENTURE;
  GameScenes mGameScene = GameScenes::SCENE_LOADING;
  bool mLoadingZombiesThreadCompleted = true;
  bool mFirstTimeGameSelector = true;
  int mGamesPlayed = 0;
  int mMaxExecutions = 0;
  int mMaxPlays = 0;
  int mMaxTime = 0;
  bool mEasyPlantingCheat = false;
  std::unique_ptr<PoolEffect> mPoolEffect;
  std::unique_ptr<ZenGarden> mZenGarden;
  std::unique_ptr<EffectSystem> mEffectSystem;
  std::unique_ptr<ReanimatorCache> mReanimatorCache;
  std::unique_ptr<ProfileMgr> mProfileMgr;
  PlayerInfo *mPlayerInfo = nullptr;
  std::unique_ptr<Achievements> mAchievements;
  std::unique_ptr<LevelStats> mLastLevelStats;
  std::atomic<bool> mCloseRequest = false;
  std::atomic<bool> mLoaderScreenIsLoaded = false;
  std::atomic<bool> mQuickLoadRequested = false;
  int mAppCounter = 0;
  std::unique_ptr<Music> mMusic;
  ReanimationID mCrazyDaveReanimID = ReanimationID::REANIMATIONID_NULL;
  CrazyDaveState mCrazyDaveState = CrazyDaveState::CRAZY_DAVE_OFF;
  int mCrazyDaveBlinkCounter = 0;
  ReanimationID mCrazyDaveBlinkReanimID = ReanimationID::REANIMATIONID_NULL;
  int mCrazyDaveMessageIndex = -1;
  std::string mCrazyDaveMessageText;

#if LAWN_DEBUG_TOOLS
  bool mDebuggerEnabled = false;
  std::unique_ptr<DebuggerWindow> mDebugWindow;
#endif
  unsigned int mAppRandSeed;
  int64_t mSessionID = 0;
  int mPlayTimeActiveSession = 0;
  int mPlayTimeInactiveSession = 0;
  BoardResult mBoardResult{};
  bool mSawYeti = false;
  std::unique_ptr<TypingCheck> mKonamiCheck;
  std::unique_ptr<TypingCheck> mMustacheCheck;
  std::unique_ptr<TypingCheck> mMoustacheCheck;
  std::unique_ptr<TypingCheck> mSuperMowerCheck;
  std::unique_ptr<TypingCheck> mSuperMowerCheck2;
  std::unique_ptr<TypingCheck> mFutureCheck;
  std::unique_ptr<TypingCheck> mPinataCheck;
  std::unique_ptr<TypingCheck> mDanceCheck;
  std::unique_ptr<TypingCheck> mDaisyCheck;
  std::unique_ptr<TypingCheck> mSukhbirCheck;
  bool mMustacheMode = false;
  bool mSuperMowerMode = false;
  bool mFutureMode = false;
  bool mPinataMode = false;
  bool mDanceMode = false;
  bool mDaisyMode = false;
  bool mSukhbirMode = false;
  TrialType mTrialType = TrialType::TRIALTYPE_NONE;
  bool mDebugTrialLocked = false;
  bool mMuteSoundsForCutscene = false;

  LawnApp();
  ~LawnApp() override;

  /// @brief Close the Options Dialog
  /// @return True if it exists, false otherwise
  bool KillNewOptionsDialog();

  /// @brief Handle the gaining of the window's focus
  void GotFocus() override;

  /// @brief Handle the window's loss of focus
  void LostFocus() override;

  /// @brief Perform extra code post-init
  void InitHook() override;

  /// @return The mouse insets of a widget that takes input in the side areas
  Sexy::Insets GetSideInsets();

  /// @brief Cover the side areas that the current screen has nothing to show in
  void DrawSideBars(Sexy::Graphics *g);

  /// @brief Draw a background image that may be wider than the screen's 800 pixel layout
  void DrawBackground(Sexy::Graphics *g, Sexy::Image *theImage);

  /// @brief Write values from the games registry
  void WriteToRegistry() override;

  /// @brief Read values from the games registry
  void ReadFromRegistry() override;

  /// @brief Start the loading thread
  void LoadingThreadProc() override;

  /// @brief Handle the end of loading
  virtual void LoadingCompleted();

  /// @brief Handle a failed URL opening
  /// @param theURL The URL accessed
  void URLOpenFailed(const std::string &theURL) override;

  /// @brief Handle a successful URL opening
  /// @param theURL The URL accessed
  void URLOpenSucceeded(const std::string &theURL) override;

  /// @brief Try to open an URL in the web browser
  /// @param theURL The URL to access
  /// @param shutdownOnOpen Should we shutdown on opening
  /// @return True if we opened the URL, false otherwise
  bool OpenURL(const std::string &theURL, bool theShutdownOnOpen) override;

  /// @brief Handle the pressing of a debug key
  /// @param theKey The key pressed
  /// @return True if the key press did something, false otherwise
  bool DebugKeyDown(int theKey) override;

  /// @brief Handle the parsing of a command parameter
  /// @param theParamName The name of the parameter
  /// @param theParamValue The value of the parameter
  void HandleCmdLineParam(const std::string &theParamName, const std::string &theParamValue) override;

  /// @brief Confirm the user wants to quit
  void ConfirmQuit();

  /// @brief Check for a new update (Unimplemented)
  static void CheckForUpdates() {
    ;
  }

  /// @brief Create a profile dialog
  void DoUserDialog();

  /// @brief Handle the end of the profile dialog
  /// @param isYes Did we change the profile
  void FinishUserDialog(bool theIsYes);

  /// @brief Create a profile creation dialog
  void DoCreateUserDialog();

  /// @brief Create a cheat dialog
  void DoCheatDialog();

  /// @brief Handle the end of a cheat
  /// @param isYes Did we apply the cheat
  void FinishCheatDialog(bool theIsYes);

  /// @brief Handle the end of a profile creation
  /// @param isYes Did we accept the creation
  void FinishCreateUserDialog(bool theIsYes);

  /// @brief Handle a profile deletion
  /// @param theName The deleted profile name
  void DoConfirmDeleteUserDialog(const std::string &theName);

  /// @brief Handle the end of a profile deletion
  /// @param isYes Did we accept the deletion
  void FinishConfirmDeleteUserDialog(bool theIsYes);

  /// @brief Handle a profile renaming
  /// @param theName The new profile name
  void DoRenameUserDialog(const std::string &theName);

  /// @brief Handle the end of a profile renaming
  /// @param isYes Did we accept the rename
  void FinishRenameUserDialog(bool theIsYes);

  /// @brief Handle a profile name error
  /// @param theId The dialog's id that we originated from
  void FinishNameError(int theId);

  /// @brief Handle the restarting from a confirm selling
  void FinishRestartConfirmDialog();

  /// @brief Create the confirm selling dialog
  /// @param theMessage The message to display in the dialog
  void DoConfirmSellDialog(const std::string &theMessage);

  /// @brief Create the confirm purchase dialog
  /// @param theMessage The message to display in the dialog
  void DoConfirmPurchaseDialog(const std::string &theMessage);

  /// @brief Destroy Times Up Dialog
  void FinishTimesUpDialog();

  /// @brief Destroy the Board
  void KillBoard();

  /// @brief Create a new Board
  void MakeNewBoard();

  /// @brief Start the main gameplay (Destroy SeedChooser, set GameScene)
  void StartPlaying();

  /// @brief Try to load a game from the savefile
  /// @return True if it loaded successfully, false otherwise
  bool TryLoadGame();

  /// @brief Create a brand new game
  void NewGame();

  /// @brief Handle the starting of a game
  /// @param theGameMode The GameMode to start
  /// @param theLookForSavedGame Should we look for an existing savefile
  void PreNewGame(GameMode theGameMode, bool theLookForSavedGame);

  /// @brief Open the GameSelector
  void ShowGameSelector();

  /// @brief Close the GameSelector
  void KillGameSelector();

  /// @brief Open the Award Screen
  /// @param theAwardType The type of award to present (see AwardType enum)
  void ShowAwardScreen(AwardType theAwardType);

  /// @brief Close the Award Screen
  void KillAwardScreen();

  /// @brief Open the SeedChooser
  void ShowSeedChooserScreen();

  /// @brief Close the SeedChooser
  void KillSeedChooserScreen();

  /// @brief Return to the GameSelector from the Board
  void DoBackToMain();

  /// @brief Do the Board exit confirmation dialog
  void DoConfirmBackToMain();

  /// @brief Open the Options Menu
  /// @param theFromGameSelector Did we open from the GameSelector
  void DoNewOptions(bool theFromGameSelector);

  /// @brief Attempt to Register (Unimplemented)
  void DoRegister();

  /// @brief Can open the Registering Dialog (Unimplemented)
  /// @return True if we can register, false otherwise
  static bool CanDoRegisterDialog();

  /// @brief Write the PlayerInfo to Disk
  /// @return Always true
  bool WriteCurrentUserConfig() const;

  /// @brief Open the Continue Dialog
  void DoContinueDialog();

  /// @brief Open the Pause Dialog
  void DoPauseDialog();

  /// @brief Handle the closing of modeless dialogs (Unimplemented)
  void FinishModelessDialogs();

  /// @brief Create a new dialog and focus on it
  /// @param theDialogId The ID of the dialog (determines the behavior on closing and opening)
  /// @param isModal Is the dialog a modal dialog
  /// @param theDialogHeader Text translation key for header
  /// @param theDialogLines Text translation key for the content
  /// @param theDialogFooter Text translation key for footer
  /// @param theButtonMode Button creation flags
  /// @return The created dialog
  Sexy::Dialog *DoDialog(int theDialogId,
                         bool theIsModal,
                         const std::string &theDialogHeader,
                         const std::string &theDialogLines,
                         const std::string &theDialogFooter,
                         int theButtonMode) override;

  /// @brief After 30 ticks create a new dialog and focus on it
  /// @param theDialogId The ID of the dialog (determines the behavior on closing and opening)
  /// @param isModal Is the dialog a modal dialog
  /// @param theDialogHeader Text translation key for header
  /// @param theDialogLines Text translation key for the content
  /// @param theDialogFooter Text translation key for footer
  /// @param theButtonMode Button creation flags
  /// @return The created dialog
  virtual Sexy::Dialog *DoDialogDelay(int theDialogId,
                                      bool theIsModal,
                                      const std::string &theDialogHeader,
                                      const std::string &theDialogLines,
                                      const std::string &theDialogFooter,
                                      int theButtonMode);

  /// @brief Shutdown the game
  void Shutdown() override;

  /// @brief Initialize the game
  void Init() override;

  /// @brief Start the game
  void Start() override;

  /// @brief create a new dialog
  /// @param theDialogId The ID of the dialog (determines the behavior on closing and opening)
  /// @param isModal Is the dialog a modal dialog
  /// @param theDialogHeader Text translation key for header
  /// @param theDialogLines Text translation key for the content
  /// @param theDialogFooter Text translation key for footer
  /// @param theButtonMode Button creation flags
  /// @return The created dialog
  std::unique_ptr<Sexy::Dialog> NewDialog(int theDialogId,
                                          bool theIsModal,
                                          const std::string &theDialogHeader,
                                          const std::string &theDialogLines,
                                          const std::string &theDialogFooter,
                                          int theButtonMode) override;

  /// @brief Destroy the dialog
  /// @param theDialogId The ID of the dialog (determines the behavior on closing and opening)
  /// @return True if it was destroyed succesfully, false otherwise
  bool KillDialog(int theDialogId) override;

  /// @brief Handle the opening of a modal dialog
  void ModalOpen() override;

  /// @brief Handle the closing of a modal dialog
  void ModalClose() override;

  /// @brief Execute extra code before showing the window
  void PreDisplayHook() override;

  /// @brief Execute extra code before changing the working directory
  /// @return True if we abort the changing of the working directory, false otherwise
  bool ChangeDirHook(const char *theIntendedPath) override;

  /// @brief Do we need to register the game (Unimplemented)
  /// @return True if the game needs to be registered, false otherwise
  virtual bool NeedRegister();

  /// @brief Update the registering info (Unimplemented)
  virtual void UpdateRegisterInfo();

  /// @brief Handle the pressing of a button
  /// @param theId The id of the button
  void ButtonPress(int theId) override;

  /// @brief Handle the depressing of a button
  /// @param theId The id of the button
  void ButtonDepress(int theId) override;

  /// @brief Run an application update
  bool UpdateApp() override;

  /// @brief Get what is special about the level, be it because of the game mode or because of the adventure level
  /// @return The definition of the game mode or of the adventure level
  const GameModeDefinition &GetLevelDefinition() const;

  /// @brief Does the level have a special rule
  /// @param theTraits The rule, or several
  /// @return True if the level has any of the rules
  bool HasTrait(GameModeTraits theTraits) const;

  /// @brief Are we playing Adventure Mode
  /// @return True if the GameMode is Adventure, false otherwise
  bool IsAdventureMode() const;

  /// @brief Are we playing a Survival Mode
  /// @return True if the GameMode is a Survival Mode, false otherwise
  bool IsSurvivalMode() const;

  /// @brief Are we playing a Art Challenge
  /// @return True if the GameMode is a Art Challenge, false otherwise
  bool IsArtChallenge() const;

  /// @brief Do we need to pause the game
  /// @return True if we need to pause the game, false otherwise
  bool NeedPauseGame();

  /// @brief Toggle the debug slow-motion mode
  static void ToggleSlowMo();

  /// @brief Toggle the debug fast-motion mode
  static void ToggleFastMo();

  /// @brief Play a foley sound
  /// @param theFoleyType The foley type to play
  void PlayFoley(FoleyType theFoleyType) const;

  /// @brief Play a foley sound
  /// @param theFoleyType The foley type to play
  /// @param thePitch The pitch of the foley
  void PlayFoleyPitch(FoleyType theFoleyType, float thePitch) const;

  /// @brief Play a sound sample
  /// @param theSoundNum The sound sample id
  void PlaySample(int theSoundNum) override;

  /// @brief Quickly load a GameMode
  /// @param theGameMode The GameMode to load
  void FastLoad(GameMode theGameMode);

  /// @brief Turn a level id to a String
  /// @param theLevel The level number to stringify
  /// @return String version of the level (x-y)
  static std::string GetStageString(int theLevel);

  /// @brief Destroy the Challege Screen
  void KillChallengeScreen();

  /// @brief Open the Challege Screen at a certain page
  /// @param thePage The page to open
  void ShowChallengeScreen(ChallengePage thePage);

  /// @brief Get the definition of the current Challenge
  /// @return The current ChallengeDefinition
  ChallengeDefinition &GetCurrentChallengeDef() const;

  /// @brief Handle the end of a level
  void CheckForGameEnd();

  /// @brief Handle an async close request
  void CloseRequestAsync() override;

  /// @brief Open the Almanac on a certain entry
  /// @param theSeedType [OPTIONAL - SeedType()] The SeedType to open the page
  /// @param theZombieType [OPTIONAL - ZombieType()] The ZombieType to open the page on
  AlmanacDialog *DoAlmanacDialog(SeedType theSeedType = SeedType(), ZombieType theZombieType = ZombieType());

  /// @brief Close the Almanac
  bool KillAlmanacDialog();

  /// @brief Get the amount of Seeds available
  /// @return The number of seeds

  /// @brief Add a new Reanimation to the EffectSystem
  /// @param theX The X coordinate of the reanimation
  /// @param theY The Y coordinate of the reanimation
  /// @param theRenderOrder The render order of the Reanimation
  /// @param theReanimationType The Reanimation to create (see ReanimationType enum)
  /// @return The created Reanimation
  Reanimation *AddReanimation(float theX, float theY, int theRenderOrder, ReanimationType theReanimationType) const;

  /// @brief Add a new ParticleSystem to the EffectSystem
  /// @param theX The X coordinate of the ParticleSystem
  /// @param theY The Y coordinate of the ParticleSystem
  /// @param theRenderOrder The render order of the ParticleSystem
  /// @param theEffect The ParticleSystem to create (see ParticleEffect enum)
  /// @return The created ParticleSystem
  TodParticleSystem *AddTodParticle(float theX, float theY, int theRenderOrder, ParticleEffect theEffect) const;

  /// @brief Get the id of a ParticleSystem from the EffectSystem
  /// @param theParticle The ParticleSystem instance
  /// @return The ParticleSystem id
  ParticleSystemID ParticleGetID(TodParticleSystem *theParticle) const;

  /// @brief Get the a ParticleSystem instance from an id
  /// @param theParticleID The ParticleSystem id
  /// @return The ParticleSystem instance
  TodParticleSystem *ParticleGet(ParticleSystemID theParticleID) const;

  /// @brief Try to get the a ParticleSystem instance from an id
  /// @param theParticleID The ParticleSystem id
  /// @return The ParticleSystem instance or nullptr if it doesn't exist
  TodParticleSystem *ParticleTryToGet(ParticleSystemID theParticleID) const;

  /// @brief Get the id of a Reanimation from the EffectSystem
  /// @param theReanimation The Reanimation instance
  /// @return The Reanimation id
  ReanimationID ReanimationGetID(Reanimation *theReanimation) const;

  /// @brief Get the a Reanimation instance from an id
  /// @param theReanimationID The Reanimation id
  /// @return The Reanimation instance
  Reanimation *ReanimationGet(ReanimationID theReanimationID) const;

  /// @brief Try to get the a Reanimation instance from an id
  /// @param theReanimationID The Reanimation id
  /// @return The Reanimation instance or nullptr if it doesn't exist
  Reanimation *ReanimationTryToGet(ReanimationID theReanimationID) const;

  /// @brief Remove a Reanimation from the EffectSystem
  /// @param theReanimationID The Reanimation id
  void RemoveReanimation(ReanimationID theReanimationID) const;

  /// @brief Remove a ParticleSystem from the EffectSystem
  /// @param theParticleID The ParticleSystem id
  void RemoveParticle(ParticleSystemID theParticleID) const;

  /// @brief Open the StoreScreen
  /// @return Created StoreScreen
  StoreScreen *ShowStoreScreen();

  /// @brief Close the StoreScreen
  void KillStoreScreen();

  /// @return How many of the seeds, in their order, the player has got
  int GetSeedsAvailable() const;

  /// @brief Check if we have a SeedType
  /// @param theSeedType The SeedType to check
  /// @return True if we have the SeedType, false otherwise
  bool HasSeedType(SeedType theSeedType) const;

  /// @brief Check if we have a SeedType
  /// @param theSeedType The SeedType to check
  /// @return True if we have the SeedType, false otherwise
  bool SeedTypeAvailable(SeedType theSeedType) const;

  /// @brief End the Level
  void EndLevel();

  /// @brief Are we playing an Ice Demo
  /// @return True if the game is an Ice Demo, false otherwise
  static bool IsIceDemo() {
    return false;
  }

  /// @brief Is the current level CanYouDigIt
  /// @return True if the GameMode is CanYouDigIt, false otherwise
  bool IsShovelLevel() const;

  /// @brief Is the current level a WallnutBowling
  /// @return True if the GameMode is a WallnutBowling, false otherwise
  bool IsWallnutBowlingLevel() const;

  /// @brief Is the current level a x-10
  /// @return True if the GameMode is a x-10, false otherwise
  bool IsMiniBossLevel() const;

  /// @brief Is the current level a SlotMachine level
  /// @return True if the GameMode is a SlotMachine level, false otherwise
  bool IsSlotMachineLevel() const;

  /// @brief Is the current level a LittleTrouble level
  /// @return True if the GameMode is a LittleTrouble level, false otherwise
  bool IsLittleTroubleLevel() const;

  /// @brief Is the current level a StormyNight level
  /// @return True if the GameMode is a StormyNight level, false otherwise
  bool IsStormyNightLevel() const;

  /// @brief Is the current level a FinalBoss level
  /// @return True if the GameMode is a FinalBoss level, false otherwise
  bool IsFinalBossLevel() const;

  /// @brief Is the current level a BungeeBlitz level
  /// @return True if the GameMode is a BungeeBlitz level, false otherwise
  bool IsBungeeBlitzLevel() const;

  /// @brief Get Crazy Dave's text from a specific index
  /// @param theMessageIndex The message's index
  /// @return String containing Crazy Dave's text
  std::string GetCrazyDaveText(int theMessageIndex) const;

  /// @brief Can we show the Almanac
  /// @return True if we have the Almanac, false otherwise
  bool CanShowAlmanac() const;

  /// @brief Is the savefile's level a light level
  /// @return True if we are on a night level, false otherwise
  bool IsNight() const;

  /// @brief Can we show the Store
  /// @return True if we have the Store, false otherwise
  bool CanShowStore() const;

  /// @brief Did we beat the Challenge
  /// @param theGameMode The GameMode to check
  /// @return True if we have beaten the Challenge, false otherwise
  bool HasBeatenChallenge(GameMode theGameMode) const;

  /// @brief Get a PottedPlant in the ZenGarden from a specific index
  /// @param thePottedPlantIndex The index of the PottedPlant in the Zen Garden
  /// @return PottedPlant at the index
  PottedPlant *GetPottedPlantByIndex(int thePottedPlantIndex) const;

  /// @brief Is the GameMode a Survival Normal
  /// @param theGameMode The GameMode to check
  /// @return True if the GameMode is a Survival Normal, false otherwise
  static bool IsSurvivalNormal(GameMode theGameMode);

  /// @brief Is the GameMode a Survival Hard
  /// @param theGameMode The GameMode to check
  /// @return True if the GameMode is a Survival Hard, false otherwise
  static bool IsSurvivalHard(GameMode theGameMode);

  /// @brief Is the GameMode a Survival Endless
  /// @param theGameMode The GameMode to check
  /// @return True if the GameMode is a Survival Endless, false otherwise
  static bool IsSurvivalEndless(GameMode theGameMode);

  /// @brief Have we finished Adventure Mode
  /// @return True if we finished Adventure atleast once, false otherwise
  bool HasFinishedAdventure() const;

  /// @brief Is the first time we play Adventure Mode
  /// @return True if this is our first playthrough of Adventure Mode, false otherwise
  bool IsFirstTimeAdventureMode() const;

  /// @brief Can we spawn the YetiZombie
  /// @return True if we meet the spawning conditions, false otherwise
  bool CanSpawnYetis() const;

  /// @brief Make Crazy Dave enter from the left
  void CrazyDaveEnter();

  /// @brief Update Crazy Dave
  void UpdateCrazyDave();

  /// @brief Make Crazy Dave speak a message from an index
  /// @param theMessageIndex The index of the message for him to speak
  void CrazyDaveTalkIndex(int theMessageIndex);

  /// @brief Make Crazy Dave speak a message
  /// @param theMessage The message for him to speak
  void CrazyDaveTalkMessage(const std::string &theMessage);

  /// @brief Make Crazy Dave leave to the left
  void CrazyDaveLeave();

  /// @brief Draw Crazy Dave
  /// @param g Graphics object
  void DrawCrazyDave(Sexy::Graphics *g);

  /// @brief Remove Crazy Dave's object
  void CrazyDaveDie();

  /// @brief Make Crazy Dave stop talking
  void CrazyDaveStopTalking();

  /// @brief Preloads assets for the current profile
  void PreloadForUser();

  /// @brief
  /// @return
  int GetNumPreloadingTasks() const;

  int LawnMessageBox(int theDialogId,
                     const std::string &theHeaderName,
                     const std::string &theLinesName,
                     const std::string &theButton1Name,
                     const std::string &theButton2Name,
                     int theButtonMode);

  /// @brief Open Credits screen
  void ShowCreditScreen();

  /// @brief Destroy the Credits screen
  void KillCreditScreen();

  /// @brief Open the Zombatar TOS dialog
  void ShowZombatarTOS();

  /// @brief Choose a string based on the count
  /// @param theCount A value that if > 1 it chooses the plural string
  /// @param theSingular The singular version of the String
  /// @param thePlural The plural version of the String
  /// @return The String based on the count
  static std::string Pluralize(int theCount, const std::string &theSingular, const std::string &thePlural);

  /// @brief Get the amount of Trophies we unlocked on a page
  /// @param thePage The page to check
  /// @return The amount of Trophies
  int GetNumTrophies(ChallengePage thePage) const;

  /// @brief Have we earned the Gold Sunflower Trophy
  /// @return True if we met the requirements to earn it, false otherwise
  bool EarnedGoldTrophy() const;

  /// @brief Is the game registered
  /// @return True if it was registered (always false)
  static bool IsRegistered() {
    return false;
  }

  /// @brief Has the free-trial expired
  /// @return True if it has expired (always false)
  static bool IsExpired() {
    return false;
  }

  /// @brief Is the DRM System Connected
  /// @return True if it is connected (always false)
  static bool IsDRMConnected() {
    return false;
  }

  /// @brief Is the current level a Vasebreaker
  /// @return True if we are playing a Vasebreaker level, false otherwise
  bool IsScaryPotterLevel() const;

  /// @brief Is the GameMode an Endless IZombie
  /// @param theGameMode The GameMode to check
  /// @return True if the GameMode is an Endless IZombie, false otherwise
  static bool IsEndlessIZombie(GameMode theGameMode);

  /// @brief Is the GameMode an Endless Vasebreaker
  /// @param theGameMode The GameMode to check
  /// @return True if the GameMode is an Endless Vasebreaker, false otherwise
  static bool IsEndlessScaryPotter(GameMode theGameMode);

  /// @brief Is the current level a Squirrel Level
  /// @return True if we are playing the Squirrel Level, false otherwise
  bool IsSquirrelLevel() const;

  /// @brief Is the current level an IZombie
  /// @return True if we are playing an IZombie level, false otherwise
  bool IsIZombieLevel() const;

  /// @brief Is the current level a WhackAZombie
  /// @return True if we are playing a WhackAZombie level, false otherwise
  bool IsWhackAZombieLevel() const;

  /// @brief Is the current level a Puzzle
  /// @return True if we are playing a Puzzle Level, false otherwise
  bool IsPuzzleMode() const;

  /// @brief Is the current level a Challenge
  /// @return True if we are playing a Challenge Level, false otherwise
  bool IsChallengeMode() const;

  /// @brief Can we show the Zen Garden
  /// @return True if we have the Zen Garden unlocked, false otherwise
  bool CanShowZenGarden() const;

  /// @brief Get the String version of some Money
  /// @return Stringified version of the money
  static std::string GetMoneyString(int theAmount);

  /// @brief Advance to Crazy Dave's next message
  /// @return True if Crazy Dave's text continued, false otherwise
  bool AdvanceCrazyDaveText();

  /// @brief End Crazy Dave's handing animation
  void CrazyDaveDoneHanding() const;

  /// @brief Submit beta-testing review (Unimplemented)
  /// @param theAskForComments Ask the user for additional comments
  void BetaSubmit(bool theAskForComments);

  /// @brief Record the level stats of the player for beta-testing (Unimplemented)
  void BetaRecordLevelStats();

  /// @brief Update the PlayTime counters
  void UpdatePlayTimeStats();

  /// @brief Can we Pause the game
  /// @return True if we can Pause, false otherwise
  bool CanPauseNow();

  /// @brief Get the trophy count needed to unlock the Gold Sunflower Trophy
  /// @return The number of trophies
  int TrophiesNeedForGoldSunflower() const;

  /// @brief Get the index of the current Challenge (used in savefiles)
  /// @return The index
  int GetCurrentChallengeIndex() const;

  /// @brief Load a resource group
  /// @param theGroupName The group to load
  /// @param theGroupAveMsToLoad The average time to load it (used for task count calculations)
  void LoadGroup(const char *theGroupName, int theGroupAveMsToLoad);

  /// @brief Trace and Load a resource group (Unimplemented)
  /// @param theGroupName The group to load
  /// @param theGroupTime The time to load it (used for task count calculations)
  /// @param theTotalGroupWeigth The expected time of the group
  /// @param theTaskWeight The expected time of one resource
  static void TraceLoadGroup(const char *theGroupName, int theGroupTime, int theTotalGroupWeigth, int theTaskWeight);

  /// @brief Stop Crazy Dave's current sounds
  void CrazyDaveStopSound() const;

  /// @brief Is the current game TrailStage locked
  /// @return True if we are TrialLocked, false otherwise
  bool IsTrialStageLocked() const;

  /// @brief End the Zen Garden tutorial
  void FinishZenGardenToturial();

  /// @brief Update the player's Profile after the end of the level
  bool UpdatePlayerProfileForFinishingLevel() const;

  /// @brief Does a SaveFile exists for adventure
  /// @return True if we have one, false otherwise
  bool SaveFileExists();

  /// @brief Get a description of the current level or screen for logs
  std::string GetCurrentLevelName() const;
  /// @brief Can we use PinataMode
  /// @return True if we met the requirements, false otherwise
  bool CanDoPinataMode() const;

  /// @brief Can we use DanceMode
  /// @return True if we met the requirements, false otherwise
  bool CanDoDanceMode() const;

  /// @brief Can we use DaisyMode
  /// @return True if we met the requirements, false otherwise
  bool CanDoDaisyMode() const;

  /// @brief Change screen settings
  /// @param wantWindowed Should the window be windowed
  /// @param is3d Should we use High Quality/Former 3D Acceleration
  /// @param force Force these changes
  void SwitchScreenMode(bool theWantWindowed, bool theForce) override;

  /// @brief Center a dialog on screen
  /// @param theDialog The dialog to center
  /// @param theWidth The width to center it in
  /// @param theHeight The height to center it in
  static void CenterDialog(Sexy::Dialog *theDialog, int theWidth, int theHeight);

protected:
  void UpdateFrames() override;

private:
  std::optional<uint64_t> mLastPlayTimeTick;

  static void CheckForNewVersion();
  void LoadProfiles();
  void ShowTitleScreen();
  void CreateSystems();
  void CreateTypingChecks();
  void LoadFirstDefinitions() const;

  void FinishAdventureLevel();
  void FinishSurvivalStage(bool theUnlockedNewChallenge);
  void ShowAchievementsOrChallengeScreen(ChallengePage thePage);

  void DialogAccepted(int theDialogId);
  void DialogDeclined(int theDialogId);

  void CrazyDaveSpeak(Reanimation &theCrazyDaveReanim, const std::string &theMessage, bool theDoSound);
  void CrazyDavePlayTalk(Reanimation &theCrazyDaveReanim, const char *theAnimName, FoleyType theFoleyType, bool theDoSound);
  void CrazyDaveShowItem(Reanimation &theCrazyDaveReanim, const CrazyDaveItem &theItem, bool theDoSound);
};

/// @brief Get the current level name, used for logging
/// @return Level name
std::string LawnGetCurrentLevelName();

/// @brief Did the game request to shutdown
/// @return True if we have requested a shutdown, false otherwise
bool LawnGetCloseRequest();

/// @brief Did we use Cheat Keys
/// @return True if we used any Cheat Keys, false otherwise
bool LawnHasUsedCheatKeys();

/// @brief External function that calls the BetaSubmit
void BetaSubmitFunc();

extern bool (*gAppCloseRequest)();
extern bool (*gAppHasUsedCheatKeys)();
extern std::string (*gGetCurrentLevelName)();

extern bool gIsPartnerBuild;
extern bool gFastMo;
extern bool gSlowMo;
extern LawnApp *gLawnApp;
extern int gSlowMoCounter;
