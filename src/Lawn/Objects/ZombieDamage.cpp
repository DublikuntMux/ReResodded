#include <algorithm>
#include <array>
#include <optional>

#include "Common/ConstEnums.hpp"
#include "Common/GameConstants.hpp"
#include "Common/Resources.hpp"
#include "Gameplay/AdventureLevels.hpp"
#include "Gameplay/Board.hpp"
#include "Gameplay/Challenge.hpp"
#include "Gameplay/Cutscene.hpp"
#include "Gameplay/GameModes.hpp"
#include "Gameplay/LawnGridSize.hpp"
#include "LawnApp.hpp"
#include "Objects/CoinType.hpp"
#include "Objects/GridItem.hpp"
#include "Objects/LawnMower.hpp"
#include "Objects/Plant.hpp"
#include "Objects/Projectile.hpp"
#include "Objects/Zombie.hpp"
#include "Objects/ZombieDefinition.hpp"
#include "Objects/ZombieRenderer.hpp"
#include "Objects/Zombies/AllZombies.hpp"
#include "Save/PlayerInfo.hpp"
#include "SexyAppFramework/Common.hpp"
#include "SexyAppFramework/Rect.hpp"
#include "System/Achievements.hpp"
#include "System/Music.hpp"
#include "TodLib/Attachment.hpp"
#include "TodLib/Reanimator.hpp"
#include "TodLib/TodCommon.hpp"
#include "TodLib/TodFoley.hpp"
#include "TodLib/TodParticle.hpp"
#include "Widget/AlmanacDialog.hpp"
#include "Widget/ZombatarWidget.hpp"

using namespace Sexy;

bool Zombie::CanLoseBodyParts() const {
  return !HasTrait(ZombieTraits::KEEPS_BODY_PARTS) &&
         mZombieHeight != ZombieHeight::HEIGHT_ZOMBIQUARIUM && !IsFlying() && !IsBobsledTeamWithSled();
}

void Zombie::DropHead(unsigned int theDamageFlags) {
  if (!CanLoseBodyParts() || !mHasHead) {
    return;
  }

  if (mStatus.mButteredCounter > 0) {
    mStatus.mButteredCounter = 0;
    UpdateAnimSpeed();
  }

  mHasHead = false;
  SetupReanimForLostHead();
  if (TestBit(theDamageFlags, DamageFlags::DAMAGE_DOESNT_LEAVE_BODY)) {
    return;
  }

  mCosmetics.RemoveZombatar(*this);

  if (IsZombotany()) {
    mApp->ReanimationGet(mSpecialHeadReanimID)->ReanimationDie();
    mSpecialHeadReanimID = ReanimationID::REANIMATIONID_NULL;
    return;
  }

  int const aRenderOrder = mRenderOrder + GetDefinition().mHeadParticleLayer;
  ZombieDrawPosition aDrawPos;
  ZombieRenderer::GetDrawPos(*this, aDrawPos);
  float aPosX = mPosX + aDrawPos.mImageOffsetX + aDrawPos.mHeadX + 11.0f;
  float aPosY = mPosY + aDrawPos.mImageOffsetY + aDrawPos.mHeadY + aDrawPos.mBodyY + 21.0f;
  if (mBodyReanimID != ReanimationID::REANIMATIONID_NULL) {
    GetTrackPosition("anim_head1", aPosX, aPosY);
  }

  ParticleEffect const aEffect = GetHeadParticleEffect();
  OnDropHead(theDamageFlags);

  TodParticleSystem *aParticle = mApp->AddTodParticle(aPosX, aPosY, aRenderOrder, aEffect);
  OverrideParticleColor(aParticle);
  OverrideParticleScale(aParticle);
  if (aParticle) {
    HideFaceDecorations();
    if (const auto *aHeadImage = GetDefinition().mDroppedHeadImage) {
      aParticle->OverrideImage(nullptr, *aHeadImage);
    }
  }

  Reanimation *aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID);
  if (mBoard->mDebug.mMustacheMode && aBodyReanim->TrackExists("Zombie_mustache")) {
    DropMustache(aBodyReanim, aPosX, aPosY, aRenderOrder);
  }
  if (mBoard->mDebug.mFutureMode) {
    DropSunglasses(aBodyReanim, aPosX, aPosY, aRenderOrder);
  }
  if (mBoard->mDebug.mPinataMode && mZombiePhase != ZombiePhase::PHASE_ZOMBIE_MOWERED) {
    mApp->AddTodParticle(aPosX, aPosY, aRenderOrder, ParticleEffect::PARTICLE_ZOMBIE_PINATA);
    OverrideParticleScale(aParticle);
  }

  mApp->PlayFoley(FoleyType::FOLEY_LIMBS_POP);
}

