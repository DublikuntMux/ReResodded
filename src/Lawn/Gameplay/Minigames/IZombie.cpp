#include "Gameplay/Minigames/IZombie.hpp"

#include <algorithm>
#include <array>
#include <format>
#include <span>

#include "Common/ConstEnums.hpp"
#include "Common/GameConstants.hpp"
#include "Common/LawnCommon.hpp"
#include "Common/Resources.hpp"
#include "Gameplay/Board.hpp"
#include "Gameplay/BoardWaves.hpp"
#include "Gameplay/Challenge.hpp"
#include "Gameplay/CursorObject.hpp"
#include "Gameplay/Cutscene.hpp"
#include "Gameplay/GameModes.hpp"
#include "Gameplay/LawnGridSize.hpp"
#include "Gameplay/MessageWidget.hpp"
#include "Gameplay/Minigames/Minigame.hpp"
#include "Gameplay/ToolTipWidget.hpp"
#include "Gameplay/ZenGarden.hpp"
#include "LawnApp.hpp"
#include "Objects/Coin.hpp"
#include "Objects/CoinType.hpp"
#include "Objects/GridItem.hpp"
#include "Objects/LawnMower.hpp"
#include "Objects/Plant.hpp"
#include "Objects/PlantType.hpp"
#include "Objects/Plants/AllPlants.hpp"
#include "Objects/Projectile.hpp"
#include "Objects/SeedPacket.hpp"
#include "Objects/ZombieType.hpp"
#include "Objects/Zombies/AllZombies.hpp"
#include "SexyAppFramework/Font.hpp"
#include "SexyAppFramework/Rect.hpp"
#include "SexyAppFramework/WidgetManager.hpp"
#include "System/Achievements.hpp"
#include "System/Music.hpp"
#include "TodLib/FilterEffect.hpp"
#include "TodLib/Reanimator.hpp"
#include "TodLib/TodCommon.hpp"
#include "TodLib/TodDebug.hpp"
#include "TodLib/TodFoley.hpp"
#include "TodLib/TodParticle.hpp"
#include "TodLib/TodStringFile.hpp"
#include "Widget/GameButton.hpp"
#include "Widget/StoreScreen.hpp"

using namespace Sexy;

void IZombie::PlaceZombie(ZombieType theZombieType, int theGridX, int theGridY) {
  Zombie *aZombie = mBoard->AddZombieInRow(theZombieType, theGridY, 0);
  if (aZombie == nullptr) {
    return;
  }

  if (auto *aBungee = aZombie->As<Zombies::Bungee>()) {
    aBungee->mTargetCol = theGridX;
    aZombie->SetRow(theGridY);
    aZombie->mPosX = mBoard->mGrid.GridToPixelX(theGridX, theGridY);
    aZombie->mPosY = aZombie->GetPosYBasedOnRow(theGridY);
    aZombie->mRenderOrder = Board::MakeRenderOrder(RenderLayer::RENDER_LAYER_GRAVE_STONE, theGridY, 7);
  } else {
    aZombie->mPosX = mBoard->mGrid.GridToPixelX(theGridX, theGridY) - 30.0f;
  }
}

void IZombie::MouseDownWithZombie(int theX, int theY, int theClickCount) {
  if (theClickCount >= 0) {
    SeedType const aSeedType = mBoard->mTools.mCursorObject->mType;
    int const aGridX = mBoard->mGrid.PlantingPixelToGridX(theX, theY, aSeedType);
    int const aGridY = mBoard->mGrid.PlantingPixelToGridY(theX, theY, aSeedType);
    if (aGridX != -1 && aGridY != -1 && (theClickCount != 0)) {
      if (CanPlantAt(aGridX, aGridY, aSeedType) == PlantingReason::PLANTING_OK) {
        if (mBoard->mBank.TakeSunMoney(mBoard->mBank.GetCurrentPlantCost(aSeedType, SeedType()))) {
          mBoard->mTutorial.ClearAdvice(AdviceType::ADVICE_I_ZOMBIE_LEFT_OF_LINE);
          mBoard->mTutorial.ClearAdvice(AdviceType::ADVICE_I_ZOMBIE_NOT_PASSED_LINE);
          PlaceZombie(aSeedType->mZombieType, aGridX, aGridY);

          TOD_ASSERT(mBoard->mTools.mCursorObject->mSeedBankIndex >= 0 &&
                     mBoard->mTools.mCursorObject->mSeedBankIndex < mBoard->mSeedBank->mNumPackets);
          if (mBoard->mTools.mCursorObject->mSeedBankIndex >= 0 && mBoard->mTools.mCursorObject->mSeedBankIndex < SEEDBANK_MAX) {
            mBoard->mSeedBank->mSeedPackets[mBoard->mTools.mCursorObject->mSeedBankIndex].WasPlanted();
          }
          mApp->PlayFoley(FoleyType::FOLEY_PLANT);
          mBoard->mTools.ClearCursor();
        }
      } else {
        mBoard->mTutorial.ClearAdvice(AdviceType::ADVICE_NONE);
        if (aSeedType == SeedType::Of<Packets::ZombiePacket<Zombies::Bungee>>()) {
          mBoard->mTutorial.DisplayAdvice("[ADVICE_I_ZOMBIE_LEFT_OF_LINE]", MessageStyle::MESSAGE_STYLE_HINT_LONG,
                                          AdviceType::ADVICE_I_ZOMBIE_LEFT_OF_LINE);
        } else {
          mBoard->mTutorial.DisplayAdvice("[ADVICE_I_ZOMBIE_NOT_PASSED_LINE]", MessageStyle::MESSAGE_STYLE_HINT_LONG,
                                          AdviceType::ADVICE_I_ZOMBIE_NOT_PASSED_LINE);
        }
      }

      return;
    }
  }
  mBoard->mTools.RefreshSeedPacketFromCursor();
  mApp->PlayFoley(FoleyType::FOLEY_DROP);
}

