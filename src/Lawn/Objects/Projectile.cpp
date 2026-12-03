#include "Objects/Projectile.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdlib>
#include <memory>
#include <numbers>
#include <optional>
#include <utility>

#include "Common/ConstEnums.hpp"
#include "Common/GameConstants.hpp"
#include "Common/Resources.hpp"
#include "Gameplay/Board.hpp"
#include "Gameplay/GameModes.hpp"
#include "Gameplay/LawnGridSize.hpp"
#include "LawnApp.hpp"
#include "Objects/Plant.hpp"
#include "Objects/PlantDefinition.hpp"
#include "Objects/ZombieDefinition.hpp"
#include "Objects/Zombies/AllZombies.hpp"
#include "SexyAppFramework/Color.hpp"
#include "SexyAppFramework/Common.hpp"
#include "SexyAppFramework/Rect.hpp"
#include "SexyAppFramework/SexyMatrix.hpp"
#include "SexyAppFramework/SexyVector.hpp"
#include "TodLib/Attachment.hpp"
#include "TodLib/EffectSystem.hpp"
#include "TodLib/Reanimator.hpp"
#include "TodLib/TodCommon.hpp"
#include "TodLib/TodDebug.hpp"
#include "TodLib/TodFoley.hpp"
#include "TodLib/Trail.hpp"

using namespace Sexy;

Projectile::~Projectile() {
  AttachmentDie(mAttachmentID);
}

void Projectile::ProjectileInitialize(int theX, int theY, int theRenderOrder, int theRow) {
  int const aGridX = mBoard->mGrid.PixelToGridXKeepOnBoard(theX, theY);
  mPosX = theX;
  mPosY = theY;
  mShadowY = mBoard->mGrid.GridToPixelY(aGridX, theRow) + 67.0f;
  mRow = theRow;
  mOnHighGround = (aGridX >= 0 && aGridX < MAX_GRID_SIZE_X && theRow >= 0 && theRow < MAX_GRID_SIZE_Y) &&
                  (mBoard->mGrid.mGridSquareType[aGridX][theRow] == GridSquareType::GRIDSQUARE_HIGH_GROUND);
  if (mBoard->mScenery.StageHasRoof()) {
    mShadowY -= 12.0f;
  }
  mRenderOrder = theRenderOrder;
  mWidth = 40;
  mHeight = 40;

  const auto &aDefinition = GetDefinition();
  if (aDefinition.mUseImageSize) {
    mWidth = (*aDefinition.mImage)->GetWidth();
    mHeight = (*aDefinition.mImage)->GetHeight();
  }
  if (aDefinition.mRotation) {
    mRotation = *aDefinition.mRotation;
  }
  if (aDefinition.mRandomRotation) {
    mRotation = RandRangeFloat(0.0f, 2.0f * std::numbers::pi_v<float>);
  }
  if (aDefinition.mInitialShadowY != 0.0f) {
    mShadowY += aDefinition.mInitialShadowY;
  }
  if (aDefinition.mSpin) {
    mRotationSpeed = RandRangeFloat(aDefinition.mSpin->mMin, aDefinition.mSpin->mMax);
  }
  if (aDefinition.mRandomSpinDirection && Rand(2) == 0) {
    mRotationSpeed = -mRotationSpeed;
  }

  if (aDefinition.mTrail != ParticleEffect::PARTICLE_NONE) {
    const auto &aOffset = aDefinition.mTrailOffset;
    if (aOffset.mIceTrail) {
      Trail *aTrail = mApp->mEffectSystem->mTrailHolder->AllocTrail(30500, TrailType::TRAIL_ICE);
      AttachTrail(mAttachmentID, aTrail, aOffset.mIceTrail->mX, aOffset.mIceTrail->mY);
    }
    TodParticleSystem *aParticle =
        mApp->AddTodParticle(mPosX + aOffset.mSpawn.mX, mPosY + aOffset.mSpawn.mY, 400000, aDefinition.mTrail);
    AttachParticle(mAttachmentID, aParticle, aOffset.mParticle.mX, aOffset.mParticle.mY);
  }

  mX = static_cast<int>(mPosX);
  mY = static_cast<int>(mPosY);
}

