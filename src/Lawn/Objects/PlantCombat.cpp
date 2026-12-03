#include <algorithm>
#include <array>
#include <optional>

#include "Common/ConstEnums.hpp"
#include "Gameplay/Board.hpp"
#include "Gameplay/Challenge.hpp"
#include "Gameplay/Cutscene.hpp"
#include "Gameplay/ZenGarden.hpp"
#include "Graphics/ReanimationLawn.hpp"
#include "LawnApp.hpp"
#include "Objects/GridItem.hpp"
#include "Objects/Plant.hpp"
#include "Objects/PlantDefinition.hpp"
#include "Objects/Zombie.hpp"
#include "Objects/ZombieDefinition.hpp"
#include "SexyAppFramework/Common.hpp"
#include "SexyAppFramework/Point.hpp"
#include "SexyAppFramework/Rect.hpp"
#include "System/Achievements.hpp"
#include "TodLib/Attachment.hpp"
#include "TodLib/EffectSystem.hpp"
#include "TodLib/Reanimator.hpp"
#include "TodLib/TodCommon.hpp"
#include "TodLib/TodDebug.hpp"
#include "TodLib/TodFoley.hpp"

using namespace Sexy;

unsigned int Plant::GetDamageRangeFlags(PlantWeapon /*unused*/) {
  return GetDefinition().mDamageRanges;
}

bool Plant::IsSpiky() const {
  return HasTrait(PlantTraits::SPIKY);
}

void Plant::DoRowAreaDamage(int theDamage, unsigned int theDamageFlags) {
  unsigned int const aDamageRangeFlags = GetDamageRangeFlags(PlantWeapon::WEAPON_PRIMARY);
  Rect const aAttackRect = GetPlantAttackRect(PlantWeapon::WEAPON_PRIMARY);

  for (Zombie *aZombie : mBoard->Zombies()) {
    int const aDiffY = aZombie->HasTrait(ZombieTraits::TARGETABLE_IN_ANY_ROW) ? 0 : (aZombie->mRow - mRow);
    if (HasTrait(PlantTraits::TARGETS_ADJACENT_ROWS)) {
      if (aDiffY < -1 || aDiffY > 1) {
        continue;
      }
    } else if (aDiffY != 0) {
      continue;
    }

    if (aZombie->mOnHighGround == IsOnHighGround() && aZombie->EffectedByDamage(aDamageRangeFlags)) {
      Rect const aZombieRect = aZombie->GetZombieRect();
      if (GetRectOverlap(aAttackRect, aZombieRect) > 0) {
        int aDamage = theDamage;
        if (aZombie->IsVehicle() &&
            TestBit(theDamageFlags, DamageFlags::DAMAGE_SPIKE)) {
          aDamage = 1800;

          OnVehicleHit();
        }

        aZombie->TakeDamage(aDamage, theDamageFlags);
        mApp->PlayFoley(FoleyType::FOLEY_SPLAT);
      }
    }
  }
}

bool Plant::FindTargetAndFire(int theRow, PlantWeapon thePlantWeapon) {
  Zombie *aZombie = FindTargetZombie(theRow, thePlantWeapon);
  if (aZombie == nullptr) {
    return false;
  }

  EndBlink();
  if (!StartShooting(thePlantWeapon)) {
    Fire(aZombie, theRow, thePlantWeapon);
  }

  return true;
}

bool Plant::StartShooting(PlantWeapon /*unused*/) {
  const Reanimation *aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID);
  Reanimation *aHeadReanim = mApp->ReanimationTryToGet(mHeadReanimID);
  const PlantShotTiming &aTiming = GetDefinition().mShotTiming;
  if (aHeadReanim && aHeadReanim->TrackExists("anim_shooting")) {
    aHeadReanim->StartBlend(20);
    aHeadReanim->mLoopType = ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD;
    aHeadReanim->mAnimRate = aTiming.mHeadRate;
    aHeadReanim->SetFramesForLayer("anim_shooting");

    mShootingCounter = aTiming.mHeadCounter;
    return true;
  }
  if (aTiming.mAlwaysAnimateBody || (aBodyReanim && aBodyReanim->TrackExists("anim_shooting"))) {
    PlayBodyReanim("anim_shooting", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 20, aTiming.mBodyRate);
    mShootingCounter = aTiming.mBodyCounter;
    return true;
  }
  return false;
}

void Plant::Launch() {
  FindTargetAndFire(mRow, PlantWeapon::WEAPON_PRIMARY);
}

void Plant::UpdateShooter() {
  mLaunchCounter--;
  if (mLaunchCounter <= 0) {
    mLaunchCounter = mLaunchRate - Sexy::Rand(15);
    Launch();
  }

  const PlantShotTiming &aTiming = GetDefinition().mShotTiming;
  if (aTiming.mRepeatCounter > 0 && mLaunchCounter == aTiming.mRepeatCounter) {
    FindTargetAndFire(mRow, PlantWeapon::WEAPON_PRIMARY);
    if (aTiming.mRepeatRearShot) {
      FindTargetAndFire(mRow, PlantWeapon::WEAPON_SECONDARY);
    }
  }
}

