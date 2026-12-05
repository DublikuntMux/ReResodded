#include "Objects/Coins/UsableSeedPacket.hpp"

#include <algorithm>

#include "Common/ConstEnums.hpp"
#include "Common/Resources.hpp"
#include "Gameplay/Board.hpp"
#include "Gameplay/CursorObject.hpp"
#include "LawnApp.hpp"
#include "Objects/Coin.hpp"
#include "Objects/PlantType.hpp"
#include "Objects/SeedPacket.hpp"
#include "Save/SaveContext.hpp"
#include "TodLib/TodDebug.hpp"

using namespace Sexy;

namespace Coins {
constinit const CoinDefinition UsableSeedPacket::DEFINITION = {
    .mSizeImage = &IMAGE_SEEDS,
    .mLandsHigher = true,
    .mCollectSample = &SOUND_SEEDLIFT,
};

void UsableSeedPacket::SetupSizeAndRenderOrder() {
  Coin::SetupSizeAndRenderOrder();
  mRenderOrder = Board::MakeRenderOrder(RenderLayer::RENDER_LAYER_FOG, 0, 2);
}

void UsableSeedPacket::UpdateCollected() {
  mDisappearCounter++;
}

void UsableSeedPacket::DrawContent(Graphics *g) {
  int aGrayness = 255;
  if (mIsBeingCollected) {
    aGrayness = 128;
  } else {
    int const aDisappearTime = GetDisappearTime();
    if (mDisappearCounter > aDisappearTime - 300 && mDisappearCounter % 60 < 30) {
      aGrayness = 192;
    }
  }

  g->SetColorizeImages(true);
  DrawSeedPacket(g, static_cast<int>(mPosX), static_cast<int>(mPosY), mUsableSeedType, SeedType(), 0.0f, aGrayness, false, false);
  g->SetColorizeImages(false);
}

void UsableSeedPacket::OnCollect() {
  TOD_ASSERT(mBoard);

  mBoard->mTools.mCursorObject->mType = mUsableSeedType;
  mBoard->mTools.mCursorObject->mCursorType = CursorType::CURSOR_TYPE_PLANT_FROM_USABLE_COIN;
  mBoard->mTools.mCursorObject->mCoinID = mBoard->mCoins.GetId(this);

  mGroundY = static_cast<int>(mPosY);
  mFadeCount = 0;
}

void UsableSeedPacket::DroppedUsableSeed() {
  mIsBeingCollected = false;

  if (mTimesDropped == 0) {
    mDisappearCounter = std::min(mDisappearCounter, 1200);
  }

  mTimesDropped++;
}

bool UsableSeedPacket::CanBeClicked() const {
  if (!Coin::CanBeClicked()) {
    return false;
  }

  if (mBoard && mBoard->mTools.mCursorObject->mCursorType != CursorType::CURSOR_TYPE_NORMAL && !mApp->IsWhackAZombieLevel()) {
    return false;
  }

  return true;
}

int UsableSeedPacket::GetDisappearTime() const {
  if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_ZEN_GARDEN) {
    return 6000;
  }

  if (mApp->IsScaryPotterLevel() || mApp->IsSlotMachineLevel()) {
    return 1500;
  }

  return Coin::GetDisappearTime();
}

void UsableSeedPacket::Sync(SaveContext &theContext) {
  Coin::Sync(theContext);
  SYNC(mUsableSeedType);
  SYNC(mTimesDropped);
}
} // namespace Coins
