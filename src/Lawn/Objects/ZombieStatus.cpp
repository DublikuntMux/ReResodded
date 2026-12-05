#include "Objects/ZombieStatus.hpp"

#include <algorithm>

#include "Common/ConstEnums.hpp"
#include "Common/Resources.hpp"
#include "Gameplay/Board.hpp"
#include "LawnApp.hpp"
#include "Objects/Zombie.hpp"
#include "Objects/ZombieDefinition.hpp"
#include "Objects/ZombieRenderer.hpp"
#include "Save/SaveContext.hpp"
#include "System/Achievements.hpp"
#include "TodLib/Attachment.hpp"
#include "TodLib/Reanimator.hpp"
#include "TodLib/TodCommon.hpp"
#include "TodLib/TodFoley.hpp"
#include "TodLib/TodParticle.hpp"

using namespace Sexy;

void ZombieStatus::ApplyChill(Zombie &theZombie, bool theIsIceTrap) {
  if (!CanBeChilled(theZombie)) {
    return;
  }

  if (mChilledCounter == 0) {
    theZombie.mApp->PlayFoley(FoleyType::FOLEY_FROZEN);
  }

  int aChillTime = 1000;
  if (theIsIceTrap) {
    aChillTime = 2000;
  }
  mChilledCounter = std::max(aChillTime, mChilledCounter);

  theZombie.UpdateAnimSpeed();
}

bool ZombieStatus::CanBeChilled(Zombie &theZombie) const {
  if (theZombie.HasTrait(ZombieTraits::NO_CHILL) || !theZombie.CanBeChilled()) {
    return false;
  }

  if (theZombie.IsDeadOrDying()) {
    return false;
  }

  if (theZombie.mZombiePhase == ZombiePhase::PHASE_DIGGER_TUNNELING || theZombie.mZombiePhase == ZombiePhase::PHASE_DIGGER_RISING ||
      theZombie.mZombiePhase == ZombiePhase::PHASE_DIGGER_TUNNELING_PAUSE_WITHOUT_AXE ||
      theZombie.mZombiePhase == ZombiePhase::PHASE_DIGGER_RISE_WITHOUT_AXE ||
      theZombie.mZombiePhase == ZombiePhase::PHASE_RISING_FROM_GRAVE || theZombie.mZombiePhase == ZombiePhase::PHASE_DANCER_RISING) {
    return false;
  }

  if (mMindControlled) {
    return false;
  }

  return true;
}

bool ZombieStatus::CanBeFrozen(Zombie &theZombie) const {
  if (!CanBeChilled(theZombie)) {
    return false;
  }

  if (theZombie.mZombiePhase == ZombiePhase::PHASE_POLEVAULTER_IN_VAULT ||
      theZombie.mZombiePhase == ZombiePhase::PHASE_DOLPHIN_INTO_POOL || theZombie.mZombiePhase == ZombiePhase::PHASE_DOLPHIN_IN_JUMP ||
      theZombie.mZombiePhase == ZombiePhase::PHASE_SNORKEL_INTO_POOL || theZombie.IsFlying() ||
      theZombie.mZombiePhase == ZombiePhase::PHASE_IMP_GETTING_THROWN || theZombie.mZombiePhase == ZombiePhase::PHASE_IMP_LANDING ||
      theZombie.mZombiePhase == ZombiePhase::PHASE_BOBSLED_CRASHING ||
      theZombie.mZombiePhase == ZombiePhase::PHASE_JACK_IN_THE_BOX_POPPING ||
      theZombie.mZombiePhase == ZombiePhase::PHASE_SQUASH_RISING || theZombie.mZombiePhase == ZombiePhase::PHASE_SQUASH_FALLING ||
      theZombie.mZombiePhase == ZombiePhase::PHASE_SQUASH_DONE_FALLING) {
    return false;
  }

  return theZombie.CanBeFrozen();
}

void ZombieStatus::RemoveIceTrap(Zombie &theZombie) {
  mIceTrapCounter = 0;
  theZombie.OnThawed();

  theZombie.UpdateAnimSpeed();
  theZombie.StartZombieSound();
}

void ZombieStatus::HitIceTrap(Zombie &theZombie) {
  bool aCold = false;
  if (mChilledCounter > 0 || mIceTrapCounter != 0) {
    aCold = true;
  }

  ApplyChill(theZombie, true);
  if (!CanBeFrozen(theZombie)) {
    return;
  }

  if (theZombie.mInPool) {
    mIceTrapCounter = 300;
  } else if (aCold) {
    mIceTrapCounter = RandRangeInt(300, 400);
  } else {
    mIceTrapCounter = RandRangeInt(400, 600);
  }

  theZombie.StopZombieSound();
  theZombie.OnFrozen();
  if (theZombie.mZombiePhase == ZombiePhase::PHASE_BOSS_HEAD_SPIT) {
    theZombie.mBoard->RemoveParticleByType(ParticleEffect::PARTICLE_ZOMBIE_BOSS_FIREBALL);
  }

  theZombie.TakeDamage(20, GetBit(DamageFlags::DAMAGE_HITS_SHIELD_AND_BODY));
  theZombie.UpdateAnimSpeed();
}