ParticleEffect Zombie::GetHeadParticleEffect() const {
  ParticleEffect const aEffect = GetDefinition().mHeadParticle;
  if (aEffect != ParticleEffect::PARTICLE_NONE) {
    return aEffect;
  }

  if (mZombiePhase == ZombiePhase::PHASE_ZOMBIE_MOWERED) {
    return ParticleEffect::PARTICLE_MOWERED_ZOMBIE_HEAD;
  }
  return mInPool ? ParticleEffect::PARTICLE_ZOMBIE_HEAD_POOL : ParticleEffect::PARTICLE_ZOMBIE_HEAD;
}

void Zombie::HideFaceDecorations() {
  if (const char *aTrack = GetDefinition().mFaceDecoration) {
    ReanimShowPrefix("Zombie_disco_chops", RENDER_GROUP_HIDDEN);
    ReanimShowPrefix(aTrack, RENDER_GROUP_HIDDEN);
  }
}

void Zombie::DropMustache(Reanimation *theBodyReanim, float thePosX, float thePosY, int theRenderOrder) {
  ReanimShowPrefix("Zombie_mustache", RENDER_GROUP_HIDDEN);

  TodParticleSystem *aParticle =
      mApp->AddTodParticle(thePosX, thePosY, theRenderOrder, ParticleEffect::PARTICLE_ZOMBIE_MUSTACHE);
  OverrideParticleColor(aParticle);
  OverrideParticleScale(aParticle);

  Image *aMustacheImage = theBodyReanim->GetImageOverride("Zombie_mustache");
  if (aParticle && aMustacheImage) {
    aParticle->OverrideImage(nullptr, aMustacheImage);
  }
}

void Zombie::DropSunglasses(Reanimation *theBodyReanim, float thePosX, float thePosY, int theRenderOrder) {
  // In the order of the particle's frames.
  const std::array aSunglassesHeads = {
      IMAGE_REANIM_ZOMBIE_HEAD_SUNGLASSES1,
      IMAGE_REANIM_ZOMBIE_HEAD_SUNGLASSES2,
      IMAGE_REANIM_ZOMBIE_HEAD_SUNGLASSES3,
      IMAGE_REANIM_ZOMBIE_HEAD_SUNGLASSES4,
  };

  Image *aHeadImage = theBodyReanim->GetImageOverride("anim_head1");
  const auto aSunglasses = std::ranges::find(aSunglassesHeads, aHeadImage);
  if (aHeadImage == nullptr || aSunglasses == aSunglassesHeads.end()) {
    return;
  }

  TodParticleSystem *aParticle =
      mApp->AddTodParticle(thePosX, thePosY, theRenderOrder, ParticleEffect::PARTICLE_ZOMBIE_SUNGLASS);
  OverrideParticleColor(aParticle);
  OverrideParticleScale(aParticle);
  if (aParticle) {
    aParticle->OverrideFrame(nullptr, static_cast<int>(aSunglasses - aSunglassesHeads.begin()));
  }
}

void Zombie::DropArm(unsigned int theDamageFlags) {
  if (!CanLoseBodyParts()) {
    return;
  }
  if (mArmor.mShieldType == ShieldType::SHIELDTYPE_DOOR || mArmor.mShieldType == ShieldType::SHIELDTYPE_NEWSPAPER) {
    return;
  }
  if (mZombiePhase == ZombiePhase::PHASE_SNORKEL_INTO_POOL || mZombiePhase == ZombiePhase::PHASE_DOLPHIN_WALKING ||
      mZombiePhase == ZombiePhase::PHASE_DOLPHIN_INTO_POOL || mZombiePhase == ZombiePhase::PHASE_DOLPHIN_RIDING ||
      mZombiePhase == ZombiePhase::PHASE_DOLPHIN_IN_JUMP || mZombiePhase == ZombiePhase::PHASE_NEWSPAPER_READING) {
    return;
  }
  if (!mHasArm) {
    return;
  }

  mHasArm = false;
  SetupReanimForLostArm(theDamageFlags);
  mApp->PlayFoley(FoleyType::FOLEY_LIMBS_POP);
}

void Zombie::UpdateDamageStates(unsigned int theDamageFlags) {
  if (!CanLoseBodyParts()) {
    return;
  }

  if (mHasArm && mBodyHealth < 2 * mBodyMaxHealth / 3 && mBodyHealth > 0) {
    DropArm(theDamageFlags);
  }

  if (mHasHead && mBodyHealth < mBodyMaxHealth / 3) {
    DropHead(theDamageFlags);
    DropLoot();
    StopZombieSound();

    if (mBoard->mCompletion.HasLevelAwardDropped()) {
      PlayDeathAnim(theDamageFlags);
    }

    if (mZombiePhase == ZombiePhase::PHASE_SNORKEL_WALKING_IN_POOL) {
      DieNoLoot();
    }
  }
}

