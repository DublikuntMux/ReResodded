#include "Objects/ZombieArmor.hpp"

#include <algorithm>

#include "Common/ConstEnums.hpp"
#include "Common/Resources.hpp"
#include "LawnApp.hpp"
#include "Objects/Zombie.hpp"
#include "Objects/ZombieRenderer.hpp"
#include "Save/SaveContext.hpp"
#include "TodLib/Reanimator.hpp"
#include "TodLib/TodCommon.hpp"
#include "TodLib/TodDebug.hpp"
#include "TodLib/TodFoley.hpp"
#include "TodLib/TodParticle.hpp"

using namespace Sexy;

void ZombieArmor::DropShield(Zombie &theZombie, unsigned int theDamageFlags) {
  if (mShieldType == ShieldType::SHIELDTYPE_NONE) {
    return;
  }

  if (mShieldType == ShieldType::SHIELDTYPE_DOOR) {
    DetachShield(theZombie);
    if (!TestBit(theDamageFlags, static_cast<int>(DamageFlags::DAMAGE_DOESNT_LEAVE_BODY))) {
      float aPosX = 0.0f;
      float aPosY = 0.0f;
      theZombie.GetTrackPosition("anim_screendoor", aPosX, aPosY);
      TodParticleSystem *aParticle =
          theZombie.mApp->AddTodParticle(aPosX, aPosY, theZombie.mRenderOrder + 1, ParticleEffect::PARTICLE_ZOMBIE_DOOR);
      theZombie.OverrideParticleScale(aParticle);
    }
  } else if (mShieldType == ShieldType::SHIELDTYPE_NEWSPAPER) {
    theZombie.StopEating();
    if (theZombie.mYuckyFace) {
      theZombie.ShowYuckyFace(false);
      theZombie.mYuckyFace = false;
      theZombie.mYuckyFaceCounter = 0;
    }

    theZombie.mZombiePhase = ZombiePhase::PHASE_NEWSPAPER_MADDENING;
    theZombie.PlayZombieReanim("anim_gasp", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 10, 8.0f);
    DetachShield(theZombie);

    if (!TestBit(theDamageFlags, static_cast<int>(DamageFlags::DAMAGE_DOESNT_LEAVE_BODY))) {
      float aPosX = 0.0f;
      float aPosY = 0.0f;
      theZombie.GetTrackPosition("Zombie_paper_paper", aPosX, aPosY);
      TodParticleSystem *aParticle =
          theZombie.mApp->AddTodParticle(aPosX, aPosY, theZombie.mRenderOrder + 1, ParticleEffect::PARTICLE_ZOMBIE_NEWSPAPER);
      theZombie.OverrideParticleScale(aParticle);
    }

    if (!TestBit(theDamageFlags, static_cast<int>(DamageFlags::DAMAGE_DOESNT_LEAVE_BODY)) &&
        !TestBit(theDamageFlags, static_cast<int>(DamageFlags::DAMAGE_BYPASSES_SHIELD))) {
      theZombie.mApp->PlayFoley(FoleyType::FOLEY_NEWSPAPER_RIP);
      theZombie.AddAttachedReanim(-11, 0, ReanimationType::REANIM_ZOMBIE_SURPRISE);
    }
  } else if (mShieldType == ShieldType::SHIELDTYPE_LADDER) {
    DetachShield(theZombie);
    if (!TestBit(theDamageFlags, static_cast<int>(DamageFlags::DAMAGE_DOESNT_LEAVE_BODY))) {
      float const aPosX = theZombie.mPosX + 31.0f;
      float const aPosY = theZombie.mPosY + 80.0f;
      TodParticleSystem *aParticle =
          theZombie.mApp->AddTodParticle(aPosX, aPosY, theZombie.mRenderOrder + 1, ParticleEffect::PARTICLE_ZOMBIE_LADDER);
      theZombie.OverrideParticleScale(aParticle);
    }
  }

  mShieldType = ShieldType::SHIELDTYPE_NONE;
}

