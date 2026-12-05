#include "Gameplay/Minigames/ScaryPotter.hpp"

#include <algorithm>
#include <array>
#include <span>
#include <string>

#include "Common/ConstEnums.hpp"
#include "Common/LawnCommon.hpp"
#include "Common/Resources.hpp"
#include "Gameplay/Board.hpp"
#include "Gameplay/Challenge.hpp"
#include "Gameplay/Cutscene.hpp"
#include "Gameplay/GameModes.hpp"
#include "Gameplay/LawnGridSize.hpp"
#include "Gameplay/MessageWidget.hpp"
#include "Gameplay/ZenGarden.hpp"
#include "LawnApp.hpp"
#include "Objects/Coin.hpp"
#include "Objects/CoinType.hpp"
#include "Objects/Coins/UsableSeedPacket.hpp"
#include "Objects/GridItem.hpp"
#include "Objects/LawnMower.hpp"
#include "Objects/Plant.hpp"
#include "Objects/PlantType.hpp"
#include "Objects/Projectile.hpp"
#include "Objects/ZombieType.hpp"
#include "Objects/Zombies/AllZombies.hpp"
#include "SexyAppFramework/Common.hpp"
#include "System/Achievements.hpp"
#include "System/Music.hpp"
#include "TodLib/Reanimator.hpp"
#include "TodLib/TodCommon.hpp"
#include "TodLib/TodDebug.hpp"
#include "TodLib/TodFoley.hpp"
#include "Widget/GameButton.hpp"
#include "Widget/StoreScreen.hpp"

using namespace Sexy;

void ScaryPotter::PlacePot(ScaryPotType theScaryPotType, ZombieType theZombieType, SeedType theSeedType,
                           int theCount, std::span<TodWeightedGridArray> theGridArray) {
  ScaryPotType const aPotType = theScaryPotType;
  while (theCount > 0) {
    TodWeightedGridArray *aGrid = TodPickFromWeightedGridArray(theGridArray);
    if (!aGrid) {
      return;
    }

    GridItem *aScaryPot = mBoard->mGridItems.DataArrayAlloc();
    if (aScaryPot == nullptr) {
      return;
    }

    aScaryPot->mGridItemType = GridItemType::GRIDITEM_SCARY_POT;
    aScaryPot->mGridItemState = GridItemState::GRIDITEM_STATE_SCARY_POT_QUESTION;
    aScaryPot->mGridX = aGrid->mX;
    aScaryPot->mGridY = aGrid->mY;
    aGrid->mWeight = 0;
    aScaryPot->mRenderOrder = Board::MakeRenderOrder(RenderLayer::RENDER_LAYER_PLANT, aGrid->mY, 0);
    aScaryPot->mZombieType = theZombieType;
    aScaryPot->mSeedType = theSeedType;
    aScaryPot->mScaryPotType = aPotType;
    if (aPotType == ScaryPotType::SCARYPOT_SUN) {
      aScaryPot->mSunCount = Rand(3) + 1;
    }
    --theCount;
  }
}

void ScaryPotter::ChangePotType(GridItemState thePotType, int theCount) {
  std::array<TodWeightedItem<GridItem *>, MAX_SCARY_POTS> aPotArray;
  int aPotCount = 0;

  for (GridItem *aGridItem : mBoard->GridItems()) {
    if ((aGridItem->mGridItemType == GridItemType::GRIDITEM_SCARY_POT) && (aPotCount < MAX_SCARY_POTS &&
                                                                           ((thePotType == GridItemState::GRIDITEM_STATE_SCARY_POT_LEAF && aGridItem->mScaryPotType == ScaryPotType::SCARYPOT_SEED) ||
                                                                            (thePotType == GridItemState::GRIDITEM_STATE_SCARY_POT_ZOMBIE && aGridItem->mZombieType == ZombieType::Of<Zombies::Gargantuar>())))) {
      aPotArray[aPotCount].mItem = aGridItem;
      aPotArray[aPotCount].mWeight = 1;
      aPotCount++;
    }
  }
  theCount = std::min(theCount, aPotCount);

  for (int i = 0; i < theCount; i++) {
    TodWeightedItem<GridItem *> *aScaryPotArray = TodPickWeighted(std::span(aPotArray).first(aPotCount));
    aScaryPotArray->mWeight = 0;
    aScaryPotArray->mItem->mGridItemState = thePotType;
  }
}

