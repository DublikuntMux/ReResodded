#include "Widget/AlmanacDialog.hpp"

#include <algorithm>
#include <array>
#include <cstddef>
#include <format>
#include <memory>
#include <optional>
#include <span>
#include <string>

#include "Common/ConstEnums.hpp"
#include "Common/GameConstants.hpp"
#include "Common/LawnCommon.hpp"
#include "Common/ObjectType.hpp"
#include "Common/Resources.hpp"
#include "Gameplay/AdventureLevels.hpp"
#include "Gameplay/Board.hpp"
#include "Gameplay/BoardWaves.hpp"
#include "Graphics/PoolEffect.hpp"
#include "Graphics/ReanimationLawn.hpp"
#include "LawnApp.hpp"
#include "Objects/Plant.hpp"
#include "Objects/PlantDefinition.hpp"
#include "Objects/PlantType.hpp"
#include "Objects/Plants/AllPlants.hpp"
#include "Objects/SeedPacket.hpp"
#include "Objects/ZombieRenderer.hpp"
#include "Objects/ZombieType.hpp"
#include "Objects/Zombies/AllZombies.hpp"
#include "Save/PlayerInfo.hpp"
#include "SexyAppFramework/Color.hpp"
#include "SexyAppFramework/Dialog.hpp"
#include "SexyAppFramework/Font.hpp"
#include "SexyAppFramework/Rect.hpp"
#include "SexyAppFramework/SexyAppBase.hpp"
#include "SexyAppFramework/WidgetManager.hpp"
#include "System/Music.hpp"
#include "TodLib/TodCommon.hpp"
#include "TodLib/TodStringFile.hpp"
#include "Widget/GameButton.hpp"
#include "Widget/LawnDialog.hpp"

using namespace Sexy;

TypeArray<Zombie, bool> gZombieDefeated = {false};

namespace {
constexpr int PREVIEW_OFFSET_X = 116;
constexpr int ZOMBIE_GRID_X = -120;
constexpr int ZOMBIE_TILE_SIZE = 80;
constexpr float ZOMBIE_TILE_SCALE = ZOMBIE_TILE_SIZE / 76.0f;

constexpr auto ALMANAC_ZOMBIES = [] {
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
  const auto anEnd = std::ranges::copy(ZombieType::Range(ZombieType::Of<Normal>(), FIRST_REORDERED), aRoster.begin()).out;
  std::ranges::copy(TAIL, anEnd);
  return aRoster;
}();

Rect GetZombieTile(int theIndex) {
  constexpr int COLUMNS = 8;
  constexpr int GAP = 7;
  return {ZOMBIE_GRID_X + theIndex % COLUMNS * (ZOMBIE_TILE_SIZE + GAP), 86 + theIndex / COLUMNS * (ZOMBIE_TILE_SIZE + GAP), ZOMBIE_TILE_SIZE, ZOMBIE_TILE_SIZE};
}

std::string FormatStatCount(int theCount) {
  std::string aText = std::to_string(std::max(0, theCount));
  for (std::size_t aPos = aText.size(); aPos > 3; aPos -= 3) {
    aText.insert(aPos - 3, 1, ',');
  }
  return aText;
}
} // namespace

