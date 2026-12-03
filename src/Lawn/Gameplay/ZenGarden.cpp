#include "Gameplay/ZenGarden.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <limits>
#include <ranges>
#include <span>
#include <string>
#include <vector>

#include "Common/ConstEnums.hpp"
#include "Common/Resources.hpp"
#include "Gameplay/Board.hpp"
#include "Gameplay/Challenge.hpp"
#include "Gameplay/CursorObject.hpp"
#include "Gameplay/LawnGridSize.hpp"
#include "Graphics/ReanimationLawn.hpp"
#include "LawnApp.hpp"
#include "Objects/CoinType.hpp"
#include "Objects/Coins/Money.hpp"
#include "Objects/Coins/Presents.hpp"
#include "Objects/GridItem.hpp"
#include "Objects/Plant.hpp"
#include "Objects/PlantDefinition.hpp"
#include "Objects/PlantType.hpp"
#include "Objects/Plants/AllPlants.hpp"
#include "Save/PlayerInfo.hpp"
#include "SexyAppFramework/Common.hpp"
#include "SexyAppFramework/Graphics.hpp"
#include "SexyAppFramework/Platform.hpp"
#include "SexyAppFramework/Rect.hpp"
#include "SexyAppFramework/SexyAppBase.hpp"
#include "System/Music.hpp"
#include "TodLib/Attachment.hpp"
#include "TodLib/EffectSystem.hpp"
#include "TodLib/Reanimator.hpp"
#include "TodLib/TodCommon.hpp"
#include "TodLib/TodDebug.hpp"
#include "TodLib/TodFoley.hpp"
#include "TodLib/TodParticle.hpp"
#include "TodLib/TodStringFile.hpp"
#include "Widget/GameButton.hpp"
#include "Widget/LawnDialog.hpp"
#include "Widget/StoreScreen.hpp"

using namespace Sexy;

namespace {
constexpr auto GREENHOUSE_GRID_PLACEMENTS = std::to_array<SpecialGridPlacement>({
    {73, 73, 0, 0},
    {155, 71, 1, 0},
    {239, 68, 2, 0},
    {321, 73, 3, 0},
    {406, 71, 4, 0},
    {484, 67, 5, 0},
    {566, 70, 6, 0},
    {648, 72, 7, 0},
    {67, 168, 0, 1},
    {150, 165, 1, 1},
    {232, 170, 2, 1},
    {314, 175, 3, 1},
    {416, 173, 4, 1},
    {497, 170, 5, 1},
    {578, 164, 6, 1},
    {660, 168, 7, 1},
    {41, 268, 0, 2},
    {130, 266, 1, 2},
    {219, 260, 2, 2},
    {310, 266, 3, 2},
    {416, 267, 4, 2},
    {504, 261, 5, 2},
    {594, 265, 6, 2},
    {684, 269, 7, 2},
    {37, 371, 0, 3},
    {124, 369, 1, 3},
    {211, 368, 2, 3},
    {302, 369, 3, 3},
    {425, 375, 4, 3},
    {512, 368, 5, 3},
    {602, 365, 6, 3},
    {691, 368, 7, 3},
});

constexpr auto MUSHROOM_GRID_PLACEMENTS = std::to_array<SpecialGridPlacement>({
    {110, 441, 0, 0},
    {237, 360, 1, 0},
    {298, 458, 2, 0},
    {355, 296, 3, 0},
    {387, 203, 4, 0},
    {460, 385, 5, 0},
    {486, 478, 6, 0},
    {552, 283, 7, 0},
});

constexpr auto AQUARIUM_GRID_PLACEMENTS = std::to_array<SpecialGridPlacement>({
    {113, 185, 0, 0},
    {306, 120, 1, 0},
    {356, 270, 2, 0},
    {622, 120, 3, 0},
    {669, 270, 4, 0},
    {122, 355, 5, 0},
    {365, 458, 6, 0},
    {504, 417, 7, 0},
});

} // namespace

ZenGarden::ZenGarden() : mApp(static_cast<LawnApp *>(gSexyAppBase)) {
}

void ZenGarden::DrawPottedPlantIcon(Graphics *g, float x, float y, PottedPlant *thePottedPlant) const {
  DrawPottedPlant(g, x, y, thePottedPlant, 0.7f, true);
}

void ZenGarden::DrawPottedPlant(Graphics *g, float x, float y, PottedPlant *thePottedPlant, float theScale,
                                bool theDrawPot) const {
  Graphics aPottedPlantG(*g);
  aPottedPlantG.mScaleX = theScale;
  aPottedPlantG.mScaleY = theScale;

  DrawVariation aPlantVariation = DrawVariation::VARIATION_NORMAL;
  SeedType aSeedType = thePottedPlant->mSeedType;
  if (thePottedPlant->mPlantAge == PottedPlantAge::PLANTAGE_SPROUT) {
    aSeedType = SeedType::Of<Plants::Sprout>();
    if (thePottedPlant->mSeedType != SeedType::Of<Plants::Marigold>()) {
      aPlantVariation = DrawVariation::VARIATION_SPROUT_NO_FLOWER;
    }
  } else if ((aSeedType == SeedType::Of<Plants::TangleKelp>() || aSeedType == SeedType::Of<Plants::SeaShroom>()) &&
             thePottedPlant->mWhichZenGarden == GardenType::GARDEN_AQUARIUM) {
    aPlantVariation = DrawVariation::VARIATION_AQUARIUM;
  } else {
    aPlantVariation = thePottedPlant->mDrawVariation;
  }

  float aOffsetX = 0.0f;
  float aOffsetY = PlantDrawHeightOffset(mBoard, nullptr, aSeedType, -1, -1);
  if (theDrawPot) {
    float aPotOffsetY = theScale * 0.0f - 0.0f + 0.0f;
    aPotOffsetY += PlantDrawHeightOffset(mBoard, nullptr, SeedType::Of<Plants::FlowerPot>(), -1, -1);

    DrawVariation aPotVariation2 = DrawVariation::VARIATION_ZEN_GARDEN;
    if (Plant::IsAquatic(aSeedType)) {
      aPotVariation2 = DrawVariation::VARIATION_ZEN_GARDEN_WATER;
    }

    Plant::DrawSeedType(&aPottedPlantG, SeedType::Of<Plants::FlowerPot>(), SeedType(), aPotVariation2, x,
                        y + aPotOffsetY * theScale);
  }

  if (thePottedPlant->mFacing == PottedPlant::FacingDirection::FACING_LEFT) {
    aPottedPlantG.mScaleX = -theScale;
    aOffsetX += 80.0f * theScale;
  }

  if (thePottedPlant->mPlantAge == PottedPlantAge::PLANTAGE_SMALL) {
    aOffsetX += 20.0f * aPottedPlantG.mScaleX;
    aOffsetY += 40.0f * aPottedPlantG.mScaleY;
    aPottedPlantG.mScaleX *= 0.5f;
    aPottedPlantG.mScaleY *= 0.5f;
  } else if (thePottedPlant->mPlantAge == PottedPlantAge::PLANTAGE_MEDIUM) {
    aOffsetX += 10.0f * aPottedPlantG.mScaleX;
    aOffsetY += 20.0f * aPottedPlantG.mScaleY;
    aPottedPlantG.mScaleX *= 0.75f;
    aPottedPlantG.mScaleY *= 0.75f;
  }

  if (theDrawPot) {
    aOffsetY += PlantFlowerPotHeightOffset(aSeedType, theScale);
  }
  aOffsetY += PlantPottedDrawHeightOffset(aSeedType, aPottedPlantG.mScaleY);

  Plant::DrawSeedType(&aPottedPlantG, aSeedType, SeedType(), aPlantVariation, x + aOffsetX, y + aOffsetY);
}

void ZenGarden::PlantSetLaunchCounter(Plant *thePlant) const {
  int const aTime = PlantGetMinutesSinceHappy(thePlant);
  int const aCounterMax = TodAnimateCurve(5, 30, aTime, 3000, 15000, TodCurves::CURVE_LINEAR);
  thePlant->mLaunchCounter = RandRangeInt(1800, aCounterMax);
}

Plant *ZenGarden::PlacePottedPlant(int thePottedPlantIndex) const {
  PottedPlant const *aPottedPlant = PottedPlantFromIndex(thePottedPlantIndex);
  if (aPottedPlant == nullptr) {
    return nullptr;
  }

  SeedType aSeedType = aPottedPlant->mSeedType;
  if (aPottedPlant->mPlantAge == PottedPlantAge::PLANTAGE_SPROUT) {
    aSeedType = SeedType::Of<Plants::Sprout>();
  }

  if (mGardenType != GardenType::GARDEN_AQUARIUM &&
      (mGardenType != GardenType::GARDEN_MUSHROOM || Plant::IsAquatic(aSeedType))) {
    Plant *aPot =
        mBoard->NewPlant(aPottedPlant->mX, aPottedPlant->mY, SeedType::Of<Plants::FlowerPot>(), SeedType());
    if (aPot == nullptr) {
      return nullptr;
    }

    aPot->mRenderOrder = Board::MakeRenderOrder(RenderLayer::RENDER_LAYER_PLANT, 0, aPot->mY);
    aPot->mStateCountdown = 0;

    Reanimation *aPotReanim = mApp->ReanimationTryToGet(aPot->mBodyReanimID);
    if (aPotReanim && Plant::IsAquatic(aSeedType)) {
      aPotReanim->SetFramesForLayer("anim_waterplants");
    } else if (aPotReanim) {
      aPotReanim->SetFramesForLayer("anim_zengarden");
    }
  }

  Plant *aPlant = mBoard->NewPlant(aPottedPlant->mX, aPottedPlant->mY, aSeedType, SeedType());
  if (aPlant == nullptr) {
    return nullptr;
  }

  aPlant->mPottedPlantIndex = thePottedPlantIndex;
  aPlant->mRenderOrder = Board::MakeRenderOrder(RenderLayer::RENDER_LAYER_PLANT, 0, aPlant->mY + 1);
  aPlant->mStateCountdown = 0;

  Reanimation *aPlantReanim = mApp->ReanimationTryToGet(aPlant->mBodyReanimID);
  if (aPlantReanim) {
    if (aSeedType == SeedType::Of<Plants::Sprout>()) {
      if (aPottedPlant->mSeedType != SeedType::Of<Plants::Marigold>()) {
        aPlantReanim->SetFramesForLayer("anim_idle_noflower");
      }
    } else if ((aSeedType == SeedType::Of<Plants::TangleKelp>() || aSeedType == SeedType::Of<Plants::SeaShroom>()) &&
               mGardenType == GardenType::GARDEN_AQUARIUM) {
      aPlantReanim->SetFramesForLayer("anim_idle_aquarium");
    } else if (aPottedPlant->mDrawVariation != DrawVariation::VARIATION_NORMAL) {
      ReanimatorCache::UpdateReanimationForVariation(aPlantReanim, aPottedPlant->mDrawVariation);
    }

    aPlant->UpdateReanim();
    aPlantReanim->Update();
  }

  PlantSetLaunchCounter(aPlant);
  UpdatePlantEffectState(aPlant);
  return aPlant;
}

void ZenGarden::RemovePottedPlant(Plant *thePlant) const {
  thePlant->Die();
  Plant *aPot = mBoard->mGrid.GetTopPlantAt(thePlant->mPlantCol, thePlant->mRow, PlantPriority::TOPPLANT_ONLY_UNDER_PLANT);
  if (aPot) {
    aPot->Die();
  }
}

PottedPlant *ZenGarden::PottedPlantFromIndex(int thePottedPlantIndex) const {
  TOD_ASSERT(thePottedPlantIndex >= 0 && thePottedPlantIndex < mApp->mPlayerInfo->mNumPottedPlants);
  if (thePottedPlantIndex < 0 || thePottedPlantIndex >= mApp->mPlayerInfo->mNumPottedPlants ||
      thePottedPlantIndex >= MAX_POTTED_PLANTS) {
    return nullptr;
  }

  return &mApp->mPlayerInfo->mPottedPlant[thePottedPlantIndex];
}

void ZenGarden::ZenGardenInitLevel(bool /*theJustSwitchingGardens*/) {
  mBoard = mApp->mBoard;
  for (int i = 0; i < mApp->mPlayerInfo->mNumPottedPlants; i++) {
    PottedPlant const *aPottedPlant = PottedPlantFromIndex(i);
    if (aPottedPlant != nullptr && aPottedPlant->mWhichZenGarden == mGardenType) {
      PlacePottedPlant(i);
    }
  }

  mBoard->mChallenge->mChallengeStateCounter = 3000;
  AddStinky();
  mApp->mMusic->StartGameMusic();
}

bool ZenGarden::PlantCanHaveChocolate(Plant *thePlant) const {
  PottedPlant *aPottedPlant = PottedPlantFromIndex(thePlant->mPottedPlantIndex);
  if (aPottedPlant == nullptr) {
    return false;
  }

  return aPottedPlant->mPlantAge == PottedPlantAge::PLANTAGE_FULL && WasPlantNeedFulfilledToday(aPottedPlant) &&
         !PlantHighOnChocolate(aPottedPlant);
}

bool ZenGarden::CanDropChocolate() const {
  return HasPurchasedStinky() &&
         mApp->mPlayerInfo->mPurchases[static_cast<int>(StoreItem::STORE_ITEM_CHOCOLATE)] - PURCHASE_COUNT_OFFSET < 10;
}

bool ZenGarden::IsZenGardenFull(bool theIncludeDroppedPresents) const {
  int aNumDroppedPresents = 0;
  if (mBoard && theIncludeDroppedPresents) {
    aNumDroppedPresents += mBoard->mBank.CountCoinByType(CoinType::Of<Coins::AwardPresent>());
    aNumDroppedPresents += mBoard->mBank.CountCoinByType(CoinType::Of<Coins::PresentPlant>());
  }

  int aNumPottedPlantsInGarden = 0;
  for (int i = 0; i < mApp->mPlayerInfo->mNumPottedPlants; i++) {
    PottedPlant const *aPottedPlant = PottedPlantFromIndex(i);
    if (aPottedPlant != nullptr && aPottedPlant->mWhichZenGarden == GardenType::GARDEN_MAIN) {
      aNumPottedPlantsInGarden++;
    }
  }

  return aNumDroppedPresents + aNumPottedPlantsInGarden >= ZEN_MAX_GRIDSIZE_X * ZEN_MAX_GRIDSIZE_Y;
}

