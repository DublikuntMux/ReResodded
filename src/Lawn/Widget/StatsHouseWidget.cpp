#include "Widget/StatsHouseWidget.hpp"

#include <algorithm>
#include <array>
#include <cstddef>
#include <format>
#include <memory>
#include <string>
#include <utility>

#include "Common/ConstEnums.hpp"
#include "Common/GameConstants.hpp"
#include "Common/Resources.hpp"
#include "Gameplay/ToolTipWidget.hpp"
#include "LawnApp.hpp"
#include "Save/PlayerInfo.hpp"
#include "SexyAppFramework/Color.hpp"
#include "SexyAppFramework/Common.hpp"
#include "SexyAppFramework/Dialog.hpp"
#include "SexyAppFramework/Font.hpp"
#include "SexyAppFramework/Graphics.hpp"
#include "SexyAppFramework/Image.hpp"
#include "SexyAppFramework/KeyCodes.hpp"
#include "SexyAppFramework/Rect.hpp"
#include "SexyAppFramework/SexyAppBase.hpp"
#include "SexyAppFramework/SexyMatrix.hpp"
#include "SexyAppFramework/WidgetManager.hpp"
#include "TodLib/Reanimator.hpp"
#include "TodLib/TodCommon.hpp"
#include "TodLib/TodFoley.hpp"
#include "TodLib/TodStringFile.hpp"
#include "Widget/GameSelector.hpp"
#include "Widget/TrashBin.hpp"
#include "Widget/TrashStatsDialog.hpp"

using namespace Sexy;

