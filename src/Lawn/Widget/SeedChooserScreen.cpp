#include "Widget/SeedChooserScreen.hpp"

#include <algorithm>
#include <array>
#include <memory>
#include <ranges>
#include <span>
#include <string>
#include <utility>

#include "Common/ConstEnums.hpp"
#include "Common/GameConstants.hpp"
#include "Common/ObjectType.hpp"
#include "Common/Resources.hpp"
#include "Gameplay/Board.hpp"
#include "Gameplay/BoardWaves.hpp"
#include "Gameplay/Cutscene.hpp"
#include "Gameplay/GameModes.hpp"
#include "Gameplay/ToolTipWidget.hpp"
#include "LawnApp.hpp"
#include "Objects/Plant.hpp"
#include "Objects/PlantType.hpp"
#include "Objects/Plants/AllPlants.hpp"
#include "Objects/SeedPacket.hpp"
#include "Objects/ZombieType.hpp"
#include "Objects/Zombies/AllZombies.hpp"
#include "Save/PlayerInfo.hpp"
#include "SexyAppFramework/Color.hpp"
#include "SexyAppFramework/Common.hpp"
#include "SexyAppFramework/Debug.hpp"
#include "SexyAppFramework/Dialog.hpp"
#include "SexyAppFramework/EnumUtils.hpp"
#include "SexyAppFramework/KeyCodes.hpp"
#include "SexyAppFramework/MTRand.hpp"
#include "SexyAppFramework/Rect.hpp"
#include "SexyAppFramework/SexyAppBase.hpp"
#include "SexyAppFramework/WidgetManager.hpp"
#include "System/Music.hpp"
#include "TodLib/TodCommon.hpp"
#include "TodLib/TodStringFile.hpp"
#include "Widget/AlmanacDialog.hpp"
#include "Widget/GameButton.hpp"
#include "Widget/ImitaterDialog.hpp"
#include "Widget/StoreScreen.hpp"

using namespace Sexy;

SeedChooserScreen::SeedChooserScreen(LawnApp *theApp) : mApp(theApp), mBoard(theApp->mBoard) {
  mClip = false;
  mMouseInsets = mApp->GetSideInsets();
  mToolTip = std::make_unique<ToolTipWidget>();

  CreateStartButton();
  CreateMenuButton();
  CreateRandomButton();

  mViewLawnButton = MakeSmallButton(SEED_CHOOSER_SCREEN_VIEW_LAWN, "[VIEW_LAWN]", 22, 561);
  mAlmanacButton = MakeSmallButton(SEED_CHOOSER_SCREEN_ALMANAC, "[ALMANAC_BUTTON]", 560, 572);
  mStoreButton = MakeSmallButton(SEED_CHOOSER_SCREEN_STORE, "[SHOP_BUTTON]", 680, 572);
  mLastPickButton = MakeSmallButton(SEED_CHOOSER_SCREEN_LAST_PICK, "[LAST_PICK_BUTTON]", 327, 553);
  CreateImitaterButton();

  if (!mBoard->mCutScene->IsSurvivalRepick()) {
    mViewLawnButton->Hide();
  }
  if (!mApp->CanShowAlmanac()) {
    mAlmanacButton->Hide();
  }
  if (!mApp->CanShowStore()) {
    mStoreButton->Hide();
  }
  if (mApp->mPlayerInfo->mLastChosenSeeds.empty()) {
    mLastPickButton->Hide();
  }

  InitChosenSeeds();
  if (mBoard->mCutScene->IsSurvivalRepick()) {
    RestoreSurvivalSeeds();
  }
  if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_SEEING_STARS) {
    PlaceStarfruitInBank();
  }
  if (mApp->IsAdventureMode() && !mApp->IsFirstTimeAdventureMode()) {
    CrazyDavePickSeeds();
  }
  UpdateImitaterButton();
}

void SeedChooserScreen::CreateStartButton() {
  mStartButton = std::make_unique<GameButton>(SEED_CHOOSER_SCREEN_START);
  mStartButton->SetLabel("[LETS_ROCK_BUTTON]");
  mStartButton->mButtonImage = Sexy::IMAGE_SEEDCHOOSER_BUTTON;
  mStartButton->mOverImage = nullptr;
  mStartButton->mDownImage = nullptr;
  mStartButton->mDisabledImage = Sexy::IMAGE_SEEDCHOOSER_BUTTON_DISABLED;
  mStartButton->mOverOverlayImage = Sexy::IMAGE_SEEDCHOOSER_BUTTON_GLOW;
  mStartButton->SetFont(Sexy::FONT_DWARVENTODCRAFT18YELLOW);
  mStartButton->mColors[ButtonWidget::COLOR_LABEL] = Color::WHITE;
  mStartButton->mColors[ButtonWidget::COLOR_LABEL_HILITE] = Color::WHITE;
  mStartButton->Resize(154, 545, 156, 42);
  mStartButton->mTextOffsetY = -1;
  EnableStartButton(false);
}

void SeedChooserScreen::CreateMenuButton() {
  mMenuButton = std::make_unique<GameButton>(SEED_CHOOSER_SCREEN_MENU);
  mMenuButton->SetLabel("[MENU_BUTTON]");
  mMenuButton->Resize(681, MENU_BUTTON_Y, 117, 46);
  mMenuButton->mDrawStoneButton = true;
}

void SeedChooserScreen::CreateRandomButton() {
  mRandomButton = MakeSmallButton(SEED_CHOOSER_SCREEN_RANDOM, "[DEBUG_PLAY_BUTTON]", 680, 543);
  if (!mApp->mTodCheatKeys) {
    mRandomButton->Hide();
  }
}

void SeedChooserScreen::CreateImitaterButton() {
  mImitaterButton = std::make_unique<GameButton>(SEED_CHOOSER_SCREEN_IMITATER);
  mImitaterButton->mButtonImage = Sexy::IMAGE_IMITATERSEED;
  mImitaterButton->mOverImage = Sexy::IMAGE_IMITATERSEED;
  mImitaterButton->mDownImage = Sexy::IMAGE_IMITATERSEED;
  mImitaterButton->mDisabledImage = Sexy::IMAGE_IMITATERSEEDDISABLED;
  mImitaterButton->Resize(464, 515, Sexy::IMAGE_IMITATERSEED->mWidth, Sexy::IMAGE_IMITATERSEED->mHeight);
  mImitaterButton->mParentWidget = this;
}

std::unique_ptr<GameButton> SeedChooserScreen::MakeSmallButton(int theId, const std::string &theLabel, int theX, int theY) {
  Color const aBtnColor = Color(42, 42, 90);
  Image *aBtnImage = Sexy::IMAGE_SEEDCHOOSER_BUTTON2;
  Image *aOverImage = Sexy::IMAGE_SEEDCHOOSER_BUTTON2_GLOW;
  int const aImageWidth = aBtnImage->GetWidth();
  int const aImageHeight = aOverImage->GetHeight();

  std::unique_ptr<GameButton> aButton = std::make_unique<GameButton>(theId);
  aButton->SetLabel(theLabel);
  aButton->mButtonImage = aBtnImage;
  aButton->mOverImage = aOverImage;
  aButton->mDownImage = nullptr;
  aButton->SetFont(Sexy::FONT_BRIANNETOD12);
  aButton->mColors[0] = aBtnColor;
  aButton->mColors[1] = aBtnColor;
  aButton->Resize(theX, theY, aImageWidth, aImageHeight);
  aButton->mParentWidget = this;
  aButton->mTextOffsetY = -1;
  return aButton;
}

