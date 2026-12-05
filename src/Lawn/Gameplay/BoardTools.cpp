#include "Gameplay/BoardTools.hpp"

#include <algorithm>
#include <array>
#include <format>
#include <optional>
#include <span>
#include <string>

#include "Common/ConstEnums.hpp"
#include "Common/GameConstants.hpp"
#include "Common/Resources.hpp"
#include "Gameplay/Board.hpp"
#include "Gameplay/BoardGrid.hpp"
#include "Gameplay/Challenge.hpp"
#include "Gameplay/CursorObject.hpp"
#include "Gameplay/Cutscene.hpp"
#include "Gameplay/GameModes.hpp"
#include "Gameplay/LawnGridSize.hpp"
#include "Gameplay/MessageWidget.hpp"
#include "Gameplay/ToolTipWidget.hpp"
#include "Gameplay/ZenGarden.hpp"
#include "LawnApp.hpp"
#include "Objects/Coins/UsableSeedPacket.hpp"
#include "Objects/Plant.hpp"
#include "Objects/PlantDefinition.hpp"
#include "Objects/PlantType.hpp"
#include "Objects/Plants/AllPlants.hpp"
#include "Objects/SeedPacket.hpp"
#include "Objects/Zombies/AllZombies.hpp"
#include "Save/PlayerInfo.hpp"
#include "Save/SaveContext.hpp"
#include "SexyAppFramework/Common.hpp"
#include "SexyAppFramework/Graphics.hpp"
#include "SexyAppFramework/Image.hpp"
#include "SexyAppFramework/KeyCodes.hpp"
#include "SexyAppFramework/Rect.hpp"
#include "SexyAppFramework/SexyAppBase.hpp"
#include "SexyAppFramework/WidgetManager.hpp"
#include "TodLib/Reanimator.hpp"
#include "TodLib/TodCommon.hpp"
#include "TodLib/TodDebug.hpp"
#include "TodLib/TodFoley.hpp"
#include "TodLib/TodStringFile.hpp"
#include "Widget/GameButton.hpp"
#include "Widget/SeedChooserScreen.hpp"

using namespace Sexy;

namespace {
// The tooltip of a zen garden tool button, or nullptr if theObjectType is not one
const char *GetZenToolLabel(GameObjectType theObjectType) {
  switch (theObjectType) {
  case GameObjectType::OBJECT_TYPE_WATERING_CAN:
    return "[WATERING_CAN_TOOLTIP]";
  case GameObjectType::OBJECT_TYPE_FERTILIZER:
    return "[FERTILIZER_TOOLTIP]";
  case GameObjectType::OBJECT_TYPE_BUG_SPRAY:
    return "[BUG_SPRAY_TOOLTIP]";
  case GameObjectType::OBJECT_TYPE_PHONOGRAPH:
    return "[PHONOGRAPH_TOOLTIP]";
  case GameObjectType::OBJECT_TYPE_CHOCOLATE:
    return "[CHOCOLATE_TOOLTIP]";
  case GameObjectType::OBJECT_TYPE_GLOVE:
    return "[GLOVE_TOOLTIP]";
  case GameObjectType::OBJECT_TYPE_MONEY_SIGN:
    return "[MONEY_SIGN_TOOLTIP]";
  case GameObjectType::OBJECT_TYPE_WHEELBARROW:
    return "[WHEELBARROW_TOOLTIP]";
  case GameObjectType::OBJECT_TYPE_TREE_FOOD:
    return "[TREE_FERTILIZER_TOOLTIP]";
  default:
    return nullptr;
  }
}
} // namespace

namespace {
struct SeedAdvice {
  SeedType mSeedType;
  const char *mText;
  AdviceType mAdviceType;
};

const SeedAdvice *FindSeedAdvice(std::span<const SeedAdvice> theTable, SeedType theSeedType) {
  const auto anIt = std::ranges::find(theTable, theSeedType, &SeedAdvice::mSeedType);
  return anIt == theTable.end() ? nullptr : &*anIt;
}

constexpr auto WATER_ONLY_ADVICE = std::to_array<SeedAdvice>({
    {SeedType::Of<Plants::LilyPad>(), "[ADVICE_LILYPAD_ON_WATER]", AdviceType::ADVICE_PLANT_LILYPAD_ON_WATER},
    {SeedType::Of<Plants::TangleKelp>(), "[ADVICE_TANGLEKELP_ON_WATER]", AdviceType::ADVICE_PLANT_TANGLEKELP_ON_WATER},
    {SeedType::Of<Plants::SeaShroom>(), "[ADVICE_SEASHROOM_ON_WATER]", AdviceType::ADVICE_PLANT_SEASHROOM_ON_WATER},
});

// Advice that no longer applies once something was planted
constexpr auto PLANTING_ADVICE = std::to_array<AdviceType>({
    AdviceType::ADVICE_PLANTING_NEED_SLEEPING,
    AdviceType::ADVICE_CANT_PLANT_THERE,
    AdviceType::ADVICE_PLANTING_NEEDS_GROUND,
    AdviceType::ADVICE_PLANT_NOT_ON_WATER,
    AdviceType::ADVICE_PLANT_NOT_ON_CRATER,
    AdviceType::ADVICE_PLANT_NOT_ON_GRAVE,
    AdviceType::ADVICE_PLANT_NEED_POT,
    AdviceType::ADVICE_PLANT_WRONG_ART_TYPE,
    AdviceType::ADVICE_PLANT_ONLY_ON_LILYPAD,
    AdviceType::ADVICE_PLANT_ONLY_ON_MAGNETSHROOM,
    AdviceType::ADVICE_PLANT_ONLY_ON_FUMESHROOM,
    AdviceType::ADVICE_PLANT_ONLY_ON_KERNELPULT,
    AdviceType::ADVICE_PLANT_ONLY_ON_SUNFLOWER,
    AdviceType::ADVICE_PLANT_ONLY_ON_SPIKEWEED,
    AdviceType::ADVICE_PLANT_ONLY_ON_MELONPULT,
    AdviceType::ADVICE_PLANT_ONLY_ON_REPEATERS,
    AdviceType::ADVICE_PLANT_NOT_PASSED_LINE,
    AdviceType::ADVICE_PLANT_GRAVEBUSTERS_ON_GRAVES,
    AdviceType::ADVICE_PLANT_LILYPAD_ON_WATER,
    AdviceType::ADVICE_PLANT_TANGLEKELP_ON_WATER,
    AdviceType::ADVICE_PLANT_SEASHROOM_ON_WATER,
    AdviceType::ADVICE_PLANT_POTATOE_MINE_ON_LILY,
    AdviceType::ADVICE_SURVIVE_FLAGS,
});
} // namespace

namespace {
bool IsToolCursor(CursorType theCursorType) {
  switch (theCursorType) {
  case CursorType::CURSOR_TYPE_SHOVEL:
  case CursorType::CURSOR_TYPE_WATERING_CAN:
  case CursorType::CURSOR_TYPE_FERTILIZER:
  case CursorType::CURSOR_TYPE_BUG_SPRAY:
  case CursorType::CURSOR_TYPE_PHONOGRAPH:
  case CursorType::CURSOR_TYPE_CHOCOLATE:
  case CursorType::CURSOR_TYPE_GLOVE:
  case CursorType::CURSOR_TYPE_MONEY_SIGN:
  case CursorType::CURSOR_TYPE_WHEELBARROW:
  case CursorType::CURSOR_TYPE_TREE_FOOD:
    return true;
  default:
    return false;
  }
}

std::optional<int> GetSlotIndexFromKey(KeyCode theKey) {
  switch (theKey) {
  case KeyCode::KEYCODE_DIGIT_1:
  case KeyCode::KEYCODE_NUMPAD1:
    return 0;
  case KeyCode::KEYCODE_DIGIT_2:
  case KeyCode::KEYCODE_NUMPAD2:
    return 1;
  case KeyCode::KEYCODE_DIGIT_3:
  case KeyCode::KEYCODE_NUMPAD3:
    return 2;
  case KeyCode::KEYCODE_DIGIT_4:
  case KeyCode::KEYCODE_NUMPAD4:
    return 3;
  case KeyCode::KEYCODE_DIGIT_5:
  case KeyCode::KEYCODE_NUMPAD5:
    return 4;
  case KeyCode::KEYCODE_DIGIT_6:
  case KeyCode::KEYCODE_NUMPAD6:
    return 5;
  case KeyCode::KEYCODE_DIGIT_7:
  case KeyCode::KEYCODE_NUMPAD7:
    return 6;
  case KeyCode::KEYCODE_DIGIT_8:
  case KeyCode::KEYCODE_NUMPAD8:
    return 7;
  case KeyCode::KEYCODE_DIGIT_9:
  case KeyCode::KEYCODE_NUMPAD9:
    return 8;
  case KeyCode::KEYCODE_DIGIT_0:
  case KeyCode::KEYCODE_NUMPAD0:
    return 9;
  default:
    return std::nullopt;
  }
}

CursorType GetCursorTypeForZenTool(GameObjectType theTool) {
  switch (theTool) {
  case GameObjectType::OBJECT_TYPE_WATERING_CAN:
    return CursorType::CURSOR_TYPE_WATERING_CAN;
  case GameObjectType::OBJECT_TYPE_FERTILIZER:
    return CursorType::CURSOR_TYPE_FERTILIZER;
  case GameObjectType::OBJECT_TYPE_BUG_SPRAY:
    return CursorType::CURSOR_TYPE_BUG_SPRAY;
  case GameObjectType::OBJECT_TYPE_PHONOGRAPH:
    return CursorType::CURSOR_TYPE_PHONOGRAPH;
  case GameObjectType::OBJECT_TYPE_CHOCOLATE:
    return CursorType::CURSOR_TYPE_CHOCOLATE;
  case GameObjectType::OBJECT_TYPE_GLOVE:
    return CursorType::CURSOR_TYPE_GLOVE;
  case GameObjectType::OBJECT_TYPE_MONEY_SIGN:
    return CursorType::CURSOR_TYPE_MONEY_SIGN;
  case GameObjectType::OBJECT_TYPE_WHEELBARROW:
    return CursorType::CURSOR_TYPE_WHEELBARROW;
  case GameObjectType::OBJECT_TYPE_TREE_FOOD:
    return CursorType::CURSOR_TYPE_TREE_FOOD;
  default:
    return CursorType::CURSOR_TYPE_NORMAL;
  }
}
} // namespace