void IZombie::SetupPlant(Plant *thePlant) {
  Reanimation *aBodyReanim = mApp->ReanimationTryToGet(thePlant->mBodyReanimID);
  Reanimation *aHeadReanim = mApp->ReanimationTryToGet(thePlant->mHeadReanimID);
  Reanimation *aHeadReanim2 = mApp->ReanimationTryToGet(thePlant->mHeadReanimID2);
  Reanimation *aHeadReanim3 = mApp->ReanimationTryToGet(thePlant->mHeadReanimID3);
  if (aBodyReanim) {
    aBodyReanim->mAnimRate = 0;
  }
  if (aHeadReanim) {
    aHeadReanim->mAnimRate = 0;
  }
  if (aHeadReanim2) {
    aHeadReanim2->mAnimRate = 0;
  }
  if (aHeadReanim3) {
    aHeadReanim3->mAnimRate = 0;
  }

  if (thePlant->Is<Plants::PotatoMine>()) {
    thePlant->PlayBodyReanim("anim_armed", ReanimLoopType::REANIM_LOOP, 0, 0);
    thePlant->mState = PlantState::STATE_POTATO_ARMED;
  }

  thePlant->mBlinkCountdown = 0;
  thePlant->UpdateReanim();
}

void IZombie::PlacePlantInSquare(SeedType theSeedType, int theGridX, int theGridY) {
  if (mBoard->mGrid.CanPlantAt(theGridX, theGridY, theSeedType) == PlantingReason::PLANTING_OK) {
    Plant *aPlant = mBoard->NewPlant(theGridX, theGridY, theSeedType);
    if (aPlant) {
      SetupPlant(aPlant);
    }
  }
}

void IZombie::PlacePlants(SeedType theSeedType, int theCount, int theGridY) {
  const int aColumns = mApp->GetLevelDefinition().mIZombiePlantColumns;
  int aMinGridY = 0;
  int aMaxGridY = 0;
  if (theGridY == -1) {
    aMinGridY = 0;
    aMaxGridY = 4;
  } else {
    aMinGridY = theGridY;
    aMaxGridY = theGridY;
  }

  int aGridArrayCount = 0;
  std::array<TodWeightedGridArray, MAX_GRID_SIZE_X * MAX_GRID_SIZE_Y> aGridArray{};
  for (int aRow = aMinGridY; aRow <= aMaxGridY; aRow++) {
    for (int aCol = 0; aCol < aColumns; aCol++) {
      if ((mBoard->mGrid.CanPlantAt(aCol, aRow, theSeedType) == PlantingReason::PLANTING_OK) && ((theSeedType != SeedType::Of<Plants::Wallnut>() && theSeedType != SeedType::Of<Plants::Torchwood>()) || aColumns - aCol <= 3)) {
        aGridArray[aGridArrayCount].mX = aCol;
        aGridArray[aGridArrayCount].mY = aRow;
        aGridArray[aGridArrayCount].mWeight = 1;
        aGridArrayCount++;
      }
    }
  }

  theCount = std::min(theCount, aGridArrayCount);

  for (int i = 0; i < theCount; i++) {
    TodWeightedGridArray *aGrid = TodPickFromWeightedGridArray(std::span(aGridArray).first(aGridArrayCount));
    PlacePlantInSquare(theSeedType, aGrid->mX, aGrid->mY);
    aGrid->mWeight = 0;
  }
}