Plant *Projectile::FindCollisionTargetPlant(PlantPriority thePriority) {
  Rect const aProjectileRect = GetProjectileRect();

  for (Plant *aPlant : mBoard->Plants()) {
    if (aPlant->mRow != mRow || PassesPlant(*aPlant)) {
      continue;
    }

    Rect const aPlantRect = aPlant->GetPlantRect();
    if (GetRectOverlap(aProjectileRect, aPlantRect) > 8) {
      return mBoard->mGrid.GetTopPlantAt(aPlant->mPlantCol, aPlant->mRow, thePriority);
    }
  }

  return nullptr;
}

bool Projectile::PassesPlant(const Plant & /*unused*/) const {
  return false;
}

bool Projectile::ReactsToTorchwood() const {
  return false;
}

void Projectile::PassTorchwood(int /*unused*/) {
}

bool Projectile::PeaAboutToHitTorchwood() {
  if (mMotionType != ProjectileMotion::MOTION_STRAIGHT) {
    return false;
  }

  if (!ReactsToTorchwood()) {
    return false;
  }

  if (mRow < 0 || mRow >= MAX_GRID_SIZE_Y) {
    return false;
  }

  mBoard->mGrid.EnsurePlantGrid();
  if (!mBoard->mGrid.mRowHasTorchwood[mRow]) {
    return false;
  }

  Rect aProjectileRect = GetProjectileRect();
  aProjectileRect.mX += 40;

  for (int x = 0; x < MAX_GRID_SIZE_X; x++) {
    if (mHitTorchwoodGridX == x) {
      continue;
    }
    Plant *aPlant = mBoard->mGrid.mPlantGrid[x][mRow].mNormalPlant;
    if (aPlant && aPlant->HasTrait(PlantTraits::HEATS_PEAS) && !aPlant->NotOnGround()) {
      Rect const aPlantAttackRect = aPlant->GetPlantAttackRect(PlantWeapon::WEAPON_PRIMARY);
      if (GetRectOverlap(aPlantAttackRect, aProjectileRect) > 10) {
        return true;
      }
    }
  }

  return false;
}

Zombie *Projectile::FindCollisionTarget() {
  if (PeaAboutToHitTorchwood()) {
    return nullptr;
  }

  Rect const aProjectileRect = GetProjectileRect();
  Zombie *aBestZombie = nullptr;
  int aMinX = 0;

  for (Zombie *aZombie : mBoard->Zombies()) {
    if ((aZombie->HasTrait(ZombieTraits::TARGETABLE_IN_ANY_ROW) || aZombie->mRow == mRow) &&
        aZombie->EffectedByDamage(mDamageRangeFlags)) {
      if (aZombie->mZombiePhase == ZombiePhase::PHASE_SNORKEL_WALKING_IN_POOL && mPosZ >= 45.0f) {
        continue;
      }

      if (PassesZombie(*aZombie)) {
        continue;
      }

      Rect const aZombieRect = aZombie->GetZombieRect();
      if ((GetRectOverlap(aProjectileRect, aZombieRect) > 0) && (aBestZombie == nullptr || aZombie->mX < aMinX)) {
        aBestZombie = aZombie;
        aMinX = aZombie->mX;
      }
    }
  }

  return aBestZombie;
}

bool Projectile::PassesZombie(const Zombie & /*unused*/) const {
  return false;
}