BoardTools::BoardTools(Board &theBoard) : mBoard(theBoard) {
}

BoardTools::~BoardTools() = default;

bool BoardTools::CanUseGameObject(GameObjectType theGameObject) const {
  if (mBoard.mApp->mGameMode == GameMode::GAMEMODE_TREE_OF_WISDOM) {
    return theGameObject == GameObjectType::OBJECT_TYPE_TREE_FOOD ||
           theGameObject == GameObjectType::OBJECT_TYPE_NEXT_GARDEN;
  }
  if (mBoard.mApp->mGameMode != GameMode::GAMEMODE_CHALLENGE_ZEN_GARDEN) {
    return false;
  }

  if (theGameObject == GameObjectType::OBJECT_TYPE_WATERING_CAN) {
    return true;
  }
  if (theGameObject == GameObjectType::OBJECT_TYPE_NEXT_GARDEN) {
    return (mBoard.mApp->mPlayerInfo->mPurchases[static_cast<int>(StoreItem::STORE_ITEM_MUSHROOM_GARDEN)] != 0) ||
           (mBoard.mApp->mPlayerInfo->mPurchases[static_cast<int>(StoreItem::STORE_ITEM_AQUARIUM_GARDEN)] != 0) ||
           (mBoard.mApp->mPlayerInfo->mPurchases[static_cast<int>(StoreItem::STORE_ITEM_TREE_OF_WISDOM)] != 0);
  }
  if (theGameObject == GameObjectType::OBJECT_TYPE_FERTILIZER) {
    return mBoard.mApp->mPlayerInfo->mPurchases[static_cast<int>(StoreItem::STORE_ITEM_FERTILIZER)] > 0;
  }
  if (theGameObject == GameObjectType::OBJECT_TYPE_BUG_SPRAY) {
    return mBoard.mApp->mPlayerInfo->mPurchases[static_cast<int>(StoreItem::STORE_ITEM_BUG_SPRAY)] > 0;
  }
  if (theGameObject == GameObjectType::OBJECT_TYPE_PHONOGRAPH) {
    return mBoard.mApp->mPlayerInfo->mPurchases[static_cast<int>(StoreItem::STORE_ITEM_PHONOGRAPH)] > 0;
  }
  if (theGameObject == GameObjectType::OBJECT_TYPE_CHOCOLATE) {
    return mBoard.mApp->mPlayerInfo->mPurchases[static_cast<int>(StoreItem::STORE_ITEM_CHOCOLATE)] > 0;
  }
  if (theGameObject == GameObjectType::OBJECT_TYPE_WHEELBARROW) {
    return mBoard.mApp->mPlayerInfo->mPurchases[static_cast<int>(StoreItem::STORE_ITEM_WHEEL_BARROW)] > 0;
  }
  if (theGameObject == GameObjectType::OBJECT_TYPE_GLOVE) {
    return mBoard.mApp->mPlayerInfo->mPurchases[static_cast<int>(StoreItem::STORE_ITEM_GARDENING_GLOVE)] > 0;
  }
  if (theGameObject == GameObjectType::OBJECT_TYPE_MONEY_SIGN) {
    return mBoard.mApp->HasFinishedAdventure();
  }
  if (theGameObject == GameObjectType::OBJECT_TYPE_TREE_FOOD) {
    return false;
  }

  TOD_ASSERT(false);
  return false;
}

void BoardTools::UpdateCobCannonCursorDelay() {
  if (mCobCannonCursorDelayCounter > 0) {
    mCobCannonCursorDelayCounter--;
  }
}

void BoardTools::DrawZenWheelBarrowButton(Graphics *g, int theOffsetY) const {
  Rect aButtonRect = GetShovelButtonRect();
  GetZenButtonRect(GameObjectType::OBJECT_TYPE_WHEELBARROW, aButtonRect);
  PottedPlant *aPlant = mBoard.mApp->mZenGarden->GetPottedPlantInWheelbarrow();
  if (aPlant && mCursorObject->mCursorType != CursorType::CURSOR_TYPE_PLANT_FROM_WHEEL_BARROW) {
    if (mBoard.mChallenge->mChallengeState == ChallengeState::STATECHALLENGE_ZEN_FADING) {
      g->DrawImage(Sexy::IMAGE_ZEN_WHEELBARROW, aButtonRect.mX - 7, aButtonRect.mY + theOffsetY - 3);
    } else {
      g->DrawImage(Sexy::IMAGE_ZEN_WHEELBARROW, aButtonRect.mX - 7, aButtonRect.mY + theOffsetY + 4);
    }

    if (aPlant->mPlantAge == PottedPlantAge::PLANTAGE_SMALL) {
      mBoard.mApp->mZenGarden->DrawPottedPlant(g, aButtonRect.mX + 23, aButtonRect.mY + theOffsetY - 8, aPlant, 0.6f,
                                               true);
    } else if (aPlant->mPlantAge == PottedPlantAge::PLANTAGE_MEDIUM) {
      mBoard.mApp->mZenGarden->DrawPottedPlant(g, aButtonRect.mX + 28, aButtonRect.mY + theOffsetY + 2, aPlant, 0.5f,
                                               true);
    } else {
      mBoard.mApp->mZenGarden->DrawPottedPlant(g, aButtonRect.mX + 34, aButtonRect.mY + theOffsetY + 12, aPlant, 0.4f,
                                               true);
    }
  } else {
    g->DrawImage(Sexy::IMAGE_ZEN_WHEELBARROW, aButtonRect.mX - 7, aButtonRect.mY + theOffsetY - 3);
  }
}

void BoardTools::DrawZenButtons(Graphics *g) const {
  int aOffsetY = 0;
  if (mBoard.mChallenge->mChallengeState == ChallengeState::STATECHALLENGE_ZEN_FADING) {
    aOffsetY = TodAnimateCurve(50, 0, mBoard.mChallenge->mChallengeStateCounter, 0, -72, TodCurves::CURVE_EASE_IN_OUT);
  }

  for (GameObjectType aTool = GameObjectType::OBJECT_TYPE_WATERING_CAN;
       aTool <= GameObjectType::OBJECT_TYPE_NEXT_GARDEN; aTool = static_cast<GameObjectType>(static_cast<int>(aTool) + 1)) {
    if (!CanUseGameObject(aTool)) {
      continue;
    }

    Rect aButtonRect = GetShovelButtonRect();
    GetZenButtonRect(aTool, aButtonRect);
    if (aTool == GameObjectType::OBJECT_TYPE_NEXT_GARDEN) {
      if (!mBoard.mMenuButton->mBtnNoDraw) {
        g->DrawImage(Sexy::IMAGE_ZEN_NEXTGARDEN, aButtonRect.mX + 2, aButtonRect.mY + aOffsetY);
      }
      continue;
    }

    g->DrawImage(Sexy::IMAGE_SHOVELBANK, aButtonRect.mX, aButtonRect.mY + aOffsetY);

    bool const aIsInCursor = static_cast<int>(mCursorObject->mCursorType) == static_cast<int>(CursorType::CURSOR_TYPE_WATERING_CAN) + static_cast<int>(aTool) - 6;
    if (!aIsInCursor) {
      DrawZenTool(g, aTool, aButtonRect.mX, aButtonRect.mY + aOffsetY, aOffsetY);
    }
  }
}

int BoardTools::GetZenToolCharges(StoreItem theStoreItem) const {
  return mBoard.mApp->mPlayerInfo->mPurchases[static_cast<int>(theStoreItem)] - PURCHASE_COUNT_OFFSET;
}

// Draws the tool on its button at theX, theY. theOffsetY is how far the buttons have slid.
void BoardTools::DrawZenTool(Graphics *g, GameObjectType theTool, int theX, int theY, int theOffsetY) const {
  auto const aDrawCharged = [g, theX, theY](Image *theImage, int theImageX, int theImageY, int theCharges, std::optional<Color> theTint) {
    if (theTint) {
      g->SetColorizeImages(true);
      g->SetColor(*theTint);
    }
    g->DrawImage(theImage, theImageX, theImageY);
    g->SetColorizeImages(false);

    const std::string aCharges = StrFormat(TodStringTranslate("[MULTIPLIED_X]").c_str(), theCharges);
    TodDrawString(g, aCharges, theX + 64, theY + 65, Sexy::FONT_HOUSEOFTERROR16, Color::WHITE,
                  DrawStringJustification::DS_ALIGN_RIGHT);
  };
  const Color aUsedUpColor(128, 128, 128);

  switch (theTool) {
  case GameObjectType::OBJECT_TYPE_WATERING_CAN: {
    bool const aIsGold = mBoard.mApp->mPlayerInfo->mPurchases[static_cast<int>(StoreItem::STORE_ITEM_GOLD_WATERINGCAN)] != 0;
    g->DrawImage(aIsGold ? Sexy::IMAGE_WATERINGCANGOLD : Sexy::IMAGE_WATERINGCAN, theX - 2, theY - 6);
    break;
  }

  case GameObjectType::OBJECT_TYPE_FERTILIZER: {
    int const aCharges = GetZenToolCharges(StoreItem::STORE_ITEM_FERTILIZER);
    std::optional<Color> aTint;
    if (aCharges == 0) {
      aTint = Color(96, 96, 96);
    } else if (mBoard.mTutorial.mTutorialState == TutorialState::TUTORIAL_ZEN_GARDEN_FERTILIZE_PLANTS) {
      aTint = GetFlashingColor(mBoard.mMainCounter, 75);
    }
    aDrawCharged(Sexy::IMAGE_FERTILIZER, theX - 6, theY - 7, aCharges, aTint);
    break;
  }

  case GameObjectType::OBJECT_TYPE_BUG_SPRAY: {
    int const aCharges = GetZenToolCharges(StoreItem::STORE_ITEM_BUG_SPRAY);
    aDrawCharged(Sexy::IMAGE_BUG_SPRAY, theX, theY - 1, aCharges,
                 aCharges == 0 ? std::optional(aUsedUpColor) : std::nullopt);
    break;
  }

  case GameObjectType::OBJECT_TYPE_PHONOGRAPH:
    g->DrawImage(Sexy::IMAGE_PHONOGRAPH, theX + 2, theY + 2);
    break;

  case GameObjectType::OBJECT_TYPE_CHOCOLATE: {
    int const aCharges = GetZenToolCharges(StoreItem::STORE_ITEM_CHOCOLATE);
    aDrawCharged(Sexy::IMAGE_CHOCOLATE, theX + 6, theY + 4, aCharges,
                 aCharges == 0 ? std::optional(aUsedUpColor) : std::nullopt);
    break;
  }

  case GameObjectType::OBJECT_TYPE_GLOVE:
    if (mCursorObject->mCursorType != CursorType::CURSOR_TYPE_PLANT_FROM_GLOVE &&
        mCursorObject->mCursorType != CursorType::CURSOR_TYPE_PLANT_FROM_WHEEL_BARROW) {
      g->DrawImage(Sexy::IMAGE_ZEN_GARDENGLOVE, theX - 6, theY - 4);
    }
    break;

  case GameObjectType::OBJECT_TYPE_MONEY_SIGN:
    g->DrawImage(Sexy::IMAGE_ZEN_MONEYSIGN, theX - 5, theY - 4);
    break;

  case GameObjectType::OBJECT_TYPE_WHEELBARROW:
    DrawZenWheelBarrowButton(g, theOffsetY);
    break;

  case GameObjectType::OBJECT_TYPE_TREE_FOOD: {
    int const aCharges = std::max(GetZenToolCharges(StoreItem::STORE_ITEM_TREE_FOOD), 0);
    bool const aCanFeed = aCharges > 0 && mBoard.mChallenge->mTreeOfWisdom.CanFeed();
    aDrawCharged(Sexy::IMAGE_TREEFOOD, theX - 6, theY - 7, aCharges,
                 aCanFeed ? std::nullopt : std::optional(aUsedUpColor));
    break;
  }

  default:
    break;
  }
}

