#include "Widget/TrashStatsDialog.hpp"

#include <algorithm>
#include <array>
#include <cstddef>
#include <format>
#include <memory>
#include <string>

#include "Common/ConstEnums.hpp"
#include "Common/GameConstants.hpp"
#include "Common/LawnCommon.hpp"
#include "Common/Resources.hpp"
#include "Graphics/ReanimationLawn.hpp"
#include "LawnApp.hpp"
#include "Objects/Plant.hpp"
#include "Objects/PlantDefinition.hpp"
#include "Objects/PlantType.hpp"
#include "Objects/ZombieDefinition.hpp"
#include "Objects/ZombieType.hpp"
#include "Objects/Zombies/AllZombies.hpp"
#include "Save/PlayerInfo.hpp"
#include "SexyAppFramework/Color.hpp"
#include "SexyAppFramework/Dialog.hpp"
#include "SexyAppFramework/Font.hpp"
#include "SexyAppFramework/Graphics.hpp"
#include "SexyAppFramework/Image.hpp"
#include "SexyAppFramework/KeyCodes.hpp"
#include "SexyAppFramework/Rect.hpp"
#include "SexyAppFramework/SexyAppBase.hpp"
#include "SexyAppFramework/WidgetManager.hpp"
#include "TodLib/TodCommon.hpp"
#include "TodLib/TodStringFile.hpp"
#include "Widget/GameSelector.hpp"
#include "Widget/LawnDialog.hpp"
#include "Widget/StatsHouseWidget.hpp"

using namespace Sexy;