void SeedChooserScreen::InitChosenSeeds() {
  DebugAssert([&] { return mApp->GetSeedsAvailable() < NUM_PLANT_TYPES; });
  for (SeedType const aSeedType : AllChooserSeeds()) {
    ChosenSeed &aChosenSeed = mChosenSeeds[aSeedType];
    aChosenSeed.mSeedType = aSeedType;
    GetSeedPositionInChooser(aSeedType.GetIndex(), aChosenSeed.mX, aChosenSeed.mY);
    aChosenSeed.mStartX = aChosenSeed.mX;
    aChosenSeed.mStartY = aChosenSeed.mY;
    aChosenSeed.mEndX = aChosenSeed.mX;
    aChosenSeed.mEndY = aChosenSeed.mY;
    aChosenSeed.mSeedState = aSeedType == SeedType::Of<Plants::Imitater>() ? ChosenSeedState::SEED_PACKET_HIDDEN : ChosenSeedState::SEED_IN_CHOOSER;
  }
}

// Seeds that were recharging when the previous stage ended still are
void SeedChooserScreen::RestoreSurvivalSeeds() {
  const int aNumPackets = ClampInt(mBoard->mSeedBank->mNumPackets, 0, SEEDBANK_MAX);
  for (int anIdx = 0; anIdx < aNumPackets; anIdx++) {
    SeedPacket const *aSeedPacket = &mBoard->mSeedBank->mSeedPackets[anIdx];
    if (!IsChooserSeed(aSeedPacket->mPacketType)) {
      continue;
    }
    ChosenSeed &aChosenSeed = mChosenSeeds[aSeedPacket->mPacketType];
    aChosenSeed.mRefreshing = aSeedPacket->mRefreshing;
    aChosenSeed.mRefreshCounter = aSeedPacket->mRefreshCounter;
  }
  mBoard->mSeedBank->mNumPackets = 0;
}

void SeedChooserScreen::PlaceStarfruitInBank() {
  ChosenSeed &aStarFruit = mChosenSeeds[SeedType::Of<Plants::Starfruit>()];
  int const aX = mBoard->GetSeedPacketPositionX(0);
  aStarFruit.mX = aX, aStarFruit.mY = 8;
  aStarFruit.mStartX = aX, aStarFruit.mStartY = 8;
  aStarFruit.mEndX = aX, aStarFruit.mEndY = 8;
  aStarFruit.mSeedState = ChosenSeedState::SEED_IN_BANK;
  aStarFruit.mSeedIndexInBank = 0;
  mSeedsInBank++;
}

SeedType SeedChooserScreen::PickFromWeightedArrayUsingSpecialRandSeed(std::span<const TodWeightedItem<SeedType>> theArray,
                                                                      MTRand &theLevelRNG) {
  int aTotalWeight = 0;
  for (const TodWeightedItem<SeedType> &anItem : theArray) {
    aTotalWeight += anItem.mWeight;
  }
  DebugAssert([&] { return aTotalWeight > 0; });
  if (aTotalWeight <= 0) {
    return {};
  }

  const int aRndResult = theLevelRNG.Next(aTotalWeight);
  int aWeight = 0;
  for (const TodWeightedItem<SeedType> &anItem : theArray) {
    aWeight += anItem.mWeight;
    if (aWeight > aRndResult) {
      return anItem.mItem;
    }
  }
  DebugAssert([&] { return false; });
  return SeedType::Of<Plants::Peashooter>();
}

void SeedChooserScreen::CrazyDavePickSeeds() {
  TypeArray<Plant, TodWeightedItem<SeedType>> aSeedArray;
  for (SeedType const aSeedType : AllChooserSeeds()) {
    aSeedArray[aSeedType].mItem = aSeedType;
    if ((aSeedType == SeedType::Of<Plants::GatlingPea>() && (mApp->mPlayerInfo->mPurchases[StoreItem::STORE_ITEM_PLANT_GATLINGPEA] == 0)) ||
        !mApp->SeedTypeAvailable(aSeedType) || SeedNotAllowedToPick(aSeedType) || Plant::IsUpgrade(aSeedType) ||
        aSeedType == SeedType::Of<Plants::Imitater>() || aSeedType == SeedType::Of<Plants::UmbrellaLeaf>() || aSeedType == SeedType::Of<Plants::Blover>()) {
      aSeedArray[aSeedType].mWeight = 0;
    } else {
      aSeedArray[aSeedType].mWeight = 1;
    }
  }
  if (mBoard->mWaves.mZombieAllowed[ZombieType::Of<Zombies::Bungee>()] || mBoard->mWaves.mZombieAllowed[ZombieType::Of<Zombies::Catapult>()]) {
    aSeedArray[SeedType::Of<Plants::UmbrellaLeaf>()].mWeight = 1;
  }
  if (mBoard->mWaves.mZombieAllowed[ZombieType::Of<Zombies::Balloon>()] || mBoard->mScenery.StageHasFog()) {
    aSeedArray[SeedType::Of<Plants::Blover>()].mWeight = 1;
  }
  if (mBoard->mScenery.StageHasRoof()) {
    aSeedArray[SeedType::Of<Plants::Torchwood>()].mWeight = 0;
  }

  auto aLevelRNG = MTRand(mBoard->GetLevelRandSeed());
  for (int i = 0; i < 3; i++) {
    SeedType const aPickedSeed =
        PickFromWeightedArrayUsingSpecialRandSeed(std::span(aSeedArray).first(NUM_CHOOSER_SEEDS), aLevelRNG);
    if (!IsChooserSeed(aPickedSeed)) {
      break;
    }
    aSeedArray[aPickedSeed].mWeight = 0;
    ChosenSeed &aChosenSeed = mChosenSeeds[aPickedSeed];

    int const aPosX = mBoard->GetSeedPacketPositionX(i);
    aChosenSeed.mX = aPosX;
    aChosenSeed.mY = 8;
    aChosenSeed.mStartX = aPosX;
    aChosenSeed.mStartY = 8;
    aChosenSeed.mEndX = aPosX;
    aChosenSeed.mEndY = 8;
    aChosenSeed.mSeedState = ChosenSeedState::SEED_IN_BANK;
    aChosenSeed.mSeedIndexInBank = i;
    aChosenSeed.mCrazyDavePicked = true;
    mSeedsInBank++;
  }
}

bool SeedChooserScreen::Has7Rows() const {
  if (mApp->HasFinishedAdventure() || (mApp->mPlayerInfo->mPurchases[StoreItem::STORE_ITEM_PLANT_GATLINGPEA] != 0)) {
    return true;
  }
  return std::ranges::any_of(
      SeedType::Range(SeedType::Of<Plants::TwinSunflower>(), SeedType::Of<Plants::CobCannon>()),
      [this](SeedType theSeedType) {
        return theSeedType != SeedType::Of<Plants::Spikerock>() && mApp->SeedTypeAvailable(theSeedType);
      });
}