bool ZenGarden::CanDropPottedPlantLoot() const {
  return mApp->HasFinishedAdventure() && !IsZenGardenFull(true);
}

bool ZenGarden::FindOpenZenGardenSpot(int &theSpotX, int &theSpotY) const {
  std::array<TodWeightedGridArray, ZEN_MAX_GRIDSIZE_X * ZEN_MAX_GRIDSIZE_Y> aPicks{};
  int aPickCount = 0;

  for (int x = 0; x < ZEN_MAX_GRIDSIZE_X; x++) {
    for (int y = 0; y < ZEN_MAX_GRIDSIZE_Y; y++) {
      bool aSpotOccupied = false;
      for (int i = 0; i < mApp->mPlayerInfo->mNumPottedPlants; i++) {
        PottedPlant const *aPottedPlant = PottedPlantFromIndex(i);
        if (aPottedPlant != nullptr && aPottedPlant->mWhichZenGarden == GardenType::GARDEN_MAIN &&
            aPottedPlant->mX == x && aPottedPlant->mY == y) {
          aSpotOccupied = true;
          break;
        }
      }

      if (!aSpotOccupied) {
        aPicks[aPickCount++] = {x, y, 1};
      }
    }
  }

  auto aOpenSpots = std::span(aPicks).first(aPickCount);
  if (aOpenSpots.empty()) {
    return false;
  }

  if (mApp->mCrazyDaveMessageIndex != -1) {
    auto const aObscuredSpots = std::ranges::partition(aOpenSpots, [](const TodWeightedGridArray &theSpot) {
      return theSpot.mX >= 2 && theSpot.mY >= 1;
    });
    if (aObscuredSpots.begin() != aOpenSpots.begin()) {
      aOpenSpots = aOpenSpots.first(aObscuredSpots.begin() - aOpenSpots.begin());
    }
  }

  const TodWeightedGridArray *aSpot = TodPickFromWeightedGridArray(aOpenSpots);
  theSpotX = aSpot->mX;
  theSpotY = aSpot->mY;
  return true;
}

void ZenGarden::AddPottedPlant(PottedPlant *thePottedPlant) const {
  TOD_ASSERT(mApp->mPlayerInfo->mNumPottedPlants < MAX_POTTED_PLANTS);
  if (mApp->mPlayerInfo->mNumPottedPlants < 0 || mApp->mPlayerInfo->mNumPottedPlants >= MAX_POTTED_PLANTS) {
    return;
  }

  int aSpotX = 0;
  int aSpotY = 0;
  if (!FindOpenZenGardenSpot(aSpotX, aSpotY)) {
    return;
  }

  int const aPottedPlantIndex = mApp->mPlayerInfo->mNumPottedPlants;
  PottedPlant *aPottedPlant = &mApp->mPlayerInfo->mPottedPlant[aPottedPlantIndex];
  *aPottedPlant = *thePottedPlant;
  aPottedPlant->mWhichZenGarden = GardenType::GARDEN_MAIN;
  aPottedPlant->mLastWateredTime = 0LL;
  aPottedPlant->mX = aSpotX;
  aPottedPlant->mY = aSpotY;
  mApp->mPlayerInfo->mNumPottedPlants++;

  if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_ZEN_GARDEN && mBoard &&
      aPottedPlant->mWhichZenGarden == mGardenType) {
    Plant *aPlant = PlacePottedPlant(aPottedPlantIndex);
    if (mApp->GetDialog(static_cast<int>(Dialogs::DIALOG_STORE)) == nullptr) {
      mBoard->DoPlantingEffects(aPottedPlant->mX, aPottedPlant->mY, aPlant);
    }
  }
}

int ZenGarden::GetPlantSellPrice(Plant *thePlant) const {
  PottedPlant const *aPottedPlant = PottedPlantFromIndex(thePlant->mPottedPlantIndex);
  if (aPottedPlant == nullptr) {
    return 0;
  }

  if (aPottedPlant->mSeedType == SeedType::Of<Plants::Marigold>()) {
    if (aPottedPlant->mPlantAge == PottedPlantAge::PLANTAGE_SPROUT) {
      return 150;
    }
    if (aPottedPlant->mPlantAge == PottedPlantAge::PLANTAGE_SMALL) {
      return 200;
    }
    if (aPottedPlant->mPlantAge == PottedPlantAge::PLANTAGE_MEDIUM) {
      return 250;
    }
    if (aPottedPlant->mPlantAge == PottedPlantAge::PLANTAGE_FULL) {
      return 300;
    }
    TOD_ASSERT(false);
  }
  if (aPottedPlant->mPlantAge == PottedPlantAge::PLANTAGE_SPROUT) {
    return 150;
  }
  if (aPottedPlant->mPlantAge == PottedPlantAge::PLANTAGE_SMALL) {
    return 300;
  }
  if (aPottedPlant->mPlantAge == PottedPlantAge::PLANTAGE_MEDIUM) {
    return 500;
  }
  if (aPottedPlant->mPlantAge == PottedPlantAge::PLANTAGE_FULL) {
    if (Plant::IsNocturnal(aPottedPlant->mSeedType) || Plant::IsAquatic(aPottedPlant->mSeedType)) {
      return 1000;
    }
    return 800;
  }
  TOD_ASSERT(false);
  return 0;
}

void ZenGarden::MouseDownWithMoneySign(Plant *thePlant) const {
  mBoard->mTools.ClearCursor();
  if (PottedPlantFromIndex(thePlant->mPottedPlantIndex) == nullptr) {
    return;
  }

  std::string const aHeader = TodStringTranslate("[ZEN_SELL_HEADER]");
  std::string const aLines = TodStringTranslate("[ZEN_SELL_LINES]");
  int const aPrice = GetPlantSellPrice(thePlant);
  if (mApp->mCrazyDaveState == CrazyDaveState::CRAZY_DAVE_OFF) {
    mApp->CrazyDaveEnter();
  }

  PottedPlant *aPottedPlant = PottedPlantFromIndex(thePlant->mPottedPlantIndex);
  if (aPottedPlant == nullptr) {
    return;
  }
  std::string aMessageText = mApp->GetCrazyDaveText(1700);
  aMessageText = TodReplaceNumberString(aMessageText, "{SELL_PRICE}", aPrice);

  std::string aPlantName;
  if (thePlant->Is<Plants::Sprout>() && aPottedPlant->mSeedType == SeedType::Of<Plants::Marigold>()) {
    aPlantName = TodStringTranslate("[MARIGOLD_SPROUT]");
  } else {
    aPlantName = Plant::GetNameString(thePlant->GetType(), thePlant->mImitaterType);
  }
  aMessageText = TodReplaceString(aMessageText, "{PLANT_TYPE}", aPlantName);

  mApp->CrazyDaveTalkMessage(aMessageText);
  Reanimation *aCrazyDaveReanim = mApp->ReanimationGet(mApp->mCrazyDaveReanimID);
  aCrazyDaveReanim->PlayReanim("anim_blahblah", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 20, 12.0f);

  Dialog *aDialog = mApp->DoDialog(static_cast<int>(Dialogs::DIALOG_ZEN_SELL), true, aHeader, aLines, "", Dialog::BUTTONS_YES_NO);
  aDialog->mX += 120;
  aDialog->mY += 60;
  mBoard->mBank.ShowCoinBank();
  int const aResult = aDialog->WaitForResult(true);
  mApp->CrazyDaveLeave();

  if (aResult == Dialog::ID_YES) {
    mApp->mPlayerInfo->AddCoins(aPrice);
    mBoard->mStats.mCoinsCollected += aPrice;

    int const aNumPlantsAfterThis = mApp->mPlayerInfo->mNumPottedPlants - thePlant->mPottedPlantIndex - 1;
    if (aNumPlantsAfterThis > 0) {
      memmove(aPottedPlant, aPottedPlant + 1, aNumPlantsAfterThis * sizeof(PottedPlant));

      for (Plant *aUpdatePlant : mBoard->Plants()) {
        if (aUpdatePlant->mPottedPlantIndex > thePlant->mPottedPlantIndex) {
          aUpdatePlant->mPottedPlantIndex--;
        }
      }
    }

    mApp->mPlayerInfo->mNumPottedPlants--;
    mApp->PlayFoley(FoleyType::FOLEY_USE_SHOVEL);
    RemovePottedPlant(thePlant);
  }
}

void ZenGarden::PlantFertilized(Plant *thePlant) const {
  PottedPlant *aPottedPlant = PottedPlantFromIndex(thePlant->mPottedPlantIndex);
  if (aPottedPlant == nullptr) {
    return;
  }
  if (aPottedPlant == nullptr || aPottedPlant->mPlantAge >= PottedPlantAge::PLANTAGE_FULL) {
    return;
  }

  aPottedPlant->mLastFertilizedTime = std::time(nullptr);
  aPottedPlant->mPlantAge = static_cast<PottedPlantAge>(static_cast<int>(aPottedPlant->mPlantAge) + 1);
  aPottedPlant->mPlantNeed = PottedPlantNeed::PLANTNEED_NONE;
  aPottedPlant->mTimesFed = 0;

  if (aPottedPlant->mPlantAge == PottedPlantAge::PLANTAGE_SMALL) {
    RemovePottedPlant(thePlant);
    PlacePottedPlant(thePlant->mPottedPlantIndex);
    mApp->PlaySample(SOUND_LOADINGBAR_FLOWER);
  } else {
    thePlant->mStateCountdown = 100;
    mApp->PlayFoley(FoleyType::FOLEY_PLANTGROW);
  }

  mApp->PlayFoley(FoleyType::FOLEY_SPAWN_SUN);
  if (aPottedPlant->mPlantAge == PottedPlantAge::PLANTAGE_SMALL) {
    mBoard->AddCoin<Coins::Gold>(thePlant->mX + 40, thePlant->mY, CoinMotion::COIN_MOTION_COIN);
  } else if (aPottedPlant->mPlantAge == PottedPlantAge::PLANTAGE_MEDIUM) {
    mBoard->AddCoin<Coins::Gold>(thePlant->mX + 30, thePlant->mY, CoinMotion::COIN_MOTION_COIN);
    mBoard->AddCoin<Coins::Gold>(thePlant->mX + 50, thePlant->mY, CoinMotion::COIN_MOTION_COIN);
  } else if (aPottedPlant->mPlantAge == PottedPlantAge::PLANTAGE_FULL) {
    if (aPottedPlant->mSeedType == SeedType::Of<Plants::Marigold>()) {
      mBoard->AddCoin<Coins::Diamond>(thePlant->mX + 40, thePlant->mY, CoinMotion::COIN_MOTION_COIN);
    } else {
      mBoard->AddCoin<Coins::Diamond>(thePlant->mX + 10, thePlant->mY, CoinMotion::COIN_MOTION_COIN);
      mBoard->AddCoin<Coins::Diamond>(thePlant->mX + 70, thePlant->mY, CoinMotion::COIN_MOTION_COIN);
    }
  }
}

void ZenGarden::PlantFulfillNeed(Plant *thePlant) const {
  PottedPlant *aPottedPlant = PottedPlantFromIndex(thePlant->mPottedPlantIndex);
  if (aPottedPlant == nullptr) {
    return;
  }

  aPottedPlant->mLastNeedFulfilledTime = std::time(nullptr);
  aPottedPlant->mPlantNeed = PottedPlantNeed::PLANTNEED_NONE;
  aPottedPlant->mTimesFed = 0;

  mApp->PlayFoley(FoleyType::FOLEY_PRIZE);
  mApp->PlayFoley(FoleyType::FOLEY_SPAWN_SUN);
  mBoard->AddCoin<Coins::Gold>(thePlant->mX + 40, thePlant->mY, CoinMotion::COIN_MOTION_COIN);
  if (Plant::IsNocturnal(thePlant->GetType()) || Plant::IsAquatic(thePlant->GetType())) {
    mBoard->AddCoin<Coins::Gold>(thePlant->mX + 10, thePlant->mY, CoinMotion::COIN_MOTION_COIN);
    mBoard->AddCoin<Coins::Gold>(thePlant->mX + 70, thePlant->mY, CoinMotion::COIN_MOTION_COIN);
  }
}

bool ZenGarden::PlantsNeedWater() const {
  for (int i = 0; i < mApp->mPlayerInfo->mNumPottedPlants; i++) {
    PottedPlant *aPottedPlant = PottedPlantFromIndex(i);
    if (aPottedPlant != nullptr && GetPlantsNeed(aPottedPlant) == PottedPlantNeed::PLANTNEED_WATER) {
      return true;
    }
  }
  return false;
}

bool ZenGarden::PlantCanBeWatered(Plant *thePlant) const {
  if (thePlant->mPottedPlantIndex == -1) {
    return false;
  }

  PottedPlant *aPottedPlant = PottedPlantFromIndex(thePlant->mPottedPlantIndex);
  if (aPottedPlant == nullptr) {
    return false;
  }

  return GetPlantsNeed(aPottedPlant) == PottedPlantNeed::PLANTNEED_WATER;
}

int ZenGarden::CountPlantsNeedingFertilizer() const {
  int aCount = 0;
  for (int i = 0; i < mApp->mPlayerInfo->mNumPottedPlants; i++) {
    PottedPlant *aPottedPlant = PottedPlantFromIndex(i);
    if (aPottedPlant != nullptr &&
        GetPlantsNeed(aPottedPlant) == PottedPlantNeed::PLANTNEED_FERTILIZER) {
      aCount++;
    }
  }
  return aCount;
}

bool ZenGarden::AllPlantsHaveBeenFertilized() const {
  for (int i = 0; i < mApp->mPlayerInfo->mNumPottedPlants; i++) {
    PottedPlant const *aPottedPlant = PottedPlantFromIndex(i);
    if (aPottedPlant != nullptr && aPottedPlant->mPlantAge == PottedPlantAge::PLANTAGE_SPROUT) {
      return false;
    }
  }
  return true;
}

