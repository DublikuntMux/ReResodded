#include "Objects/Coins/Presents.hpp"

#include <array>
#include <span>

#include "Common/ConstEnums.hpp"
#include "Common/Resources.hpp"
#include "Gameplay/Board.hpp"
#include "Gameplay/GameModes.hpp"
#include "Gameplay/MessageWidget.hpp"
#include "Gameplay/ZenGarden.hpp"
#include "LawnApp.hpp"
#include "Objects/Coin.hpp"
#include "Objects/PlantType.hpp"
#include "Objects/Plants/AllPlants.hpp"
#include "Save/PlayerInfo.hpp"
#include "Save/SaveContext.hpp"
#include "SexyAppFramework/Point.hpp"
#include "TodLib/Attachment.hpp"
#include "TodLib/TodCommon.hpp"
#include "TodLib/TodDebug.hpp"

using namespace Sexy;

namespace {
constexpr auto DAY_PRESENT_SEEDS = std::to_array<SeedType>({
    SeedType::Of<Plants::Peashooter>(),
    SeedType::Of<Plants::Sunflower>(),
    SeedType::Of<Plants::CherryBomb>(),
    SeedType::Of<Plants::Wallnut>(),
    SeedType::Of<Plants::Repeater>(),
    SeedType::Of<Plants::PotatoMine>(),
    SeedType::Of<Plants::SnowPea>(),
    SeedType::Of<Plants::Chomper>(),
});
constexpr auto NIGHT_PRESENT_SEEDS = std::to_array<SeedType>({
    SeedType::Of<Plants::PuffShroom>(),
    SeedType::Of<Plants::SunShroom>(),
    SeedType::Of<Plants::FumeShroom>(),
    SeedType::Of<Plants::GraveBuster>(),
    SeedType::Of<Plants::HypnoShroom>(),
    SeedType::Of<Plants::ScaredyShroom>(),
    SeedType::Of<Plants::IceShroom>(),
    SeedType::Of<Plants::DoomShroom>(),
});
constexpr auto POOL_PRESENT_SEEDS = std::to_array<SeedType>({
    SeedType::Of<Plants::LilyPad>(),
    SeedType::Of<Plants::Squash>(),
    SeedType::Of<Plants::Threepeater>(),
    SeedType::Of<Plants::TangleKelp>(),
    SeedType::Of<Plants::Jalapeno>(),
    SeedType::Of<Plants::Spikeweed>(),
    SeedType::Of<Plants::Torchwood>(),
    SeedType::Of<Plants::TallNut>(),
});
constexpr auto FOG_PRESENT_SEEDS = std::to_array<SeedType>({
    SeedType::Of<Plants::SeaShroom>(),
    SeedType::Of<Plants::Plantern>(),
    SeedType::Of<Plants::Cactus>(),
    SeedType::Of<Plants::Blover>(),
    SeedType::Of<Plants::SplitPea>(),
    SeedType::Of<Plants::Starfruit>(),
    SeedType::Of<Plants::Pumpkin>(),
    SeedType::Of<Plants::MagnetShroom>(),
});
constexpr auto ROOF_PRESENT_SEEDS = std::to_array<SeedType>({
    SeedType::Of<Plants::CabbagePult>(),
    SeedType::Of<Plants::KernelPult>(),
    SeedType::Of<Plants::CoffeeBean>(),
    SeedType::Of<Plants::Garlic>(),
    SeedType::Of<Plants::UmbrellaLeaf>(),
    SeedType::Of<Plants::MelonPult>(),
});

// Plants a present can contain on each background, empty if there is no restriction.
std::span<const SeedType> GetPresentSeedList(BackgroundType theBackground) {
  switch (theBackground) {
  case BackgroundType::BACKGROUND_1_DAY:
    return DAY_PRESENT_SEEDS;
  case BackgroundType::BACKGROUND_2_NIGHT:
    return NIGHT_PRESENT_SEEDS;
  case BackgroundType::BACKGROUND_3_POOL:
    return POOL_PRESENT_SEEDS;
  case BackgroundType::BACKGROUND_4_FOG:
    return FOG_PRESENT_SEEDS;
  case BackgroundType::BACKGROUND_5_ROOF:
    return ROOF_PRESENT_SEEDS;
  default:
    return {};
  }
}
} // namespace