void Plant::UpdateShooting() {
  if (NotOnGround() || mShootingCounter == 0) {
    return;
  }

  mShootingCounter--;
  AddShootingParticles();

  if (GetDefinition().mShotTiming.mFireCounters[0] > 0) {
    FireMidAnimation();
  } else if (mShootingCounter == 1) {
    FireAtEndOfAnimation();
    return;
  }

  if (mShootingCounter == 0 && !ReturnToIdleAfterShooting()) {
    // Check again on the next frame.
    mShootingCounter = 1;
  }
}

void Plant::AddShootingParticles() {
  const PlantShotTiming &aTiming = GetDefinition().mShotTiming;
  if (aTiming.mParticle == ParticleEffect::PARTICLE_NONE || mShootingCounter <= 0 ||
      std::ranges::find(aTiming.mParticleCounters, mShootingCounter) == aTiming.mParticleCounters.end()) {
    return;
  }

  int const aRenderPosition = Board::MakeRenderOrder(RenderLayer::RENDER_LAYER_PARTICLE, mRow, 0);
  AddAttachedParticle(mX + aTiming.mParticleX, mY + aTiming.mParticleY, aRenderPosition, aTiming.mParticle);
}

void Plant::FireMidAnimation() {
  const PlantShotTiming &aTiming = GetDefinition().mShotTiming;
  if (mShootingCounter <= 0 ||
      std::ranges::find(aTiming.mFireCounters, mShootingCounter) == aTiming.mFireCounters.end()) {
    return;
  }

  Zombie *aZombie = aTiming.mRetarget ? FindTargetZombie(mRow, PlantWeapon::WEAPON_PRIMARY) : nullptr;
  if (!aTiming.mRetarget || aZombie) {
    Fire(aZombie, mRow, PlantWeapon::WEAPON_PRIMARY);
  }
}

void Plant::FireAtEndOfAnimation() {
  Fire(nullptr, mRow, PlantWeapon::WEAPON_PRIMARY);
}

void Plant::PlayHeadIdle(Reanimation *theHeadReanim, const Reanimation *theBodyReanim, const char *theTrackName) {
  theHeadReanim->StartBlend(20);
  theHeadReanim->mLoopType = ReanimLoopType::REANIM_LOOP;
  theHeadReanim->SetFramesForLayer(theTrackName);
  theHeadReanim->mAnimRate = theBodyReanim->mAnimRate;
  theHeadReanim->mAnimTime = theBodyReanim->mAnimTime;
}

bool Plant::ReturnToIdleAfterShooting() {
  const Reanimation *aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID);
  Reanimation *aHeadReanim = mApp->ReanimationTryToGet(mHeadReanimID);
  Reanimation const *aShootingReanim = aHeadReanim ? aHeadReanim : aBodyReanim;
  if (aShootingReanim == nullptr || aShootingReanim->mLoopCount <= 0) {
    return false;
  }

  if (aHeadReanim) {
    PlayHeadIdle(aHeadReanim, aBodyReanim, "anim_head_idle");
  } else {
    PlayIdleAnim(aBodyReanim->mDefinition->mFPS);
  }
  return true;
}

void Plant::Fire(Zombie *theTargetZombie, int theRow, PlantWeapon thePlantWeapon) {
  const PlantDefinition &aDefinition = GetDefinition();
  const auto &aShot = thePlantWeapon == PlantWeapon::WEAPON_SECONDARY && aDefinition.mSecondaryShot ? aDefinition.mSecondaryShot : aDefinition.mShot;
  TOD_ASSERT(aShot);
  if (!aShot) {
    return;
  }

  mApp->PlayFoley(FoleyType::FOLEY_THROW);
  if (aShot->mExtraLaunchSound) {
    mApp->PlayFoley(*aShot->mExtraLaunchSound);
  }

  Point aOrigin(mX + aShot->mOriginX, mY + aShot->mOriginY);
  if (aShot->mFollowsPeaHead) {
    int aOffsetX = 0;
    int aOffsetY = 0;
    GetPeaHeadOffset(aOffsetX, aOffsetY);
    aOrigin.mX += HasTrait(PlantTraits::FACES_LEFT) ? -aOffsetX : aOffsetX;
    aOrigin.mY += aOffsetY;
  }
  if (mBoard->mGrid.GetFlowerPotAt(mPlantCol, mRow)) {
    aOrigin.mY -= 5;
  }

  AddMuzzleParticle(aOrigin);

  Projectile *aProjectile = mBoard->AddProjectile(aOrigin.mX, aOrigin.mY, mRenderOrder - 1, theRow, aShot->mProjectileType);
  aProjectile->mDamageRangeFlags = GetDamageRangeFlags(thePlantWeapon);
  LaunchProjectile(*aProjectile, aOrigin, theTargetZombie, theRow, thePlantWeapon);
}

