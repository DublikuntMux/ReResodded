#include "Objects/Projectiles/LobbedProjectiles.hpp"

#include <algorithm>
#include <numbers>

#include "Common/ConstEnums.hpp"
#include "Common/Resources.hpp"
#include "Gameplay/Board.hpp"
#include "LawnApp.hpp"
#include "Objects/Plant.hpp"
#include "Objects/Plants/Helpers.hpp"
#include "Objects/Projectile.hpp"
#include "Objects/Zombie.hpp"
#include "Save/SaveContext.hpp"
#include "SexyAppFramework/Rect.hpp"
#include "System/Achievements.hpp"
#include "TodLib/TodCommon.hpp"

using namespace Sexy;

namespace Projectiles {
constinit const ProjectileDefinition Cabbage::DEFINITION = {
    .mDamage = 40,
    .mImage = &IMAGE_REANIM_CABBAGEPULT_CABBAGE,
    .mRotation = DegreesToRadians(-50.4f),
    .mSpin = ProjectileSpin{-0.08f, -0.02f},
    .mMinLobCollisionZ = -30.0f,
    .mShadowX = 3.0f,
    .mShadowY = 10.0f,
    .mShadowScale = 1.6f,
    .mSplat = ParticleEffect::PARTICLE_CABBAGE_SPLAT,
    .mSplatAtLastPosition = true,
    .mSplatX = -38.0f,
    .mSplatY = 23.0f,
};

constinit const ProjectileDefinition Kernel::DEFINITION = {
    .mImage = &IMAGE_REANIM_CORNPULT_KERNAL,
    .mScale = 0.95f,
    .mRotation = 0.0f,
    .mSpin = ProjectileSpin{-0.2f, -0.08f},
    .mMinLobCollisionZ = -30.0f,
    .mShadowX = 3.0f,
    .mShadowY = 10.0f,
    .mShadowScale = 1.6f,
    .mImpactSound = FoleyType::FOLEY_KERNEL_SPLAT,
    .mSuppressArmorSound = true,
};

constinit const ProjectileDefinition Butter::DEFINITION = {
    .mDamage = 40,
    .mImage = &IMAGE_REANIM_CORNPULT_BUTTER,
    .mScale = 0.8f,
    .mRotation = DegreesToRadians(-50.4f),
    .mSpin = ProjectileSpin{-0.08f, -0.02f},
    .mMinLobCollisionZ = -32.0f,
    .mShadowX = 3.0f,
    .mShadowY = 10.0f,
    .mShadowScale = 1.6f,
    .mImpactSound = FoleyType::FOLEY_BUTTER,
    .mSplat = ParticleEffect::PARTICLE_BUTTER_SPLAT,
    .mSplatAtLastPosition = true,
    .mSplatX = -20.0f,
    .mSplatY = 63.0f,
};

void Butter::AddImpactEffects(Zombie *theZombie) {
  if (theZombie) {
    theZombie->mStatus.ApplyButter(*theZombie);
  }

  Projectile::AddImpactEffects(theZombie);
}

constinit const ProjectileDefinition Melon::DEFINITION = {
    .mDamage = 80,
    .mImage = &IMAGE_REANIM_MELONPULT_MELON,
    .mSplashes = true,
    .mRotation = DegreesToRadians(-72.0f),
    .mSpin = ProjectileSpin{-0.08f, -0.02f},
    .mMinLobCollisionZ = -35.0f,
    .mCollisionX = 20,
    .mCollisionWidth = 60,
    .mShadowX = 3.0f,
    .mShadowY = 10.0f,
    .mShadowScale = 1.6f,
    .mImpactSound = FoleyType::FOLEY_MELONIMPACT,
    .mSplash = ParticleEffect::PARTICLE_MELONSPLASH,
};

constinit const ProjectileDefinition WinterMelon::DEFINITION = {
    .mDamage = 80,
    .mImage = &IMAGE_REANIM_WINTERMELON_PROJECTILE,
    .mSplashes = true,
    .mFreezes = true,
    .mRotation = DegreesToRadians(-72.0f),
    .mSpin = ProjectileSpin{-0.08f, -0.02f},
    .mMinLobCollisionZ = -35.0f,
    .mCollisionX = 20,
    .mCollisionWidth = 60,
    .mShadowX = 3.0f,
    .mShadowY = 10.0f,
    .mShadowScale = 1.6f,
    .mTrail = ParticleEffect::PARTICLE_SNOWPEA_TRAIL,
    .mTrailOffset = {{8.0f, 13.0f}, {18.0f, 23.0f}, ProjectileOffset{20.0f, 20.0f}},
    .mImpactSound = FoleyType::FOLEY_MELONIMPACT,
    .mSplash = ParticleEffect::PARTICLE_WINTERMELON,
};

constinit const ProjectileDefinition Basketball::DEFINITION = {
    .mDamage = 75,
    .mImage = &IMAGE_REANIM_ZOMBIE_CATAPULT_BASKETBALL,
    .mScale = 1.1f,
    .mRandomRotation = true,
    .mSpin = ProjectileSpin{0.05f, 0.1f},
    .mMinLobCollisionZ = 60.0f,
    .mLobCollidesOnlyOnDescent = true,
    .mProjectileLayerDelay = 20,
};

void Basketball::CheckLobCollision() {
  if (Plant *aPlant = FindCollisionTargetPlant(PlantPriority::TOPPLANT_CATAPULT_ORDER)) {
    LobOntoPlant(*aPlant);
  } else if (IsLobOnGround()) {
    DoImpact(nullptr);
  }
}

void Basketball::LobOntoPlant(Plant &thePlant) {
  Plants::UmbrellaLeaf *aUmbrellaPlant = mBoard->mGrid.FindUmbrellaPlant(thePlant.mPlantCol, thePlant.mRow);
  if (aUmbrellaPlant == nullptr) {
    thePlant.mPlantHealth -= DEFINITION.mDamage;
    thePlant.mEatenFlashCountdown = std::max(thePlant.mEatenFlashCountdown, 25);
    mApp->PlayFoley(FoleyType::FOLEY_SPLAT);
    Die();
  } else if (aUmbrellaPlant->mState == PlantState::STATE_UMBRELLA_REFLECTING) {
    mApp->PlayFoley(FoleyType::FOLEY_SPLAT);
    int const aRenderPosition = Board::MakeRenderOrder(RenderLayer::RENDER_LAYER_TOP, 0, 1);
    mApp->AddTodParticle(mPosX + 20.0f, mPosY + 20.0f, aRenderPosition, ParticleEffect::PARTICLE_UMBRELLA_REFLECT);
    aUmbrellaPlant->TakeBlockDamage(5);
    Die();
  } else if (aUmbrellaPlant->mState != PlantState::STATE_UMBRELLA_TRIGGERED) {
    mApp->PlayFoley(FoleyType::FOLEY_UMBRELLA);
    aUmbrellaPlant->DoSpecial();
  }
}

constinit const ProjectileDefinition Cob::DEFINITION = {
    .mDamage = 300,
    .mImage = &IMAGE_REANIM_COBCANNON_COB,
    .mScale = 0.9f,
    .mUseImageSize = true,
    .mRotation = std::numbers::pi_v<float> / 2.0f,
    .mGroundImpactDelta = 28.0f,
    .mLobGroundZ = -40.0f,
    .mMinLobCollisionZ = -60.0f,
    .mLobCollidesOnlyOnDescent = true,
    .mFollowsSlope = false,
    .mShadowX = 57.0f,
    .mShadowStretch = 3.0f,
};

Rect Cob::GetProjectileRect() const {
  return {mX + mWidth / 2 - 115, mY + mHeight / 2 - 115, 230, 230};
}

void Cob::Sync(SaveContext &theContext) {
  Projectile::Sync(theContext);
  SYNC(mTargetX);
  SYNC(mTargetRow);
}

void Cob::UpdateLobMotion() {
  if (mPosZ < -700.0f) {
    StartDescent();
  }

  Projectile::UpdateLobMotion();
}

void Cob::StartDescent() {
  mVelZ = 8.0f;
  mRow = mTargetRow;
  mPosX = mTargetX;
  int const aTargetCol = mBoard->mGrid.PixelToGridXKeepOnBoard(static_cast<int>(mTargetX), 0);
  mPosY = mBoard->mGrid.GridToPixelY(aTargetCol, mTargetRow);
  mShadowY = mPosY + 67.0f;
  mRotation = -std::numbers::pi_v<float> / 2.0f;
}

void Cob::CheckLobCollision() {
  if (FindCollisionTarget() || IsLobOnGround()) {
    Explode();
  }
}

void Cob::Explode() {
  int const aBeforeGargantuarCount = mBoard->GetLiveGargantuarCount();
  mBoard->KillAllZombiesInRadius(mRow, static_cast<int>(mPosX + 80), static_cast<int>(mPosY + 40), 115, 1, true, mDamageRangeFlags);
  int const aAfterGargantuarCount = mBoard->GetLiveGargantuarCount();
  mBoard->mStats.mGargantuarsKillsByCornCob += aBeforeGargantuarCount - aAfterGargantuarCount;
  if (mBoard->mStats.mGargantuarsKillsByCornCob >= 2) {
    mApp->mAchievements->GiveAchievement(AchievementID::ACHIEVEMENT_POPCORN_PARTY);
  }

  DoImpact(nullptr);
}

void Cob::AddImpactEffects(Zombie * /*theZombie*/) {
  int const aRenderOrder = Board::MakeRenderOrder(RenderLayer::RENDER_LAYER_GROUND, mTargetRow, 2);
  mApp->AddTodParticle(mPosX + 80.0f, mPosY + 40.0f, aRenderOrder, ParticleEffect::PARTICLE_BLASTMARK);
  mApp->AddTodParticle(mPosX + 80.0f, mPosY + 40.0f, mRenderOrder + 1, ParticleEffect::PARTICLE_POPCORNSPLASH);
  mApp->PlaySample(SOUND_DOOMSHROOM);
  mBoard->ShakeBoard(3, -4);
}
} // namespace Projectiles