namespace {
constexpr int DIALOG_MID_COLS = 3;
constexpr int DIALOG_MID_ROWS = 5;
constexpr int CONTENT_TOP_Y = 114;
constexpr int HORIZONTAL_PADDING = 10;
constexpr int TAB_HEIGHT = 34;
constexpr int TAB_GAP = 10;
constexpr int SUMMARY_HEIGHT = 36;
constexpr int ROW_HEIGHT = 42;
constexpr int ROW_GAP = 3;
constexpr int ROW_STRIDE = ROW_HEIGHT + ROW_GAP;
constexpr int ICON_SIZE = 34;
constexpr int SCROLLBAR_WIDTH = 12;
constexpr int SCROLLBAR_GAP = 6;
constexpr float SCROLL_STEP = 45.0f;

constexpr auto STATS_ZOMBIES = [] {
  using namespace Zombies;

  constexpr auto FIRST_REORDERED = ZombieType::Of<Gargantuar>();
  constexpr std::array TAIL = {
      ZombieType::Of<Imp>(),
      ZombieType::Of<Gargantuar>(),
      ZombieType::Of<RedeyeGargantuar>(),
      ZombieType::Of<PeaHead>(),
      ZombieType::Of<WallnutHead>(),
      ZombieType::Of<JalapenoHead>(),
      ZombieType::Of<GatlingHead>(),
      ZombieType::Of<SquashHead>(),
      ZombieType::Of<TallnutHead>(),
      ZombieType::Of<Boss>(),
  };
  static_assert(FIRST_REORDERED.GetIndex() + std::size(TAIL) == ZombieType::GetCount());

  std::array<ZombieType, ZombieType::GetCount()> aRoster;
  auto *anEnd = std::ranges::copy(ZombieType::Range(ZombieType::Of<Normal>(), FIRST_REORDERED), aRoster.begin()).out;
  std::ranges::copy(TAIL, anEnd);
  return aRoster;
}();

std::string FormatCount(int theCount) {
  std::string aText = std::to_string(std::max(0, theCount));
  for (std::size_t aPos = aText.size(); aPos > 3; aPos -= 3) {
    aText.insert(aPos - 3, 1, ',');
  }
  return aText;
}

void DrawStoneStrip(Graphics *g, const Rect &theRect) {
  int const aLeft = IMAGE_BUTTON_LEFT->mWidth;
  int const aRight = IMAGE_BUTTON_RIGHT->mWidth;
  g->DrawImage(IMAGE_BUTTON_LEFT, theRect.mX, theRect.mY, aLeft, theRect.mHeight);
  g->DrawImage(IMAGE_BUTTON_MIDDLE, theRect.mX + aLeft, theRect.mY, theRect.mWidth - aLeft - aRight, theRect.mHeight);
  g->DrawImage(IMAGE_BUTTON_RIGHT, theRect.mX + theRect.mWidth - aRight, theRect.mY, aRight, theRect.mHeight);
}

void DrawTabButton(Graphics *g, const Rect &theRect, const char *theLabel, bool theActive, bool theHovered) {
  g->DrawImageBox(theRect, theActive ? IMAGE_SEEDCHOOSER_BUTTON2_GLOW : IMAGE_SEEDCHOOSER_BUTTON2);
  if (theHovered && !theActive) {
    g->SetColor(Color(255, 244, 196, 48));
    g->FillRect(theRect.mX + 3, theRect.mY + 3, theRect.mWidth - 6, theRect.mHeight - 6);
  }
  Color aTextColor(75, 34, 12);
  if (theActive) {
    aTextColor = Color(255, 244, 145);
  } else if (theHovered) {
    aTextColor = Color(105, 52, 20);
  }
  if (theActive) {
    TodDrawString(g, theLabel, theRect.mX + theRect.mWidth / 2 + 1, theRect.mY + 23, FONT_DWARVENTODCRAFT15,
                  Color(54, 24, 8, 220), DrawStringJustification::DS_ALIGN_CENTER);
  }
  TodDrawString(g, theLabel, theRect.mX + theRect.mWidth / 2, theRect.mY + 22, FONT_DWARVENTODCRAFT15, aTextColor,
                DrawStringJustification::DS_ALIGN_CENTER);
}

void DrawPlantRowIcon(Graphics *g, LawnApp &theApp, SeedType theSeedType, const Rect &theBox) {
  g->SetColor(Color(52, 86, 42, 235));
  g->FillRect(theBox);
  g->SetColor(Color(115, 76, 38, 255));
  g->DrawRect(theBox);

  int aOffsetX = 0;
  int aOffsetY = 0;
  int aWidth = 0;
  int aHeight = 0;
  ReanimatorCache::GetPlantImageSize(theSeedType, aOffsetX, aOffsetY, aWidth, aHeight);
  if (aWidth <= 0 || aHeight <= 0) {
    return;
  }

  float const aScale = std::min(static_cast<float>(theBox.mWidth - 4) / static_cast<float>(aWidth),
                                static_cast<float>(theBox.mHeight - 4) / static_cast<float>(aHeight));
  float const aDrawW = static_cast<float>(aWidth) * aScale;
  float const aDrawH = static_cast<float>(aHeight) * aScale;
  float const aDrawX = static_cast<float>(theBox.mX) + (static_cast<float>(theBox.mWidth) - aDrawW) * 0.5f -
                       static_cast<float>(aOffsetX) * aScale;
  float const aDrawY = static_cast<float>(theBox.mY) + (static_cast<float>(theBox.mHeight) - aDrawH) * 0.5f -
                       static_cast<float>(aOffsetY) * aScale;

  Graphics aClipG(*g);
  aClipG.ClipRect(theBox.mX + 1, theBox.mY + 1, theBox.mWidth - 2, theBox.mHeight - 2);
  aClipG.mScaleX = aScale;
  aClipG.mScaleY = aScale;
  theApp.mReanimatorCache->DrawCachedPlant(&aClipG, aDrawX, aDrawY, theSeedType, DrawVariation::VARIATION_NORMAL);
}

void DrawZombieRowIcon(Graphics *g, LawnApp &theApp, ZombieType theZombieType, const Rect &theBox) {
  g->SetColor(Color(42, 47, 64, 240));
  g->FillRect(theBox);
  g->SetColor(Color(118, 124, 152, 255));
  g->DrawRect(theBox);

  Graphics aClipG(*g);
  aClipG.ClipRect(theBox.mX + 1, theBox.mY + 1, theBox.mWidth - 2, theBox.mHeight - 2);
  const auto &[aWindowX, aWindowY] = theZombieType->mAlmanacWindowOffset;
  float const aTileScale = static_cast<float>(theBox.mWidth) / 76.0f;
  aClipG.TranslateF(static_cast<float>(theBox.mX) + (1.0f + aWindowX) * aTileScale,
                    static_cast<float>(theBox.mY) + (aWindowY - 6.0f) * aTileScale);
  aClipG.mScaleX = 0.5f * aTileScale;
  aClipG.mScaleY = 0.5f * aTileScale;
  const char *anIconTrack = theZombieType->mAlmanacIconTrack ? theZombieType->mAlmanacIconTrack : theZombieType->mIconTrack;
  theApp.mReanimatorCache->DrawCachedZombie(&aClipG, 0.0f, 0.0f, theZombieType, anIconTrack);
}
} // namespace