void BoardTools::DrawShovel(Graphics *g) const {
  if (!mBoard.mApp->HasTrait(GameModeTraits::GARDEN) && mShowShovel) {
    Rect const aShovelRect = GetShovelButtonRect();
    g->DrawImage(Sexy::IMAGE_SHOVELBANK, aShovelRect.mX, aShovelRect.mY);

    if (mCursorObject->mCursorType != CursorType::CURSOR_TYPE_SHOVEL) {
      if (mBoard.mChallenge->mChallengeState == ChallengeState::STATECHALLENGE_FLASH_SHOVEL) {
        g->SetColorizeImages(true);
        g->SetColor(GetFlashingColor(mBoard.mMainCounter, 75));
      }
      g->DrawImage(Sexy::IMAGE_SHOVEL, aShovelRect.mX - 7, aShovelRect.mY - 3);
      g->SetColorizeImages(false);
    }
  }

  if (mBoard.mApp->HasTrait(GameModeTraits::GARDEN)) {
    DrawZenButtons(g);
  }
}

// @return The rectangle where the Shovel Button resides in
Rect BoardTools::GetShovelButtonRect() const {
  Rect aRect(mBoard.GetSeedBankExtraWidth() + 456, 0, Sexy::IMAGE_SHOVELBANK->GetWidth(), Sexy::IMAGE_SEEDBANK->GetHeight());
  if (mBoard.mApp->IsSlotMachineLevel() || mBoard.mApp->IsSquirrelLevel()) {
    aRect.mX = 600;
  }
  return aRect;
}

// @param theObjectType The button type (ex: GameObjectType::OBJECT_TYPE_WATERING_CAN)
// @return The rectangle where the a specific ZenGarden Button resides in
void BoardTools::GetZenButtonRect(GameObjectType theObjectType, Rect &theRect) const {
  constexpr int FIRST_TOOL_X = 30;
  constexpr int NEXT_GARDEN_X = 564;

  if (theObjectType == GameObjectType::OBJECT_TYPE_NEXT_GARDEN) {
    theRect.mX = NEXT_GARDEN_X + mBoard.mApp->mSideWidth;
    return;
  }

  theRect.mX = FIRST_TOOL_X - mBoard.mApp->mSideWidth;
  for (int anObject = static_cast<int>(GameObjectType::OBJECT_TYPE_WATERING_CAN); anObject < static_cast<int>(theObjectType); anObject++) {
    if (CanUseGameObject(static_cast<GameObjectType>(anObject))) {
      theRect.mX += theRect.mWidth;
    }
  }
}

bool BoardTools::IsPlantInCursor() const {
  return mCursorObject->mCursorType == CursorType::CURSOR_TYPE_PLANT_FROM_BANK ||
         mCursorObject->mCursorType == CursorType::CURSOR_TYPE_PLANT_FROM_USABLE_COIN ||
         mCursorObject->mCursorType == CursorType::CURSOR_TYPE_PLANT_FROM_GLOVE ||
         mCursorObject->mCursorType == CursorType::CURSOR_TYPE_PLANT_FROM_DUPLICATOR ||
         mCursorObject->mCursorType == CursorType::CURSOR_TYPE_PLANT_FROM_WHEEL_BARROW;
}

SeedType BoardTools::GetSeedTypeInCursor() const {
  if (mCursorObject->mCursorType == CursorType::CURSOR_TYPE_WHEELBARROW) {
    PottedPlant const *aPottedPlant = mBoard.mApp->mZenGarden->GetPottedPlantInWheelbarrow();
    if (aPottedPlant) {
      return aPottedPlant->mSeedType;
    }
  }

  if (!IsPlantInCursor()) {
    return {};
  }
  if (mCursorObject->mType == SeedType::Of<Plants::Imitater>() && Plant::IsValidImitaterType(mCursorObject->mImitaterType)) {
    return mCursorObject->mImitaterType;
  }
  return mCursorObject->mType;
}

void BoardTools::RefreshSeedPacketFromCursor() {
  if (mCursorObject->mCursorType == CursorType::CURSOR_TYPE_PLANT_FROM_USABLE_COIN) {
    Coin *aCoin = mBoard.mCoins.TryGet(mCursorObject->mCoinID);
    if (auto *aPacket = aCoin ? aCoin->As<Coins::UsableSeedPacket>() : nullptr) {
      aPacket->DroppedUsableSeed();
    }
  } else if (mCursorObject->mCursorType == CursorType::CURSOR_TYPE_PLANT_FROM_BANK) {
    TOD_ASSERT(mCursorObject->mSeedBankIndex >= 0 && mCursorObject->mSeedBankIndex < mBoard.mSeedBank->mNumPackets);
    if (mCursorObject->mSeedBankIndex >= 0 && mCursorObject->mSeedBankIndex < mBoard.mSeedBank->mNumPackets &&
        mCursorObject->mSeedBankIndex < SEEDBANK_MAX) {
      mBoard.mSeedBank->mSeedPackets[mCursorObject->mSeedBankIndex].Activate();
    }
  }
  ClearCursor();
}

void BoardTools::UpdateCursor() {
  int const aMouseX = mBoard.mApp->mWidgetManager->mLastMouseX - mBoard.mX;
  int const aMouseY = mBoard.mApp->mWidgetManager->mLastMouseY - mBoard.mY;
  bool aShowFinger = false;
  bool const aShowDrag = false;
  bool aHideCursor = false;

  if (mBoard.mApp->mSeedChooserScreen && mBoard.mApp->mSeedChooserScreen->Contains(aMouseX + mBoard.mX, aMouseY + mBoard.mY)) {
    return;
  }

  if (mBoard.mApp->GetDialogCount() > 0) {
    return;
  }

  if (mBoard.mPaused || mBoard.mCompletion.mBoardFadeOutCounter >= 0 || mBoard.mTimeStopCounter > 0 ||
      mBoard.mApp->mGameScene == GameScenes::SCENE_ZOMBIES_WON) {
    mBoard.mApp->SetCursor(Sexy::CURSOR_POINTER);
    return;
  }

  HitResult aHitResult;
  mBoard.mHitTest.MouseHitTest(aMouseX, aMouseY, &aHitResult);
  switch (aHitResult.mObjectType) {
  case GameObjectType::OBJECT_TYPE_MENU_BUTTON:
  case GameObjectType::OBJECT_TYPE_STORE_BUTTON:
  case GameObjectType::OBJECT_TYPE_SPEED_BUTTON:
  case GameObjectType::OBJECT_TYPE_SHOVEL:
  case GameObjectType::OBJECT_TYPE_WATERING_CAN:
  case GameObjectType::OBJECT_TYPE_FERTILIZER:
  case GameObjectType::OBJECT_TYPE_BUG_SPRAY:
  case GameObjectType::OBJECT_TYPE_PHONOGRAPH:
  case GameObjectType::OBJECT_TYPE_CHOCOLATE:
  case GameObjectType::OBJECT_TYPE_GLOVE:
  case GameObjectType::OBJECT_TYPE_MONEY_SIGN:
  case GameObjectType::OBJECT_TYPE_NEXT_GARDEN:
  case GameObjectType::OBJECT_TYPE_WHEELBARROW:
  case GameObjectType::OBJECT_TYPE_SLOT_MACHINE_HANDLE:
  case GameObjectType::OBJECT_TYPE_TREE_FOOD:
  case GameObjectType::OBJECT_TYPE_STINKY:
  case GameObjectType::OBJECT_TYPE_TREE_OF_WISDOM:
  case GameObjectType::OBJECT_TYPE_COIN:
  case GameObjectType::OBJECT_TYPE_PROJECTILE:
    aShowFinger = true;
    break;

  case GameObjectType::OBJECT_TYPE_SEEDPACKET:
    aShowFinger = (static_cast<SeedPacket *>(aHitResult.mObject))->CanPickUp();
    break;

  case GameObjectType::OBJECT_TYPE_SCARY_POT:
    if (mCursorObject->mCursorType == CursorType::CURSOR_TYPE_NORMAL) {
      aShowFinger = true;
    } else if (mCursorObject->mCursorType == CursorType::CURSOR_TYPE_HAMMER) {
      aHideCursor = true;
    }
    break;

  case GameObjectType::OBJECT_TYPE_PLANT:
    if (mBoard.mApp->HasTrait(GameModeTraits::BEGHOULED) &&
        !mBoard.mCompletion.HasLevelAwardDropped()) {
      aShowFinger = true;
    }
    if ((static_cast<Plant *>(aHitResult.mObject))->mState == PlantState::STATE_COBCANNON_READY) {
      aShowFinger = true;
    }
    break;

  default:
    if (mCursorObject->mCursorType == CursorType::CURSOR_TYPE_HAMMER) {
      aHideCursor = true;
    }
    break;
  }

  if (mBoard.mChallenge->mBeghouled.mMouseCapture || aShowDrag) {
    mBoard.mApp->SetCursor(Sexy::CURSOR_DRAGGING);
  } else if (aShowFinger) {
    mBoard.mApp->SetCursor(Sexy::CURSOR_HAND);
  } else if (aHideCursor) {
    mBoard.mApp->SetCursor(Sexy::CURSOR_NONE);
  } else {
    mBoard.mApp->SetCursor(Sexy::CURSOR_POINTER);
  }
}