AlmanacDialog::AlmanacDialog(LawnApp *theApp)
    : LawnDialog(theApp, true, "[ALMANAC_HEADER]", "", "", BUTTONS_NONE) {
  mDrawStandardBack = false;
  mClip = false;
  mMouseInsets = mApp->GetSideInsets();
  TodLoadResources("DelayLoad_Almanac");
  LawnDialog::Resize(0, 0, BOARD_WIDTH, BOARD_HEIGHT);

  mCloseButton = std::make_unique<GameButton>(AlmanacDialog::ALMANAC_BUTTON_CLOSE);
  mCloseButton->SetLabel("[CLOSE_BUTTON]");
  mCloseButton->mButtonImage = Sexy::IMAGE_ALMANAC_CLOSEBUTTON;
  mCloseButton->mOverImage = Sexy::IMAGE_ALMANAC_CLOSEBUTTONHIGHLIGHT;
  mCloseButton->mDownImage = nullptr;
  mCloseButton->SetFont(Sexy::FONT_BRIANNETOD12);
  Color const aColor = Color(42, 42, 90);
  mCloseButton->mColors[ButtonWidget::COLOR_LABEL] = aColor;
  mCloseButton->mColors[ButtonWidget::COLOR_LABEL_HILITE] = aColor;
  mCloseButton->Resize(676, 567, 89, 26);
  mCloseButton->mParentWidget = this;
  mCloseButton->mTextOffsetX = -8;
  mCloseButton->mTextOffsetY = 1;

  mIndexButton = std::make_unique<GameButton>(AlmanacDialog::ALMANAC_BUTTON_INDEX);
  mIndexButton->SetLabel("[ALMANAC_INDEX]");
  mIndexButton->mButtonImage = Sexy::IMAGE_ALMANAC_INDEXBUTTON;
  mIndexButton->mOverImage = Sexy::IMAGE_ALMANAC_INDEXBUTTONHIGHLIGHT;
  mIndexButton->mDownImage = nullptr;
  mIndexButton->SetFont(Sexy::FONT_BRIANNETOD12);
  mIndexButton->mColors[ButtonWidget::COLOR_LABEL] = aColor;
  mIndexButton->mColors[ButtonWidget::COLOR_LABEL_HILITE] = aColor;
  mIndexButton->Resize(32, 567, 164, 26);
  mIndexButton->mParentWidget = this;
  mIndexButton->mTextOffsetX = 8;
  mIndexButton->mTextOffsetY = 1;

  mPlantButton = std::make_unique<GameButton>(AlmanacDialog::ALMANAC_BUTTON_PLANT);
  mPlantButton->SetLabel("[VIEW_PLANTS]");
  mPlantButton->mButtonImage = Sexy::IMAGE_SEEDCHOOSER_BUTTON;
  mPlantButton->mOverImage = nullptr;
  mPlantButton->mDownImage = nullptr;
  mPlantButton->mDisabledImage = Sexy::IMAGE_SEEDCHOOSER_BUTTON_DISABLED;
  mPlantButton->mOverOverlayImage = Sexy::IMAGE_SEEDCHOOSER_BUTTON_GLOW;
  mPlantButton->SetFont(Sexy::FONT_DWARVENTODCRAFT18YELLOW);
  mPlantButton->mColors[ButtonWidget::COLOR_LABEL] = Color::WHITE;
  mPlantButton->mColors[ButtonWidget::COLOR_LABEL_HILITE] = Color::WHITE;
  mPlantButton->Resize(130, 345, 156, 42);
  mPlantButton->mTextOffsetY = -1;
  mPlantButton->mParentWidget = this;

  mZombieButton = std::make_unique<GameButton>(AlmanacDialog::ALMANAC_BUTTON_ZOMBIE);
  mZombieButton->SetLabel("[VIEW_ZOMBIES]");
  mZombieButton->Resize(487, 345, 210, 48);
  mZombieButton->mDrawStoneButton = true;
  mZombieButton->mParentWidget = this;

  mDescriptionScrollbar = std::make_unique<LawnScrollbar>(mApp);
  mDescriptionScrollbar->mSliderHeightPercent = 0.57f;
  mDescriptionScrollbar->Resize(735 + PREVIEW_OFFSET_X, 377, 8, 140);
  SetPage(AlmanacPage::ALMANAC_PAGE_INDEX);
  if (!mApp->mBoard || !mApp->mBoard->mPaused) {
    mApp->mMusic->MakeSureMusicIsPlaying(MusicTune::MUSIC_TUNE_CHOOSE_YOUR_SEEDS);
  }
}

AlmanacDialog::~AlmanacDialog() {
  ClearPlantsAndZombies();
}

void AlmanacDialog::ClearPlantsAndZombies() {
  if (mPlant) {
    mPlant->Die();
    mPlant.reset();
  }
  if (mZombie) {
    mZombie->DieNoLoot();
    mZombie.reset();
  }
  for (auto &aZombie : mZombiePerfTest) {
    if (aZombie) {
      aZombie->DieNoLoot();
      aZombie.reset();
    }
  }
}

void AlmanacDialog::RemovedFromManager(WidgetManager *theWidgetManager) {
  LawnDialog::RemovedFromManager(theWidgetManager);
  ClearPlantsAndZombies();
}

void AlmanacDialog::SetupPlant() {
  mDescriptionScrollbar->mAllowedMouseZone = Rect(484 + PREVIEW_OFFSET_X, 350, 258, ALMANAC_PLANT_MAX_SPACE);
  mDescriptionScrollbar->mThumbColor = Color(131, 69, 32);
  mDescriptionScrollbar->mBaseColor = Color(233, 149, 88);
  mDescriptionScrollbar->SetValue(0.0f);

  ClearPlantsAndZombies();

  float aPosX = ALMANAC_PLANT_POSITION_X;
  float aPosY = ALMANAC_PLANT_POSITION_Y;
  if (mSelectedSeed == SeedType::Of<Plants::TallNut>()) {
    aPosY += 18;
  } else if (mSelectedSeed == SeedType::Of<Plants::CobCannon>()) {
    aPosX -= 40;
  } else if (mSelectedSeed == SeedType::Of<Plants::FlowerPot>()) {
    aPosY -= 20;
  } else if (mSelectedSeed == SeedType::Of<Plants::CoffeeBean>()) {
    aPosY += 20;
  } else if (mSelectedSeed == SeedType::Of<Plants::GraveBuster>()) {
    aPosY += 55;
  }

  mPlant = mSelectedSeed.Create();
  mPlant->mBoard = nullptr;
  mPlant->mIsOnBoard = false;
  mPlant->PlantInitialize(0, 0, SeedType());
  mPlant->mX = static_cast<int>(aPosX);
  mPlant->mY = static_cast<int>(aPosY);
}