void ZenGarden::PlantWatered(Plant *thePlant) const {
  PottedPlant *aPottedPlant = PottedPlantFromIndex(thePlant->mPottedPlantIndex);
  if (aPottedPlant == nullptr) {
    return;
  }

  aPottedPlant->mTimesFed++;
  int aTimeSpan = RandRangeInt(0, 8);
  if (mBoard->mTutorial.mTutorialState == TutorialState::TUTORIAL_ZEN_GARDEN_WATER_PLANT ||
      mBoard->mTutorial.mTutorialState == TutorialState::TUTORIAL_ZEN_GARDEN_KEEP_WATERING) {
    aTimeSpan = 9;
  }
  aPottedPlant->mLastWateredTime = std::time(nullptr) - static_cast<std::time_t>(aTimeSpan);

  mApp->PlayFoley(FoleyType::FOLEY_SPAWN_SUN);
  mBoard->AddCoin<Coins::Silver>(thePlant->mX + 40, thePlant->mY, CoinMotion::COIN_MOTION_COIN);
  if (aPottedPlant->mPlantAge == PottedPlantAge::PLANTAGE_FULL &&
      aPottedPlant->mPlantNeed == PottedPlantNeed::PLANTNEED_NONE) {
    aPottedPlant->mPlantNeed = static_cast<PottedPlantNeed>(RandRangeInt(static_cast<int>(PottedPlantNeed::PLANTNEED_BUGSPRAY),
                                                                         static_cast<int>(PottedPlantNeed::PLANTNEED_PHONOGRAPH)));
  }

  if (mBoard->mTutorial.mTutorialState == TutorialState::TUTORIAL_ZEN_GARDEN_WATER_PLANT) {
    mBoard->mTutorial.mTutorialState = TutorialState::TUTORIAL_ZEN_GARDEN_KEEP_WATERING;
    mBoard->mTutorial.DisplayAdvice("[ADVICE_ZEN_GARDEN_KEEP_WATERING]", MessageStyle::MESSAGE_STYLE_ZEN_GARDEN_LONG,
                                    AdviceType::ADVICE_NONE);
  }
}

void ZenGarden::UpdatePlantEffectState(Plant *thePlant) const {
  PottedPlant *aPottedPlant = PottedPlantFromIndex(thePlant->mPottedPlantIndex);
  if (aPottedPlant == nullptr) {
    return;
  }

  PlantState const aOriginalState = thePlant->mState;
  PottedPlantNeed const aPlantNeed = GetPlantsNeed(aPottedPlant);
  if (aPlantNeed == PottedPlantNeed::PLANTNEED_WATER) {
    thePlant->mState = PlantState::STATE_NOTREADY;
  } else if (aPlantNeed == PottedPlantNeed::PLANTNEED_NONE) {
    if (WasPlantNeedFulfilledToday(aPottedPlant)) {
      thePlant->mState = PlantState::STATE_ZEN_GARDEN_HAPPY;
    } else if (thePlant->mIsAsleep) {
      thePlant->mState = PlantState::STATE_NOTREADY;
    } else {
      thePlant->mState = PlantState::STATE_ZEN_GARDEN_WATERED;
    }
  } else {
    thePlant->mState = PlantState::STATE_ZEN_GARDEN_NEEDY;
  }
  if (aOriginalState == thePlant->mState) {
    return;
  }

  Plant const *aFlowerPot =
      mBoard->mGrid.GetTopPlantAt(thePlant->mPlantCol, thePlant->mRow, PlantPriority::TOPPLANT_ONLY_UNDER_PLANT);
  if (aFlowerPot && !Plant::IsAquatic(thePlant->GetType())) {
    Reanimation *aPotReanim = mApp->ReanimationGet(aFlowerPot->mBodyReanimID);
    if (thePlant->mState == PlantState::STATE_ZEN_GARDEN_WATERED ||
        thePlant->mState == PlantState::STATE_ZEN_GARDEN_NEEDY ||
        thePlant->mState == PlantState::STATE_ZEN_GARDEN_HAPPY) {
      aPotReanim->SetImageOverride("Pot_top", IMAGE_REANIM_POT_TOP_DARK);
    } else {
      aPotReanim->SetImageOverride("Pot_top", nullptr);
    }
  }
  if (aOriginalState == PlantState::STATE_ZEN_GARDEN_HAPPY) {
    RemoveHappyEffect(thePlant);
  }

  if (thePlant->mState == PlantState::STATE_ZEN_GARDEN_HAPPY) {
    thePlant->SetSleeping(false);
    AddHappyEffect(thePlant);
  } else if (Plant::IsNocturnal(thePlant->GetType()) && !mBoard->mScenery.StageIsNight()) {
    thePlant->SetSleeping(true);
  }
}

void ZenGarden::AddHappyEffect(Plant *thePlant) const {
  Plant *aFlowerPot =
      mBoard->mGrid.GetTopPlantAt(thePlant->mPlantCol, thePlant->mRow, PlantPriority::TOPPLANT_ONLY_UNDER_PLANT);
  if (aFlowerPot == nullptr) {
    thePlant->AddAttachedParticle(thePlant->mX + 40, thePlant->mY + 60, thePlant->mRenderOrder - 1,
                                  ParticleEffect::PARTICLE_POTTED_ZEN_GLOW);
  } else if (Plant::IsAquatic(thePlant->GetType())) {
    aFlowerPot->AddAttachedParticle(aFlowerPot->mX + 40, aFlowerPot->mY + 61, aFlowerPot->mRenderOrder - 1,
                                    ParticleEffect::PARTICLE_POTTED_WATER_PLANT_GLOW);
  } else {
    aFlowerPot->AddAttachedParticle(aFlowerPot->mX + 40, aFlowerPot->mY + 63, aFlowerPot->mRenderOrder - 1,
                                    ParticleEffect::PARTICLE_POTTED_ZEN_GLOW);
  }
}

void ZenGarden::RemoveHappyEffect(Plant *thePlant) const {
  Plant const *aFlowerPot =
      mBoard->mGrid.GetTopPlantAt(thePlant->mPlantCol, thePlant->mRow, PlantPriority::TOPPLANT_ONLY_UNDER_PLANT);
  TodParticleSystem *aParticleSystem = nullptr;
  if (aFlowerPot) {
    aParticleSystem = mApp->ParticleTryToGet(aFlowerPot->mParticleID);
  } else {
    aParticleSystem = mApp->ParticleTryToGet(thePlant->mParticleID);
  }
  if (aParticleSystem) {
    aParticleSystem->ParticleSystemDie();
  }
}

bool ZenGarden::WasPlantNeedFulfilledToday(PottedPlant *thePottedPlant) {
  std::time_t aNow = std::time(nullptr);
  if (aNow - thePottedPlant->mLastNeedFulfilledTime < 3600) {
    return true;
  }

  tm aNowTM{};
  tm aLastNeedFulfilledTM{};
  Sexy::Platform::LocalTime(aNow, aNowTM);
  Sexy::Platform::LocalTime(static_cast<std::time_t>(thePottedPlant->mLastNeedFulfilledTime), aLastNeedFulfilledTM);
  return aNowTM.tm_year <= aLastNeedFulfilledTM.tm_year && aNowTM.tm_yday <= aLastNeedFulfilledTM.tm_yday;
}

bool ZenGarden::PlantShouldRefreshNeed(PottedPlant *thePottedPlant) {
  std::time_t aNow = std::time(nullptr);
  if (aNow - thePottedPlant->mLastWateredTime < 3600) {
    return false;
  }

  tm aNowTM{};
  tm aLastWateredTM{};
  Sexy::Platform::LocalTime(aNow, aNowTM);
  Sexy::Platform::LocalTime(static_cast<std::time_t>(thePottedPlant->mLastWateredTime), aLastWateredTM);
  return aNowTM.tm_year > aLastWateredTM.tm_year || aNowTM.tm_yday > aLastWateredTM.tm_yday;
}

void ZenGarden::RefreshPlantNeeds(PottedPlant *thePottedPlant) {
  if (thePottedPlant->mPlantAge != PottedPlantAge::PLANTAGE_FULL || !PlantShouldRefreshNeed(thePottedPlant)) {
    return;
  }

  if (Plant::IsAquatic(thePottedPlant->mSeedType)) {
    thePottedPlant->mLastWateredTime = std::time(nullptr);
    thePottedPlant->mPlantNeed = static_cast<PottedPlantNeed>(RandRangeInt(static_cast<int>(PottedPlantNeed::PLANTNEED_BUGSPRAY),
                                                                           static_cast<int>(PottedPlantNeed::PLANTNEED_PHONOGRAPH)));
  } else {
    thePottedPlant->mTimesFed = 0;
    thePottedPlant->mPlantNeed = PottedPlantNeed::PLANTNEED_NONE;
  }
}

void ZenGarden::UpdatePlantNeeds() const {
  if (mApp->mPlayerInfo == nullptr) {
    return;
  }

  for (int i = 0; i < mApp->mPlayerInfo->mNumPottedPlants; i++) {
    PottedPlant *aPottedPlant = PottedPlantFromIndex(i);
    if (aPottedPlant != nullptr) {
      RefreshPlantNeeds(aPottedPlant);
    }
  }
}

bool ZenGarden::WasPlantFertilizedInLastHour(PottedPlant *thePottedPlant) {
  return std::time(nullptr) - thePottedPlant->mLastFertilizedTime < 3600;
}

PottedPlantNeed ZenGarden::GetPlantsNeed(PottedPlant *thePottedPlant) {
  if (thePottedPlant->mPlantAge != PottedPlantAge::PLANTAGE_SPROUT && Plant::IsNocturnal(thePottedPlant->mSeedType) &&
      thePottedPlant->mWhichZenGarden == GardenType::GARDEN_MAIN) {
    return PottedPlantNeed::PLANTNEED_NONE;
  }
  if (thePottedPlant->mWhichZenGarden == GardenType::GARDEN_WHEELBARROW) {
    return PottedPlantNeed::PLANTNEED_NONE;
  }

  std::time_t aNow = std::time(nullptr);
  bool const aTooLongSinceWatering = aNow - thePottedPlant->mLastWateredTime > 15;
  bool const aTooShortSinceWatering = aNow - thePottedPlant->mLastWateredTime < 3;

  if (WasPlantFertilizedInLastHour(thePottedPlant) || WasPlantNeedFulfilledToday(thePottedPlant)) {
    return PottedPlantNeed::PLANTNEED_NONE;
  }
  if (Plant::IsAquatic(thePottedPlant->mSeedType) && thePottedPlant->mPlantAge != PottedPlantAge::PLANTAGE_SPROUT) {
    if (thePottedPlant->mPlantAge == PottedPlantAge::PLANTAGE_FULL) {
      if (PlantShouldRefreshNeed(thePottedPlant)) {
        return PottedPlantNeed::PLANTNEED_NONE;
      }
      return thePottedPlant->mPlantNeed;
    }
    if (thePottedPlant->mWhichZenGarden != GardenType::GARDEN_AQUARIUM) {
      return PottedPlantNeed::PLANTNEED_NONE;
    }
    return PottedPlantNeed::PLANTNEED_FERTILIZER;
  }
  if (!aTooLongSinceWatering) {
    return PottedPlantNeed::PLANTNEED_NONE;
  }
  if (thePottedPlant->mTimesFed < thePottedPlant->mFeedingsPerGrow) {
    return PottedPlantNeed::PLANTNEED_WATER;
  }
  if (aTooShortSinceWatering) {
    return PottedPlantNeed::PLANTNEED_NONE;
  }
  if (thePottedPlant->mPlantAge != PottedPlantAge::PLANTAGE_FULL) {
    return PottedPlantNeed::PLANTNEED_FERTILIZER;
  }
  if (PlantShouldRefreshNeed(thePottedPlant)) {
    return PottedPlantNeed::PLANTNEED_NONE;
  }
  if (thePottedPlant->mPlantNeed != PottedPlantNeed::PLANTNEED_NONE) {
    return thePottedPlant->mPlantNeed;
  }
  return PottedPlantNeed::PLANTNEED_WATER;
}