void Projectile::CheckForCollision() {
  if (mMotionType == ProjectileMotion::MOTION_PUFF && mProjectileAge >= 75) {
    Die();
    return;
  }

  if (mPosX > WIDE_BOARD_WIDTH || mPosX + mWidth < 0.0f) {
    Die();
    return;
  }

  if (mMotionType == ProjectileMotion::MOTION_HOMING) {
    Zombie *aZombie = mBoard->ZombieTryToGet(mTargetZombieID);
    if (aZombie && aZombie->EffectedByDamage(mDamageRangeFlags)) {
      Rect const aProjectileRect = GetProjectileRect();
      Rect const aZombieRect = aZombie->GetZombieRect();
      if (GetRectOverlap(aProjectileRect, aZombieRect) >= 0 && mPosY > aZombieRect.mY &&
          mPosY < aZombieRect.mY + aZombieRect.mHeight) {
        DoImpact(aZombie);
      }
    }
    return;
  }

  if (mMotionType == ProjectileMotion::MOTION_STAR && (mPosY > 600.0f || mPosY < 0.0f)) {
    Die();
    return;
  }

  if (GetDefinition().mPassesOverLowTargets && mShadowY - mPosY > 90.0f) {
    return;
  }

  HitTargets();
}

void Projectile::HitTargets() {
  Zombie *aZombie = FindCollisionTarget();
  if (aZombie && CanHit(*aZombie)) {
    DoImpact(aZombie);
  }
}

bool Projectile::CanHit(const Zombie &theZombie) const {
  return !theZombie.mOnHighGround || !CantHitHighGround();
}

bool Projectile::CantHitHighGround() const {
  if (mMotionType == ProjectileMotion::MOTION_BACKWARDS || mMotionType == ProjectileMotion::MOTION_HOMING) {
    return false;
  }

  return GetDefinition().mBlockedByHighGround && !mOnHighGround;
}

void Projectile::CheckForHighGround() {
  float const aShadowDelta = mShadowY - mPosY;

  const auto &aThreshold = GetDefinition().mGroundImpactDelta;
  if (aThreshold && aShadowDelta < *aThreshold) {
    DoImpact(nullptr);
    return;
  }

  if (CantHitHighGround()) {
    int const aGridX = mBoard->mGrid.PixelToGridXKeepOnBoard(mX + 30, mY);
    if (aGridX >= 0 && aGridX < MAX_GRID_SIZE_X && mRow >= 0 && mRow < MAX_GRID_SIZE_Y &&
        mBoard->mGrid.mGridSquareType[aGridX][mRow] == GridSquareType::GRIDSQUARE_HIGH_GROUND) {
      DoImpact(nullptr);
    }
  }
}

bool Projectile::IsSplashDamage(Zombie * /*unused*/) const {
  return GetDefinition().mSplashes;
}

unsigned int Projectile::GetDamageFlags(Zombie *theZombie) const {
  unsigned int aDamageFlags = 0U;

  if (IsSplashDamage(theZombie)) {
    SetBit(aDamageFlags, static_cast<int>(DamageFlags::DAMAGE_HITS_SHIELD_AND_BODY), true);
  } else if (mMotionType == ProjectileMotion::MOTION_LOBBED || mMotionType == ProjectileMotion::MOTION_BACKWARDS ||
             (mMotionType == ProjectileMotion::MOTION_STAR && mVelX < 0.0f)) {
    SetBit(aDamageFlags, static_cast<int>(DamageFlags::DAMAGE_BYPASSES_SHIELD), true);
  }

  if (GetDefinition().mFreezes) {
    SetBit(aDamageFlags, static_cast<int>(DamageFlags::DAMAGE_FREEZE), true);
  }

  return aDamageFlags;
}

bool Projectile::IsZombieHitBySplash(Zombie &theZombie) const {
  return IsInSplashRange(theZombie, GetProjectileRect(), 1);
}

bool Projectile::IsInSplashRange(Zombie &theZombie, const Rect &theSplashRect, int theRows) const {
  if (!theZombie.Is<Zombies::Boss>() && std::abs(theZombie.mRow - mRow) > theRows) {
    return false;
  }

  return theZombie.EffectedByDamage(mDamageRangeFlags) &&
         GetRectOverlap(theSplashRect, theZombie.GetZombieRect()) >= 0;
}

int Projectile::GetMaxSplashDamage() const {
  return GetDefinition().mDamage / 3 * 7;
}