void Zombie::UpdateBurn() {
  mPhaseCounter--;
  if (mPhaseCounter == 0) {
    DieWithLoot();
  }
}

bool Zombie::TrySpawnLevelAward() {
  if (!CanSpawnLevelAward()) {
    return false;
  }

  mBoard->mCompletion.mLevelAwardSpawned = true;
  mApp->mBoardResult = BoardResult::BOARDRESULT_WON;

  Rect const aZombieRect = GetZombieRect();
  int const aCenterX = aZombieRect.mX + aZombieRect.mWidth / 2;
  int const aCenterY = aZombieRect.mY + aZombieRect.mHeight / 2;

  if (!mBoard->mCompletion.IsSurvivalStageWithRepick()) {
    mBoard->RemoveAllZombies();
  }

  CoinType aCoinType;
  if (mApp->IsScaryPotterLevel() && !mBoard->mCompletion.IsFinalScaryPotterStage()) {
    mBoard->mChallenge->PuzzlePhaseComplete(mBoard->mGrid.PixelToGridXKeepOnBoard(static_cast<int>(mPosX + 75), static_cast<int>(mPosY)), mRow);
  } else if (mApp->IsAdventureMode() && mBoard->mLevel <= NUM_LEVELS) {
    aCoinType = GetAdventureAward();
  } else if (mBoard->mCompletion.IsSurvivalStageWithRepick()) {
    mBoard->mCompletion.FadeOutLevel();
  } else if (mBoard->mCompletion.IsLastStandStageWithRepick()) {
    mBoard->mCompletion.FadeOutLevel();
    mApp->PlayFoley(FoleyType::FOLEY_SPAWN_SUN);
    for (int i = 0; i < 10; i++) {
      mBoard->AddCoin(aCenterX + i * 5, aCenterY, CoinType::Of<Coins::Sun>(), CoinMotion::COIN_MOTION_COIN);
    }
  } else if (!mApp->IsAdventureMode()) {
    aCoinType = GetChallengeAward();
  } else {
    aCoinType = CoinType::Of<Coins::AwardMoneyBag>();
  }

  if (aCoinType) {
    CoinMotion const aCoinMotion = GetDefinition().mAwardMotion;
    mApp->PlayFoley(FoleyType::FOLEY_SPAWN_SUN);
    mBoard->AddCoin(aCenterX, aCenterY, aCoinType, aCoinMotion);
  }

  mDroppedLoot = true;
  return true;
}

bool Zombie::CanSpawnLevelAward() {
  if (!IsOnBoard() || mBoard->mCompletion.HasLevelAwardDropped() || mBoard->mCompletion.mLevelComplete || mDroppedLoot) {
    return false;
  }

  if (mApp->IsFinalBossLevel()) {
    if (!Is<Zombies::Boss>()) {
      return false;
    }
  } else if (mApp->IsScaryPotterLevel()) {
    if (!mBoard->mChallenge->mScaryPotter.IsCompleted()) {
      return false;
    }
  } else if (mApp->HasTrait(GameModeTraits::CONTINUOUS) || mBoard->mWaves.mCurrentWave < mBoard->mWaves.mNumWaves ||
             mBoard->AreEnemyZombiesOnScreen()) {
    return false;
  }

  return !mApp->IsWhackAZombieLevel() || mBoard->mWaves.mZombieCountDown <= 0;
}

CoinType Zombie::GetAdventureAward() {
  const AdventureLevel &aLevel = GetAdventureLevel(mBoard->mLevel);
  return mApp->HasFinishedAdventure() && !aLevel.EndsWithNote() ? CoinType::Of<Coins::AwardMoneyBag>() : aLevel.GetAwardCoin();
}

CoinType Zombie::GetChallengeAward() {
  if (mApp->HasBeatenChallenge(mApp->mGameMode)) {
    return CoinType::Of<Coins::AwardMoneyBag>();
  }
  if (mApp->TrophiesNeedForGoldSunflower() == 1) {
    return CoinType::Of<Coins::AwardGoldSunflower>();
  }
  return CoinType::Of<Coins::Trophy>();
}