namespace {
using DrawStringJustification::DS_ALIGN_CENTER;

constexpr Rect BACK_PEDESTAL(706, 268, 77, 202);
constexpr float BACK_SCALE = 0.56f;
constexpr int PLAQUE_WIDTH = 148;
constexpr int PLAQUE_HEIGHT = 42;
constexpr int ZOMBIE_PLAQUE_MIN_WIDTH = 196;
constexpr int ZOMBIE_PLAQUE_HEIGHT = 65;
constexpr int ZOMBIE_PLAQUE_PADDING = 40;
constexpr Rect RECORDS_TRAY(10, 486, 780, 106);
constexpr int MINUTES_PER_HOUR = 60;
constexpr int SECONDS_PER_MINUTE = 60;

constexpr auto SCENE_LAYERS = std::to_array({
    ReanimationType::REANIM_LEADERBOARDS_HOUSE_CLOUDS,
    ReanimationType::REANIM_LEADERBOARDS_HOUSE_BG_HOUSES,
    ReanimationType::REANIM_LEADERBOARDS_HOUSE_BG_TREES,
    ReanimationType::REANIM_LEADERBOARDS_HOUSE_SCENE,
    ReanimationType::REANIM_LEADERBOARDS_HOUSE,
});

int HouseLevel(const LawnApp &theApp) {
  if (theApp.EarnedGoldTrophy()) {
    return 5;
  }
  if (theApp.HasFinishedAdventure()) {
    return 4;
  }
  if (theApp.CanShowStore()) {
    return 3;
  }
  return theApp.CanShowAlmanac() ? 2 : 1;
}

std::string FormatCount(int theCount) {
  std::string aText = std::to_string(theCount);
  for (std::size_t aPos = aText.size(); aPos > 3; aPos -= 3) {
    aText.insert(aPos - 3, 1, ',');
  }
  return aText;
}

int ChallengeRecord(const PlayerInfo &thePlayer, GameMode theMode) {
  return thePlayer.mChallengeRecords[static_cast<int>(theMode) - static_cast<int>(GameMode::GAMEMODE_SURVIVAL_NORMAL_STAGE_1)];
}

void PositionBin(TrashBin &theBin, Reanimation &theHouse, const char *theTrack, int theMinX, int theMaxX) {
  SexyTransform2D aTrackMatrix;
  theHouse.GetTrackMatrix(theHouse.FindTrackIndex(theTrack), aTrackMatrix);
  theBin.SetOrigin(aTrackMatrix.m02, aTrackMatrix.m12);

  // Later house upgrades widen the yard. Keep the cans inside the safe area and clear of the pedestal.
  const Rect aBounds = theBin.GetHitRect();
  int const aSafeX = std::clamp(aBounds.mX, theMinX, theMaxX - aBounds.mWidth);
  theBin.SetOrigin(aTrackMatrix.m02 + (aSafeX - aBounds.mX), aTrackMatrix.m12);
}

void DrawStonePlaque(Graphics *g, const Rect &theRect) {
  int const aLeftWidth = IMAGE_BUTTON_LEFT->mWidth;
  int const aRightWidth = IMAGE_BUTTON_RIGHT->mWidth;
  int const aRightX = theRect.mX + theRect.mWidth - aRightWidth;
  g->DrawImage(IMAGE_BUTTON_LEFT, theRect.mX, theRect.mY, aLeftWidth, theRect.mHeight);
  g->DrawImage(IMAGE_BUTTON_MIDDLE, theRect.mX + aLeftWidth, theRect.mY, theRect.mWidth - aLeftWidth - aRightWidth, theRect.mHeight);
  g->DrawImage(IMAGE_BUTTON_RIGHT, aRightX, theRect.mY, aRightWidth, theRect.mHeight);
}

void DrawTrayBackground(Graphics *g) {
  g->SetColor(Color(38, 23, 12, 125));
  g->FillRect(RECORDS_TRAY.mX + 4, RECORDS_TRAY.mY + 4, RECORDS_TRAY.mWidth, RECORDS_TRAY.mHeight);

  // Keep the seed chooser's rivets, header and rounded corners at their original sizes.
  constexpr int CORNER_WIDTH = 64;
  constexpr int HEADER_HEIGHT = 32;
  constexpr int FOOTER_HEIGHT = 13;
  const auto aSourceX = std::array{0, CORNER_WIDTH, IMAGE_SEEDCHOOSER_BACKGROUND->mWidth - CORNER_WIDTH, IMAGE_SEEDCHOOSER_BACKGROUND->mWidth};
  const auto aSourceY = std::array{0, HEADER_HEIGHT, IMAGE_SEEDCHOOSER_BACKGROUND->mHeight - FOOTER_HEIGHT, IMAGE_SEEDCHOOSER_BACKGROUND->mHeight};
  constexpr int TRAY_RIGHT = RECORDS_TRAY.mX + RECORDS_TRAY.mWidth;
  constexpr int TRAY_BOTTOM = RECORDS_TRAY.mY + RECORDS_TRAY.mHeight;
  constexpr auto DEST_X = std::array{RECORDS_TRAY.mX, RECORDS_TRAY.mX + CORNER_WIDTH, TRAY_RIGHT - CORNER_WIDTH, TRAY_RIGHT};
  constexpr auto DEST_Y = std::array{RECORDS_TRAY.mY, RECORDS_TRAY.mY + HEADER_HEIGHT, TRAY_BOTTOM - FOOTER_HEIGHT, TRAY_BOTTOM};

  for (std::size_t aRow = 0; aRow + 1 < aSourceY.size(); ++aRow) {
    for (std::size_t aCol = 0; aCol + 1 < aSourceX.size(); ++aCol) {
      Rect const aSource(aSourceX[aCol], aSourceY[aRow], aSourceX[aCol + 1] - aSourceX[aCol], aSourceY[aRow + 1] - aSourceY[aRow]);
      Rect const aDest(DEST_X[aCol], DEST_Y[aRow], DEST_X[aCol + 1] - DEST_X[aCol], DEST_Y[aRow + 1] - DEST_Y[aRow]);
      g->DrawImage(IMAGE_SEEDCHOOSER_BACKGROUND, aDest, aSource);
    }
  }
}

void DrawRecordIcon(Graphics *g, Image *theImage, Rect theSource, int theX, int theY) {
  constexpr int ICON_SIZE = 25;
  int const aLargestSide = std::max(theSource.mWidth, theSource.mHeight);
  int const aWidth = theSource.mWidth * ICON_SIZE / aLargestSide;
  int const aHeight = theSource.mHeight * ICON_SIZE / aLargestSide;
  g->DrawImage(theImage, Rect(theX + (ICON_SIZE - aWidth) / 2, theY + (ICON_SIZE - aHeight) / 2, aWidth, aHeight), theSource);
}

void DrawFittedText(Graphics *g, const std::string &theText, Font *theFont, Color theColor, int theX, int theY, int theMaxWidth) {
  const std::string aText = TodStringTranslate(theText);
  int const aWidth = theFont->StringWidth(aText);
  if (aWidth <= theMaxWidth) {
    TodDrawString(g, aText, theX, theY, theFont, theColor, DS_ALIGN_CENTER);
    return;
  }
  float const aScale = static_cast<float>(theMaxWidth) / aWidth;
  SexyTransform2D aMatrix;
  aMatrix.Scale(aScale, aScale);
  aMatrix.Translate(theX - theMaxWidth * 0.5f + g->mTransX, theY + g->mTransY);
  TodDrawStringMatrix(g, theFont, aMatrix, aText, theColor);
}
} // namespace