void AlmanacDialog::SetupZombie() {
  mDescriptionScrollbar->mAllowedMouseZone = Rect(484 + PREVIEW_OFFSET_X, 377, 258, ALMANAC_ZOMBIE_MAX_SPACE);
  mDescriptionScrollbar->mBaseColor = Color(152, 149, 188);
  mDescriptionScrollbar->mThumbColor = Color(63, 64, 86);
  mDescriptionScrollbar->SetValue(0.0f);

  ClearPlantsAndZombies();

  mZombie = mSelectedZombie.Create();
  mZombie->mBoard = nullptr;
  mZombie->ZombieInitialize(0, false, nullptr, Zombie::ZOMBIE_WAVE_UI);
  mZombie->mPosX = ALMANAC_ZOMBIE_POSITION_X;
  mZombie->mPosY = ALMANAC_ZOMBIE_POSITION_Y;
  mZombie->mX = static_cast<int>(mZombie->mPosX);
  mZombie->mY = static_cast<int>(mZombie->mPosY);
}

void AlmanacDialog::SetPage(AlmanacPage thePage) {
  mOpenPage = thePage;
  ClearPlantsAndZombies();

  mCloseButton->mX = 676 + (mOpenPage == AlmanacPage::ALMANAC_PAGE_INDEX ? 0 : PREVIEW_OFFSET_X);
  mIndexButton->mX = mOpenPage == AlmanacPage::ALMANAC_PAGE_ZOMBIES ? ZOMBIE_GRID_X : 32;

  if (mOpenPage == AlmanacPage::ALMANAC_PAGE_INDEX) {
    mPlant = std::make_unique<Plants::Sunflower>();
    mPlant->mBoard = nullptr;
    mPlant->mIsOnBoard = false;
    mPlant->PlantInitialize(0, 0, SeedType());
    mPlant->mX = ALMANAC_INDEXPLANT_POSITION_X;
    mPlant->mY = ALMANAC_INDEXPLANT_POSITION_Y;

    mZombie = std::make_unique<Zombies::Normal>();
    mZombie->mBoard = nullptr;
    mZombie->ZombieInitialize(0, false, nullptr, Zombie::ZOMBIE_WAVE_UI);
    mZombie->mPosX = ALMANAC_INDEXZOMBIE_POSITION_X;
    mZombie->mPosY = ALMANAC_INDEXZOMBIE_POSITION_Y;
    mZombie->mX = static_cast<int>(mZombie->mPosX);
    mZombie->mY = static_cast<int>(mZombie->mPosY);

    mIndexButton->mBtnNoDraw = true;
    mPlantButton->mBtnNoDraw = false;
    mZombieButton->mBtnNoDraw = false;
    mDescriptionScrollbar->mVisible = false;
  } else {
    if (mOpenPage == AlmanacPage::ALMANAC_PAGE_PLANTS) {
      SetupPlant();
    } else if (mOpenPage == AlmanacPage::ALMANAC_PAGE_ZOMBIES) {
      SetupZombie();
    } else {
      return;
    }

    mIndexButton->mBtnNoDraw = false;
    mPlantButton->mBtnNoDraw = true;
    mZombieButton->mBtnNoDraw = true;
    mDescriptionScrollbar->mVisible = true;
  }
}

void AlmanacDialog::ShowPlant(SeedType theSeedType) {
  if (!IsPlantType(theSeedType)) {
    theSeedType = SeedType::Of<Plants::Peashooter>();
  }
  mSelectedSeed = theSeedType;
  SetPage(AlmanacPage::ALMANAC_PAGE_PLANTS);
}

void AlmanacDialog::ShowZombie(ZombieType theZombieType) {
  if (!theZombieType) {
    theZombieType = ZombieType::Of<Zombies::Normal>();
  }
  mSelectedZombie = theZombieType;
  SetPage(AlmanacPage::ALMANAC_PAGE_ZOMBIES);
}

void AlmanacDialog::Update() {
  mCloseButton->Update();
  mIndexButton->Update();
  mPlantButton->Update();
  mZombieButton->Update();
  mDescriptionScrollbar->Update();
  if (mPlant) {
    mPlant->Update();
  }
  if (mZombie) {
    mZombie->Update();
  }
  for (const auto &aZombie : mZombiePerfTest) {
    if (aZombie) {
      aZombie->Update();
    }
  }

  int const aMouseX = mApp->mWidgetManager->mLastMouseX;
  int const aMouseY = mApp->mWidgetManager->mLastMouseY;
  ZombieType const aZombieType = ZombieHitTest(aMouseX, aMouseY);
  if (SeedHitTest(aMouseX, aMouseY) != SeedType() || (aZombieType != ZombieType() && ZombieIsShown(aZombieType)) ||
      mCloseButton->IsMouseOver() || mIndexButton->IsMouseOver() || mPlantButton->IsMouseOver() || mZombieButton->IsMouseOver()) {
    mApp->SetCursor(CURSOR_HAND);
  } else {
    mApp->SetCursor(CURSOR_POINTER);
  }

  mApp->mPoolEffect->PoolEffectUpdate();
  MarkDirty();
}

void AlmanacDialog::DrawIndex(Graphics *g) {
  mApp->DrawBackground(g, Sexy::IMAGE_ALMANAC_INDEXBACK);
  TodDrawString(g,
                "[SUBURBAN_ALMANAC_INDEX]",
                BOARD_WIDTH / 2,
                60,
                Sexy::FONT_HOUSEOFTERROR28,
                Color(220, 220, 220),
                DrawStringJustification::DS_ALIGN_CENTER);

  if (mPlant) {
    Graphics aPlantGraphics = Graphics(*g);
    mPlant->BeginDraw(&aPlantGraphics);
    mPlant->Draw(&aPlantGraphics);
  }
  if (mZombie) {
    Graphics aZombieGraphics = Graphics(*g);
    mZombie->BeginDraw(&aZombieGraphics);
    mZombie->mRenderer.Draw(*mZombie, &aZombieGraphics);
  }
}