void Zombie::DropLoot() {
  if (!IsOnBoard()) {
    return;
  }

  AlmanacPlayerDefeatedZombie(GetType());
  TrySpawnLevelAward();
  if (mDroppedLoot || mBoard->mCompletion.HasLevelAwardDropped() || !mBoard->mBank.CanDropLoot()) {
    return;
  }

  mDroppedLoot = true;
  if (mApp->IsLittleTroubleLevel() && Rand(4) != 0) {
    return;
  }
  if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_ZOMBIQUARIUM || mApp->IsIZombieLevel()) {
    return;
  }

  Rect const aZombieRect = GetZombieRect();
  int const aCenterX = aZombieRect.mX + aZombieRect.mWidth / 2;
  int const aCenterY = aZombieRect.mY + aZombieRect.mHeight / 4;
  DropCoins(aCenterX, aCenterY);
}

void Zombie::DieWithLoot() {
  DieNoLoot();
  DropLoot();
}

void Zombie::DieNoLoot() {
  StopZombieSound();
  AttachmentDie(mAttachmentID);
  mApp->RemoveReanimation(mBodyReanimID);
  mApp->RemoveReanimation(mRenderer.mMoweredReanimID);
  mApp->RemoveReanimation(mSpecialHeadReanimID);

  if (!mDead && mBoard && IsOnBoard() && mApp->mPlayerInfo && !mStatus.mMindControlled &&
      mApp->mGameScene == GameScenes::SCENE_PLAYING && !mApp->HasTrait(GameModeTraits::GARDEN) && !mApp->IsIZombieLevel()) {
    mApp->mPlayerInfo->RecordZombieKill(GetType());
  }
  mDead = true;
  TrySpawnLevelAward();
  OnDeath();
#if LAWN_DEBUG_TOOLS
  if (mBoard != nullptr && mBoard->mDebug.mDebugSelectedZombie == this) {
    mBoard->mDebug.mDebugSelectedZombie = nullptr;
  }
#endif
}

void Zombie::TakeBodyDamage(int theDamage, unsigned int theDamageFlags) {
  if (!TestBit(theDamageFlags, static_cast<int>(DamageFlags::DAMAGE_DOESNT_CAUSE_FLASH))) {
    mJustGotShotCounter = 25;
  }

  if (TestBit(theDamageFlags, static_cast<int>(DamageFlags::DAMAGE_FREEZE))) {
    mStatus.ApplyChill(*this, false);
  }

  int const aBodyHealthOrigin = mBodyHealth;
  int const aDamageIndexBeforeDamage = GetBodyDamageIndex();
  mBodyHealth -= theDamage;
  int aDamageIndexAfterDamage = GetBodyDamageIndex();
  std::optional<int> aNewDamageIndex;
  if (aDamageIndexBeforeDamage != aDamageIndexAfterDamage) {
    aNewDamageIndex = aDamageIndexAfterDamage;
  }

  OnBodyDamage(theDamageFlags, aNewDamageIndex, aBodyHealthOrigin);

  if (mBodyHealth <= 0) {

    mBodyHealth = 0;
    PlayDeathAnim(theDamageFlags);
    DropLoot();
  }
}

void Zombie::TakeDamage(int theDamage, unsigned int theDamageFlags) {
  if (mZombiePhase == ZombiePhase::PHASE_JACK_IN_THE_BOX_POPPING || IsDeadOrDying()) {
    return;
  }

  int aDamageRemaining = theDamage;

  if (IsFlying()) {
    aDamageRemaining = mArmor.TakeFlyingDamage(*this, aDamageRemaining, theDamageFlags);
  }
  if (aDamageRemaining > 0 && mArmor.mShieldType != ShieldType::SHIELDTYPE_NONE &&
      !TestBit(theDamageFlags, static_cast<int>(DamageFlags::DAMAGE_BYPASSES_SHIELD))) {
    aDamageRemaining = mArmor.TakeShieldDamage(*this, aDamageRemaining, theDamageFlags);
    if (TestBit(theDamageFlags, static_cast<int>(DamageFlags::DAMAGE_HITS_SHIELD_AND_BODY))) {
      aDamageRemaining = theDamage;
    }
  }
  if (aDamageRemaining > 0 && mArmor.mHelmType != HelmType::HELMTYPE_NONE) {
    aDamageRemaining = mArmor.TakeHelmDamage(*this, aDamageRemaining, theDamageFlags);
  }
  if (aDamageRemaining > 0) {
    TakeBodyDamage(aDamageRemaining, theDamageFlags);
  }
}