StatsHouseWidget::StatsHouseWidget(LawnApp *theApp) : mApp(theApp), mToolTip(std::make_unique<ToolTipWidget>()) {
  Resize(0, 0, BOARD_WIDTH, BOARD_HEIGHT);
  mHasAlpha = true;
  mToolTip->mVisible = false;
  mToolTip->mCenter = true;

  for (std::size_t i = 0; i < SCENE_LAYERS.size(); ++i) {
    auto const aType = SCENE_LAYERS[i];
    bool const aIsHouse = aType == ReanimationType::REANIM_LEADERBOARDS_HOUSE;
    bool const aIsClouds = aType == ReanimationType::REANIM_LEADERBOARDS_HOUSE_CLOUDS;

    ReanimatorEnsureDefinitionLoaded(aType, true);
    auto &aReanim = mSceneLayers[i];
    aReanim = std::make_unique<Reanimation>();
    aReanim->ReanimationInitializeType(aIsHouse ? 456.9f : 0.0f, aIsHouse ? 129.3f : 0.0f, aType);
    aReanim->mOverlayMatrix.Scale(HOUSE_HD_SCALE, HOUSE_HD_SCALE);
    aReanim->mOverlayMatrix.Translate(-WIDE_SCREEN_SIDE, 0.0f);
    if (!aIsHouse) {
      aReanim->PlayReanim(aIsClouds ? "anim_float" : "anim_idle", ReanimLoopType::REANIM_LOOP, 0, aIsClouds ? 2.0f : 12.0f);
      aReanim->Update();
    }
  }

  SyncStats();
}

StatsHouseWidget::~StatsHouseWidget() = default;

void StatsHouseWidget::SyncStats() {
  const PlayerInfo *aPlayer = mApp->mPlayerInfo;
  if (aPlayer == nullptr) {
    return;
  }

  Reanimation &aHouse = *mSceneLayers.back();
  int const aLevel = HouseLevel(*mApp);
  if (aLevel != mHouseLevel) {
    mHouseLevel = aLevel;
    aHouse.PlayReanim(std::format("anim_house_1_{}", mHouseLevel).c_str(), ReanimLoopType::REANIM_LOOP, 0, 12.0f);
    aHouse.Update();
  }

  int const aZombiesKilled = aPlayer->GetTotalZombiesKilled();
  int const aPlantsLost = aPlayer->GetTotalPlantsLost();
  mZombieTrashBin.SetCount(aZombiesKilled);
  mPlantTrashBin.SetCount(aPlantsLost);
  PositionBin(mZombieTrashBin, aHouse, "zombie_trash", 12, 214);
  PositionBin(mPlantTrashBin, aHouse, "plant_trash", 531, BACK_PEDESTAL.mX - 12);

  mTitle = TodReplaceString(TodStringTranslate("[PLAYERS_HOUSE]"), "{PLAYER}", StringToUpper(aPlayer->mName));
  mZombieCount = FormatCount(aZombiesKilled);
  mPlantCount = FormatCount(aPlantsLost);

  int const aMinutes = aPlayer->mPlayTimeActivePlayer / SECONDS_PER_MINUTE;
  auto const aPlaytime = TodReplaceNumberString("[STATS_PLAYTIME_VALUE]", "{HOURS}", aMinutes / MINUTES_PER_HOUR);
  const std::string aStage = Trim(LawnApp::GetStageString(std::max(1, aPlayer->GetLevel())));
  const std::string aAdventure = TodReplaceString("[STATS_ADVENTURE_VALUE]", "{STAGE}", aStage);
  mRecordValues = {
      TodReplaceNumberString(aAdventure, "{COUNT}", aPlayer->mFinishedAdventure),
      TodReplaceNumberString(aPlaytime, "{MINUTES}", aMinutes % MINUTES_PER_HOUR),
      TodReplaceNumberString(TodStringTranslate("[STATS_ENDLESS_VALUE]"), "{COUNT}", ChallengeRecord(*aPlayer, GameMode::GAMEMODE_SURVIVAL_ENDLESS_STAGE_3)),
      std::format("{} / {}", std::ranges::count(aPlayer->mEarnedAchievements, true), aPlayer->mEarnedAchievements.size()),
      TodReplaceNumberString(TodStringTranslate("[STATS_TREE_WISDOM_VALUE]"), "{COUNT}", ChallengeRecord(*aPlayer, GameMode::GAMEMODE_TREE_OF_WISDOM)),
      TodReplaceNumberString(TodStringTranslate("[STATS_ZEN_GARDEN_VALUE]"), "{COUNT}", aPlayer->mNumPottedPlants),
  };
  MarkDirty();
}

