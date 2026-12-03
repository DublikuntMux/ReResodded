#include "Widget/StoreScreen.hpp"

#include <algorithm>
#include <array>
#include <ctime>
#include <memory>
#include <span>

#include "Common/ConstEnums.hpp"
#include "Common/GameConstants.hpp"
#include "Common/LawnCommon.hpp"
#include "Common/Resources.hpp"
#include "Gameplay/Board.hpp"
#include "Gameplay/ZenGarden.hpp"
#include "LawnApp.hpp"
#include "Objects/Coin.hpp"
#include "Objects/Coins/Money.hpp"
#include "Objects/Plant.hpp"
#include "Objects/PlantType.hpp"
#include "Objects/SeedPacket.hpp"
#include "Save/PlayerInfo.hpp"
#include "SexyAppFramework/Common.hpp"
#include "SexyAppFramework/Dialog.hpp"
#include "SexyAppFramework/EnumUtils.hpp"
#include "SexyAppFramework/ImageFont.hpp"
#include "SexyAppFramework/Rect.hpp"
#include "SexyAppFramework/SexyAppBase.hpp"
#include "SexyAppFramework/WidgetContainer.hpp"
#include "SexyAppFramework/WidgetManager.hpp"
#include "System/Achievements.hpp"
#include "System/Music.hpp"
#include "TodLib/ObjectPool.hpp"
#include "TodLib/Reanimator.hpp"
#include "TodLib/TodCommon.hpp"
#include "TodLib/TodDebug.hpp"
#include "TodLib/TodFoley.hpp"
#include "TodLib/TodStringFile.hpp"
#include "Widget/GameButton.hpp"
#include "Widget/LawnDialog.hpp"
#include "Widget/SeedChooserScreen.hpp"

using namespace Sexy;

constexpr Sexy::EnumArray<std::array<StoreItem, MAX_PAGE_SPOTS>, StorePages::NUM_STORE_PAGES> STORE_ITEM_SPOTS = {
    {
        {
            {
                StoreItem::STORE_ITEM_PACKET_UPGRADE,
                StoreItem::STORE_ITEM_POOL_CLEANER,
                StoreItem::STORE_ITEM_RAKE,
                StoreItem::STORE_ITEM_ROOF_CLEANER,
                StoreItem::STORE_ITEM_PLANT_GATLINGPEA,
                StoreItem::STORE_ITEM_PLANT_TWINSUNFLOWER,
                StoreItem::STORE_ITEM_PLANT_GLOOMSHROOM,
                StoreItem::STORE_ITEM_PLANT_CATTAIL,
            },
            {
                StoreItem::STORE_ITEM_PLANT_SPIKEROCK,
                StoreItem::STORE_ITEM_PLANT_GOLD_MAGNET,
                StoreItem::STORE_ITEM_PLANT_WINTERMELON,
                StoreItem::STORE_ITEM_PLANT_COBCANNON,
                StoreItem::STORE_ITEM_PLANT_IMITATER,
                StoreItem::STORE_ITEM_FIRSTAID,
                StoreItem::STORE_ITEM_INVALID,
                StoreItem::STORE_ITEM_INVALID,
            },
            {
                StoreItem::STORE_ITEM_POTTED_MARIGOLD_1,
                StoreItem::STORE_ITEM_POTTED_MARIGOLD_2,
                StoreItem::STORE_ITEM_POTTED_MARIGOLD_3,
                StoreItem::STORE_ITEM_GOLD_WATERINGCAN,
                StoreItem::STORE_ITEM_FERTILIZER,
                StoreItem::STORE_ITEM_BUG_SPRAY,
                StoreItem::STORE_ITEM_PHONOGRAPH,
                StoreItem::STORE_ITEM_GARDENING_GLOVE,
            },
            {
                StoreItem::STORE_ITEM_MUSHROOM_GARDEN,
                StoreItem::STORE_ITEM_AQUARIUM_GARDEN,
                StoreItem::STORE_ITEM_WHEEL_BARROW,
                StoreItem::STORE_ITEM_STINKY_THE_SNAIL,
                StoreItem::STORE_ITEM_TREE_OF_WISDOM,
                StoreItem::STORE_ITEM_TREE_FOOD,
                StoreItem::STORE_ITEM_INVALID,
                StoreItem::STORE_ITEM_INVALID,
            },
        },
    },
};

StoreScreenOverlay::StoreScreenOverlay(StoreScreen *theParent) : mParent(theParent) {
  mMouseVisible = false;
  mHasAlpha = true;
}

void StoreScreenOverlay::Draw(Graphics *g) {
  mParent->DrawOverlay(g);
}

StoreScreen::StoreScreen(LawnApp *theApp) : Dialog(nullptr, nullptr, static_cast<int>(Dialogs::DIALOG_STORE), true, "Store", "", "", BUTTONS_NONE), mApp(theApp) {
  mClip = false;
  TodLoadResources("DelayLoad_Store");
  Resize(0, 0, BOARD_WIDTH, BOARD_HEIGHT);
  mPottedPlantSpecs.InitializePottedPlant(SeedType::Of<Plants::Marigold>());
  mPottedPlantSpecs.mDrawVariation = static_cast<DrawVariation>(RandRangeInt(static_cast<int>(DrawVariation::VARIATION_MARIGOLD_WHITE), static_cast<int>(DrawVariation::VARIATION_MARIGOLD_LIGHT_GREEN)));

  mBackButton = std::make_unique<NewLawnButton>(nullptr, StoreScreen::STORE_SCREEN_BACK, this);
  mBackButton->mDoFinger = true;
  mBackButton->SetLabel("[STORE_MAIN_MENU_BUTTON]");
  Image *aMenuImage = Sexy::IMAGE_STORE_MAINMENUBUTTON;
  mBackButton->mButtonImage = aMenuImage;
  mBackButton->mOverImage = Sexy::IMAGE_STORE_MAINMENUBUTTONHIGHLIGHT;
  mBackButton->mDownImage = Sexy::IMAGE_STORE_MAINMENUBUTTONDOWN;
  mBackButton->SetFont(Sexy::FONT_HOUSEOFTERROR20);
  mBackButton->mColors[ButtonWidget::COLOR_LABEL] = Color(98, 153, 235);
  mBackButton->mColors[ButtonWidget::COLOR_LABEL_HILITE] = Color(167, 192, 235);
  mBackButton->Resize(366, 512, aMenuImage->mWidth, aMenuImage->mHeight);
  mBackButton->mTextOffsetX = -7;
  mBackButton->mTextOffsetY = 1;
  mBackButton->mTextDownOffsetX = 2;
  mBackButton->mTextDownOffsetY = 1;

  mPrevButton = std::make_unique<NewLawnButton>(nullptr, StoreScreen::STORE_SCREEN_PREV, this);
  mPrevButton->mDoFinger = true;
  mPrevButton->SetLabel("");
  Image *aPrevImage = Sexy::IMAGE_STORE_PREVBUTTON;
  mPrevButton->mButtonImage = aPrevImage;
  mPrevButton->mOverImage = Sexy::IMAGE_STORE_PREVBUTTONHIGHLIGHT;
  mPrevButton->mDownImage = Sexy::IMAGE_STORE_PREVBUTTONHIGHLIGHT;
  mPrevButton->mColors[ButtonWidget::COLOR_LABEL] = Color(255, 240, 0);
  mPrevButton->mColors[ButtonWidget::COLOR_LABEL_HILITE] = Color(200, 200, 255);
  mPrevButton->Resize(252, 402, aPrevImage->mWidth, aPrevImage->mHeight);

  mNextButton = std::make_unique<NewLawnButton>(nullptr, StoreScreen::STORE_SCREEN_NEXT, this);
  mNextButton->mDoFinger = true;
  mNextButton->SetLabel("");
  Image *aNextImage = Sexy::IMAGE_STORE_NEXTBUTTON;
  mNextButton->mButtonImage = aNextImage;
  mNextButton->mOverImage = Sexy::IMAGE_STORE_NEXTBUTTONHIGHLIGHT;
  mNextButton->mDownImage = Sexy::IMAGE_STORE_NEXTBUTTONHIGHLIGHT;
  mNextButton->mColors[ButtonWidget::COLOR_LABEL] = Color(255, 240, 0);
  mNextButton->mColors[ButtonWidget::COLOR_LABEL_HILITE] = Color(200, 200, 255);
  mNextButton->Resize(596, 402, aNextImage->mWidth, aNextImage->mHeight);

  mOverlayWidget = std::make_unique<StoreScreenOverlay>(this);
  mOverlayWidget->Resize(0, 0, BOARD_WIDTH, BOARD_HEIGHT);

  if (!IsPageShown(StorePages::STORE_PAGE_PLANT_UPGRADES)) {
    mPrevButton->mDisabledImage = Sexy::IMAGE_STORE_PREVBUTTONDISABLED;
    mPrevButton->SetDisabled(true);
    mNextButton->mDisabledImage = Sexy::IMAGE_STORE_NEXTBUTTONDISABLED;
    mNextButton->SetDisabled(true);
  }
  mTrialLockedWhenStoreOpened = mApp->IsTrialStageLocked();
}