namespace {
void DrawAdditive(Graphics *g, Image *theImage, int theX, int theY, int theAlpha, float theScale = 1.0f) {
  g->SetDrawMode(Graphics::DRAWMODE_ADDITIVE);
  g->SetColorizeImages(true);
  g->SetColor(Color(255, 255, 255, theAlpha));
  TodDrawImageScaledF(g, theImage, theX, theY, theScale, theScale);
  g->SetColorizeImages(false);
  g->SetDrawMode(Graphics::DRAWMODE_NORMAL);
}

} // namespace

void AlmanacDialog::DrawPlants(Graphics *g) {
  mApp->DrawBackground(g, Sexy::IMAGE_ALMANAC_PLANTBACK);
  TodDrawString(g,
                "[SUBURBAN_ALMANAC_PLANTS]",
                BOARD_WIDTH / 2,
                48,
                Sexy::FONT_HOUSEOFTERROR20,
                Color(213, 159, 43),
                DrawStringJustification::DS_ALIGN_CENTER);

  DrawPlantGrid(g);
  Graphics aPreviewGraphics(*g);
  aPreviewGraphics.Translate(PREVIEW_OFFSET_X, 0);
  DrawPlantPortrait(&aPreviewGraphics);
  DrawPlantCard(&aPreviewGraphics);
}

void AlmanacDialog::DrawPlantGrid(Graphics *g) {
  SeedType const aSeedMouseOn = SeedHitTest(mApp->mWidgetManager->mLastMouseX, mApp->mWidgetManager->mLastMouseY);
  for (SeedType const aSeedType : AllChooserSeeds()) {
    int aPosX = 0;
    int aPosY = 0;
    GetSeedPosition(aSeedType, aPosX, aPosY);
    if (!mApp->SeedTypeAvailable(aSeedType)) {
      continue;
    }

    if (aSeedType == SeedType::Of<Plants::Imitater>()) {
      g->DrawImage(Sexy::IMAGE_ALMANAC_IMITATER, aPosX, aPosY);
      if (aSeedType == aSeedMouseOn) {
        DrawAdditive(g, Sexy::IMAGE_ALMANAC_IMITATER, aPosX, aPosY, 128);
      }
    } else {
      DrawSeedPacket(g, aPosX, aPosY, aSeedType, SeedType(), 0, 255, true, false);
      if (aSeedType == aSeedMouseOn) {
        g->DrawImage(Sexy::IMAGE_SEEDPACKETFLASH, aPosX, aPosY);
      }
    }
  }
}

void AlmanacDialog::DrawPlantPortrait(Graphics *g) {
  if (mSelectedSeed == SeedType::Of<Plants::LilyPad>() || mSelectedSeed == SeedType::Of<Plants::TangleKelp>() ||
      mSelectedSeed == SeedType::Of<Plants::Cattail>() || mSelectedSeed == SeedType::Of<Plants::SeaShroom>()) {
    bool const aNight = mSelectedSeed == SeedType::Of<Plants::SeaShroom>();
    g->DrawImage(aNight ? Sexy::IMAGE_ALMANAC_GROUNDNIGHTPOOL : Sexy::IMAGE_ALMANAC_GROUNDPOOL, 521, 107);

    g->SetClipRect(475, 0, 397, 500);
    g->mTransY -= 145;
    mApp->mPoolEffect->PoolEffectDraw(g, aNight);
    g->mTransY += 145;
    g->ClearClipRect();
  } else {
    Image *aGround = IMAGE_ALMANAC_GROUNDDAY;
    if (Plant::IsNocturnal(mSelectedSeed) || mSelectedSeed == SeedType::Of<Plants::GraveBuster>() ||
        mSelectedSeed == SeedType::Of<Plants::Plantern>()) {
      aGround = IMAGE_ALMANAC_GROUNDNIGHT;
    } else if (mSelectedSeed == SeedType::Of<Plants::FlowerPot>()) {
      aGround = IMAGE_ALMANAC_GROUNDROOF;
    }
    g->DrawImage(aGround, 521, 107);
  }

  if (mPlant) {
    Graphics aPlantGraphics = Graphics(*g);
    mPlant->BeginDraw(&aPlantGraphics);
    mPlant->Draw(&aPlantGraphics);
  }
}