TrashStatsDialog::TrashStatsDialog(LawnApp *theApp, TrashStatsMode theMode)
    : LawnDialog(theApp,
                 static_cast<int>(Dialogs::DIALOG_STATS_BREAKDOWN),
                 true,
                 theMode == TrashStatsMode::ZOMBIES_KILLED ? "[STATS_ZOMBIE_CAN_TITLE]" : "[STATS_PLANT_CAN_TITLE]",
                 "",
                 "[DIALOG_BUTTON_OK]",
                 Dialog::BUTTONS_FOOTER),
      mMode(theMode),
      mScrollbar(std::make_unique<LawnScrollbar>(theApp)) {
  mVerticalCenterText = false;
  mScrollbar->mThumbColor = Color(115, 118, 146);
  mScrollbar->mBaseColor = Color(32, 34, 48);

  int const aWidth = IMAGE_DIALOG_TOPLEFT->mWidth + IMAGE_DIALOG_TOPRIGHT->mWidth +
                     DIALOG_MID_COLS * IMAGE_DIALOG_TOPMIDDLE->mWidth;
  int const aHeight = DIALOG_HEADER_OFFSET + IMAGE_DIALOG_TOPLEFT->mHeight + IMAGE_DIALOG_BOTTOMLEFT->mHeight +
                      DIALOG_MID_ROWS * IMAGE_DIALOG_CENTERLEFT->mHeight;
  int const aX = (BOARD_WIDTH - aWidth) / 2;
  int const aY = (BOARD_HEIGHT - aHeight) / 2;
  TrashStatsDialog::Resize(aX, aY, aWidth, aHeight);
}

TrashStatsDialog::~TrashStatsDialog() = default;

Rect TrashStatsDialog::GetPlantedTabRect() {
  int const aLeft = GetLeft() + HORIZONTAL_PADDING;
  int const aWidth = (GetWidth() - HORIZONTAL_PADDING * 2 - TAB_GAP) / 2;
  return {aLeft, CONTENT_TOP_Y, aWidth, TAB_HEIGHT};
}

Rect TrashStatsDialog::GetLostTabRect() {
  const Rect aPlanted = GetPlantedTabRect();
  return {aPlanted.mX + aPlanted.mWidth + TAB_GAP, aPlanted.mY, aPlanted.mWidth, TAB_HEIGHT};
}

Rect TrashStatsDialog::GetSummaryRect() {
  int const aY = mMode == TrashStatsMode::PLANTS ? CONTENT_TOP_Y + TAB_HEIGHT + 6 : CONTENT_TOP_Y;
  return {GetLeft() + HORIZONTAL_PADDING, aY, GetWidth() - HORIZONTAL_PADDING * 2, SUMMARY_HEIGHT};
}

Rect TrashStatsDialog::GetListRect() {
  const Rect aSummary = GetSummaryRect();
  int const aTop = aSummary.mY + aSummary.mHeight + 8;
  int const aBottom = mHeight - IMAGE_DIALOG_BOTTOMLEFT->mHeight;
  return {GetLeft() + HORIZONTAL_PADDING,
          aTop,
          GetWidth() - HORIZONTAL_PADDING * 2 - SCROLLBAR_WIDTH - SCROLLBAR_GAP,
          std::max(80, aBottom - aTop)};
}

