#pragma once

#include <memory>
#include <optional>

#include "Common/ConstEnums.hpp"
#include "Objects/GameObject.hpp"
#include "Objects/ProjectileType.hpp"
#include "SexyAppFramework/Rect.hpp"
#include "TodLib/TodFoley.hpp"

class SaveContext;

class Plant;
class Zombie;
namespace Sexy {
class Graphics;
class Image;
} // namespace Sexy

struct ProjectileSpin {
  float mMin;
  float mMax;
};

struct ProjectileOffset {
  float mX = 0.0f;
  float mY = 0.0f;
};

struct ProjectileTrailOffsets {
  ProjectileOffset mSpawn{};
  ProjectileOffset mParticle{};
  std::optional<ProjectileOffset> mIceTrail = std::nullopt;
};

// What the projectiles of a class have in common.
struct ProjectileDefinition {
  int mDamage = 20;
  Sexy::Image **mImage = nullptr;
  bool mSplashes = false;
  bool mFreezes = false;
  bool mBlockedByHighGround = false;
  bool mPassesOverLowTargets = false;
  float mScale = 1.0f;
  bool mGrowOnFlight = false;
  bool mUseImageSize = false;
  std::optional<float> mRotation = std::nullopt;
  bool mRandomRotation = false;
  std::optional<ProjectileSpin> mSpin = std::nullopt;
  bool mRandomSpinDirection = false;
  float mInitialShadowY = 0.0f;
  std::optional<float> mGroundImpactDelta = std::nullopt;
  // Lobbed projectiles
  float mLobGroundZ = 80.0f;
  float mMinLobCollisionZ = 0.0f;
  bool mLobCollidesOnlyOnDescent = false;
  bool mFollowsSlope = true;
  int mProjectileLayerDelay = 0;
  int mCollisionX = 0;
  int mCollisionWidthDelta = 0;
  std::optional<int> mCollisionWidth = std::nullopt;
  float mShadowX = 0.0f;
  float mShadowY = 0.0f;
  float mShadowScale = 1.0f;
  float mShadowStretch = 1.0f;
  ParticleEffect mTrail = ParticleEffect::PARTICLE_NONE;
  ProjectileTrailOffsets mTrailOffset{};
  bool mTrailFades = false;
  std::optional<FoleyType> mImpactSound = std::nullopt;
  bool mSuppressArmorSound = false;
  ParticleEffect mSplash = ParticleEffect::PARTICLE_NONE;
  ParticleEffect mSplat = ParticleEffect::PARTICLE_NONE;
  bool mSplatAtLastPosition = false;
  float mSplatX = 0.0f;
  float mSplatY = 0.0f;
};

// What all projectiles do. The classes in Objects/Projectiles derive from it.
class Projectile : public GameObject {
public:
  int mFrame = 0;
  int mNumFrames = 1;
  int mAnimCounter = 0;
  float mPosX = 0.0f;
  float mPosY = 0.0f;
  float mPosZ = 0.0f;
  float mVelX = 0.0f;
  float mVelY = 0.0f;
  float mVelZ = 0.0f;
  float mAccZ = 0.0f;
  float mShadowY = 0.0f;
  bool mDead = false;
  int mAnimTicksPerFrame = 0;
  ProjectileMotion mMotionType = ProjectileMotion::MOTION_STRAIGHT;
  int mProjectileAge = 0;
  int mClickBackoffCounter = 0;
  float mRotation = 0.0f;
  float mRotationSpeed = 0.0f;
  bool mOnHighGround = false;
  unsigned int mDamageRangeFlags = 0;
  int mHitTorchwoodGridX = -1;
  AttachmentID mAttachmentID = AttachmentID::ATTACHMENTID_NULL;
  ZombieID mTargetZombieID = ZombieID::ZOMBIEID_NULL;
  int mLastPortalX = 0;

  Projectile() = default;
  Projectile(const Projectile &) = delete;
  Projectile(Projectile &&) = delete;
  Projectile &operator=(Projectile &&) = delete;
  ~Projectile() override;

  virtual ProjectileType GetType() const = 0;

  const ProjectileDefinition &GetDefinition() const;