namespace {
constexpr int ANY_ROW = -1;

struct IZombieSquarePlant {
  SeedType mSeedType;
  int mGridX;
  int mGridY;
};

struct IZombieRandomPlants {
  SeedType mSeedType;
  int mCount;
  int mGridY = ANY_ROW;
};

struct IZombieLayout {
  std::span<const IZombieSquarePlant> mSquarePlants = std::span<const IZombieSquarePlant, 0>{};
  std::span<const IZombieRandomPlants> mRandomPlants;
};

constexpr auto PUZZLE_1_SQUARES = std::to_array<IZombieSquarePlant>({
    {SeedType::Of<Plants::Sunflower>(), 3, 2},
    {SeedType::Of<Plants::Sunflower>(), 3, 3},
});

constexpr auto PUZZLE_1_PLANTS = std::to_array<IZombieRandomPlants>({
    {SeedType::Of<Plants::Sunflower>(), 7},
    {SeedType::Of<Plants::Squash>(), 3},
    {SeedType::Of<Plants::Peashooter>(), 6},
    {SeedType::Of<Plants::SnowPea>(), 2},
});

constexpr auto PUZZLE_2_SQUARES = std::to_array<IZombieSquarePlant>({
    {SeedType::Of<Plants::Spikeweed>(), 3, 0},
    {SeedType::Of<Plants::Sunflower>(), 2, 0},
    {SeedType::Of<Plants::Sunflower>(), 3, 3},
});

constexpr auto PUZZLE_2_PLANTS = std::to_array<IZombieRandomPlants>({
    {SeedType::Of<Plants::Spikeweed>(), 1, 0},
    {SeedType::Of<Plants::Peashooter>(), 1, 0},
    {SeedType::Of<Plants::SnowPea>(), 2, 3},
    {SeedType::Of<Plants::Sunflower>(), 1, 3},
    {SeedType::Of<Plants::Sunflower>(), 4},
    {SeedType::Of<Plants::Spikeweed>(), 2},
    {SeedType::Of<Plants::SnowPea>(), 2},
    {SeedType::Of<Plants::Peashooter>(), 4},
});

constexpr auto PUZZLE_3_SQUARES = std::to_array<IZombieSquarePlant>({
    {SeedType::Of<Plants::PotatoMine>(), 3, 0},
    {SeedType::Of<Plants::Sunflower>(), 2, 0},
    {SeedType::Of<Plants::PotatoMine>(), 2, 2},
    {SeedType::Of<Plants::Sunflower>(), 2, 4},
    {SeedType::Of<Plants::Torchwood>(), 3, 3},
});

constexpr auto PUZZLE_3_PLANTS = std::to_array<IZombieRandomPlants>({
    {SeedType::Of<Plants::Torchwood>(), 2},
    {SeedType::Of<Plants::Sunflower>(), 5},
    {SeedType::Of<Plants::Peashooter>(), 7},
    {SeedType::Of<Plants::SplitPea>(), 1},
});

constexpr auto PUZZLE_4_SQUARES = std::to_array<IZombieSquarePlant>({
    {SeedType::Of<Plants::Wallnut>(), 3, 0},
    {SeedType::Of<Plants::Sunflower>(), 2, 0},
    {SeedType::Of<Plants::Wallnut>(), 3, 1},
    {SeedType::Of<Plants::Wallnut>(), 3, 2},
    {SeedType::Of<Plants::Sunflower>(), 2, 2},
    {SeedType::Of<Plants::Wallnut>(), 3, 3},
    {SeedType::Of<Plants::Wallnut>(), 3, 4},
    {SeedType::Of<Plants::Sunflower>(), 2, 4},
});

constexpr auto PUZZLE_4_PLANTS = std::to_array<IZombieRandomPlants>({
    {SeedType::Of<Plants::Peashooter>(), 1, 0},
    {SeedType::Of<Plants::SnowPea>(), 1, 1},
    {SeedType::Of<Plants::FumeShroom>(), 2, 2},
    {SeedType::Of<Plants::SnowPea>(), 1, 3},
    {SeedType::Of<Plants::Peashooter>(), 1, 4},
    {SeedType::Of<Plants::Peashooter>(), 2},
    {SeedType::Of<Plants::Sunflower>(), 4},
});

constexpr auto PUZZLE_5_SQUARES = std::to_array<IZombieSquarePlant>({
    {SeedType::Of<Plants::Sunflower>(), 3, 2},
    {SeedType::Of<Plants::Sunflower>(), 3, 3},
});

constexpr auto PUZZLE_5_PLANTS = std::to_array<IZombieRandomPlants>({
    {SeedType::Of<Plants::Cactus>(), 1, 1},
    {SeedType::Of<Plants::Cactus>(), 1, 4},
    {SeedType::Of<Plants::MagnetShroom>(), 1},
    {SeedType::Of<Plants::Sunflower>(), 5},
    {SeedType::Of<Plants::Peashooter>(), 8},
    {SeedType::Of<Plants::SnowPea>(), 2},
});

constexpr auto PUZZLE_6_SQUARES = std::to_array<IZombieSquarePlant>({
    {SeedType::Of<Plants::Garlic>(), 4, 1},
    {SeedType::Of<Plants::Garlic>(), 4, 3},
});

constexpr auto PUZZLE_6_PLANTS = std::to_array<IZombieRandomPlants>({
    {SeedType::Of<Plants::Sunflower>(), 3, 1},
    {SeedType::Of<Plants::Sunflower>(), 3, 3},
    {SeedType::Of<Plants::Torchwood>(), 2},
    {SeedType::Of<Plants::Sunflower>(), 2},
    {SeedType::Of<Plants::Spikeweed>(), 3},
    {SeedType::Of<Plants::SnowPea>(), 1},
    {SeedType::Of<Plants::Peashooter>(), 5},
    {SeedType::Of<Plants::Squash>(), 2},
    {SeedType::Of<Plants::KernelPult>(), 2},
});

constexpr auto PUZZLE_7_SQUARES = std::to_array<IZombieSquarePlant>({
    {SeedType::Of<Plants::Sunflower>(), 4, 2},
    {SeedType::Of<Plants::Sunflower>(), 4, 4},
});

constexpr auto PUZZLE_7_PLANTS = std::to_array<IZombieRandomPlants>({
    {SeedType::Of<Plants::Sunflower>(), 6},
    {SeedType::Of<Plants::PotatoMine>(), 9},
    {SeedType::Of<Plants::Chomper>(), 8},
});

constexpr auto PUZZLE_8_PLANTS = std::to_array<IZombieRandomPlants>({
    {SeedType::Of<Plants::Wallnut>(), 3},
    {SeedType::Of<Plants::MagnetShroom>(), 2},
    {SeedType::Of<Plants::Peashooter>(), 8},
    {SeedType::Of<Plants::Squash>(), 2},
    {SeedType::Of<Plants::PotatoMine>(), 2},
    {SeedType::Of<Plants::Sunflower>(), 8},
});

constexpr auto PUZZLE_9_SQUARES = std::to_array<IZombieSquarePlant>({
    {SeedType::Of<Plants::TallNut>(), 5, 1},
    {SeedType::Of<Plants::Torchwood>(), 5, 3},
});

constexpr auto PUZZLE_9_PLANTS = std::to_array<IZombieRandomPlants>({
    {SeedType::Of<Plants::PotatoMine>(), 4, 0},
    {SeedType::Of<Plants::Sunflower>(), 2, 0},
    {SeedType::Of<Plants::Sunflower>(), 2, 1},
    {SeedType::Of<Plants::Threepeater>(), 1, 1},
    {SeedType::Of<Plants::SnowPea>(), 1, 1},
    {SeedType::Of<Plants::SplitPea>(), 1, 1},
    {SeedType::Of<Plants::Chomper>(), 3, 2},
    {SeedType::Of<Plants::Sunflower>(), 2, 2},
    {SeedType::Of<Plants::Squash>(), 1, 2},
    {SeedType::Of<Plants::Peashooter>(), 3, 3},
    {SeedType::Of<Plants::Sunflower>(), 2, 3},
    {SeedType::Of<Plants::Sunflower>(), 1, 4},
    {SeedType::Of<Plants::FumeShroom>(), 1, 4},
    {SeedType::Of<Plants::ScaredyShroom>(), 1, 4},
    {SeedType::Of<Plants::Starfruit>(), 1, 4},
    {SeedType::Of<Plants::SplitPea>(), 1, 4},
    {SeedType::Of<Plants::MagnetShroom>(), 1, 4},
});

constexpr auto ENDLESS_PEA_PLANTS = std::to_array<IZombieRandomPlants>({
    {SeedType::Of<Plants::SnowPea>(), 9},
    {SeedType::Of<Plants::SplitPea>(), 4},
    {SeedType::Of<Plants::Repeater>(), 4},
});

constexpr auto ENDLESS_CHOMPER_PLANTS = std::to_array<IZombieRandomPlants>({
    {SeedType::Of<Plants::PotatoMine>(), 9},
    {SeedType::Of<Plants::Chomper>(), 8},
});

constexpr auto ENDLESS_STARFRUIT_PLANTS = std::to_array<IZombieRandomPlants>({
    {SeedType::Of<Plants::Spikeweed>(), 9},
    {SeedType::Of<Plants::Starfruit>(), 8},
});

constexpr auto ENDLESS_FUMESHROOM_PLANTS = std::to_array<IZombieRandomPlants>({
    {SeedType::Of<Plants::FumeShroom>(), 9},
    {SeedType::Of<Plants::MagnetShroom>(), 8},
});

constexpr auto ENDLESS_SCAREDYSHROOM_PLANTS = std::to_array<IZombieRandomPlants>({
    {SeedType::Of<Plants::ScaredyShroom>(), 12},
    {SeedType::Of<Plants::Sunflower>(), 5},
});

constexpr auto ENDLESS_MIXED_PLANTS = std::to_array<IZombieRandomPlants>({
    {SeedType::Of<Plants::Wallnut>(), 1},
    {SeedType::Of<Plants::Torchwood>(), 1},
    {SeedType::Of<Plants::PotatoMine>(), 1},
    {SeedType::Of<Plants::Chomper>(), 2},
    {SeedType::Of<Plants::Peashooter>(), 1},
    {SeedType::Of<Plants::SplitPea>(), 1},
    {SeedType::Of<Plants::KernelPult>(), 1},
    {SeedType::Of<Plants::Threepeater>(), 1},
    {SeedType::Of<Plants::SnowPea>(), 1},
    {SeedType::Of<Plants::Squash>(), 1},
    {SeedType::Of<Plants::FumeShroom>(), 1},
    {SeedType::Of<Plants::UmbrellaLeaf>(), 1},
    {SeedType::Of<Plants::Starfruit>(), 1},
    {SeedType::Of<Plants::MagnetShroom>(), 1},
    {SeedType::Of<Plants::Spikeweed>(), 2},
});

constexpr auto ENDLESS_SHOOTER_PLANTS = std::to_array<IZombieRandomPlants>({
    {SeedType::Of<Plants::Torchwood>(), 1},
    {SeedType::Of<Plants::SplitPea>(), 3},
    {SeedType::Of<Plants::Repeater>(), 1},
    {SeedType::Of<Plants::KernelPult>(), 3},
    {SeedType::Of<Plants::Threepeater>(), 1},
    {SeedType::Of<Plants::SnowPea>(), 3},
    {SeedType::Of<Plants::UmbrellaLeaf>(), 1},
    {SeedType::Of<Plants::MagnetShroom>(), 1},
    {SeedType::Of<Plants::Spikeweed>(), 3},
});

constexpr auto ENDLESS_AMBUSH_PLANTS = std::to_array<IZombieRandomPlants>({
    {SeedType::Of<Plants::PotatoMine>(), 4},
    {SeedType::Of<Plants::Chomper>(), 3},
    {SeedType::Of<Plants::Squash>(), 3},
    {SeedType::Of<Plants::FumeShroom>(), 4},
    {SeedType::Of<Plants::Spikeweed>(), 3},
});

constexpr auto PUZZLE_LAYOUTS = std::to_array<IZombieLayout>({
    {.mSquarePlants = PUZZLE_1_SQUARES, .mRandomPlants = PUZZLE_1_PLANTS},
    {.mSquarePlants = PUZZLE_2_SQUARES, .mRandomPlants = PUZZLE_2_PLANTS},
    {.mSquarePlants = PUZZLE_3_SQUARES, .mRandomPlants = PUZZLE_3_PLANTS},
    {.mSquarePlants = PUZZLE_4_SQUARES, .mRandomPlants = PUZZLE_4_PLANTS},
    {.mSquarePlants = PUZZLE_5_SQUARES, .mRandomPlants = PUZZLE_5_PLANTS},
    {.mSquarePlants = PUZZLE_6_SQUARES, .mRandomPlants = PUZZLE_6_PLANTS},
    {.mSquarePlants = PUZZLE_7_SQUARES, .mRandomPlants = PUZZLE_7_PLANTS},
    {.mRandomPlants = PUZZLE_8_PLANTS},
    {.mSquarePlants = PUZZLE_9_SQUARES, .mRandomPlants = PUZZLE_9_PLANTS},
});

// The endless formations made of few kinds of plants
constexpr std::array<std::span<const IZombieRandomPlants>, 5> ENDLESS_SPECIAL_FORMATIONS = {
    ENDLESS_PEA_PLANTS,
    ENDLESS_CHOMPER_PLANTS,
    ENDLESS_STARFRUIT_PLANTS,
    ENDLESS_FUMESHROOM_PLANTS,
    ENDLESS_SCAREDYSHROOM_PLANTS,
};

// Repeated formations are more likely
constexpr std::array<std::span<const IZombieRandomPlants>, 6> ENDLESS_FORMATIONS = {
    ENDLESS_MIXED_PLANTS,
    ENDLESS_MIXED_PLANTS,
    ENDLESS_MIXED_PLANTS,
    ENDLESS_SHOOTER_PLANTS,
    ENDLESS_SHOOTER_PLANTS,
    ENDLESS_AMBUSH_PLANTS,
};
} // namespace