bool Zombie::EffectedByDamage(unsigned int theDamageRangeFlags) {
  if (!TestBit(theDamageRangeFlags, static_cast<int>(DamageRangeFlags::DAMAGES_DYING)) && IsDeadOrDying()) {
    return false;
  }

  if (TestBit(theDamageRangeFlags, static_cast<int>(DamageRangeFlags::DAMAGES_MINDCONTROLLED))) {
    if (mStatus.mMindControlled) {
      return true;
    }
  } else if (mStatus.mMindControlled) {
    return false;
  }

  if (IsOutOfReach()) {
    return false;
  }

  if (mZombieHeight == ZombieHeight::HEIGHT_GETTING_BUNGEE_DROPPED) {
    return false;
  }

  if (mZombiePhase == ZombiePhase::PHASE_POLEVAULTER_IN_VAULT ||
      mZombiePhase == ZombiePhase::PHASE_IMP_GETTING_THROWN || mZombiePhase == ZombiePhase::PHASE_DIGGER_RISING ||
      mZombiePhase == ZombiePhase::PHASE_DIGGER_TUNNELING_PAUSE_WITHOUT_AXE ||
      mZombiePhase == ZombiePhase::PHASE_DIGGER_RISE_WITHOUT_AXE ||
      mZombiePhase == ZombiePhase::PHASE_DOLPHIN_INTO_POOL || mZombiePhase == ZombiePhase::PHASE_DOLPHIN_IN_JUMP ||
      mZombiePhase == ZombiePhase::PHASE_SNORKEL_INTO_POOL || mZombiePhase == ZombiePhase::PHASE_BALLOON_POPPING ||
      mZombiePhase == ZombiePhase::PHASE_RISING_FROM_GRAVE || mZombiePhase == ZombiePhase::PHASE_BOBSLED_CRASHING ||
      mZombiePhase == ZombiePhase::PHASE_DANCER_RISING) {
    return TestBit(theDamageRangeFlags, static_cast<int>(DamageRangeFlags::DAMAGES_OFF_GROUND));
  }

  if (!CanBeHitOffScreen() && GetZombieRect().mX > WIDE_BOARD_WIDTH) {
    return false;
  }

  bool const aSubmerged = IsSubmerged();
  if (TestBit(theDamageRangeFlags, static_cast<int>(DamageRangeFlags::DAMAGES_SUBMERGED)) && aSubmerged) {
    return true;
  }

  bool const aUnderground = mZombiePhase == ZombiePhase::PHASE_DIGGER_TUNNELING;
  if (TestBit(theDamageRangeFlags, static_cast<int>(DamageRangeFlags::DAMAGES_UNDERGROUND)) && aUnderground) {
    return true;
  }

  if (TestBit(theDamageRangeFlags, static_cast<int>(DamageRangeFlags::DAMAGES_FLYING)) && IsFlying()) {
    return true;
  }

  return TestBit(theDamageRangeFlags, static_cast<int>(DamageRangeFlags::DAMAGES_GROUND)) && !IsFlying() && !aSubmerged &&
         !aUnderground;
}

bool Zombie::IsFireResistant() const {
  return IsVehicle() ||
         mArmor.mShieldType == ShieldType::SHIELDTYPE_DOOR || mArmor.mShieldType == ShieldType::SHIELDTYPE_LADDER;
}

void Zombie::MowDown() {
  if (mDead || mZombiePhase == ZombiePhase::PHASE_ZOMBIE_MOWERED || HasTrait(ZombieTraits::MOWER_IMMUNE)) {
    return;
  }

  ParticleEffect const aExplosion = GetDefinition().mMowerExplosion;
  if (aExplosion != ParticleEffect::PARTICLE_NONE) {
    mApp->AddTodParticle(mPosX + 80.0f, mPosY + 60.0f, mRenderOrder + 1, aExplosion);
    mApp->PlayFoley(FoleyType::FOLEY_EXPLOSION);
    DieWithLoot();
    return;
  }

  if (mZombiePhase == ZombiePhase::PHASE_ZOMBIE_DYING || mZombiePhase == ZombiePhase::PHASE_POLEVAULTER_IN_VAULT ||
      mZombiePhase == ZombiePhase::PHASE_RISING_FROM_GRAVE || mZombiePhase == ZombiePhase::PHASE_DANCER_RISING ||
      mZombiePhase == ZombiePhase::PHASE_SNORKEL_INTO_POOL || mZombiePhase == ZombiePhase::PHASE_ZOMBIE_BURNED ||
      HasTrait(ZombieTraits::MOWER_LEAVES_NO_BODY) || IsBobsledTeamWithSled() || IsFlying() || mInPool) {
    Reanimation *aPuffReanim =
        mApp->AddReanimation(mPosX - 73.0f, mPosY - 56.0f, mRenderOrder + 2, ReanimationType::REANIM_PUFF);
    if (aPuffReanim) {
      aPuffReanim->SetFramesForLayer("anim_puff");
    }
    mApp->AddTodParticle(mPosX + 110.0f, mPosY + 0.0f, mRenderOrder + 1, ParticleEffect::PARTICLE_MOWER_CLOUD);

    if (mRow >= 0 && mRow < MAX_GRID_SIZE_Y && mBoard->mGrid.mPlantRow[mRow] != PlantRowType::PLANTROW_POOL) {
      DropHead(0U);
      DropArm(0U);
      mArmor.DropHelm(*this, 0U);
      mArmor.DropShield(*this, 0U);
    }

    DieWithLoot();
    return;
  }

  if (mStatus.mIceTrapCounter > 0) {
    mStatus.RemoveIceTrap(*this);
  }
  mStatus.mButteredCounter = std::min(mStatus.mButteredCounter, 0);

  mArmor.DropShield(*this, 0U);
  mArmor.DropHelm(*this, 0U);
  OnMowered();

  Reanimation *aMoweredReanim =
      mApp->AddReanimation(0.0f, 0.0f, mRenderOrder, ReanimationType::REANIM_LAWN_MOWERED_ZOMBIE);
  aMoweredReanim->mAnimRate = 8.0f;
  aMoweredReanim->mIsAttachment = false;
  aMoweredReanim->mLoopType = ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD;
  mRenderer.mMoweredReanimID = mApp->ReanimationGetID(aMoweredReanim);
  mZombiePhase = ZombiePhase::PHASE_ZOMBIE_MOWERED;
  DropLoot();
}