void ZombieStatus::RemoveButter(Zombie &theZombie) {
  theZombie.OnButterRemoved();
  theZombie.UpdateAnimSpeed();
  theZombie.StartZombieSound();
}

void ZombieStatus::ApplyButter(Zombie &theZombie) {
  if (!theZombie.mHasHead || !CanBeFrozen(theZombie)) {
    return;
  }

  if (theZombie.HasTrait(ZombieTraits::NO_BUTTER) || theZombie.IsTangleKelpTarget()) {
    return;
  }

  mButteredCounter = 400;
  Zombie *aZombie = theZombie.mBoard->ZombieTryToGet(theZombie.mRelatedZombieID);
  if (aZombie) {
    aZombie->mRelatedZombieID = ZombieID::ZOMBIEID_NULL;
    theZombie.mRelatedZombieID = ZombieID::ZOMBIEID_NULL;
  }

  theZombie.OnButtered();

  theZombie.UpdateAnimSpeed();
  theZombie.StopZombieSound();
}

void ZombieStatus::RemoveColdEffects(Zombie &theZombie) {
  if (mIceTrapCounter > 0) {
    RemoveIceTrap(theZombie);
  }

  if (mChilledCounter > 0) {
    mChilledCounter = 0;
    theZombie.UpdateAnimSpeed();
  }
}

void ZombieStatus::StartMindControlled(Zombie &theZombie) {
  theZombie.mApp->PlaySample(SOUND_MINDCONTROLLED);
  mMindControlled = true;
  theZombie.mBoard->mMayHaveMindControlledZombies = true;
  theZombie.mLastPortalX = -1;
  theZombie.OnMindControlled();
}

bool ZombieStatus::IsImmobilized() const {
  return mIceTrapCounter > 0 || mButteredCounter > 0;
}

bool ZombieStatus::IsMovingAtChilledSpeed(Zombie &theZombie) const {
  return mChilledCounter > 0 || theZombie.IsChilledByGroup();
}

void ZombieStatus::DrawIceTrap(Zombie &theZombie, Graphics *theGraphics, const ZombieDrawPosition &theDrawPos, bool theFront) {
  const auto &anIceTrap = theZombie.GetDefinition().mIceTrap;
  if (theZombie.mInPool || !anIceTrap) {
    return;
  }

  auto [aOffsetX, aTypeOffsetY, aScale] = *anIceTrap;
  float aOffsetY = theDrawPos.mBodyY + 92.0f;
  if (aTypeOffsetY != 0.0f) {
    aOffsetY += aTypeOffsetY;
  }

  TodDrawImageScaledF(theGraphics, theFront ? IMAGE_ICETRAP : IMAGE_ICETRAP2, aOffsetX, aOffsetY, aScale, aScale);
}

void ZombieStatus::DrawButter(Zombie &theZombie, Graphics *theGraphics, const ZombieDrawPosition &theDrawPos) {
  float aOffsetX = theZombie.mPosX + theDrawPos.mImageOffsetX + theDrawPos.mHeadX + 11.0f;
  float aOffsetY = theZombie.mPosY + theDrawPos.mImageOffsetY + theDrawPos.mHeadY + theDrawPos.mBodyY + 21.0f;
  if (theZombie.mZombiePhase == ZombiePhase::PHASE_NEWSPAPER_MADDENING) {
    theZombie.GetTrackPosition("anim_head_look", aOffsetX, aOffsetY);
  } else if (const char *aHeadTrack = theZombie.GetDefinition().mHeadTrack) {
    theZombie.GetTrackPosition(aHeadTrack, aOffsetX, aOffsetY);
  } else if (theZombie.mBodyReanimID != ReanimationID::REANIMATIONID_NULL) {
    theZombie.GetTrackPosition("anim_head1", aOffsetX, aOffsetY);
  }
  aOffsetX -= theZombie.mPosX + 29.0f;
  aOffsetY -= theZombie.mPosY + 36.0f;

  auto [aTypeOffsetX, aTypeOffsetY, aScale] = theZombie.GetDefinition().mButter;
  if (aTypeOffsetX != 0.0f) {
    aOffsetX += aTypeOffsetX;
  }
  if (aTypeOffsetY != 0.0f) {
    aOffsetY += aTypeOffsetY;
  }

  TodDrawImageScaledF(theGraphics, IMAGE_REANIM_CORNPULT_BUTTER_SPLAT, aOffsetX, aOffsetY, aScale, aScale);
}

void ZombieStatus::Update(Zombie &theZombie) {
  if (mIceTrapCounter > 0) {
    mIceTrapCounter--;
    if (mIceTrapCounter == 0) {
      RemoveIceTrap(theZombie);
      theZombie.AddAttachedParticle(75, 106, ParticleEffect::PARTICLE_ICE_TRAP_RELEASE);
    }
  }
  if (mChilledCounter > 0) {
    mChilledCounter--;
    if (mChilledCounter == 0) {
      theZombie.UpdateAnimSpeed();
    }
  }
  if (mButteredCounter > 0) {
    mButteredCounter--;
    if (mButteredCounter == 0) {
      RemoveButter(theZombie);
    }
  }
}

void ZombieStatus::Sync(SaveContext &theContext) {
  SYNC(mChilledCounter);
  SYNC(mButteredCounter);
  SYNC(mIceTrapCounter);
  SYNC(mMindControlled);
}