void ZenGarden::MouseDownWithFeedingTool(int x, int y, CursorType theCursorType) const {
  Plant *aPlantToFeed = nullptr;
  {
    for (Plant *aPlant : mBoard->Plants()) {
      if (aPlant->mHighlighted && aPlant->mPottedPlantIndex != -1) {
        aPlantToFeed = aPlant;
        break;
      }
    }
  }

  if (theCursorType == CursorType::CURSOR_TYPE_CHOCOLATE) {
    TOD_ASSERT(mApp->mPlayerInfo->mPurchases[(int)StoreItem::STORE_ITEM_CHOCOLATE] > PURCHASE_COUNT_OFFSET);

    GridItem const *aStinky = GetStinky();
    if (aStinky && aStinky->mHighlighted) {
      WakeStinky();
      mApp->AddTodParticle(aStinky->mPosX + 40.0f, aStinky->mPosY + 40.0f, aStinky->mRenderOrder + 1,
                           ParticleEffect::PARTICLE_PRESENT_PICKUP);
      mApp->mPlayerInfo->mLastStinkyChocolateTime = time(nullptr);
      mApp->mPlayerInfo->mPurchases[static_cast<int>(StoreItem::STORE_ITEM_CHOCOLATE)]--;

      mApp->PlayFoley(FoleyType::FOLEY_WAKEUP);
      mApp->PlaySample(SOUND_MINDCONTROLLED);
    }

    if (aPlantToFeed) {
      mApp->mPlayerInfo->mPurchases[static_cast<int>(StoreItem::STORE_ITEM_CHOCOLATE)]--;
      FeedChocolateToPlant(aPlantToFeed);
      mApp->PlayFoley(FoleyType::FOLEY_WAKEUP);
    }
  }

  if (aPlantToFeed) {
    GridItem *aZenTool = mBoard->mGridItems.DataArrayAlloc();
    if (aZenTool == nullptr) {
      mBoard->mTools.ClearCursor();
      return;
    }

    aZenTool->mGridItemType = GridItemType::GRIDITEM_ZEN_TOOL;
    aZenTool->mGridX = aPlantToFeed->mPlantCol;
    aZenTool->mGridY = aPlantToFeed->mRow;
    aZenTool->mPosX = aPlantToFeed->mX + 40;
    aZenTool->mPosY = aPlantToFeed->mY + 40;
    aZenTool->mRenderOrder = Board::MakeRenderOrder(RenderLayer::RENDER_LAYER_ABOVE_UI, 0, 0);

    if (theCursorType == CursorType::CURSOR_TYPE_WATERING_CAN) {
      if (mApp->mPlayerInfo->mPurchases[static_cast<int>(StoreItem::STORE_ITEM_GOLD_WATERINGCAN)] != 0) {
        aZenTool->mPosX = x;
        aZenTool->mPosY = y;
        Reanimation *aWateringCanReanim =
            mApp->AddReanimation(x, y, 0, ReanimationType::REANIM_ZENGARDEN_WATERINGCAN);
        aWateringCanReanim->PlayReanim("anim_water_area", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 0, 8.0f);
        aZenTool->mGridItemReanimID = mApp->ReanimationGetID(aWateringCanReanim);
        aZenTool->mGridItemState = GridItemState::GRIDITEM_STATE_ZEN_TOOL_GOLD_WATERING_CAN;
        mApp->PlayFoley(FoleyType::FOLEY_WATERING);
      } else {
        Reanimation *aWateringCanReanim = mApp->AddReanimation(aPlantToFeed->mX + 32, aPlantToFeed->mY, 0,
                                                               ReanimationType::REANIM_ZENGARDEN_WATERINGCAN);
        aWateringCanReanim->PlayReanim("anim_water", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 0, 0.0f);
        aZenTool->mGridItemReanimID = mApp->ReanimationGetID(aWateringCanReanim);
        aZenTool->mGridItemState = GridItemState::GRIDITEM_STATE_ZEN_TOOL_GOLD_WATERING_CAN;
        mApp->PlayFoley(FoleyType::FOLEY_WATERING);
      }
    } else if (theCursorType == CursorType::CURSOR_TYPE_FERTILIZER) {
      Reanimation *aFertilizerReanim = mApp->AddReanimation(aPlantToFeed->mX, aPlantToFeed->mY, 0,
                                                            ReanimationType::REANIM_ZENGARDEN_FERTILIZER);
      aFertilizerReanim->mLoopType = ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD;
      aZenTool->mGridItemReanimID = mApp->ReanimationGetID(aFertilizerReanim);
      aZenTool->mGridItemState = GridItemState::GRIDITEM_STATE_ZEN_TOOL_FERTILIZER;
      mApp->PlayFoley(FoleyType::FOLEY_FERTILIZER);

      TOD_ASSERT(mApp->mPlayerInfo->mPurchases[(int)StoreItem::STORE_ITEM_FERTILIZER] > PURCHASE_COUNT_OFFSET);
      mApp->mPlayerInfo->mPurchases[static_cast<int>(StoreItem::STORE_ITEM_FERTILIZER)]--;
    } else if (theCursorType == CursorType::CURSOR_TYPE_BUG_SPRAY) {
      Reanimation *aBugSprayReanim = mApp->AddReanimation(aPlantToFeed->mX + 54, aPlantToFeed->mY, 0,
                                                          ReanimationType::REANIM_ZENGARDEN_BUGSPRAY);
      aBugSprayReanim->mLoopType = ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD;
      aZenTool->mGridItemReanimID = mApp->ReanimationGetID(aBugSprayReanim);
      aZenTool->mGridItemState = GridItemState::GRIDITEM_STATE_ZEN_TOOL_BUG_SPRAY;
      mApp->PlayFoley(FoleyType::FOLEY_BUGSPRAY);

      TOD_ASSERT(mApp->mPlayerInfo->mPurchases[(int)StoreItem::STORE_ITEM_BUG_SPRAY] > PURCHASE_COUNT_OFFSET);
      mApp->mPlayerInfo->mPurchases[static_cast<int>(StoreItem::STORE_ITEM_BUG_SPRAY)]--;
    } else if (theCursorType == CursorType::CURSOR_TYPE_PHONOGRAPH) {
      Reanimation *aPhonographReanim = mApp->AddReanimation(aPlantToFeed->mX + 20, aPlantToFeed->mY + 34, 0,
                                                            ReanimationType::REANIM_ZENGARDEN_PHONOGRAPH);
      aPhonographReanim->mAnimRate = 20.0f;
      aPhonographReanim->mLoopType = ReanimLoopType::REANIM_LOOP;
      aZenTool->mGridItemReanimID = mApp->ReanimationGetID(aPhonographReanim);
      aZenTool->mGridItemState = GridItemState::GRIDITEM_STATE_ZEN_TOOL_PHONOGRAPH;
      mApp->PlayFoley(FoleyType::FOLEY_PHONOGRAPH);
    }
  }

  mBoard->mTools.ClearCursor();
}

void ZenGarden::FeedChocolateToPlant(Plant *thePlant) const {
  PottedPlant *aPottedPlant = PottedPlantFromIndex(thePlant->mPottedPlantIndex);
  if (aPottedPlant == nullptr) {
    return;
  }

  aPottedPlant->mLastChocolateTime = std::time(nullptr);
  thePlant->mLaunchCounter = 60;
  mApp->AddTodParticle(thePlant->mX + 40.0f, thePlant->mY + 40.0f, thePlant->mRenderOrder + 1,
                       ParticleEffect::PARTICLE_PRESENT_PICKUP);
}

void ZenGarden::DoFeedingTool(int x, int y, GridItemState theToolType) const {
  if (theToolType == GridItemState::GRIDITEM_STATE_ZEN_TOOL_GOLD_WATERING_CAN) {
    for (Plant *aPlant : mBoard->Plants()) {
      if (mBoard->mTools.IsPlantInGoldWateringCanRange(x, y, aPlant)) {
        PottedPlant *aPottedPlant = PottedPlantFromIndex(aPlant->mPottedPlantIndex);
        if (aPottedPlant && GetPlantsNeed(aPottedPlant) == PottedPlantNeed::PLANTNEED_WATER) {
          PlantWatered(aPlant);
        }
      }
    }
    return;
  }

  int const aGridX = PixelToGridX(x, y);
  int const aGridY = PixelToGridY(x, y);
  Plant *aPlant = mBoard->mGrid.GetTopPlantAt(aGridX, aGridY, PlantPriority::TOPPLANT_ZEN_TOOL_ORDER);
  PottedPlant *aPottedPlant = aPlant ? PottedPlantFromIndex(aPlant->mPottedPlantIndex) : nullptr;
  if (aPottedPlant) {
    PottedPlantNeed const aNeed = GetPlantsNeed(aPottedPlant);
    if (aNeed == PottedPlantNeed::PLANTNEED_WATER &&
        theToolType == GridItemState::GRIDITEM_STATE_ZEN_TOOL_WATERING_CAN) {
      PlantWatered(aPlant);
    } else if (aNeed == PottedPlantNeed::PLANTNEED_FERTILIZER &&
               theToolType == GridItemState::GRIDITEM_STATE_ZEN_TOOL_FERTILIZER) {
      PlantFertilized(aPlant);
    } else if ((aNeed == PottedPlantNeed::PLANTNEED_BUGSPRAY && theToolType == GridItemState::GRIDITEM_STATE_ZEN_TOOL_BUG_SPRAY) ||
               (aNeed == PottedPlantNeed::PLANTNEED_PHONOGRAPH && theToolType == GridItemState::GRIDITEM_STATE_ZEN_TOOL_PHONOGRAPH)) {
      PlantFulfillNeed(aPlant);
    }

    if (mBoard->mTutorial.mTutorialState == TutorialState::TUTORIAL_ZEN_GARDEN_FERTILIZE_PLANTS &&
        theToolType == GridItemState::GRIDITEM_STATE_ZEN_TOOL_FERTILIZER) {
      if (AllPlantsHaveBeenFertilized()) {
        mApp->mBoard->mTutorial.mTutorialState = TutorialState::TUTORIAL_ZEN_GARDEN_COMPLETED;
        mApp->mBoard->mTutorial.DisplayAdvice("[ADVICE_ZEN_GARDEN_CONTINUE_ADVENTURE]",
                                              MessageStyle::MESSAGE_STYLE_HINT_TALL_FAST, AdviceType::ADVICE_NONE);
        mBoard->mMenuButton->mDisabled = false;
        mBoard->mMenuButton->mBtnNoDraw = false;
      } else if (mApp->mPlayerInfo->mPurchases[static_cast<int>(StoreItem::STORE_ITEM_FERTILIZER)] == PURCHASE_COUNT_OFFSET) {
        mApp->mPlayerInfo->mPurchases[static_cast<int>(StoreItem::STORE_ITEM_FERTILIZER)] = PURCHASE_COUNT_OFFSET + 5;
        mApp->mBoard->mTutorial.DisplayAdvice("[ADVICE_ZEN_GARDEN_NEED_MORE_FERTILIZER]",
                                              MessageStyle::MESSAGE_STYLE_HINT_TALL_FAST, AdviceType::ADVICE_NONE);
      }
    }
  }
}

void ZenGarden::MouseDownWithTool(int x, int y, CursorType theCursorType) const {
  if (theCursorType == CursorType::CURSOR_TYPE_WHEELBARROW && GetPottedPlantInWheelbarrow()) {
    MouseDownWithFullWheelBarrow(x, y);
    mBoard->mTools.ClearCursor();
    return;
  }

  if (theCursorType == CursorType::CURSOR_TYPE_WATERING_CAN || theCursorType == CursorType::CURSOR_TYPE_FERTILIZER ||
      theCursorType == CursorType::CURSOR_TYPE_BUG_SPRAY || theCursorType == CursorType::CURSOR_TYPE_PHONOGRAPH ||
      theCursorType == CursorType::CURSOR_TYPE_CHOCOLATE) {
    MouseDownWithFeedingTool(x, y, theCursorType);
    return;
  }

  Plant *aPlant = mBoard->mHitTest.ToolHitTest(x, y);
  if (aPlant == nullptr || aPlant->mPottedPlantIndex == -1) {
    mApp->PlayFoley(FoleyType::FOLEY_DROP);
    mBoard->mTools.ClearCursor();
    return;
  }

  if (theCursorType == CursorType::CURSOR_TYPE_MONEY_SIGN) {
    MouseDownWithMoneySign(aPlant);
  } else if (theCursorType == CursorType::CURSOR_TYPE_WHEELBARROW) {
    MouseDownWithEmptyWheelBarrow(aPlant);
    mBoard->mTools.ClearCursor();
  } else if (theCursorType == CursorType::CURSOR_TYPE_GLOVE) {
    mBoard->mTools.mCursorObject->mType = aPlant->GetType();
    mBoard->mTools.mCursorObject->mImitaterType = aPlant->mImitaterType;
    mBoard->mTools.mCursorObject->mCursorType = CursorType::CURSOR_TYPE_PLANT_FROM_GLOVE;
    mBoard->mTools.mCursorObject->mGlovePlantID = mBoard->mPlants.GetId(aPlant);
    mApp->PlaySample(SOUND_TAP);
  }
}

void ZenGarden::MovePlant(Plant *thePlant, int theGridX, int theGridY) const {
  if (mApp->mGameMode != GameMode::GAMEMODE_CHALLENGE_ZEN_GARDEN || thePlant == nullptr) {
    return;
  }

  PottedPlant *aPottedPlant = PottedPlantFromIndex(thePlant->mPottedPlantIndex);
  if (aPottedPlant == nullptr) {
    return;
  }

  int const aPosX = mBoard->mGrid.GridToPixelX(theGridX, theGridY);
  int const aPosY = mBoard->mGrid.GridToPixelY(theGridX, theGridY);
  TOD_ASSERT(mBoard->mGrid.GetTopPlantAt(theGridX, theGridY, PlantPriority::TOPPLANT_ANY) == nullptr);

  thePlant->SetSleeping(false);
  Plant *aTopPlantAtGrid =
      mBoard->mGrid.GetTopPlantAt(thePlant->mPlantCol, thePlant->mRow, PlantPriority::TOPPLANT_ONLY_UNDER_PLANT);
  if (aTopPlantAtGrid) {
    aTopPlantAtGrid->mX = aPosX;
    aTopPlantAtGrid->mY = aPosY;
    aTopPlantAtGrid->mPlantCol = theGridX;
    aTopPlantAtGrid->mRow = theGridY;
    aTopPlantAtGrid->mRenderOrder = Board::MakeRenderOrder(RenderLayer::RENDER_LAYER_PLANT, 0, aPosY);
  }
  float const aDeltaX = aPosX - thePlant->mX;
  float const aDeltaY = aPosY - thePlant->mY;
  thePlant->mX = aPosX;
  thePlant->mY = aPosY;
  thePlant->mPlantCol = theGridX;
  thePlant->mRow = theGridY;
  thePlant->mRenderOrder = Board::MakeRenderOrder(RenderLayer::RENDER_LAYER_PLANT, 0, aPosY + 1);
  mBoard->mGrid.InvalidatePlantGrid();

  TodParticleSystem *aParticle = mApp->ParticleTryToGet(thePlant->mParticleID);
  if (aParticle && !aParticle->mEmitterList.empty()) {
    TodParticleEmitter const *aEmitter =
        aParticle->mParticleHolder->mEmitters.DataArrayGet(static_cast<ParticleEmitterID>(static_cast<unsigned int>(aParticle->mEmitterList.front())));
    aParticle->SystemMove(aEmitter->mSystemCenter.x + aDeltaX, aEmitter->mSystemCenter.y + aDeltaY);
  }

  aPottedPlant->mX = theGridX;
  aPottedPlant->mY = theGridY;
  if (thePlant->mState == PlantState::STATE_ZEN_GARDEN_HAPPY) {
    RemoveHappyEffect(thePlant);
    AddHappyEffect(thePlant);
  }

  if (aTopPlantAtGrid) {
    mBoard->DoPlantingEffects(theGridX, theGridY, aTopPlantAtGrid);
  } else {
    mBoard->DoPlantingEffects(theGridX, theGridY, thePlant);
  }
}