void AlmanacDialog::DrawPlantCard(Graphics *g) {
  g->DrawImage(Sexy::IMAGE_ALMANAC_PLANTCARD, 459, 86);
  const PlantDefinition &aPlantDef = (*mSelectedSeed);
  std::string const aName = Plant::GetNameString(mSelectedSeed, SeedType());

  std::string const aHeaderName = std::format("[{}_DESCRIPTION_HEADER]", aPlantDef.mPlantName);
  std::string const aDescriptionName = std::format("[{}_DESCRIPTION]", aPlantDef.mPlantName);
  TodDrawString(g, aName, 617, 288, Sexy::FONT_DWARVENTODCRAFT18YELLOW, Color::WHITE, DrawStringJustification::DS_ALIGN_CENTER);
  DrawDescription(g, PLANT_DESCRIPTION_AREA, TodStringTranslate(aHeaderName), TodStringTranslate(aDescriptionName), DrawStringJustification::DS_ALIGN_LEFT);

  if (mSelectedSeed != SeedType::Of<Plants::Imitater>()) {
    std::string const aCostStr = TodReplaceString(
        std::format("{{KEYWORD}}{{COST}}:{{STAT}} {}", aPlantDef.mSeedCost), "{COST}", "[COST]");
    TodDrawStringWrapped(
        g, aCostStr, Rect(485, 504, 134, 24), Sexy::FONT_BRIANNETOD12, Color::WHITE, DrawStringJustification::DS_ALIGN_LEFT);

    const char *aWaitTime = "[WAIT_TIME_VERY_LONG]";
    if (aPlantDef.mRefreshTime == 750) {
      aWaitTime = "[WAIT_TIME_SHORT]";
    } else if (aPlantDef.mRefreshTime <= 3000) {
      aWaitTime = "[WAIT_TIME_LONG]";
    }
    std::string aRechargeStr = TodReplaceString("{KEYWORD}{WAIT_TIME}:{STAT} {WAIT_TIME_LENGTH}",
                                                "{WAIT_TIME_LENGTH}", aWaitTime);
    aRechargeStr = TodReplaceString(aRechargeStr, "{WAIT_TIME}", "[WAIT_TIME]");
    TodDrawStringWrapped(
        g, aRechargeStr, Rect(600, 504, 139, 24), Sexy::FONT_BRIANNETOD12, Color(40, 50, 90), DrawStringJustification::DS_ALIGN_RIGHT);
  }

  if (mApp->mPlayerInfo != nullptr) {
    std::string const aPlantedStr = TodReplaceString(
        std::format("{{KEYWORD}}{{PLANTED}}:{{STAT}} {}", FormatStatCount(mApp->mPlayerInfo->GetPlantPlanted(mSelectedSeed))),
        "{PLANTED}", "[ALMANAC_PLANTED]");
    TodDrawStringWrapped(
        g, aPlantedStr, Rect(485, 522, 134, 24), Sexy::FONT_BRIANNETOD12, Color::WHITE, DrawStringJustification::DS_ALIGN_LEFT);

    std::string const aLostStr = TodReplaceString(
        std::format("{{KEYWORD}}{{LOST}}:{{STAT}} {}", FormatStatCount(mApp->mPlayerInfo->GetPlantLost(mSelectedSeed))),
        "{LOST}", "[ALMANAC_LOST]");
    TodDrawStringWrapped(
        g, aLostStr, Rect(600, 522, 139, 24), Sexy::FONT_BRIANNETOD12, Color(40, 50, 90), DrawStringJustification::DS_ALIGN_RIGHT);
  }
}

void AlmanacDialog::DrawDescription(Graphics *g,
                                    const DescriptionArea &theArea,
                                    const std::string &theHeader,
                                    const std::string &theDescription,
                                    DrawStringJustification theJustification) const {
  int const aDistanceHeader = TodDrawStringWrappedHelper(g, theHeader, Rect(theArea.mX, theArea.mY, 258, theArea.mMaxSpace), Sexy::FONT_BRIANNETOD12, Color(40, 50, 90), DrawStringJustification::DS_ALIGN_LEFT, true);
  int const aDescriptionHeight = TodDrawStringWrappedHelper(g, theDescription, Rect(theArea.mX, theArea.mY + aDistanceHeader, 258, theArea.mMaxSpace), Sexy::FONT_BRIANNETOD12, Color(40, 50, 90), theJustification, false);
  int const aVisibleHeight = theArea.mMaxSpace - aDistanceHeader;

  if (aDescriptionHeight + aDistanceHeader < theArea.mMaxSpace) {
    mDescriptionScrollbar->mDisabled = true;
    mDescriptionScrollbar->mVisible = false;
    mDescriptionScrollbar->SetValue(0.0f);
  } else {
    mDescriptionScrollbar->mDisabled = false;
    mDescriptionScrollbar->mVisible = true;
    mDescriptionScrollbar->SetMaxValue(aDescriptionHeight - aVisibleHeight + 70);
  }
  int anOffsetSlider = 0;
  int aMaxWidthOffset = 0;

  if (!mDescriptionScrollbar->mDisabled) {
    aMaxWidthOffset = 15;

    anOffsetSlider = static_cast<int>(mDescriptionScrollbar->GetValue());
    mDescriptionScrollbar->Resize(735 + PREVIEW_OFFSET_X, static_cast<int>(theArea.mScrollbarY + aDistanceHeader), 8,
                                  aVisibleHeight - theArea.mBottomMargin);

    g->SetClipRect(484, theArea.mY + aDistanceHeader, 258, aVisibleHeight - theArea.mBottomMargin);
  }
  TodDrawStringWrapped(g, theDescription, Rect(theArea.mX, theArea.mY + aDistanceHeader - anOffsetSlider, 258 - aMaxWidthOffset, theArea.mMaxSpace), Sexy::FONT_BRIANNETOD12, Color(40, 50, 90), theJustification);
  g->ClearClipRect();
}