StoreScreen::~StoreScreen() = default;

StoreItem StoreScreen::GetStoreItemType(int theSpotIndex) const {
  if (static_cast<int>(mPage) >= 0 && mPage < StorePages::NUM_STORE_PAGES && theSpotIndex >= 0 && theSpotIndex < MAX_PAGE_SPOTS) {
    if (mPage == StorePages::STORE_PAGE_SLOT_UPGRADES && theSpotIndex == 6 && mApp->IsTrialStageLocked()) {
      return StoreItem::STORE_ITEM_PVZ;
    }
    return STORE_ITEM_SPOTS[mPage][theSpotIndex];
  }

  TOD_ASSERT(false);
  return StoreItem::STORE_ITEM_INVALID;
}

bool StoreScreen::IsFullVersionOnly(StoreItem theStoreItem) const {
  if (!mApp->IsTrialStageLocked()) {
    return false;
  }

  if (theStoreItem == StoreItem::STORE_ITEM_PACKET_UPGRADE && mApp->mPlayerInfo->mPurchases[StoreItem::STORE_ITEM_PACKET_UPGRADE] >= 2) {
    return true;
  }

  return theStoreItem == StoreItem::STORE_ITEM_PLANT_TWINSUNFLOWER;
}

bool StoreScreen::IsPottedPlant(StoreItem theStoreItem) {
  return theStoreItem == StoreItem::STORE_ITEM_POTTED_MARIGOLD_1 || theStoreItem == StoreItem::STORE_ITEM_POTTED_MARIGOLD_2 ||
         theStoreItem == StoreItem::STORE_ITEM_POTTED_MARIGOLD_3;
}

bool StoreScreen::IsComingSoon(StoreItem theStoreItem) const {
  if (IsFullVersionOnly(theStoreItem)) {
    return true;
  }
  if (theStoreItem == StoreItem::STORE_ITEM_WHEEL_BARROW) {
    return (mApp->mPlayerInfo->mPurchases[StoreItem::STORE_ITEM_MUSHROOM_GARDEN] == 0) &&
           (mApp->mPlayerInfo->mPurchases[StoreItem::STORE_ITEM_AQUARIUM_GARDEN] == 0);
  }
  if (IsPottedPlant(theStoreItem)) {
    return !mApp->HasFinishedAdventure();
  }
  if (theStoreItem == StoreItem::STORE_ITEM_TREE_FOOD) {
    return (mApp->mPlayerInfo->mPurchases[StoreItem::STORE_ITEM_TREE_OF_WISDOM] == 0) ||
           mApp->mPlayerInfo->mPurchases[StoreItem::STORE_ITEM_TREE_FOOD] < PURCHASE_COUNT_OFFSET;
  }
  return false;
}

bool StoreScreen::IsItemSoldOut(StoreItem theStoreItem) const {
  const PlayerInfo *aPlayer = mApp->mPlayerInfo;
  if (static_cast<int>(theStoreItem) < 0 || theStoreItem >= StoreItem::NUM_STORE_ITEM_MAX) {
    return false;
  }
  if (theStoreItem == StoreItem::STORE_ITEM_STINKY_THE_SNAIL) {
    return aPlayer->mLastStinkyWakeTime != 0;
  }
  if (theStoreItem == StoreItem::STORE_ITEM_PACKET_UPGRADE) {
    return aPlayer->mPurchases[StoreItem::STORE_ITEM_PACKET_UPGRADE] >= 4;
  }
  if (theStoreItem == StoreItem::STORE_ITEM_FERTILIZER || theStoreItem == StoreItem::STORE_ITEM_BUG_SPRAY) {
    return aPlayer->mPurchases[theStoreItem] - PURCHASE_COUNT_OFFSET > 15;
  }
  if (theStoreItem == StoreItem::STORE_ITEM_TREE_FOOD) {
    return aPlayer->mPurchases[StoreItem::STORE_ITEM_TREE_FOOD] - PURCHASE_COUNT_OFFSET > 10;
  }
  if (theStoreItem == StoreItem::STORE_ITEM_BONUS_LAWN_MOWER) {
    return aPlayer->mPurchases[StoreItem::STORE_ITEM_BONUS_LAWN_MOWER] >= 2;
  }
  if (IsPottedPlant(theStoreItem)) {
    return mApp->mZenGarden->IsZenGardenFull(true) ||
           aPlayer->mPurchases[theStoreItem] == GetCurrentDaysSince2000();
  }
  return aPlayer->mPurchases[theStoreItem] != 0;
}