void Projectile::DoSplashDamage(Zombie *theZombie) {
  std::array<Zombie *, MAX_ZOMBIES_SIZE> aHitZombies{};
  int aHitCount = 0;
  int aZombiesGetSplashed = 0;
  for (Zombie *aZombie : mBoard->Zombies()) {
    if (IsZombieHitBySplash(*aZombie)) {
      if (aHitCount < static_cast<int>(MAX_ZOMBIES_SIZE)) {
        aHitZombies[aHitCount++] = aZombie;
      }
      if (aZombie != theZombie) {
        aZombiesGetSplashed++;
      }
    }
  }

  int const aOriginalDamage = GetDefinition().mDamage;
  int aSplashDamage = aOriginalDamage / 3;
  int const aMaxSplashDamageAmount = GetMaxSplashDamage();
  int const aSplashDamageAmount = aSplashDamage * aZombiesGetSplashed;
  if (aSplashDamageAmount > 0 && aSplashDamageAmount > aMaxSplashDamageAmount) {
    aSplashDamage = aOriginalDamage * aMaxSplashDamageAmount / (aSplashDamageAmount * 3);
    aSplashDamage = std::max(aSplashDamage, 1);
  }

  for (int i = 0; i < aHitCount; i++) {
    Zombie *aHit = aHitZombies[i];
    unsigned int const aDamageFlags = GetDamageFlags(aHit);
    if (aHit == theZombie) {
      aHit->TakeDamage(aOriginalDamage, aDamageFlags);
    } else {
      aHit->TakeDamage(aSplashDamage, aDamageFlags);
    }
  }
}

void Projectile::UpdateLobMotion() {
  mVelZ += mAccZ;
  if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_HIGH_GRAVITY) {
    mVelZ += mAccZ;
  }
  mPosX += mVelX;
  mPosY += mVelY;
  mPosZ += mVelZ;

  bool const aIsRising = mVelZ < 0.0f;
  if (aIsRising && GetDefinition().mLobCollidesOnlyOnDescent) {
    return;
  }
  if (mProjectileAge > 20 && (aIsRising || mPosZ <= GetMinLobCollisionZ())) {
    return;
  }

  CheckLobCollision();
}

void Projectile::CheckLobCollision() {
  Zombie *aZombie = FindCollisionTarget();
  if (aZombie || IsLobOnGround()) {
    DoImpact(aZombie);
  }
}

bool Projectile::IsLobOnGround() const {
  return mPosZ > GetDefinition().mLobGroundZ;
}

float Projectile::GetMinLobCollisionZ() const {
  float aMinCollisionZ = GetDefinition().mMinLobCollisionZ;
  if (mRow >= 0 && mRow < MAX_GRID_SIZE_Y && mBoard->mGrid.mPlantRow[mRow] == PlantRowType::PLANTROW_POOL) {
    aMinCollisionZ += 40.0f;
  }
  return aMinCollisionZ;
}

void Projectile::UpdateNormalMotion() {
  if (mMotionType == ProjectileMotion::MOTION_BACKWARDS) {
    mPosX -= 3.33f;
  } else if (mMotionType == ProjectileMotion::MOTION_HOMING) {
    Zombie *aZombie = mBoard->ZombieTryToGet(mTargetZombieID);
    if (aZombie && aZombie->EffectedByDamage(mDamageRangeFlags)) {
      Rect const aZombieRect = aZombie->GetZombieRect();
      SexyVector2 const aTargetCenter(aZombie->ZombieTargetLeadX(0.0f), static_cast<float>(aZombieRect.mY + aZombieRect.mHeight / 2));
      SexyVector2 const aProjectileCenter(mPosX + static_cast<float>(mWidth / 2), mPosY + static_cast<float>(mHeight / 2));
      SexyVector2 const aToTarget = (aTargetCenter - aProjectileCenter).Normalize();
      SexyVector2 aMotion(mVelX, mVelY);

      aMotion += aToTarget * (0.001f * mProjectileAge);
      aMotion = aMotion.Normalize();
      aMotion *= 2.0f;

      mVelX = aMotion.x;
      mVelY = aMotion.y;
      mRotation = -std::atan2(mVelY, mVelX);
    }

    mPosY += mVelY;
    mPosX += mVelX;
    mShadowY += mVelY;
    mRow = mBoard->mGrid.PixelToGridYKeepOnBoard(static_cast<int>(mPosX), static_cast<int>(mPosY));
  } else if (mMotionType == ProjectileMotion::MOTION_STAR) {
    mPosY += mVelY;
    mPosX += mVelX;
    mShadowY += mVelY;

    if (mVelY != 0.0f) {
      mRow = mBoard->mGrid.PixelToGridYKeepOnBoard(static_cast<int>(mPosX), static_cast<int>(mPosY));
    }
  } else if (mMotionType == ProjectileMotion::MOTION_THREEPEATER) {
    mPosX += 3.33f;
    mPosY += mVelY;
    mVelY *= 0.97f;
    mShadowY += mVelY;
  } else {
    mPosX += 3.33f;
  }

  if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_HIGH_GRAVITY) {
    mVelZ += 0.2f;
    mPosY += mVelZ;
  }

  CheckForCollision();
  CheckForHighGround();
}