void AlmanacDialog::DrawZombies(Graphics *g) {
  mApp->DrawBackground(g, Sexy::IMAGE_ALMANAC_ZOMBIEBACK);
  TodDrawString(g,
                "[SUBURBAN_ALMANAC_ZOMBIES]",
                BOARD_WIDTH / 2,
                54,
                Sexy::FONT_DWARVENTODCRAFT24,
                Color(0, 196, 0),
                DrawStringJustification::DS_ALIGN_CENTER);

  DrawZombieGrid(g);
  Graphics aPreviewGraphics(*g);
  aPreviewGraphics.Translate(PREVIEW_OFFSET_X, 0);
  DrawZombiePortrait(&aPreviewGraphics);
  DrawZombieCard(&aPreviewGraphics);
}

void AlmanacDialog::DrawZombieGrid(Graphics *g) {
  ZombieType const aZombieMouseOn = ZombieHitTest(mApp->mWidgetManager->mLastMouseX, mApp->mWidgetManager->mLastMouseY);
  for (int i = 0; i < static_cast<int>(ALMANAC_ZOMBIES.size()); ++i) {
    ZombieType const aZombieType = ALMANAC_ZOMBIES[i];
    const Rect aTile = GetZombieTile(i);

    if (ZombieIsShown(aZombieType)) {
      DrawZombieWindow(g, aZombieType, aTile.mX, aTile.mY, aZombieType == aZombieMouseOn);
    } else {
      TodDrawImageScaledF(g, Sexy::IMAGE_ALMANAC_ZOMBIEBLANK, aTile.mX, aTile.mY, ZOMBIE_TILE_SCALE, ZOMBIE_TILE_SCALE);
    }
  }
}

void AlmanacDialog::DrawZombieWindow(Graphics *g, ZombieType theZombieType, int theX, int theY, bool theIsMouseOn) {
  TodDrawImageScaledF(g, Sexy::IMAGE_ALMANAC_ZOMBIEWINDOW, theX, theY, ZOMBIE_TILE_SCALE, ZOMBIE_TILE_SCALE);
  if (theIsMouseOn) {
    DrawAdditive(g, Sexy::IMAGE_ALMANAC_ZOMBIEWINDOW, theX, theY, 48, ZOMBIE_TILE_SCALE);
  }

  Graphics aZombieGraphics = Graphics(*g);
  aZombieGraphics.SetClipRect(theX + 2, theY + 2, ZOMBIE_TILE_SIZE - 4, ZOMBIE_TILE_SIZE - 4);
  const auto &[aWindowX, aWindowY] = theZombieType->mAlmanacWindowOffset;
  aZombieGraphics.TranslateF(theX + (1 + aWindowX) * ZOMBIE_TILE_SCALE, theY + (aWindowY - 6) * ZOMBIE_TILE_SCALE);
  aZombieGraphics.mScaleX = 0.5f * ZOMBIE_TILE_SCALE;
  aZombieGraphics.mScaleY = 0.5f * ZOMBIE_TILE_SCALE;
  if (ZombieHasSilhouette(theZombieType)) {
    aZombieGraphics.SetColor(Color(0, 0, 0, 40));
    aZombieGraphics.SetColorizeImages(true);
  }
  const char *anIconTrack = theZombieType->mAlmanacIconTrack ? theZombieType->mAlmanacIconTrack : theZombieType->mIconTrack;
  mApp->mReanimatorCache->DrawCachedZombie(&aZombieGraphics, 0, 0, theZombieType, anIconTrack);
  aZombieGraphics.SetColorizeImages(false);

  TodDrawImageScaledF(g, Sexy::IMAGE_ALMANAC_ZOMBIEWINDOW2, theX, theY, ZOMBIE_TILE_SCALE, ZOMBIE_TILE_SCALE);
  if (theIsMouseOn) {
    DrawAdditive(g, Sexy::IMAGE_ALMANAC_ZOMBIEWINDOW2, theX, theY, 48, ZOMBIE_TILE_SCALE);
  }
}

void AlmanacDialog::DrawZombiePortrait(Graphics *g) {
  g->DrawImage(mZombie->Is<Zombies::Zamboni>() ||
                       mZombie->Is<Zombies::Bobsled>()
                   ? Sexy::IMAGE_ALMANAC_GROUNDICE
                   : Sexy::IMAGE_ALMANAC_GROUNDDAY,
               518,
               110);
  if (mZombie && !ZombieHasSilhouette(mZombie->GetType())) {
    Graphics aZombieGraphics = Graphics(*g);
    mZombie->BeginDraw(&aZombieGraphics);
    aZombieGraphics.SetClipRect(-42, -51, 197, 187);
    const auto &[aPortraitX, aPortraitY] = mZombie->GetDefinition().mAlmanacPortraitOffset;
    aZombieGraphics.TranslateF(aPortraitX, aPortraitY);
    if (!mZombie->Is<Zombies::Bungee>() && !mZombie->Is<Zombies::Boss>() &&
        !mZombie->Is<Zombies::Zamboni>() && !mZombie->Is<Zombies::Catapult>()) {
      Graphics aShadowGraphics(aZombieGraphics);
      ZombieRenderer::DrawShadow(*mZombie, &aShadowGraphics);
    }
    mZombie->mRenderer.Draw(*mZombie, &aZombieGraphics);
  }
}