void Zombie::ApplyBurn() {
  if (mDead || mZombiePhase == ZombiePhase::PHASE_ZOMBIE_BURNED) {
    return;
  }

  if (mBodyHealth >= 1800 || HasTrait(ZombieTraits::BURN_ONLY_HURTS)) {
    TakeDamage(1800,
               GetBit(DamageFlags::DAMAGE_HITS_SHIELD_AND_BODY) | GetBit(DamageFlags::DAMAGE_DOESNT_LEAVE_BODY));
    return;
  }

  OnBurning();

  if (mStatus.mIceTrapCounter > 0) {
    mStatus.RemoveIceTrap(*this);
  }
  mStatus.mButteredCounter = std::min(mStatus.mButteredCounter, 0);

  AttachmentDetachCrossFadeParticleType(mAttachmentID, ParticleEffect::PARTICLE_ZAMBONI_SMOKE, nullptr);

  if (BurnsWithoutRemains()) {
    DieWithLoot();
  } else if (HasTrait(ZombieTraits::BURNS_IN_PLACE) ||
             IsBobsledTeamWithSled() || IsFlying() || !mHasHead) {
    BurnInPlace();
  } else {
    AddCharredReanim();
    DieWithLoot();
  }

  OnBurned();
}

bool Zombie::BurnsWithoutRemains() const {
  switch (mZombiePhase) {
  case ZombiePhase::PHASE_ZOMBIE_DYING:
  case ZombiePhase::PHASE_POLEVAULTER_IN_VAULT:
  case ZombiePhase::PHASE_IMP_GETTING_THROWN:
  case ZombiePhase::PHASE_RISING_FROM_GRAVE:
  case ZombiePhase::PHASE_DANCER_RISING:
  case ZombiePhase::PHASE_DOLPHIN_INTO_POOL:
  case ZombiePhase::PHASE_DOLPHIN_IN_JUMP:
  case ZombiePhase::PHASE_DOLPHIN_RIDING:
  case ZombiePhase::PHASE_SNORKEL_INTO_POOL:
  case ZombiePhase::PHASE_DIGGER_TUNNELING:
  case ZombiePhase::PHASE_DIGGER_TUNNELING_PAUSE_WITHOUT_AXE:
  case ZombiePhase::PHASE_DIGGER_RISING:
  case ZombiePhase::PHASE_DIGGER_RISE_WITHOUT_AXE:
  case ZombiePhase::PHASE_ZOMBIE_MOWERED:
    return true;
  default:
    return mInPool;
  }
}

// The zombie itself turns black and stays for a while.
void Zombie::BurnInPlace() {
  SetAnimRate(0.0f);
  Reanimation *aHeadReanim = mApp->ReanimationTryToGet(mSpecialHeadReanimID);
  if (aHeadReanim) {
    aHeadReanim->mAnimRate = 0.0f;
  }

  mZombiePhase = ZombiePhase::PHASE_ZOMBIE_BURNED;
  mPhaseCounter = 300;
  mJustGotShotCounter = 0;
  DropLoot();

  OnBurnInPlace();
}

