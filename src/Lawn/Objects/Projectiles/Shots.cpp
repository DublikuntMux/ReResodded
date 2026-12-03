#include "Objects/Projectiles/Shots.hpp"

#include "Common/ConstEnums.hpp"
#include "Common/Resources.hpp"
#include "Objects/Projectile.hpp"
#include "Objects/Zombie.hpp"
#include "Objects/Zombies/AllZombies.hpp"

using namespace Sexy;

namespace Projectiles {
constinit const ProjectileDefinition Puff::DEFINITION = {
    .mImage = &IMAGE_PUFFSHROOM_PUFF1,
    .mBlockedByHighGround = true,
    .mGrowOnFlight = true,
    .mGroundImpactDelta = 0.0f,
    .mProjectileLayerDelay = 20,
    .mShadowScale = 0.0f,
    .mTrail = ParticleEffect::PARTICLE_PUFFSHROOM_TRAIL,
    .mTrailOffset = {{13.0f, 13.0f}, {13.0f, 13.0f}},
    .mTrailFades = true,
    .mSplat = ParticleEffect::PARTICLE_PUFF_SPLAT,
    .mSplatX = -20.0f,
};

constinit const ProjectileDefinition Star::DEFINITION = {
    .mImage = &IMAGE_PROJECTILE_STAR,
    .mBlockedByHighGround = true,
    .mPassesOverLowTargets = true,
    .mSpin = ProjectileSpin{0.05f, 0.1f},
    .mRandomSpinDirection = true,
    .mInitialShadowY = 15.0f,
    .mGroundImpactDelta = 23.0f,
    .mProjectileLayerDelay = 20,
    .mShadowX = 7.0f,
    .mSplat = ParticleEffect::PARTICLE_STAR_SPLAT,
};

// The stars that fly forwards leave a digger alone that is at the starfruit.
bool Star::PassesZombie(const Zombie &theZombie) const {
  return mProjectileAge < 25 && mVelX >= 0.0f && theZombie.Is<Zombies::Digger>();
}

constinit const ProjectileDefinition Spike::DEFINITION = {
    .mImage = &IMAGE_PROJECTILECACTUS,
    .mGroundImpactDelta = 28.0f,
    .mCollisionX = -25,
    .mCollisionWidthDelta = 25,
};
} // namespace Projectiles