void Projectile::UpdateMotion() {
  if (mAnimTicksPerFrame > 0 && mNumFrames > 0) {
    mAnimCounter = (mAnimCounter + 1) % (mNumFrames * mAnimTicksPerFrame);
    mFrame = mAnimCounter / mAnimTicksPerFrame;
  }

  int const aOldRow = mRow;
  float const aOldY = mBoard->mGrid.GetPosYBasedOnRow(mPosX, mRow);
  if (mMotionType == ProjectileMotion::MOTION_LOBBED) {
    UpdateLobMotion();
  } else {
    UpdateNormalMotion();
  }

  float aSlopeHeightChange = 0.0f;
  if (GetDefinition().mFollowsSlope) {
    aSlopeHeightChange = mBoard->mGrid.GetPosYBasedOnRow(mPosX, aOldRow) - aOldY;
  }

  if (mMotionType == ProjectileMotion::MOTION_LOBBED) {
    mPosY += aSlopeHeightChange;
    mPosZ -= aSlopeHeightChange;
  }
  mShadowY += aSlopeHeightChange;
  mX = static_cast<int>(mPosX);
  mY = static_cast<int>(mPosY + mPosZ);
}

void Projectile::PlayImpactSound(Zombie *theZombie) {
  bool aPlayHelmSound = true;
  bool aPlaySplatSound = true;
  if (const auto anImpactSound = GetImpactSound(theZombie)) {
    mApp->PlayFoley(*anImpactSound);
    aPlayHelmSound = !GetDefinition().mSuppressArmorSound;
    aPlaySplatSound = false;
  }

  if (aPlayHelmSound && theZombie) {
    if (theZombie->mArmor.mHelmType == HelmType::HELMTYPE_PAIL) {
      mApp->PlayFoley(FoleyType::FOLEY_SHIELD_HIT);
      aPlaySplatSound = false;
    } else if (theZombie->mArmor.mHelmType == HelmType::HELMTYPE_TRAFFIC_CONE || theZombie->mArmor.mHelmType == HelmType::HELMTYPE_DIGGER ||
               theZombie->mArmor.mHelmType == HelmType::HELMTYPE_FOOTBALL) {
      mApp->PlayFoley(FoleyType::FOLEY_PLASTIC_HIT);
    }
  }

  if (aPlaySplatSound) {
    mApp->PlayFoley(FoleyType::FOLEY_SPLAT);
  }
}

std::optional<FoleyType> Projectile::GetImpactSound(Zombie * /*unused*/) const {
  return GetDefinition().mImpactSound;
}

void Projectile::DoImpact(Zombie *theZombie) {
  PlayImpactSound(theZombie);

  if (IsSplashDamage(theZombie)) {
    DoSplashDamage(theZombie);
  } else if (theZombie) {
    unsigned int const aDamageFlags = GetDamageFlags(theZombie);
    theZombie->TakeDamage(GetDefinition().mDamage, aDamageFlags);
  }

  AddImpactEffects(theZombie);
  Die();
}