float ZenGarden::PlantPottedDrawHeightOffset(SeedType theSeedType, float theScale) {
  float aScaleOffsetFix = 0.0f;
  float aHeightOffset = 0.0f;
  if (theSeedType == SeedType::Of<Plants::GraveBuster>()) {
    aHeightOffset += 50.0f;
    aScaleOffsetFix += 15.0f;
  } else if (theSeedType == SeedType::Of<Plants::PuffShroom>() || theSeedType == SeedType::Of<Plants::Starfruit>()) {
    aHeightOffset += 10.0f;
    aScaleOffsetFix += 24.0f;
  } else if (theSeedType == SeedType::Of<Plants::SunShroom>()) {
    aHeightOffset += 10.0f;
    aScaleOffsetFix += 17.0f;
  } else if (theSeedType == SeedType::Of<Plants::ScaredyShroom>()) {
    aHeightOffset += 5.0f;
    aScaleOffsetFix += 5.0f;
  } else if (theSeedType == SeedType::Of<Plants::TangleKelp>()) {
    aHeightOffset -= 18.0f;
    aScaleOffsetFix += 20.0f;
  } else if (theSeedType == SeedType::Of<Plants::SeaShroom>()) {
    aHeightOffset -= 20.0f;
    aScaleOffsetFix += 15.0f;
  } else if (theSeedType == SeedType::Of<Plants::LilyPad>()) {
    aHeightOffset -= 10.0f;
    aScaleOffsetFix += 30.0f;
  } else if (theSeedType == SeedType::Of<Plants::HypnoShroom>() || theSeedType == SeedType::Of<Plants::Marigold>() ||
             theSeedType == SeedType::Of<Plants::Peashooter>() || theSeedType == SeedType::Of<Plants::Repeater>() ||
             theSeedType == SeedType::Of<Plants::LeftPeater>() || theSeedType == SeedType::Of<Plants::SnowPea>() ||
             theSeedType == SeedType::Of<Plants::Threepeater>() || theSeedType == SeedType::Of<Plants::Sunflower>() ||
             theSeedType == SeedType::Of<Plants::Blover>()) {
    aScaleOffsetFix += 10.0f;
  } else if (theSeedType == SeedType::Of<Plants::CabbagePult>() || theSeedType == SeedType::Of<Plants::MelonPult>()) {
    aScaleOffsetFix += 10.0f;
    aHeightOffset += 3.0f;
  } else if (theSeedType == SeedType::Of<Plants::PotatoMine>()) {
    aScaleOffsetFix += 5.0f;
  } else if (theSeedType == SeedType::Of<Plants::Torchwood>()) {
    aScaleOffsetFix += 3.0f;
  } else if (theSeedType == SeedType::Of<Plants::Spikeweed>()) {
    aScaleOffsetFix += 10.0f;
    aHeightOffset -= 13.0f;
  } else if (theSeedType == SeedType::Of<Plants::Pumpkin>()) {
    aScaleOffsetFix += 20.0f;
  } else if (theSeedType == SeedType::Of<Plants::Plantern>()) {
    aScaleOffsetFix -= 1.0f;
  }

  return aHeightOffset + (aScaleOffsetFix * theScale - aScaleOffsetFix);
}

float ZenGarden::ZenPlantOffsetX(PottedPlant *thePottedPlant) {
  int aOffsetX = 0;
  if (thePottedPlant->mFacing == PottedPlant::FacingDirection::FACING_LEFT &&
      thePottedPlant->mSeedType == SeedType::Of<Plants::PotatoMine>()) {
    aOffsetX -= 6;
  }
  return aOffsetX;
}

bool ZenGarden::HasPurchasedStinky() const {
  return mApp->mPlayerInfo->mLastStinkyWakeTime != 0;
}

void ZenGarden::AddStinky() const {
  if (!HasPurchasedStinky() || mGardenType != GardenType::GARDEN_MAIN) {
    return;
  }

  if (!mApp->mPlayerInfo->mHasSeenStinky) {
    mApp->mPlayerInfo->mHasSeenStinky = true;
    mApp->mPlayerInfo->mLastStinkyWakeTime = time(nullptr);
  }

  GridItem *aStinky = mBoard->mGridItems.DataArrayAlloc();
  if (aStinky == nullptr) {
    return;
  }

  aStinky->mGridItemType = GridItemType::GRIDITEM_STINKY;
  aStinky->mPosX = mApp->mPlayerInfo->mStinkyPosX;
  aStinky->mPosY = mApp->mPlayerInfo->mStinkyPosY;
  aStinky->mGoalX = aStinky->mPosX;
  aStinky->mGoalY = aStinky->mPosY;
  Reanimation *aReanimStinky =
      mApp->AddReanimation(aStinky->mPosX, aStinky->mPosY, 0, ReanimationType::REANIM_STINKY);
  aReanimStinky->OverrideScale(0.8f, 0.8f);
  aStinky->mGridItemReanimID = mApp->ReanimationGetID(aReanimStinky);

  if (mApp->mPlayerInfo->mStinkyPosX == 0) {
    StinkyPickGoal(aStinky);
    aStinky->mPosX = aStinky->mGoalX;
    aStinky->mPosY = aStinky->mGoalY;
  }

  if (ShouldStinkyBeAwake()) {
    aReanimStinky->PlayReanim("anim_crawl", ReanimLoopType::REANIM_LOOP, 0, 6.0f);
    aStinky->mGridItemState = GridItemState::GRIDITEM_STINKY_WALKING_LEFT;
  } else {
    aStinky->mPosY = STINKY_SLEEP_POS_Y;
    StinkyFinishFallingAsleep(aStinky, 0);
  }

  aStinky->mRenderOrder = Board::MakeRenderOrder(RenderLayer::RENDER_LAYER_PLANT, 0, static_cast<int>(aStinky->mPosY - 30.0f));
  aReanimStinky->SetPosition(aStinky->mPosX, aStinky->mPosY);
}

void ZenGarden::StinkyPickGoal(GridItem *theStinky) const {
  float const aCurDistToGoal = Distance2D(theStinky->mGoalX, theStinky->mGoalY, theStinky->mPosX, theStinky->mPosY);

  Coin const *aBestCoin = nullptr;
  float aCurWeight = 0.0f;
  {
    for (Coin const *aCoin : mBoard->Coins()) {
      if (!aCoin->mIsBeingCollected && aCoin->mPosY == aCoin->mGroundY) {
        float aWeight = Distance2D(aCoin->mPosX, aCoin->mPosY + 30.0f, theStinky->mPosX, theStinky->mPosY);
        if (aCoin->Is<Coins::Gold>()) {
          aWeight -= 40.0f;
        } else if (aCoin->Is<Coins::Diamond>()) {
          aWeight -= 80.0f;
        }

        float const aDistFromLastGoal =
            Distance2D(aCoin->mPosX, aCoin->mPosY + 30.0f, theStinky->mGoalX, theStinky->mGoalY);
        if (aDistFromLastGoal < 5.0f) {
          aWeight -= 20.0f;
          aWeight += TodAnimateCurve(3000, 6000, aCoin->mDisappearCounter, 0, -40, TodCurves::CURVE_LINEAR);
        }

        if (aBestCoin == nullptr || aWeight < aCurWeight) {
          aBestCoin = aCoin;
          aCurWeight = aWeight;
        }
      }
    }
  }

  if (aBestCoin) {
    theStinky->mGoalX = aBestCoin->mPosX;
    theStinky->mGoalY = aBestCoin->mPosY + 30.0f;
  } else {
    if (aCurDistToGoal > 10.0f) {
      return;
    }

    std::array<TodWeightedGridArray, MAX_GRID_SIZE_X * MAX_GRID_SIZE_Y> aPicks{};
    int aPickCount = 0;

    int aCount = 0;
    SpecialGridPlacement const *aSpecialGrids = GetSpecialGridPlacements(aCount);
    TOD_ASSERT(aCount <= MAX_GRID_SIZE_X * MAX_GRID_SIZE_Y);

    const int aLimit = std::min(aCount, MAX_GRID_SIZE_X * MAX_GRID_SIZE_Y);
    for (int i = 0; i < aLimit && aSpecialGrids != nullptr; i++) {
      SpecialGridPlacement const &aGrid = aSpecialGrids[i];
      Plant const *aPlant = mBoard->mGrid.GetTopPlantAt(aGrid.mGridX, aGrid.mGridY, PlantPriority::TOPPLANT_ANY);
      aPicks[aPickCount].mX = aGrid.mPixelX + 15;
      aPicks[aPickCount].mY = aGrid.mPixelY + 80;

      if (aPlant) {
        aPicks[aPickCount].mWeight = static_cast<int>(2000 - abs(aPicks[aPickCount].mY - theStinky->mPosY));
      } else {
        aPicks[aPickCount].mWeight = 1;
      }

      aPickCount++;
    }

    TodWeightedGridArray const *aTarget = TodPickFromWeightedGridArray(std::span(aPicks).first(aPickCount));
    if (aTarget == nullptr) {
      return;
    }

    theStinky->mGoalX = aTarget->mX;
    theStinky->mGoalY = aTarget->mY;
  }

  theStinky->mGridItemCounter = 100;
  if (theStinky->mGoalX < theStinky->mPosX &&
      theStinky->mGridItemState == GridItemState::GRIDITEM_STINKY_WALKING_RIGHT) {
    Reanimation *aStinyReanim = mApp->ReanimationGet(theStinky->mGridItemReanimID);
    theStinky->mGridItemState = GridItemState::GRIDITEM_STINKY_TURNING_LEFT;
    aStinyReanim->PlayReanim("turn", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 10, 6.0f);
    theStinky->mMotionTrailCount = 0;
  } else if (theStinky->mGoalX > theStinky->mPosX &&
             theStinky->mGridItemState == GridItemState::GRIDITEM_STINKY_WALKING_LEFT) {
    Reanimation *aStinyReanim = mApp->ReanimationGet(theStinky->mGridItemReanimID);
    theStinky->mGridItemState = GridItemState::GRIDITEM_STINKY_TURNING_RIGHT;
    aStinyReanim->PlayReanim("turn", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 10, 6.0f);
    theStinky->mMotionTrailCount = 0;
  }
}

void ZenGarden::StinkyWakeUp(GridItem *theStinky) const {
  Reanimation *aStinkyReanim = mApp->ReanimationGet(theStinky->mGridItemReanimID);
  aStinkyReanim->PlayReanim("anim_out", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 20, 6.0f);
  theStinky->mGridItemState = GridItemState::GRIDITEM_STINKY_WAKING_UP;

  ReanimatorTrackInstance const *aShellTrack = aStinkyReanim->GetTrackInstanceByName("shell");
  Reanimation *aSleepingReanim = aShellTrack ? FindReanimAttachment(aShellTrack->mAttachmentID) : nullptr;
  if (aSleepingReanim) {
    aSleepingReanim->ReanimationDie();
  }

  mApp->mPlayerInfo->mHasWokenStinky = true;
}

void ZenGarden::StinkyStartFallingAsleep(GridItem *theStinky) const {
  Reanimation *aStinkyReanim = mApp->ReanimationGet(theStinky->mGridItemReanimID);
  aStinkyReanim->PlayReanim("anim_in", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 20, 6.0f);
  theStinky->mGridItemState = GridItemState::GRIDITEM_STINKY_FALLING_ASLEEP;
}

void ZenGarden::StinkyFinishFallingAsleep(GridItem *theStinky, int theBlendTime) const {
  Reanimation *aStinkyReanim = mApp->ReanimationGet(theStinky->mGridItemReanimID);
  aStinkyReanim->PlayReanim("anim_out", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, theBlendTime, 0.0f);
  aStinkyReanim->mAnimRate = 0.0f;

  Reanimation *aSleepingReanim = mApp->AddReanimation(0.0f, 0.0f, 0, ReanimationType::REANIM_SLEEPING);
  aSleepingReanim->mAnimRate = 3.0f;
  aSleepingReanim->mLoopType = ReanimLoopType::REANIM_LOOP;
  ReanimatorTrackInstance *aShellTrack = aStinkyReanim->GetTrackInstanceByName("shell");
  if (aShellTrack) {
    AttachReanim(aShellTrack->mAttachmentID, aSleepingReanim, 34.0f, 39.0f);
  }

  theStinky->mGridItemState = GridItemState::GRIDITEM_STINKY_SLEEPING;
  if (!mApp->mPlayerInfo->mHasWokenStinky) {
    mApp->mBoard->mTutorial.DisplayAdvice("[ADVICE_STINKY_SLEEPING]", MessageStyle::MESSAGE_STYLE_HINT_LONG,
                                          AdviceType::ADVICE_STINKY_SLEEPING);
  }
}

void ZenGarden::UpdateStinkyMotionTrail(GridItem *theStinky, bool theStinkyHighOnChocolate) const {
  Reanimation const *aStinkyReanim = mApp->ReanimationGet(theStinky->mGridItemReanimID);
  if (!theStinkyHighOnChocolate) {
    theStinky->mMotionTrailCount = 0;
    return;
  }
  if (theStinky->mGridItemState != GridItemState::GRIDITEM_STINKY_WALKING_RIGHT &&
      theStinky->mGridItemState != GridItemState::GRIDITEM_STINKY_WALKING_LEFT) {
    theStinky->mMotionTrailCount = 0;
    return;
  }

  theStinky->mMotionTrailCount = ClampInt(theStinky->mMotionTrailCount, 0, NUM_MOTION_TRAIL_FRAMES - 1);
  if (theStinky->mMotionTrailCount > 0) {
    auto *aFrames = theStinky->mMotionTrailFrames.begin();
    std::shift_right(aFrames, aFrames + theStinky->mMotionTrailCount + 1, 1);
  }

  theStinky->mMotionTrailFrames[0].mPosX = theStinky->mPosX;
  theStinky->mMotionTrailFrames[0].mPosY = theStinky->mPosY;
  theStinky->mMotionTrailFrames[0].mAnimTime = aStinkyReanim->mAnimTime;
  theStinky->mMotionTrailCount++;
}

