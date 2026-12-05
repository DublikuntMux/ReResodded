#include "Widget/AchievementsWidget.hpp"

#include <algorithm>
#include <memory>
#include <string>

#include "Common/ConstEnums.hpp"
#include "Common/GameConstants.hpp"
#include "Common/Resources.hpp"
#include "Graphics/AchievementScenery.hpp"
#include "LawnApp.hpp"
#include "Save/PlayerInfo.hpp"
#include "SexyAppFramework/Color.hpp"
#include "SexyAppFramework/KeyCodes.hpp"
#include "SexyAppFramework/Rect.hpp"
#include "SexyAppFramework/SexyAppBase.hpp"
#include "SexyAppFramework/WidgetManager.hpp"
#include "System/Achievements.hpp"
#include "TodLib/TodStringFile.hpp"
#include "Widget/GameButton.hpp"
#include "Widget/GameSelector.hpp"

using namespace Sexy;

namespace {
constexpr int LIST_TOP = 174;
constexpr int LIST_BOTTOM_MARGIN = 60;
constexpr int MIN_CELL_WIDTH = 280;
constexpr int ICON_SIZE = 52;
constexpr int TEXT_X = 66;
constexpr int TITLE_BASELINE = 16;
constexpr int DESCRIPTION_Y = 19;
constexpr int DESCRIPTION_LINE_SPACING = 12;
constexpr int CELL_SPACING = 8;
constexpr int ROW_SPACING = 2;

constexpr int MORE_BUTTON_Y = 450;
} // namespace

constexpr int DEFAULT_SCROLL_VALUE = 30;

AchievementsWidget::AchievementsWidget(LawnApp *theApp) : mApp(theApp) {
  mWidth = BOARD_WIDTH;
  LayOutAchievements();
  mHeight = IMAGE_ACHEESEMENTS_CHINA->mHeight + IMAGE_SELECTORSCREEN_ACHIEVEMENTS_BG->mHeight + 15700 + mListOverflow;

  mBackButton =
      MakeNewButton(AchievementsWidget::ACHIEVEMENTS_BACK, this, "", nullptr, Sexy::IMAGE_BLANK,
                    Sexy::IMAGE_ACHEESEMENTS_BACK_HIGHLIGHT, Sexy::IMAGE_ACHEESEMENTS_BACK_HIGHLIGHT);
  mBackButton->Resize(128, 55, Sexy::IMAGE_ACHEESEMENTS_MORE_ROCK->mWidth, Sexy::IMAGE_ACHEESEMENTS_MORE_ROCK->mHeight);
  mBackButton->mClip = false;

  mMoreButton =
      MakeNewButton(AchievementsWidget::ACHIEVEMENTS_MORE, this, "", nullptr, Sexy::IMAGE_ACHEESEMENTS_MORE_BUTTON,
                    Sexy::IMAGE_ACHEESEMENTS_MORE_BUTTON_HIGHLIGHT, Sexy::IMAGE_ACHEESEMENTS_MORE_BUTTON_HIGHLIGHT);
  mMoreButton->Resize(700 + mApp->mSideWidth, MORE_BUTTON_Y, Sexy::IMAGE_ACHEESEMENTS_MORE_BUTTON->mWidth - 25, Sexy::IMAGE_ACHEESEMENTS_MORE_BUTTON->mHeight - 50);
  mMoreButton->mClip = false;
}

AchievementsWidget::~AchievementsWidget() = default;

void AchievementsWidget::AddedToManager(WidgetManager *theWidgetManager) {
  Widget::AddedToManager(theWidgetManager);

  theWidgetManager->AddWidget(mBackButton.get());
  theWidgetManager->AddWidget(mMoreButton.get());
}

void AchievementsWidget::RemovedFromManager(WidgetManager *theWidgetManager) {
  Widget::RemovedFromManager(theWidgetManager);

  theWidgetManager->RemoveWidget(mBackButton.get());
  theWidgetManager->RemoveWidget(mMoreButton.get());
}