void IZombie::InitLevel() {
  mChallenge->mChallengeScore = 0;
  AddBrains();

  if (mApp->HasTrait(GameModeTraits::ENDLESS)) {
    PlaceEndlessPlants();
  } else {
    int const aPuzzle = static_cast<int>(mApp->mGameMode) - static_cast<int>(GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_1);
    bool const aIsPuzzle = aPuzzle >= 0 && aPuzzle < static_cast<int>(PUZZLE_LAYOUTS.size());
    TOD_ASSERT(aIsPuzzle);
    if (aIsPuzzle) {
      for (const IZombieSquarePlant &aPlant : PUZZLE_LAYOUTS[aPuzzle].mSquarePlants) {
        PlacePlantInSquare(aPlant.mSeedType, aPlant.mGridX, aPlant.mGridY);
      }
      for (const IZombieRandomPlants &aPlants : PUZZLE_LAYOUTS[aPuzzle].mRandomPlants) {
        PlacePlants(aPlants.mSeedType, aPlants.mCount, aPlants.mGridY);
      }
    }
  }

  mBoard->mCompletion.mBonusLawnMowersRemaining = 0;
}

void IZombie::AddBrains() {
  for (int aRow = 0; aRow < I_ZOMBIE_WINNING_SCORE; aRow++) {
    GridItem *aBrain = mBoard->mGridItems.DataArrayAlloc();
    if (aBrain == nullptr) {
      break;
    }

    aBrain->mGridItemType = GridItemType::GRIDITEM_IZOMBIE_BRAIN;
    aBrain->mGridX = 0;
    aBrain->mGridY = aRow;
    aBrain->mRenderOrder = Board::MakeRenderOrder(RenderLayer::RENDER_LAYER_PLANT, aRow, 0);
    aBrain->mGridItemCounter = 70;
    aBrain->mPosX = mBoard->mGrid.GridToPixelX(0, aRow) - 40;
    aBrain->mPosY = mBoard->mGrid.GridToPixelY(0, aRow) + 40;
  }
}