void Projectile::AddImpactEffects(Zombie *theZombie) {
  const auto &aDefinition = GetDefinition();
  const float aLastPosX = mPosX - mVelX;
  const float aLastPosY = mPosY + mPosZ - mVelY - mVelZ;
  if (aDefinition.mSplash != ParticleEffect::PARTICLE_NONE) {
    mApp->AddTodParticle(aLastPosX + 30.0f, aLastPosY + 30.0f, mRenderOrder + 1, aDefinition.mSplash);
  } else if (aDefinition.mSplat != ParticleEffect::PARTICLE_NONE) {
    float aSplatPosX = aDefinition.mSplatAtLastPosition ? aLastPosX : mPosX + 12.0f;
    float aSplatPosY = aDefinition.mSplatAtLastPosition ? aLastPosY : mPosY + 12.0f;
    if (aDefinition.mSplatX != 0.0f) {
      aSplatPosX += aDefinition.mSplatX;
    }
    if (aDefinition.mSplatY != 0.0f) {
      aSplatPosY += aDefinition.mSplatY;
    }
    AddSplat(theZombie, aSplatPosX, aSplatPosY, aDefinition.mSplat);
  }
}

// The splat sticks to the zombie if one was hit.
void Projectile::AddSplat(Zombie *theZombie, float thePosX, float thePosY, ParticleEffect theEffect) {
  if (theZombie == nullptr) {
    mApp->AddTodParticle(thePosX, thePosY, mRenderOrder + 1, theEffect);
    return;
  }

  float aPosX = thePosX + 52.0f - theZombie->mX;
  float aPosY = thePosY - theZombie->mY;
  if (theZombie->mZombiePhase == ZombiePhase::PHASE_SNORKEL_WALKING_IN_POOL ||
      theZombie->mZombiePhase == ZombiePhase::PHASE_DOLPHIN_WALKING_IN_POOL) {
    aPosY += 60.0f;
  }
  if (mMotionType == ProjectileMotion::MOTION_BACKWARDS) {
    aPosX -= 80.0f;
  } else if (mPosX > theZombie->mX + 40 && mMotionType != ProjectileMotion::MOTION_LOBBED) {
    aPosX -= 60.0f;
  }

  aPosY = ClampFloat(aPosY, 20.0f, 100.0f);
  theZombie->AddAttachedParticle(static_cast<int>(aPosX), static_cast<int>(aPosY), theEffect);
}

void Projectile::Update() {
  mProjectileAge++;
  if (mApp->mGameScene != GameScenes::SCENE_PLAYING && !mApp->HasTrait(GameModeTraits::SCRIPTED_CUTSCENE)) {
    return;
  }

  if (mProjectileAge > GetDefinition().mProjectileLayerDelay) {
    mRenderOrder = Board::MakeRenderOrder(RenderLayer::RENDER_LAYER_PROJECTILE, mRow, 0);
  }

  if (mClickBackoffCounter > 0) {
    mClickBackoffCounter--;
  }
  mRotation += mRotationSpeed;

  UpdateMotion();
  AttachmentUpdateAndMove(mAttachmentID, mPosX, mPosY + mPosZ);
}