bool StatsHouseWidget::IsOnScreen() const {
  return mX > -mApp->GetScreenWidth() && mY > -BOARD_HEIGHT && mY < BOARD_HEIGHT;
}

bool StatsHouseWidget::CanInteract() const {
  return mHasFocus && mApp->mPlayerInfo != nullptr && mApp->mGameSelector->mSlideCounter == 0;
}

void StatsHouseWidget::Update() {
  Widget::Update();
  if (!IsOnScreen()) {
    return;
  }
  for (auto const &aReanim : mSceneLayers) {
    aReanim->Update();
  }
  UpdateTooltip();
  MarkDirty();
}

void StatsHouseWidget::Draw(Graphics *g) {
  if (!IsOnScreen() || !mApp->mPlayerInfo) {
    return;
  }
  Graphics aWideG(*g);
  aWideG.ClearClipRect();
  aWideG.ClipRect(-mApp->mSideWidth, 0, mApp->GetScreenWidth(), BOARD_HEIGHT);
  for (auto const &aReanim : mSceneLayers) {
    aReanim->Draw(&aWideG);
  }
  mZombieTrashBin.Draw(aWideG);
  mPlantTrashBin.Draw(aWideG);

  DrawBackPedestal(g);
  DrawFittedText(g, mTitle, FONT_HOUSEOFTERROR28, Color(30, 20, 14, 180), BOARD_WIDTH / 2 + 2, 48, BOARD_WIDTH - 24);
  DrawFittedText(g, mTitle, FONT_HOUSEOFTERROR28, Color(255, 252, 230), BOARD_WIDTH / 2, 46, BOARD_WIDTH - 24);
  DrawPlaques(g);
  DrawRecords(g);
  mToolTip->Draw(g);
}

void StatsHouseWidget::DrawBackPedestal(Graphics *g) const {
  Graphics aShadow(*g);
  aShadow.SetColorizeImages(true);
  aShadow.SetColor(Color(33, 52, 20, 150));
  aShadow.DrawImage(IMAGE_PLANTSHADOW, BACK_PEDESTAL.mX - 2, BACK_PEDESTAL.mY + BACK_PEDESTAL.mHeight - 15, BACK_PEDESTAL.mWidth + 4, 23);
  TodDrawImageScaledF(g, IMAGE_HOUSE_BACK_PILLAR, BACK_PEDESTAL.mX, BACK_PEDESTAL.mY, BACK_SCALE, BACK_SCALE);
  auto *aPlaque = mBackHovered || mBackPressed ? IMAGE_HOUSE_BACK_BALL_SELECTED : IMAGE_HOUSE_BACK_BALL;
  float const aX = BACK_PEDESTAL.mX + (BACK_PEDESTAL.mWidth - aPlaque->mWidth * BACK_SCALE) * 0.5f;
  TodDrawImageScaledF(g, aPlaque, aX, BACK_PEDESTAL.mY + 32.0f * BACK_SCALE, BACK_SCALE, BACK_SCALE);
}