void AlmanacDialog::DrawZombieCard(Graphics *g) {
  g->DrawImage(Sexy::IMAGE_ALMANAC_ZOMBIECARD, 455, 78);

  const ZombieDefinition &aZombieDef = (*mSelectedZombie);
  std::string const aName = ZombieHasSilhouette(mSelectedZombie) ? "???" : std::format("[{}]", aZombieDef.mZombieName);
  TodDrawString(
      g, aName, 613, 362, Sexy::FONT_DWARVENTODCRAFT18GREENINSET, Color(190, 255, 235, 255), DrawStringJustification::DS_ALIGN_CENTER);

  bool const aHasDescription = ZombieHasDescription(mSelectedZombie);
  bool const aShowKilled = aHasDescription && mApp->mPlayerInfo != nullptr;
  std::string aDescription;
  std::string aHeaderName;
  DrawStringJustification aAlign = DrawStringJustification::DS_ALIGN_CENTER_VERTICAL_MIDDLE;
  if (aHasDescription) {
    aDescription = TodStringTranslate(std::format("[{}_DESCRIPTION]", aZombieDef.mZombieName));
    aHeaderName = TodStringTranslate(std::format("[{}_DESCRIPTION_HEADER]", aZombieDef.mZombieName));
    aAlign = DrawStringJustification::DS_ALIGN_LEFT;
  } else {
    aDescription = "[NOT_ENCOUNTERED_YET]";
  }
  for (TodStringListFormat &aFormat : gLawnStringFormats) {
    if (TestBit(aFormat.mFormatFlags, TodStringFormatFlag::TOD_FORMAT_HIDE_UNTIL_MAGNETSHROOM)) {
      if (mApp->HasSeedType(SeedType::Of<Plants::MagnetShroom>())) {
        aFormat.mNewColor.mAlpha = 255;
        aFormat.mLineSpacingOffset = 0;
      } else {
        aFormat.mNewColor.mAlpha = 0;
        aFormat.mLineSpacingOffset = -17;
      }
    }
  }

  DescriptionArea aDescriptionArea = ZOMBIE_DESCRIPTION_AREA;
  if (!aShowKilled) {
    aDescriptionArea.mMaxSpace = ALMANAC_ZOMBIE_MAX_SPACE;
    aDescriptionArea.mBottomMargin = 0;
  }
  DrawDescription(g, aDescriptionArea, aHeaderName, aDescription, aAlign);

  if (aShowKilled) {
    std::string const aKilledStr = TodReplaceString(
        std::format("{{KEYWORD}}{{KILLED}}:{{STAT}} {}", FormatStatCount(mApp->mPlayerInfo->GetZombieKills(mSelectedZombie))),
        "{KILLED}", "[ALMANAC_ZOMBIE_KILLED]");
    TodDrawStringWrapped(
        g, aKilledStr, Rect(484, 520, 258, 24), Sexy::FONT_BRIANNETOD12, Color::WHITE, DrawStringJustification::DS_ALIGN_LEFT);
  }
}

void AlmanacDialog::Draw(Graphics *g) {
  switch (mOpenPage) {
  case AlmanacPage::ALMANAC_PAGE_INDEX:
    DrawIndex(g);
    break;
  case AlmanacPage::ALMANAC_PAGE_PLANTS:
    DrawPlants(g);
    break;
  case AlmanacPage::ALMANAC_PAGE_ZOMBIES:
    DrawZombies(g);
    break;
  }

  for (const auto &aZombie : mZombiePerfTest) {
    if (aZombie) {
      Graphics aTestGraphics = Graphics(*g);
      aZombie->mRenderer.Draw(*aZombie, &aTestGraphics);
    }
  }

  mCloseButton->Draw(g);
  mIndexButton->Draw(g);
  mPlantButton->Draw(g);
  mZombieButton->Draw(g);
  g->Translate(mDescriptionScrollbar->mX, mDescriptionScrollbar->mY);
  mDescriptionScrollbar->Draw(g);
  g->Translate(-mDescriptionScrollbar->mX, -mDescriptionScrollbar->mY);
}

void AlmanacDialog::GetSeedPosition(SeedType theSeedType, int &x, int &y) {
  if (theSeedType == SeedType::Of<Plants::Imitater>()) {
    x = 20, y = 23;
  } else {
    x = theSeedType.GetIndex() % 8 * 52 + 26;
    y = theSeedType.GetIndex() / 8 * 78 + 92;
  }
}

SeedType AlmanacDialog::SeedHitTest(int x, int y) {
  if (mMouseVisible && mOpenPage == AlmanacPage::ALMANAC_PAGE_PLANTS) {
    for (SeedType aSeedType : AllChooserSeeds()) {
      if (mApp->SeedTypeAvailable(aSeedType)) {
        int aSeedX = 0;
        int aSeedY = 0;
        GetSeedPosition(aSeedType, aSeedX, aSeedY);
        Rect const aSeedRect = aSeedType == SeedType::Of<Plants::Imitater>()
                                   ? Rect(aSeedX, aSeedY, 34, 46)
                                   : Rect(aSeedX, aSeedY, SEED_PACKET_WIDTH, SEED_PACKET_HEIGHT);
        if (aSeedRect.Contains(x, y)) {
          return aSeedType;
        }
      }
    }
  }
  return {};
}

