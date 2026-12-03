#pragma once

#include <array>
#include <memory>

#include "Common/ConstEnums.hpp"
#include "SexyAppFramework/ButtonListenerWidget.hpp"
#include "SexyAppFramework/Common.hpp"
#include "SexyAppFramework/Graphics.hpp"
#include "SexyAppFramework/Image.hpp"
#include "SexyAppFramework/KeyCodes.hpp"
#include "SexyAppFramework/Rect.hpp"
#include "SexyAppFramework/SexyVector.hpp"
#include "SexyAppFramework/Widget.hpp"
#include "Widget/GameButton.hpp"

class LawnApp;
class AchievementsWidget;
class StatsHouseWidget;
class ZombatarWidget;
class ToolTipWidget;
class Reanimation;
namespace Sexy {
class DialogButton;
}

enum class SelectorAnimState : int {
  SELECTOR_OPEN,
  SELECTOR_NEW_USER,
  SELECTOR_SHOW_SIGN,
  SELECTOR_IDLE,
};

class GameSelector : public Sexy::ButtonListenerWidget {
private:
  static constexpr int GAME_SELECTOR_ADVENTURE = 100;
  static constexpr int GAME_SELECTOR_MINIGAME = 101;
  static constexpr int GAME_SELECTOR_PUZZLE = 102;
  static constexpr int GAME_SELECTOR_OPTIONS = 103;
  static constexpr int GAME_SELECTOR_HELP = 104;
  static constexpr int GAME_SELECTOR_QUIT = 105;
  static constexpr int GAME_SELECTOR_CHANGE_USER = 106;
  static constexpr int GAME_SELECTOR_STORE = 107;
  static constexpr int GAME_SELECTOR_ALMANAC = 108;
  static constexpr int GAME_SELECTOR_ZEN_GARDEN = 109;
  static constexpr int GAME_SELECTOR_SURVIVAL = 110;
  static constexpr int GAME_SELECTOR_ACHIEVEMENTS = 111;
  static constexpr int GAME_SELECTOR_ZOMBATAR = 112;
  static constexpr int GAME_SELECTOR_STATS_HOUSE = 113;

public:
  LawnApp *mApp;
  std::unique_ptr<NewLawnButton> mAdventureButton;
  std::unique_ptr<NewLawnButton> mMinigameButton;
  std::unique_ptr<NewLawnButton> mPuzzleButton;
  std::unique_ptr<NewLawnButton> mOptionsButton;
  std::unique_ptr<NewLawnButton> mQuitButton;
  std::unique_ptr<NewLawnButton> mHelpButton;
  std::unique_ptr<NewLawnButton> mStoreButton;
  std::unique_ptr<NewLawnButton> mAlmanacButton;
  std::unique_ptr<NewLawnButton> mZenGardenButton;
  std::unique_ptr<NewLawnButton> mMailboxButton;
  std::unique_ptr<NewLawnButton> mSurvivalButton;
  std::unique_ptr<NewLawnButton> mChangeUserButton;
  std::unique_ptr<NewLawnButton> mAchievementsButton;
  std::unique_ptr<NewLawnButton> mZombatarButton;
  std::unique_ptr<Sexy::Widget> mOverlayWidget;
  bool mStartingGame = false;
  int mStartingGameCounter = 0;
  bool mMinigamesLocked = false;
  bool mPuzzleLocked = false;
  bool mSurvivalLocked = false;
  bool mShowStartButton = false;
  ParticleSystemID mTrophyParticleID = ParticleSystemID::PARTICLESYSTEMID_NULL;
  ReanimationID mSelectorReanimID = ReanimationID::REANIMATIONID_NULL;
  std::array<ReanimationID, 6> mCloudReanimID{};
  std::array<int, 6> mCloudCounter{};
  std::array<ReanimationID, 3> mFlowerReanimID{};
  ReanimationID mLeafReanimID = ReanimationID::REANIMATIONID_NULL;
  ReanimationID mHandReanimID{};
  int mLeafCounter = 50;
  SelectorAnimState mSelectorState = SelectorAnimState::SELECTOR_OPEN;
  int mLevel = 1;
  bool mLoading = false;
  std::unique_ptr<ToolTipWidget> mToolTip;
  bool mHasTrophy = false;
  bool mUnlockSelectorCheat = false;
  int mSlideCounter = 0;
  int mStartX = 0;
  int mStartY = 0;
  int mDestX = 0;
  int mDestY = 0;
  std::unique_ptr<AchievementsWidget> mAchievementsWidget;
  std::unique_ptr<ZombatarWidget> mZombatarWidget;
  std::unique_ptr<StatsHouseWidget> mStatsHouseWidget;