void SeedChooserScreen::GetSeedPositionInChooser(int theIndex, int &x, int &y) const {
  if (theIndex == SeedType::Of<Plants::Imitater>().GetIndex()) {
    x = mImitaterButton->mX;
    y = mImitaterButton->mY;
  } else {
    int const aRow = theIndex / 8;
    int const aCol = theIndex % 8;

    x = aCol * 53 + 22;
    if (Has7Rows()) {
      y = aRow * 70 + 123;
    } else {
      y = aRow * 73 + 128;
    }
  }
}

void SeedChooserScreen::GetSeedPositionInBank(int theIndex, int &x, int &y) {
  x = mBoard->mSeedBank->mX - mX + mBoard->GetSeedPacketPositionX(theIndex);
  y = mBoard->mSeedBank->mY - mY + 8;
}

SeedChooserScreen::~SeedChooserScreen() = default;

unsigned int SeedChooserScreen::SeedNotRecommendedToPick(SeedType theSeedType) const {
  unsigned int aRecFlags = mBoard->SeedNotRecommendedForLevel(theSeedType);
  if (TestBit(aRecFlags, NotRecommend::NOT_RECOMMENDED_NOCTURNAL) && PickedPlantType(SeedType::Of<Plants::CoffeeBean>())) {
    SetBit(aRecFlags, NotRecommend::NOT_RECOMMENDED_NOCTURNAL, false);
  }
  return aRecFlags;
}

bool SeedChooserScreen::SeedNotAllowedToPick(SeedType theSeedType) const {
  return mApp->HasTrait(GameModeTraits::NO_SUN_PLANTS) &&
         (theSeedType == SeedType::Of<Plants::Sunflower>() || theSeedType == SeedType::Of<Plants::SunShroom>() || theSeedType == SeedType::Of<Plants::TwinSunflower>() ||
          theSeedType == SeedType::Of<Plants::SeaShroom>() || theSeedType == SeedType::Of<Plants::PuffShroom>());
}

void SeedChooserScreen::Draw(Graphics *g) {
  if (mApp->GetDialog(StoreScreen::KEY) || mApp->GetDialog(AlmanacDialog::KEY)) {
    return;
  }

  if (!mBoard->ChooseSeedsOnCurrentLevel() || (mBoard->mCutScene && mBoard->mCutScene->IsBeforePreloading())) {
    return;
  }

  g->DrawImage(Sexy::IMAGE_SEEDCHOOSER_BACKGROUND, 0, 87);
  if (mApp->SeedTypeAvailable(SeedType::Of<Plants::Imitater>())) {
    g->DrawImage(Sexy::IMAGE_SEEDCHOOSER_IMITATERADDON, 459, 503);
  }
  TodDrawString(g, "[CHOOSE_YOUR_PLANTS]", 229, 110, Sexy::FONT_DWARVENTODCRAFT18YELLOW, Color::WHITE,
                DrawStringJustification::DS_ALIGN_CENTER);

  int const aNumSeeds = Has7Rows() ? 48 : 40;
  for (SeedType const aSeedShadow : SeedType::All() | std::views::take(aNumSeeds)) {
    int x = 0;
    int y = 0;
    GetSeedPositionInChooser(aSeedShadow.GetIndex(), x, y);
    if (aSeedShadow == SeedType::Of<Plants::Imitater>()) {
      continue;
    }

    if (mApp->SeedTypeAvailable(aSeedShadow)) {
      ChosenSeed const &aChosenSeed = mChosenSeeds[aSeedShadow];
      if (aChosenSeed.mSeedState != ChosenSeedState::SEED_IN_CHOOSER) {
        DrawSeedPacket(g, x, y, aSeedShadow, SeedType(), 0, 55, true, false);
      }
    } else {
      g->DrawImage(Sexy::IMAGE_SEEDPACKETSILHOUETTE, x, y);
    }
  }

  int const aNumSeedsInBank = mBoard->mSeedBank->mNumPackets;
  for (int anIndex = 0; anIndex < aNumSeedsInBank; anIndex++) {
    if (FindSeedInBank(anIndex) == SeedType()) {
      int x = 0;
      int y = 0;
      GetSeedPositionInBank(anIndex, x, y);
      g->DrawImage(Sexy::IMAGE_SEEDPACKETSILHOUETTE, x, y);
    }
  }

  for (SeedType const aSeedType : AllChooserSeeds()) {
    ChosenSeed const &aChosenSeed = mChosenSeeds[aSeedType];
    ChosenSeedState const aSeedState = aChosenSeed.mSeedState;
    if (mApp->SeedTypeAvailable(aSeedType) && aSeedState != ChosenSeedState::SEED_FLYING_TO_BANK &&
        aSeedState != ChosenSeedState::SEED_FLYING_TO_CHOOSER && aSeedState != ChosenSeedState::SEED_PACKET_HIDDEN &&
        (aSeedState == ChosenSeedState::SEED_IN_CHOOSER || mBoard->mCutScene->mSeedChoosing)) {
      bool aGrayed = false;
      if (((SeedNotRecommendedToPick(aSeedType) != 0u) || SeedNotAllowedToPick(aSeedType)) &&
          aSeedState == ChosenSeedState::SEED_IN_CHOOSER) {
        aGrayed = true;
      }

      int aPosX = aChosenSeed.mX;
      int aPosY = aChosenSeed.mY;
      if (aSeedState == ChosenSeedState::SEED_IN_BANK) {
        aPosX -= mX;
        aPosY -= mY;
      }
      DrawSeedPacket(g, aPosX, aPosY, aChosenSeed.mSeedType, aChosenSeed.mImitaterType, 0, aGrayed ? 115 : 255,
                     true, false);
    }
  }

  mImitaterButton->Draw(g);
  for (SeedType const aSeedType : AllChooserSeeds()) {
    ChosenSeed const &aChosenSeed = mChosenSeeds[aSeedType];
    ChosenSeedState const aSeedState = aChosenSeed.mSeedState;
    if (mApp->SeedTypeAvailable(aSeedType) &&
        (aSeedState == ChosenSeedState::SEED_FLYING_TO_BANK || aSeedState == ChosenSeedState::SEED_FLYING_TO_CHOOSER)) {
      DrawSeedPacket(g, aChosenSeed.mX, aChosenSeed.mY, aChosenSeed.mSeedType, aChosenSeed.mImitaterType, 0, 255,
                     true, false);
    }
  }

  mStartButton->Draw(g);
  mRandomButton->Draw(g);
  mLastPickButton->Draw(g);
  mViewLawnButton->Draw(g);
  mAlmanacButton->Draw(g);
  mStoreButton->Draw(g);
  Graphics aBoardFrameG = Graphics(*g);
  aBoardFrameG.mTransX -= mX;
  aBoardFrameG.mTransY -= mY;
  mMenuButton->Draw(&aBoardFrameG);
  mToolTip->Draw(g);
}