bool BoardTools::IsPlantInGoldWateringCanRange(int theMouseX, int theMouseY, Plant *thePlant) {

  int const aMinX = theMouseX - 70;
  int const aMaxX = theMouseX + 90;
  int const aMinY = theMouseY - 80;
  int const aMaxY = theMouseY + 80;

  if (mBoard.mGrid.GetTopPlantAt(thePlant->mPlantCol, thePlant->mRow, PlantPriority::TOPPLANT_ZEN_TOOL_ORDER) == thePlant) {
    return thePlant->mX + 40 >= aMinX && thePlant->mX + 40 < aMaxX && thePlant->mY + 40 >= aMinY &&
           thePlant->mY + 40 < aMaxY;
  }
  return false;
}

void BoardTools::HighlightPlantsForMouse(int theMouseX, int theMouseY) {
  if (mCursorObject->mCursorType == CursorType::CURSOR_TYPE_WATERING_CAN &&
      (mBoard.mApp->mPlayerInfo->mPurchases[static_cast<int>(StoreItem::STORE_ITEM_GOLD_WATERINGCAN)] != 0)) {
    for (Plant *aPlant : mBoard.Plants()) {
      if (IsPlantInGoldWateringCanRange(theMouseX, theMouseY, aPlant)) {
        aPlant->mHighlighted = true;
        Plant *aFlowerPot =
            mBoard.mGrid.GetTopPlantAt(aPlant->mPlantCol, aPlant->mRow, PlantPriority::TOPPLANT_ONLY_UNDER_PLANT);
        if (aFlowerPot) {
          aFlowerPot->mHighlighted = true;
        }
      }
    }
  } else {
    Plant *aPlant = mBoard.mHitTest.ToolHitTest(theMouseX, theMouseY);
    if (aPlant) {
      aPlant->mHighlighted = true;
      if (mBoard.mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_ZEN_GARDEN) {
        Plant *aFlowerPot =
            mBoard.mGrid.GetTopPlantAt(aPlant->mPlantCol, aPlant->mRow, PlantPriority::TOPPLANT_ONLY_UNDER_PLANT);
        if (aFlowerPot) {
          aFlowerPot->mHighlighted = true;
        }
      }
    }
  }
}

void BoardTools::UpdateMousePosition() {
  UpdateCursor();
  UpdateToolTip();
  for (Plant *aPlant : mBoard.Plants()) {
    aPlant->mHighlighted = false;
  }

  SeedType const aCursorSeedType = GetSeedTypeInCursor();
  int const aMouseX = mBoard.mApp->mWidgetManager->mLastMouseX - mBoard.mX;
  int const aMouseY = mBoard.mApp->mWidgetManager->mLastMouseY - mBoard.mY;

  if (mBoard.mApp->IsScaryPotterLevel()) {
    for (GridItem *aGridItem : mBoard.GridItems()) {
      if (aGridItem->mGridItemType == GridItemType::GRIDITEM_SCARY_POT) {
        aGridItem->mHighlighted = false;
      }
    }

    if (!mBoard.mPaused) {
      HitResult aHitResult;
      mBoard.mHitTest.MouseHitTest(aMouseX, aMouseY, &aHitResult);
      if (aHitResult.mObjectType == GameObjectType::OBJECT_TYPE_SCARY_POT) {
        auto *aScaryPot = static_cast<GridItem *>(aHitResult.mObject);
        aScaryPot->mHighlighted = true;
        return;
      }
    }
  }

  if (mBoard.mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_ZEN_GARDEN) {
    GridItem *aStinky = mBoard.mApp->mZenGarden->GetStinky();
    if (aStinky) {
      HitResult aHitResult;
      mBoard.mHitTest.MouseHitTest(aMouseX, aMouseY, &aHitResult);
      aStinky->mHighlighted = aHitResult.mObjectType == GameObjectType::OBJECT_TYPE_STINKY;
    }
  }

  if (mCursorObject->mCursorType == CursorType::CURSOR_TYPE_SHOVEL ||
      mCursorObject->mCursorType == CursorType::CURSOR_TYPE_WATERING_CAN ||
      mCursorObject->mCursorType == CursorType::CURSOR_TYPE_FERTILIZER ||
      mCursorObject->mCursorType == CursorType::CURSOR_TYPE_BUG_SPRAY ||
      mCursorObject->mCursorType == CursorType::CURSOR_TYPE_PHONOGRAPH ||
      mCursorObject->mCursorType == CursorType::CURSOR_TYPE_CHOCOLATE ||
      mCursorObject->mCursorType == CursorType::CURSOR_TYPE_GLOVE ||
      mCursorObject->mCursorType == CursorType::CURSOR_TYPE_MONEY_SIGN ||
      (mCursorObject->mCursorType == CursorType::CURSOR_TYPE_WHEELBARROW &&
       !mBoard.mApp->mZenGarden->GetPottedPlantInWheelbarrow())) {
    HighlightPlantsForMouse(aMouseX, aMouseY);
    return;
  }

  if (aCursorSeedType == SeedType::Of<Plants::CoffeeBean>()) {
    int const aGridX =
        mBoard.mGrid.PlantingPixelToGridX(mBoard.mApp->mWidgetManager->mLastMouseX, mBoard.mApp->mWidgetManager->mLastMouseY, aCursorSeedType);
    int const aGridY =
        mBoard.mGrid.PlantingPixelToGridY(mBoard.mApp->mWidgetManager->mLastMouseX, mBoard.mApp->mWidgetManager->mLastMouseY, aCursorSeedType);

    Plant *aPlant = mBoard.mGrid.GetTopPlantAt(aGridX, aGridY, PlantPriority::TOPPLANT_ONLY_NORMAL_POSITION);
    if (aPlant && aPlant->mIsAsleep &&
        mBoard.mGrid.CanPlantAt(aGridX, aGridY, SeedType::Of<Plants::CoffeeBean>()) == PlantingReason::PLANTING_OK) {
      aPlant->mHighlighted = true;
    }
  } else if (aCursorSeedType == SeedType::Of<Plants::Wallnut>() || aCursorSeedType == SeedType::Of<Plants::TallNut>()) {
    int const aGridX =
        mBoard.mGrid.PlantingPixelToGridX(mBoard.mApp->mWidgetManager->mLastMouseX, mBoard.mApp->mWidgetManager->mLastMouseY, aCursorSeedType);
    int const aGridY =
        mBoard.mGrid.PlantingPixelToGridY(mBoard.mApp->mWidgetManager->mLastMouseX, mBoard.mApp->mWidgetManager->mLastMouseY, aCursorSeedType);

    Plant *aPlant = mBoard.mGrid.GetTopPlantAt(aGridX, aGridY, PlantPriority::TOPPLANT_ONLY_NORMAL_POSITION);
    if (aPlant && aPlant->GetType() == aCursorSeedType &&
        mBoard.mGrid.CanPlantAt(aGridX, aGridY, aCursorSeedType) == PlantingReason::PLANTING_OK) {
      aPlant->mHighlighted = true;
    }
  } else if (aCursorSeedType == SeedType::Of<Plants::Pumpkin>()) {
    int const aGridX =
        mBoard.mGrid.PlantingPixelToGridX(mBoard.mApp->mWidgetManager->mLastMouseX, mBoard.mApp->mWidgetManager->mLastMouseY, aCursorSeedType);
    int const aGridY =
        mBoard.mGrid.PlantingPixelToGridY(mBoard.mApp->mWidgetManager->mLastMouseX, mBoard.mApp->mWidgetManager->mLastMouseY, aCursorSeedType);

    Plant *aPlant = mBoard.mGrid.GetTopPlantAt(aGridX, aGridY, PlantPriority::TOPPLANT_ONLY_PUMPKIN);
    if (aPlant && aPlant->HasTrait(PlantTraits::ARMOR_OVERLAY) &&
        mBoard.mGrid.CanPlantAt(aGridX, aGridY, SeedType::Of<Plants::Pumpkin>()) == PlantingReason::PLANTING_OK) {
      aPlant->mHighlighted = true;
    }
  }
}

void BoardTools::UpdateToolTip() {
  if (!mBoard.mApp->mWidgetManager->mMouseIn || !mBoard.mApp->mActive || mBoard.mTimeStopCounter > 0 || mBoard.mApp->GetDialogCount() > 0 ||
      mBoard.mApp->mGameScene == GameScenes::SCENE_ZOMBIES_WON) {
    mToolTip->mVisible = false;
    return;
  }

  int const aMouseX = mBoard.mApp->mWidgetManager->mLastMouseX - mBoard.mX;
  int const aMouseY = mBoard.mApp->mWidgetManager->mLastMouseY - mBoard.mY;

  if (mBoard.mApp->mGameScene == GameScenes::SCENE_LEVEL_INTRO) {
    UpdateIntroZombieToolTip(aMouseX, aMouseY);
    return;
  }

  if (!mBoard.CanInteractWithBoardButtons()) {
    mToolTip->mVisible = false;
    return;
  }

  mToolTip->mMinLeft = -mBoard.mApp->mSideWidth;
  mToolTip->mMaxBottom = BOARD_HEIGHT;
  mToolTip->SetTitle("");
  mToolTip->SetLabel("");
  mToolTip->SetWarningText("");
  mToolTip->mCenter = false;
  if (mBoard.mChallenge->GetMinigame().UpdateToolTip(aMouseX, aMouseY)) {
    return;
  }

  HitResult aHitResult;
  mBoard.mHitTest.MouseHitTest(aMouseX, aMouseY, &aHitResult);

  if (aHitResult.mObjectType == GameObjectType::OBJECT_TYPE_SHOVEL) {
    Rect const aButtonRect = GetShovelButtonRect();
    ShowButtonToolTip("[SHOVEL_TOOLTIP]", aButtonRect.mX + 35, aButtonRect.mY + 72);
  } else if (aHitResult.mObjectType == GameObjectType::OBJECT_TYPE_NEXT_GARDEN) {
    Rect aButtonRect = GetShovelButtonRect();
    GetZenButtonRect(aHitResult.mObjectType, aButtonRect);
    ShowButtonToolTip("[NEXT_GARDEN_TOOLTIP]", aButtonRect.mX + 35, aButtonRect.mY + 52);
  } else if (const char *aZenToolLabel = GetZenToolLabel(aHitResult.mObjectType)) {
    Rect aButtonRect = GetShovelButtonRect();
    GetZenButtonRect(aHitResult.mObjectType, aButtonRect);
    ShowButtonToolTip(aZenToolLabel, aButtonRect.mX + 35, aButtonRect.mY + 72);
  } else if (aHitResult.mObjectType == GameObjectType::OBJECT_TYPE_SEEDPACKET) {
    ShowSeedPacketToolTip(*static_cast<SeedPacket *>(aHitResult.mObject));
  } else {
    mToolTip->mVisible = false;
  }
}