void ZenGarden::StinkyAnimRateUpdate(GridItem *theStinky) const {
  Reanimation *aStinkyReanim = mApp->ReanimationGet(theStinky->mGridItemReanimID);
  if (IsStinkyHighOnChocolate()) {
    if (theStinky->mGridItemState == GridItemState::GRIDITEM_STINKY_WALKING_LEFT ||
        theStinky->mGridItemState == GridItemState::GRIDITEM_STINKY_WALKING_RIGHT ||
        theStinky->mGridItemState == GridItemState::GRIDITEM_STINKY_TURNING_RIGHT ||
        theStinky->mGridItemState == GridItemState::GRIDITEM_STINKY_TURNING_LEFT) {
      aStinkyReanim->mAnimRate = 12.0f;
    }
  } else {
    if (theStinky->mGridItemState == GridItemState::GRIDITEM_STINKY_WALKING_LEFT ||
        theStinky->mGridItemState == GridItemState::GRIDITEM_STINKY_WALKING_RIGHT ||
        theStinky->mGridItemState == GridItemState::GRIDITEM_STINKY_TURNING_RIGHT ||
        theStinky->mGridItemState == GridItemState::GRIDITEM_STINKY_TURNING_LEFT) {
      aStinkyReanim->mAnimRate = 6.0f;
    }
  }
}

void ZenGarden::ResetStinkyTimers() const {
  mApp->mPlayerInfo->mLastStinkyWakeTime = 2;
  mApp->mPlayerInfo->mLastStinkyChocolateTime = 0;
}

namespace {
bool IsStinkyWalking(const GridItem &theStinky) {
  return theStinky.mGridItemState == GridItemState::GRIDITEM_STINKY_WALKING_LEFT ||
         theStinky.mGridItemState == GridItemState::GRIDITEM_STINKY_WALKING_RIGHT;
}
} // namespace

void ZenGarden::StinkyUpdate(GridItem *theStinky) const {
  Reanimation *aStinkyReanim = mApp->ReanimationGet(theStinky->mGridItemReanimID);

  time_t const aNow = time(nullptr);
  if (mApp->mPlayerInfo->mLastStinkyChocolateTime > aNow ||
      mApp->mPlayerInfo->mLastStinkyWakeTime > aNow) {
    ResetStinkyTimers();
  }

  bool const aStinkyHighOnChocolate = IsStinkyHighOnChocolate();
  UpdateStinkyMotionTrail(theStinky, aStinkyHighOnChocolate);

  if (theStinky->mGridItemState == GridItemState::GRIDITEM_STINKY_FALLING_ASLEEP) {
    if (aStinkyReanim->mLoopCount > 0) {
      StinkyFinishFallingAsleep(theStinky, 20);
    }
    return;
  }

  if (theStinky->mGridItemState == GridItemState::GRIDITEM_STINKY_SLEEPING) {
    StinkyUpdateSleeping(theStinky, aStinkyReanim);
    return;
  }

  if (theStinky->mGridItemState == GridItemState::GRIDITEM_STINKY_WAKING_UP) {
    if (aStinkyReanim->mLoopCount > 0) {
      theStinky->mGridItemState = GridItemState::GRIDITEM_STINKY_WALKING_LEFT;
      aStinkyReanim->PlayReanim("anim_crawl", ReanimLoopType::REANIM_LOOP, 10, 6.0f);
      StinkyPickGoal(theStinky);
    }
    return;
  }

  if (!ShouldStinkyBeAwake() && StinkyGoToSleep(theStinky, aStinkyReanim)) {
    return;
  }

  if (theStinky->mGridItemCounter > 0) {
    theStinky->mGridItemCounter--;
  }

  StinkyCollectCoins(theStinky);
  if (IsStinkyWalking(*theStinky)) {
    StinkyUpdateWalkAnim(aStinkyReanim);
  }
  StinkyMove(theStinky, aStinkyReanim, aStinkyHighOnChocolate);
  StinkyFinishTurning(theStinky, aStinkyReanim);

  StinkyAnimRateUpdate(theStinky);
  if (theStinky->mGridItemState == GridItemState::GRIDITEM_STINKY_WALKING_RIGHT ||
      theStinky->mGridItemState == GridItemState::GRIDITEM_STINKY_TURNING_LEFT) {
    aStinkyReanim->OverrideScale(-0.8f, 0.8f);
    aStinkyReanim->SetPosition(theStinky->mPosX + 69.0f, theStinky->mPosY);
  } else {
    aStinkyReanim->OverrideScale(0.8f, 0.8f);
    aStinkyReanim->SetPosition(theStinky->mPosX, theStinky->mPosY);
  }

  theStinky->mRenderOrder = Board::MakeRenderOrder(RenderLayer::RENDER_LAYER_PLANT, 0, static_cast<int>(theStinky->mPosY - 30.0f));
}

void ZenGarden::StinkyUpdateSleeping(GridItem *theStinky, Reanimation *theStinkyReanim) const {
  ReanimatorTrackInstance const *aShellTrack = theStinkyReanim->GetTrackInstanceByName("shell");
  Reanimation *aSleepingReanim = aShellTrack ? FindReanimAttachment(aShellTrack->mAttachmentID) : nullptr;
  TOD_ASSERT(aSleepingReanim);

  if (aSleepingReanim) {
    if (mBoard->mTools.mCursorObject->mCursorType == CursorType::CURSOR_TYPE_CHOCOLATE) {
      aSleepingReanim->AssignRenderGroupToPrefix("z", RENDER_GROUP_HIDDEN);
    } else {
      aSleepingReanim->AssignRenderGroupToPrefix("z", RENDER_GROUP_NORMAL);
    }
  }

  if (ShouldStinkyBeAwake()) {
    StinkyWakeUp(theStinky);
  }
}

// @return True if Stinky is where it sleeps and starts to fall asleep or turns around for it
bool ZenGarden::StinkyGoToSleep(GridItem *theStinky, Reanimation *theStinkyReanim) const {
  if (theStinky->mPosY < STINKY_SLEEP_POS_Y) {
    if (theStinky->mGoalY != STINKY_SLEEP_POS_Y) {
      theStinky->mGoalY = STINKY_SLEEP_POS_Y + 10.0f;
    }
    return false;
  }

  if (theStinky->mGridItemState == GridItemState::GRIDITEM_STINKY_WALKING_LEFT) {
    StinkyStartFallingAsleep(theStinky);
    return true;
  }

  if (theStinky->mGridItemState == GridItemState::GRIDITEM_STINKY_WALKING_RIGHT) {
    theStinky->mGridItemState = GridItemState::GRIDITEM_STINKY_TURNING_LEFT;
    theStinkyReanim->PlayReanim("turn", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 10, 6.0f);
    theStinky->mMotionTrailCount = 0;
    theStinky->mGoalX = theStinky->mPosX;
    theStinky->mGoalY = theStinky->mPosY;
    return true;
  }

  return false;
}

void ZenGarden::StinkyCollectCoins(GridItem *theStinky) const {
  for (Coin *aCoin : mBoard->Coins()) {
    if (!aCoin->mIsBeingCollected &&
        Distance2D(aCoin->mPosX, aCoin->mPosY + 30.0f, theStinky->mPosX, theStinky->mPosY) < 20.0f) {
      aCoin->PlayCollectSound();
      aCoin->Collect();
    }
  }
}

// Stops for the chocolate in the player's hand.
void ZenGarden::StinkyUpdateWalkAnim(Reanimation *theStinkyReanim) const {
  bool const aIsWaiting = mBoard->mTools.mCursorObject->mCursorType == CursorType::CURSOR_TYPE_CHOCOLATE && !IsStinkyHighOnChocolate();
  const char *anAnim = aIsWaiting ? "anim_idle" : "anim_crawl";
  if (!theStinkyReanim->IsAnimPlaying(anAnim)) {
    theStinkyReanim->PlayReanim(anAnim, ReanimLoopType::REANIM_LOOP, 10, 6.0f);
  }
}

// Crawls toward the goal and picks a new one on arrival.
void ZenGarden::StinkyMove(GridItem *theStinky, Reanimation *theStinkyReanim, bool theStinkyHighOnChocolate) const {
  float const aDeltaX = theStinky->mPosX - theStinky->mGoalX;
  float const aDeltaY = theStinky->mPosY - theStinky->mGoalY;
  float aSpeedY = 0.5f;
  float aSpeedX = theStinkyReanim->GetTrackVelocity("_ground") * 15.0f;
  if (theStinkyHighOnChocolate) {
    aSpeedY = 1.0f;
    aSpeedX = std::max(aSpeedX, 0.5f);
  } else if (mBoard->mTools.mCursorObject->mCursorType == CursorType::CURSOR_TYPE_CHOCOLATE) {
    aSpeedY = 0.0f;
    aSpeedX = 0.0f;
  }
  aSpeedY *= TodAnimateCurveFloatTime(20.0f, 5.0f, std::fabs(aDeltaY), 1.0f, 0.2f, TodCurves::CURVE_LINEAR);
  if (!IsStinkyWalking(*theStinky)) {
    return;
  }

  if (theStinky->mGridItemState == GridItemState::GRIDITEM_STINKY_WALKING_LEFT) {
    theStinky->mPosX -= aSpeedX;
    theStinky->mPosX = std::max(theStinky->mPosX, theStinky->mGoalX);
  } else {
    theStinky->mPosX += aSpeedX;
    theStinky->mPosX = std::min(theStinky->mPosX, theStinky->mGoalX);
  }

  if (std::fabs(aDeltaY) < aSpeedY) {
    theStinky->mPosY = theStinky->mGoalY;
  } else if (aDeltaY > 0.0f) {
    theStinky->mPosY -= aSpeedY;
  } else {
    theStinky->mPosY += aSpeedY;
  }

  bool const aHasArrived = std::fabs(aDeltaX) < 5.0f && std::fabs(aDeltaY) < 5.0f;
  if (aHasArrived || theStinky->mGridItemCounter == 0) {
    StinkyPickGoal(theStinky);
  }
}

void ZenGarden::StinkyFinishTurning(GridItem *theStinky, Reanimation *theStinkyReanim) {
  if (theStinky->mGridItemState != GridItemState::GRIDITEM_STINKY_TURNING_LEFT &&
      theStinky->mGridItemState != GridItemState::GRIDITEM_STINKY_TURNING_RIGHT) {
    return;
  }

  if (theStinkyReanim->mLoopCount > 0) {
    theStinky->mGridItemState = theStinky->mGridItemState == GridItemState::GRIDITEM_STINKY_TURNING_LEFT
                                    ? GridItemState::GRIDITEM_STINKY_WALKING_LEFT
                                    : GridItemState::GRIDITEM_STINKY_WALKING_RIGHT;
    theStinkyReanim->PlayReanim("anim_crawl", ReanimLoopType::REANIM_LOOP, 10, 6.0f);
  }
}

void ZenGarden::ZenToolUpdate(GridItem *theZenTool) const {
  Reanimation const *aToolReanim = mApp->ReanimationTryToGet(theZenTool->mGridItemReanimID);
  if (aToolReanim == nullptr) {
    return;
  }

  int aPlayTime = 1;
  if (theZenTool->mGridItemState == GridItemState::GRIDITEM_STATE_ZEN_TOOL_PHONOGRAPH) {
    aPlayTime = 2;
  }
  if (aToolReanim->mLoopCount >= aPlayTime) {
    DoFeedingTool(static_cast<int>(theZenTool->mPosX), static_cast<int>(theZenTool->mPosY), theZenTool->mGridItemState);
    theZenTool->GridItemDie();
  }
}

void ZenGarden::ZenGardenUpdate() const {
  if (mApp->GetDialog(static_cast<int>(Dialogs::DIALOG_STORE))) {
    return;
  }

  mApp->UpdateCrazyDave();
  if (mBoard->mTools.mCursorObject->mCursorType != CursorType::CURSOR_TYPE_NORMAL) {
    mBoard->mChallenge->mChallengeState = ChallengeState::STATECHALLENGE_NORMAL;
    mBoard->mChallenge->mChallengeStateCounter = 3000;
  } else if (mApp->mBoard->mTutorial.mTutorialState == TutorialState::TUTORIAL_OFF) {
    if (mBoard->mChallenge->mChallengeStateCounter > 0) {
      mBoard->mChallenge->mChallengeStateCounter--;
    }
    if (mBoard->mChallenge->mChallengeState == ChallengeState::STATECHALLENGE_NORMAL &&
        mBoard->mChallenge->mChallengeStateCounter == 0) {
      mBoard->mChallenge->mChallengeState = ChallengeState::STATECHALLENGE_ZEN_FADING;
      mBoard->mChallenge->mChallengeStateCounter = 50;
    }
  }

  UpdatePlantNeeds();
  {
    for (Plant *aPlant : mBoard->Plants()) {
      if (aPlant->mPottedPlantIndex != -1) {
        PottedPlantUpdate(aPlant);
      }
    }
  }
  {
    for (GridItem *aGridItem : mBoard->GridItems()) {
      if (aGridItem->mGridItemType == GridItemType::GRIDITEM_ZEN_TOOL) {
        ZenToolUpdate(aGridItem);
      } else if (aGridItem->mGridItemType == GridItemType::GRIDITEM_STINKY) {
        StinkyUpdate(aGridItem);
      }
    }
  }

  if (mBoard->mTutorial.mTutorialState == TutorialState::TUTORIAL_ZEN_GARDEN_KEEP_WATERING &&
      CountPlantsNeedingFertilizer() > 0) {
    mBoard->mTutorial.DisplayAdvice("[ADVICE_ZEN_GARDEN_VISIT_STORE]", MessageStyle::MESSAGE_STYLE_HINT_TALL_LONG,
                                    AdviceType::ADVICE_NONE);
    mBoard->mTutorial.mTutorialState = TutorialState::TUTORIAL_ZEN_GARDEN_VISIT_STORE;
    mBoard->mStoreButton->mDisabled = false;
    mBoard->mStoreButton->mBtnNoDraw = false;
  }
}