void Zombie::AddCharredReanim() {
  const ZombieDefinition &aDefinition = GetDefinition();
  auto [aOffsetX, aOffsetY] = aDefinition.mCharredOffset;
  float aCharredPosX = mPosX + 22.0f;
  float aCharredPosY = mPosY - 10.0f;
  if (aOffsetX != 0.0f) {
    aCharredPosX += aOffsetX;
  }
  if (aOffsetY != 0.0f) {
    aCharredPosY += aOffsetY;
  }
  if (aDefinition.mBackwardsCharredOffsetX != 0.0f && IsWalkingBackwards()) {
    aCharredPosX += aDefinition.mBackwardsCharredOffsetX;
  }

  Reanimation *aCharredReanim = mApp->AddReanimation(aCharredPosX, aCharredPosY, mRenderOrder, aDefinition.mCharredType);
  aCharredReanim->mAnimRate *= RandRangeFloat(0.9f, 1.1f);
  if (mZombiePhase == ZombiePhase::PHASE_DIGGER_WALKING_WITHOUT_AXE) {
    aCharredReanim->SetFramesForLayer("anim_crumble_noaxe");
  } else if (aDefinition.mCharredTrack) {
    aCharredReanim->SetFramesForLayer(aDefinition.mCharredTrack);
  } else if (IsGargantuar() && !mHasObject) {
    aCharredReanim->SetImageOverride("impblink", IMAGE_BLANK);
    aCharredReanim->SetImageOverride("imphead", IMAGE_BLANK);
  }

  if (mScaleZombie != 1.0f) {
    aCharredReanim->mOverlayMatrix[0][0] = mScaleZombie;
    aCharredReanim->mOverlayMatrix[1][1] = mScaleZombie;
    aCharredReanim->mOverlayMatrix[2][0] += 20.0f - mScaleZombie * 20.0f;
    aCharredReanim->mOverlayMatrix[2][1] += 120.0f - mScaleZombie * 120.0f;
    aCharredReanim->OverrideScale(mScaleZombie, mScaleZombie);
  }

  if (IsWalkingBackwards()) {
    aCharredReanim->OverrideScale(-mScaleZombie, mScaleZombie);
    aCharredReanim->mOverlayMatrix[2][0] += 60.0f * mScaleZombie;
  }
}

void Zombie::PlayDeathAnim(unsigned int theDamageFlags) {
  if (mZombiePhase == ZombiePhase::PHASE_ZOMBIE_DYING || mZombiePhase == ZombiePhase::PHASE_ZOMBIE_BURNED ||
      mZombiePhase == ZombiePhase::PHASE_ZOMBIE_MOWERED) {
    return;
  }

  Reanimation *aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID);
  if (aBodyReanim == nullptr || !aBodyReanim->TrackExists("anim_death")) {
    DieNoLoot();
    return;
  }
  if (!LeavesBody()) {
    DieNoLoot();
    return;
  }

  RemoveEffectsOnDeath();

  if (TestBit(theDamageFlags, static_cast<int>(DamageFlags::DAMAGE_DOESNT_LEAVE_BODY)) &&
      !HasTrait(ZombieTraits::IGNORES_NO_BODY_DAMAGE_FLAG)) {
    DieNoLoot();
    return;
  }

  AttachmentReanimTypeDie(mAttachmentID, ReanimationType::REANIM_ZOMBIE_SURPRISE);
  StopEating();

  if (mArmor.mShieldType != ShieldType::SHIELDTYPE_NONE) {
    mArmor.DropShield(*this, GetBit(DamageFlags::DAMAGE_HITS_SHIELD_AND_BODY));
  }
  OnDying();

  mVelX = 0.0f;
  mZombiePhase = ZombiePhase::PHASE_ZOMBIE_DYING;
  if (mZombieHeight == ZombieHeight::HEIGHT_ZOMBIQUARIUM) {
    PlayZombieReanim("anim_aquarium_death", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 20, 14.0f);
    return;
  }
  if (mZombieHeight == ZombieHeight::HEIGHT_UP_LADDER) {
    mZombieHeight = ZombieHeight::HEIGHT_FALLING;
  }

  StartDeathAnim(aBodyReanim);
}

void Zombie::RemoveEffectsOnDeath() {
  if (mStatus.mIceTrapCounter > 0) {
    AddAttachedParticle(75, 106, ParticleEffect::PARTICLE_ICE_TRAP_RELEASE);
    mStatus.mIceTrapCounter = 0;
  }
  mStatus.mButteredCounter = std::min(mStatus.mButteredCounter, 0);
  if (mYuckyFace) {
    ShowYuckyFace(false);
    mYuckyFace = false;
    mYuckyFaceCounter = 0;
  }
}

