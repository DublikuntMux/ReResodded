#pragma once

#include <array>
#include <cstddef>
#include <memory>

#include "Common/ConstEnums.hpp"
#include "SexyAppFramework/ButtonListenerWidget.hpp"
#include "SexyAppFramework/Color.hpp"
#include "SexyAppFramework/Common.hpp"
#include "SexyAppFramework/Dialog.hpp"
#include "SexyAppFramework/Graphics.hpp"
#include "SexyAppFramework/KeyCodes.hpp"
#include "SexyAppFramework/Point.hpp"
#include "SexyAppFramework/SexyAppBase.hpp"
#include "SexyAppFramework/Widget.hpp"

inline constexpr int NUM_CHALLENGE_MODES = static_cast<int>(GameMode::NUM_GAME_MODES) - 1;

class LawnApp;
class LawnScrollbar;
class ToolTipWidget;
class NewLawnButton;
class ChallengeScreen : public Sexy::ButtonListenerWidget {
private:
  static constexpr int CHALLENGE_SCREEN_BACK = 100;
  static constexpr int CHALLENGE_SCREEN_MODE = 200;
  static constexpr int CHALLENGE_SCREEN_PAGE = 300;

public:
  std::unique_ptr<NewLawnButton> mBackButton;
  std::unique_ptr<LawnScrollbar> mScrollbar;
  std::array<std::unique_ptr<Sexy::ButtonWidget>, static_cast<std::size_t>(ChallengePage::MAX_CHALLANGE_PAGES)> mPageButton;
  std::array<std::unique_ptr<Sexy::ButtonWidget>, NUM_CHALLENGE_MODES> mChallengeButtons;
  LawnApp *mApp;
  std::unique_ptr<ToolTipWidget> mToolTip;
  ChallengePage mPageIndex;
  int mLastScrollY = 0;
  bool mCheatEnableChallenges = false;
  UnlockingState mUnlockState = UnlockingState::UNLOCK_OFF;
  int mUnlockStateCounter = 0;
  int mUnlockChallengeIndex = -1;
  float mLockShakeX = 0;
  float mLockShakeY = 0;

  ChallengeScreen(LawnApp *theApp, ChallengePage thePage);
  ~ChallengeScreen() override;
  void SetUnlockChallengeIndex(ChallengePage thePage, bool theIsIZombie = false);
  int MoreTrophiesNeeded(int theChallengeIndex);
  bool ShowPageButtons() const;
  void UpdateButtons();
  void RefreshFromProfile();
  int AccomplishmentsNeeded(int theChallengeIndex);
  void DrawButton(Sexy::Graphics *g, int theChallengeIndex);
  void Draw(Sexy::Graphics *g) override;
  void Update() override;
  void AddedToManager(Sexy::WidgetManager *theWidgetManager) override;
  void RemovedFromManager(Sexy::WidgetManager *theWidgetManager) override;
  void ButtonPress(int theId) override;
  void ButtonDepress(int theId) override;
  void MouseWheel(int theDelta) override;
  void KeyDown(Sexy::KeyCode theKey) override;
  void UpdateToolTip();
  void KeyChar(SexyChar /*theChar*/) override {
    ;
  }

  static bool IsScaryPotterLevel(GameMode theGameMode);
  static bool IsIZombieLevel(GameMode theGameMode);

private:
  bool IsScrollablePage() const;
  int GetScrollY() const;
  int GetContentHeight() const;
  Sexy::Point GetButtonPos(int theChallengeIndex) const;
  void UpdateScrollbarRange();
  void UpdateButtonPositions();
  void ScrollToChallenge(int theChallengeIndex);
  void DrawThumbnail(Sexy::Graphics *g, int theChallengeIndex, int theX, int theY);
  void DrawName(Sexy::Graphics *g, int theChallengeIndex, int theX, int theY, const Sexy::Color &theColor);
  void DrawStatus(Sexy::Graphics *g, int theChallengeIndex, int theX, int theY);
  void DrawUnlockingLock(Sexy::Graphics *g, int theX, int theY) const;
  void DrawRecord(Sexy::Graphics *g, GameMode theGameMode, int theRecord, int theX, int theY) const;

  int PuzzleTrophiesNeeded(GameMode theMode, GameMode theFirstMode, GameMode theFourthMode, bool (*theIsPuzzle)(GameMode)) const;
};

class ChallengeDefinition {
public:
  GameMode mChallengeMode;
  int mChallengeIconIndex;
  ChallengePage mPage;
  int mRow;
  int mCol;
  const SexyCharByte *mChallengeName;
};
extern std::array<ChallengeDefinition, NUM_CHALLENGE_MODES> gChallengeDefs;

ChallengeDefinition &GetChallengeDefinition(int theChallengeMode);