void AchievementsWidget::KeyDown(KeyCode theKey) {
  if (theKey == KeyCode::KEYCODE_UP) {
    mScrollValue = DEFAULT_SCROLL_VALUE;
    mScrollDirection = 1;
  } else if (theKey == KeyCode::KEYCODE_DOWN) {
    mScrollValue = DEFAULT_SCROLL_VALUE;
    mScrollDirection = -1;
  }
}

// Puts the achievements into as many columns as fit between the walls of the hole. The rows are as high as they need to be.
void AchievementsWidget::LayOutAchievements() {
  const int aLeft = -mApp->mSideWidth + AchievementScenery::WALL_LEFT;
  const int aWidth = mApp->GetScreenWidth() - AchievementScenery::WALL_LEFT - AchievementScenery::WALL_RIGHT;
  const int aColumnCount = std::max(1, aWidth / MIN_CELL_WIDTH);
  const int aCellWidth = aWidth / aColumnCount;
  const int aTextWidth = aCellWidth - TEXT_X - CELL_SPACING;
  const int anAchievementCount = static_cast<int>(AchievementID::NUM_ACHIEVEMENT_TYPES);

  Graphics g;
  g.SetFont(FONT_DWARVENTODCRAFT12);
  mCells.clear();
  int aRowY = LIST_TOP;
  for (int aRowStart = 0; aRowStart < anAchievementCount; aRowStart += aColumnCount) {
    int aRowHeight = ICON_SIZE;
    for (int i = aRowStart; i < std::min(aRowStart + aColumnCount, anAchievementCount); i++) {
      mCells.push_back({aLeft + aCellWidth * (i - aRowStart), aRowY, aTextWidth});
      const std::string aDescription = TodStringTranslate(Achievements::GetAchievementDefinition(static_cast<AchievementID>(i)).mDescription);
      aRowHeight = std::max(aRowHeight, DESCRIPTION_Y + g.GetWordWrappedHeight(aTextWidth, aDescription, DESCRIPTION_LINE_SPACING));
    }
    aRowY += aRowHeight + ROW_SPACING;
  }

  const int aTileHeight = AchievementScenery::GetTileHeight();
  const int anOverflow = std::max(0, aRowY + LIST_BOTTOM_MARGIN - AchievementScenery::FIRST_DECORATION_Y);
  mListOverflow = (anOverflow + aTileHeight - 1) / aTileHeight * aTileHeight;
}

void AchievementsWidget::DrawAchievement(Graphics *g, int theIndex) {
  const auto anAchievement = static_cast<AchievementID>(theIndex);
  const Cell &aCell = mCells[theIndex];
  const bool aHasAchievement = mApp->mPlayerInfo != nullptr && mApp->mPlayerInfo->mEarnedAchievements[theIndex];

  g->SetColor(aHasAchievement ? Color(255, 255, 255) : Color(255, 255, 255, 32));
  g->SetColorizeImages(true);
  g->DrawImage(IMAGE_ACHEESEMENTS_ICONS, Rect(aCell.mX, aCell.mY, ICON_SIZE, ICON_SIZE), Achievements::GetIconRect(anAchievement));
  g->SetColorizeImages(false);

  const AchievementDefinition aDefinition = Achievements::GetAchievementDefinition(anAchievement);
  const int aTextX = aCell.mX + TEXT_X;
  g->SetFont(FONT_DWARVENTODCRAFT15);
  g->SetColor(Color(21, 175, 0));
  g->DrawString(TodStringTranslate(aDefinition.mName), aTextX, aCell.mY + TITLE_BASELINE);

  g->SetFont(FONT_DWARVENTODCRAFT12);
  g->SetColor(Color(255, 255, 255));
  g->WriteWordWrapped(Rect(aTextX, aCell.mY + DESCRIPTION_Y, aCell.mTextWidth, BOARD_HEIGHT), TodStringTranslate(aDefinition.mDescription),
                      DESCRIPTION_LINE_SPACING);
}