void BoardTools::ShowButtonToolTip(const std::string &theLabel, int theX, int theY) const {
  mToolTip->SetLabel(theLabel);
  mToolTip->mX = theX;
  mToolTip->mY = theY;
  mToolTip->mCenter = true;
  mToolTip->mVisible = true;
}

// Names the zombies that wait on the street while the player chooses seeds.
void BoardTools::UpdateIntroZombieToolTip(int theMouseX, int theMouseY) {
  mToolTip->mVisible = false;
  if (!mBoard.mCutScene->mSeedChoosing) {
    return;
  }

  SeedChooserScreen *aSeedChooser = mBoard.mApp->mSeedChooserScreen.get();
  if (mBoard.mSeedBank->ContainsPoint(mBoard.mApp->mWidgetManager->mLastMouseX, mBoard.mApp->mWidgetManager->mLastMouseY) ||
      aSeedChooser->mAlmanacButton->IsMouseOver() ||
      aSeedChooser->mStoreButton->IsMouseOver() ||
      aSeedChooser->mImitaterButton->IsMouseOver()) {
    return;
  }

  Zombie *aZombie = mBoard.mHitTest.ZombieHitTest(theMouseX, theMouseY);
  if (aZombie == nullptr || aZombie->mFromWave != Zombie::ZOMBIE_WAVE_CUTSCENE) {
    return;
  }

  mToolTip->SetTitle(std::format("[{}]", aZombie->GetDefinition().mZombieName));
  bool const aHasAlmanacEntry = mBoard.mApp->CanShowAlmanac();
  mToolTip->SetLabel(aHasAlmanacEntry ? "[CLICK_TO_VIEW]" : "");
  mToolTip->SetWarningText("");

  Rect const aRect = aZombie->GetZombieRect();
  mToolTip->mX = aRect.mWidth / 2 + aRect.mX + 5;
  mToolTip->mY = aRect.mHeight + aRect.mY - 10;
  if (aZombie->Is<Zombies::Bungee>()) {
    mToolTip->mY = aZombie->mY;
  }

  mToolTip->mVisible = true;
  mToolTip->mCenter = true;

  mToolTip->mMinLeft = IMAGE_SEEDCHOOSER_BACKGROUND->GetWidth();
  if (aSeedChooser->mAlmanacButton->mBtnNoDraw && aSeedChooser->mStoreButton->mBtnNoDraw) {
    mToolTip->mMaxBottom = 600;
  } else {
    mToolTip->mMaxBottom = 570;
  }
  if (!aSeedChooser->mImitaterButton->mBtnNoDraw) {
    mToolTip->CalculateSize();
    if (mBoard.mX + mToolTip->mX - mToolTip->mWidth / 2 < 524) {
      mToolTip->mMaxBottom = 503;
    }
  }
}

void BoardTools::ShowSeedPacketToolTip(const SeedPacket &theSeedPacket) {
  SeedType aUseSeedType = theSeedPacket.mPacketType;
  if (theSeedPacket.mPacketType == SeedType::Of<Plants::Imitater>() && Plant::IsValidImitaterType(theSeedPacket.mImitaterType)) {
    aUseSeedType = theSeedPacket.mImitaterType;
  }

  if (mBoard.mApp->HasTrait(GameModeTraits::BEGHOULED)) {
    if (const char *aLabel = aUseSeedType->mBeghouledLabel) {
      mToolTip->SetLabel(aLabel);
    }
  } else if (aUseSeedType->mZombieType) {
    mToolTip->SetLabel(std::format("[{}]", aUseSeedType->mZombieType->mZombieName));
  } else if (const char *aLabel = aUseSeedType->mPacketLabel) {
    mToolTip->SetLabel(aLabel);
  } else {
    mToolTip->SetLabel(Plant::GetNameString(theSeedPacket.mPacketType, aUseSeedType));
  }

  mToolTip->SetWarningText(GetSeedPacketWarning(theSeedPacket, aUseSeedType));
  mToolTip->mX = (SEED_PACKET_WIDTH - mToolTip->mWidth) / 2 + mBoard.mSeedBank->mX + theSeedPacket.mOffsetX + theSeedPacket.mX;
  mToolTip->mY = mBoard.mSeedBank->mY + theSeedPacket.mY + 70;
  mToolTip->mVisible = true;
}

// Why the player can't plant from the packet, or an empty string.
const char *BoardTools::GetSeedPacketWarning(const SeedPacket &theSeedPacket, SeedType theUseSeedType) {
  if (mBoard.mDebug.IsEasyPlantingEnabled()) {
    return "[FREE_PLANTING_CHEAT]";
  }

  if (!theSeedPacket.mActive) {
    if (!mBoard.mApp->HasTrait(GameModeTraits::BEGHOULED)) {
      return "[WAITING_FOR_SEED]";
    }

    return theSeedPacket.mPacketType == SeedType::Of<Packets::BeghouledCrater>() ? "[BEGHOULED_NO_CRATERS]"
                                                                                 : "[BEGHOULED_SEED_ALREADY_PURCHASED]";
  }

  int const aPlantCost = mBoard.mBank.GetCurrentPlantCost(theSeedPacket.mPacketType, theSeedPacket.mImitaterType);
  if (!mBoard.mBank.CanTakeSunMoney(aPlantCost) && !mBoard.HasConveyorBeltSeedBank() && !mBoard.mApp->IsSlotMachineLevel()) {
    return "[NOT_ENOUGH_SUN]";
  }

  const char *aWarning = theUseSeedType->mUpgrade ? theUseSeedType->mUpgrade->mWarning : nullptr;
  return aWarning && !mBoard.mGrid.PlantingRequirementsMet(theUseSeedType) ? aWarning : "";
}

void BoardTools::MouseDownCobcannonFire(int x, int y, int theClickCount) {
  if (theClickCount >= 0 && y >= 80) {
    if (mCobCannonCursorDelayCounter > 0 && Distance2D(x, y, mCobCannonMouseX, mCobCannonMouseY) < 100.0f) {
      return;
    }

    if (mCursorObject->mCursorType != CursorType::CURSOR_TYPE_PLANT_FROM_DUPLICATOR) {
      Plant *aPlant = mBoard.mPlants.TryGet(mCursorObject->mCobCannonPlantID);
      if (auto *aCobCannon = aPlant ? aPlant->As<Plants::CobCannon>() : nullptr) {
        aCobCannon->FireAt(x, y);
      }
    }
  }
  ClearCursor();
}

void BoardTools::MouseDownWithPlant(int x, int y, int theClickCount) {
  if (theClickCount < 0) {
    DropPlantFromCursor();
    return;
  }

  if (mBoard.mApp->IsIZombieLevel()) {
    mBoard.mChallenge->mIZombie.MouseDownWithZombie(x, y, theClickCount);
    return;
  }

  SeedType const aPlantingSeedType = GetSeedTypeInCursor();
  int const aGridX = mBoard.mGrid.PlantingPixelToGridX(x, y, aPlantingSeedType);
  int const aGridY = mBoard.mGrid.PlantingPixelToGridY(x, y, aPlantingSeedType);

  if (aGridX < 0 || aGridX >= MAX_GRID_SIZE_X || aGridY < 0 || aGridY >= MAX_GRID_SIZE_Y) {
    DropPlantFromCursor();
    return;
  }

  PlantingReason const aReason = mBoard.mGrid.CanPlantAt(aGridX, aGridY, aPlantingSeedType);
  if (aReason != PlantingReason::PLANTING_OK) {
    DisplayPlantingAdvice(aReason, aGridX, aGridY, aPlantingSeedType);
    if (mCursorObject->mCursorType == CursorType::CURSOR_TYPE_PLANT_FROM_GLOVE || mBoard.mApp->IsWhackAZombieLevel()) {
      DropPlantFromCursor();
    }
    return;
  }

  for (AdviceType const anAdviceType : PLANTING_ADVICE) {
    mBoard.mTutorial.ClearAdvice(anAdviceType);
  }

  if ((!mBoard.mDebug.IsEasyPlantingEnabled() && mCursorObject->mCursorType == CursorType::CURSOR_TYPE_PLANT_FROM_BANK &&
       !mBoard.HasConveyorBeltSeedBank()) &&
      (!mBoard.mBank.TakeSunMoney(mBoard.mBank.GetCurrentPlantCost(aPlantingSeedType, SeedType())))) {
    return;
  }

  ReplacedPlantSleep const aReplacedSleep = RemovePlantsReplacedBy(aGridX, aGridY, aPlantingSeedType);
  PlacePlantFromCursor(x, y, aGridX, aGridY, aReplacedSleep);
  if (mBoard.mApp->HasTrait(GameModeTraits::PLANT_WHOLE_COLUMNS)) {
    PlantRestOfColumn(aGridX, aGridY, aPlantingSeedType);
  }
  mBoard.mTutorial.AdvanceTutorialAfterPlanting(aPlantingSeedType);

  if (mBoard.mApp->IsWallnutBowlingLevel()) {
    mBoard.mApp->PlaySample(Sexy::SOUND_BOWLING);
  }

  ClearCursor();
}

void BoardTools::DropPlantFromCursor() {
  RefreshSeedPacketFromCursor();
  mBoard.mApp->PlayFoley(FoleyType::FOLEY_DROP);
}

