#pragma once

#include <memory>
#include <string>
#include <vector>

#include "Common/ConstEnums.hpp"
#include "Common/LawnCommon.hpp"
#include "SexyAppFramework/Common.hpp"
#include "SexyAppFramework/Graphics.hpp"
#include "SexyAppFramework/Widget.hpp"

class LawnApp;
class GameButton;

class AchievementScreenItem {
public:
  AchievementID mAchievement;
  int mStartAnimTime;
  int mEndAnimTime;
  int mDestY;
  int mStartY;
  int mY;
};

class AwardScreen : public Sexy::Widget {
private:
  static constexpr int AWARD_SCREEN_START = 100;
  static constexpr int AWARD_SCREEN_MENU = 101;

public:
  std::unique_ptr<GameButton> mStartButton;
  std::unique_ptr<GameButton> mMenuButton;
  LawnApp *mApp;
  int mFadeInCounter = 180;
  AwardType mAwardType;
  int mAchievementTime = 0;
  bool mHasAchievementsToShow;
  std::unique_ptr<GameButton> mAchievementButton;
  std::vector<AchievementScreenItem> mAchievementItems;
  std::unique_ptr<LawnScrollbar> mScrollBar;

  AwardScreen(LawnApp *theApp, AwardType theAwardType);
  ~AwardScreen() override;

  bool IsPaperNote() const;
  void Resize(int theX, int theY, int theWidth, int theHeight) override {
    Sexy::Widget::Resize(theX, theY, theWidth, theHeight);
  }
  void DrawBottom(Sexy::Graphics *g,
                  const std::string &theTitle,
                  const std::string &theAward,
                  const std::string &theMessage) const;
  void DrawAwardSeed(Sexy::Graphics *g) const;
  void Draw(Sexy::Graphics *g) override;
  void Update() override;
  void AddedToManager(Sexy::WidgetManager *theWidgetManager) override {
    Sexy::Widget::AddedToManager(theWidgetManager);
  }
  void RemovedFromManager(Sexy::WidgetManager *theWidgetManager) override {
    Sexy::Widget::RemovedFromManager(theWidgetManager);
  }
  void KeyChar(SexyChar theChar) override;
  void StartButtonPressed() const;
  void MouseDown(int x, int y, int theClickCount) override;
  void MouseUp(int x, int y, int theClickCount) override;
  void MouseWheel(int theDelta) override;

private:
  void CollectAchievements();
  void LayOutAchievements();
  void LoadNoteResources() const;
  void CreateButtons();
  void CreateMenuButton();
  void SetUpButtons();
  void SetUpStartButton();
  void SetUpRollCreditsButton();

  void DrawAchievements(Sexy::Graphics *g);
  void DrawAward(Sexy::Graphics *g);
  void DrawCreditsNote(Sexy::Graphics *g) const;
  static void DrawHelpNote(Sexy::Graphics *g);
  void DrawTrophy(Sexy::Graphics *g);
  void DrawAdventureAward(Sexy::Graphics *g) const;
  const char *GetTrophyMessage() const;
};
