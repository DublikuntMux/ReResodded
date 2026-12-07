#include "Objects/Coins/Awards.hpp"

#include <algorithm>
#include <variant>

#include "Common/ConstEnums.hpp"
#include "Common/GameConstants.hpp"
#include "Common/ObjectType.hpp"
#include "Common/Resources.hpp"
#include "Gameplay/AdventureLevels.hpp"
#include "Gameplay/Board.hpp"
#include "LawnApp.hpp"
#include "Objects/Coin.hpp"
#include "Objects/CoinType.hpp"
#include "Objects/PlantType.hpp"
#include "Objects/SeedPacket.hpp"
#include "TodLib/Attachment.hpp"
#include "TodLib/TodCommon.hpp"
#include "TodLib/TodDebug.hpp"
#include "TodLib/TodParticle.hpp"

using namespace Sexy;

namespace Coins {
bool Award::IsOfClass(ClassId theClass) const {
  return theClass == GetClassId<Award>() || Coin::IsOfClass(theClass);
}

void Award::UpdateCollected() {
  MoveAwardToCenter();
}

void Award::MoveAwardToCenter() {
  int const aDestX = 400 - mWidth / 2;
  int const aDestY = 200 - mHeight / 2;
  mDisappearCounter++;

  mScale = TodAnimateCurveFloat(0, 400, mDisappearCounter, 1.01f, 2.0f, TodCurves::CURVE_EASE_IN_OUT);
  mPosX = TodAnimateCurveFloat(0, 350, mDisappearCounter, mCollectX, aDestX, TodCurves::CURVE_EASE_OUT);
  mPosY = TodAnimateCurveFloat(0, 350, mDisappearCounter, mCollectY, aDestY, TodCurves::CURVE_EASE_OUT);
}

void Award::OnCollect() {
  PayOut();
  AddPickupParticle(ParticleEffect::PARTICLE_STARBURST);

  TOD_ASSERT(mBoard);

  mBoard->mCompletion.FadeOutLevel();
  AttachmentDetachCrossFadeParticleType(mAttachmentID, ParticleEffect::PARTICLE_SEED_PACKET, nullptr);
  AttachmentDetachCrossFadeParticleType(mAttachmentID, ParticleEffect::PARTICLE_AWARD_PICKUP_ARROW, nullptr);
  AttachmentDetachCrossFadeParticleType(mAttachmentID, ParticleEffect::PARTICLE_COIN_PICKUP_ARROW, nullptr);

  OnAwardCollected();

  mDisappearCounter = 0;
}

void Award::OnAwardCollected() {
  if (!IsEndlessAward()) {
    float const aParticleOffsetX = mWidth / 2.0f;
    float const aParticleOffsetY = mHeight / 2.0f;
    TodParticleSystem *aParticle = mApp->AddTodParticle(mPosX + aParticleOffsetX, mPosY + aParticleOffsetY,
                                                        mRenderOrder - 1, ParticleEffect::PARTICLE_SEED_PACKET_PICKUP);
    AttachParticle(mAttachmentID, aParticle, aParticleOffsetX, aParticleOffsetY);
  }
}

void Award::PayOut() {
  if (IsEndlessAward() || mApp->IsScaryPotterLevel()) {
    return;
  }

  if (mApp->IsAdventureMode() && mBoard->mLevel == FINAL_LEVEL) {
    FanOutCoins(CoinType::Of<Diamond>(), 3);
  } else if (const auto *anItem = std::get_if<FoundItem>(&GetAdventureLevel(mBoard->mLevel).mAward);
             mApp->IsFirstTimeAdventureMode() && anItem && anItem->mSound) {
    mApp->PlaySample(*anItem->mSound);
  } else {
    mApp->PlaySample(SOUND_SEEDLIFT);
    mApp->PlaySample(SOUND_TAP2);
  }
}

void Award::PayOutDiamond() {
  mApp->PlaySample(SOUND_DIAMOND);
  FanOutCoins(CoinType::Of<Diamond>(), 1);
}

void Award::PayOutGold() {
  mApp->PlayFoley(FoleyType::FOLEY_COIN);
  FanOutCoins(CoinType::Of<Gold>(), 5);
}

constinit const CoinDefinition FinalSeedPacket::DEFINITION = {
    .mSizeImage = &IMAGE_SEEDS,
    .mAboveUI = true,
    .mLandsHigher = true,
    .mLevelAward = true,
    .mArrowEffect = ParticleEffect::PARTICLE_SEED_PACKET,
};

SeedType FinalSeedPacket::GetFinalSeedPacketType() const {
  return mApp->IsFirstTimeAdventureMode() && mBoard ? GetAdventureLevel(mBoard->mLevel).GetAwardSeed() : SeedType();
}

void FinalSeedPacket::DrawContent(Graphics *g) {
  SeedType const aSeedType = GetFinalSeedPacketType();
  g->SetScale(mScale, mScale, 0.0f, 0.0f);
  DrawSeedPacket(g, 0.5f * (mWidth - mScale * mWidth) + mPosX, 0.5f * (mHeight - mScale * mHeight) + mPosY,
                 aSeedType, SeedType(), 0.0f, 255, true, false);
  g->SetScale(1.0f, 1.0f, 0.0f, 0.0f);
}

constinit const CoinDefinition Trophy::DEFINITION = {
    .mSizeImage = &IMAGE_TROPHY,
    .mDrawImage = &IMAGE_TROPHY_HI_RES,
    .mDrawScale = 0.5f,
    .mDrawCentered = true,
    .mAboveUI = true,
    .mLandsHigher = true,
    .mLevelAward = true,
    .mArrowX = 2.0f,
};

void Trophy::PayOut() {
  if (IsEndlessAward()) {
    return;
  }

  if (mApp->IsScaryPotterLevel()) {
    PayOutGold();
  } else if (mApp->IsAdventureMode() && mBoard->mLevel == FINAL_LEVEL) {
    FanOutCoins(CoinType::Of<Diamond>(), 3);
  } else if (const auto *anItem = std::get_if<FoundItem>(&GetAdventureLevel(mBoard->mLevel).mAward);
             mApp->IsFirstTimeAdventureMode() && anItem && anItem->mSound) {
    mApp->PlaySample(*anItem->mSound);
  } else {
    PayOutDiamond();
  }
}

constinit const CoinDefinition Shovel::DEFINITION = {
    .mSizeImage = &IMAGE_SHOVEL,
    .mDrawImage = &IMAGE_SHOVEL_HI_RES,
    .mDrawOffsetX = -20.0f,
    .mDrawOffsetY = -20.0f,
    .mDrawScale = 0.5f,
    .mAboveUI = true,
    .mLandsHigher = true,
    .mLevelAward = true,
};

constinit const CoinDefinition Almanac::DEFINITION = {
    .mSizeImage = &IMAGE_ALMANAC,
    .mDrawImage = &IMAGE_ALMANAC,
    .mAboveUI = true,
    .mLandsHigher = true,
    .mLevelAward = true,
};

constinit const CoinDefinition CarKeys::DEFINITION = {
    .mSizeImage = &IMAGE_CARKEYS,
    .mDrawImage = &IMAGE_CARKEYS,
    .mAboveUI = true,
    .mLandsHigher = true,
    .mLevelAward = true,
};

constinit const CoinDefinition Vase::DEFINITION = {
    .mSizeImage = &IMAGE_SCARY_POT,
    .mDrawImage = &IMAGE_SCARY_POT,
    .mAboveUI = true,
    .mLandsHigher = true,
    .mLevelAward = true,
};

constinit const CoinDefinition WateringCan::DEFINITION = {
    .mSizeImage = &IMAGE_WATERINGCAN,
    .mDrawImage = &IMAGE_WATERINGCAN,
    .mAboveUI = true,
    .mLandsHigher = true,
    .mLevelAward = true,
};

constinit const CoinDefinition Taco::DEFINITION = {
    .mSizeImage = &IMAGE_TACO,
    .mDrawImage = &IMAGE_TACO,
    .mAboveUI = true,
    .mLandsHigher = true,
    .mLevelAward = true,
};

constinit const CoinDefinition Note::DEFINITION = {
    .mSizeImage = &IMAGE_ZOMBIE_NOTE_SMALL,
    .mDrawImage = &IMAGE_ZOMBIE_NOTE_SMALL,
    .mAboveUI = true,
    .mLandsHigher = true,
    .mLevelAward = true,
};

bool Note::CanFade() const {
  return true;
}

void Note::OnAwardCollected() {
  AddPickupParticle(ParticleEffect::PARTICLE_PRESENT_PICKUP);
  StartFade();
}

constinit const CoinDefinition AwardMoneyBag::DEFINITION = {
    .mSizeImage = &IMAGE_MONEYBAG,
    .mDrawImage = &IMAGE_MONEYBAG_HI_RES,
    .mDrawScale = 0.5f,
    .mDrawCentered = true,
    .mAboveUI = true,
    .mLevelAward = true,
    .mArrowX = 2.0f,
    .mArrowY = -2.0f,
};

void AwardMoneyBag::PayOut() {
  if (IsEndlessAward()) {
    PayOutGold();
    StartFade();
    return;
  }
  if (mApp->IsScaryPotterLevel()) {
    PayOutGold();
    return;
  }
  if (mApp->IsAdventureMode() && mBoard->mLevel == FINAL_LEVEL) {
    FanOutCoins(CoinType::Of<Diamond>(), 3);
  } else if (const auto *anItem = std::get_if<FoundItem>(&GetAdventureLevel(mBoard->mLevel).mAward);
             mApp->IsFirstTimeAdventureMode() && anItem && anItem->mSound) {
    mApp->PlaySample(*anItem->mSound);
  } else {
    PayOutGold();
  }
}

constinit const CoinDefinition AwardBagDiamond::DEFINITION = {
    .mSizeImage = &IMAGE_MONEYBAG,
    .mDrawImage = &IMAGE_MONEYBAG_HI_RES,
    .mDrawScale = 0.5f,
    .mDrawCentered = true,
    .mAboveUI = true,
    .mLevelAward = true,
    .mArrowX = 2.0f,
    .mArrowY = -2.0f,
};

void AwardBagDiamond::PayOut() {
  if (IsEndlessAward()) {
    PayOutDiamond();
    StartFade();
  } else {
    Award::PayOut();
  }
}

void SunflowerTrophy::SetupCoinToss() {
  Coin::SetupCoinToss();
  mPosY -= 100.0f;
  mGroundY = static_cast<int>(mPosY + 45.0f);
  mGroundY = std::min(mGroundY, 400);
}

constinit const CoinDefinition AwardSilverSunflower::DEFINITION = {
    .mSizeImage = &IMAGE_SUNFLOWER_TROPHY,
    .mDrawImage = &IMAGE_SUNFLOWER_TROPHY,
    .mDrawOffsetX = -5.0f,
    .mDrawScale = 0.6f,
    .mAboveUI = true,
    .mLevelAward = true,
    .mBossDropY = 130.0f,
    .mArrowX = -6.0f,
    .mArrowY = -40.0f,
};

constinit const CoinDefinition AwardGoldSunflower::DEFINITION = {
    .mSizeImage = &IMAGE_SUNFLOWER_TROPHY,
    .mDrawImage = &IMAGE_SUNFLOWER_TROPHY,
    .mDrawOffsetX = -5.0f,
    .mDrawScale = 0.6f,
    .mDrawCelCol = 1,
    .mAboveUI = true,
    .mLevelAward = true,
    .mArrowX = -6.0f,
    .mArrowY = -40.0f,
};

void AwardGoldSunflower::PayOut() {
  if (IsEndlessAward() || mApp->IsScaryPotterLevel()) {
    return;
  }

  if (mApp->IsAdventureMode() && mBoard->mLevel == FINAL_LEVEL) {
    FanOutCoins(CoinType::Of<Diamond>(), 3);
  } else {
    FanOutCoins(CoinType::Of<Diamond>(), 5);
  }
}
} // namespace Coins
