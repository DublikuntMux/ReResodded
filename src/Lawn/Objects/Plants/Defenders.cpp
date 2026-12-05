#include "Objects/Plants/Defenders.hpp"

#include <array>

#include "Common/ConstEnums.hpp"
#include "Common/Resources.hpp"
#include "LawnApp.hpp"
#include "Objects/Plant.hpp"
#include "Objects/PlantDefinition.hpp"
#include "SexyAppFramework/Color.hpp"
#include "SexyAppFramework/Common.hpp"
#include "TodLib/Reanimator.hpp"
#include "TodLib/TodCommon.hpp"
#include "TodLib/TodDebug.hpp"

using namespace Sexy;

namespace Plants {
void Nut::AnimateDamage() {
  Reanimation *aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID);
  if (aBodyReanim == nullptr) {
    return;
  }

  const auto &aCracks = GetDefinition().mCracks;
  if (!aCracks) {
    return;
  }

  Image *aCracked1 = *aCracks->mCracked1;
  Image *aCracked2 = *aCracks->mCracked2;
  const char *aTrackToOverride = aCracks->mTrack;
  int const aPosX = mX + 40;
  int const aPosY = mY + 10 + aCracks->mParticleY;

  Image const *aImageOverride = aBodyReanim->GetImageOverride(aTrackToOverride);
  if (mPlantHealth < mPlantMaxHealth / 3) {
    if (aImageOverride != aCracked2) {
      aBodyReanim->SetImageOverride(aTrackToOverride, aCracked2);
      mApp->AddTodParticle(aPosX, aPosY, mRenderOrder + 4, ParticleEffect::PARTICLE_WALLNUT_EAT_LARGE);
    }
  } else if (mPlantHealth < mPlantMaxHealth * 2 / 3) {
    if (aImageOverride != aCracked1) {
      aBodyReanim->SetImageOverride(aTrackToOverride, aCracked1);
      mApp->AddTodParticle(aPosX, aPosY, mRenderOrder + 4, ParticleEffect::PARTICLE_WALLNUT_EAT_LARGE);
    }
  } else {
    aBodyReanim->SetImageOverride(aTrackToOverride, nullptr);
  }

  if (IsInPlay() && !mApp->IsIZombieLevel()) {
    if (mRecentlyEatenCountdown > 0) {
      aBodyReanim->mAnimRate = 0.1f;
      return;
    }

    if (aBodyReanim->mAnimRate < 1.0f && mOnBungeeState != PlantOnBungeeState::RISING_WITH_BUNGEE) {
      aBodyReanim->mAnimRate = RandRangeFloat(10.0f, 15.0f);
    }
  }
}

constinit const PlantDefinition Wallnut::DEFINITION = {
    .mReanimationType = ReanimationType::REANIM_WALLNUT,
    .mPacketIndex = 2,
    .mSeedCost = 75,
    .mRefreshTime = 3000,
    .mPlantName = "WALL_NUT",
    .mTraits = PlantTraits::BIG_TIME_GROWTH | PlantTraits::SLOW_BLINK | PlantTraits::TOUGH_DEFENSE | PlantTraits::FIRST_AID_REPAIRABLE,
    .mHealth = 4000,
    .mBowlingAnimRate = std::array{12, 18},
    .mCracks = PlantCracks{.mTrack = "anim_face", .mCracked1 = &IMAGE_REANIM_WALLNUT_CRACKED1, .mCracked2 = &IMAGE_REANIM_WALLNUT_CRACKED2},
};

constinit const PlantDefinition TallNut::DEFINITION = {
    .mReanimationType = ReanimationType::REANIM_TALLNUT,
    .mPacketIndex = 28,
    .mSeedCost = 150,
    .mRefreshTime = 3000,
    .mPlantName = "TALL_NUT",
    .mTraits = PlantTraits::SLOW_BLINK | PlantTraits::TOUGH_DEFENSE | PlantTraits::BLOCKS_VAULT | PlantTraits::FIRST_AID_REPAIRABLE,
    .mHealth = 8000,
    .mCollision = {.mWidthDelta = 0},
    .mCracks = PlantCracks{.mTrack = "anim_idle", .mCracked1 = &IMAGE_REANIM_TALLNUT_CRACKED1, .mCracked2 = &IMAGE_REANIM_TALLNUT_CRACKED2, .mParticleY = -32},
    .mBlinkBlock = PlantBlinkBlock{.mTrack = "anim_idle", .mImage = &IMAGE_REANIM_TALLNUT_CRACKED2},
    .mShadow = {.mOffsetY = 54.0f, .mScale = 1.3f},
    .mPacketLayout = {0.3f, 12.0f, 22.0f},
    .mPacketPicture = 3,
    .mBeghouledCost = 250,
    .mBeghouledLabel = "[BEGHOULED_TALLNUT_UPGRADE_TOOLTIP]",
};

constinit const PlantDefinition ExplodeONut::DEFINITION = {
    .mReanimationType = ReanimationType::REANIM_WALLNUT,
    .mPacketIndex = 2,
    .mSeedCost = 0,
    .mRefreshTime = 3000,
    .mPlantName = "EXPLODE_O_NUT",
    .mTraits = PlantTraits::SLOW_BLINK | PlantTraits::EXPLOSIVE_BOWLING,
    .mHealth = 4000,
    .mBowlingAnimRate = std::array{12, 18},
};