bool StoreScreen::IsItemUnavailable(StoreItem theStoreItem) const {
  if (mEasyBuyingCheat) {
    return false;
  }

  if (theStoreItem == StoreItem::STORE_ITEM_ROOF_CLEANER) {
    return mApp->IsTrialStageLocked() || (!mApp->HasFinishedAdventure() && mApp->mPlayerInfo->GetLevel() < 42);
  }
  if (theStoreItem == StoreItem::STORE_ITEM_PLANT_GLOOMSHROOM) {
    return mApp->IsTrialStageLocked() || (!mApp->HasFinishedAdventure() && mApp->mPlayerInfo->GetLevel() < 35);
  }
  if (theStoreItem == StoreItem::STORE_ITEM_PLANT_CATTAIL) {
    return mApp->IsTrialStageLocked() || (!mApp->HasFinishedAdventure() && mApp->mPlayerInfo->GetLevel() < 35);
  }
  if (theStoreItem == StoreItem::STORE_ITEM_PLANT_SPIKEROCK) {
    return !mApp->HasFinishedAdventure() && mApp->mPlayerInfo->GetLevel() < 41;
  }
  if (theStoreItem == StoreItem::STORE_ITEM_PLANT_GOLD_MAGNET) {
    return !mApp->HasFinishedAdventure() && mApp->mPlayerInfo->GetLevel() < 41;
  }
  if (theStoreItem == StoreItem::STORE_ITEM_PLANT_WINTERMELON || theStoreItem == StoreItem::STORE_ITEM_PLANT_COBCANNON ||
      theStoreItem == StoreItem::STORE_ITEM_PLANT_IMITATER || theStoreItem == StoreItem::STORE_ITEM_FIRSTAID) {
    return !mApp->HasFinishedAdventure();
  }
  return false;
}

void StoreScreen::GetStorePosition(int theSpotIndex, int &thePosX, int &thePosY) {
  if (theSpotIndex <= 3) {
    thePosX = STORESCREEN_ITEMOFFSET_1_X + STORESCREEN_ITEMSIZE * theSpotIndex;
    thePosY = STORESCREEN_ITEMOFFSET_1_Y;
  } else {
    thePosX = STORESCREEN_ITEMOFFSET_2_X + STORESCREEN_ITEMSIZE * (theSpotIndex - 4);
    thePosY = STORESCREEN_ITEMOFFSET_2_Y;
  }
}

void StoreScreen::DrawItemIcon(Graphics *g, int theItemPosition, StoreItem theItemType, bool theIsForHighlight) {
  if (theIsForHighlight) {
    g->SetDrawMode(Graphics::DRAWMODE_ADDITIVE);
    g->SetColor(Color(255, 255, 255, 96));
    g->SetColorizeImages(true);
  }

  int aPosX = 0;
  int aPosY = 0;
  GetStorePosition(theItemPosition, aPosX, aPosY);
  if (theItemType == StoreItem::STORE_ITEM_PACKET_UPGRADE) {
    g->SetColor(Color(255, 255, 255, 32));
    g->DrawImage(Sexy::IMAGE_STORE_PACKETUPGRADE, aPosX - 7, aPosY + 7);
    if (theIsForHighlight) {
      g->SetDrawMode(Graphics::DRAWMODE_NORMAL);
      g->SetColorizeImages(false);
    }
    int aNumSlots = mApp->mPlayerInfo->mPurchases[StoreItem::STORE_ITEM_PACKET_UPGRADE] + 7;
    aNumSlots = std::clamp(aNumSlots, 7, 10);
    std::string const aSlotText = TodReplaceNumberString("[STORE_UPGRADE_SLOTS]", "{SLOTS}", aNumSlots);
    Rect const aRect(aPosX, aPosY + 6, 55, 70);
    TodDrawStringWrapped(g, aSlotText, aRect, Sexy::FONT_HOUSEOFTERROR16, Color::WHITE,
                         DrawStringJustification::DS_ALIGN_CENTER_VERTICAL_MIDDLE);
  } else if (theItemType == StoreItem::STORE_ITEM_POOL_CLEANER) {
    g->DrawImage(Sexy::IMAGE_ICON_POOLCLEANER, aPosX + 1, aPosY + 7);
  } else if (theItemType == StoreItem::STORE_ITEM_RAKE) {
    g->DrawImage(Sexy::IMAGE_ICON_RAKE, aPosX - 5, aPosY + 10);
  } else if (theItemType == StoreItem::STORE_ITEM_ROOF_CLEANER) {
    g->DrawImage(Sexy::IMAGE_ICON_ROOFCLEANER, aPosX, aPosY + 28);
  } else if (theItemType == StoreItem::STORE_ITEM_PLANT_IMITATER) {
    g->DrawImage(Sexy::IMAGE_IMITATERSEED, aPosX, aPosY);
  } else if (theItemType == StoreItem::STORE_ITEM_MUSHROOM_GARDEN) {
    g->DrawImage(Sexy::IMAGE_STORE_MUSHROOMGARDENICON, aPosX - 8, aPosY + 2);
  } else if (theItemType == StoreItem::STORE_ITEM_AQUARIUM_GARDEN) {
    g->DrawImage(Sexy::IMAGE_STORE_AQUARIUMGARDENICON, aPosX - 8, aPosY + 2);
  } else if (theItemType == StoreItem::STORE_ITEM_TREE_OF_WISDOM) {
    g->DrawImage(Sexy::IMAGE_STORE_TREEOFWISDOMICON, aPosX - 8, aPosY + 2);
  } else if (theItemType == StoreItem::STORE_ITEM_FIRSTAID) {
    g->DrawImage(Sexy::IMAGE_STORE_FIRSTAIDWALLNUTICON, aPosX - 1, aPosY + 13);
  } else if (theItemType == StoreItem::STORE_ITEM_PVZ) {
    g->DrawImage(Sexy::IMAGE_STORE_PVZICON, aPosX, aPosY - 9);
  } else if (theItemType == StoreItem::STORE_ITEM_TREE_FOOD) {
    g->DrawImage(Sexy::IMAGE_TREEFOOD, aPosX - 11, aPosY - 2);
  } else if (theItemType == StoreItem::STORE_ITEM_STINKY_THE_SNAIL) {
    g->DrawImage(Sexy::IMAGE_REANIM_STINKY_TURN3, aPosX - 24, aPosY + 14);
  } else if (theItemType == StoreItem::STORE_ITEM_GOLD_WATERINGCAN) {
    g->DrawImage(Sexy::IMAGE_WATERINGCANGOLD, aPosX - 14, aPosY - 4);
  } else if (theItemType == StoreItem::STORE_ITEM_FERTILIZER) {
    g->DrawImage(Sexy::IMAGE_FERTILIZER, aPosX - 11, aPosY - 2);
    TodDrawString(g, "x5", aPosX + 54, aPosY + 62, Sexy::FONT_HOUSEOFTERROR16, Color::WHITE, DrawStringJustification::DS_ALIGN_RIGHT);
  } else if (theItemType == StoreItem::STORE_ITEM_PHONOGRAPH) {
    g->DrawImage(Sexy::IMAGE_PHONOGRAPH, aPosX - 12, aPosY + 3);
  } else if (theItemType == StoreItem::STORE_ITEM_BUG_SPRAY) {
    g->DrawImage(Sexy::IMAGE_BUG_SPRAY, aPosX - 12, aPosY + 3);
    TodDrawString(g, "x5", aPosX + 54, aPosY + 62, Sexy::FONT_HOUSEOFTERROR16, Color::WHITE, DrawStringJustification::DS_ALIGN_RIGHT);
  } else if (theItemType == StoreItem::STORE_ITEM_GARDENING_GLOVE) {
    g->DrawImage(Sexy::IMAGE_ZEN_GARDENGLOVE, aPosX - 12, aPosY + 3);
  } else if (theItemType == StoreItem::STORE_ITEM_WHEEL_BARROW) {
    g->DrawImage(Sexy::IMAGE_ZEN_WHEELBARROW, aPosX - 12, aPosY + 3);
  } else if (IsPottedPlant(theItemType)) {
    mApp->mZenGarden->DrawPottedPlantIcon(g, aPosX, aPosY, &mPottedPlantSpecs);
  } else {
    DrawSeedPacket(g, aPosX, aPosY, SeedType::FromIndex(static_cast<int>(theItemType) + SeedType::Of<Plants::GatlingPea>().GetIndex()), SeedType(), 0, 255, false, false);
  }

  g->SetDrawMode(Graphics::DRAWMODE_NORMAL);
  g->SetColorizeImages(false);
}