  /// @brief Initialize the Projectile
  /// @param theX The X coordinate
  /// @param theY The Y coordinate
  /// @param theRenderOrder The render order to draw the Projectile on
  /// @param theRow The row to spawn the Projectile on
  void ProjectileInitialize(int theX, int theY, int theRenderOrder, int theRow);
  /// @brief Update the Projectile
  void Update();
  /// @brief Draw the Projectile
  /// @param g Graphic object
  void Draw(Sexy::Graphics *g);
  /// @brief Draw the Projectile's shadow
  /// @param g Graphic object
  void DrawShadow(Sexy::Graphics *g);
  /// @brief Destroy the Projectile, can't be used after this
  void Die();
  /// @brief Hit the Zombie, plays sounds, create particles
  /// @return theZombie The Zombie to hit
  void DoImpact(Zombie *theZombie);
  /// @brief Get the World-Space collision rect
  /// @return World-Space rect
  virtual Sexy::Rect GetProjectileRect() const;
  /// @brief Does the Projectile change as it passes a Torchwood
  virtual bool ReactsToTorchwood() const;
  /// @brief Change the Projectile as it passes a Torchwood
  /// @param theGridX The Torchwood's grid X coordinate to avoid changing the Projectile again on the same grid
  virtual void PassTorchwood(int theGridX);

  virtual void Sync(SaveContext &theContext);

protected:
  /// @brief Update the lobbing motion
  virtual void UpdateLobMotion();
  /// @brief Look for something that the lobbed Projectile hits as it comes down
  virtual void CheckLobCollision();
  /// @brief Look for something that the Projectile hits as it flies
  virtual void HitTargets();
  /// @brief Is the Projectile unable to collide with the Zombie
  virtual bool PassesZombie(const Zombie &theZombie) const;
  /// @brief Is the Projectile unable to collide with the Plant
  virtual bool PassesPlant(const Plant &thePlant) const;
  /// @brief Can the Projectile hit the Zombie it collides with
  virtual bool CanHit(const Zombie &theZombie) const;
  /// @brief Does the Projectile deal Splash-Damage
  /// @param theZombie The Zombie that is hit, or null
  /// @return True if the Projectile can deal Splash-Damage to the Zombie, false otherwise
  virtual bool IsSplashDamage(Zombie *theZombie) const;
  /// @brief Is the Zombie able to be hit by the Splash-Damage
  /// @param theZombie The Zombie to check
  /// @return True if the Zombie is in range, false otherwise
  virtual bool IsZombieHitBySplash(Zombie &theZombie) const;
  /// @brief The most damage dealt to all Zombies around the one that is hit
  virtual int GetMaxSplashDamage() const;
  /// @brief Deal splash damage to the Zombie and the ones around it
  virtual void DoSplashDamage(Zombie *theZombie);
  /// @brief The sound of hitting the Zombie, none if it's only the one of the Zombie's armor
  virtual std::optional<FoleyType> GetImpactSound(Zombie *theZombie) const;
  virtual void AddImpactEffects(Zombie *theZombie);

  /// @brief Try to find a collision target
  /// @return Zombie or nullptr if not found
  Zombie *FindCollisionTarget();
  Plant *FindCollisionTargetPlant(PlantPriority thePriority);
  bool IsInSplashRange(Zombie &theZombie, const Sexy::Rect &theSplashRect, int theRows) const;
  /// @brief Has the lobbed Projectile reached the ground
  bool IsLobOnGround() const;

  /// @brief Put a Projectile of another class in the place of this one, which is gone afterwards
  template <typename T>
  T &TurnInto() {
    auto aProjectile = std::make_unique<T>();
    T &aResult = *aProjectile;
    ReplaceWith(std::move(aProjectile));
    return aResult;
  }

private:
  Projectile &operator=(const Projectile &) = default;
  void ReplaceWith(std::unique_ptr<Projectile> theProjectile);

  /// @brief Update the Motion of the Projectile
  void UpdateMotion();
  /// @brief Update the normal motion
  void UpdateNormalMotion();
  /// @brief Check for a possible collision
  void CheckForCollision();
  /// @brief Check for HighGround collision
  void CheckForHighGround();
  /// @brief Will the Projectile ignore the HighGround
  /// @return True if it ignores the HighGround, false if it can collide with it
  bool CantHitHighGround() const;
  float GetMinLobCollisionZ() const;
  /// @brief Is the Pea Projectile about to hit a Torchwood
  /// @return True if the Projectile is in the Torchwood's range, false otherwise
  bool PeaAboutToHitTorchwood();
  /// @brief Get the damage flags that affect the Zombie
  /// @param theZombie The Zombie that it needs to hit
  /// @return Flags that determine that damage types are dealt (see DamageFlags enum)
  unsigned int GetDamageFlags(Zombie *theZombie) const;
  /// @brief Play the impact sound of hitting the Zombie
  /// @param theZombie The Zombie to determine the correct sound
  void PlayImpactSound(Zombie *theZombie);
  void AddSplat(Zombie *theZombie, float thePosX, float thePosY, ParticleEffect theEffect);
};