namespace Coins {
void PlantPresent::Setup() {
  mPottedPlantSpec.InitializePottedPlant(PickPresentSeedType());
}

SeedType PlantPresent::PickPresentSeedType() {
  TOD_ASSERT(mBoard);

  if (mApp->HasTrait(GameModeTraits::ENDLESS)) {
    return ZenGarden::PickRandomSeedType();
  }

  std::span<const SeedType> const aSeedList = GetPresentSeedList(mBoard->mScenery.mBackground);
  return aSeedList.empty() ? ZenGarden::PickRandomSeedType() : TodPickFromArray(aSeedList);
}

void PlantPresent::UpdateCollected() {
  mDisappearCounter++;
  if (mDisappearCounter >= 200) {
    StartFade();
  }
}

void PlantPresent::DrawContent(Graphics *g) {
  if (mIsBeingCollected) {
    mApp->mZenGarden->DrawPottedPlantIcon(g, mPosX + 10.0f, mPosY - 20.0f, &mPottedPlantSpec);
  } else {
    DrawCoinImage(g);
  }
}

void PlantPresent::OnCollect() {
  TOD_ASSERT(mBoard);

  if (mApp->mZenGarden->IsZenGardenFull(false)) {
    mBoard->mTutorial.DisplayAdvice("[DIALOG_ZEN_GARDEN_FULL]", MessageStyle::MESSAGE_STYLE_HINT_FAST,
                                    AdviceType::ADVICE_NONE);
  } else {
    mBoard->mStats.mPottedPlantsCollected++;
    mBoard->mTutorial.DisplayAdvice("[ADVICE_FOUND_PLANT]", MessageStyle::MESSAGE_STYLE_HINT_FAST,
                                    AdviceType::ADVICE_NONE);
    AddPickupParticle(ParticleEffect::PARTICLE_PRESENT_PICKUP);
    mApp->mZenGarden->AddPottedPlant(&mPottedPlantSpec);
  }

  mDisappearCounter = 0;
  mFadeCount = 0;
  FinishEndlessAward();
}

void PlantPresent::Sync(SaveContext &theContext) {
  Coin::Sync(theContext);
  SYNC(mPottedPlantSpec);
}

constinit const CoinDefinition PresentPlant::DEFINITION = {
    .mSizeImage = &IMAGE_PRESENT,
    .mDrawImage = &IMAGE_PRESENT,
    .mDrawOffsetY = -20.0f,
    .mDisappearTime = 1500,
    .mClickOffsetY = -20,
    .mGlowX = -50.0f,
    .mGlowY = -64.0f,
    .mChimesOnLaunch = true,
    .mCollectFoley = FoleyType::FOLEY_PRIZE,
};

bool PresentPlant::CanAutoCollectAfterLevelAward() const {
  return true;
}

constinit const CoinDefinition AwardPresent::DEFINITION = {
    .mSizeImage = &IMAGE_PRESENT,
    .mDrawImage = &IMAGE_PRESENT,
    .mDrawOffsetY = -20.0f,
    .mLevelAward = true,
    .mClickOffsetY = -20,
    .mArrowY = -20.0f,
    .mGlowX = -50.0f,
    .mGlowY = -64.0f,
    .mGlowOnlyWhenCollected = true,
    .mChimesOnLaunch = true,
    .mCollectFoley = FoleyType::FOLEY_PRIZE,
};

void ChocolateCoin::OnCollect() {
  TOD_ASSERT(mBoard);

  mBoard->mStats.mChocolateCollected++;
  AddPickupParticle(ParticleEffect::PARTICLE_PRESENT_PICKUP);

  auto &aNumChocolates = mApp->mPlayerInfo->mPurchases[static_cast<int>(StoreItem::STORE_ITEM_CHOCOLATE)];
  if (aNumChocolates < PURCHASE_COUNT_OFFSET) {
    mBoard->mTutorial.DisplayAdvice("[ADVICE_FOUND_CHOCOLATE]", MessageStyle::MESSAGE_STYLE_HINT_TALL_FAST,
                                    AdviceType::ADVICE_NONE);
    aNumChocolates = PURCHASE_COUNT_OFFSET + 1;
  } else {
    aNumChocolates++;
  }

  mDisappearCounter = 0;
  StartFade();
  FinishEndlessAward();
}

constinit const CoinDefinition Chocolate::DEFINITION = {
    .mSizeImage = &IMAGE_CHOCOLATE,
    .mDrawImage = &IMAGE_CHOCOLATE,
    .mAboveUI = true,
    .mDisappearTime = 1500,
    .mGlowX = -56.0f,
    .mGlowY = -50.0f,
    .mChimesOnLaunch = true,
    .mCollectFoley = FoleyType::FOLEY_PRIZE,
};

bool Chocolate::CanAutoCollectAfterLevelAward() const {
  return true;
}

constinit const CoinDefinition AwardChocolate::DEFINITION = {
    .mSizeImage = &IMAGE_CHOCOLATE,
    .mDrawImage = &IMAGE_CHOCOLATE,
    .mAboveUI = true,
    .mLevelAward = true,
    .mGlowX = -56.0f,
    .mGlowY = -50.0f,
    .mChimesOnLaunch = true,
    .mCollectFoley = FoleyType::FOLEY_PRIZE,
};

bool UnlockPresent::IsPresentWithAdvice() const {
  return true;
}

bool UnlockPresent::CoinGetsBouncyArrow() {
  return true;
}

bool UnlockPresent::CanDisappear() const {
  return false;
}

bool UnlockPresent::CanAutoCollectAfterLevelAward() const {
  return true;
}

void UnlockPresent::UpdateCollected() {
  FlyTowards(Point(35, 487));
  UpdateUnlockAdvice();
}

void UnlockPresent::UpdateUnlockAdvice() {
  if (mCollectionDistance >= 15.0f) {
    return;
  }

  if (mBoard->mTutorial.mHelpDisplayed[static_cast<int>(AdviceType::ADVICE_UNLOCKED_MODE)]) {
    if (mBoard->mTutorial.mHelpIndex != AdviceType::ADVICE_UNLOCKED_MODE || !mBoard->mTutorial.mAdvice->IsBeingDisplayed()) {
      Die();
    }
    return;
  }

  if (const char *aAdvice = GetUnlockAdvice()) {
    mBoard->mTutorial.DisplayAdvice(aAdvice, MessageStyle::MESSAGE_STYLE_HINT_TALL_UNLOCKMESSAGE,
                                    AdviceType::ADVICE_UNLOCKED_MODE);
  }
}

void UnlockPresent::DrawContent(Graphics *g) {
  if (!mIsBeingCollected) {
    DrawCoinImage(g);
    return;
  }

  if (IMAGE_PRESENTOPEN == nullptr) {
    return;
  }

  const CoinDefinition &aArt = GetDefinition();
  float const aDrawScale = mScale * aArt.mDrawScale;
  g->SetColorizeImages(true);
  TodDrawImageCelCenterScaledF(g, IMAGE_PRESENTOPEN, mPosX - 10.0f, mPosY - 10.0f, aArt.mDrawCelCol, 0, aDrawScale,
                               aDrawScale);
  g->SetColorizeImages(false);
}

void UnlockPresent::OnCollect() {
  TOD_ASSERT(mBoard);

  AddPickupParticle(ParticleEffect::PARTICLE_PRESENT_PICKUP);

  mDisappearCounter = 0;
  mFadeCount = 0;

  AttachmentDetachCrossFadeParticleType(mAttachmentID, ParticleEffect::PARTICLE_AWARD_PICKUP_ARROW, nullptr);
  UnlockMode();
}

const char *UnlockPresent::GetUnlockAdvice() const {
  return nullptr;
}

constinit const CoinDefinition PresentMinigames::DEFINITION = {
    .mSizeImage = &IMAGE_PRESENT,
    .mDrawImage = &IMAGE_PRESENT,
    .mDrawOffsetY = -20.0f,
    .mAboveUI = true,
    .mClickOffsetY = -20,
    .mArrowY = -20.0f,
    .mChimesOnLaunch = true,
    .mCollectFoley = FoleyType::FOLEY_PRIZE,
};

void PresentMinigames::UnlockMode() {
  mApp->mPlayerInfo->mHasUnlockedMinigames = true;
}

const char *PresentMinigames::GetUnlockAdvice() const {
  return "[UNLOCKED_MINIGAMES]";
}

constinit const CoinDefinition PresentPuzzleMode::DEFINITION = {
    .mSizeImage = &IMAGE_PRESENT,
    .mDrawImage = &IMAGE_PRESENT,
    .mDrawOffsetY = -20.0f,
    .mAboveUI = true,
    .mClickOffsetY = -20,
    .mArrowY = -20.0f,
    .mChimesOnLaunch = true,
    .mCollectFoley = FoleyType::FOLEY_PRIZE,
};

void PresentPuzzleMode::UnlockMode() {
  mApp->mPlayerInfo->mHasUnlockedPuzzleMode = true;
}

const char *PresentPuzzleMode::GetUnlockAdvice() const {
  return "[UNLOCKED_PUZZLE_MODE]";
}

constinit const CoinDefinition PresentSurvivalMode::DEFINITION = {
    .mSizeImage = &IMAGE_PRESENT,
    .mDrawImage = &IMAGE_PRESENT,
    .mDrawOffsetY = -20.0f,
    .mAboveUI = true,
    .mClickOffsetY = -20,
    .mArrowY = -20.0f,
    .mChimesOnLaunch = true,
    .mCollectFoley = FoleyType::FOLEY_PRIZE,
};

void PresentSurvivalMode::UnlockMode() {
  mApp->mPlayerInfo->mHasUnlockedSurvivalMode = true;
}
} // namespace Coins