// Where the pots go and what is in them
struct ScaryPotterLayout {
  // Identical pots, placed at random
  struct PotGroup {
    ScaryPotType mPotType;
    ZombieType mZombieType;
    SeedType mSeedType;
    int mCount;
  };

  int mFirstColumn;
  int mLastColumn = MAX_GRID_SIZE_X - 1;
  std::span<const PotGroup> mPots;
  int mNumLeafPots = 0;
};

namespace {
using ScaryPots = ScaryPotterLayout::PotGroup;

constexpr ScaryPots SeedPots(SeedType theSeedType, int theCount) {
  return {ScaryPotType::SCARYPOT_SEED, ZombieType(), theSeedType, theCount};
}

constexpr ScaryPots ZombiePots(ZombieType theZombieType, int theCount) {
  return {ScaryPotType::SCARYPOT_ZOMBIE, theZombieType, SeedType(), theCount};
}

constexpr auto ADVENTURE_1_POTS = std::to_array<ScaryPots>({
    SeedPots(SeedType::Of<Plants::Peashooter>(), 5),
    SeedPots(SeedType::Of<Plants::Squash>(), 5),
    ZombiePots(ZombieType::Of<Zombies::Normal>(), 4),
    ZombiePots(ZombieType::Of<Zombies::Buckethead>(), 1),
});

constexpr auto ADVENTURE_2_POTS = std::to_array<ScaryPots>({
    SeedPots(SeedType::Of<Plants::Peashooter>(), 4),
    SeedPots(SeedType::Of<Plants::SnowPea>(), 5),
    SeedPots(SeedType::Of<Plants::Squash>(), 4),
    ZombiePots(ZombieType::Of<Zombies::Normal>(), 5),
    ZombiePots(ZombieType::Of<Zombies::Buckethead>(), 1),
    ZombiePots(ZombieType::Of<Zombies::Football>(), 1),
});

constexpr auto ADVENTURE_3_POTS = std::to_array<ScaryPots>({
    SeedPots(SeedType::Of<Plants::Peashooter>(), 5),
    SeedPots(SeedType::Of<Plants::SnowPea>(), 5),
    SeedPots(SeedType::Of<Plants::HypnoShroom>(), 5),
    ZombiePots(ZombieType::Of<Zombies::Normal>(), 6),
    ZombiePots(ZombieType::Of<Zombies::Buckethead>(), 2),
    ZombiePots(ZombieType::Of<Zombies::Dancer>(), 1),
    ZombiePots(ZombieType::Of<Zombies::JackInTheBox>(), 1),
});

constexpr auto PUZZLE_1_POTS = std::to_array<ScaryPots>({
    SeedPots(SeedType::Of<Plants::Peashooter>(), 5),
    SeedPots(SeedType::Of<Plants::SnowPea>(), 5),
    SeedPots(SeedType::Of<Plants::Squash>(), 5),
    ZombiePots(ZombieType::Of<Zombies::Normal>(), 6),
    ZombiePots(ZombieType::Of<Zombies::Buckethead>(), 3),
    ZombiePots(ZombieType::Of<Zombies::JackInTheBox>(), 1),
});

constexpr auto PUZZLE_2_POTS = std::to_array<ScaryPots>({
    SeedPots(SeedType::Of<Plants::LeftPeater>(), 7),
    SeedPots(SeedType::Of<Plants::SnowPea>(), 3),
    SeedPots(SeedType::Of<Plants::Wallnut>(), 3),
    SeedPots(SeedType::Of<Plants::PotatoMine>(), 2),
    ZombiePots(ZombieType::Of<Zombies::Normal>(), 6),
    ZombiePots(ZombieType::Of<Zombies::Buckethead>(), 3),
    ZombiePots(ZombieType::Of<Zombies::JackInTheBox>(), 1),
});

constexpr auto PUZZLE_3_POTS = std::to_array<ScaryPots>({
    SeedPots(SeedType::Of<Plants::LeftPeater>(), 6),
    SeedPots(SeedType::Of<Plants::SnowPea>(), 4),
    SeedPots(SeedType::Of<Plants::Squash>(), 2),
    SeedPots(SeedType::Of<Plants::HypnoShroom>(), 3),
    SeedPots(SeedType::Of<Plants::Wallnut>(), 3),
    ZombiePots(ZombieType::Of<Zombies::Normal>(), 8),
    ZombiePots(ZombieType::Of<Zombies::Buckethead>(), 2),
    ZombiePots(ZombieType::Of<Zombies::Dancer>(), 1),
    ZombiePots(ZombieType::Of<Zombies::JackInTheBox>(), 1),
});

constexpr auto PUZZLE_4_POTS = std::to_array<ScaryPots>({
    SeedPots(SeedType::Of<Plants::PuffShroom>(), 11),
    SeedPots(SeedType::Of<Plants::HypnoShroom>(), 4),
    SeedPots(SeedType::Of<Plants::LeftPeater>(), 4),
    ZombiePots(ZombieType::Of<Zombies::JackInTheBox>(), 8),
    ZombiePots(ZombieType::Of<Zombies::Normal>(), 7),
    ZombiePots(ZombieType::Of<Zombies::Football>(), 1),
});

constexpr auto PUZZLE_5_POTS = std::to_array<ScaryPots>({
    SeedPots(SeedType::Of<Plants::LeftPeater>(), 6),
    SeedPots(SeedType::Of<Plants::Pumpkin>(), 3),
    SeedPots(SeedType::Of<Plants::Squash>(), 4),
    SeedPots(SeedType::Of<Plants::HypnoShroom>(), 2),
    SeedPots(SeedType::Of<Plants::SnowPea>(), 2),
    SeedPots(SeedType::Of<Plants::MagnetShroom>(), 3),
    ZombiePots(ZombieType::Of<Zombies::Normal>(), 6),
    ZombiePots(ZombieType::Of<Zombies::Buckethead>(), 5),
    ZombiePots(ZombieType::Of<Zombies::JackInTheBox>(), 1),
    ZombiePots(ZombieType::Of<Zombies::Football>(), 3),
});

constexpr auto PUZZLE_6_POTS = std::to_array<ScaryPots>({
    SeedPots(SeedType::Of<Plants::LeftPeater>(), 7),
    SeedPots(SeedType::Of<Plants::Squash>(), 2),
    SeedPots(SeedType::Of<Plants::TallNut>(), 5),
    SeedPots(SeedType::Of<Plants::Threepeater>(), 2),
    SeedPots(SeedType::Of<Plants::Torchwood>(), 4),
    ZombiePots(ZombieType::Of<Zombies::Normal>(), 7),
    ZombiePots(ZombieType::Of<Zombies::PoleVaulter>(), 5),
    ZombiePots(ZombieType::Of<Zombies::Football>(), 2),
    ZombiePots(ZombieType::Of<Zombies::JackInTheBox>(), 1),
});

constexpr auto PUZZLE_7_POTS = std::to_array<ScaryPots>({
    SeedPots(SeedType::Of<Plants::Spikeweed>(), 13),
    SeedPots(SeedType::Of<Plants::Wallnut>(), 3),
    SeedPots(SeedType::Of<Plants::Squash>(), 3),
    ZombiePots(ZombieType::Of<Zombies::Normal>(), 10),
    ZombiePots(ZombieType::Of<Zombies::Buckethead>(), 1),
});

constexpr auto PUZZLE_8_POTS = std::to_array<ScaryPots>({
    SeedPots(SeedType::Of<Plants::PuffShroom>(), 7),
    SeedPots(SeedType::Of<Plants::TallNut>(), 3),
    SeedPots(SeedType::Of<Plants::Squash>(), 5),
    SeedPots(SeedType::Of<Plants::LeftPeater>(), 4),
    ZombiePots(ZombieType::Of<Zombies::JackInTheBox>(), 8),
    ZombiePots(ZombieType::Of<Zombies::Normal>(), 4),
    ZombiePots(ZombieType::Of<Zombies::Pogo>(), 4),
});

constexpr auto PUZZLE_9_POTS = std::to_array<ScaryPots>({
    SeedPots(SeedType::Of<Plants::LeftPeater>(), 6),
    SeedPots(SeedType::Of<Plants::SnowPea>(), 2),
    SeedPots(SeedType::Of<Plants::Peashooter>(), 2),
    SeedPots(SeedType::Of<Plants::Threepeater>(), 2),
    SeedPots(SeedType::Of<Plants::Squash>(), 5),
    SeedPots(SeedType::Of<Plants::PotatoMine>(), 1),
    SeedPots(SeedType::Of<Plants::Wallnut>(), 1),
    SeedPots(SeedType::Of<Plants::Plantern>(), 1),
    ZombiePots(ZombieType::Of<Zombies::Normal>(), 8),
    ZombiePots(ZombieType::Of<Zombies::Buckethead>(), 5),
    ZombiePots(ZombieType::Of<Zombies::JackInTheBox>(), 1),
    ZombiePots(ZombieType::Of<Zombies::Gargantuar>(), 1),
});

constexpr auto ENDLESS_POTS = std::to_array<ScaryPots>({
    SeedPots(SeedType::Of<Plants::LeftPeater>(), 6),
    SeedPots(SeedType::Of<Plants::SnowPea>(), 2),
    SeedPots(SeedType::Of<Plants::Peashooter>(), 1),
    SeedPots(SeedType::Of<Plants::Threepeater>(), 2),
    SeedPots(SeedType::Of<Plants::Squash>(), 5),
    SeedPots(SeedType::Of<Plants::PotatoMine>(), 1),
    SeedPots(SeedType::Of<Plants::Wallnut>(), 1),
    SeedPots(SeedType::Of<Plants::Plantern>(), 1),
    {ScaryPotType::SCARYPOT_SUN, ZombieType(), SeedType(), 1},
    ZombiePots(ZombieType::Of<Zombies::Normal>(), 8),
    ZombiePots(ZombieType::Of<Zombies::Buckethead>(), 5),
    ZombiePots(ZombieType::Of<Zombies::JackInTheBox>(), 1),
    ZombiePots(ZombieType::Of<Zombies::Gargantuar>(), 1),
});

constexpr auto ADVENTURE_LAYOUTS = std::to_array<ScaryPotterLayout>({
    {.mFirstColumn = 6, .mPots = ADVENTURE_1_POTS},
    {.mFirstColumn = 5, .mPots = ADVENTURE_2_POTS, .mNumLeafPots = 2},
    {.mFirstColumn = 4, .mPots = ADVENTURE_3_POTS, .mNumLeafPots = 3},
});

constexpr auto PUZZLE_LAYOUTS = std::to_array<ScaryPotterLayout>({
    {.mFirstColumn = 4, .mPots = PUZZLE_1_POTS, .mNumLeafPots = 2},
    {.mFirstColumn = 3, .mLastColumn = 7, .mPots = PUZZLE_2_POTS, .mNumLeafPots = 2},
    {.mFirstColumn = 3, .mPots = PUZZLE_3_POTS, .mNumLeafPots = 2},
    {.mFirstColumn = 2, .mPots = PUZZLE_4_POTS, .mNumLeafPots = 2},
    {.mFirstColumn = 2, .mPots = PUZZLE_5_POTS, .mNumLeafPots = 2},
    {.mFirstColumn = 2, .mPots = PUZZLE_6_POTS, .mNumLeafPots = 2},
    {.mFirstColumn = 3, .mPots = PUZZLE_7_POTS, .mNumLeafPots = 2},
    {.mFirstColumn = 2, .mPots = PUZZLE_8_POTS, .mNumLeafPots = 2},
    {.mFirstColumn = 2, .mPots = PUZZLE_9_POTS, .mNumLeafPots = 2},
});
} // namespace

