#include "Objects/Projectiles/Peas.hpp"

#include <algorithm>
#include <optional>

#include "Common/ConstEnums.hpp"
#include "Common/Resources.hpp"
#include "Gameplay/Board.hpp"
#include "LawnApp.hpp"
#include "Objects/Plant.hpp"
#include "Objects/PlantDefinition.hpp"
#include "Objects/Projectile.hpp"
#include "Objects/Zombie.hpp"
#include "SexyAppFramework/Rect.hpp"
#include "TodLib/Attachment.hpp"
#include "TodLib/Reanimator.hpp"
#include "TodLib/TodCommon.hpp"

using namespace Sexy;

namespace Projectiles {
constinit const ProjectileDefinition Pea::DEFINITION = {
    .mImage = &IMAGE_PROJECTILEPEA,
    .mBlockedByHighGround = true,
    .mPassesOverLowTargets = true,
    .mGroundImpactDelta = 28.0f,
    .mCollisionX = -15,
    .mCollisionWidthDelta = 15,
    .mShadowX = 3.0f,
    .mSplat = ParticleEffect::PARTICLE_PEA_SPLAT,
    .mSplatX = -15.0f,
};

bool Pea::ReactsToTorchwood() const {
  return true;
}

void Pea::PassTorchwood(int theGridX) {
  if (mHitTorchwoodGridX == theGridX) {
    return;
  }

  mHitTorchwoodGridX = theGridX;
  TurnInto<Fireball>().Ignite();
}

constinit const ProjectileDefinition SnowPea::DEFINITION = {
    .mImage = &IMAGE_PROJECTILESNOWPEA,
    .mFreezes = true,
    .mBlockedByHighGround = true,
    .mGroundImpactDelta = 28.0f,
    .mCollisionX = -15,
    .mCollisionWidthDelta = 15,
    .mShadowX = -1.0f,
    .mShadowScale = 1.3f,
    .mTrail = ParticleEffect::PARTICLE_SNOWPEA_TRAIL,
    .mTrailOffset = {{8.0f, 13.0f}, {8.0f, 13.0f}, ProjectileOffset{8.0f, 13.0f}},
    .mTrailFades = true,
    .mSplat = ParticleEffect::PARTICLE_SNOWPEA_SPLAT,
    .mSplatX = -15.0f,
};

bool SnowPea::ReactsToTorchwood() const {
  return true;
}

void SnowPea::PassTorchwood(int theGridX) {
  if (mHitTorchwoodGridX == theGridX) {
    return;
  }

  AttachmentDie(mAttachmentID);
  mHitTorchwoodGridX = theGridX;
  mApp->PlayFoley(FoleyType::FOLEY_THROW);
  TurnInto<Pea>();
}

constinit const ProjectileDefinition Fireball::DEFINITION = {
    .mDamage = 40,
    .mSplashes = true,
    .mBlockedByHighGround = true,
    .mGroundImpactDelta = 28.0f,
    .mProjectileLayerDelay = 20,
    .mCollisionWidthDelta = -10,
    .mShadowScale = 1.4f,
    .mImpactSound = FoleyType::FOLEY_IGNITE,
    .mSuppressArmorSound = true,
};

void Fireball::Ignite() {
  mApp->PlayFoley(FoleyType::FOLEY_FIREPEA);

  float aOffsetX = -25.0f;
  float const aOffsetY = -25.0f;
  Reanimation *aFirePeaReanim = mApp->AddReanimation(0.0f, 0.0f, 0, ReanimationType::REANIM_FIRE_PEA);
  if (mMotionType == ProjectileMotion::MOTION_BACKWARDS) {
    aFirePeaReanim->OverrideScale(-1.0f, 1.0f);
    aOffsetX += 80.0f;
  }

  aFirePeaReanim->SetPosition(mPosX + aOffsetX, mPosY + aOffsetY);
  aFirePeaReanim->mLoopType = ReanimLoopType::REANIM_LOOP;
  aFirePeaReanim->mAnimRate = RandRangeFloat(50.0f, 80.0f);
  AttachReanim(mAttachmentID, aFirePeaReanim, aOffsetX, aOffsetY);
}

bool Fireball::IsSplashDamage(Zombie *theZombie) const {
  return theZombie == nullptr || !theZombie->IsFireResistant();
}

// Only zombies in the row of the fireball.
bool Fireball::IsZombieHitBySplash(Zombie &theZombie) const {
  Rect aSplashRect = GetProjectileRect();
  aSplashRect.mWidth = 100;
  return !theZombie.IsFireResistant() && IsInSplashRange(theZombie, aSplashRect, 0);
}

int Fireball::GetMaxSplashDamage() const {
  return DEFINITION.mDamage;
}

void Fireball::DoSplashDamage(Zombie *theZombie) {
  if (theZombie) {
    theZombie->mStatus.RemoveColdEffects(*theZombie);
  }

  Projectile::DoSplashDamage(theZombie);
}

std::optional<FoleyType> Fireball::GetImpactSound(Zombie *theZombie) const {
  if (!IsSplashDamage(theZombie)) {
    return std::nullopt;
  }
  return Projectile::GetImpactSound(theZombie);
}

void Fireball::AddImpactEffects(Zombie *theZombie) {
  if (!IsSplashDamage(theZombie)) {
    return;
  }

  Reanimation *aFireReanim =
      mApp->AddReanimation(mPosX + 38.0f, mPosY - 20.0f, mRenderOrder + 1, ReanimationType::REANIM_JALAPENO_FIRE);
  aFireReanim->mAnimTime = 0.25f;
  aFireReanim->mAnimRate = 24.0f;
  aFireReanim->OverrideScale(0.7f, 0.4f);
}

constinit const ProjectileDefinition ZombiePea::DEFINITION = {
    .mImage = &IMAGE_PROJECTILEPEA,
    .mCollisionX = -15,
    .mCollisionWidthDelta = 15,
    .mShadowX = 3.0f,
};

void ZombiePea::HitTargets() {
  Plant *aPlant = FindCollisionTargetPlant(PlantPriority::TOPPLANT_EATING_ORDER);
  if (aPlant == nullptr) {
    Projectile::HitTargets();
    return;
  }

  aPlant->mPlantHealth -= DEFINITION.mDamage;
  aPlant->mEatenFlashCountdown = std::max(aPlant->mEatenFlashCountdown, 25);

  mApp->PlayFoley(FoleyType::FOLEY_SPLAT);
  mApp->AddTodParticle(mPosX - 3.0f, mPosY + 17.0f, mRenderOrder + 1, ParticleEffect::PARTICLE_PEA_SPLAT);
  Die();
}

bool ZombiePea::PassesPlant(const Plant &thePlant) const {
  return thePlant.HasTrait(PlantTraits::SKIPS_ZOMBIE_PEA_COLLISION);
}

bool ZombiePea::CanHit(const Zombie &theZombie) const {
  return theZombie.mStatus.mMindControlled && Projectile::CanHit(theZombie);
}
} // namespace Projectiles