void ExplodeONut::Setup(Reanimation *theBodyReanim) {
  theBodyReanim->mColorOverride = Color(255, 64, 64);
}

constinit const PlantDefinition GiantWallnut::DEFINITION = {
    .mReanimationType = ReanimationType::REANIM_WALLNUT,
    .mPacketIndex = 2,
    .mSeedCost = 0,
    .mRefreshTime = 3000,
    .mPlantName = "GIANT_WALLNUT",
    .mTraits = PlantTraits::SLOW_BLINK | PlantTraits::GIANT_BOWLING,
    .mHealth = 4000,
    .mBowlingAnimRate = std::array{6, 10},
    .mBodyTransform = {.mScale = 2.0f, .mX = -76.0f, .mY = -64.0f},
    .mDamageRanges = GetBit(DamageRangeFlags::DAMAGES_GROUND) | GetBit(DamageRangeFlags::DAMAGES_OFF_GROUND),
    .mShadow = {.mOffsetX = -33.0f, .mOffsetY = 56.0f, .mScale = 1.7f},
    .mPacketLayout = {0.5f * 0.75f, 52.0f, 58.0f},
};

constinit const PlantDefinition Pumpkin::DEFINITION = {
    .mReanimationType = ReanimationType::REANIM_PUMPKIN,
    .mPacketIndex = 25,
    .mSeedCost = 150,
    .mRefreshTime = 3000,
    .mPlantName = "PUMPKIN",
    .mTraits = PlantTraits::TOUGH_DEFENSE | PlantTraits::ARMOR_OVERLAY,
    .mHealth = 4000,
    .mWidth = 120,
    .mCollision = {.mX = 0},
    .mShadow = {.mOffsetY = 46.0f, .mScale = 1.4f},
    .mHeightOffset = 15.0f,
    .mPacketLayout = {0.4f, 8.0f, 12.0f},
    .mPacketPicture = 5,
};

void Pumpkin::Setup(Reanimation *theBodyReanim) {
  TOD_ASSERT(theBodyReanim);
  theBodyReanim->AssignRenderGroupToTrack("Pumpkin_back", 1);
}

void Pumpkin::AnimateDamage() {
  Reanimation *aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
  Image const *aImageOverride = aBodyReanim->GetImageOverride("Pumpkin_front");

  if (mPlantHealth < mPlantMaxHealth / 3) {
    if (aImageOverride != IMAGE_REANIM_PUMPKIN_DAMAGE3) {
      aBodyReanim->SetImageOverride("Pumpkin_front", IMAGE_REANIM_PUMPKIN_DAMAGE3);
    }
  } else if (mPlantHealth < mPlantMaxHealth * 2 / 3) {
    if (aImageOverride != IMAGE_REANIM_PUMPKIN_DAMAGE1) {
      aBodyReanim->SetImageOverride("Pumpkin_front", IMAGE_REANIM_PUMPKIN_DAMAGE1);
    }
  } else {
    aBodyReanim->SetImageOverride("Pumpkin_front", nullptr);
  }
}

constinit const PlantDefinition Garlic::DEFINITION = {
    .mReanimationType = ReanimationType::REANIM_GARLIC,
    .mPacketIndex = 8,
    .mSeedCost = 50,
    .mRefreshTime = 750,
    .mPlantName = "GARLIC",
    .mTraits = PlantTraits::IMITATED_LESS_WASHED_OUT | PlantTraits::FIRST_AID_REPAIRABLE,
    .mHealth = 400,
    .mBlinkBlock = PlantBlinkBlock{.mTrack = "anim_face", .mImage = &IMAGE_REANIM_GARLIC_BODY3},
};

void Garlic::AnimateDamage() {
  Reanimation *aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
  Image const *aImageOverride = aBodyReanim->GetImageOverride("anim_face");

  if (mPlantHealth < mPlantMaxHealth / 3) {
    if (aImageOverride != IMAGE_REANIM_GARLIC_BODY3) {
      aBodyReanim->SetImageOverride("anim_face", IMAGE_REANIM_GARLIC_BODY3);
      aBodyReanim->AssignRenderGroupToPrefix("Garlic_stem", RENDER_GROUP_HIDDEN);
    }
  } else if (mPlantHealth < mPlantMaxHealth * 2 / 3) {
    if (aImageOverride != IMAGE_REANIM_GARLIC_BODY2) {
      aBodyReanim->SetImageOverride("anim_face", IMAGE_REANIM_GARLIC_BODY2);
    }
  } else {
    aBodyReanim->SetImageOverride("anim_face", nullptr);
  }
}

Plant::BlinkAnim Nut::PickBlinkAnim(Reanimation *theReanimBody) {
  int const aHit = Rand(10);
  if (aHit < 1 && theReanimBody->TrackExists("anim_blink_twitch")) {
    return {"anim_blink_twitch", nullptr, theReanimBody};
  }
  return {aHit < 7 ? "anim_blink_twice" : "anim_blink_thrice", nullptr, theReanimBody};
}

Color ExplodeONut::GetBodyColor() const {
  return {255, 64, 64};
}

void Garlic::Setup(Reanimation *theBodyReanim) {
  theBodyReanim->SetTruncateDisappearingFrames();
}
} // namespace Plants