int ZombieArmor::TakeShieldDamage(Zombie &theZombie, int theDamage, unsigned int theDamageFlags) {
  if (!TestBit(theDamageFlags, static_cast<int>(DamageFlags::DAMAGE_DOESNT_CAUSE_FLASH))) {
    mShieldJustGotShotCounter = 25;
    theZombie.mJustGotShotCounter = std::max(theZombie.mJustGotShotCounter, 0);
  }

  if (!TestBit(theDamageFlags, static_cast<int>(DamageFlags::DAMAGE_DOESNT_CAUSE_FLASH)) &&
      !TestBit(theDamageFlags, static_cast<int>(DamageFlags::DAMAGE_HITS_SHIELD_AND_BODY))) {
    mShieldRecoilCounter = 12;
    if (mShieldType == ShieldType::SHIELDTYPE_DOOR || mShieldType == ShieldType::SHIELDTYPE_LADDER) {
      theZombie.mApp->PlayFoley(FoleyType::FOLEY_SHIELD_HIT);
    }
  }

  int const aDamageIndexBeforeDamage = GetShieldDamageIndex();
  int const aDamageActual = std::min(mShieldHealth, theDamage);
  int const aDamageRemaining = theDamage - aDamageActual;
  mShieldHealth -= aDamageActual;
  if (mShieldHealth == 0) {
    DropShield(theZombie, theDamageFlags);
    return aDamageRemaining;
  }

  int const aDamageIndexAfterDamage = GetShieldDamageIndex();
  if (aDamageIndexAfterDamage != aDamageIndexBeforeDamage) {
    Reanimation *aBodyReanim = theZombie.mApp->ReanimationTryToGet(theZombie.mBodyReanimID);
    if (mShieldType == ShieldType::SHIELDTYPE_DOOR && aDamageIndexAfterDamage == 1) {
      TOD_ASSERT(aBodyReanim);
      aBodyReanim->SetImageOverride("anim_screendoor", IMAGE_REANIM_ZOMBIE_SCREENDOOR2);
    } else if (mShieldType == ShieldType::SHIELDTYPE_DOOR && aDamageIndexAfterDamage == 2) {
      TOD_ASSERT(aBodyReanim);
      aBodyReanim->SetImageOverride("anim_screendoor", IMAGE_REANIM_ZOMBIE_SCREENDOOR3);
    } else if (mShieldType == ShieldType::SHIELDTYPE_NEWSPAPER && aDamageIndexAfterDamage == 1) {
      TOD_ASSERT(aBodyReanim);
      aBodyReanim->SetImageOverride("Zombie_paper_paper", IMAGE_REANIM_ZOMBIE_PAPER_PAPER2);
    } else if (mShieldType == ShieldType::SHIELDTYPE_NEWSPAPER && aDamageIndexAfterDamage == 2) {
      TOD_ASSERT(aBodyReanim);
      aBodyReanim->SetImageOverride("Zombie_paper_paper", IMAGE_REANIM_ZOMBIE_PAPER_PAPER3);
    } else if (mShieldType == ShieldType::SHIELDTYPE_LADDER && aDamageIndexAfterDamage == 1) {
      TOD_ASSERT(aBodyReanim);
      aBodyReanim->SetImageOverride("Zombie_ladder_1", IMAGE_REANIM_ZOMBIE_LADDER_1_DAMAGE1);
    } else if (mShieldType == ShieldType::SHIELDTYPE_LADDER && aDamageIndexAfterDamage == 2) {
      TOD_ASSERT(aBodyReanim);
      aBodyReanim->SetImageOverride("Zombie_ladder_1", IMAGE_REANIM_ZOMBIE_LADDER_1_DAMAGE2);
    }
  }

  return aDamageRemaining;
}