void SeedChooserScreen::UpdateViewLawn() {
  if (mChooseState != SeedChooserState::CHOOSE_VIEW_LAWN) {
    return;
  }
  mViewLawnTime++;
  if (mViewLawnTime == 100) {
    mBoard->mTutorial.DisplayAdviceAgain("[CLICK_TO_CONTINUE]", MessageStyle::MESSAGE_STYLE_HINT_STAY, AdviceType::ADVICE_CLICK_TO_CONTINUE);
  } else if (mViewLawnTime == 251) {
    mViewLawnTime = 250;
  }

  int const aBoardX = mBoard->GetStreetCameraX();
  int const aSeedChooserY = SEED_CHOOSER_OFFSET_Y - Sexy::IMAGE_SEEDCHOOSER_BACKGROUND->mHeight;
  if (mViewLawnTime <= 100) {
    mBoard->Move(TodAnimateCurve(0, 100, mViewLawnTime, aBoardX, 0, TodCurves::CURVE_EASE_IN_OUT), 0);
    Move(0, TodAnimateCurve(0, 40, mViewLawnTime, aSeedChooserY, SEED_CHOOSER_OFFSET_Y, TodCurves::CURVE_EASE_IN_OUT));
  } else if (mViewLawnTime <= 250) {
    mBoard->Move(0, 0);
    Move(0, SEED_CHOOSER_OFFSET_Y);
  } else if (mViewLawnTime <= 350) {
    mBoard->mTutorial.ClearAdvice(AdviceType::ADVICE_CLICK_TO_CONTINUE);
    mBoard->Move(TodAnimateCurve(250, 350, mViewLawnTime, 0, aBoardX, TodCurves::CURVE_EASE_IN_OUT), 0);
    Move(0, TodAnimateCurve(310, 350, mViewLawnTime, SEED_CHOOSER_OFFSET_Y, aSeedChooserY, TodCurves::CURVE_EASE_IN_OUT));
  } else {
    mChooseState = SeedChooserState::CHOOSE_NORMAL;
    mViewLawnTime = 0;
    mMenuButton->mDisabled = false;
  }
}

void SeedChooserScreen::LandFlyingSeed(ChosenSeed &theChosenSeed) {
  if (theChosenSeed.mSeedState == ChosenSeedState::SEED_FLYING_TO_BANK) {
    theChosenSeed.mX = theChosenSeed.mEndX;
    theChosenSeed.mY = theChosenSeed.mEndY;
    theChosenSeed.mTimeStartMotion = 0;
    theChosenSeed.mTimeEndMotion = 0;
    theChosenSeed.mSeedState = ChosenSeedState::SEED_IN_BANK;
    mSeedsInFlight--;
  } else if (theChosenSeed.mSeedState == ChosenSeedState::SEED_FLYING_TO_CHOOSER) {
    theChosenSeed.mX = theChosenSeed.mEndX;
    theChosenSeed.mY = theChosenSeed.mEndY;
    theChosenSeed.mTimeStartMotion = 0;
    theChosenSeed.mTimeEndMotion = 0;
    theChosenSeed.mSeedState = ChosenSeedState::SEED_IN_CHOOSER;
    mSeedsInFlight--;
    if (theChosenSeed.mSeedType == SeedType::Of<Plants::Imitater>()) {
      theChosenSeed.mSeedState = ChosenSeedState::SEED_PACKET_HIDDEN;
      theChosenSeed.mImitaterType = SeedType();
      UpdateImitaterButton();
    }
  }
}

void SeedChooserScreen::UpdateCursor() {
  if ((mApp->GetDialogCount() != 0) || mBoard->mCutScene->IsInShovelTutorial()) {
    return;
  }
  SeedType aMouseSeedType = SeedHitTest(mLastMouseX, mLastMouseY);
  if (aMouseSeedType != SeedType()) {
    ChosenSeed const &aMouseChosenSeed = mChosenSeeds[aMouseSeedType];
    if (aMouseChosenSeed.mSeedState == ChosenSeedState::SEED_IN_BANK && aMouseChosenSeed.mCrazyDavePicked) {
      aMouseSeedType = SeedType();
    }
  }

  if (mMouseVisible && mChooseState != SeedChooserState::CHOOSE_VIEW_LAWN &&
      ((aMouseSeedType != SeedType() && !SeedNotAllowedToPick(aMouseSeedType)) || mRandomButton->IsMouseOver() ||
       mViewLawnButton->IsMouseOver() || mLastPickButton->IsMouseOver() || mAlmanacButton->IsMouseOver() || mImitaterButton->IsMouseOver() ||
       mStoreButton->IsMouseOver() || mMenuButton->IsMouseOver() || mStartButton->IsMouseOver())) {
    mApp->SetCursor(CURSOR_HAND);
  } else {
    mApp->SetCursor(CURSOR_POINTER);
  }
}

void SeedChooserScreen::Update() {
  Widget::Update();

  mLastMouseX = mApp->mWidgetManager->mLastMouseX;
  mLastMouseY = mApp->mWidgetManager->mLastMouseY;

  mSeedChooserAge++;
  mToolTip->Update();

  for (SeedType const aSeedType : AllChooserSeeds()) {
    if (mApp->SeedTypeAvailable(aSeedType)) {
      ChosenSeed &aChosenSeed = mChosenSeeds[aSeedType];
      if (aChosenSeed.mSeedState == ChosenSeedState::SEED_FLYING_TO_BANK || aChosenSeed.mSeedState == ChosenSeedState::SEED_FLYING_TO_CHOOSER) {
        int const aTimeStart = aChosenSeed.mTimeStartMotion;
        int const aTimeEnd = aChosenSeed.mTimeEndMotion;
        aChosenSeed.mX = TodAnimateCurve(aTimeStart, aTimeEnd, mSeedChooserAge, aChosenSeed.mStartX,
                                         aChosenSeed.mEndX, TodCurves::CURVE_EASE_IN_OUT);
        aChosenSeed.mY = TodAnimateCurve(aTimeStart, aTimeEnd, mSeedChooserAge, aChosenSeed.mStartY,
                                         aChosenSeed.mEndY, TodCurves::CURVE_EASE_IN_OUT);
        if (mSeedChooserAge >= aChosenSeed.mTimeEndMotion) {
          LandFlyingSeed(aChosenSeed);
        }
      }
    }
  }

  ShowToolTip();
  mStartButton->Update();
  mRandomButton->Update();
  mLastPickButton->Update();
  mViewLawnButton->Update();
  mAlmanacButton->Update();
  mImitaterButton->Update();
  mStoreButton->Update();
  mMenuButton->Update();
  UpdateViewLawn();
  UpdateCursor();
  MarkDirty();
}

bool SeedChooserScreen::DisplayRepickWarningDialog(const std::string &theMessage) const {
  return mApp->LawnMessageBox("[DIALOG_WARNING]", theMessage, "[DIALOG_BUTTON_YES]",
                              "[REPICK_BUTTON]", Dialog::BUTTONS_YES_NO, {.mPauseGame = false}) == Dialog::ID_YES;
}

bool SeedChooserScreen::FlyersAreComming() const {
  const int aNumWaves = ClampInt(mBoard->mWaves.mNumWaves, 0, MAX_ZOMBIE_WAVES);
  for (int aWave = 0; aWave < aNumWaves; aWave++) {
    for (int anIndex = 0; anIndex < MAX_ZOMBIES_IN_WAVE; anIndex++) {
      ZombieType const aZombieType = mBoard->mWaves.mZombiesInWave[aWave][anIndex];
      if (aZombieType == ZombieType()) {
        break;
      }

      if (aZombieType == ZombieType::Of<Zombies::Balloon>()) {
        return true;
      }
    }
  }
  return false;
}