void ScaryPotter::Populate() {
  if (mApp->IsAdventureMode() && mBoard->mLevel == 35) {
    if (mChallenge->mSurvivalStage < static_cast<int>(ADVENTURE_LAYOUTS.size())) {
      PlaceLayout(ADVENTURE_LAYOUTS[mChallenge->mSurvivalStage]);
    }
  } else if (mApp->HasTrait(GameModeTraits::ENDLESS)) {
    PlaceEndlessLayout();
  } else {
    int const aPuzzle = static_cast<int>(mApp->mGameMode) - static_cast<int>(GameMode::GAMEMODE_SCARY_POTTER_1);
    bool const aIsPuzzle = aPuzzle >= 0 && aPuzzle < static_cast<int>(PUZZLE_LAYOUTS.size());
    TOD_ASSERT(aIsPuzzle);
    if (aIsPuzzle) {
      PlaceLayout(PUZZLE_LAYOUTS[aPuzzle]);
    }
  }

  mPots = CountPots();
}

// Later stages swap plain zombies for gargantuars.
void ScaryPotter::PlaceEndlessLayout() {
  int const aNumExtraGargantuars = ClampInt(mChallenge->mSurvivalStage / 10, 0, 8);
  auto aPots = ENDLESS_POTS;
  for (ScaryPots &aPotGroup : aPots) {
    if (aPotGroup.mZombieType == ZombieType::Of<Zombies::Normal>()) {
      aPotGroup.mCount -= aNumExtraGargantuars;
    } else if (aPotGroup.mZombieType == ZombieType::Of<Zombies::Gargantuar>()) {
      aPotGroup.mCount += aNumExtraGargantuars;
    }
  }
  PlaceLayout({.mFirstColumn = 2, .mPots = aPots, .mNumLeafPots = 2});
}