void StoreScreen::DrawItem(Graphics *g, int theItemPosition, StoreItem theItemType) {
  if (IsItemUnavailable(theItemType)) {
    return;
  }

  DrawItemIcon(g, theItemPosition, theItemType, false);

  int aPosX = 0;
  int aPosY = 0;
  GetStorePosition(theItemPosition, aPosX, aPosY);
  if (theItemType != StoreItem::STORE_ITEM_PVZ) {
    g->DrawImage(Sexy::IMAGE_STORE_PRICETAG, aPosX - 3, aPosY + 70);
    std::string const aCostString = LawnApp::GetMoneyString(GetItemCost(*mApp->mPlayerInfo, theItemType));
    TodDrawString(g, aCostString, aPosX + 23, aPosY + 85, Sexy::FONT_BRIANNETOD12, Color::BLACK, DrawStringJustification::DS_ALIGN_CENTER);
  }
  if (IsComingSoon(theItemType)) {
    Rect aRect(aPosX, aPosY, 60, 70);
    if (theItemType == StoreItem::STORE_ITEM_PLANT_TWINSUNFLOWER || theItemType == StoreItem::STORE_ITEM_PACKET_UPGRADE) {
      aRect.mX -= 4;
    }
    TodDrawStringWrapped(g, "[COMING_SOON]", aRect, Sexy::FONT_HOUSEOFTERROR16, Color(255, 0, 0),
                         DrawStringJustification::DS_ALIGN_CENTER_VERTICAL_MIDDLE);
  } else if (IsItemSoldOut(theItemType)) {
    Rect const aRect(aPosX, aPosY, 50, 70);
    TodDrawStringWrapped(g, "[SOLD_OUT]", aRect, Sexy::FONT_HOUSEOFTERROR16, Color(255, 0, 0),
                         DrawStringJustification::DS_ALIGN_CENTER_VERTICAL_MIDDLE);
  } else if (mMouseOverItem == theItemType) {
    if (static_cast<int>(theItemType) >= 0 && static_cast<int>(theItemType) <= 8) {
      g->DrawImage(Sexy::IMAGE_SEEDPACKETFLASH, aPosX, aPosY);
    } else {
      DrawItemIcon(g, theItemPosition, theItemType, true);
    }
  }
}

void StoreScreen::Draw(Graphics *g) {
  mDrawnOnce = true;

  int const aStoreSignPosY = TodAnimateCurve(50, 110, mStoreTime, -150, 0, TodCurves::CURVE_EASE_IN_OUT);
  if (mApp->IsNight()) {
    mApp->DrawBackground(g, Sexy::IMAGE_STORE_BACKGROUNDNIGHT);
  } else {
    mApp->DrawBackground(g, Sexy::IMAGE_STORE_BACKGROUND);
  }

  const int aCarX = mShakeX + 196;
  const int aCarY = mShakeY + 138;
  g->DrawImage(mApp->IsNight() ? Sexy::IMAGE_STORE_CAR_NIGHT : Sexy::IMAGE_STORE_CAR, aCarX, aCarY);
  if ((mHatchTimer == 0) && mHatchOpen) {
    g->DrawImage(Sexy::IMAGE_STORE_HATCHBACKOPEN, mShakeX + 299, mShakeY);
  } else {
    g->DrawImage(Sexy::IMAGE_STORE_CARCLOSED, aCarX, aCarY);
    if (mApp->IsNight()) {
      g->DrawImage(Sexy::IMAGE_STORE_CARCLOSED_NIGHT, aCarX, aCarY);
    }
  }
  g->DrawImage(Sexy::IMAGE_STORE_SIGN, 285, aStoreSignPosY);

  Graphics aCrazyDave = Graphics(*g);
  aCrazyDave.mTransX -= 42.0f;
  aCrazyDave.mTransY += 68.0f;
  mApp->DrawCrazyDave(&aCrazyDave);

  if ((mHatchTimer == 0) && mHatchOpen) {
    for (int i = 0; i < MAX_PAGE_SPOTS; i++) {
      StoreItem const aStoreItem = GetStoreItemType(i);
      if (aStoreItem != StoreItem::STORE_ITEM_INVALID) {
        DrawItem(g, i, aStoreItem);
      }
    }
  }

  g->DrawImage(Sexy::IMAGE_COINBANK, STORESCREEN_COINBANK_X, STORESCREEN_COINBANK_Y);
  g->SetColor(Color(180, 255, 90));
  g->SetFont(Sexy::FONT_CONTINUUMBOLD14);
  std::string const aCoinLabel = LawnApp::GetMoneyString(mApp->mPlayerInfo->mCoins);
  g->DrawString(aCoinLabel, STORESCREEN_COINBANK_X + 116 - Sexy::FONT_CONTINUUMBOLD14->StringWidth(aCoinLabel), STORESCREEN_COINBANK_Y + 24);

  if (!mPrevButton->mDisabled) {
    int aNumPages = 0;
    for (StorePages const aPage : EnumRange(StorePages::STORE_PAGE_SLOT_UPGRADES, StorePages::NUM_STORE_PAGES)) {
      if (IsPageShown(aPage)) {
        aNumPages++;
      }
    }

    std::string const aPageString = TodReplaceNumberString(TodReplaceNumberString("[STORE_PAGE]", "{PAGE}", static_cast<int>(mPage) + 1), "{NUM_PAGES}", aNumPages);
    TodDrawString(g, aPageString, STORESCREEN_PAGESTRING_X, STORESCREEN_PAGESTRING_Y, Sexy::FONT_BRIANNETOD12, Color(80, 80, 80), DrawStringJustification::DS_ALIGN_CENTER);
  }
}

void StoreScreen::DrawOverlay(Graphics *g) {
  for (Coin *aCoin : LivePoolObjects(mCoins)) {
    aCoin->Draw(g);
  }
}

void StoreScreen::SetBubbleText(int theCrazyDaveMessage, int theTime, bool theClickToContinue) {
  mApp->CrazyDaveTalkIndex(theCrazyDaveMessage);
  mBubbleCountDown = theTime;
  mBubbleClickToContinue = theClickToContinue;
}