void StatsHouseWidget::DrawPlaques(Graphics *g) const {
  const Rect aZombieCan = mZombieTrashBin.GetCanRect();
  const Rect aPlantCan = mPlantTrashBin.GetCanRect();
  int const aZombieCenter = aZombieCan.mX + aZombieCan.mWidth / 2;
  int const aPlantCenter = aPlantCan.mX + aPlantCan.mWidth / 2;

  const std::string aZombieLabel = TodStringTranslate("[STATS_ZOMBIES_KILLED_LABEL]");
  int const aZombieTextWidth = std::max(FONT_DWARVENTODCRAFT12->StringWidth(aZombieLabel),
                                        FONT_DWARVENTODCRAFT18BRIGHTGREENINSET->StringWidth(mZombieCount));
  int const aZombiePlaqueWidth = std::max(ZOMBIE_PLAQUE_MIN_WIDTH, aZombieTextWidth + ZOMBIE_PLAQUE_PADDING);
  int const aZombiePlaqueX = std::clamp(aZombieCenter - aZombiePlaqueWidth / 2, 10, BOARD_WIDTH - aZombiePlaqueWidth - 10);
  int const aZombieTextCenter = aZombiePlaqueX + aZombiePlaqueWidth / 2;
  const Rect aZombiePlaque(aZombiePlaqueX, 420, aZombiePlaqueWidth, ZOMBIE_PLAQUE_HEIGHT);
  const Rect aPlantPlaque(aPlantCenter - PLAQUE_WIDTH / 2, 426, PLAQUE_WIDTH, PLAQUE_HEIGHT);
  DrawStonePlaque(g, aZombiePlaque);
  g->DrawImageBox(aPlantPlaque, IMAGE_SEEDCHOOSER_BUTTON2);

  DrawFittedText(g, aZombieLabel, FONT_DWARVENTODCRAFT12, Color(255, 249, 220), aZombieTextCenter, aZombiePlaque.mY + 23, aZombiePlaqueWidth - 32);
  DrawFittedText(g, mZombieCount, FONT_DWARVENTODCRAFT18BRIGHTGREENINSET, Color::WHITE, aZombieTextCenter, aZombiePlaque.mY + 45, aZombiePlaqueWidth - 32);
  TodDrawString(g, "[STATS_PLANTS_LOST_LABEL]", aPlantCenter, aPlantPlaque.mY + 17, FONT_DWARVENTODCRAFT12, Color(75, 34, 12), DS_ALIGN_CENTER);
  DrawFittedText(g, mPlantCount, FONT_DWARVENTODCRAFT18YELLOW, Color::WHITE, aPlantCenter, aPlantPlaque.mY + 34, PLAQUE_WIDTH - 14);
}

void StatsHouseWidget::DrawRecords(Graphics *g) const {
  DrawTrayBackground(g);
  TodDrawString(g, "[STATS_TRAY_HEADER]", BOARD_WIDTH / 2, RECORDS_TRAY.mY + 24, FONT_DWARVENTODCRAFT18YELLOW, Color::WHITE, DS_ALIGN_CENTER);

  struct RecordTile {
    const char *mLabel;
    Image *mIcon;
    Rect mSource;
  };
  const auto aTiles = std::to_array<RecordTile>({
      {"[STATS_ADVENTURE_LABEL]", IMAGE_SUNFLOWER_TROPHY, IMAGE_SUNFLOWER_TROPHY->GetCelRect(mHouseLevel == 5 ? 1 : 0)},
      {"[STATS_PLAYTIME_LABEL]", IMAGE_SEEDBANK, Rect(15, 10, 49, 49)},
      {"[STATS_ENDLESS_LABEL]", IMAGE_MINIGAME_TROPHY, IMAGE_MINIGAME_TROPHY->GetCelRect(0)},
      {"[STATS_ACHIEVEMENTS_LABEL]", IMAGE_SELECTORSCREEN_ACHIEVEMENTS_PEDESTAL, IMAGE_SELECTORSCREEN_ACHIEVEMENTS_PEDESTAL->GetCelRect(0)},
      {"[STATS_TREE_WISDOM_LABEL]", IMAGE_TREEFOOD, IMAGE_TREEFOOD->GetCelRect(0)},
      {"[STATS_ZEN_GARDEN_LABEL]", IMAGE_SELECTORSCREEN_ZENGARDEN, Rect(0, 0, 136, 136)},
  });
  constexpr int TILE_WIDTH = 119;
  constexpr int TILE_GAP = 7;
  constexpr int TILE_Y = 525;
  constexpr Color TEXT_COLOR(75, 34, 12);

  for (std::size_t i = 0; i < aTiles.size(); ++i) {
    auto const &aTile = aTiles[i];
    int const aX = 26 + static_cast<int>(i) * (TILE_WIDTH + TILE_GAP);
    int const aTextCenter = aX + 73;
    g->DrawImageBox(Rect(aX, TILE_Y, TILE_WIDTH, 54), IMAGE_SEEDCHOOSER_BUTTON2);
    DrawRecordIcon(g, aTile.mIcon, aTile.mSource, aX + 5, TILE_Y + 14);
    DrawFittedText(g, aTile.mLabel, FONT_DWARVENTODCRAFT12, TEXT_COLOR, aTextCenter, TILE_Y + 21, 82);
    DrawFittedText(g, mRecordValues[i], FONT_DWARVENTODCRAFT15, TEXT_COLOR, aTextCenter, TILE_Y + 42, 82);
  }
}