void ZombieArmor::DropHelm(Zombie &theZombie, unsigned int theDamageFlags) {
  if (mHelmType == HelmType::HELMTYPE_NONE) {
    return;
  }

  ZombieDrawPosition aDrawPos;
  ZombieRenderer::GetDrawPos(theZombie, aDrawPos);
  float aPosX = theZombie.mPosX + aDrawPos.mImageOffsetX + aDrawPos.mHeadX + 14.0f;
  float aPosY = theZombie.mPosY + aDrawPos.mImageOffsetY + aDrawPos.mHeadY + aDrawPos.mBodyY + 18.0f;
  ParticleEffect aEffect = ParticleEffect::PARTICLE_NONE;
  if (mHelmType == HelmType::HELMTYPE_TRAFFIC_CONE) {
    theZombie.GetTrackPosition("anim_cone", aPosX, aPosY);
    theZombie.ReanimShowPrefix("anim_cone", RENDER_GROUP_HIDDEN);
    theZombie.ReanimShowPrefix("anim_hair", RENDER_GROUP_NORMAL);
    aEffect = ParticleEffect::PARTICLE_ZOMBIE_TRAFFIC_CONE;
  } else if (mHelmType == HelmType::HELMTYPE_PAIL) {
    theZombie.GetTrackPosition("anim_bucket", aPosX, aPosY);
    theZombie.ReanimShowPrefix("anim_bucket", RENDER_GROUP_HIDDEN);
    theZombie.ReanimShowPrefix("anim_hair", RENDER_GROUP_NORMAL);
    aEffect = ParticleEffect::PARTICLE_ZOMBIE_PAIL;
  } else if (mHelmType == HelmType::HELMTYPE_FOOTBALL) {
    theZombie.GetTrackPosition("zombie_football_helmet", aPosX, aPosY);
    theZombie.ReanimShowPrefix("zombie_football_helmet", RENDER_GROUP_HIDDEN);
    theZombie.ReanimShowPrefix("anim_hair", RENDER_GROUP_NORMAL);
    aEffect = ParticleEffect::PARTICLE_ZOMBIE_HELMET;
  } else if (mHelmType == HelmType::HELMTYPE_DIGGER) {
    theZombie.GetTrackPosition("Zombie_digger_hardhat", aPosX, aPosY);
    theZombie.ReanimShowTrack("Zombie_digger_hardhat", RENDER_GROUP_HIDDEN);
    aEffect = ParticleEffect::PARTICLE_ZOMBIE_HEADLIGHT;
  } else if (mHelmType == HelmType::HELMTYPE_BOBSLED &&
             !TestBit(theDamageFlags, static_cast<int>(DamageFlags::DAMAGE_DOESNT_LEAVE_BODY))) {
    theZombie.OnHelmLost();
  }

  if (!TestBit(theDamageFlags, static_cast<int>(DamageFlags::DAMAGE_DOESNT_LEAVE_BODY)) &&
      aEffect != ParticleEffect::PARTICLE_NONE) {
    TodParticleSystem *aParticle = theZombie.mApp->AddTodParticle(aPosX, aPosY, theZombie.mRenderOrder + 1, aEffect);
    theZombie.OverrideParticleScale(aParticle);
  }

  mHelmType = HelmType::HELMTYPE_NONE;
}