bool SeedChooserScreen::FlyProtectionCurrentlyPlanted() const {
  return std::ranges::any_of(mBoard->Plants(), [](const Plant *thePlant) {
    return thePlant->Is<Plants::Cattail>() || thePlant->Is<Plants::Cactus>();
  });
}

bool SeedChooserScreen::CheckSeedUpgrade(SeedType theSeedTypeTo, SeedType theSeedTypeFrom) const {
  if (mApp->IsSurvivalMode() || !PickedPlantType(theSeedTypeTo) || PickedPlantType(theSeedTypeFrom)) {
    return true;
  }

  std::string aWarning = TodStringTranslate("[SEED_CHOOSER_UPGRADE_WARNING]");
  aWarning = TodReplaceString(aWarning, "{UPGRADE_TO}", Plant::GetNameString(theSeedTypeTo));
  aWarning = TodReplaceString(aWarning, "{UPGRADE_FROM}", Plant::GetNameString(theSeedTypeFrom));
  return DisplayRepickWarningDialog(aWarning);
}

void SeedChooserScreen::OnStartButton() {
  if ((mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_SEEING_STARS && !PickedPlantType(SeedType::Of<Plants::Starfruit>())) && (!DisplayRepickWarningDialog("[SEED_CHOOSER_SEEING_STARS_WARNING]"))) {
    return;
  }

  if ((mApp->IsFirstTimeAdventureMode() && mBoard->mLevel == 11 && !PickedPlantType(SeedType::Of<Plants::PuffShroom>())) && (!DisplayRepickWarningDialog("[SEED_CHOOSER_PUFFSHROOM_WARNING]"))) {
    return;
  }

  if (!PickedPlantType(SeedType::Of<Plants::Sunflower>()) && !PickedPlantType(SeedType::Of<Plants::TwinSunflower>()) && !PickedPlantType(SeedType::Of<Plants::SunShroom>()) &&
      !mBoard->mCutScene->IsSurvivalRepick() && !mApp->HasTrait(GameModeTraits::NO_SUN_PLANTS)) {
    if (mApp->IsFirstTimeAdventureMode() && mBoard->mLevel == 11) {
      if (!DisplayRepickWarningDialog("[SEED_CHOOSER_NIGHT_SUN_WARNING]")) {
        return;
      }
    } else if (!DisplayRepickWarningDialog("[SEED_CHOOSER_SUN_WARNING]")) {
      return;
    }
  }
  if (mBoard->mScenery.StageHasPool() && !PickedPlantType(SeedType::Of<Plants::LilyPad>()) && !PickedPlantType(SeedType::Of<Plants::SeaShroom>()) &&
      !PickedPlantType(SeedType::Of<Plants::TangleKelp>()) && !mBoard->mCutScene->IsSurvivalRepick()) {
    if (mApp->IsFirstTimeAdventureMode() && mBoard->mLevel == 21) {
      if (!DisplayRepickWarningDialog("[SEED_CHOOSER_LILY_WARNING]")) {
        return;
      }
    } else if (!DisplayRepickWarningDialog("[SEED_CHOOSER_POOL_WARNING]")) {
      return;
    }
  }
  if ((mBoard->mScenery.StageHasRoof() && !PickedPlantType(SeedType::Of<Plants::FlowerPot>()) && mApp->SeedTypeAvailable(SeedType::Of<Plants::FlowerPot>())) && (!DisplayRepickWarningDialog("[SEED_CHOOSER_ROOF_WARNING]"))) {
    return;
  }

  if ((mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_ART_CHALLENGE_WALLNUT && !PickedPlantType(SeedType::Of<Plants::Wallnut>())) && (!DisplayRepickWarningDialog("[SEED_CHOOSER_ART_WALLNUT_WARNING]"))) {
    return;
  }

  if ((mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_ART_CHALLENGE_SUNFLOWER &&
       (!PickedPlantType(SeedType::Of<Plants::Starfruit>()) || !PickedPlantType(SeedType::Of<Plants::UmbrellaLeaf>()) || !PickedPlantType(SeedType::Of<Plants::Wallnut>()))) &&
      (!DisplayRepickWarningDialog("[SEED_CHOOSER_ART_2_WARNING]"))) {
    return;
  }

  if ((FlyersAreComming() && !FlyProtectionCurrentlyPlanted() && !PickedPlantType(SeedType::Of<Plants::Cattail>()) &&
       !PickedPlantType(SeedType::Of<Plants::Cactus>()) && !PickedPlantType(SeedType::Of<Plants::Blover>())) &&
      (!DisplayRepickWarningDialog("[SEED_CHOOSER_FLYER_WARNING]"))) {
    return;
  }

  if (!CheckSeedUpgrade(SeedType::Of<Plants::GatlingPea>(), SeedType::Of<Plants::Repeater>()) || !CheckSeedUpgrade(SeedType::Of<Plants::WinterMelon>(), SeedType::Of<Plants::MelonPult>()) ||
      !CheckSeedUpgrade(SeedType::Of<Plants::TwinSunflower>(), SeedType::Of<Plants::Sunflower>()) || !CheckSeedUpgrade(SeedType::Of<Plants::Spikerock>(), SeedType::Of<Plants::Spikeweed>()) ||
      !CheckSeedUpgrade(SeedType::Of<Plants::CobCannon>(), SeedType::Of<Plants::KernelPult>()) || !CheckSeedUpgrade(SeedType::Of<Plants::GoldMagnet>(), SeedType::Of<Plants::MagnetShroom>()) ||
      !CheckSeedUpgrade(SeedType::Of<Plants::GloomShroom>(), SeedType::Of<Plants::FumeShroom>()) || !CheckSeedUpgrade(SeedType::Of<Plants::Cattail>(), SeedType::Of<Plants::LilyPad>())) {
    return;
  }

  CloseSeedChooser();
}

void SeedChooserScreen::PickRandomSeeds() {
  for (int anIndex = mSeedsInBank; anIndex < mBoard->mSeedBank->mNumPackets; anIndex++) {
    SeedType aSeedType;
    do {
      aSeedType = SeedType::FromIndex(Rand(mApp->GetSeedsAvailable()));
    } while (!mApp->SeedTypeAvailable(aSeedType) || aSeedType == SeedType::Of<Plants::Imitater>() ||
             mChosenSeeds[aSeedType].mSeedState != ChosenSeedState::SEED_IN_CHOOSER);
    ChosenSeed &aChosenSeed = mChosenSeeds[aSeedType];
    aChosenSeed.mTimeStartMotion = 0;
    aChosenSeed.mTimeEndMotion = 0;
    aChosenSeed.mStartX = aChosenSeed.mX;
    aChosenSeed.mStartY = aChosenSeed.mY;
    GetSeedPositionInBank(anIndex, aChosenSeed.mEndX, aChosenSeed.mEndY);
    aChosenSeed.mSeedState = ChosenSeedState::SEED_IN_BANK;
    aChosenSeed.mSeedIndexInBank = anIndex;
    mSeedsInBank++;
  }
  for (SeedType const aSeedFlying : AllChooserSeeds()) {
    LandFlyingSeed(mChosenSeeds[aSeedFlying]);
  }
  CloseSeedChooser();
}