int TrashStatsDialog::GetEntryCount() const {
  return mMode == TrashStatsMode::ZOMBIES_KILLED ? static_cast<int>(STATS_ZOMBIES.size()) : NUM_CHOOSER_SEEDS;
}

void TrashStatsDialog::UpdateScrollbarRange() {
  const Rect aList = GetListRect();
  int const aContentHeight = GetEntryCount() * ROW_STRIDE - ROW_GAP + 12;
  float const aMaxScroll = static_cast<float>(std::max(0, aContentHeight - aList.mHeight));
  mScrollbar->SetMaxValue(aMaxScroll);
  mScrollbar->mDisabled = aMaxScroll <= 0.0f;
  mScrollbar->mVisible = !mScrollbar->mDisabled;
  mScrollbar->mSliderHeightPercent = aContentHeight > 0
                                         ? std::clamp(static_cast<float>(aList.mHeight) / static_cast<float>(aContentHeight), 0.12f, 1.0f)
                                         : 1.0f;
  mScrollbar->Resize(aList.mX + aList.mWidth + SCROLLBAR_GAP, aList.mY, SCROLLBAR_WIDTH, aList.mHeight);
  mScrollbar->mAllowedMouseZone = Rect(aList.mX, aList.mY, aList.mWidth + SCROLLBAR_GAP + SCROLLBAR_WIDTH, aList.mHeight);
}

void TrashStatsDialog::Resize(int theX, int theY, int theWidth, int theHeight) {
  LawnDialog::Resize(theX, theY, theWidth, theHeight);
  UpdateScrollbarRange();
}

void TrashStatsDialog::AddedToManager(WidgetManager *theWidgetManager) {
  LawnDialog::AddedToManager(theWidgetManager);
  AddWidget(mScrollbar.get());
}

void TrashStatsDialog::RemovedFromManager(WidgetManager *theWidgetManager) {
  LawnDialog::RemovedFromManager(theWidgetManager);
  RemoveWidget(mScrollbar.get());
}

void TrashStatsDialog::Update() {
  LawnDialog::Update();
  MarkDirty();
}