void IZombie::PlaceEndlessPlants() {
  bool const aUseSpecialFormation = RandRangeInt(0, 4) == 0 && mChallenge->mSurvivalStage >= 1;

  int aPuffshroomCount =
      RandRangeInt(ClampInt(2 + mChallenge->mSurvivalStage / 3, 2, 4), ClampInt(3 + mChallenge->mSurvivalStage / 2, 2, 6));
  if (mChallenge->mSurvivalStage == 0) {
    aPuffshroomCount = 0;
  } else if (mChallenge->mSurvivalStage == 1) {
    aPuffshroomCount = 1;
  } else if (mChallenge->mSurvivalStage >= 10) {
    aPuffshroomCount =
        RandRangeInt(ClampInt(2 + mChallenge->mSurvivalStage / 3, 2, 5), ClampInt(3 + mChallenge->mSurvivalStage / 2, 2, 7));
  }
  int const aSunflowerCount = 8 - aPuffshroomCount;
  PlacePlants(SeedType::Of<Plants::Sunflower>(), aSunflowerCount);
  PlacePlants(SeedType::Of<Plants::PuffShroom>(), aPuffshroomCount);

  std::span<const IZombieRandomPlants> const aFormation =
      aUseSpecialFormation ? ENDLESS_SPECIAL_FORMATIONS[RandRangeInt(0, 4)] : ENDLESS_FORMATIONS[RandRangeInt(0, 5)];
  for (const IZombieRandomPlants &aPlants : aFormation) {
    PlacePlants(aPlants.mSeedType, aPlants.mCount, aPlants.mGridY);
  }
}