int ZombieArmor::TakeHelmDamage(Zombie &theZombie, int theDamage, unsigned int theDamageFlags) {
  if (!TestBit(theDamageFlags, static_cast<int>(DamageFlags::DAMAGE_DOESNT_CAUSE_FLASH))) {
    theZombie.mJustGotShotCounter = 25;
  }

  int const aDamageIndexBeforeDamage = GetHelmDamageIndex();
  int const aDamageActual = std::min(mHelmHealth, theDamage);
  int const aDamageRemaining = theDamage - aDamageActual;
  mHelmHealth -= aDamageActual;
  if (TestBit(theDamageFlags, static_cast<int>(DamageFlags::DAMAGE_FREEZE))) {
    theZombie.mStatus.ApplyChill(theZombie, false);
  }
  if (mHelmHealth == 0) {
    DropHelm(theZombie, theDamageFlags);
    return aDamageRemaining;
  }

  int const aDamageIndexAfterDamage = GetHelmDamageIndex();
  if (aDamageIndexBeforeDamage != aDamageIndexAfterDamage) {
    Reanimation *aBodyReanim = theZombie.mApp->ReanimationTryToGet(theZombie.mBodyReanimID);
    if (mHelmType == HelmType::HELMTYPE_TRAFFIC_CONE && aDamageIndexAfterDamage == 1 && aBodyReanim) {
      aBodyReanim->SetImageOverride("anim_cone", IMAGE_REANIM_ZOMBIE_CONE2);
    } else if (mHelmType == HelmType::HELMTYPE_TRAFFIC_CONE && aDamageIndexAfterDamage == 2 && aBodyReanim) {
      aBodyReanim->SetImageOverride("anim_cone", IMAGE_REANIM_ZOMBIE_CONE3);
    } else if (mHelmType == HelmType::HELMTYPE_PAIL && aDamageIndexAfterDamage == 1) {
      aBodyReanim->SetImageOverride("anim_bucket", IMAGE_REANIM_ZOMBIE_BUCKET2);
    } else if (mHelmType == HelmType::HELMTYPE_PAIL && aDamageIndexAfterDamage == 2) {
      TOD_ASSERT(aBodyReanim);
      aBodyReanim->SetImageOverride("anim_bucket", IMAGE_REANIM_ZOMBIE_BUCKET3);
    } else if (mHelmType == HelmType::HELMTYPE_DIGGER && aDamageIndexAfterDamage == 1) {
      TOD_ASSERT(aBodyReanim);
      aBodyReanim->SetImageOverride("Zombie_digger_hardhat", IMAGE_REANIM_ZOMBIE_DIGGER_HARDHAT2);
    } else if (mHelmType == HelmType::HELMTYPE_DIGGER && aDamageIndexAfterDamage == 2) {
      TOD_ASSERT(aBodyReanim);
      aBodyReanim->SetImageOverride("Zombie_digger_hardhat", IMAGE_REANIM_ZOMBIE_DIGGER_HARDHAT3);
    } else if (mHelmType == HelmType::HELMTYPE_FOOTBALL && aDamageIndexAfterDamage == 1) {
      TOD_ASSERT(aBodyReanim);
      aBodyReanim->SetImageOverride("zombie_football_helmet", IMAGE_REANIM_ZOMBIE_FOOTBALL_HELMET2);
    } else if (mHelmType == HelmType::HELMTYPE_FOOTBALL && aDamageIndexAfterDamage == 2) {
      TOD_ASSERT(aBodyReanim);
      aBodyReanim->SetImageOverride("zombie_football_helmet", IMAGE_REANIM_ZOMBIE_FOOTBALL_HELMET3);
    } else if (mHelmType == HelmType::HELMTYPE_WALLNUT && aDamageIndexAfterDamage == 1) {
      Reanimation *aHeadReanim = theZombie.mApp->ReanimationGet(theZombie.mSpecialHeadReanimID);
      aHeadReanim->SetImageOverride("anim_face", IMAGE_REANIM_WALLNUT_CRACKED1);
    } else if (mHelmType == HelmType::HELMTYPE_WALLNUT && aDamageIndexAfterDamage == 2) {
      Reanimation *aHeadReanim = theZombie.mApp->ReanimationGet(theZombie.mSpecialHeadReanimID);
      aHeadReanim->SetImageOverride("anim_face", IMAGE_REANIM_WALLNUT_CRACKED2);
    } else if (mHelmType == HelmType::HELMTYPE_TALLNUT && aDamageIndexAfterDamage == 1) {
      Reanimation *aHeadReanim = theZombie.mApp->ReanimationGet(theZombie.mSpecialHeadReanimID);
      aHeadReanim->SetImageOverride("anim_idle", IMAGE_REANIM_TALLNUT_CRACKED1);
    } else if (mHelmType == HelmType::HELMTYPE_TALLNUT && aDamageIndexAfterDamage == 2) {
      Reanimation *aHeadReanim = theZombie.mApp->ReanimationGet(theZombie.mSpecialHeadReanimID);
      aHeadReanim->SetImageOverride("anim_idle", IMAGE_REANIM_TALLNUT_CRACKED2);
    }
  }
  return aDamageRemaining;
}

int ZombieArmor::TakeFlyingDamage(Zombie &theZombie, int theDamage, unsigned int theDamageFlags) {
  if (!TestBit(theDamageFlags, static_cast<int>(DamageFlags::DAMAGE_DOESNT_CAUSE_FLASH))) {
    theZombie.mJustGotShotCounter = 25;
  }

  int const aDamageActual = std::min(mFlyingHealth, theDamage);
  int const aDamageRemaining = theDamage - aDamageActual;
  mFlyingHealth -= aDamageActual;
  if (mFlyingHealth == 0) {
    theZombie.LandFlyer(theDamageFlags);
  }

  return aDamageRemaining;
}