  explicit GameSelector(LawnApp *theApp);
  ~GameSelector() override;

  void SyncProfile(bool theShowLoading);
  void Draw(Sexy::Graphics *g) override;
  void DrawOverlay(Sexy::Graphics *g) override;
  void Update() override;
  void AddedToManager(Sexy::WidgetManager *theWidgetManager) override;
  void RemovedFromManager(Sexy::WidgetManager *theWidgetManager) override;
  void OrderInManagerChanged() override;
  void ButtonMouseEnter(int theId) override;
  void ButtonPress(int theId, int theClickCount) override;
  void ButtonDepress(int theId) override;
  void KeyDown(Sexy::KeyCode theKey) override;
  void KeyChar(SexyChar theChar) override;
  void MouseDown(int x, int y, int theClickCount) override;
  void TrackButton(Sexy::DialogButton *theButton, const char *theTrackName, float theOffsetX, float theOffsetY) const;
  void SyncButtons() const;
  void AddTrophySparkle();
  void ClickedAdventure();
  void UpdateTooltip() const;
  bool ShouldDoZenTuturialBeforeAdventure() const;
  void AddPreviewProfiles() const;
  void ShowZombatar();
  void ShowStatsHouse();
  void SlideTo(int theX, int theY);

private:
  std::unique_ptr<NewLawnButton> MakeMenuButton(int theId, Sexy::Image *theImage, Sexy::Image *theOverImage, const Sexy::Rect &theRect);
  std::unique_ptr<NewLawnButton> MakeTombstoneButton(int theId,
                                                     Sexy::Image *theImage,
                                                     Sexy::Image *theHighlightImage,
                                                     const std::array<Sexy::SexyVector2, 4> &theShape,
                                                     int theHeight);
  void CreateModeButtons();
  void CreateOptionButtons();
  void CreateShopButtons();
  Reanimation *CreateSelectorReanim();
  void CreateCloudReanims();
  void CreateFlowerReanims(Reanimation *theSelectorReanim);
  void CreateLeafReanim();
  void ShowUpdateNotice() const;

  void DrawLevelNumber(Sexy::Graphics *g) const;
  void DrawGardenNeeds(Sexy::Graphics *g) const;
  void DrawZenGardenButton(Sexy::Graphics *g) const;
  void DrawMailbox(Sexy::Graphics *g) const;
  void DrawPlantsAndHand(Sexy::Graphics *g);
  static void DrawPreviewNotice(Sexy::Graphics *g);
  void DrawTrophy(Sexy::Graphics *g) const;

  void UpdateSlide();
  bool UpdateStartingGame();
  void StartAdventure() const;
  void UpdateSelectorState(Reanimation &theSelectorReanim);
  void FinishOpening(Reanimation &theSelectorReanim);
  void UpdateClouds();
  void UpdateLeaf(Reanimation &theSelectorReanim);
  void TrackButtons(Reanimation &theSelectorReanim) const;
  bool IsAnyButtonHovered() const;
};

class GameSelectorOverlay : public Sexy::Widget {
public:
  GameSelector *mParent;

  explicit GameSelectorOverlay(GameSelector *theGameSelector);

  void Draw(Sexy::Graphics *g) override;
};