void AchievementsWidget::Draw(Graphics *g) {
  if (mY >= mApp->mHeight) {
    return;
  }
  if (mScenery == nullptr) {
    mScenery = std::make_unique<AchievementScenery>(mApp);
  }

  Graphics aWideG(*g);
  aWideG.ClearClipRect();

  const int aVisTop = -mY;
  const int aVisBottom = aVisTop + BOARD_HEIGHT;
  mScenery->Draw(&aWideG, aVisTop, mHeight, mListOverflow);

  for (int i = 0; i < static_cast<int>(mCells.size()); i++) {
    if (mCells[i].mY < aVisBottom && mCells[i].mY + BOARD_HEIGHT > aVisTop) {
      DrawAchievement(&aWideG, i);
    }
  }

  aWideG.DrawImage(IMAGE_ACHEESEMENTS_MORE_ROCK, 700 + mApp->mSideWidth, MORE_BUTTON_Y);
}

void AchievementsWidget::Update() {
  mMoreButton->mY = mY + MORE_BUTTON_Y;
  mBackButton->mY = mY + 55;

  if (mY >= BOARD_HEIGHT && mScrollValue == 0 && !mHasFocus) {
    return;
  }

  MarkDirty();
  mMoreButton->MarkDirty(); // it doesn't overlap this widget

  if (mHasFocus) {
    if ((mMoreButton->mIsOver && !mMoreButton->mDisabled) || (mBackButton->mIsOver && !mBackButton->mDisabled)) {
      mApp->SetCursor(CURSOR_HAND);
    } else {
      mApp->SetCursor(CURSOR_POINTER);
    }
  }

  if (mScrollValue == 0) {
    return;
  }

  mScrollValue -= mScrollDecay;

  int aNewY = mY + mScrollValue * mScrollDirection;
  aNewY = std::min(aNewY, 0);

  int const aMaxScroll = mApp->mHeight - mHeight + 50;
  aNewY = std::max(aNewY, aMaxScroll);

  mY = aNewY;

  mScrollValue = std::max(mScrollValue, 0);
}

void AchievementsWidget::MouseWheel(int theDelta) {
  mScrollValue = DEFAULT_SCROLL_VALUE;
  mScrollDirection = theDelta < 0 ? -1 : 1;
}

void AchievementsWidget::ButtonPress(int /*theId*/, int /*theClickCount*/) {
  mApp->PlaySample(Sexy::SOUND_GRAVEBUTTON);
}

void AchievementsWidget::ButtonDepress(int theId) {
  switch (theId) {
  case AchievementsWidget::ACHIEVEMENTS_BACK:
    mApp->mGameSelector->SlideTo(0, 0);
    mWidgetManager->SetFocus(mApp->mGameSelector.get());
    break;
  case AchievementsWidget::ACHIEVEMENTS_MORE:
    mScrollValue = 22;
    mPressedMoreButton = !mPressedMoreButton;
    mScrollDirection = mPressedMoreButton ? -1 : 1;
    if (mPressedMoreButton) {
      mMoreButton->mButtonImage = Sexy::IMAGE_ACHEESEMENTS_TOP_BUTTON;
      mMoreButton->mOverImage = Sexy::IMAGE_ACHEESEMENTS_TOP_BUTTON_HIGHLIGHT;
      mMoreButton->mDownImage = Sexy::IMAGE_ACHEESEMENTS_TOP_BUTTON_HIGHLIGHT;
    } else {
      mMoreButton->mButtonImage = Sexy::IMAGE_ACHEESEMENTS_MORE_BUTTON;
      mMoreButton->mOverImage = Sexy::IMAGE_ACHEESEMENTS_MORE_BUTTON_HIGHLIGHT;
      mMoreButton->mDownImage = Sexy::IMAGE_ACHEESEMENTS_MORE_BUTTON_HIGHLIGHT;
    }
    break;
  default:
    break;
  }
}