void ZombieArmor::AttachShield(Zombie &theZombie) const {
  const char *aTrackName = nullptr;
  Reanimation *aBodyReanim = theZombie.mApp->ReanimationTryToGet(theZombie.mBodyReanimID);
  if (mShieldType == ShieldType::SHIELDTYPE_DOOR) {
    ShowDoorArms(theZombie, true);
    theZombie.ReanimShowPrefix("Zombie_outerarm_screendoor", RENDER_GROUP_OVER_SHIELD);
    theZombie.ReanimShowPrefix("Zombie_innerarm_screendoor_hand", RENDER_GROUP_OVER_SHIELD);
    aTrackName = "anim_screendoor";
  } else if (mShieldType == ShieldType::SHIELDTYPE_NEWSPAPER) {
    theZombie.ReanimShowPrefix("Zombie_paper_hands", RENDER_GROUP_OVER_SHIELD);
    aTrackName = "Zombie_paper_paper";
  } else if (mShieldType == ShieldType::SHIELDTYPE_LADDER) {
    theZombie.ReanimShowPrefix("Zombie_outerarm", RENDER_GROUP_OVER_SHIELD);
    aTrackName = "Zombie_ladder_1";
  } else {
    TOD_ASSERT(false);
    return;
  }

  if (aBodyReanim && aTrackName) {
    aBodyReanim->AssignRenderGroupToTrack(aTrackName, RENDER_GROUP_SHIELD);
  }
}

void ZombieArmor::DetachShield(Zombie &theZombie) {
  Reanimation const *aBodyReanim = theZombie.mApp->ReanimationTryToGet(theZombie.mBodyReanimID);
  if (aBodyReanim) {
    if (mShieldType == ShieldType::SHIELDTYPE_DOOR) {
      ShowDoorArms(theZombie, false);
    } else if (mShieldType == ShieldType::SHIELDTYPE_NEWSPAPER) {
      theZombie.ReanimShowPrefix("Zombie_paper_hands", RENDER_GROUP_NORMAL);
    } else if (mShieldType == ShieldType::SHIELDTYPE_LADDER) {
      if (theZombie.mHasArm) {
        theZombie.ReanimShowPrefix("Zombie_outerarm", RENDER_GROUP_NORMAL);
      }

      theZombie.mZombiePhase = ZombiePhase::PHASE_ZOMBIE_NORMAL;
      if (theZombie.mIsEating) {
        theZombie.PlayZombieReanim("anim_eat", ReanimLoopType::REANIM_LOOP, 20, 0.0f);
      } else {
        theZombie.StartWalkAnim(0);
      }
    } else {
      TOD_ASSERT(false);
    }
  }

  mShieldType = ShieldType::SHIELDTYPE_NONE;
  mShieldHealth = 0;
}

void ZombieArmor::ShowDoorArms(Zombie &theZombie, bool theShow) {
  Reanimation *aBodyReanim = theZombie.mApp->ReanimationGet(theZombie.mBodyReanimID);
  if (aBodyReanim) {
    Zombie::SetupDoorArms(aBodyReanim, theShow);
    if (!theZombie.mHasArm) {
      theZombie.ReanimShowPrefix("Zombie_outerarm_lower", RENDER_GROUP_HIDDEN);
      theZombie.ReanimShowPrefix("Zombie_outerarm_hand", RENDER_GROUP_HIDDEN);
    }
  }
}

int ZombieArmor::GetHelmDamageIndex() const {
  if (mHelmHealth < mHelmMaxHealth / 3) {
    return 2;
  }

  if (mHelmHealth < mHelmMaxHealth * 2 / 3) {
    return 1;
  }

  return 0;
}

int ZombieArmor::GetShieldDamageIndex() const {
  if (mShieldHealth < mShieldMaxHealth / 3) {
    return 2;
  }

  if (mShieldHealth < mShieldMaxHealth * 2 / 3) {
    return 1;
  }

  return 0;
}

void ZombieArmor::UpdateHitEffects() {
  if (mShieldJustGotShotCounter > 0) {
    mShieldJustGotShotCounter--;
  }
  if (mShieldRecoilCounter > 0) {
    mShieldRecoilCounter--;
  }
}

float ZombieArmor::GetShieldHitOffset() const {
  float aShieldHitOffset = 0.0f;
  if (mShieldRecoilCounter > 0) {
    aShieldHitOffset = TodAnimateCurveFloat(12, 0, mShieldRecoilCounter, 3.0f, 0.0f, TodCurves::CURVE_LINEAR);
  }
  return aShieldHitOffset;
}

void ZombieArmor::Sync(SaveContext &theContext) {
  SYNC(mShieldJustGotShotCounter);
  SYNC(mShieldRecoilCounter);
  SYNC(mHelmType);
  SYNC(mHelmHealth);
  SYNC(mHelmMaxHealth);
  SYNC(mShieldType);
  SYNC(mShieldHealth);
  SYNC(mShieldMaxHealth);
  SYNC(mFlyingHealth);
  SYNC(mFlyingMaxHealth);
}