// Fills the free bank slots with the seeds picked when the chooser was last closed, in their original order
void SeedChooserScreen::PickLastSeeds() {
  const PlayerInfo &aPlayer = *mApp->mPlayerInfo;
  for (SeedType const aSeedType : aPlayer.mLastChosenSeeds) {
    if (mSeedsInBank >= mBoard->mSeedBank->mNumPackets) {
      break;
    }
    if (!IsChooserSeed(aSeedType) || !mApp->SeedTypeAvailable(aSeedType) || SeedNotAllowedToPick(aSeedType)) {
      continue;
    }

    ChosenSeed &aChosenSeed = mChosenSeeds[aSeedType];
    if (aSeedType == SeedType::Of<Plants::Imitater>()) {
      SeedType const anImitaterType = aPlayer.mLastImitaterType;
      if (aChosenSeed.mSeedState != ChosenSeedState::SEED_PACKET_HIDDEN || !Plant::IsValidImitaterType(anImitaterType) ||
          !mApp->SeedTypeAvailable(anImitaterType) || SeedNotAllowedToPick(anImitaterType)) {
        continue;
      }
      aChosenSeed.mSeedState = ChosenSeedState::SEED_IN_CHOOSER;
      aChosenSeed.mImitaterType = anImitaterType;
      aChosenSeed.mX = mImitaterButton->mX;
      aChosenSeed.mY = mImitaterButton->mY;
      ClickedSeedInChooser(aChosenSeed);
      UpdateImitaterButton();
    } else if (aChosenSeed.mSeedState == ChosenSeedState::SEED_IN_CHOOSER) {
      ClickedSeedInChooser(aChosenSeed);
    }
  }
}

void SeedChooserScreen::ButtonDepress(int theId) {
  if (mSeedsInFlight > 0 || mChooseState == SeedChooserState::CHOOSE_VIEW_LAWN || !mMouseVisible) {
    return;
  }

  if (theId == SeedChooserScreen::SEED_CHOOSER_SCREEN_VIEW_LAWN) {
    mChooseState = SeedChooserState::CHOOSE_VIEW_LAWN;
    mMenuButton->mDisabled = true;
    mViewLawnTime = 0;
  } else if (theId == SeedChooserScreen::SEED_CHOOSER_SCREEN_ALMANAC) {
    mApp->DoAlmanacDialog()->WaitForResult(true);
    mApp->mMusic->MakeSureMusicIsPlaying(MusicTune::MUSIC_TUNE_CHOOSE_YOUR_SEEDS);
  } else if (theId == SeedChooserScreen::SEED_CHOOSER_SCREEN_STORE) {
    StoreScreen *aStore = mApp->ShowStoreScreen();
    aStore->mBackButton->SetLabel("[STORE_BACK_TO_GAME]");
    aStore->WaitForResult(true);
    if (aStore->mGoToTreeNow) {
      mApp->KillBoard();
      mApp->PreNewGame(GameMode::GAMEMODE_TREE_OF_WISDOM, false);
    } else {
      mApp->mMusic->MakeSureMusicIsPlaying(MusicTune::MUSIC_TUNE_CHOOSE_YOUR_SEEDS);
    }
  } else if (theId == SeedChooserScreen::SEED_CHOOSER_SCREEN_MENU) {
    mMenuButton->mIsOver = false;
    mMenuButton->mIsDown = false;
    UpdateCursor();
    mApp->DoNewOptions(false);
  } else if (theId == SeedChooserScreen::SEED_CHOOSER_SCREEN_LAST_PICK) {
    PickLastSeeds();
  } else if (mApp->GetSeedsAvailable() >= mBoard->mSeedBank->mNumPackets) {
    if (theId == SeedChooserScreen::SEED_CHOOSER_SCREEN_START) {
      OnStartButton();
    } else if (theId == SeedChooserScreen::SEED_CHOOSER_SCREEN_RANDOM) {
      PickRandomSeeds();
    }
  }
}

SeedType SeedChooserScreen::SeedHitTest(int x, int y) {
  if (mMouseVisible) {
    for (SeedType aSeedType : AllChooserSeeds()) {
      ChosenSeed const &aChosenSeed = mChosenSeeds[aSeedType];
      if (!mApp->SeedTypeAvailable(aSeedType) || aChosenSeed.mSeedState == ChosenSeedState::SEED_PACKET_HIDDEN) {
        continue;
      }
      if (Rect(aChosenSeed.mX, aChosenSeed.mY, SEED_PACKET_WIDTH, SEED_PACKET_HEIGHT).Contains(x, y)) {
        return aSeedType;
      }
    }
  }
  return {};
}

SeedType SeedChooserScreen::FindSeedInBank(int theIndexInBank) {
  for (SeedType aSeedType : AllChooserSeeds()) {
    if (mApp->SeedTypeAvailable(aSeedType)) {
      ChosenSeed const &aChosenSeed = mChosenSeeds[aSeedType];
      if (aChosenSeed.mSeedState == ChosenSeedState::SEED_IN_BANK && aChosenSeed.mSeedIndexInBank == theIndexInBank) {
        return aSeedType;
      }
    }
  }
  return {};
}

void SeedChooserScreen::EnableStartButton(bool theEnabled) const {
  mStartButton->SetDisabled(!theEnabled);
  if (theEnabled) {
    mStartButton->mColors[GameButton::COLOR_LABEL] = Color::WHITE;
  } else {
    mStartButton->mColors[GameButton::COLOR_LABEL] = Color(64, 64, 64);
  }
}

void SeedChooserScreen::ClickedSeedInBank(ChosenSeed &theChosenSeed) {
  for (int anIndex = theChosenSeed.mSeedIndexInBank + 1; anIndex < mBoard->mSeedBank->mNumPackets; anIndex++) {
    SeedType const aSeedType = FindSeedInBank(anIndex);
    if (aSeedType != SeedType()) {
      ChosenSeed &aChosenSeed = mChosenSeeds[aSeedType];
      aChosenSeed.mTimeStartMotion = mSeedChooserAge;
      aChosenSeed.mTimeEndMotion = mSeedChooserAge + 15;
      aChosenSeed.mStartX = aChosenSeed.mX;
      aChosenSeed.mStartY = aChosenSeed.mY;
      GetSeedPositionInBank(anIndex - 1, aChosenSeed.mEndX, aChosenSeed.mEndY);
      aChosenSeed.mSeedState = ChosenSeedState::SEED_FLYING_TO_BANK;
      aChosenSeed.mSeedIndexInBank = anIndex - 1;
      mSeedsInFlight++;
    }
  }
  theChosenSeed.mTimeStartMotion = mSeedChooserAge;
  theChosenSeed.mTimeEndMotion = mSeedChooserAge + 25;
  theChosenSeed.mStartX = theChosenSeed.mX;
  theChosenSeed.mStartY = theChosenSeed.mY;
  GetSeedPositionInChooser(theChosenSeed.mSeedType.GetIndex(), theChosenSeed.mEndX, theChosenSeed.mEndY);
  theChosenSeed.mSeedState = ChosenSeedState::SEED_FLYING_TO_CHOOSER;
  theChosenSeed.mSeedIndexInBank = 0;
  mSeedsInBank--;
  mSeedsInFlight++;
  RemoveToolTip();
  EnableStartButton(false);
  mApp->PlaySample(Sexy::SOUND_TAP);
}