void ScaryPotter::PlaceLayout(const ScaryPotterLayout &theLayout) {
  std::array<TodWeightedGridArray, MAX_SCARY_POTS> aGridArray{};
  int aGridArrayCount = 0;
  for (int aGridX = 0; aGridX < MAX_GRID_SIZE_X; aGridX++) {
    for (int aGridY = 0; aGridY < MAX_GRID_SIZE_Y - 1; aGridY++) {
      bool const aIsAllowed = aGridX >= theLayout.mFirstColumn && aGridX <= theLayout.mLastColumn;
      aGridArray[aGridArrayCount].mX = aGridX;
      aGridArray[aGridArrayCount].mY = aGridY;
      aGridArray[aGridArrayCount].mWeight = aIsAllowed ? 1 : 0;
      aGridArrayCount++;

      TOD_ASSERT(aGridArrayCount <= MAX_SCARY_POTS);
    }
  }

  for (const ScaryPots &aPots : theLayout.mPots) {
    PlacePot(aPots.mPotType, aPots.mZombieType, aPots.mSeedType, aPots.mCount,
             std::span(aGridArray).first(aGridArrayCount));
  }
  ChangePotType(GridItemState::GRIDITEM_STATE_SCARY_POT_LEAF, theLayout.mNumLeafPots);
}