void Zombie::StartDeathAnim(Reanimation *theBodyReanim) {
  const ZombieDefinition &aDefinition = GetDefinition();
  float aDeathAnimRate = aDefinition.mDeathAnimRate;
  if (aDeathAnimRate == 0.0f) {
    aDeathAnimRate = RandRangeFloat(24.0f, 30.0f);
  }
  if (aDefinition.mDeathSound) {
    mApp->PlayFoley(*aDefinition.mDeathSound);
  }
  OnStartDying(aDeathAnimRate);

  const char *aDeathTrackName = "anim_death";
  int const aDeathAnimHit = Rand(100);
  bool const aCanDoSuperLongDeath = mApp->HasFinishedAdventure() || mBoard->mLevel > 5;
  if (mInPool && theBodyReanim->TrackExists("anim_waterdeath")) {
    aDeathTrackName = "anim_waterdeath";
    ReanimIgnoreClipRect("Zombie_duckytube", false);
  } else if (aDeathAnimHit == 99 && theBodyReanim->TrackExists("anim_superlongdeath") && aCanDoSuperLongDeath &&
             mStatus.mChilledCounter == 0 && mBoard->CountZombiesOnScreen() <= 5) {
    aDeathAnimRate = 14.0f;
    aDeathTrackName = "anim_superlongdeath";
  } else if (aDeathAnimHit > 50 && theBodyReanim->TrackExists("anim_death2")) {
    aDeathTrackName = "anim_death2";
  }

  PlayZombieReanim(aDeathTrackName, ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 20, aDeathAnimRate);
  ReanimShowPrefix("anim_tongue", RENDER_GROUP_HIDDEN);
}

void Zombie::UpdateDeath() {
  Reanimation *aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID);
  if (aBodyReanim == nullptr) {
    DieNoLoot();
    return;
  }

  if (mZombieHeight == ZombieHeight::HEIGHT_FALLING) {
    UpdateZombieFalling();
  }
  if (IsGargantuar()) {
    if (aBodyReanim->ShouldTriggerTimedEvent(0.89f)) {
      mBoard->ShakeBoard(0, 3);
    } else if (aBodyReanim->ShouldTriggerTimedEvent(0.98f)) {
      mBoard->ShakeBoard(0, 1);
    }
  }

  if (!mInPool) {
    UpdateDeathFall(aBodyReanim);
  }

  if (UpdateDying(aBodyReanim)) {
    return;
  }

  if (mRenderer.mZombieFade == -1 && aBodyReanim->mLoopCount > 0) {
    mRenderer.mZombieFade = mInPool ? 10 : 100;
  }
}

// When the dying zombie hits the ground, as a fraction of its death animation. Nothing for types that don't fall.
namespace {
std::optional<float> GetDeathFallTime(const ZombieDefinition &theDefinition, Reanimation const *theBodyReanim) {
  if (theDefinition.mSuperlongDeathFallTime && theBodyReanim->IsAnimPlaying("anim_superlongdeath")) {
    return theDefinition.mSuperlongDeathFallTime;
  }
  if (theDefinition.mDeath2FallTime && theBodyReanim->IsAnimPlaying("anim_death2")) {
    return theDefinition.mDeath2FallTime;
  }
  return theDefinition.mDeathFallTime;
}
} // namespace

void Zombie::UpdateDeathFall(Reanimation *theBodyReanim) {
  std::optional<float> aFallTime = GetDeathFallTime(GetDefinition(), theBodyReanim);
  if (!aFallTime || !theBodyReanim->ShouldTriggerTimedEvent(*aFallTime)) {
    return;
  }

  mApp->PlayFoley(FoleyType::FOLEY_ZOMBIE_FALLING);
  if (IsGargantuar()) {
    mApp->PlayFoley(FoleyType::FOLEY_THUMP);
  }

  if (mBoard->mDebug.mDaisyMode) {
    DoDaisies();
  }
}

void Zombie::UpdateMowered() {
  Reanimation const *aMoweredReanim = mApp->ReanimationTryToGet(mRenderer.mMoweredReanimID);
  if (aMoweredReanim == nullptr || aMoweredReanim->mLoopCount > 0) {
    DropHead(0U);
    DropArm(0U);
    DieWithLoot();
  }
}

bool Zombie::IsDeadOrDying() const {
  return mDead || mZombiePhase == ZombiePhase::PHASE_ZOMBIE_DYING ||
         mZombiePhase == ZombiePhase::PHASE_ZOMBIE_BURNED || mZombiePhase == ZombiePhase::PHASE_ZOMBIE_MOWERED;
}

int Zombie::GetBodyDamageIndex() const {
  const ZombieDefinition &aDefinition = GetDefinition();
  if (mBodyHealth < mBodyMaxHealth / aDefinition.mBodyBrokenDivisor) {
    return 2;
  }

  auto [aNumerator, aDenominator] = aDefinition.mBodyWornFraction;
  if (mBodyHealth < mBodyMaxHealth * aNumerator / aDenominator) {
    return 1;
  }

  return 0;
}