void TrashStatsDialog::Draw(Graphics *g) {
  LawnDialog::Draw(g);

  const PlayerInfo *aPlayer = mApp->mPlayerInfo;
  if (aPlayer == nullptr) {
    return;
  }

  if (mMode == TrashStatsMode::PLANTS) {
    DrawTabButton(g, GetPlantedTabRect(), "[STATS_TAB_PLANTED]", mPlantTab == PlantStatsTab::PLANTED, mHoveredPlantedTab);
    DrawTabButton(g, GetLostTabRect(), "[STATS_TAB_LOST]", mPlantTab == PlantStatsTab::LOST, mHoveredLostTab);
  }

  const Rect aSummary = GetSummaryRect();
  if (mMode == TrashStatsMode::ZOMBIES_KILLED) {
    DrawStoneStrip(g, aSummary);
    std::string const aTotalText =
        TodReplaceString(TodStringTranslate("[STATS_TOTAL_KILLED]"), "{COUNT}", FormatCount(aPlayer->GetTotalZombiesKilled()));
    int const aAscent = FONT_DWARVENTODCRAFT18BRIGHTGREENINSET->GetAscent();
    int const aTextY = aSummary.mY + (aSummary.mHeight - aAscent / 6 - 1 + aAscent) / 2 - 2;
    TodDrawString(g, aTotalText, aSummary.mX + aSummary.mWidth / 2, aTextY, FONT_DWARVENTODCRAFT18BRIGHTGREENINSET,
                  Color::WHITE, DrawStringJustification::DS_ALIGN_CENTER);
  } else {
    g->DrawImageBox(aSummary, IMAGE_SEEDCHOOSER_BUTTON2);
    bool const aPlantedTab = mPlantTab == PlantStatsTab::PLANTED;
    int const aTotal = aPlantedTab ? aPlayer->GetTotalPlantsPlanted() : aPlayer->GetTotalPlantsLost();
    std::string const aTotalText = TodReplaceString(
        TodStringTranslate(aPlantedTab ? "[STATS_TOTAL_PLANTED]" : "[STATS_TOTAL_LOST]"), "{COUNT}", FormatCount(aTotal));
    int const aAscent = FONT_DWARVENTODCRAFT15->GetAscent();
    int const aTextY = aSummary.mY + (aSummary.mHeight + aAscent) / 2 - 1;
    TodDrawString(g, aTotalText, aSummary.mX + aSummary.mWidth / 2, aTextY, FONT_DWARVENTODCRAFT15, Color(75, 34, 12),
                  DrawStringJustification::DS_ALIGN_CENTER);
  }

  const Rect aList = GetListRect();
  g->SetColor(Color(23, 24, 35, 235));
  g->FillRect(aList);
  g->SetColor(Color(92, 96, 122, 255));
  g->DrawRect(aList);

  int const aScrollY = static_cast<int>(mScrollbar->GetValue());
  int const aCount = GetEntryCount();
  int const aFirstRow = std::max(0, (aScrollY - 6) / ROW_STRIDE);
  int const aLastRow = std::min(aCount - 1, (aScrollY + aList.mHeight + ROW_STRIDE) / ROW_STRIDE);

  Graphics aListG(*g);
  aListG.ClipRect(aList.mX + 2, aList.mY + 2, aList.mWidth - 4, aList.mHeight - 4);
  for (int i = aFirstRow; i <= aLastRow; ++i) {
    int const aRowY = aList.mY + 6 + i * ROW_STRIDE - aScrollY;
    const Rect aRowRect(aList.mX + 6, aRowY, aList.mWidth - 12, ROW_HEIGHT);
    const Rect aIconRect(aRowRect.mX + 4, aRowRect.mY + (ROW_HEIGHT - ICON_SIZE) / 2, ICON_SIZE, ICON_SIZE);

    if (mMode == TrashStatsMode::ZOMBIES_KILLED) {
      ZombieType const aZombieType = STATS_ZOMBIES[static_cast<std::size_t>(i)];
      int const aKills = aPlayer->GetZombieKills(aZombieType);
      bool const aHasCount = aKills > 0;

      aListG.SetColor(i % 2 == 0 ? Color(36, 39, 54, 235) : Color(44, 48, 66, 235));
      aListG.FillRect(aRowRect);
      aListG.SetColor(Color(76, 81, 108, 220));
      aListG.DrawRect(aRowRect);

      DrawZombieRowIcon(&aListG, *mApp, aZombieType, aIconRect);

      std::string const aName = TodStringTranslate(std::format("[{}]", aZombieType->mZombieName));
      Color const aNameColor = aHasCount ? Color(240, 245, 225) : Color(165, 170, 185);
      TodDrawString(&aListG, aName, aIconRect.mX + aIconRect.mWidth + 10, aRowRect.mY + 27, FONT_BRIANNETOD16, aNameColor,
                    DrawStringJustification::DS_ALIGN_LEFT);

      std::string const aCountStr = FormatCount(aKills);
      if (aHasCount) {
        TodDrawString(&aListG, aCountStr, aRowRect.mX + aRowRect.mWidth - 10, aRowRect.mY + 28,
                      FONT_DWARVENTODCRAFT18BRIGHTGREENINSET, Color::WHITE, DrawStringJustification::DS_ALIGN_RIGHT);
      } else {
        TodDrawString(&aListG, aCountStr, aRowRect.mX + aRowRect.mWidth - 10, aRowRect.mY + 26, FONT_DWARVENTODCRAFT15,
                      Color(135, 140, 155), DrawStringJustification::DS_ALIGN_RIGHT);
      }
    } else {
      SeedType const aSeedType = SeedType::FromIndex(i);
      int const aStat = mPlantTab == PlantStatsTab::PLANTED ? aPlayer->GetPlantPlanted(aSeedType) : aPlayer->GetPlantLost(aSeedType);
      bool const aHasCount = aStat > 0;

      aListG.DrawImageBox(aRowRect, IMAGE_SEEDCHOOSER_BUTTON2);
      if (i % 2 == 1) {
        aListG.SetColor(Color(48, 26, 12, 24));
        aListG.FillRect(aRowRect.mX + 2, aRowRect.mY + 2, aRowRect.mWidth - 4, aRowRect.mHeight - 4);
      }

      DrawPlantRowIcon(&aListG, *mApp, aSeedType, aIconRect);

      std::string const aName = Plant::GetNameString(aSeedType, SeedType());
      Color const aNameColor = aHasCount ? Color(64, 28, 10) : Color(120, 86, 62);
      TodDrawString(&aListG, aName, aIconRect.mX + aIconRect.mWidth + 10, aRowRect.mY + 27, FONT_BRIANNETOD16, aNameColor,
                    DrawStringJustification::DS_ALIGN_LEFT);

      std::string const aCountStr = FormatCount(aStat);
      if (aHasCount) {
        TodDrawString(&aListG, aCountStr, aRowRect.mX + aRowRect.mWidth - 10, aRowRect.mY + 28,
                      FONT_DWARVENTODCRAFT18YELLOW, Color::WHITE, DrawStringJustification::DS_ALIGN_RIGHT);
      } else {
        TodDrawString(&aListG, aCountStr, aRowRect.mX + aRowRect.mWidth - 10, aRowRect.mY + 26, FONT_DWARVENTODCRAFT15,
                      Color(130, 96, 72), DrawStringJustification::DS_ALIGN_RIGHT);
      }
    }
  }
}