GridItem *ZenGarden::GetStinky() const {
  for (GridItem *aGridItem : mBoard->GridItems()) {
    if (aGridItem->mGridItemType == GridItemType::GRIDITEM_STINKY) {
      return aGridItem;
    }
  }
  return nullptr;
}

void ZenGarden::GotoNextGarden() {
  LeaveGarden();
  mBoard->mTutorial.ClearAdvice(AdviceType::ADVICE_NONE);
  mBoard->mPlants.Clear();
  mBoard->mGrid.InvalidatePlantGrid();
  mBoard->mCoins.Clear();
  mApp->mEffectSystem->EffectSystemFreeAll();

  bool aGoToTree = false;
  if (mGardenType == GardenType::GARDEN_MAIN) {
    if (mApp->mPlayerInfo->mPurchases[static_cast<int>(StoreItem::STORE_ITEM_MUSHROOM_GARDEN)] != 0) {
      mGardenType = GardenType::GARDEN_MUSHROOM;
      mBoard->mScenery.mBackground = BackgroundType::BACKGROUND_MUSHROOM_GARDEN;
    } else if (mApp->mPlayerInfo->mPurchases[static_cast<int>(StoreItem::STORE_ITEM_AQUARIUM_GARDEN)] != 0) {
      mGardenType = GardenType::GARDEN_AQUARIUM;
      mBoard->mScenery.mBackground = BackgroundType::BACKGROUND_ZOMBIQUARIUM;
    } else if (mApp->mPlayerInfo->mPurchases[static_cast<int>(StoreItem::STORE_ITEM_TREE_OF_WISDOM)] != 0) {
      aGoToTree = true;
    }
  } else if (mGardenType == GardenType::GARDEN_MUSHROOM) {
    if (mApp->mPlayerInfo->mPurchases[static_cast<int>(StoreItem::STORE_ITEM_AQUARIUM_GARDEN)] != 0) {
      mGardenType = GardenType::GARDEN_AQUARIUM;
      mBoard->mScenery.mBackground = BackgroundType::BACKGROUND_ZOMBIQUARIUM;
    } else if (mApp->mPlayerInfo->mPurchases[static_cast<int>(StoreItem::STORE_ITEM_TREE_OF_WISDOM)] != 0) {
      aGoToTree = true;
    } else {
      mGardenType = GardenType::GARDEN_MAIN;
      mBoard->mScenery.mBackground = BackgroundType::BACKGROUND_GREENHOUSE;
    }
  } else if (mGardenType == GardenType::GARDEN_AQUARIUM) {
    if (mApp->mPlayerInfo->mPurchases[static_cast<int>(StoreItem::STORE_ITEM_TREE_OF_WISDOM)] != 0) {
      aGoToTree = true;
    } else {
      mGardenType = GardenType::GARDEN_MAIN;
      mBoard->mScenery.mBackground = BackgroundType::BACKGROUND_GREENHOUSE;
    }
  }
  if (aGoToTree) {
    mApp->KillBoard();
    mApp->PreNewGame(GameMode::GAMEMODE_TREE_OF_WISDOM, false);
    return;
  }

  if (mBoard->mScenery.mBackground == BackgroundType::BACKGROUND_MUSHROOM_GARDEN) {
    TodLoadResources("DelayLoad_MushroomGarden");
  } else if (mBoard->mScenery.mBackground == BackgroundType::BACKGROUND_GREENHOUSE) {
    TodLoadResources("DelayLoad_GreenHouseGarden");
    TodLoadResources("DelayLoad_GreenHouseOverlay");
  } else if (mBoard->mScenery.mBackground == BackgroundType::BACKGROUND_ZOMBIQUARIUM) {
    TodLoadResources("DelayLoad_Zombiquarium");
    TodLoadResources("DelayLoad_GreenHouseOverlay");
  } else {
    TOD_ASSERT(false);
  }

  if ((mBoard->mScenery.mBackground == BackgroundType::BACKGROUND_MUSHROOM_GARDEN ||
       mBoard->mScenery.mBackground == BackgroundType::BACKGROUND_ZOMBIQUARIUM) &&
      mApp->mPlayerInfo->mPurchases[StoreItem::STORE_ITEM_WHEEL_BARROW] == 0) {
    mBoard->mTutorial.DisplayAdvice("[ADVICE_NEED_WHEELBARROW]", MessageStyle::MESSAGE_STYLE_HINT_TALL_FAST,
                                    AdviceType::ADVICE_NEED_WHEELBARROW);
  }

  ZenGardenInitLevel(true);
}

void ZenGarden::MouseDownWithFullWheelBarrow(int x, int y) const {
  PottedPlant *aPottedPlant = GetPottedPlantInWheelbarrow();
  TOD_ASSERT(aPottedPlant);
  if (aPottedPlant == nullptr) {
    return;
  }

  if (mApp->mZenGarden->mGardenType == GardenType::GARDEN_AQUARIUM && !Plant::IsAquatic(aPottedPlant->mSeedType)) {
    mBoard->mTutorial.DisplayAdvice("[ZEN_ONLY_AQUATIC_PLANTS]", MessageStyle::MESSAGE_STYLE_HINT_TALL_FAST,
                                    AdviceType::ADVICE_NONE);
    return;
  }

  int const aGridX = mBoard->mGrid.PixelToGridX(x, y);
  int const aGridY = mBoard->mGrid.PixelToGridY(x, y);
  if (aGridX == -1 || aGridY == -1 ||
      mBoard->mGrid.CanPlantAt(aGridX, aGridY, aPottedPlant->mSeedType) != PlantingReason::PLANTING_OK) {
    return;
  }

  aPottedPlant->mWhichZenGarden = mGardenType;
  aPottedPlant->mX = aGridX;
  aPottedPlant->mY = aGridY;
  int const aPottedPlantIndex =
      static_cast<int>(aPottedPlant - mApp->mPlayerInfo->mPottedPlant.data());
  Plant *aPlant = PlacePottedPlant(aPottedPlantIndex);
  mBoard->DoPlantingEffects(aPottedPlant->mX, aPottedPlant->mY, aPlant);
}

void ZenGarden::MouseDownWithEmptyWheelBarrow(Plant *thePlant) const {
  PottedPlant *aPottedPlant = PottedPlantFromIndex(thePlant->mPottedPlantIndex);
  if (aPottedPlant == nullptr) {
    return;
  }

  RemovePottedPlant(thePlant);
  aPottedPlant->mWhichZenGarden = GardenType::GARDEN_WHEELBARROW;
  aPottedPlant->mX = 0;
  aPottedPlant->mY = 0;
  mApp->PlayFoley(FoleyType::FOLEY_PLANT);
}

PottedPlant *ZenGarden::GetPottedPlantInWheelbarrow() const {
  for (int i = 0; i < mApp->mPlayerInfo->mNumPottedPlants; i++) {
    PottedPlant *aPottedPlant = PottedPlantFromIndex(i);
    if (aPottedPlant != nullptr && aPottedPlant->mWhichZenGarden == GardenType::GARDEN_WHEELBARROW) {
      return aPottedPlant;
    }
  }
  return nullptr;
}

const SpecialGridPlacement *ZenGarden::GetSpecialGridPlacements(int &theCount) const {
  if (mBoard->mScenery.mBackground == BackgroundType::BACKGROUND_MUSHROOM_GARDEN) {
    theCount = MUSHROOM_GRID_PLACEMENTS.size();
    return MUSHROOM_GRID_PLACEMENTS.data();
  }
  if (mBoard->mScenery.mBackground == BackgroundType::BACKGROUND_ZOMBIQUARIUM) {
    theCount = AQUARIUM_GRID_PLACEMENTS.size();
    return AQUARIUM_GRID_PLACEMENTS.data();
  }
  if (mBoard->mScenery.mBackground == BackgroundType::BACKGROUND_GREENHOUSE) {
    theCount = GREENHOUSE_GRID_PLACEMENTS.size();
    return GREENHOUSE_GRID_PLACEMENTS.data();
  }
  TOD_ASSERT(false);
  theCount = 0;
  return nullptr;
}

int ZenGarden::PixelToGridX(int theX, int theY) const {
  int aCount = 0;
  SpecialGridPlacement const *aSpecialGrids = GetSpecialGridPlacements(aCount);
  for (int i = 0; i < aCount; i++) {
    SpecialGridPlacement const &aGrid = aSpecialGrids[i];
    if (theX >= aGrid.mPixelX && theX <= aGrid.mPixelX + 80 && theY >= aGrid.mPixelY && theY <= aGrid.mPixelY + 85) {
      return aGrid.mGridX;
    }
  }
  return -1;
}

int ZenGarden::PixelToGridY(int theX, int theY) const {
  int aCount = 0;
  SpecialGridPlacement const *aSpecialGrids = GetSpecialGridPlacements(aCount);
  for (int i = 0; i < aCount; i++) {
    SpecialGridPlacement const &aGrid = aSpecialGrids[i];
    if (theX >= aGrid.mPixelX && theX <= aGrid.mPixelX + 80 && theY >= aGrid.mPixelY && theY <= aGrid.mPixelY + 85) {
      return aGrid.mGridY;
    }
  }
  return -1;
}

int ZenGarden::GridToPixelX(int theGridX, int theGridY) const {
  int aCount = 0;
  SpecialGridPlacement const *aSpecialGrids = GetSpecialGridPlacements(aCount);
  for (int i = 0; i < aCount; i++) {
    SpecialGridPlacement const &aGrid = aSpecialGrids[i];
    if (theGridX == aGrid.mGridX && theGridY == aGrid.mGridY) {
      return aGrid.mPixelX;
    }
  }
  return -1;
}

int ZenGarden::GridToPixelY(int theGridX, int theGridY) const {
  int aCount = 0;
  SpecialGridPlacement const *aSpecialGrids = GetSpecialGridPlacements(aCount);
  for (int i = 0; i < aCount; i++) {
    SpecialGridPlacement const &aGrid = aSpecialGrids[i];
    if (theGridX == aGrid.mGridX && theGridY == aGrid.mGridY) {
      return aGrid.mPixelY;
    }
  }
  return -1;
}

void ZenGarden::DrawBackdrop(Graphics *g) const {
  if (mGardenType != GardenType::GARDEN_AQUARIUM) {
    return;
  }

  if (mBoard->mTools.mCursorObject->mCursorType == CursorType::CURSOR_TYPE_PLANT_FROM_WHEEL_BARROW ||
      mBoard->mTools.mCursorObject->mCursorType == CursorType::CURSOR_TYPE_WHEELBARROW ||
      mBoard->mTools.mCursorObject->mCursorType == CursorType::CURSOR_TYPE_PLANT_FROM_GLOVE) {
    int aCount = 0;
    SpecialGridPlacement const *aSpecialGrids = GetSpecialGridPlacements(aCount);
    for (int i = 0; i < aCount; i++) {
      SpecialGridPlacement const &aGrid = aSpecialGrids[i];
      if (mBoard->mGrid.GetTopPlantAt(aGrid.mGridX, aGrid.mGridY, PlantPriority::TOPPLANT_ZEN_TOOL_ORDER) == nullptr) {
        TodDrawImageCelScaled(g, IMAGE_PLANTSHADOW, aGrid.mPixelX - 35, (aGrid.mPixelY + 33), 0, 0, 1.7f, 1.7f);
      }
    }
  }
}

void ZenGarden::ShowTutorialArrowOnWateringCan() const {
  Rect aButtonRect = mBoard->mTools.GetShovelButtonRect();
  mBoard->mTools.GetZenButtonRect(GameObjectType::OBJECT_TYPE_WATERING_CAN, aButtonRect);
  mBoard->mTutorial.TutorialArrowShow(aButtonRect.mX + 10, aButtonRect.mY + 10);
  mBoard->mTutorial.DisplayAdvice("[ADVICE_ZEN_GARDEN_PICK_UP_WATER]", MessageStyle::MESSAGE_STYLE_ZEN_GARDEN_LONG,
                                  AdviceType::ADVICE_NONE);
  mBoard->mTutorial.mTutorialState = TutorialState::TUTORIAL_ZEN_GARDEN_PICKUP_WATER;
}

void ZenGarden::AdvanceCrazyDaveDialog() const {
  if (mApp->mCrazyDaveMessageIndex == -1 || mApp->GetDialog(static_cast<int>(Dialogs::DIALOG_STORE)) ||
      mApp->GetDialog(static_cast<int>(Dialogs::DIALOG_ZEN_SELL))) {
    return;
  }

  if (mApp->mCrazyDaveMessageIndex == 2104) {
    ShowTutorialArrowOnWateringCan();
  }

  if (!mApp->AdvanceCrazyDaveText()) {
    mApp->CrazyDaveLeave();
    return;
  }

  if (mApp->mCrazyDaveMessageIndex == 2102 && mApp->mPlayerInfo->mNumPottedPlants == 0) {
    for (int i = 0; i < 2; i++) {
      PottedPlant aPottedPlant;
      aPottedPlant.InitializePottedPlant(SeedType::Of<Plants::Marigold>());
      aPottedPlant.mDrawVariation = static_cast<DrawVariation>(RandRangeInt(
          static_cast<int>(DrawVariation::VARIATION_MARIGOLD_WHITE), static_cast<int>(DrawVariation::VARIATION_MARIGOLD_LIGHT_GREEN)));
      aPottedPlant.mFeedingsPerGrow = 3;
      mApp->mZenGarden->AddPottedPlant(&aPottedPlant);
    }
  }
}