namespace {

struct ItemMessage {
  StoreItem mStoreItem;
  int mMessageIndex;
};

// What Crazy Dave says about an item
constexpr auto ITEM_MESSAGES = std::to_array<ItemMessage>({
    {StoreItem::STORE_ITEM_PLANT_GATLINGPEA, 2000},
    {StoreItem::STORE_ITEM_PLANT_TWINSUNFLOWER, 2001},
    {StoreItem::STORE_ITEM_PLANT_GLOOMSHROOM, 2002},
    {StoreItem::STORE_ITEM_PLANT_CATTAIL, 2003},
    {StoreItem::STORE_ITEM_PLANT_WINTERMELON, 2004},
    {StoreItem::STORE_ITEM_PLANT_GOLD_MAGNET, 2005},
    {StoreItem::STORE_ITEM_PLANT_SPIKEROCK, 2006},
    {StoreItem::STORE_ITEM_PLANT_COBCANNON, 2007},
    {StoreItem::STORE_ITEM_PLANT_IMITATER, 2008},
    {StoreItem::STORE_ITEM_BONUS_LAWN_MOWER, 2009},
    {StoreItem::STORE_ITEM_POTTED_MARIGOLD_1, 2010},
    {StoreItem::STORE_ITEM_POTTED_MARIGOLD_2, 2010},
    {StoreItem::STORE_ITEM_POTTED_MARIGOLD_3, 2010},
    {StoreItem::STORE_ITEM_GOLD_WATERINGCAN, 2019},
    {StoreItem::STORE_ITEM_FERTILIZER, 2020},
    {StoreItem::STORE_ITEM_BUG_SPRAY, 2022},
    {StoreItem::STORE_ITEM_PHONOGRAPH, 2021},
    {StoreItem::STORE_ITEM_GARDENING_GLOVE, 2023},
    {StoreItem::STORE_ITEM_MUSHROOM_GARDEN, 2032},
    {StoreItem::STORE_ITEM_WHEEL_BARROW, 2024},
    {StoreItem::STORE_ITEM_STINKY_THE_SNAIL, 2025},
    {StoreItem::STORE_ITEM_POOL_CLEANER, 2026},
    {StoreItem::STORE_ITEM_ROOF_CLEANER, 2027},
    {StoreItem::STORE_ITEM_RAKE, 2028},
    {StoreItem::STORE_ITEM_AQUARIUM_GARDEN, 2029},
    {StoreItem::STORE_ITEM_TREE_OF_WISDOM, 2030},
    {StoreItem::STORE_ITEM_TREE_FOOD, 2031},
    {StoreItem::STORE_ITEM_FIRSTAID, 2033},
    {StoreItem::STORE_ITEM_PVZ, 2034},
    {StoreItem::STORE_ITEM_CHOCOLATE, -1},
});

} // namespace

void StoreScreen::UpdateMouse() {
  mMouseOverItem = StoreItem::STORE_ITEM_INVALID;
  if (!CanInteractWithButtons()) {
    return;
  }

  const int aMouseX = mApp->mWidgetManager->mLastMouseX - mX;
  const int aMouseY = mApp->mWidgetManager->mLastMouseY - mY;
  mMouseOverItem = FindItemAt(aMouseX, aMouseY);
  bool const aShowFinger = mMouseOverItem != StoreItem::STORE_ITEM_INVALID && ShowItemMessage(mMouseOverItem);

  mApp->SetCursor(mBackButton->mIsOver || mPrevButton->mIsOver || mNextButton->mIsOver || aShowFinger
                      ? CURSOR_HAND
                      : CURSOR_POINTER);
}

StoreItem StoreScreen::FindItemAt(int x, int y) const {
  for (int aItemPos = 0; aItemPos < MAX_PAGE_SPOTS; aItemPos++) {
    StoreItem const aItemType = GetStoreItemType(aItemPos);
    if (aItemType == StoreItem::STORE_ITEM_INVALID || IsItemUnavailable(aItemType)) {
      continue;
    }

    int aItemX = 0;
    int aItemY = 0;
    GetStorePosition(aItemPos, aItemX, aItemY);
    if (Rect(aItemX, aItemY, 50, 87).Contains(x, y)) {
      return aItemType;
    }
  }
  return StoreItem::STORE_ITEM_INVALID;
}

int StoreScreen::GetItemMessage(StoreItem theStoreItem) const {
  if (theStoreItem == StoreItem::STORE_ITEM_PACKET_UPGRADE) {
    int const aNumUpgrades = mApp->mPlayerInfo->mPurchases[StoreItem::STORE_ITEM_PACKET_UPGRADE];
    return aNumUpgrades < 4 ? aNumUpgrades + 2011 : 2014;
  }

  const auto *aMessage = std::ranges::find(ITEM_MESSAGES, theStoreItem, &ItemMessage::mStoreItem);
  if (aMessage == ITEM_MESSAGES.end()) {
    TOD_ASSERT(false);
    return -1;
  }
  return aMessage->mMessageIndex;
}

// Returns whether the item under the mouse can be clicked
bool StoreScreen::ShowItemMessage(StoreItem theStoreItem) {
  int const aMessageIndex = GetItemMessage(theStoreItem);
  if (mApp->mCrazyDaveMessageIndex != aMessageIndex) {
    SetBubbleText(aMessageIndex, 100, false);
  } else {
    mBubbleCountDown = 100;
  }

  return IsFullVersionOnly(theStoreItem) ||
         (!IsItemSoldOut(theStoreItem) && !IsItemUnavailable(theStoreItem) && !IsComingSoon(theStoreItem));
}

void StoreScreen::StorePreload() const {
  ReanimatorEnsureDefinitionLoaded(ReanimationType::REANIM_CRAZY_DAVE, true);
  ReanimatorEnsureDefinitionLoaded(ReanimationType::REANIM_ZENGARDEN_FERTILIZER, true);
  mApp->CrazyDaveEnter();

  Plant::PreloadPlantResources(SeedType::Of<Plants::Garlic>());
  Plant::PreloadPlantResources(SeedType::Of<Plants::TwinSunflower>());

  if (mApp->HasFinishedAdventure()) {
    Plant::PreloadPlantResources(SeedType::Of<Plants::GloomShroom>());
    Plant::PreloadPlantResources(SeedType::Of<Plants::Cattail>());
    Plant::PreloadPlantResources(SeedType::Of<Plants::WinterMelon>());
    Plant::PreloadPlantResources(SeedType::Of<Plants::GoldMagnet>());
    Plant::PreloadPlantResources(SeedType::Of<Plants::Spikerock>());
    Plant::PreloadPlantResources(SeedType::Of<Plants::CobCannon>());
    Plant::PreloadPlantResources(SeedType::Of<Plants::Imitater>());
  }
}

bool StoreScreen::CanInteractWithButtons() const {
  return mStoreTime >= 120 && !mBubbleClickToContinue && mHatchTimer <= 0 && !mWaitForDialog && !mInCutscene;
}