void Plant::AddMuzzleParticle(Point theOrigin) {
  if (const auto &aMuzzle = GetDefinition().mMuzzle) {
    int const aRenderPosition = Board::MakeRenderOrder(RenderLayer::RENDER_LAYER_LAWN_MOWER, mRow, 1);
    mApp->AddTodParticle(theOrigin.mX + aMuzzle->mOffsetX, theOrigin.mY + 13, aRenderPosition, aMuzzle->mEffect);
  }
}

void Plant::LaunchProjectile(Projectile & /*unused*/, Point /*unused*/, Zombie * /*unused*/, int /*unused*/, PlantWeapon /*unused*/) {
}

bool Plant::AdjustReach(Zombie * /*unused*/, Rect & /*unused*/, int & /*unused*/) {
  return true;
}

Zombie *Plant::FindTargetZombie(int theRow, PlantWeapon thePlantWeapon) {
  unsigned int const aDamageRangeFlags = GetDamageRangeFlags(thePlantWeapon);
  Rect const aAttackRect = GetPlantAttackRect(thePlantWeapon);
  int aHighestWeight = 0;
  Zombie *aBestZombie = nullptr;

  for (Zombie *aZombie : mBoard->Zombies()) {
    if (!IsInTargetRow(aZombie, theRow) || !aZombie->EffectedByDamage(aDamageRangeFlags) || !IsZombieInReach(aZombie, aAttackRect)) {
      continue;
    }

    int const aWeight = GetTargetWeight(aZombie);
    if (aBestZombie == nullptr || aWeight > aHighestWeight) {
      aHighestWeight = aWeight;
      aBestZombie = aZombie;
    }
  }

  return aBestZombie;
}

// These shots travel through portals, so what they reach doesn't follow from the plant's row and attack rect.
bool Plant::ShootsThroughPortals() const {
  return mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_PORTAL_COMBAT &&
         HasTrait(PlantTraits::SHOOTS_THROUGH_PORTALS);
}

bool Plant::IsInTargetRow(Zombie *theZombie, int theRow) {
  if (HasTrait(PlantTraits::TARGETS_LIVE_UNGRABBED_ZOMBIES) &&
      (!theZombie->mHasHead || theZombie->IsTangleKelpTarget())) {
    return false;
  }

  if (HasTrait(PlantTraits::TARGETS_ANY_ROW)) {
    return true;
  }

  int const aRowDeviation = theZombie->HasTrait(ZombieTraits::TARGETABLE_IN_ANY_ROW) ? 0 : theZombie->mRow - theRow;
  if (HasTrait(PlantTraits::TARGETS_ADJACENT_ROWS)) {
    return aRowDeviation >= -1 && aRowDeviation <= 1;
  }

  if (ShootsThroughPortals()) {
    return mBoard->mChallenge->mPortalCombat.CanTargetZombieWithPortals(this, theZombie);
  }

  return aRowDeviation == 0;
}

bool Plant::IsZombieInReach(Zombie *theZombie, Rect theAttackRect) {
  int aExtraRange = 0;
  if (!AdjustReach(theZombie, theAttackRect, aExtraRange)) {
    return false;
  }

  if (HasTrait(PlantTraits::EXPLOSIVE_BOWLING) && theZombie->mZombiePhase == ZombiePhase::PHASE_POLEVAULTER_IN_VAULT) {
    return false;
  }

  return ShootsThroughPortals() || GetRectOverlap(theAttackRect, theZombie->GetZombieRect()) >= -aExtraRange;
}

// The zombie with the highest weight is targeted: the closest one for a cattail, the leftmost one otherwise.
int Plant::GetTargetWeight(Zombie *theZombie) {
  Rect const aZombieRect = theZombie->GetZombieRect();
  if (!HasTrait(PlantTraits::TARGETS_ANY_ROW)) {
    return -aZombieRect.mX;
  }

  int aWeight = static_cast<int>(-Distance2D(mX + 40.0f, mY + 40.0f, aZombieRect.mX + aZombieRect.mWidth / 2.0f,
                                             aZombieRect.mY + aZombieRect.mHeight / 2.0f));
  if (theZombie->IsFlying()) {
    aWeight += 10000;
  }
  return aWeight;
}

Rect Plant::GetPlantAttackRect(PlantWeapon /*unused*/) {
  if (mApp->IsWallnutBowlingLevel()) {
    return {mX, mY, mWidth - 20, mHeight};
  }

  const PlantAttackArea &aArea = GetDefinition().mAttackArea;
  if (aArea.mBehind) {
    return {0, mY, mX, mHeight};
  }
  if (aArea.mAbsolute) {
    return {aArea.mX, aArea.mY, aArea.mWidth, aArea.mHeight};
  }

  int const aWidth = aArea.mUsePlantWidth ? mWidth + aArea.mWidth : aArea.mWidth;
  int const aHeight = aArea.mHeight > 0 ? aArea.mHeight : mHeight;
  return {mX + aArea.mX, mY + aArea.mY, aWidth, aHeight};
}
