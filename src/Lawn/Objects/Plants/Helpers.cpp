#include "Objects/Plants/Helpers.hpp"

#include <array>

#include "Common/ConstEnums.hpp"
#include "Common/Resources.hpp"
#include "Gameplay/Board.hpp"
#include "LawnApp.hpp"
#include "Objects/GridItem.hpp"
#include "Objects/Plant.hpp"
#include "Objects/PlantDefinition.hpp"
#include "Objects/PlantType.hpp"
#include "Objects/Projectile.hpp"
#include "SexyAppFramework/Rect.hpp"
#include "TodLib/FilterEffect.hpp"
#include "TodLib/Reanimator.hpp"
#include "TodLib/TodCommon.hpp"
#include "TodLib/TodDebug.hpp"
#include "TodLib/TodFoley.hpp"

using namespace Sexy;

namespace Plants {
constinit const PlantDefinition LilyPad::DEFINITION = {
    .mReanimationType = ReanimationType::REANIM_LILYPAD,
    .mPacketIndex = 19,
    .mSeedCost = 25,
    .mRefreshTime = 750,
    .mPlantName = "LILY_PAD",
    .mTraits = PlantTraits::AQUATIC | PlantTraits::SKIPS_ZOMBIE_PEA_COLLISION | PlantTraits::IS_PLANTING_BASE | PlantTraits::PRIMARY_BASE_IS_WATER | PlantTraits::IMITATED_LESS_WASHED_OUT,
    .mPlantingEffectY = 15,
    .mShadow = {.mVisible = false},
    .mHeightOffset = 25.0f,
    .mPotOffset = {.mScaleFix = -16.0f},
};

void LilyPad::Setup(Reanimation * /*theBodyReanim*/) {
  if (IsInPlay()) {
    mState = PlantState::STATE_LILYPAD_INVULNERABLE;
    mStateCountdown = 100;
  }
}

void LilyPad::UpdateBehavior() {
  if (mState == PlantState::STATE_LILYPAD_INVULNERABLE && mStateCountdown == 0) {
    mState = PlantState::STATE_NOTREADY;
  }
}

constinit const PlantDefinition FlowerPot::DEFINITION = {
    .mReanimationType = ReanimationType::REANIM_FLOWER_POT,
    .mPacketIndex = 33,
    .mSeedCost = 25,
    .mRefreshTime = 750,
    .mPlantName = "FLOWER_POT",
    .mTraits = PlantTraits::IS_PLANTING_BASE | PlantTraits::PRIMARY_BASE_IS_GROUND,
    .mPlantingEffectY = 30,
    .mShadow = {.mOffsetX = -4.0f, .mOffsetY = 46.0f},
    .mHeightOffset = 26.0f,
    .mSquishedOffsetY = -15.0f,
};

void FlowerPot::Setup(Reanimation * /*theBodyReanim*/) {
  if (IsInPlay()) {
    mState = PlantState::STATE_FLOWERPOT_INVULNERABLE;
    mStateCountdown = 100;
  }
}

void FlowerPot::UpdateBehavior() {
  if (mState == PlantState::STATE_FLOWERPOT_INVULNERABLE && mStateCountdown == 0) {
    mState = PlantState::STATE_NOTREADY;
  }
}

constinit const PlantDefinition Torchwood::DEFINITION = {
    .mReanimationType = ReanimationType::REANIM_TORCHWOOD,
    .mPacketIndex = 29,
    .mSeedCost = 175,
    .mRefreshTime = 750,
    .mPlantName = "TORCHWOOD",
    .mTraits = PlantTraits::HEATS_PEAS,
    .mFogClearRadius = 1,
    .mAttackArea = {.mX = 50, .mWidth = 30},
    .mExtraReanims = std::array{ReanimationType::REANIM_FIRE_PEA, ReanimationType::REANIM_JALAPENO_FIRE},
    .mPacketLayout = {0.4f, 8.0f, 12.0f},
};

void Torchwood::UpdateBehavior() {
  Rect const aAttackRect = GetPlantAttackRect(PlantWeapon::WEAPON_PRIMARY);

  for (Projectile *aProjectile : mBoard->Projectiles()) {
    if (aProjectile->mRow == mRow && aProjectile->ReactsToTorchwood()) {
      Rect const aProjectileRect = aProjectile->GetProjectileRect();
      if (GetRectOverlap(aAttackRect, aProjectileRect) >= 10) {
        aProjectile->PassTorchwood(mPlantCol);
      }
    }
  }
}

constinit const PlantDefinition Plantern::DEFINITION = {
    .mReanimationType = ReanimationType::REANIM_PLANTERN,
    .mPacketIndex = 38,
    .mSeedCost = 25,
    .mRefreshTime = 3000,
    .mLaunchRate = 2500,
    .mPlantName = "PLANTERN",
    .mFogClearRadius = 4,
    .mShadow = {.mOffsetY = 57.0f},
    .mPotOffset = {.mY = -5.0f},
    .mPacketLayout = {0.4f, 8.0f, 12.0f},
};

void Plantern::Setup(Reanimation * /*theBodyReanim*/) {
  mStateCountdown = 50;

  if (!IsOnBoard() || mApp->mGameMode != GameMode::GAMEMODE_CHALLENGE_ZEN_GARDEN) {
    AddAttachedParticle(mX + 40, mY + 40, static_cast<int>(RenderLayer::RENDER_LAYER_FOG) + 1,
                        ParticleEffect::PARTICLE_LANTERN_SHINE);
  }
  if (IsInPlay()) {
    mApp->PlaySample(Sexy::SOUND_PLANTERN);
  }
}

constinit const PlantDefinition Blover::DEFINITION = {
    .mReanimationType = ReanimationType::REANIM_BLOVER,
    .mPacketIndex = 18,
    .mSeedCost = 100,
    .mRefreshTime = 750,
    .mPlantName = "BLOVER",
    .mTraits = PlantTraits::DRIVE_OVER_IGNORED,
    .mPotOffset = {.mScaleFix = -8.0f},
    .mPacketLayout = {0.4f, 8.0f, 17.0f},
    .mPacketPicture = 4,
};

void Blover::Setup(Reanimation *theBodyReanim) {
  mDoSpecialCountdown = 50;

  if (IsInPlay()) {
    theBodyReanim->SetFramesForLayer("anim_blow");
    theBodyReanim->mLoopType = ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD;
    theBodyReanim->mAnimRate = 20.0f;
  } else {
    theBodyReanim->SetFramesForLayer("anim_idle");
    theBodyReanim->mAnimRate = 10.0f;
  }
}

void Blover::UpdateBehavior() {
  Reanimation *aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
  if (aBodyReanim->mLoopCount > 0 && aBodyReanim->mLoopType != ReanimLoopType::REANIM_LOOP) {
    aBodyReanim->SetFramesForLayer("anim_loop");
    aBodyReanim->mLoopType = ReanimLoopType::REANIM_LOOP;
  }

  if (mState != PlantState::STATE_DOINGSPECIAL && mDoSpecialCountdown == 0) {
    DoSpecial();
  }
}

void Blover::BlowAwayFliers() {
  for (Zombie *aZombie : mBoard->Zombies()) {
    if (!aZombie->IsDeadOrDying() && aZombie->IsFlying()) {
      aZombie->mBlowingAway = true;
    }
  }

  mApp->PlaySample(SOUND_BLOVER);
  mBoard->mFog.mFogBlownCountDown = 4000;
}

constinit const PlantDefinition GraveBuster::DEFINITION = {
    .mReanimationType = ReanimationType::REANIM_GRAVE_BUSTER,
    .mPacketIndex = 40,
    .mSeedCost = 75,
    .mRefreshTime = 750,
    .mPlantName = "GRAVE_BUSTER",
    .mTraits = PlantTraits::BUNGEE_CANNOT_STEAL,
    .mShadow = {.mVisible = false},
    .mHeightOffset = -40.0f,
    .mPacketLayout = {0.4f, 10.0f, 15.0f},
};

void GraveBuster::Setup(Reanimation *theBodyReanim) {
  TOD_ASSERT(theBodyReanim);

  if (IsInPlay()) {
    theBodyReanim->SetFramesForLayer("anim_land");
    theBodyReanim->mLoopType = ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD;

    mState = PlantState::STATE_GRAVEBUSTER_LANDING;
    mApp->PlayFoley(FoleyType::FOLEY_GRAVEBUSTERCHOMP);
  }
}

void GraveBuster::UpdateBehavior() {
  if (mState == PlantState::STATE_GRAVEBUSTER_LANDING) {
    if (mApp->ReanimationGet(mBodyReanimID)->mLoopCount > 0) {
      PlayBodyReanim("anim_idle", ReanimLoopType::REANIM_LOOP, 10, 12.0f);
      mStateCountdown = 400;
      mState = PlantState::STATE_GRAVEBUSTER_EATING;
      AddAttachedParticle(mX + 40, mY + 40, mRenderOrder + 4, ParticleEffect::PARTICLE_GRAVE_BUSTER);
    }
  } else if (mState == PlantState::STATE_GRAVEBUSTER_EATING && mStateCountdown == 0) {
    GridItem *aGraveStone = mBoard->mGrid.GetGraveStoneAt(mPlantCol, mRow);
    if (aGraveStone) {
      aGraveStone->GridItemDie();
      mBoard->mStats.mGravesCleared++;
    }

    mApp->AddTodParticle(mX + 40, mY + 40, mRenderOrder + 4, ParticleEffect::PARTICLE_GRAVE_BUSTER_DIE);
    Die();
    mBoard->mBank.DropLootPiece(mX + 40, mY, 12);
  }
}

constinit const PlantDefinition CoffeeBean::DEFINITION = {
    .mReanimationType = ReanimationType::REANIM_COFFEEBEAN,
    .mPacketIndex = 33,
    .mSeedCost = 75,
    .mRefreshTime = 750,
    .mPlantName = "COFFEE_BEAN",
    .mTraits = PlantTraits::FLYING,
    .mBodyTransform = {.mScale = 0.8f, .mX = 12.0f, .mY = 10.0f},
    .mShadow = {.mOffsetY = 71.0f},
    .mHeightOffset = -20.0f,
    .mPotOffset = {.mScaleFix = -20.0f},
    .mSquishedOffsetY = -20.0f,
    .mPacketLayout = {0.55f, 0.0f, 9.0f},
};

void CoffeeBean::Setup(Reanimation * /*theBodyReanim*/) {
  mDoSpecialCountdown = 100;
}

void CoffeeBean::UpdateBehavior() {
  if (mState == PlantState::STATE_DOINGSPECIAL) {
    Reanimation const *aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
    if (aBodyReanim->mLoopCount > 0) {
      Die();
    }
  }
}

constinit const PlantDefinition UmbrellaLeaf::DEFINITION = {
    .mReanimationType = ReanimationType::REANIM_UMBRELLALEAF,
    .mPacketIndex = 23,
    .mSeedCost = 150,
    .mRefreshTime = 750,
    .mPlantName = "UMBRELLA_LEAF",
    .mShadow = {.mOffsetX = -7.0f, .mOffsetY = 52.0f, .mScale = 0.5f},
    .mPacketLayout = {0.5f, 5.0f, 10.0f},
};

void UmbrellaLeaf::UpdateBehavior() {
  if (mState == PlantState::STATE_UMBRELLA_TRIGGERED) {
    if (mStateCountdown == 0) {
      mRenderOrder = Board::MakeRenderOrder(RenderLayer::RENDER_LAYER_PROJECTILE, mRow + 1, 0);
      mState = PlantState::STATE_UMBRELLA_REFLECTING;
    }
  } else if (mState == PlantState::STATE_UMBRELLA_REFLECTING) {
    Reanimation const *aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
    if (aBodyReanim->mLoopCount > 0) {
      PlayIdleAnim(0.0f);
      mState = PlantState::STATE_NOTREADY;
      mRenderOrder = CalcRenderOrder();
    }
  }
}

constinit const PlantDefinition Imitater::DEFINITION = {
    .mReanimationType = ReanimationType::REANIM_IMITATER,
    .mPacketIndex = 33,
    .mSeedCost = 0,
    .mRefreshTime = 750,
    .mPlantName = "IMITATER",
};

void Imitater::Setup(Reanimation *theBodyReanim) {
  TOD_ASSERT(theBodyReanim);
  theBodyReanim->mAnimRate = RandRangeFloat(25.0f, 30.0f);
  mStateCountdown = 200;
}

void Imitater::UpdateBehavior() {
  if (mState != PlantState::STATE_IMITATER_MORPHING) {
    if (mStateCountdown == 0) {
      mState = PlantState::STATE_IMITATER_MORPHING;
      PlayBodyReanim("anim_explode", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 0, 26.0f);
    }
  } else {
    Reanimation const *aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
    if (aBodyReanim->ShouldTriggerTimedEvent(0.8f)) {
      mApp->AddTodParticle(mX + 40, mY + 40, static_cast<int>(RenderLayer::RENDER_LAYER_TOP),
                           ParticleEffect::PARTICLE_IMITATER_MORPH);
    }
    if (aBodyReanim->mLoopCount > 0) {
      Morph();
    }
  }
}

void Imitater::Morph() {
  Die();
  SeedType aImitaterType = mImitaterType;
  if (!IsValidImitaterType(aImitaterType)) {
    aImitaterType = SeedType::Of<Sunflower>();
  }
  Plant const *aPlant = mBoard->AddPlant(mPlantCol, mRow, aImitaterType, SeedType::Of<Imitater>());

  FilterEffect aFilter = FilterEffect::FILTER_EFFECT_WASHED_OUT;
  if (HasTrait(aImitaterType, PlantTraits::IMITATED_LESS_WASHED_OUT)) {
    aFilter = FilterEffect::FILTER_EFFECT_LESS_WASHED_OUT;
  }

  Reanimation *aBodyReanim = mApp->ReanimationTryToGet(aPlant->mBodyReanimID);
  if (aBodyReanim) {
    aBodyReanim->mFilterEffect = aFilter;
  }
  Reanimation *aHeadReanim = mApp->ReanimationTryToGet(aPlant->mHeadReanimID);
  if (aHeadReanim) {
    aHeadReanim->mFilterEffect = aFilter;
  }
  Reanimation *aHeadReanim2 = mApp->ReanimationTryToGet(aPlant->mHeadReanimID2);
  if (aHeadReanim2) {
    aHeadReanim2->mFilterEffect = aFilter;
  }
  Reanimation *aHeadReanim3 = mApp->ReanimationTryToGet(aPlant->mHeadReanimID3);
  if (aHeadReanim3) {
    aHeadReanim3->mFilterEffect = aFilter;
  }
}

constinit const PlantDefinition Sprout::DEFINITION = {
    .mReanimationType = ReanimationType::REANIM_ZENGARDEN_SPROUT,
    .mPacketIndex = 33,
    .mSeedCost = 0,
    .mRefreshTime = 3000,
    .mPlantName = "SPROUT",
};

void Blover::DoSpecial() {
  if (mState != PlantState::STATE_DOINGSPECIAL) {
    mState = PlantState::STATE_DOINGSPECIAL;
    BlowAwayFliers();
  }
}

void CoffeeBean::DoSpecial() {
  Plant *aPlant = mBoard->mGrid.GetTopPlantAt(mPlantCol, mRow, PlantPriority::TOPPLANT_ONLY_NORMAL_POSITION);
  if (aPlant && aPlant->mIsAsleep) {
    aPlant->mWakeUpCounter = 100;
  }

  mState = PlantState::STATE_DOINGSPECIAL;
  PlayBodyReanim("anim_crumble", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 20, 22.0f);
  mApp->PlayFoley(FoleyType::FOLEY_COFFEE);
}

void UmbrellaLeaf::DoSpecial() {
  if (mState != PlantState::STATE_UMBRELLA_TRIGGERED && mState != PlantState::STATE_UMBRELLA_REFLECTING) {
    mState = PlantState::STATE_UMBRELLA_TRIGGERED;
    mStateCountdown = 5;

    PlayBodyReanim("anim_block", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 0, 22.0f);
  }
}

void UmbrellaLeaf::TakeBlockDamage(int theDamage) {
  mPlantHealth -= theDamage;
  if (mPlantHealth <= 0) {
    Die();
  }
}
} // namespace Plants