bool AlmanacDialog::ZombieHasSilhouette(ZombieType theZombieType) {
  if (theZombieType != ZombieType::Of<Zombies::Yeti>() || mApp->CanSpawnYetis()) {
    return false;
  }

  return mApp->HasFinishedAdventure() ||
         HasMetZombie(theZombieType, mApp->mPlayerInfo->GetLevel() - 1);
}

bool AlmanacDialog::ZombieIsShown(ZombieType theZombieType) {
  if (!theZombieType) {
    return false;
  }

  if (theZombieType == ZombieType::Of<Zombies::Yeti>()) {
    return mApp->CanSpawnYetis() || ZombieHasSilhouette(ZombieType::Of<Zombies::Yeti>());
  }

  if (mApp->HasFinishedAdventure()) {
    return true;
  }

  int const aLevel = mApp->mPlayerInfo->GetLevel();
  const std::optional<int> aStart = GetFirstLevelWithZombie(theZombieType);
  if (!aStart) {
    return gZombieDefeated[theZombieType];
  }
  return *aStart < aLevel ||
         (*aStart == aLevel && (!BoardWaves::IsZombieTypeSpawnedOnly(theZombieType) || gZombieDefeated[theZombieType]));
}

bool AlmanacDialog::ZombieHasDescription(ZombieType theZombieType) {
  if (!theZombieType) {
    return false;
  }

  int const aLevel = mApp->mPlayerInfo->GetLevel();
  const std::optional<int> aStart = GetFirstLevelWithZombie(theZombieType);

  if (theZombieType == ZombieType::Of<Zombies::Yeti>()) {
    if (!mApp->CanSpawnYetis()) {
      return false;
    }
    if (mApp->mPlayerInfo->mFinishedAdventure >= 2) {
      return true;
    }
  } else if (mApp->HasFinishedAdventure()) {
    return true;
  }

  if (!aStart) {
    return gZombieDefeated[theZombieType];
  }
  return *aStart < aLevel || (*aStart == aLevel && gZombieDefeated[theZombieType]);
}

ZombieType AlmanacDialog::ZombieHitTest(int x, int y) {
  if (mMouseVisible && mOpenPage == AlmanacPage::ALMANAC_PAGE_ZOMBIES) {
    for (int i = 0; i < static_cast<int>(ALMANAC_ZOMBIES.size()); ++i) {
      if (GetZombieTile(i).Contains(x, y)) {
        return ALMANAC_ZOMBIES[i];
      }
    }
  }
  return {};
}

void AlmanacDialog::MouseUp(int x, int y, int theClickCount) {
  if (mPlantButton->IsMouseOver()) {
    SetPage(AlmanacPage::ALMANAC_PAGE_PLANTS);
  } else if (mZombieButton->IsMouseOver()) {
    SetPage(AlmanacPage::ALMANAC_PAGE_ZOMBIES);
  } else if (mCloseButton->IsMouseOver()) {
    mApp->KillAlmanacDialog();
  } else if (mIndexButton->IsMouseOver()) {
    SetPage(AlmanacPage::ALMANAC_PAGE_INDEX);
  }
  mDescriptionScrollbar->MouseUp(x - mDescriptionScrollbar->mX, y - mDescriptionScrollbar->mY, theClickCount);
}

void AlmanacDialog::MouseDown(int x, int y, int theClickCount) {
  if (mPlantButton->IsMouseOver() || mCloseButton->IsMouseOver() || mIndexButton->IsMouseOver()) {
    mApp->PlaySample(Sexy::SOUND_TAP);
  }
  if (mZombieButton->IsMouseOver()) {
    mApp->PlaySample(Sexy::SOUND_GRAVEBUTTON);
  }

  mDescriptionScrollbar->MouseDown(x - mDescriptionScrollbar->mX, y - mDescriptionScrollbar->mY, theClickCount);

  SeedType const aSeedType = SeedHitTest(x, y);
  if (aSeedType != SeedType() && aSeedType != mSelectedSeed) {
    mSelectedSeed = aSeedType;
    SetupPlant();
    mApp->PlaySample(Sexy::SOUND_TAP);
  }
  ZombieType const aZombieType = ZombieHitTest(x, y);
  if (aZombieType != ZombieType() && aZombieType != mSelectedZombie && ZombieIsShown(aZombieType)) {
    mSelectedZombie = aZombieType;
    SetupZombie();
    mApp->PlaySample(Sexy::SOUND_TAP);
  }
}

void AlmanacDialog::MouseWheel(int theDelta) {
  mDescriptionScrollbar->MouseWheel(theDelta);
}

void AlmanacInitForPlayer() {
  gZombieDefeated.fill(false);
}

void AlmanacPlayerDefeatedZombie(ZombieType theZombieType) {
  if (!theZombieType) {
    return;
  }
  gZombieDefeated[theZombieType] = true;
}