void IZombie::StartLevel() {
  mBoard->mTutorial.DisplayAdvice("[ADVICE_I_ZOMBIE_EAT_ALL_BRAINS]", MessageStyle::MESSAGE_STYLE_HINT_FAST, AdviceType::ADVICE_I_ZOMBIE_EAT_ALL_BRAINS);
}

void IZombie::Update() {
  int const aSunMoney = mBoard->mBank.mSunMoney + mBoard->mBank.CountSunBeingCollected();

  for (Zombie *aZombie : mBoard->Zombies()) {
    if (!aZombie->IsDeadOrDying() && aZombie->mZombiePhase != ZombiePhase::PHASE_POLEVAULTER_IN_VAULT && !aZombie->mIsEating &&
        aZombie->mJustGotShotCounter < -500) {
      aZombie->PickRandomSpeed();
    }
  }

  bool anActive = false;
  for (Plant const *aPlant : mBoard->Plants()) {
    PlantState const aState = aPlant->mState;
    if (aState == PlantState::STATE_SQUASH_FALLING || aState == PlantState::STATE_SQUASH_DONE_FALLING || aState == PlantState::STATE_CHOMPER_BITING ||
        aState == PlantState::STATE_CHOMPER_BITING_GOT_ONE) {
      anActive = true;
    }
  }
  for (TodParticleSystem const *aParticle : mBoard->Particles()) {
    if (aParticle->mEffectType == ParticleEffect::PARTICLE_POTATO_MINE) {
      anActive = true;
    }
  }

  if (mBoard->mZombies.GetSize() == 0 && aSunMoney < 50 && !mBoard->mCompletion.HasLevelAwardDropped() && !anActive) {
    for (Coin *aCoin : mBoard->Coins()) {
      if (aCoin->IsMoney()) {
        aCoin->Die();
      }
    }

    mBoard->mCompletion.ZombiesWon(nullptr);
  }
}