void StoreScreen::Update() {
  mApp->mMusic->MakeSureMusicIsPlaying(MusicTune::MUSIC_TUNE_TITLE_CRAZY_DAVE_MAIN_THEME);
  mApp->UpdateCrazyDave();

  for (Coin *aCoin : LivePoolObjects(mCoins)) {
    aCoin->Update();
  }

  if (mWaitForDialog) {
    return;
  }

  if (mApp->mCrazyDaveState == CrazyDaveState::CRAZY_DAVE_OFF) {
    if (mDrawnOnce) {
      StorePreload();
    }
    return;
  }

  mStoreTime++;
  if (mApp->mCrazyDaveState != CrazyDaveState::CRAZY_DAVE_ENTERING) {
    UpdateCutscene();

    if (mHatchTimer > 0) {
      UpdateHatch();
    } else if (mStartDialog != -1) {
      SetBubbleText(mStartDialog, 0, true);
      mStartDialog = -1;
    } else if (!mBubbleClickToContinue) {
      if (mBubbleCountDown > 0) {
        UpdateBubble();
      } else {
        UpdateAmbientSpeech();
      }
    }
  }

  UpdateMouse();
  if (CanInteractWithButtons() && mTrialLockedWhenStoreOpened && !mApp->IsTrialStageLocked()) {
    mPurchasedFullVersion = true;
    mResult = Dialog::ID_OK;
  } else {
    Dialog::Update();
    MarkDirty();
  }
}

// Crazy Dave's speech for buying every plant
void StoreScreen::UpdateCutscene() {
  if (mApp->mCrazyDaveMessageIndex < 4000 || mApp->mCrazyDaveMessageIndex >= 4004) {
    return;
  }

  if (mBubbleCountDown <= 100) {
    mApp->mCrazyDaveMessageIndex++;
    SetBubbleText(mApp->mCrazyDaveMessageIndex, 300, false);
  }
  if (mApp->mCrazyDaveMessageIndex == 4004) {
    mApp->mAchievements->GiveAchievement(AchievementID::ACHIEVEMENT_MORTICULTURALIST, true);
    mInCutscene = false;
    EnableButtons(true);
  }
}

void StoreScreen::UpdateHatch() {
  mHatchTimer--;
  ShakeButtons(-mShakeX, -mShakeY);

  if (mHatchTimer == 0) {
    EnableButtons(true);
    mShakeX = 0;
    mShakeY = 0;
  } else {
    mShakeX = 0;
    if (mHatchTimer > 35) {
      mShakeY = RandRangeInt(1, 3);
    } else {
      mShakeY = 0;
    }
  }

  ShakeButtons(mShakeX, mShakeY);
}

void StoreScreen::ShakeButtons(int theDeltaX, int theDeltaY) const {
  for (NewLawnButton *aButton : {mBackButton.get(), mPrevButton.get(), mNextButton.get()}) {
    aButton->mX += theDeltaX;
    aButton->mY += theDeltaY;
  }
}

void StoreScreen::UpdateBubble() {
  mBubbleCountDown--;
  if (mBubbleCountDown != 0) {
    return;
  }

  if (mApp->mSoundSystem->IsFoleyPlaying(FoleyType::FOLEY_CRAZY_DAVE_SHORT) ||
      mApp->mSoundSystem->IsFoleyPlaying(FoleyType::FOLEY_CRAZY_DAVE_LONG) ||
      mApp->mSoundSystem->IsFoleyPlaying(FoleyType::FOLEY_CRAZY_DAVE_EXTRA_LONG)) {
    mBubbleCountDown = 1;
  } else {
    mApp->CrazyDaveStopTalking();
  }
}

void StoreScreen::UpdateAmbientSpeech() {
  mAmbientSpeechCountDown--;
  if (mAmbientSpeechCountDown > 0) {
    return;
  }

  std::array<TodWeightedItem<int>, 4> aPickArray;
  for (int i = 0; i < 4; i++) {
    int const aMessage = 2015 + i;
    aPickArray[i].mItem = aMessage;
    if (mPreviousAmbientSpeechIndex == aMessage) {
      aPickArray[i].mWeight = 0;
    } else if (i == 3) {
      aPickArray[i].mWeight = mApp->HasFinishedAdventure() ? 20 : 0;
    } else {
      aPickArray[i].mWeight = 100;
    }
  }

  int const aDaveMessage = TodPickFromWeightedArray(std::span(aPickArray).first(aPickArray.size()));
  mPreviousAmbientSpeechIndex = aDaveMessage;
  SetBubbleText(aDaveMessage, 800, false);
  mAmbientSpeechCountDown = RandRangeInt(500, 1000);
}

void StoreScreen::AddedToManager(WidgetManager *theWidgetManager) {
  Dialog::AddedToManager(theWidgetManager);
  AddWidget(mBackButton.get());
  AddWidget(mPrevButton.get());
  AddWidget(mNextButton.get());
  AddWidget(mOverlayWidget.get());
}

void StoreScreen::RemovedFromManager(WidgetManager *theWidgetManager) {
  Dialog::RemovedFromManager(theWidgetManager);
  RemoveWidget(mBackButton.get());
  RemoveWidget(mPrevButton.get());
  RemoveWidget(mNextButton.get());
  RemoveWidget(mOverlayWidget.get());
  mApp->CrazyDaveDie();
}

void StoreScreen::ButtonPress(int theId) {
  if (theId != StoreScreen::STORE_SCREEN_PREV && theId != StoreScreen::STORE_SCREEN_NEXT) {
    mApp->PlaySample(Sexy::SOUND_BUTTONCLICK);
  }
}

bool StoreScreen::IsPageShown(StorePages thePage) const {
  if (mApp->IsTrialStageLocked()) {
    return thePage == StorePages::STORE_PAGE_SLOT_UPGRADES;
  }
  if (mApp->HasFinishedAdventure()) {
    return true;
  }
  if (thePage == StorePages::STORE_PAGE_PLANT_UPGRADES) {
    return mApp->mPlayerInfo->mLevel >= 42;
  }
  if (thePage == StorePages::STORE_PAGE_ZEN1) {
    return mApp->mPlayerInfo->mLevel >= 45;
  }
  return thePage != StorePages::STORE_PAGE_ZEN2;
}

void StoreScreen::ButtonDepress(int theId) {
  if (theId == StoreScreen::STORE_SCREEN_BACK) {
    mResult = 1000;
  } else if (theId == StoreScreen::STORE_SCREEN_PREV || theId == StoreScreen::STORE_SCREEN_NEXT) {
    mHatchTimer = 50;
    mApp->PlaySample(Sexy::SOUND_HATCHBACK_CLOSE);
    mBubbleCountDown = 0;
    mApp->CrazyDaveStopTalking();
    EnableButtons(false);
    do {
      if (theId == StoreScreen::STORE_SCREEN_PREV) {
        mPage = mPage <= StorePages::STORE_PAGE_SLOT_UPGRADES ? StorePages::STORE_PAGE_ZEN2
                                                              : static_cast<StorePages>(static_cast<int>(mPage) - 1);
      } else {
        mPage = mPage >= StorePages::STORE_PAGE_ZEN2 ? StorePages::STORE_PAGE_SLOT_UPGRADES
                                                     : static_cast<StorePages>(static_cast<int>(mPage) + 1);
      }
    } while (!IsPageShown(mPage));
  }
}

void StoreScreen::KeyChar(SexyChar theChar) {
  if (mBubbleClickToContinue && (theChar == ' ' || theChar == '\r')) {
    AdvanceCrazyDaveDialog();
  }
}