// Explains why theSeedType can't be planted at the grid square.
void BoardTools::DisplayPlantingAdvice(PlantingReason theReason, int theGridX, int theGridY, SeedType theSeedType) {
  auto const aShowHint = [this](const std::string &theAdvice, AdviceType theAdviceType) {
    mBoard.mTutorial.DisplayAdvice(theAdvice, MessageStyle::MESSAGE_STYLE_HINT_FAST, theAdviceType);
  };

  if (theReason == PlantingReason::PLANTING_ONLY_ON_GRAVES) {
    aShowHint("[ADVICE_GRAVEBUSTERS_ON_GRAVES]", AdviceType::ADVICE_PLANT_GRAVEBUSTERS_ON_GRAVES);
    return;
  }

  if (const SeedAdvice *aWaterAdvice = FindSeedAdvice(WATER_ONLY_ADVICE, theSeedType)) {
    if (theReason == PlantingReason::PLANTING_ONLY_IN_POOL) {
      aShowHint(aWaterAdvice->mText, aWaterAdvice->mAdviceType);
    }
    return;
  }

  switch (theReason) {
  case PlantingReason::PLANTING_ONLY_ON_GROUND:
    aShowHint("[ADVICE_POTATO_MINE_ON_LILY]", AdviceType::ADVICE_PLANT_POTATOE_MINE_ON_LILY);
    break;

  case PlantingReason::PLANTING_NOT_PASSED_LINE:
    aShowHint("[ADVICE_NOT_PASSED_LINE]", AdviceType::ADVICE_PLANT_NOT_PASSED_LINE);
    break;

  case PlantingReason::PLANTING_NEEDS_UPGRADE:
    if (const auto &anUpgrade = theSeedType->mUpgrade) {
      aShowHint(anUpgrade->mOnlyOnText, anUpgrade->mOnlyOnAdvice);
    }
    break;

  case PlantingReason::PLANTING_NOT_ON_ART: {
    std::string const aSeedName =
        Plant::GetNameString(mBoard.mChallenge->mArtChallenge.GetSeed(theGridX, theGridY), SeedType());
    aShowHint(TodReplaceString("[ADVICE_WRONG_ART_TYPE]", "{SEED}", aSeedName),
              AdviceType::ADVICE_PLANT_WRONG_ART_TYPE);
    break;
  }

  case PlantingReason::PLANTING_NEEDS_POT:
    aShowHint(mBoard.mApp->IsFirstTimeAdventureMode() && mBoard.mLevel == 41 ? "[ADVICE_PLANT_NEED_POT1]"
                                                                             : "[ADVICE_PLANT_NEED_POT2]",
              AdviceType::ADVICE_PLANT_NEED_POT);
    break;

  case PlantingReason::PLANTING_NOT_ON_GRAVE:
    aShowHint("[ADVICE_PLANT_NOT_ON_GRAVE]", AdviceType::ADVICE_PLANT_NOT_ON_GRAVE);
    break;

  case PlantingReason::PLANTING_NOT_ON_CRATER:
    if (mBoard.mGrid.IsPoolSquare(theGridX, theGridY)) {
      aShowHint("[ADVICE_CANT_PLANT_THERE]", AdviceType::ADVICE_CANT_PLANT_THERE);
    } else {
      aShowHint("[ADVICE_PLANT_NOT_ON_CRATER]", AdviceType::ADVICE_PLANT_NOT_ON_CRATER);
    }
    break;

  case PlantingReason::PLANTING_NOT_ON_WATER:
    if (mBoard.mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_ZEN_GARDEN &&
        mBoard.mApp->mZenGarden->mGardenType == GardenType::GARDEN_AQUARIUM) {
      aShowHint("[ZEN_ONLY_AQUATIC_PLANTS]", AdviceType::ADVICE_NONE);
    } else if (theSeedType == SeedType::Of<Plants::PotatoMine>()) {
      aShowHint("[ADVICE_POTATO_MINE_ON_LILY]", AdviceType::ADVICE_PLANT_POTATOE_MINE_ON_LILY);
    } else {
      aShowHint("[ADVICE_PLANT_NOT_ON_WATER]", AdviceType::ADVICE_PLANT_NOT_ON_WATER);
    }
    break;

  case PlantingReason::PLANTING_NEEDS_GROUND:
    aShowHint("[ADVICE_PLANTING_NEEDS_GROUND]", AdviceType::ADVICE_PLANTING_NEEDS_GROUND);
    break;

  case PlantingReason::PLANTING_NEEDS_SLEEPING:
    aShowHint("[ADVICE_PLANTING_NEED_SLEEPING]", AdviceType::ADVICE_PLANTING_NEED_SLEEPING);
    break;

  default:
    break;
  }
}

// Removes the upgraded or damaged plants that theSeedType takes the place of.
BoardTools::ReplacedPlantSleep BoardTools::RemovePlantsReplacedBy(int theGridX, int theGridY, SeedType theSeedType) {
  ReplacedPlantSleep aReplacedSleep;
  PlantsOnLawn aPlantOnLawn{};
  mBoard.mGrid.GetPlantsOnLawn(theGridX, theGridY, &aPlantOnLawn);
  Plant *aNormalPlant = aPlantOnLawn.mNormalPlant;
  Plant *aPumpkinPlant = aPlantOnLawn.mPumpkinPlant;
  if (aNormalPlant && aNormalPlant->IsUpgradableTo(theSeedType)) {
    if (theSeedType == SeedType::Of<Plants::GloomShroom>()) {
      aReplacedSleep.mIsAwake = !aNormalPlant->mIsAsleep;
      aReplacedSleep.mWakeUpCounter = aNormalPlant->mWakeUpCounter;
    }
    aNormalPlant->Die();
  }
  if (aNormalPlant && aNormalPlant->GetType() == theSeedType && aNormalPlant->HasTrait(PlantTraits::FIRST_AID_REPAIRABLE)) {
    aNormalPlant->Die();
  }
  if (theSeedType == SeedType::Of<Plants::Pumpkin>() && aPumpkinPlant &&
      aPumpkinPlant->HasTrait(PlantTraits::ARMOR_OVERLAY)) {
    aPumpkinPlant->Die();
  }
  if (theSeedType == SeedType::Of<Plants::CobCannon>()) {
    Plant *aRightPlant = mBoard.mGrid.GetTopPlantAt(theGridX + 1, theGridY, PlantPriority::TOPPLANT_ONLY_NORMAL_POSITION);
    if (aRightPlant) {
      aRightPlant->Die();
    }
  }
  if (theSeedType == SeedType::Of<Plants::Cattail>()) {
    if (aPlantOnLawn.mUnderPlant) {
      aPlantOnLawn.mUnderPlant->Die();
    }
    if (aNormalPlant) {
      aNormalPlant->Die();
    }
  }
  return aReplacedSleep;
}

void BoardTools::PlacePlantFromCursor(int x, int y, int theGridX, int theGridY, const ReplacedPlantSleep &theReplacedSleep) {
  if (mCursorObject->mCursorType == CursorType::CURSOR_TYPE_PLANT_FROM_GLOVE) {
    mBoard.mApp->mZenGarden->MovePlant(mBoard.mPlants.TryGet(mCursorObject->mGlovePlantID), theGridX, theGridY);
  } else if (mCursorObject->mCursorType == CursorType::CURSOR_TYPE_PLANT_FROM_WHEEL_BARROW) {
    mBoard.mApp->mZenGarden->MouseDownWithFullWheelBarrow(x, y);
  } else if (mCursorObject->mCursorType == CursorType::CURSOR_TYPE_PLANT_FROM_USABLE_COIN) {
    mBoard.AddPlant(theGridX, theGridY, mCursorObject->mType, mCursorObject->mImitaterType);
    Coin *aCoin = mBoard.mCoins.TryGet(mCursorObject->mCoinID);
    mCursorObject->mCoinID = CoinID::COINID_NULL;
    if (aCoin) {
      aCoin->Die();
    }
  } else if (mCursorObject->mCursorType == CursorType::CURSOR_TYPE_PLANT_FROM_BANK) {
    Plant *aPlant = mBoard.AddPlant(theGridX, theGridY, mCursorObject->mType, mCursorObject->mImitaterType);
    if (aPlant && theReplacedSleep.mIsAwake) {
      aPlant->SetSleeping(false);
    } else if (aPlant) {
      aPlant->mWakeUpCounter = theReplacedSleep.mWakeUpCounter;
    }

    if (mCursorObject->mSeedBankIndex >= 0 && mCursorObject->mSeedBankIndex < SEEDBANK_MAX) {
      mBoard.mSeedBank->mSeedPackets[mCursorObject->mSeedBankIndex].WasPlanted();
    }
  } else {
    TOD_ASSERT(false);
  }
}

// Column Like You See 'Em: repeats the plant in every other row.
void BoardTools::PlantRestOfColumn(int theGridX, int thePlantedGridY, SeedType theSeedType) {
  for (int aRow = 0; aRow < MAX_GRID_SIZE_Y; aRow++) {
    if (aRow == thePlantedGridY || mBoard.mGrid.CanPlantAt(theGridX, aRow, theSeedType) != PlantingReason::PLANTING_OK) {
      continue;
    }

    if (Plant::HasTrait(theSeedType, PlantTraits::FIRST_AID_REPAIRABLE)) {
      Plant *aNormalPlant = mBoard.mGrid.GetTopPlantAt(theGridX, aRow, PlantPriority::TOPPLANT_ONLY_NORMAL_POSITION);
      if (aNormalPlant && aNormalPlant->GetType() == theSeedType) {
        aNormalPlant->Die();
      }
    }
    if (theSeedType == SeedType::Of<Plants::Pumpkin>()) {
      Plant *aPumpkinPlant = mBoard.mGrid.GetTopPlantAt(theGridX, aRow, PlantPriority::TOPPLANT_ONLY_PUMPKIN);
      if (aPumpkinPlant && aPumpkinPlant->HasTrait(PlantTraits::ARMOR_OVERLAY)) {
        aPumpkinPlant->Die();
      }
    }
    mBoard.AddPlant(theGridX, aRow, mCursorObject->mType, mCursorObject->mImitaterType);
  }
}