void StatsHouseWidget::UpdateTooltip() {
  mToolTip->mVisible = false;
  mBackHovered = false;
  if (!CanInteract()) {
    return;
  }

  int const x = mWidgetManager->mLastMouseX - mX;
  int const y = mWidgetManager->mLastMouseY - mY;
  mBackHovered = mIsOver && BACK_PEDESTAL.Contains(x, y);
  bool const aZombie = mIsOver && mZombieTrashBin.GetHitRect().Contains(x, y);
  bool const aPlant = mIsOver && mPlantTrashBin.GetHitRect().Contains(x, y);
  mApp->SetCursor(mBackHovered || aPlant || aZombie ? CURSOR_HAND : CURSOR_POINTER);
  if (aZombie || aPlant) {
    mToolTip->SetTitle(aZombie ? "[STATS_ZOMBIE_CAN_TITLE]" : "[STATS_PLANT_CAN_TITLE]");
    mToolTip->SetLabel(aZombie ? "[STATS_ZOMBIE_CAN_HINT]" : "[STATS_PLANT_CAN_HINT]");
    int const aX = std::clamp(x, mToolTip->mWidth / 2, BOARD_WIDTH - (mToolTip->mWidth + 1) / 2);
    int const aY = y - mToolTip->mHeight - 14;
    mToolTip->SetPosition(aX, aY >= 0 ? aY : y + 20);
    mToolTip->mVisible = true;
  }
}

void StatsHouseWidget::MouseDown(int x, int y, int theClickCount) {
  if (theClickCount < 1 || theClickCount > 2 || !CanInteract()) {
    return;
  }
  if (BACK_PEDESTAL.Contains(x, y)) {
    mBackPressed = true;
    mApp->PlayFoley(FoleyType::FOLEY_CERAMIC);
    return;
  }

  bool const aZombie = mZombieTrashBin.GetHitRect().Contains(x, y);
  if (aZombie || mPlantTrashBin.GetHitRect().Contains(x, y)) {
    mApp->PlaySample(SOUND_GRAVEBUTTON);
    auto aDialog = std::make_unique<TrashStatsDialog>(mApp, aZombie ? TrashStatsMode::ZOMBIES_KILLED : TrashStatsMode::PLANTS);
    mApp->AddDialog(std::move(aDialog), &TrashStatsDialog::KEY);
  }
}

void StatsHouseWidget::MouseUp(int x, int y, int theLastDownButtonId) {
  bool const aWasPressed = mBackPressed;
  mBackPressed = false;
  if (aWasPressed && theLastDownButtonId >= 0 && theLastDownButtonId != 3 && CanInteract() && BACK_PEDESTAL.Contains(x, y)) {
    GoBack();
  }
}

void StatsHouseWidget::KeyDown(KeyCode theKey) {
  if (theKey == KeyCode::KEYCODE_ESCAPE && mHasFocus) {
    mApp->PlaySample(SOUND_TAP);
    GoBack();
  }
}

void StatsHouseWidget::GoBack() {
  mBackPressed = false;
  mBackHovered = false;
  mToolTip->mVisible = false;
  mApp->mGameSelector->SlideTo(0, 0);
  mWidgetManager->SetFocus(mApp->mGameSelector.get());
}
