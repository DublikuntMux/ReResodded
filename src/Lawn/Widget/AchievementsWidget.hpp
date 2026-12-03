#pragma once

#include <memory>
#include <vector>

#include "SexyAppFramework/ButtonListenerWidget.hpp"
#include "SexyAppFramework/Graphics.hpp"
#include "SexyAppFramework/KeyCodes.hpp"
#include "SexyAppFramework/Widget.hpp"
#include "Widget/GameButton.hpp"

class AchievementScenery;
class LawnApp;

class AchievementsWidget : public Sexy::ButtonListenerWidget {
  static constexpr int ACHIEVEMENTS_BACK = 200;
  static constexpr int ACHIEVEMENTS_MORE = 201;

public:
  LawnApp *mApp;
  int mScrollValue = 0;
  int mScrollDirection = -1;
  int mScrollDecay = 1;
  bool mPressedMoreButton = false;
  std::unique_ptr<NewLawnButton> mBackButton;
  std::unique_ptr<NewLawnButton> mMoreButton;

  explicit AchievementsWidget(LawnApp *theApp);
  ~AchievementsWidget() override;

  void Draw(Sexy::Graphics *g) override;
  void Update() override;
  void MouseWheel(int theDelta) override;
  void AddedToManager(Sexy::WidgetManager *theWidgetManager) override;
  void RemovedFromManager(Sexy::WidgetManager *theWidgetManager) override;
  void KeyDown(Sexy::KeyCode theKey) override;
  void ButtonPress(int theId, int theClickCount) override;
  void ButtonDepress(int theId) override;

private:
  // Where an achievement is, and how wide the text at the right of its icon may be.
  struct Cell {
    int mX;
    int mY;
    int mTextWidth;
  };

  std::vector<Cell> mCells;
  std::unique_ptr<AchievementScenery> mScenery; // made when it is to be seen
  // How much farther down everything below the achievements is because there are many of them
  int mListOverflow = 0;

  void LayOutAchievements();
  void DrawAchievement(Sexy::Graphics *g, int theIndex);
};