void SeedChooserScreen::ClickedSeedInChooser(ChosenSeed &theChosenSeed) {
  if (mSeedsInBank == mBoard->mSeedBank->mNumPackets) {
    return;
  }

  theChosenSeed.mTimeStartMotion = mSeedChooserAge;
  theChosenSeed.mTimeEndMotion = mSeedChooserAge + 25;
  theChosenSeed.mStartX = theChosenSeed.mX;
  theChosenSeed.mStartY = theChosenSeed.mY;
  GetSeedPositionInBank(mSeedsInBank, theChosenSeed.mEndX, theChosenSeed.mEndY);
  theChosenSeed.mSeedState = ChosenSeedState::SEED_FLYING_TO_BANK;
  theChosenSeed.mSeedIndexInBank = mSeedsInBank;
  mSeedsInFlight++;
  mSeedsInBank++;

  RemoveToolTip();
  mApp->PlaySample(Sexy::SOUND_TAP);
  if (mSeedsInBank == mBoard->mSeedBank->mNumPackets) {
    EnableStartButton(true);
  }
}

void SeedChooserScreen::ShowToolTip() {
  if (!mApp->mWidgetManager->mMouseIn || !mApp->mActive || mApp->GetDialogCount() > 0 ||
      mChooseState == SeedChooserState::CHOOSE_VIEW_LAWN) {
    RemoveToolTip();
  } else if (mSeedsInFlight <= 0) {
    if (mImitaterButton->IsMouseOver() && mMouseVisible) {
      mToolTip->SetLabel(Plant::GetToolTip(SeedType::Of<Plants::Imitater>()));
      mToolTip->SetTitle(Plant::GetNameString(SeedType::Of<Plants::Imitater>()));
      mToolTip->SetWarningText("");
      mToolTip->mX = (SEED_PACKET_WIDTH - mToolTip->mWidth) / 2 + mImitaterButton->mX;
      mToolTip->mY = mImitaterButton->mY - mToolTip->mHeight;
      mToolTip->mVisible = true;
    } else {
      SeedType const aSeedType = SeedHitTest(mLastMouseX, mLastMouseY);
      if (aSeedType == SeedType()) {
        RemoveToolTip();
      } else if (aSeedType != mToolTipSeed) {
        RemoveToolTip();
        ChosenSeed const &aChosenSeed = mChosenSeeds[aSeedType];
        unsigned int const aRecFlags = SeedNotRecommendedToPick(aSeedType);
        if (SeedNotAllowedToPick(aSeedType)) {
          mToolTip->SetWarningText("[NOT_ALLOWED_ON_THIS_LEVEL]");
        } else if (aChosenSeed.mSeedState == ChosenSeedState::SEED_IN_BANK && aChosenSeed.mCrazyDavePicked) {
          mToolTip->SetWarningText("[CRAZY_DAVE_WANTS]");
        } else if (aRecFlags != 0U) {
          if (TestBit(aRecFlags, NotRecommend::NOT_RECOMMENDED_NOCTURNAL)) {
            mToolTip->SetWarningText("[NOCTURNAL_WARNING]");
          } else {
            mToolTip->SetWarningText("[NOT_RECOMMENDED_FOR_LEVEL]");
          }
        } else {
          mToolTip->SetWarningText("");
        }

        if (aSeedType == SeedType::Of<Plants::Imitater>()) {
          mToolTip->SetTitle(Plant::GetNameString(aSeedType, aChosenSeed.mImitaterType));
          mToolTip->SetLabel(Plant::GetToolTip(Plant::IsValidImitaterType(aChosenSeed.mImitaterType)
                                                   ? aChosenSeed.mImitaterType
                                                   : SeedType::Of<Plants::Imitater>()));
        } else {
          mToolTip->SetTitle(Plant::GetNameString(aSeedType, SeedType()));
          mToolTip->SetLabel(Plant::GetToolTip(aSeedType));
        }

        int aSeedX = 0;
        int aSeedY = 0;
        if (aChosenSeed.mSeedState == ChosenSeedState::SEED_IN_BANK) {
          GetSeedPositionInBank(aChosenSeed.mSeedIndexInBank, aSeedX, aSeedY);
        } else {
          GetSeedPositionInChooser(aSeedType.GetIndex(), aSeedX, aSeedY);
        }

        mToolTip->mX =
            ClampInt((SEED_PACKET_WIDTH - mToolTip->mWidth) / 2 + aSeedX, 0, BOARD_WIDTH - mToolTip->mWidth);
        mToolTip->mY = aSeedY + 70;
        mToolTip->mVisible = true;
        mToolTipSeed = aSeedType;
      }
    }
  }
}

void SeedChooserScreen::RemoveToolTip() {
  mToolTip->mVisible = false;
  mToolTipSeed = SeedType();
}

void SeedChooserScreen::CancelLawnView() {
  if (mChooseState == SeedChooserState::CHOOSE_VIEW_LAWN && mViewLawnTime > 100 && mViewLawnTime <= 250) {
    mViewLawnTime = 251;
  }
}

void SeedChooserScreen::MouseUp(int /*x*/, int /*y*/, int theClickCount) {
  if (theClickCount == 1) {
    if (mMenuButton->IsMouseOver()) {
      ButtonDepress(SeedChooserScreen::SEED_CHOOSER_SCREEN_MENU);
    } else if (mStartButton->IsMouseOver()) {
      ButtonDepress(SeedChooserScreen::SEED_CHOOSER_SCREEN_START);
    } else if (mAlmanacButton->IsMouseOver()) {
      ButtonDepress(SeedChooserScreen::SEED_CHOOSER_SCREEN_ALMANAC);
    } else if (mStoreButton->IsMouseOver()) {
      ButtonDepress(SeedChooserScreen::SEED_CHOOSER_SCREEN_STORE);
    }
  }
}

void SeedChooserScreen::UpdateImitaterButton() {
  if (!mApp->SeedTypeAvailable(SeedType::Of<Plants::Imitater>())) {
    mImitaterButton->mBtnNoDraw = true;
    mImitaterButton->mDisabled = true;
  } else {
    mImitaterButton->mBtnNoDraw = false;
    mImitaterButton->mDisabled = mChosenSeeds[SeedType::Of<Plants::Imitater>()].mSeedState != ChosenSeedState::SEED_PACKET_HIDDEN;
  }
}