void ScaryPotter::StartLevel() {
  if (mApp->IsAdventureMode()) {
    mBoard->mTutorial.DisplayAdvice("[ADVICE_USE_SHOVEL_ON_POTS]", MessageStyle::MESSAGE_STYLE_HINT_STAY, AdviceType::ADVICE_USE_SHOVEL_ON_POTS);
  }
}

bool ScaryPotter::IsCompleted() {
  for (GridItem const *aGridItem : mBoard->GridItems()) {
    if (aGridItem->mGridItemType == GridItemType::GRIDITEM_SCARY_POT) {
      return false;
    }
  }

  return !mBoard->AreEnemyZombiesOnScreen();
}

void ScaryPotter::Update() {
  if (mChallenge->mChallengeState == ChallengeState::STATECHALLENGE_SCARY_POTTER_MALLETING) {
    Reanimation *aMalletReanim = mApp->ReanimationTryToGet(mMalletReanimID);
    if (aMalletReanim == nullptr || aMalletReanim->mLoopCount > 0) {
      GridItem *aScaryPot = mBoard->mGrid.GetGridItemAt(GridItemType::GRIDITEM_SCARY_POT, mMalletGridX, mMalletGridY);
      if (aScaryPot) {
        OpenPot(aScaryPot);
      }

      mMalletGridX = 0;
      mMalletGridY = 0;
      if (aMalletReanim) {
        aMalletReanim->ReanimationDie();
      }
      mMalletReanimID = ReanimationID::REANIMATIONID_NULL;
      mChallenge->mChallengeState = ChallengeState::STATECHALLENGE_NORMAL;
    }
  }

  mChallenge->SlideInSeedBank();
}