bool ZenGarden::MouseDownZenGarden(int x, int y, int theClickCount, HitResult *theHitResult) const {
  if (mBoard->mChallenge->mChallengeState == ChallengeState::STATECHALLENGE_ZEN_FADING) {
    mBoard->mChallenge->mChallengeState = ChallengeState::STATECHALLENGE_NORMAL;
  }
  mBoard->mChallenge->mChallengeStateCounter = 3000;

  if (theHitResult->mObjectType == GameObjectType::OBJECT_TYPE_STINKY &&
      mBoard->mTools.mCursorObject->mCursorType == CursorType::CURSOR_TYPE_NORMAL) {
    WakeStinky();
  } else if (mBoard->mTools.mCursorObject->mCursorType == CursorType::CURSOR_TYPE_GLOVE) {
    if (mBoard->mTools.CanUseGameObject(GameObjectType::OBJECT_TYPE_WHEELBARROW)) {
      Rect aButtonRect = mBoard->mTools.GetShovelButtonRect();
      mBoard->mTools.GetZenButtonRect(GameObjectType::OBJECT_TYPE_WHEELBARROW, aButtonRect);

      PottedPlant const *aPottedPlant = GetPottedPlantInWheelbarrow();
      if (aButtonRect.Contains(x, y) && aPottedPlant) {
        mBoard->mTools.ClearCursor();
        mBoard->mTools.mCursorObject->mType = aPottedPlant->mSeedType;
        mBoard->mTools.mCursorObject->mImitaterType = SeedType();
        mBoard->mTools.mCursorObject->mCursorType = CursorType::CURSOR_TYPE_PLANT_FROM_WHEEL_BARROW;
        return true;
      }
    }
  } else if (mBoard->mTools.mCursorObject->mCursorType == CursorType::CURSOR_TYPE_PLANT_FROM_GLOVE) {
    if (mBoard->mTools.CanUseGameObject(GameObjectType::OBJECT_TYPE_WHEELBARROW)) {
      Rect aButtonRect = mBoard->mTools.GetShovelButtonRect();
      mBoard->mTools.GetZenButtonRect(GameObjectType::OBJECT_TYPE_WHEELBARROW, aButtonRect);

      Plant *aPlant = mBoard->mPlants.TryGet(mBoard->mTools.mCursorObject->mGlovePlantID);
      if (aPlant && aButtonRect.Contains(x, y) && GetPottedPlantInWheelbarrow() == nullptr) {
        MouseDownWithEmptyWheelBarrow(aPlant);
        mBoard->mTools.ClearCursor();
        return true;
      }
    }
  } else if (theHitResult->mObjectType == GameObjectType::OBJECT_TYPE_NONE &&
             mBoard->mTools.mCursorObject->mCursorType == CursorType::CURSOR_TYPE_NORMAL &&
             mGardenType == GardenType::GARDEN_AQUARIUM && theClickCount <= -1) {
    mApp->PlaySample(SOUND_TAPGLASS);
  }

  if (mApp->mCrazyDaveMessageIndex != -1) {
    AdvanceCrazyDaveDialog();
    return true;
  }

  return false;
}

void ZenGarden::SetPlantAnimSpeed(Plant *thePlant) const {
  Reanimation *aBodyReanim = mApp->ReanimationTryToGet(thePlant->mBodyReanimID);
  PottedPlant *aPottedPlant = PottedPlantFromIndex(thePlant->mPottedPlantIndex);
  if (aBodyReanim == nullptr || aPottedPlant == nullptr) {
    return;
  }

  bool const aPlantHighOnChocolate = PlantHighOnChocolate(aPottedPlant);
  bool const aPlantAtHighRate = aBodyReanim->mAnimRate >= 25.0f;
  if (aPlantAtHighRate == aPlantHighOnChocolate) {
    return;
  }

  float aTargetRate = 0.0f;
  if (thePlant->HasTrait(PlantTraits::FAST_GARDEN_IDLE)) {
    aTargetRate = RandRangeFloat(15.0f, 20.0f);
  } else if (thePlant->Is<Plants::PotatoMine>()) {
    aTargetRate = 12.0f;
  } else {
    aTargetRate = RandRangeFloat(10.0f, 15.0f);
  }

  if (aPlantHighOnChocolate) {
    aTargetRate *= 2.0f;
    aTargetRate = std::max(25.0f, aTargetRate);
  }

  aBodyReanim->mAnimRate = aTargetRate;
  Reanimation *aHeadReanim = mApp->ReanimationTryToGet(thePlant->mHeadReanimID);
  Reanimation *aHeadReanim2 = mApp->ReanimationTryToGet(thePlant->mHeadReanimID2);
  Reanimation *aHeadReanim3 = mApp->ReanimationTryToGet(thePlant->mHeadReanimID3);
  if (aHeadReanim) {
    aHeadReanim->mAnimRate = aBodyReanim->mAnimRate;
    aHeadReanim->mAnimTime = aBodyReanim->mAnimTime;
  }
  if (aHeadReanim2) {
    aHeadReanim2->mAnimRate = aBodyReanim->mAnimRate;
    aHeadReanim2->mAnimTime = aBodyReanim->mAnimTime;
  }
  if (aHeadReanim3) {
    aHeadReanim3->mAnimRate = aBodyReanim->mAnimRate;
    aHeadReanim3->mAnimTime = aBodyReanim->mAnimTime;
  }
}

int ZenGarden::PlantGetMinutesSinceHappy(Plant *thePlant) const {
  PottedPlant *aPottedPlant = PottedPlantFromIndex(thePlant->mPottedPlantIndex);
  if (aPottedPlant == nullptr || PlantHighOnChocolate(aPottedPlant)) {
    return 0;
  }

  double const aMinutes = std::difftime(std::time(nullptr), aPottedPlant->mLastNeedFulfilledTime) / 60.0;
  return static_cast<int>(std::clamp(aMinutes, 0.0, static_cast<double>(std::numeric_limits<int>::max())));
}

void ZenGarden::PlantUpdateProduction(Plant *thePlant) const {
  thePlant->mLaunchCounter--;
  SetPlantAnimSpeed(thePlant);
  PottedPlant *aPottedPlant = PottedPlantFromIndex(thePlant->mPottedPlantIndex);
  if (aPottedPlant && PlantHighOnChocolate(aPottedPlant)) {
    thePlant->mLaunchCounter--;
  }

  if (thePlant->mLaunchCounter <= 0) {
    PlantSetLaunchCounter(thePlant);
    mApp->PlayFoley(FoleyType::FOLEY_SPAWN_SUN);

    int aCoinHit = Rand(1000);
    aCoinHit += TodAnimateCurve(5, 30, PlantGetMinutesSinceHappy(thePlant), 0, 80, TodCurves::CURVE_LINEAR);
    CoinType aCoinType = CoinType::Of<Coins::Silver>();
    if (aCoinHit < 100) {
      aCoinType = CoinType::Of<Coins::Gold>();
    }
    mBoard->AddCoin(thePlant->mX, thePlant->mY, aCoinType, CoinMotion::COIN_MOTION_COIN);
  }
}

void ZenGarden::ResetPlantTimers(PottedPlant *thePottedPlant) {
  thePottedPlant->mLastWateredTime = 0LL;
  thePottedPlant->mLastNeedFulfilledTime = 0LL;
  thePottedPlant->mLastFertilizedTime = 0LL;
  thePottedPlant->mLastChocolateTime = 0LL;
}

void ZenGarden::PottedPlantUpdate(Plant *thePlant) const {
  PottedPlant *aPottedPlant = PottedPlantFromIndex(thePlant->mPottedPlantIndex);
  if (aPottedPlant == nullptr) {
    return;
  }

  std::time_t aNow = std::time(nullptr);
  if (aPottedPlant->mLastWateredTime > aNow || aPottedPlant->mLastNeedFulfilledTime > aNow ||
      aPottedPlant->mLastFertilizedTime > aNow || aPottedPlant->mLastChocolateTime > aNow) {
    ResetPlantTimers(aPottedPlant);
  }

  if (thePlant->mIsAsleep) {
    return;
  }
  if (thePlant->mStateCountdown > 0) {
    thePlant->mStateCountdown--;
  }
  if (aPottedPlant->mPlantAge == PottedPlantAge::PLANTAGE_FULL && WasPlantNeedFulfilledToday(aPottedPlant)) {
    PlantUpdateProduction(thePlant);
  }
  UpdatePlantEffectState(thePlant);
}

void ZenGarden::DrawPlantOverlay(Graphics *g, Plant *thePlant) const {
  if (thePlant->mPottedPlantIndex == -1) {
    return;
  }

  PottedPlant *aPottedPlant = PottedPlantFromIndex(thePlant->mPottedPlantIndex);
  if (aPottedPlant == nullptr) {
    return;
  }

  PottedPlantNeed const aPlantNeed = GetPlantsNeed(aPottedPlant);
  if (aPlantNeed == PottedPlantNeed::PLANTNEED_NONE) {
    return;
  }

  g->DrawImage(IMAGE_PLANTSPEECHBUBBLE, 50, 0);
  switch (aPlantNeed) {
  case PottedPlantNeed::PLANTNEED_FERTILIZER:
    g->DrawImageCel(IMAGE_ZEN_NEED_ICONS, 61, 7, 0, 0);
    break;

  case PottedPlantNeed::PLANTNEED_BUGSPRAY:
    g->DrawImageCel(IMAGE_ZEN_NEED_ICONS, 61, 7, 1, 0);
    break;

  case PottedPlantNeed::PLANTNEED_PHONOGRAPH:
    g->DrawImageCel(IMAGE_ZEN_NEED_ICONS, 60, 7, 2, 0);
    break;

  case PottedPlantNeed::PLANTNEED_WATER:
    g->DrawImage(IMAGE_WATERDROP, 67, 9);
    break;
  default:
    break;
  }
}

void ZenGarden::WakeStinky() const {
  mApp->mPlayerInfo->mLastStinkyWakeTime = time(nullptr);
  mApp->PlaySample(SOUND_TAP);
  mBoard->mTutorial.ClearAdvice(AdviceType::ADVICE_STINKY_SLEEPING);
  mApp->mPlayerInfo->mHasWokenStinky = true;
}

bool ZenGarden::IsStinkyHighOnChocolate() const {
  return time(nullptr) - mApp->mPlayerInfo->mLastStinkyChocolateTime < 3600;
}

bool ZenGarden::PlantHighOnChocolate(PottedPlant *thePottedPlant) {
  return std::time(nullptr) - thePottedPlant->mLastChocolateTime < 300;
}

bool ZenGarden::IsStinkySleeping() const {
  GridItem const *aStinky = GetStinky();
  return (aStinky != nullptr) && aStinky->mGridItemState == GridItemState::GRIDITEM_STINKY_SLEEPING;
}

bool ZenGarden::ShouldStinkyBeAwake() const {
  if (IsStinkyHighOnChocolate()) {
    return true;
  }
  return time(nullptr) - mApp->mPlayerInfo->mLastStinkyWakeTime < 180;
}

void ZenGarden::OpenStore() const {
  LeaveGarden();
  StoreScreen *aStore = mApp->ShowStoreScreen();
  if (mBoard->mTutorial.mTutorialState == TutorialState::TUTORIAL_ZEN_GARDEN_VISIT_STORE) {
    aStore->SetupForIntro(2600);
    mApp->mPlayerInfo->mPurchases[static_cast<int>(StoreItem::STORE_ITEM_FERTILIZER)] = PURCHASE_COUNT_OFFSET + 5;
  }
  aStore->mBackButton->SetLabel("[STORE_BACK_TO_GAME]");
  aStore->mPage = StorePages::STORE_PAGE_ZEN1;
  aStore->WaitForResult(true);

  if (aStore->mGoToTreeNow) {
    mApp->KillBoard();
    mApp->PreNewGame(GameMode::GAMEMODE_TREE_OF_WISDOM, false);
  } else {
    mApp->mMusic->MakeSureMusicIsPlaying(MusicTune::MUSIC_TUNE_ZEN_GARDEN);
    if (mBoard->mTutorial.mTutorialState == TutorialState::TUTORIAL_ZEN_GARDEN_VISIT_STORE) {
      mBoard->mTutorial.DisplayAdvice("[ADVICE_ZEN_GARDEN_FERTILIZE]", MessageStyle::MESSAGE_STYLE_ZEN_GARDEN_LONG,
                                      AdviceType::ADVICE_NONE);
      mBoard->mTutorial.mTutorialState = TutorialState::TUTORIAL_ZEN_GARDEN_FERTILIZE_PLANTS;
    }
    AddStinky();
  }
}

void ZenGarden::SetupForZenTutorial() const {
  mBoard->mMenuButton->SetLabel("[CONTINUE_BUTTON]");
  mBoard->mStoreButton->mDisabled = true;
  mBoard->mStoreButton->mBtnNoDraw = true;
  mBoard->mMenuButton->mDisabled = true;
  mBoard->mMenuButton->mBtnNoDraw = true;

  mApp->CrazyDaveEnter();
  mApp->CrazyDaveTalkIndex(2100);
}

SeedType ZenGarden::PickRandomSeedType() {
  const auto aSeeds = SeedType::Range(SeedType::Of<Plants::Peashooter>(), SeedType::Of<Plants::GatlingPea>()) |
                      std::views::filter([](SeedType theSeedType) {
                        return theSeedType != SeedType::Of<Plants::Marigold>() && theSeedType != SeedType::Of<Plants::FlowerPot>();
                      }) |
                      std::ranges::to<std::vector>();
  return TodPickFromArray(std::span(aSeeds));
}

void ZenGarden::LeaveGarden() const {
  {
    for (GridItem *aGridItem : mBoard->GridItems()) {
      if (aGridItem->mGridItemType == GridItemType::GRIDITEM_ZEN_TOOL) {
        DoFeedingTool(static_cast<int>(aGridItem->mPosX), static_cast<int>(aGridItem->mPosY), aGridItem->mGridItemState);
        aGridItem->GridItemDie();
      } else if (aGridItem->mGridItemType == GridItemType::GRIDITEM_STINKY) {
        mApp->mPlayerInfo->mStinkyPosX = static_cast<int>(aGridItem->mPosX);
        mApp->mPlayerInfo->mStinkyPosY = static_cast<int>(aGridItem->mPosY);
        aGridItem->GridItemDie();
      }
    }
  }
  {
    for (Coin *aCoin : mBoard->Coins()) {
      if (aCoin->mIsBeingCollected) {
        aCoin->ScoreCoin();
      } else {
        aCoin->Die();
      }
    }
  }
}