void IZombie::SetPlantFilterEffect(Plant *thePlant, FilterEffect theFilterEffect) {
  Reanimation *aBodyReanim = mApp->ReanimationTryToGet(thePlant->mBodyReanimID);
  Reanimation *aHeadReanim = mApp->ReanimationTryToGet(thePlant->mHeadReanimID);
  Reanimation *aHeadReanim2 = mApp->ReanimationTryToGet(thePlant->mHeadReanimID2);
  Reanimation *aHeadReanim3 = mApp->ReanimationTryToGet(thePlant->mHeadReanimID3);
  if (aBodyReanim) {
    aBodyReanim->mFilterEffect = theFilterEffect;
  }
  if (aHeadReanim) {
    aHeadReanim->mFilterEffect = theFilterEffect;
  }
  if (aHeadReanim2) {
    aHeadReanim2->mFilterEffect = theFilterEffect;
  }
  if (aHeadReanim3) {
    aHeadReanim3->mFilterEffect = theFilterEffect;
  }
}

void IZombie::DrawPlant(Graphics *g, Plant *thePlant) {
  Reanimation *aReanim = mApp->ReanimationTryToGet(thePlant->mBodyReanimID);
  if (aReanim) {
    SetPlantFilterEffect(thePlant, FilterEffect::FILTER_EFFECT_WHITE);
    g->SetColorizeImages(true);

    float const aOffsetX = g->mTransX;
    float const aOffsetY = g->mTransY;
    g->mTransX = aOffsetX + 4;
    g->mTransY = aOffsetY + 4;
    g->SetColor(Color(122, 86, 58));
    aReanim->DrawRenderGroup(g, 0);

    g->mTransX = aOffsetX + 2;
    g->mTransY = aOffsetY + 2;
    g->SetColor(Color(171, 135, 107));
    aReanim->DrawRenderGroup(g, 0);

    g->mTransX = aOffsetX - 2;
    g->mTransY = aOffsetY - 2;
    g->SetColor(Color(171, 135, 107));
    aReanim->DrawRenderGroup(g, 0);

    g->mTransX = aOffsetX;
    g->mTransY = aOffsetY;
    g->SetColor(Color(255, 201, 160));
    SetPlantFilterEffect(thePlant, FilterEffect::FILTER_EFFECT_NONE);
    aReanim->DrawRenderGroup(g, 0);

    SetPlantFilterEffect(thePlant, FilterEffect::FILTER_EFFECT_NONE);
    g->SetDrawMode(Graphics::DRAWMODE_NORMAL);
    g->SetColorizeImages(false);
  }
}

GridItem *IZombie::GetBrainTarget(Zombie *theZombie) {
  if (theZombie->Is<Zombies::Bungee>() || theZombie->IsWalkingBackwards()) {
    return nullptr;
  }

  Rect aZombieRect = theZombie->GetZombieAttackRect();
  if (theZombie->mZombiePhase == ZombiePhase::PHASE_POLEVAULTER_PRE_VAULT) {
    aZombieRect = Rect(50 + theZombie->mX, 0, 20, 115);
  }
  if (theZombie->Is<Zombies::Balloon>()) {
    aZombieRect.mX += 25;
  }

  if (aZombieRect.mX > 20) {
    return nullptr;
  }

  GridItem *aBrain = mBoard->mGrid.GetGridItemAt(GridItemType::GRIDITEM_IZOMBIE_BRAIN, 0, theZombie->mRow);
  return (aBrain && aBrain->mGridItemState != GridItemState::GRIDITEM_STATE_BRAIN_SQUISHED) ? aBrain : nullptr;
}