void ScaryPotter::MalletPot(GridItem *theScaryPot) {
  mMalletGridX = theScaryPot->mGridX;
  mMalletGridY = theScaryPot->mGridY;
  int const aXPos = mBoard->mGrid.GridToPixelX(theScaryPot->mGridX, theScaryPot->mGridY);
  int const aYPos = mBoard->mGrid.GridToPixelY(theScaryPot->mGridX, theScaryPot->mGridY);
  Reanimation *aMalletReanim = mApp->AddReanimation(aXPos, aYPos, static_cast<int>(RenderLayer::RENDER_LAYER_TOP), ReanimationType::REANIM_HAMMER);
  aMalletReanim->PlayReanim("anim_open_pot", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 0, 40.0f);
  mMalletReanimID = mApp->ReanimationGetID(aMalletReanim);
  mChallenge->mChallengeState = ChallengeState::STATECHALLENGE_SCARY_POTTER_MALLETING;
  mApp->PlayFoley(FoleyType::FOLEY_SWING);
}

int ScaryPotter::CountPots() {
  int aCount = 0;
  for (GridItem const *aGridItem : mBoard->GridItems()) {
    if (aGridItem->mGridItemType == GridItemType::GRIDITEM_SCARY_POT) {
      aCount++;
    }
  }
  return aCount;
}

int ScaryPotter::CountSunInPot(const GridItem *theScaryPot) {
  return theScaryPot->mSunCount;
}