int StoreScreen::GetItemCost(const PlayerInfo &thePlayer, StoreItem theStoreItem) {
  if (theStoreItem == StoreItem::STORE_ITEM_BONUS_LAWN_MOWER) {
    return (thePlayer.mPurchases[StoreItem::STORE_ITEM_BONUS_LAWN_MOWER] != 0) ? 500 : 200;
  }
  switch (theStoreItem) {
  case StoreItem::STORE_ITEM_PLANT_GATLINGPEA:
  case StoreItem::STORE_ITEM_PLANT_TWINSUNFLOWER:
    return 500;
  case StoreItem::STORE_ITEM_PLANT_GLOOMSHROOM:
    return 750;
  case StoreItem::STORE_ITEM_PLANT_CATTAIL:
  case StoreItem::STORE_ITEM_PLANT_WINTERMELON:
    return 1000;
  case StoreItem::STORE_ITEM_PLANT_GOLD_MAGNET:
    return 300;
  case StoreItem::STORE_ITEM_PLANT_SPIKEROCK:
    return 750;
  case StoreItem::STORE_ITEM_PLANT_COBCANNON:
    return 2000;
  case StoreItem::STORE_ITEM_PLANT_IMITATER:
    return 3000;
  case StoreItem::STORE_ITEM_POTTED_MARIGOLD_1:
  case StoreItem::STORE_ITEM_POTTED_MARIGOLD_2:
  case StoreItem::STORE_ITEM_POTTED_MARIGOLD_3:
    return 250;
  case StoreItem::STORE_ITEM_GOLD_WATERINGCAN:
    return 1000;
  case StoreItem::STORE_ITEM_FERTILIZER:
    return 75;
  case StoreItem::STORE_ITEM_BUG_SPRAY:
    return 100;
  case StoreItem::STORE_ITEM_PHONOGRAPH:
    return 1500;
  case StoreItem::STORE_ITEM_GARDENING_GLOVE:
    return 100;
  case StoreItem::STORE_ITEM_MUSHROOM_GARDEN:
    return 3000;
  case StoreItem::STORE_ITEM_WHEEL_BARROW:
    return 20;
  case StoreItem::STORE_ITEM_STINKY_THE_SNAIL:
    return 300;
  case StoreItem::STORE_ITEM_PACKET_UPGRADE: {
    int const aPurchase = thePlayer.mPurchases[StoreItem::STORE_ITEM_PACKET_UPGRADE];
    constexpr std::array COSTS = {75, 500, 2000};
    return aPurchase >= 0 && aPurchase < static_cast<int>(COSTS.size()) ? COSTS[aPurchase] : 8000;
  }
  case StoreItem::STORE_ITEM_POOL_CLEANER:
    return 100;
  case StoreItem::STORE_ITEM_ROOF_CLEANER:
    return 300;
  case StoreItem::STORE_ITEM_RAKE:
    return 20;
  case StoreItem::STORE_ITEM_AQUARIUM_GARDEN:
    return 3000;
  case StoreItem::STORE_ITEM_TREE_OF_WISDOM:
    return 1000;
  case StoreItem::STORE_ITEM_TREE_FOOD:
    return 250;
  case StoreItem::STORE_ITEM_FIRSTAID:
    return 200;
  default:
    TOD_ASSERT(false);
    return 0;
  }
}

bool StoreScreen::CanAffordItem(StoreItem theStoreItem) const {
  return mApp->mPlayerInfo->mCoins >= GetItemCost(*mApp->mPlayerInfo, theStoreItem);
}

void StoreScreen::PurchaseItem(StoreItem theStoreItem) {
  if (static_cast<int>(theStoreItem) < 0 || static_cast<int>(theStoreItem) >= MAX_PURCHASES) {
    return;
  }

  mApp->SetCursor(CURSOR_POINTER);
  mBubbleCountDown = 0;
  mApp->CrazyDaveStopTalking();
  if (!CanAffordItem(theStoreItem)) {
    ShowDialog(Dialogs::DIALOG_NOT_ENOUGH_MONEY, "[NOT_ENOUGH_MONEY]", "[CANNOT_AFFORD_ITEM]");
    return;
  }
  if (!AskYesNo("[BUY_ITEM_HEADER]", "[BUY_ITEM]")) {
    return;
  }

  mApp->mPlayerInfo->AddCoins(-GetItemCost(*mApp->mPlayerInfo, theStoreItem));
  ApplyPurchase(theStoreItem);

  if (theStoreItem == StoreItem::STORE_ITEM_FIRSTAID) {
    SetBubbleText(3400, 800, false);
  }

  if (mApp->mSeedChooserScreen) {
    mApp->mSeedChooserScreen->UpdateAfterPurchase();
  }

  if (theStoreItem >= StoreItem::STORE_ITEM_PLANT_GATLINGPEA && theStoreItem <= StoreItem::STORE_ITEM_PLANT_IMITATER) {
    StartCutsceneIfAllPlantsOwned();
  }

  mApp->WriteCurrentUserConfig();
}

int StoreScreen::WaitForDialog(Dialog &theDialog) {
  mWaitForDialog = true;
  int const aResult = theDialog.WaitForResult(true);
  mWaitForDialog = false;
  return aResult;
}

bool StoreScreen::AskYesNo(const std::string &theHeader, const std::string &theBody) {
  LawnDialog *aDialog = static_cast<LawnDialog *>(mApp->DoDialog(static_cast<int>(Dialogs::DIALOG_STORE_PURCHASE), true, theHeader,
                                                                 theBody, "", BUTTONS_YES_NO));
  aDialog->mLawnYesButton->SetLabel("[DIALOG_BUTTON_YES]");
  aDialog->mLawnNoButton->SetLabel("[DIALOG_BUTTON_NO]");
  return WaitForDialog(*aDialog) == ID_OK;
}

void StoreScreen::ShowDialog(Dialogs theDialogType, const std::string &theHeader, const std::string &theBody) {
  WaitForDialog(*mApp->DoDialog(static_cast<int>(theDialogType), true, theHeader, theBody, "[DIALOG_BUTTON_OK]", BUTTONS_FOOTER));
}

void StoreScreen::ApplyPurchase(StoreItem theStoreItem) {
  int &aPurchases = mApp->mPlayerInfo->mPurchases[theStoreItem];
  switch (theStoreItem) {
  case StoreItem::STORE_ITEM_PACKET_UPGRADE:
    PurchasePacketUpgrade();
    break;
  case StoreItem::STORE_ITEM_BONUS_LAWN_MOWER:
    aPurchases++;
    break;
  case StoreItem::STORE_ITEM_RAKE:
    aPurchases = 3;
    break;
  case StoreItem::STORE_ITEM_STINKY_THE_SNAIL:
    mApp->mPlayerInfo->mLastStinkyWakeTime = std::time(nullptr);
    break;
  case StoreItem::STORE_ITEM_FERTILIZER:
  case StoreItem::STORE_ITEM_BUG_SPRAY:
    AddConsumables(theStoreItem, 5);
    break;
  case StoreItem::STORE_ITEM_TREE_FOOD:
    AddConsumables(theStoreItem, 1);
    break;
  case StoreItem::STORE_ITEM_TREE_OF_WISDOM:
    PurchaseTreeOfWisdom();
    break;
  default:
    if (IsPottedPlant(theStoreItem)) {
      PurchasePottedPlant(theStoreItem);
      break;
    }
    TOD_ASSERT(theStoreItem >= StoreItem::STORE_ITEM_PLANT_GATLINGPEA && theStoreItem < (StoreItem)MAX_PURCHASES);
    aPurchases = 1;
    break;
  }
}