void TrashStatsDialog::MouseMove(int x, int y) {
  LawnDialog::MouseMove(x, y);
  if (mMode != TrashStatsMode::PLANTS) {
    mHoveredPlantedTab = false;
    mHoveredLostTab = false;
    return;
  }
  mHoveredPlantedTab = GetPlantedTabRect().Contains(x, y);
  mHoveredLostTab = GetLostTabRect().Contains(x, y);
  mApp->SetCursor(mHoveredPlantedTab || mHoveredLostTab ? CURSOR_HAND : CURSOR_POINTER);
}

void TrashStatsDialog::MouseDown(int x, int y, int theClickCount) {
  LawnDialog::MouseDown(x, y, theClickCount);
  if (mMode != TrashStatsMode::PLANTS || theClickCount < 1) {
    return;
  }
  if (GetPlantedTabRect().Contains(x, y) && mPlantTab != PlantStatsTab::PLANTED) {
    mPlantTab = PlantStatsTab::PLANTED;
    mScrollbar->SetValue(0.0f);
    mApp->PlaySample(SOUND_TAP);
    MarkDirty();
  } else if (GetLostTabRect().Contains(x, y) && mPlantTab != PlantStatsTab::LOST) {
    mPlantTab = PlantStatsTab::LOST;
    mScrollbar->SetValue(0.0f);
    mApp->PlaySample(SOUND_TAP);
    MarkDirty();
  }
}

void TrashStatsDialog::MouseWheel(int theDelta) {
  LawnDialog::MouseWheel(theDelta);
  if (!mScrollbar->mDisabled) {
    mScrollbar->SetValue(mScrollbar->GetValue() - static_cast<float>(theDelta) * SCROLL_STEP);
    MarkDirty();
  }
}

void TrashStatsDialog::KeyDown(KeyCode theKey) {
  if (theKey == KeyCode::KEYCODE_ESCAPE || theKey == KeyCode::KEYCODE_RETURN || theKey == KeyCode::KEYCODE_SPACE) {
    mApp->PlaySample(SOUND_GRAVEBUTTON);
    CloseDialog();
  }
}

void TrashStatsDialog::ButtonDepress(int theId) {
  if (theId == Dialog::ID_FOOTER) {
    CloseDialog();
    return;
  }
  LawnDialog::ButtonDepress(theId);
}

void TrashStatsDialog::CloseDialog() const {
  int const aDialogId = mId;
  LawnApp *aApp = mApp;
  aApp->KillDialog(aDialogId);
  if (aApp->mGameSelector && aApp->mGameSelector->mStatsHouseWidget) {
    aApp->mWidgetManager->SetFocus(aApp->mGameSelector->mStatsHouseWidget.get());
  }
}