void ScaryPotter::OpenPot(GridItem *theScaryPot) {
  int const aXPos = mBoard->mGrid.GridToPixelX(theScaryPot->mGridX, theScaryPot->mGridY);
  int const aYPos = mBoard->mGrid.GridToPixelY(theScaryPot->mGridX, theScaryPot->mGridY);
  switch (theScaryPot->mScaryPotType) {
  case ScaryPotType::SCARYPOT_SEED: {
    auto *aCoin = mBoard->AddCoin<Coins::UsableSeedPacket>(aXPos + 20, aYPos, CoinMotion::COIN_MOTION_FROM_PLANT);
    if (aCoin) {
      aCoin->mUsableSeedType = theScaryPot->mSeedType;
    }
    break;
  }
  case ScaryPotType::SCARYPOT_ZOMBIE: {
    Zombie *aZombie = mBoard->AddZombieInRow(theScaryPot->mZombieType, theScaryPot->mGridY, 0);
    if (aZombie) {
      aZombie->mPosX = aXPos;
    }
    break;
  }
  case ScaryPotType::SCARYPOT_SUN: {
    int const aSunCount = CountSunInPot(theScaryPot);
    for (int i = 0; i < aSunCount; i++) {
      mBoard->AddCoin(aXPos + 15 * i, aYPos, CoinType::Of<Coins::Sun>(), CoinMotion::COIN_MOTION_FROM_PLANT);
    }
    break;
  }
  default:
    TOD_ASSERT(false);
    break;
  }

  theScaryPot->GridItemDie();

  if (mBoard->mTutorial.mHelpIndex == AdviceType::ADVICE_USE_SHOVEL_ON_POTS) {
    mBoard->mTutorial.DisplayAdvice("[ADVICE_DESTROY_POTS_TO_FINISH_LEVEL]", MessageStyle::MESSAGE_STYLE_HINT_FAST,
                                    AdviceType::ADVICE_DESTORY_POTS_TO_FINISIH_LEVEL);
  }
  if (IsCompleted()) {
    if (mApp->IsScaryPotterLevel() && !mBoard->mCompletion.IsFinalScaryPotterStage()) {
      mChallenge->PuzzlePhaseComplete(theScaryPot->mGridX, theScaryPot->mGridY);
    } else {
      mChallenge->SpawnLevelAward(theScaryPot->mGridX, theScaryPot->mGridY);
    }
  }

  mApp->PlaySample(Sexy::SOUND_BONK);
  mApp->PlayFoley(FoleyType::FOLEY_VASE_BREAKING);
  ParticleEffect anEffect = ParticleEffect::PARTICLE_VASE_SHATTER;
  if (theScaryPot->mGridItemState == GridItemState::GRIDITEM_STATE_SCARY_POT_LEAF) {
    anEffect = ParticleEffect::PARTICLE_VASE_SHATTER_LEAF;
  } else if (theScaryPot->mGridItemState == GridItemState::GRIDITEM_STATE_SCARY_POT_ZOMBIE) {
    anEffect = ParticleEffect::PARTICLE_VASE_SHATTER_ZOMBIE;
  }
  mApp->AddTodParticle(aXPos + 20, aYPos, static_cast<int>(RenderLayer::RENDER_LAYER_TOP), anEffect);
}

void ScaryPotter::JackExplode(int thePosX, int thePosY) {
  int const aGridX = mBoard->mGrid.PixelToGridX(thePosX, thePosY);
  int const aGridY = mBoard->mGrid.PixelToGridY(thePosX, thePosY);

  for (GridItem *aGridItem : mBoard->GridItems()) {
    if (aGridItem->mGridItemType == GridItemType::GRIDITEM_SCARY_POT &&
        GridInRange(aGridItem->mGridX, aGridItem->mGridY, aGridX, aGridY, 1, 1)) {
      OpenPot(aGridItem);
    }
  }
}

void ScaryPotter::AdvanceCrazyDaveDialog() {
  if (!mBoard->IsScaryPotterDaveTalking() || mApp->mCrazyDaveMessageIndex == -1) {
    return;
  }

  if (!mApp->AdvanceCrazyDaveText()) {
    mApp->CrazyDaveLeave();
    return;
  }

  if (mApp->mCrazyDaveMessageIndex == 2702 || mApp->mCrazyDaveMessageIndex == 2801) {
    Populate();
    mApp->PlayFoley(FoleyType::FOLEY_PLANT);
    mBoard->mGrid.PlaceRake();
  }
}

void ScaryPotter::InitLevel() {
  Populate();
}

bool ScaryPotter::MouseDown(int /*x*/, int /*y*/, int /*theClickCount*/, HitResult *theHitResult) {
  if (theHitResult->mObjectType != GameObjectType::OBJECT_TYPE_SCARY_POT) {
    return false;
  }

  MalletPot(static_cast<GridItem *>(theHitResult->mObject));
  return true;
}

std::string ScaryPotter::GetGameOverMessage() {
  if (mApp->HasTrait(GameModeTraits::ENDLESS)) {
    return TodReplaceNumberString("[ENDLESS_PUZZLE_DEATH_MESSAGE]", "{STREAK}", mChallenge->mSurvivalStage);
  }

  return "";
}

void ScaryPotter::StartNextStage() {
  // In adventure mode the stage is prepared while Crazy Dave talks
  if (mApp->IsAdventureMode() || mBoard->mCompletion.IsFinalScaryPotterStage()) {
    return;
  }

  mChallenge->PuzzleNextStageClear();
  Populate();
}