void SeedChooserScreen::MouseDown(int x, int y, int theClickCount) {
  Widget::MouseDown(x, y, theClickCount);

  if (mSeedsInFlight > 0) {
    for (SeedType const aSeedType : AllChooserSeeds()) {
      LandFlyingSeed(mChosenSeeds[aSeedType]);
    }
  }

  if (mChooseState == SeedChooserState::CHOOSE_VIEW_LAWN) {
    CancelLawnView();
  } else if (mRandomButton->IsMouseOver()) {
    mApp->PlaySample(Sexy::SOUND_TAP);
    ButtonDepress(SeedChooserScreen::SEED_CHOOSER_SCREEN_RANDOM);
  } else if (mViewLawnButton->IsMouseOver()) {
    mApp->PlaySample(Sexy::SOUND_TAP);
    ButtonDepress(SeedChooserScreen::SEED_CHOOSER_SCREEN_VIEW_LAWN);
  } else if (mLastPickButton->IsMouseOver()) {
    ButtonDepress(SeedChooserScreen::SEED_CHOOSER_SCREEN_LAST_PICK);
  } else if (mMenuButton->IsMouseOver()) {
    mApp->PlaySample(Sexy::SOUND_GRAVEBUTTON);
  } else if (mStartButton->IsMouseOver() || mAlmanacButton->IsMouseOver() || mStoreButton->IsMouseOver()) {
    mApp->PlaySample(Sexy::SOUND_TAP);
  } else if (mImitaterButton->IsMouseOver()) {
    if (mSeedsInBank != mBoard->mSeedBank->mNumPackets) {
      mApp->PlaySample(Sexy::SOUND_TAP);
      auto aNewDialog = std::make_unique<ImitaterDialog>(mApp);
      ImitaterDialog *aDialog = aNewDialog.get();
      mApp->AddDialog(std::move(aNewDialog), &ImitaterDialog::KEY);
      aDialog->Resize((mWidth - aDialog->mWidth) / 2, (mHeight - aDialog->mHeight) / 2, aDialog->mWidth,
                      aDialog->mHeight);
      mApp->mWidgetManager->SetFocus(aDialog);
    }
  } else {
    if (!mBoard->mSeedBank->ContainsPoint(x, y) && !mAlmanacButton->IsMouseOver() && !mStoreButton->IsMouseOver() &&
        mApp->CanShowAlmanac()) {
      Zombie const *aZombie = mBoard->mHitTest.ZombieHitTest(x - mBoard->mX, y - mBoard->mY);
      if (aZombie && aZombie->mFromWave == Zombie::ZOMBIE_WAVE_CUTSCENE) {
        mApp->PlaySample(Sexy::SOUND_TAP);
        mApp->DoAlmanacDialog(SeedType(), aZombie->GetType())->WaitForResult(true);
        mApp->mMusic->MakeSureMusicIsPlaying(MusicTune::MUSIC_TUNE_CHOOSE_YOUR_SEEDS);
        return;
      }
    }

    SeedType const aSeedType = SeedHitTest(x, y);
    if (aSeedType != SeedType() && !SeedNotAllowedToPick(aSeedType)) {
      ChosenSeed &aChosenSeed = mChosenSeeds[aSeedType];
      if (aChosenSeed.mSeedState == ChosenSeedState::SEED_IN_BANK) {
        if (aChosenSeed.mCrazyDavePicked) {
          mApp->PlaySample(Sexy::SOUND_BUZZER);
          mToolTip->FlashWarning();
        } else {
          ClickedSeedInBank(aChosenSeed);
        }
      } else if (aChosenSeed.mSeedState == ChosenSeedState::SEED_IN_CHOOSER) {
        ClickedSeedInChooser(aChosenSeed);
      }
    }
  }
}

bool SeedChooserScreen::PickedPlantType(SeedType theSeedType) const {
  return std::ranges::any_of(AllChooserSeeds(), [&](SeedType theCandidate) {
    const ChosenSeed &aChosenSeed = mChosenSeeds[theCandidate];
    return aChosenSeed.mSeedState == ChosenSeedState::SEED_IN_BANK &&
           (aChosenSeed.mSeedType == theSeedType ||
            (aChosenSeed.mSeedType == SeedType::Of<Plants::Imitater>() && aChosenSeed.mImitaterType == theSeedType));
  });
}

void SeedChooserScreen::CloseSeedChooser() {
  DebugAssert([&] { return mBoard->mSeedBank->mNumPackets == mBoard->GetNumSeedsInBank(); });
  const int aNumPackets = ClampInt(mBoard->mSeedBank->mNumPackets, 0, SEEDBANK_MAX);
  for (int anIndex = 0; anIndex < aNumPackets; anIndex++) {
    SeedType const aSeedType = FindSeedInBank(anIndex);
    if (!IsChooserSeed(aSeedType)) {
      continue;
    }
    ChosenSeed const &aChosenSeed = mChosenSeeds[aSeedType];
    SeedPacket &aSeedPacket = mBoard->mSeedBank->mSeedPackets[anIndex];
    aSeedPacket.SetPacketType(aSeedType, aChosenSeed.mImitaterType);
    if (aChosenSeed.mRefreshing) {
      aSeedPacket.mRefreshCounter = aChosenSeed.mRefreshCounter;
      aSeedPacket.mRefreshTime = Plant::GetRefreshTime(aSeedPacket.mPacketType, aSeedPacket.mImitaterType);
      aSeedPacket.mRefreshing = true;
      aSeedPacket.mActive = false;
    }
  }
  SaveLastPickedSeeds();
  mBoard->mCutScene->EndSeedChooser();
}

void SeedChooserScreen::SaveLastPickedSeeds() {
  PlayerInfo &aPlayer = *mApp->mPlayerInfo;
  aPlayer.mLastChosenSeeds.clear();
  aPlayer.mLastImitaterType = SeedType();
  const int aNumPackets = ClampInt(mBoard->mSeedBank->mNumPackets, 0, SEEDBANK_MAX);
  for (int anIndex = 0; anIndex < aNumPackets; anIndex++) {
    SeedType const aSeedType = FindSeedInBank(anIndex);
    if (!IsChooserSeed(aSeedType) || mChosenSeeds[aSeedType].mCrazyDavePicked) {
      continue;
    }
    aPlayer.mLastChosenSeeds.push_back(aSeedType);
    if (aSeedType == SeedType::Of<Plants::Imitater>()) {
      aPlayer.mLastImitaterType = mChosenSeeds[aSeedType].mImitaterType;
    }
  }
  aPlayer.SaveDetails();
}

void SeedChooserScreen::KeyDown(KeyCode theKey) {
  mBoard->mDebug.DoTypingCheck(theKey);
}

void SeedChooserScreen::KeyChar(SexyChar theChar) {
  if (mChooseState == SeedChooserState::CHOOSE_VIEW_LAWN && (theChar == ' ' || theChar == '\r' || theChar == '\u001B')) {
    CancelLawnView();
  } else if (mApp->mTodCheatKeys && theChar == '\u001B') {
    PickRandomSeeds();
  } else {
    mBoard->KeyChar(theChar);
  }
}

void SeedChooserScreen::UpdateAfterPurchase() {
  for (SeedType const aSeedType : AllChooserSeeds()) {
    ChosenSeed &aChosenSeed = mChosenSeeds[aSeedType];
    if (aChosenSeed.mSeedState == ChosenSeedState::SEED_IN_BANK) {
      GetSeedPositionInBank(aChosenSeed.mSeedIndexInBank, aChosenSeed.mX, aChosenSeed.mY);
    } else if (aChosenSeed.mSeedState == ChosenSeedState::SEED_IN_CHOOSER) {
      GetSeedPositionInChooser(aSeedType.GetIndex(), aChosenSeed.mX, aChosenSeed.mY);
    } else {
      continue;
    }
    aChosenSeed.mStartX = aChosenSeed.mX;
    aChosenSeed.mStartY = aChosenSeed.mY;
    aChosenSeed.mEndX = aChosenSeed.mX;
    aChosenSeed.mEndY = aChosenSeed.mY;
  }
  EnableStartButton(mSeedsInBank == mBoard->mSeedBank->mNumPackets);
  UpdateImitaterButton();
}