void BoardTools::MouseDownWithTool(int x, int y, int theClickCount, CursorType theCursorType) {
  if (theClickCount < 0) {
    ClearCursor();
    mBoard.mApp->PlayFoley(FoleyType::FOLEY_DROP);
    return;
  }

  if (mBoard.mApp->HasTrait(GameModeTraits::GARDEN)) {
    mBoard.mChallenge->GetMinigame().UseTool(x, y, theCursorType);
    return;
  }

  Plant *aPlant = mBoard.mHitTest.ToolHitTest(x, y);
  if (aPlant == nullptr) {
    mBoard.mApp->PlayFoley(FoleyType::FOLEY_DROP);
  } else if (theCursorType == CursorType::CURSOR_TYPE_SHOVEL) {
    mBoard.mApp->PlayFoley(FoleyType::FOLEY_USE_SHOVEL);
    mBoard.mStats.mPlantsShoveled++;
    aPlant->Die();

    if (aPlant->HasTrait(PlantTraits::KEEPS_PUMPKIN_AFLOAT) &&
        mBoard.mGrid.GetTopPlantAt(aPlant->mPlantCol, aPlant->mRow, PlantPriority::TOPPLANT_ONLY_PUMPKIN)) {
      mBoard.NewPlant(aPlant->mPlantCol, aPlant->mRow, SeedType::Of<Plants::LilyPad>(), SeedType());
    }
    if (mBoard.mTutorial.mTutorialState == TutorialState::TUTORIAL_SHOVEL_DIG ||
        mBoard.mTutorial.mTutorialState == TutorialState::TUTORIAL_SHOVEL_KEEP_DIGGING) {
      mBoard.mTutorial.SetTutorialState(mBoard.CountPlantByType(SeedType::Of<Plants::Peashooter>()) == 0
                                            ? TutorialState::TUTORIAL_SHOVEL_COMPLETED
                                            : TutorialState::TUTORIAL_SHOVEL_KEEP_DIGGING);
    }
  }

  ClearCursor();
}

void BoardTools::PickUpTool(GameObjectType theObjectType) {
  if (mBoard.mPaused || (mBoard.mApp->mGameScene != GameScenes::SCENE_PLAYING && !mBoard.mCutScene->IsInShovelTutorial())) {
    return;
  }

  switch (theObjectType) {
  case GameObjectType::OBJECT_TYPE_SHOVEL:
    if (mBoard.mTutorial.mTutorialState == TutorialState::TUTORIAL_SHOVEL_PICKUP) {
      mBoard.mTutorial.SetTutorialState(TutorialState::TUTORIAL_SHOVEL_DIG);
    }
    mCursorObject->mCursorType = CursorType::CURSOR_TYPE_SHOVEL;
    mBoard.mApp->PlayFoley(FoleyType::FOLEY_SHOVEL);
    break;

  case GameObjectType::OBJECT_TYPE_WATERING_CAN:
    if (mBoard.mTutorial.mTutorialState == TutorialState::TUTORIAL_ZEN_GARDEN_PICKUP_WATER) {
      mBoard.mTutorial.mTutorialState = TutorialState::TUTORIAL_ZEN_GARDEN_WATER_PLANT;
      mBoard.mTutorial.DisplayAdvice("[ADVICE_ZEN_GARDEN_WATER_PLANT]", MessageStyle::MESSAGE_STYLE_ZEN_GARDEN_LONG,
                                     AdviceType::ADVICE_NONE);
      mBoard.mTutorial.TutorialArrowRemove();
    }
    mCursorObject->mCursorType = CursorType::CURSOR_TYPE_WATERING_CAN;
    mBoard.mApp->PlayFoley(FoleyType::FOLEY_DROP);
    break;

  case GameObjectType::OBJECT_TYPE_FERTILIZER:
    if (mBoard.mApp->mPlayerInfo->mPurchases[static_cast<int>(StoreItem::STORE_ITEM_FERTILIZER)] > PURCHASE_COUNT_OFFSET) {
      mCursorObject->mCursorType = CursorType::CURSOR_TYPE_FERTILIZER;
    } else {
      mBoard.mApp->PlaySample(Sexy::SOUND_BUZZER);
    }
    break;

  case GameObjectType::OBJECT_TYPE_BUG_SPRAY:
    if (mBoard.mApp->mPlayerInfo->mPurchases[static_cast<int>(StoreItem::STORE_ITEM_BUG_SPRAY)] > PURCHASE_COUNT_OFFSET) {
      mCursorObject->mCursorType = CursorType::CURSOR_TYPE_BUG_SPRAY;
    } else {
      mBoard.mApp->PlaySample(Sexy::SOUND_BUZZER);
    }
    break;

  case GameObjectType::OBJECT_TYPE_PHONOGRAPH:
    mCursorObject->mCursorType = CursorType::CURSOR_TYPE_PHONOGRAPH;
    mBoard.mApp->PlayFoley(FoleyType::FOLEY_DROP);
    break;

  case GameObjectType::OBJECT_TYPE_CHOCOLATE:
    if (mBoard.mApp->mPlayerInfo->mPurchases[static_cast<int>(StoreItem::STORE_ITEM_CHOCOLATE)] > PURCHASE_COUNT_OFFSET) {
      mCursorObject->mCursorType = CursorType::CURSOR_TYPE_CHOCOLATE;
    } else {
      mBoard.mApp->PlaySample(Sexy::SOUND_BUZZER);
    }
    break;

  case GameObjectType::OBJECT_TYPE_GLOVE:
    mCursorObject->mCursorType = CursorType::CURSOR_TYPE_GLOVE;
    mBoard.mApp->PlayFoley(FoleyType::FOLEY_DROP);
    break;

  case GameObjectType::OBJECT_TYPE_MONEY_SIGN:
    mCursorObject->mCursorType = CursorType::CURSOR_TYPE_MONEY_SIGN;
    mBoard.mApp->PlayFoley(FoleyType::FOLEY_DROP);
    break;

  case GameObjectType::OBJECT_TYPE_WHEELBARROW:
    mCursorObject->mCursorType = CursorType::CURSOR_TYPE_WHEELBARROW;
    mBoard.mApp->PlayFoley(FoleyType::FOLEY_DROP);
    break;

  case GameObjectType::OBJECT_TYPE_TREE_FOOD:
    if (mBoard.mChallenge->mTreeOfWisdom.CanFeed()) {
      if (mBoard.mApp->mPlayerInfo->mPurchases[static_cast<int>(StoreItem::STORE_ITEM_TREE_FOOD)] > PURCHASE_COUNT_OFFSET) {
        mCursorObject->mCursorType = CursorType::CURSOR_TYPE_TREE_FOOD;
      } else {
        mBoard.mApp->PlaySample(Sexy::SOUND_BUZZER);
      }
    }
    break;

  default:
    TOD_ASSERT(false);
    break;
  }

  mCursorObject->mType = SeedType();
}

// Handles a click with an empty cursor.
void BoardTools::MouseDownOnObject(int x, int y, int theClickCount, const HitResult &theHitResult) {
  switch (theHitResult.mObjectType) {
  case GameObjectType::OBJECT_TYPE_SEEDPACKET:
    if (!mBoard.mPaused) {
      (static_cast<SeedPacket *>(theHitResult.mObject))->MouseDown(x, y, theClickCount);
    }
    break;

  case GameObjectType::OBJECT_TYPE_NEXT_GARDEN:
    mBoard.mChallenge->GetMinigame().GotoNextGarden();
    mBoard.mApp->PlaySample(Sexy::SOUND_TAP);
    break;

  case GameObjectType::OBJECT_TYPE_SHOVEL:
  case GameObjectType::OBJECT_TYPE_WATERING_CAN:
  case GameObjectType::OBJECT_TYPE_FERTILIZER:
  case GameObjectType::OBJECT_TYPE_BUG_SPRAY:
  case GameObjectType::OBJECT_TYPE_PHONOGRAPH:
  case GameObjectType::OBJECT_TYPE_CHOCOLATE:
  case GameObjectType::OBJECT_TYPE_GLOVE:
  case GameObjectType::OBJECT_TYPE_MONEY_SIGN:
  case GameObjectType::OBJECT_TYPE_WHEELBARROW:
  case GameObjectType::OBJECT_TYPE_TREE_FOOD:
    PickUpTool(theHitResult.mObjectType);
    break;

  case GameObjectType::OBJECT_TYPE_PLANT:
    (static_cast<Plant *>(theHitResult.mObject))->MouseDown(x, y, theClickCount);
    break;

  default:
    break;
  }
}

