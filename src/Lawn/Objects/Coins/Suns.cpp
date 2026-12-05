#include "Objects/Coins/Suns.hpp"

#include "Common/ConstEnums.hpp"
#include "Common/GameConstants.hpp"
#include "Gameplay/Board.hpp"
#include "Objects/Coin.hpp"
#include "Objects/SeedPacket.hpp"
#include "SexyAppFramework/Color.hpp"
#include "SexyAppFramework/Point.hpp"
#include "TodLib/Attachment.hpp"
#include "TodLib/Reanimator.hpp"
#include "TodLib/TodCommon.hpp"
#include "TodLib/TodFoley.hpp"

using namespace Sexy;

namespace Coins {
void SunCoin::SetupReanim() {
  Reanimation *aSunReanim = AttachLoopingReanim(ReanimationType::REANIM_SUN, mWidth * 0.5f, mHeight * 0.5f);
  aSunReanim->mAnimRate = 6.0f;
}

void SunCoin::ScoreCoin() {
  Coin::ScoreCoin();
  mBoard->mBank.AddSunMoney(GetSunValue());
}

Color SunCoin::GetColor() {
  return mIsBeingCollected ? GetCollectedFadeColor() : Coin::GetColor();
}

void SunCoin::UpdateCollected() {
  FlyTowards(Point(15, 0));
  if (mCollectionDistance < 8.0f) {
    ScoreCoin();
  }

  mScale = ClampFloat(mCollectionDistance * 0.05f, 0.5f, 1.0f);
  mScale *= GetSunScale();
}

void SunCoin::DrawContent(Graphics * /*g*/) {
}

bool SunCoin::CanAutoCollectAfterLevelAward() const {
  return true;
}

void SunCoin::OnCollect() {
  mFadeCount = 0;

  if (mBoard && !mBoard->HasConveyorBeltSeedBank()) {
    FlashNewlyAffordableSeeds();
    if (mBoard->mScenery.StageHasFog()) {
      mRenderOrder = Board::MakeRenderOrder(RenderLayer::RENDER_LAYER_ABOVE_UI, 0, 2);
    }
  }

  AttachmentDetachCrossFadeParticleType(mAttachmentID, ParticleEffect::PARTICLE_COIN_PICKUP_ARROW, nullptr);
}

void SunCoin::FlashNewlyAffordableSeeds() {
  int const aNumPackets = ClampInt(mBoard->mSeedBank->mNumPackets, 0, SEEDBANK_MAX);
  for (int i = 0; i < aNumPackets; i++) {
    SeedPacket *aSeedPacket = &mBoard->mSeedBank->mSeedPackets[i];
    int const aCost = mBoard->mBank.GetCurrentPlantCost(aSeedPacket->mPacketType, aSeedPacket->mImitaterType);
    int const aSunProfit = mBoard->mBank.mSunMoney + mBoard->mBank.CountSunBeingCollected() - aCost;
    if (aSunProfit >= 0 && aSunProfit < GetSunValue()) {
      aSeedPacket->FlashIfReady();
    }
  }
}

constinit const CoinDefinition Sun::DEFINITION = {
    .mSunValue = 25,
    .mMinimumClickMargin = 15,
    .mCollectFoley = FoleyType::FOLEY_SUN,
};

constinit const CoinDefinition SmallSun::DEFINITION = {
    .mSunValue = 15,
    .mSunScale = 0.5f,
    .mCollectFoley = FoleyType::FOLEY_SUN,
};

constinit const CoinDefinition LargeSun::DEFINITION = {
    .mSunValue = 50,
    .mSunScale = 2.0f,
    .mCollectFoley = FoleyType::FOLEY_SUN,
};
} // namespace Coins