void StoreScreen::AddConsumables(StoreItem theStoreItem, int theCount) const {
  int &aPurchases = mApp->mPlayerInfo->mPurchases[theStoreItem];
  aPurchases = std::max(aPurchases, PURCHASE_COUNT_OFFSET) + theCount;
}

void StoreScreen::PurchasePacketUpgrade() {
  int const aNumUpgrades = ++mApp->mPlayerInfo->mPurchases[StoreItem::STORE_ITEM_PACKET_UPGRADE];
  ShowDialog(Dialogs::DIALOG_UPGRADED, "[MORE_SLOTS]",
             StrFormat(TodStringTranslate("[NOW_YOU_CAN_CHOOSE_X_SEEDS]").c_str(), 6 + aNumUpgrades));

  if (mApp->mBoard) {
    mApp->mBoard->mSeedBank->UpdateWidth();
  }
}

void StoreScreen::PurchaseTreeOfWisdom() {
  mApp->mPlayerInfo->mPurchases[StoreItem::STORE_ITEM_TREE_OF_WISDOM] = 1;
  mApp->mPlayerInfo->mChallengeRecords[GameMode::GAMEMODE_TREE_OF_WISDOM] = 1;

  if (AskYesNo("[VISIT_TREE_HEADER]", "[VISIT_TREE_BODY]")) {
    mGoToTreeNow = true;
    mResult = ID_OK;
  }
}

void StoreScreen::PurchasePottedPlant(StoreItem theStoreItem) {
  mApp->mZenGarden->AddPottedPlant(&mPottedPlantSpecs);
  mPottedPlantSpecs.InitializePottedPlant(SeedType::Of<Plants::Marigold>());
  mPottedPlantSpecs.mDrawVariation =
      static_cast<DrawVariation>(RandRangeInt(static_cast<int>(DrawVariation::VARIATION_MARIGOLD_WHITE), static_cast<int>(DrawVariation::VARIATION_MARIGOLD_LIGHT_GREEN)));
  mApp->mPlayerInfo->mPurchases[theStoreItem] = GetCurrentDaysSince2000();
}

void StoreScreen::StartCutsceneIfAllPlantsOwned() {
  for (SeedType const aSeedType : SeedType::Range(SeedType::Of<Plants::GatlingPea>(), SeedType::Of<Plants::ExplodeONut>())) {
    if (!mApp->SeedTypeAvailable(aSeedType)) {
      return;
    }
  }

  mInCutscene = true;
  SetBubbleText(4000, 300, false);
  EnableButtons(false);
}

void StoreScreen::AdvanceCrazyDaveDialog() {
  if (!mBubbleClickToContinue) {
    return;
  }

  if (mApp->mCrazyDaveMessageIndex == 3100) {
    mHatchTimer = 150;
    mHatchOpen = true;
    mApp->PlaySample(Sexy::SOUND_HATCHBACK_OPEN);
  }
  if (!mApp->AdvanceCrazyDaveText()) {
    mApp->CrazyDaveStopTalking();
    mBubbleClickToContinue = false;
    mBubbleCountDown = 500;
    if (mHatchTimer == 0) {
      EnableButtons(true);
    }
  } else {
    SetBubbleText(mApp->mCrazyDaveMessageIndex, 0, true);
  }

  int const aMessage = mApp->mCrazyDaveMessageIndex;
  if (aMessage == 303 || aMessage == 606 || aMessage == 2601) {
    mHatchTimer = 150;
    mHatchOpen = true;
    mApp->PlaySample(Sexy::SOUND_HATCHBACK_OPEN);
  } else if (aMessage == 603) {
    mApp->mPlayerInfo->mNeedsMagicTacoReward = false;
    mApp->WriteCurrentUserConfig();
    mApp->PlaySample(Sexy::SOUND_DIAMOND);
    Coin *aCoin = mCoins.Add(std::make_unique<Coins::Diamond>());
    aCoin->CoinInitialize(80, 520, CoinMotion::COIN_MOTION_FROM_PRESENT);
    aCoin->mVelX = 0;
    aCoin->mVelY = -5;
  } else if (aMessage == 902 || aMessage == 1002) {
    mApp->mPlayerInfo->AddCoins(100);
  }
}

void StoreScreen::MouseDown(int x, int y, int /*theClickCount*/) {
  if (mBubbleClickToContinue) {
    AdvanceCrazyDaveDialog();
    return;
  }
  if (!CanInteractWithButtons()) {
    return;
  }
  for (int aItemPos = 0; aItemPos < MAX_PAGE_SPOTS; aItemPos++) {
    StoreItem const aItemType = GetStoreItemType(aItemPos);
    if (aItemType == StoreItem::STORE_ITEM_INVALID) {
      continue;
    }
    int aItemX = 0;
    int aItemY = 0;
    GetStorePosition(aItemPos, aItemX, aItemY);
    if (Rect(aItemX, aItemY, 50, 87).Contains(x, y)) {
      if (IsFullVersionOnly(aItemType)) {
        mWaitForDialog = true;
        mApp->LawnMessageBox(static_cast<int>(Dialogs::DIALOG_MESSAGE), "[GET_FULL_VERSION_TITLE]", "[FULL_VERSION_TO_BUY]",
                             "[DIALOG_BUTTON_OK]", "", BUTTONS_FOOTER);
        mWaitForDialog = false;
      } else if (aItemType == StoreItem::STORE_ITEM_PVZ) {
        mWaitForDialog = true;
        int const aResult = mApp->LawnMessageBox(static_cast<int>(Dialogs::DIALOG_MESSAGE), "[BUY_PVZ_TITLE]", "[BUY_PVZ_BODY]",
                                                 "[GET_FULL_VERSION_YES_BUTTON]", "[GET_FULL_VERSION_NO_BUTTON]",
                                                 BUTTONS_YES_NO);
        mWaitForDialog = false;
        if (aResult == ID_OK) {
          // Can't really buy it. You know?
        }
      } else if (!IsItemSoldOut(aItemType) && !IsItemUnavailable(aItemType) && !IsComingSoon(aItemType)) {
        PurchaseItem(aItemType);
      }
      break;
    }
  }
}

void StoreScreen::EnableButtons(bool theEnable) const {
  if (mEasyBuyingCheat || IsPageShown(StorePages::STORE_PAGE_PLANT_UPGRADES) || !theEnable) {
    mNextButton->mMouseVisible = theEnable;
    mNextButton->SetDisabled(!theEnable);
    mPrevButton->mMouseVisible = theEnable;
    mPrevButton->SetDisabled(!theEnable);
  }
  mBackButton->mMouseVisible = theEnable;
  mBackButton->SetDisabled(!theEnable);
}

void StoreScreen::SetupForIntro(int theDialogIndex) {
  mStartDialog = theDialogIndex;
  mHatchOpen = false;
  mBackButton->mLabel = TodStringTranslate("[STORE_NEXT_LEVEL_BUTTON]");
  EnableButtons(false);
}