void BoardTools::ClearCursor() {
  if ((mBoard.mTutorial.mAdvice->mDuration > 0) && (mBoard.mTutorial.mHelpIndex == AdviceType::ADVICE_PLANT_GRAVEBUSTERS_ON_GRAVES ||
                                                    mBoard.mTutorial.mHelpIndex == AdviceType::ADVICE_PLANT_LILYPAD_ON_WATER ||
                                                    mBoard.mTutorial.mHelpIndex == AdviceType::ADVICE_PLANT_TANGLEKELP_ON_WATER ||
                                                    mBoard.mTutorial.mHelpIndex == AdviceType::ADVICE_PLANT_SEASHROOM_ON_WATER ||
                                                    mBoard.mTutorial.mHelpIndex == AdviceType::ADVICE_PLANT_POTATOE_MINE_ON_LILY ||
                                                    mBoard.mTutorial.mHelpIndex == AdviceType::ADVICE_PLANT_WRONG_ART_TYPE || mBoard.mTutorial.mHelpIndex == AdviceType::ADVICE_PLANT_NEED_POT ||
                                                    mBoard.mTutorial.mHelpIndex == AdviceType::ADVICE_PLANT_NOT_PASSED_LINE ||
                                                    mBoard.mTutorial.mHelpIndex == AdviceType::ADVICE_PLANT_ONLY_ON_REPEATERS ||
                                                    mBoard.mTutorial.mHelpIndex == AdviceType::ADVICE_PLANT_ONLY_ON_MELONPULT ||
                                                    mBoard.mTutorial.mHelpIndex == AdviceType::ADVICE_PLANT_ONLY_ON_SUNFLOWER ||
                                                    mBoard.mTutorial.mHelpIndex == AdviceType::ADVICE_PLANT_ONLY_ON_SPIKEWEED ||
                                                    mBoard.mTutorial.mHelpIndex == AdviceType::ADVICE_PLANT_ONLY_ON_KERNELPULT)) {
    mBoard.mTutorial.ClearAdvice(mBoard.mTutorial.mHelpIndex);
  }

  mCursorObject->mType = SeedType();
  mCursorObject->mCursorType = CursorType::CURSOR_TYPE_NORMAL;
  mCursorObject->mSeedBankIndex = -1;
  mCursorObject->mCoinID = CoinID::COINID_NULL;
  mCursorObject->mDuplicatorPlantID = PlantID::PLANTID_NULL;
  mCursorObject->mCobCannonPlantID = PlantID::PLANTID_NULL;
  mCursorObject->mGlovePlantID = PlantID::PLANTID_NULL;
  mBoard.mApp->SetCursor(CURSOR_POINTER);
  mBoard.mChallenge->GetMinigame().ClearCursor();

  if (mBoard.mTutorial.mTutorialState == TutorialState::TUTORIAL_LEVEL_1_PLANT_PEASHOOTER) {
    mBoard.mTutorial.SetTutorialState(TutorialState::TUTORIAL_LEVEL_1_PICK_UP_PEASHOOTER);
  } else if (mBoard.mTutorial.mTutorialState == TutorialState::TUTORIAL_LEVEL_2_PLANT_SUNFLOWER ||
             mBoard.mTutorial.mTutorialState == TutorialState::TUTORIAL_LEVEL_2_REFRESH_SUNFLOWER) {
    if (!mBoard.mSeedBank->mSeedPackets[1].CanPickUp()) {
      mBoard.mTutorial.SetTutorialState(TutorialState::TUTORIAL_LEVEL_2_REFRESH_SUNFLOWER);
    } else {
      mBoard.mTutorial.SetTutorialState(TutorialState::TUTORIAL_LEVEL_2_PICK_UP_SUNFLOWER);
    }
  } else if (mBoard.mTutorial.mTutorialState == TutorialState::TUTORIAL_MORESUN_PLANT_SUNFLOWER ||
             mBoard.mTutorial.mTutorialState == TutorialState::TUTORIAL_MORESUN_REFRESH_SUNFLOWER) {
    if (!mBoard.mSeedBank->mSeedPackets[1].CanPickUp()) {
      mBoard.mTutorial.SetTutorialState(TutorialState::TUTORIAL_MORESUN_REFRESH_SUNFLOWER);
    } else {
      mBoard.mTutorial.SetTutorialState(TutorialState::TUTORIAL_MORESUN_PICK_UP_SUNFLOWER);
    }
  } else if (mBoard.mTutorial.mTutorialState == TutorialState::TUTORIAL_SHOVEL_DIG) {
    mBoard.mTutorial.SetTutorialState(TutorialState::TUTORIAL_SHOVEL_PICKUP);
  }
}

void BoardTools::HandleCursorClick(int x, int y, int theClickCount, const HitResult &theHitResult) {
  CursorType const aCursor = mCursorObject->mCursorType;
  if (theHitResult.mObjectType == GameObjectType::OBJECT_TYPE_NONE) {
    if (aCursor == CursorType::CURSOR_TYPE_COBCANNON_TARGET) {
      MouseDownCobcannonFire(x, y, theClickCount);
      UpdateCursor();
      return;
    }
  } else if (theHitResult.mObjectType == GameObjectType::OBJECT_TYPE_COIN && theClickCount >= 0) {
    Coin *aCoin = static_cast<Coin *>(theHitResult.mObject);
    if (aCoin->mBoard) {
      aCoin->MouseDown(x, y, theClickCount);
    }
    UpdateCursor();
    return;
  }

  if (IsToolCursor(aCursor)) {
    MouseDownWithTool(x, y, theClickCount, aCursor);
  } else if (IsPlantInCursor()) {
    MouseDownWithPlant(x, y, theClickCount);
  } else {
    MouseDownOnObject(x, y, theClickCount, theHitResult);
  }

  UpdateCursor();
}

bool BoardTools::CanUseQuickKeyBinds() const {
  if (mBoard.mPaused || mBoard.mTimeStopCounter > 0 || mBoard.mCompletion.mBoardFadeOutCounter >= 0 ||
      mBoard.mApp->GetDialogCount() > 0 || mBoard.IsScaryPotterDaveTalking() ||
      mBoard.mApp->mCrazyDaveState != CrazyDaveState::CRAZY_DAVE_OFF) {
    return false;
  }

  return !mBoard.mApp->mWidgetManager->mKeyDown[static_cast<int>(KeyCode::KEYCODE_CONTROL)];
}

GameObjectType BoardTools::GetZenToolAtSlot(int theSlotIndex) const {
  if (theSlotIndex < 0) {
    return GameObjectType::OBJECT_TYPE_NONE;
  }

  int aCurrentSlot = 0;
  for (int i = static_cast<int>(GameObjectType::OBJECT_TYPE_WATERING_CAN);
       i <= static_cast<int>(GameObjectType::OBJECT_TYPE_TREE_FOOD); i++) {
    auto const aTool = static_cast<GameObjectType>(i);
    if (!CanUseGameObject(aTool)) {
      continue;
    }
    if (aCurrentSlot == theSlotIndex) {
      return aTool;
    }
    aCurrentSlot++;
  }
  return GameObjectType::OBJECT_TYPE_NONE;
}

void BoardTools::ToggleShovel() {
  if (mBoard.mApp->HasTrait(GameModeTraits::GARDEN) || !mShowShovel) {
    return;
  }

  if (mBoard.mApp->mGameScene != GameScenes::SCENE_PLAYING && !mBoard.mCutScene->IsInShovelTutorial()) {
    return;
  }

  if (mCursorObject->mCursorType == CursorType::CURSOR_TYPE_SHOVEL) {
    ClearCursor();
    mBoard.mApp->PlayFoley(FoleyType::FOLEY_DROP);
    UpdateCursor();
    return;
  }

  if (mCursorObject->mCursorType != CursorType::CURSOR_TYPE_NORMAL) {
    RefreshSeedPacketFromCursor();
  }
  PickUpTool(GameObjectType::OBJECT_TYPE_SHOVEL);
  UpdateCursor();
}

void BoardTools::SelectSeedSlot(int theSlotIndex) {
  if (mBoard.mApp->IsSlotMachineLevel() || mBoard.mSeedBank == nullptr) {
    return;
  }

  SeedBank &aSeedBank = *mBoard.mSeedBank;
  if (aSeedBank.mY + aSeedBank.mHeight <= 0) {
    return;
  }

  int const aNumPackets = ClampInt(aSeedBank.mNumPackets, 0, SEEDBANK_MAX);
  if (theSlotIndex < 0 || theSlotIndex >= aNumPackets) {
    return;
  }

  SeedPacket &aPacket = aSeedBank.mSeedPackets[theSlotIndex];
  if (aPacket.mPacketType == SeedType() || aPacket.mSlotMachineCountDown > 0) {
    return;
  }
  if (mBoard.HasConveyorBeltSeedBank() && aPacket.mX + aPacket.mOffsetX >= aSeedBank.mWidth - 5) {
    return;
  }

  if (mCursorObject->mCursorType == CursorType::CURSOR_TYPE_PLANT_FROM_BANK &&
      mCursorObject->mSeedBankIndex == theSlotIndex) {
    DropPlantFromCursor();
    UpdateCursor();
    return;
  }

  if (mCursorObject->mCursorType != CursorType::CURSOR_TYPE_NORMAL &&
      mCursorObject->mCursorType != CursorType::CURSOR_TYPE_HAMMER) {
    RefreshSeedPacketFromCursor();
  }

  aPacket.MouseDown(0, 0, 1);
  UpdateCursor();
}

void BoardTools::SelectZenToolSlot(int theSlotIndex) {
  GameObjectType const aTool = GetZenToolAtSlot(theSlotIndex);
  if (aTool == GameObjectType::OBJECT_TYPE_NONE) {
    return;
  }

  if (aTool == GameObjectType::OBJECT_TYPE_TREE_FOOD && !mBoard.mChallenge->mTreeOfWisdom.CanFeed()) {
    return;
  }

  if (mBoard.mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_ZEN_GARDEN) {
    if (mBoard.mChallenge->mChallengeState == ChallengeState::STATECHALLENGE_ZEN_FADING) {
      mBoard.mChallenge->mChallengeState = ChallengeState::STATECHALLENGE_NORMAL;
    }
    mBoard.mChallenge->mChallengeStateCounter = 3000;
  }

  CursorType const aTargetCursor = GetCursorTypeForZenTool(aTool);
  if (mCursorObject->mCursorType == aTargetCursor) {
    ClearCursor();
    mBoard.mApp->PlayFoley(FoleyType::FOLEY_DROP);
    UpdateCursor();
    return;
  }

  if (mCursorObject->mCursorType != CursorType::CURSOR_TYPE_NORMAL) {
    ClearCursor();
  }
  PickUpTool(aTool);
  UpdateCursor();
}

void BoardTools::HandleKeyDown(KeyCode theKey) {
  if (!CanUseQuickKeyBinds()) {
    return;
  }

  if (theKey == KeyCode::KEYCODE_S) {
    ToggleShovel();
    return;
  }

  if (mBoard.mApp->mGameScene != GameScenes::SCENE_PLAYING) {
    return;
  }

  if (theKey == KeyCode::KEYCODE_F) {
    if (mBoard.mSpeedButton && !mBoard.mSpeedButton->mBtnNoDraw) {
      mBoard.mApp->mSpeedUp = !mBoard.mApp->mSpeedUp;
      mBoard.mApp->PlaySample(Sexy::SOUND_GRAVEBUTTON);
    }
    return;
  }

  if (const std::optional<int> aSlotIndex = GetSlotIndexFromKey(theKey)) {
    if (mBoard.mApp->HasTrait(GameModeTraits::GARDEN)) {
      SelectZenToolSlot(*aSlotIndex);
    } else {
      SelectSeedSlot(*aSlotIndex);
    }
  }
}

void BoardTools::Sync(SaveContext &theContext) {
  SYNC(mPrevMouseX);
  SYNC(mPrevMouseY);
  SYNC(mShowShovel);
  SYNC(mCobCannonCursorDelayCounter);
  SYNC(mCobCannonMouseX);
  SYNC(mCobCannonMouseY);
  theContext.Sync("cursorPreview", *mCursorPreview);
  theContext.Sync("cursorObject", *mCursorObject);
}