void Projectile::Draw(Graphics *g) {
  const ProjectileDefinition &aProjectileDef = GetDefinition();

  Image *aImage = aProjectileDef.mImage ? *aProjectileDef.mImage : nullptr;
  float const aScale = aProjectileDef.mGrowOnFlight
                           ? TodAnimateCurveFloat(0, 30, mProjectileAge, 0.3f, 1.0f, TodCurves::CURVE_LINEAR)
                           : aProjectileDef.mScale;

  TOD_ASSERT(aImage == nullptr || aImage->mNumRows > 0);
  TOD_ASSERT(aImage == nullptr || mFrame < aImage->mNumCols);
  if (aImage && aImage->mNumRows > 0 && mFrame >= 0 &&
      mFrame < aImage->mNumCols) {

    int const aCelWidth = aImage->GetCelWidth();
    int const aCelHeight = aImage->GetCelHeight();
    Rect const aSrcRect(aCelWidth * mFrame, 0, aCelWidth, aCelHeight);
    if (FloatApproxEqual(mRotation, 0.0f) && FloatApproxEqual(aScale, 1.0f)) {
      Rect const aDestRect(0, 0, aCelWidth, aCelHeight);
      g->DrawImage(aImage, aDestRect, aSrcRect);
    } else {
      float const aOffsetX = mPosX + aCelWidth * 0.5f;
      float const aOffsetY = mPosZ + mPosY + aCelHeight * 0.5f;
      SexyTransform2D aTransform;
      TodScaleRotateTransformMatrix(aTransform, aOffsetX + mBoard->mX - mApp->mScreenBounds.mX, aOffsetY + mBoard->mY, mRotation, aScale,
                                    aScale);
      TodBltMatrix(g, aImage, aTransform, g->mClipRect, Color::WHITE, g->mDrawMode, aSrcRect);
    }
  }

  if (mAttachmentID != AttachmentID::ATTACHMENTID_NULL) {
    Graphics aParticleGraphics(*g);
    MakeParentGraphicsFrame(&aParticleGraphics);
    AttachmentDraw(mAttachmentID, &aParticleGraphics, false);
  }
}

void Projectile::DrawShadow(Graphics *g) {
  int aCelCol = 0;
  float aOffsetX = mPosX - mX;
  float aOffsetY = mPosY - mY;

  int const aGridX = mBoard->mGrid.PixelToGridXKeepOnBoard(mX, mY);
  bool aIsHighGround = false;
  if (aGridX >= 0 && aGridX < MAX_GRID_SIZE_X && mRow >= 0 && mRow < MAX_GRID_SIZE_Y &&
      mBoard->mGrid.mGridSquareType[aGridX][mRow] == GridSquareType::GRIDSQUARE_HIGH_GROUND) {
    aIsHighGround = true;
  }
  if (mOnHighGround && !aIsHighGround) {
    aOffsetY += HIGH_GROUND_HEIGHT;
  } else if (!mOnHighGround && aIsHighGround) {
    aOffsetY -= HIGH_GROUND_HEIGHT;
  }

  if (mBoard->mScenery.StageIsNight()) {
    aCelCol = 1;
  }

  const auto &aDefinition = GetDefinition();
  float aScale = aDefinition.mShadowScale;
  if (aScale == 0.0f) {
    return;
  }
  if (aDefinition.mShadowX != 0.0f) {
    aOffsetX += aDefinition.mShadowX;
  }
  if (aDefinition.mShadowY != 0.0f) {
    aOffsetY += aDefinition.mShadowY;
  }

  if (mMotionType == ProjectileMotion::MOTION_LOBBED) {
    float const aHeight = ClampFloat(-mPosZ, 0.0f, 200.0f);
    aScale *= 200.0f / (aHeight + 200.0f);
  }

  TodDrawImageCelScaledF(g, IMAGE_PEA_SHADOWS, aOffsetX, (mShadowY - mPosY + aOffsetY), aCelCol, 0, aScale * aDefinition.mShadowStretch,
                         aScale);
}

void Projectile::Die() {
  mDead = true;

  if (GetDefinition().mTrailFades) {
    AttachmentCrossFade(mAttachmentID, "FadeOut");
    AttachmentDetach(mAttachmentID);
  } else {
    AttachmentDie(mAttachmentID);
  }
}

Rect Projectile::GetProjectileRect() const {
  const auto &aDefinition = GetDefinition();
  return {mX + aDefinition.mCollisionX, mY,
          aDefinition.mCollisionWidth ? *aDefinition.mCollisionWidth : mWidth + aDefinition.mCollisionWidthDelta, mHeight};
}

const ProjectileDefinition &Projectile::GetDefinition() const {
  return *GetType();
}

void Projectile::ReplaceWith(std::unique_ptr<Projectile> theProjectile) {
  *theProjectile = *this;
  mAttachmentID = AttachmentID::ATTACHMENTID_NULL;
  mBoard->mProjectiles.Replace(*this, std::move(theProjectile));
}