void IZombie::ScoreBrain(GridItem *theBrain) {
  mChallenge->mChallengeScore++;
  mBoard->mWaves.mProgressMeterWidth = TodAnimateCurve(0, I_ZOMBIE_WINNING_SCORE, mChallenge->mChallengeScore, 0,
                                                       PROGRESS_METER_COUNTER, TodCurves::CURVE_LINEAR);

  if (mChallenge->mChallengeScore == I_ZOMBIE_WINNING_SCORE) {
    if (LawnApp::IsEndlessIZombie(mApp->mGameMode)) {
      mChallenge->PuzzlePhaseComplete(0, theBrain->mGridY);
    } else {
      mChallenge->SpawnLevelAward(0, theBrain->mGridY);
    }
  }

  if (mChallenge->mChallengeScore != I_ZOMBIE_WINNING_SCORE || !mChallenge->PuzzleIsAwardStage()) {
    mBoard->mBank.DropLootPiece(static_cast<int>(theBrain->mPosX + 40), static_cast<int>(theBrain->mPosY - 50), 12);
  }
}

bool IZombie::EatBrain(Zombie *theZombie) {
  GridItem *aBrain = GetBrainTarget(theZombie);
  if (aBrain == nullptr) {
    return false;
  }

  theZombie->StartEating();
  aBrain->mGridItemCounter--;
  if (aBrain->mGridItemCounter <= 0) {
    mApp->PlaySample(Sexy::SOUND_GULP);
    aBrain->GridItemDie();
    ScoreBrain(aBrain);
  }
  return true;
}

void IZombie::PlantDropRemainingSun(Plant *thePlant) {
  if (int const aSunHealthStep = thePlant->GetIZombieSunHealthStep(); aSunHealthStep > 0) {
    int const aSunCount = thePlant->mPlantHealth / aSunHealthStep + 1;
    for (int i = 0; i < aSunCount; i++) {
      mBoard->AddCoin(thePlant->mX + 5 * i, thePlant->mY, CoinType::Of<Coins::Sun>(), CoinMotion::COIN_MOTION_FROM_PLANT);
    }
  }
}

void IZombie::SquishBrain(GridItem *theBrain) {
  theBrain->mRenderOrder = Board::MakeRenderOrder(RenderLayer::RENDER_LAYER_GRAVE_STONE, theBrain->mGridY, 0);
  theBrain->mGridItemState = GridItemState::GRIDITEM_STATE_BRAIN_SQUISHED;
  theBrain->mGridItemCounter = 500;
  theBrain->mApp->PlayFoley(FoleyType::FOLEY_SQUISH);
  ScoreBrain(theBrain);
}

void IZombie::DrawBackdrop(Graphics *g) {
  g->DrawImage(Sexy::IMAGE_WALLNUT_BOWLINGSTRIPE, 32 + mApp->GetLevelDefinition().mIZombiePlantColumns * 80, 73);
}

PlantingReason IZombie::CanPlantAt(int theGridX, int /*theGridY*/, SeedType theSeedType) {
  int const aLimit = mApp->GetLevelDefinition().mIZombiePlantColumns;
  if (theSeedType == SeedType::Of<Packets::ZombiePacket<Zombies::Bungee>>()) {
    return theGridX < aLimit ? PlantingReason::PLANTING_OK : PlantingReason::PLANTING_NOT_HERE;
  }
  if (theSeedType && theSeedType->mZombieType) {
    return theGridX >= aLimit ? PlantingReason::PLANTING_OK : PlantingReason::PLANTING_NOT_HERE;
  }
  return PlantingReason::PLANTING_OK;
}

std::string IZombie::GetProgressText() {
  return std::format("{} / {} {}", mChallenge->mChallengeScore, I_ZOMBIE_WINNING_SCORE, TodStringTranslate("[BRAINS]"));
}

std::string IZombie::GetGameOverMessage() {
  if (mApp->HasTrait(GameModeTraits::ENDLESS)) {
    return TodReplaceNumberString("[ENDLESS_PUZZLE_DEATH_MESSAGE]", "{STREAK}", mChallenge->mSurvivalStage);
  }

  return "[I_ZOMBIE_DEATH_MESSAGE]";
}

void IZombie::StartNextStage() {
  if (!mApp->HasTrait(GameModeTraits::ENDLESS)) {
    Minigame::StartNextStage();
    return;
  }

  mChallenge->PuzzleNextStageClear();
  InitLevel();
}
