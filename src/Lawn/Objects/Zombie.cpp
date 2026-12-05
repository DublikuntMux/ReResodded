#include "Objects/Zombie.hpp"

#include <algorithm>
#include <array>
#include <optional>

#include "Common/ConstEnums.hpp"
#include "Common/GameConstants.hpp"
#include "Common/Resources.hpp"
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
#include "Objects/PlantDefinition.hpp"
#include "Objects/Plants/AllPlants.hpp"
#include "Objects/Projectile.hpp"
#include "Objects/ZombieArmor.hpp"
#include "Objects/ZombieDefinition.hpp"
#include "Objects/ZombieRenderer.hpp"
#include "Objects/ZombieSetup.hpp"
#include "Objects/ZombieType.hpp"
#include "SexyAppFramework/Common.hpp"
#include "SexyAppFramework/EnumUtils.hpp"
#include "SexyAppFramework/Rect.hpp"
#include "System/Achievements.hpp"
#include "System/Music.hpp"
#include "TodLib/Attachment.hpp"
#include "TodLib/Reanimator.hpp"
#include "TodLib/TodCommon.hpp"
#include "TodLib/TodDebug.hpp"
#include "TodLib/TodFoley.hpp"
#include "TodLib/TodParticle.hpp"
#include "Widget/AlmanacDialog.hpp"
#include "Widget/ZombatarWidget.hpp"

using namespace Sexy;

void Zombie::ZombieInitialize(int theRow, bool theVariant, Zombie *theParentZombie, int theFromWave) {
  theRow = ClampInt(theRow, 0, MAX_GRID_SIZE_Y - 1);

  mFromWave = theFromWave;
  mRow = theRow;
  mPosX = 780 + Rand(ZOMBIE_START_RANDOM_OFFSET);
  mPosY = GetPosYBasedOnRow(theRow);
  if (IsOnBoard()) {
    // It rises to its offset as it walks.
    mPosY += GetDefinition().mRowOffsetY;
  }
  mWidth = 120;
  mHeight = 120;
  mVariant = theVariant;
  mGroanCounter = RandRangeInt(300, 400);

  if (mBoard && mBoard->mWaves.IsFlagWave(mFromWave)) {
    mPosX += 40.0f;
  }
  PickRandomSpeed();

  LoadReanim(GetDefinition().mReanimationType);

  ZombieSetup aSetup{theParentZombie};
  Setup(aSetup);
  if (aSetup.mCancelled) {
    return;
  }

  if (IsOnBoard() && mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_ZOMBIQUARIUM) {
    float const aAnimRate = RandRangeFloat(8.0f, 10.0f);
    PlayZombieReanim("anim_aquarium_swim", ReanimLoopType::REANIM_LOOP, 0, aAnimRate);

    mZombieHeight = ZombieHeight::HEIGHT_ZOMBIQUARIUM;
    mZombiePhase = ZombiePhase::PHASE_ZOMBIQUARIUM_DRIFT;
    mPhaseCounter = 200;
    mBodyHealth = 200;
    mSummonCounter = RandRangeInt(200, 400);
  }

  if (mApp->IsLittleTroubleLevel() && (IsOnBoard() || theFromWave == Zombie::ZOMBIE_WAVE_CUTSCENE)) {
    mScaleZombie = 0.5f;
    mBodyHealth /= 4;
    mArmor.mHelmHealth /= 4;
    mArmor.mShieldHealth /= 4;
    mArmor.mFlyingHealth /= 4;
  }

  UpdateAnimSpeed();
  if (mVariant) {
    ReanimShowPrefix("anim_tongue", RENDER_GROUP_NORMAL);
  }

  mBodyMaxHealth = mBodyHealth;
  mArmor.mHelmMaxHealth = mArmor.mHelmHealth;
  mArmor.mShieldMaxHealth = mArmor.mShieldHealth;
  mArmor.mFlyingMaxHealth = mArmor.mFlyingHealth;
  mDead = false;
  mX = static_cast<int>(mPosX);
  mY = static_cast<int>(mPosY);
  mRenderOrder = Board::MakeRenderOrder(aSetup.mRenderLayer, mRow, aSetup.mRenderOffset);
  if (mZombieHeight == ZombieHeight::HEIGHT_ZOMBIQUARIUM) {
    mBodyMaxHealth = 300;
  }

  if (IsOnBoard()) {
    PlayZombieAppearSound();
    StartZombieSound();
  }

  UpdateReanim();
}

void Zombie::PickRandomSpeed() {
  const ZombieDefinition &aDefinition = GetDefinition();
  if (mZombiePhase == ZombiePhase::PHASE_DOLPHIN_WALKING_IN_POOL) {
    mVelX = 0.3f;
  } else if (mZombiePhase == ZombiePhase::PHASE_SNORKEL_WALKING_IN_POOL) {
    mVelX = 0.2f;
    UpdateAnimSpeed();
  } else if (mZombiePhase == ZombiePhase::PHASE_DIGGER_WALKING) {
    if (mApp->IsIZombieLevel()) {
      mVelX = 0.23f;
    } else {
      mVelX = 0.12f;
    }
  } else if (aDefinition.mIZombieWalkSpeed != 0.0f && mApp->IsIZombieLevel()) {
    mVelX = aDefinition.mIZombieWalkSpeed;
  } else if (mZombiePhase == ZombiePhase::PHASE_YETI_RUNNING) {
    mVelX = 0.8f;
  } else if (aDefinition.mFixedWalkSpeed != 0.0f) {
    mVelX = aDefinition.mFixedWalkSpeed;
  } else if (mZombiePhase == ZombiePhase::PHASE_DIGGER_TUNNELING ||
             mZombiePhase == ZombiePhase::PHASE_POLEVAULTER_PRE_VAULT) {
    mVelX = RandRangeFloat(0.66f, 0.68f);
  } else if (aDefinition.mFastWalkSpeed[0] != 0.0f) {
    mVelX = RandRangeFloat(aDefinition.mFastWalkSpeed[0], aDefinition.mFastWalkSpeed[1]);
  } else if (mZombiePhase == ZombiePhase::PHASE_LADDER_CARRYING) {
    mVelX = RandRangeFloat(0.79f, 0.81f);
  } else if (mZombiePhase == ZombiePhase::PHASE_NEWSPAPER_MAD || mZombiePhase == ZombiePhase::PHASE_DOLPHIN_WALKING ||
             mZombiePhase == ZombiePhase::PHASE_DOLPHIN_WALKING_WITHOUT_DOLPHIN) {
    mVelX = RandRangeFloat(0.89f, 0.91f);
  } else {
    mVelX = RandRangeFloat(0.23f, 0.37f);
    if (mVelX < 0.3f) {
      mAnimTicksPerFrame = 12;
    } else {
      mAnimTicksPerFrame = 15;
    }
  }

  UpdateAnimSpeed();
}

void Zombie::UpdateZombieRiseFromGrave() {
  if (mInPool) {
    mAltitude = TodAnimateCurve(50, 0, mPhaseCounter, -150, -40, TodCurves::CURVE_LINEAR) * mScaleZombie;
  } else {
    mAltitude = TodAnimateCurve(50, 0, mPhaseCounter, -200, 0, TodCurves::CURVE_LINEAR);
  }

  if (mPhaseCounter == 0) {
    mZombiePhase = ZombiePhase::PHASE_ZOMBIE_NORMAL;

    if (IsOnHighGround()) {
      mAltitude = HIGH_GROUND_HEIGHT;
    }

    if (mInPool) {
      ReanimIgnoreClipRect("Zombie_duckytube", true);
      ReanimIgnoreClipRect("Zombie_whitewater", true);
      ReanimIgnoreClipRect("Zombie_outerarm_hand", true);
      ReanimIgnoreClipRect("Zombie_innerarm3", true);
    }
  }
}

void Zombie::DragUnder() {
  mZombieHeight = ZombieHeight::HEIGHT_DRAGGED_UNDER;
  StopEating();
  ReanimReenableClipping();
}

void Zombie::UpdateZombiePool() {
  if (mZombieHeight == ZombieHeight::HEIGHT_OUT_OF_POOL) {
    mAltitude++;
    if (HasTrait(ZombieTraits::EXTRA_POOL_RISE_STEP)) {
      mAltitude++;
    }

    if (mAltitude >= 0.0f) {
      mAltitude = 0.0f;
      mZombieHeight = ZombieHeight::HEIGHT_ZOMBIE_NORMAL;
      mInPool = false;
    }
  } else if (mZombieHeight == ZombieHeight::HEIGHT_IN_TO_POOL) {
    mAltitude--;
    int const aDepth = static_cast<int>(-40 * mScaleZombie);
    if (mAltitude <= aDepth) {
      mAltitude = aDepth;
      mZombieHeight = ZombieHeight::HEIGHT_ZOMBIE_NORMAL;
      StartWalkAnim(0);
    }
  } else if (mZombieHeight == ZombieHeight::HEIGHT_DRAGGED_UNDER) {
    mAltitude--;
  }
}

void Zombie::UpdateZombieHighGround() {
  if (mZombieHeight == ZombieHeight::HEIGHT_UP_TO_HIGH_GROUND) {
    mAltitude++;
    if (mAltitude >= HIGH_GROUND_HEIGHT) {
      mAltitude = HIGH_GROUND_HEIGHT;
      mZombieHeight = ZombieHeight::HEIGHT_ZOMBIE_NORMAL;
    }
  } else if (mZombieHeight == ZombieHeight::HEIGHT_DOWN_OFF_HIGH_GROUND) {
    mAltitude--;
    if (mAltitude <= 0.0f) {
      mAltitude = 0.0f;
      mZombieHeight = ZombieHeight::HEIGHT_ZOMBIE_NORMAL;
      mOnHighGround = false;
    }
  }
}

void Zombie::UpdateZombieFalling() {
  mAltitude--;
  if (mZombiePhase == ZombiePhase::PHASE_POLEVAULTER_PRE_VAULT) {
    mAltitude--;
  }

  int aGroundHeight = 0;
  if (IsOnHighGround()) {
    aGroundHeight = HIGH_GROUND_HEIGHT;
  }
  if (mAltitude <= aGroundHeight) {
    mAltitude = aGroundHeight;
    mZombieHeight = ZombieHeight::HEIGHT_ZOMBIE_NORMAL;
  }
}

const ZombieDefinition &Zombie::GetDefinition() const {
  return *GetType();
}

float Zombie::ZombieTargetLeadX(float theTime) {
  float aSpeed = mVelX;
  if (mStatus.mChilledCounter > 0) {
    aSpeed *= CHILLED_SPEED_FACTOR;
  }
  if (IsWalkingBackwards()) {
    aSpeed = -aSpeed;
  }
  if (ZombieNotWalking()) {
    aSpeed = 0.0f;
  }

  Rect const aZombieRect = GetZombieRect();
  float const aCurrentPosX = static_cast<float>(aZombieRect.mX + aZombieRect.mWidth / 2);
  float const aDisplacementX = aSpeed * theTime;
  return aCurrentPosX - aDisplacementX;
}

bool Zombie::ZombieNotWalking() {
  if (mIsEating || mStatus.IsImmobilized()) {
    return true;
  }

  if (mZombiePhase == ZombiePhase::PHASE_JACK_IN_THE_BOX_POPPING ||
      mZombiePhase == ZombiePhase::PHASE_NEWSPAPER_MADDENING ||
      mZombiePhase == ZombiePhase::PHASE_GARGANTUAR_THROWING ||
      mZombiePhase == ZombiePhase::PHASE_GARGANTUAR_SMASHING ||
      mZombiePhase == ZombiePhase::PHASE_CATAPULT_LAUNCHING ||
      mZombiePhase == ZombiePhase::PHASE_CATAPULT_RELOADING || mZombiePhase == ZombiePhase::PHASE_DIGGER_RISING ||
      mZombiePhase == ZombiePhase::PHASE_DIGGER_TUNNELING_PAUSE_WITHOUT_AXE ||
      mZombiePhase == ZombiePhase::PHASE_DIGGER_RISE_WITHOUT_AXE ||
      mZombiePhase == ZombiePhase::PHASE_DIGGER_STUNNED ||
      mZombiePhase == ZombiePhase::PHASE_DANCER_SNAPPING_FINGERS ||
      mZombiePhase == ZombiePhase::PHASE_DANCER_SNAPPING_FINGERS_WITH_LIGHT ||
      mZombiePhase == ZombiePhase::PHASE_DANCER_SNAPPING_FINGERS_HOLD ||
      mZombiePhase == ZombiePhase::PHASE_DANCER_RISING || mZombiePhase == ZombiePhase::PHASE_IMP_GETTING_THROWN ||
      mZombiePhase == ZombiePhase::PHASE_IMP_LANDING || mZombiePhase == ZombiePhase::PHASE_LADDER_PLACING ||
      mZombieHeight == ZombieHeight::HEIGHT_IN_TO_CHIMNEY ||
      mZombieHeight == ZombieHeight::HEIGHT_GETTING_BUNGEE_DROPPED ||
      mZombieHeight == ZombieHeight::HEIGHT_ZOMBIQUARIUM || HasTrait(ZombieTraits::NO_WALKING) || mZombiePhase == ZombiePhase::PHASE_DANCER_RAISE_LEFT_1 ||
      mZombiePhase == ZombiePhase::PHASE_DANCER_WALK_TO_RAISE ||
      mZombiePhase == ZombiePhase::PHASE_DANCER_RAISE_RIGHT_1 ||
      mZombiePhase == ZombiePhase::PHASE_DANCER_RAISE_LEFT_2 ||
      mZombiePhase == ZombiePhase::PHASE_DANCER_RAISE_RIGHT_2) {
    return true;
  }

  return false;
}

void Zombie::UpdateZombieWalking() {
  if (ZombieNotWalking()) {
    return;
  }

  Reanimation *aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID);
  if (aBodyReanim) {
    bool const aUsesFixedSpeed = IsBouncing() || mZombiePhase == ZombiePhase::PHASE_BALLOON_FLYING ||
                                 mZombiePhase == ZombiePhase::PHASE_DOLPHIN_RIDING ||
                                 mZombiePhase == ZombiePhase::PHASE_SNORKEL_WALKING_IN_POOL ||
                                 HasTrait(ZombieTraits::FIXED_MOVE_ANIM_RATE);
    bool const aIgnoresChill = !aUsesFixedSpeed &&
                               (HasTrait(ZombieTraits::WALKS_WITHOUT_CHILL_SLOWDOWN) ||
                                mZombiePhase == ZombiePhase::PHASE_DIGGER_TUNNELING ||
                                mZombiePhase == ZombiePhase::PHASE_DOLPHIN_IN_JUMP || IsBobsledTeamWithSled() ||
                                mZombiePhase == ZombiePhase::PHASE_POLEVAULTER_IN_VAULT ||
                                mZombiePhase == ZombiePhase::PHASE_SNORKEL_INTO_POOL);
    float aSpeed = mVelX;
    if (!aUsesFixedSpeed && !aIgnoresChill && aBodyReanim->HasGroundTrack()) {
      aSpeed = aBodyReanim->GetGroundVelocity() * mScaleZombie;
    } else if (!aIgnoresChill && mStatus.IsMovingAtChilledSpeed(*this)) {
      aSpeed *= CHILLED_SPEED_FACTOR;
    }

    if (IsWalkingBackwards() || mZombiePhase == ZombiePhase::PHASE_DANCER_DANCING_IN) {
      mPosX += aSpeed;
    } else {
      mPosX -= aSpeed;
    }

    OnWalk(aBodyReanim);
    if (mZombiePhase == ZombiePhase::PHASE_POLEVAULTER_PRE_VAULT) {
      if (aBodyReanim->ShouldTriggerTimedEvent(0.16f)) {
        mApp->AddTodParticle(mX + 81, mY + 106, mRenderOrder - 1, ParticleEffect::PARTICLE_DUST_FOOT);
      }
      if (aBodyReanim->ShouldTriggerTimedEvent(0.67f)) {
        mApp->AddTodParticle(mX + 87, mY + 110, mRenderOrder - 1, ParticleEffect::PARTICLE_DUST_FOOT);
      }
    }
  } else {
    bool const aDoWalk = mZombiePhase == ZombiePhase::PHASE_POLEVAULTER_IN_VAULT ||
                         mZombiePhase == ZombiePhase::PHASE_DIGGER_TUNNELING ||
                         HasTrait(ZombieTraits::CONTINUOUS_SPRITE_WALK) || (HasTrait(ZombieTraits::AQUATIC) && mInPool) ||
                         (mFrame >= 0 && mFrame <= 2) || (mFrame >= 6 && mFrame <= 8);

    if (aDoWalk) {
      float aSpeed = mVelX;
      if (mStatus.IsMovingAtChilledSpeed(*this)) {
        aSpeed *= CHILLED_SPEED_FACTOR;
      }

      if (IsWalkingBackwards()) {
        mPosX += aSpeed;
      } else {
        mPosX -= aSpeed;
      }
    }
  }
}

Plant *Zombie::IsStandingOnSpikeweed() {
  if (IsVehicle()) {
    return nullptr;
  }

  Rect const aZombieRect = GetZombieRect();

  for (Plant *aPlant : mBoard->Plants()) {
    if (aPlant->mRow == mRow && aPlant->IsSpiky() && !aPlant->NotOnGround() &&
        (!mOnHighGround || aPlant->IsOnHighGround())) {
      Rect const aPlantAttackRect = aPlant->GetPlantAttackRect(PlantWeapon::WEAPON_PRIMARY);
      if (GetRectOverlap(aPlantAttackRect, aZombieRect) > 0) {
        return aPlant;
      }
    }
  }

  return nullptr;
}

void Zombie::CheckForZombieStep() {
  if (SquishesPlants()) {
    CheckSquish(ZombieAttackType::ATTACKTYPE_DRIVE_OVER);
  }
}

void Zombie::UpdateZombiePosition() {
  if (HasTrait(ZombieTraits::NO_WALKING) ||
      mZombiePhase == ZombiePhase::PHASE_RISING_FROM_GRAVE || mZombieHeight == ZombieHeight::HEIGHT_ZOMBIQUARIUM) {
    return;
  }

  UpdateZombieWalking();
  CheckForZombieStep();

  if (mBlowingAway) {
    mPosX += 10.0f;
    if (mX > 850) {
      DieWithLoot();
      return;
    }
  }

  if (mZombieHeight == ZombieHeight::HEIGHT_ZOMBIE_NORMAL) {
    float const aDesiredY = GetPosYBasedOnRow(mRow);
    if (mPosY < aDesiredY) {
      mPosY += std::min(aDesiredY - mPosY, 1.0f);
    } else if (mPosY > aDesiredY) {
      mPosY -= std::min(mPosY - aDesiredY, 1.0f);
    }
  }
}

bool Zombie::IsOnBoard() {
  if (mFromWave == Zombie::ZOMBIE_WAVE_CUTSCENE || mFromWave == Zombie::ZOMBIE_WAVE_UI) {
    return false;
  }

  TOD_ASSERT(mBoard);
  return mBoard != nullptr;
}

void Zombie::Update() {
  TOD_ASSERT(!mDead);

  mZombieAge++;
  bool const aDoUpdate = (mApp->mGameScene == GameScenes::SCENE_LEVEL_INTRO && HasTrait(ZombieTraits::UPDATES_DURING_INTRO)) ||
                         (IsOnBoard() && mApp->HasTrait(GameModeTraits::SCRIPTED_CUTSCENE)) ||
                         mApp->mGameScene == GameScenes::SCENE_PLAYING || !IsOnBoard() || mFromWave == Zombie::ZOMBIE_WAVE_WINNER;

  if (aDoUpdate) {
    if (mZombiePhase == ZombiePhase::PHASE_ZOMBIE_BURNED) {
      UpdateBurn();
    } else if (mZombiePhase == ZombiePhase::PHASE_ZOMBIE_MOWERED) {
      UpdateMowered();
    } else if (mZombiePhase == ZombiePhase::PHASE_ZOMBIE_DYING) {
      UpdateDeath();
      UpdateZombieWalking();
    } else {
      if (mPhaseCounter > 0 && !mStatus.IsImmobilized()) {
        mPhaseCounter--;
      }

      if (mApp->mGameScene == GameScenes::SCENE_ZOMBIES_WON) {
        if (mBoard->mCutScene->ShowZombieWalking()) {
          UpdateZombieChimney();
          UpdateZombieWalking();
        }
      } else if (IsOnBoard()) {
        UpdatePlaying();
      }

      UpdateEveryFrame();
      Animate();
    }

    mJustGotShotCounter--;
    mArmor.UpdateHitEffects();
    if (mRenderer.mZombieFade > 0) {
      mRenderer.mZombieFade--;
      if (mRenderer.mZombieFade == 0) {
        DieNoLoot();
      }
    }

    mX = static_cast<int>(mPosX);
    mY = static_cast<int>(mPosY);

    AttachmentUpdateAndMove(mAttachmentID, mPosX, mPosY);
    UpdateReanim();
  }
}

void Zombie::UpdateClimbingLadder() {
  float aDistOffGround = mAltitude;
  if (mOnHighGround) {
    aDistOffGround -= HIGH_GROUND_HEIGHT;
  }
  int const aLadderOriginX = mBoard->mGrid.PixelToGridXKeepOnBoard(static_cast<int>(mX + 5 + aDistOffGround * 0.5f), mY);
  if (mBoard->mGrid.GetLadderAt(aLadderOriginX, mRow) == nullptr) {
    mZombieHeight = ZombieHeight::HEIGHT_FALLING;
    return;
  }

  mAltitude += 0.8f;
  if (mVelX < 0.5f) {
    mPosX -= 0.5f;
  }

  float aTargetHeight = 90.0f;
  if (mOnHighGround) {
    aTargetHeight += HIGH_GROUND_HEIGHT;
  }
  if (mAltitude >= aTargetHeight) {
    mZombieHeight = ZombieHeight::HEIGHT_FALLING;
  }
}

void Zombie::UpdateActions() {
  if (mZombieHeight == ZombieHeight::HEIGHT_UP_LADDER) {
    UpdateClimbingLadder();
  }
  if (mZombieHeight == ZombieHeight::HEIGHT_ZOMBIQUARIUM) {
    UpdateZombiquarium();
  }
  if (mZombieHeight == ZombieHeight::HEIGHT_OUT_OF_POOL || mZombieHeight == ZombieHeight::HEIGHT_IN_TO_POOL ||
      mInPool) {
    UpdateZombiePool();
  }
  if (mZombieHeight == ZombieHeight::HEIGHT_UP_TO_HIGH_GROUND ||
      mZombieHeight == ZombieHeight::HEIGHT_DOWN_OFF_HIGH_GROUND) {
    UpdateZombieHighGround();
  }
  if (mZombieHeight == ZombieHeight::HEIGHT_FALLING) {
    UpdateZombieFalling();
  }
  if (mZombieHeight == ZombieHeight::HEIGHT_IN_TO_CHIMNEY) {
    UpdateZombieChimney();
  }

  UpdateBehavior();
}

void Zombie::CheckForBoardEdge() {
  if (IsWalkingBackwards() && mPosX > 850.0f) {
    DieNoLoot();
    return;
  }

  int const aEdgeX = GetDefinition().mBoardEdgeX;

  if (mX <= aEdgeX && mHasHead) {
    if (mApp->IsIZombieLevel()) {
      DieNoLoot();
    } else {
      mBoard->mCompletion.ZombiesWon(this);
    }
  }
  if (mX <= aEdgeX + 70 && !mHasHead) {
    TakeDamage(1800, GetBit(DamageFlags::DAMAGE_BYPASSES_SHIELD) | GetBit(DamageFlags::DAMAGE_DOESNT_CAUSE_FLASH));
  }
}

void Zombie::UpdatePlaying() {
  TOD_ASSERT(mBodyHealth > 0 || mZombiePhase == ZombiePhase::PHASE_BOBSLED_CRASHING);

  mGroanCounter--;
  int const aZombiesCount = static_cast<int>(mBoard->mZombies.GetSize());
  if (mGroanCounter == 0 && Rand(aZombiesCount) == 0 && mHasHead && !HasTrait(ZombieTraits::NO_GROAN) &&
      !mBoard->mCompletion.HasLevelAwardDropped()) {
    float aPitch = 0.0f;
    if (mApp->IsLittleTroubleLevel()) {
      aPitch = RandRangeFloat(40.0f, 50.0f);
    }

    if (auto aGroanSound = GetDefinition().mGroanSound) {
      mApp->PlayFoley(*aGroanSound);
    } else if (mVariant) {
      mApp->PlayFoleyPitch(FoleyType::FOLEY_BRAINS, aPitch);
    } else if (mApp->mSukhbirMode) {
      mApp->PlayFoleyPitch(FoleyType::FOLEY_SUKHBIR, aPitch);
    } else {
      mApp->PlayFoleyPitch(FoleyType::FOLEY_GROAN, aPitch);
    }

    mGroanCounter = Rand(1000) + 500;
  }

  mStatus.Update(*this);

  if (mZombiePhase == ZombiePhase::PHASE_RISING_FROM_GRAVE) {
    UpdateZombieRiseFromGrave();
    return;
  }

  if (!mStatus.IsImmobilized()) {
    UpdateActions();
    UpdateZombiePosition();
    CheckIfPreyCaught();
    CheckForPool();
    CheckForHighGround();
    CheckForBoardEdge();
  }

  UpdateOnBoard();

  if (!IsDeadOrDying() && mFromWave != Zombie::ZOMBIE_WAVE_WINNER) {
    bool aIsDying = !mHasHead;
    if (IsVehicle() && mBodyHealth < 200) {
      aIsDying = true;
    }

    if (aIsDying) {
      int aDamage = GetDefinition().mDyingDamage;
      if (mBodyMaxHealth >= 500) {
        aDamage = 3;
      }

      if (Rand(5) == 0) {
        TakeDamage(aDamage, GetBit(DamageFlags::DAMAGE_BYPASSES_SHIELD) |
                                GetBit(DamageFlags::DAMAGE_DOESNT_CAUSE_FLASH));
      }
    }
  }
}

bool Zombie::IsWalkingBackwards() {
  if (mStatus.mMindControlled) {
    return true;
  }

  if ((mZombieHeight == ZombieHeight::HEIGHT_ZOMBIQUARIUM) && (mVelZ < 1.5707964f || mVelZ > 4.712389f)) {
    return true;
  }

  return WalksBackwards();
}

bool Zombie::CanTargetPlant(Plant *thePlant, ZombieAttackType theAttackType) {
  if (mApp->IsWallnutBowlingLevel() && theAttackType != ZombieAttackType::ATTACKTYPE_VAULT) {
    return false;
  }

  if (thePlant->NotOnGround() || thePlant->HasTrait(PlantTraits::CANNOT_BE_ZOMBIE_TARGET)) {
    return false;
  }

  if (!mInPool && mBoard->mGrid.IsPoolSquare(thePlant->mPlantCol, thePlant->mRow)) {
    return false;
  }

  if (mZombiePhase == ZombiePhase::PHASE_DIGGER_TUNNELING) {
    return thePlant->Is<Plants::PotatoMine>() && thePlant->mState == PlantState::STATE_NOTREADY;
  }

  if (thePlant->IsSpiky()) {
    return HasTrait(ZombieTraits::TARGETS_SPIKY_PLANTS) || mBoard->mGrid.IsPoolSquare(thePlant->mPlantCol, thePlant->mRow) ||
           (mBoard->mGrid.GetFlowerPotAt(thePlant->mPlantCol, thePlant->mRow) != nullptr);
  }

  if (theAttackType == ZombieAttackType::ATTACKTYPE_DRIVE_OVER) {
    if (thePlant->HasTrait(PlantTraits::DRIVE_OVER_IGNORED)) {
      return false;
    }
    if (thePlant->HasTrait(PlantTraits::DRIVE_OVER_ONLY_ASLEEP)) {
      return thePlant->mIsAsleep;
    }
  }

  if (mZombiePhase == ZombiePhase::PHASE_LADDER_CARRYING || mZombiePhase == ZombiePhase::PHASE_LADDER_PLACING) {
    bool aPlaceLadder = false;
    if (thePlant->HasTrait(PlantTraits::TOUGH_DEFENSE) || thePlant->Is<Plants::Garlic>()) {
      aPlaceLadder = true;
    }

    if (mBoard->mGrid.GetLadderAt(thePlant->mPlantCol, thePlant->mRow)) {
      aPlaceLadder = false;
    }

    if ((theAttackType == ZombieAttackType::ATTACKTYPE_CHEW && aPlaceLadder) ||
        (theAttackType == ZombieAttackType::ATTACKTYPE_LADDER && !aPlaceLadder)) {
      return false;
    }
  }

  if (theAttackType == ZombieAttackType::ATTACKTYPE_CHEW) {
    Plant *aTopPlant =
        mBoard->mGrid.GetTopPlantAt(thePlant->mPlantCol, thePlant->mRow, PlantPriority::TOPPLANT_EATING_ORDER);
    if (aTopPlant != thePlant && aTopPlant && CanTargetPlant(aTopPlant, theAttackType)) {
      return false;
    }
  }

  if (theAttackType == ZombieAttackType::ATTACKTYPE_VAULT) {
    Plant *aTopPlant =
        mBoard->mGrid.GetTopPlantAt(thePlant->mPlantCol, thePlant->mRow, PlantPriority::TOPPLANT_ONLY_NORMAL_POSITION);
    if (aTopPlant != thePlant && aTopPlant && CanTargetPlant(aTopPlant, theAttackType)) {
      return false;
    }
  }

  return true;
}

Plant *Zombie::FindPlantTarget(ZombieAttackType theAttackType) {
  Rect const aAttackRect = GetZombieAttackRect();

  for (Plant *aPlant : mBoard->Plants()) {
    if (aPlant->mRow == mRow) {
      Rect const aPlantRect = aPlant->GetPlantRect();
      if (GetRectOverlap(aAttackRect, aPlantRect) >= 20 && CanTargetPlant(aPlant, theAttackType)) {
        return aPlant;
      }
    }
  }

  return nullptr;
}

Zombie *Zombie::FindZombieTarget() {
  // Zombies only eat zombies on the other side
  if (mZombiePhase == ZombiePhase::PHASE_DIGGER_TUNNELING ||
      (!mStatus.mMindControlled && !mBoard->mMayHaveMindControlledZombies)) {
    return nullptr;
  }

  Rect const aAttackRect = GetZombieAttackRect();

  for (Zombie *aZombie : mBoard->Zombies()) {
    if (mStatus.mMindControlled != aZombie->mStatus.mMindControlled && !aZombie->IsFlying() &&
        aZombie->mZombiePhase != ZombiePhase::PHASE_DIGGER_TUNNELING &&
        aZombie->mZombiePhase != ZombiePhase::PHASE_BUNGEE_DIVING &&
        aZombie->mZombiePhase != ZombiePhase::PHASE_BUNGEE_DIVING_SCREAMING &&
        aZombie->mZombiePhase != ZombiePhase::PHASE_BUNGEE_RISING &&
        aZombie->mZombieHeight != ZombieHeight::HEIGHT_GETTING_BUNGEE_DROPPED && !aZombie->IsDeadOrDying() &&
        aZombie->mRow == mRow) {
      Rect const aZombieRect = aZombie->GetZombieRect();
      int const aOverlap = GetRectOverlap(aAttackRect, aZombieRect);
      if (aOverlap >= 20 || (aOverlap > 0 && aZombie->mIsEating)) {
        return aZombie;
      }
    }
  }

  return nullptr;
}

void Zombie::SquishAllInSquare(int theX, int theY, ZombieAttackType theAttackType) {
  for (Plant *aPlant : mBoard->Plants()) {
    if (aPlant->mRow == theY && aPlant->mPlantCol == theX) {
      if (theAttackType == ZombieAttackType::ATTACKTYPE_DRIVE_OVER && aPlant->IsSpiky()) {
        continue;
      }

      if (!aPlant->HasTrait(PlantTraits::SURVIVES_CRUSHING)) {
        mBoard->mStats.mPlantsEaten++;
        aPlant->Squish();
      }
    }
  }
}

void Zombie::CheckSquish(ZombieAttackType theAttackType) {
  Rect const aAttackRect = GetZombieAttackRect();

  for (Plant *aPlant : mBoard->Plants()) {
    if (aPlant->mRow == mRow) {
      Rect const aPlantRect = aPlant->GetPlantRect();
      if (GetRectOverlap(aAttackRect, aPlantRect) >= 20 && CanTargetPlant(aPlant, theAttackType) &&
          !aPlant->IsSpiky()) {
        SquishAllInSquare(aPlant->mPlantCol, aPlant->mRow, theAttackType);
        break;
      }
    }
  }

  if (mApp->IsIZombieLevel()) {
    GridItem *aBrain = mBoard->mChallenge->mIZombie.GetBrainTarget(this);
    if (aBrain) {
      mBoard->mChallenge->mIZombie.SquishBrain(aBrain);
    }
  }
}

void Zombie::StartEating() {
  if (mIsEating) {
    return;
  }

  mIsEating = true;

  if (mZombiePhase == ZombiePhase::PHASE_DIGGER_TUNNELING) {
    return;
  }

  if (mZombiePhase == ZombiePhase::PHASE_LADDER_CARRYING) {
    PlayZombieReanim("anim_laddereat", ReanimLoopType::REANIM_LOOP, 20, 0.0f);
  } else if (mZombiePhase == ZombiePhase::PHASE_NEWSPAPER_MAD) {
    PlayZombieReanim("anim_eat_nopaper", ReanimLoopType::REANIM_LOOP, 20, 0.0f);
  } else {
    if (!HasTrait(ZombieTraits::USES_PHASE_EATING_ANIM)) {
      PlayZombieReanim("anim_eat", ReanimLoopType::REANIM_LOOP, 20, 0.0f);
    }

    if (mArmor.mShieldType == ShieldType::SHIELDTYPE_DOOR) {
      ZombieArmor::ShowDoorArms(*this, false);
    }
  }
}

void Zombie::StopEating() {
  if (!mIsEating) {
    return;
  }

  mIsEating = false;
  Reanimation const *aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID);

  if (mZombiePhase == ZombiePhase::PHASE_DIGGER_TUNNELING) {
    return;
  }

  if (aBodyReanim && !HasTrait(ZombieTraits::USES_PHASE_EATING_ANIM)) {
    StartWalkAnim(20);
  }

  if (mArmor.mShieldType == ShieldType::SHIELDTYPE_DOOR) {
    ZombieArmor::ShowDoorArms(*this, true);
  }

  UpdateAnimSpeed();
}

void Zombie::CheckIfPreyCaught() {
  // Zombies only bite every few ticks. This is checked first because the conditions below search all plants.
  int aTicksBetweenEats = TICKS_BETWEEN_EATS;
  if (mStatus.mChilledCounter > 0) {
    aTicksBetweenEats *= 2;
  }
  if (mZombieAge % aTicksBetweenEats != 0) {
    return;
  }

  if (HasTrait(ZombieTraits::DOES_NOT_EAT) || IsBouncing() ||
      IsBobsledTeamWithSled() || mZombiePhase == ZombiePhase::PHASE_POLEVAULTER_IN_VAULT ||
      mZombiePhase == ZombiePhase::PHASE_JACK_IN_THE_BOX_POPPING ||
      mZombiePhase == ZombiePhase::PHASE_POLEVAULTER_PRE_VAULT ||
      mZombiePhase == ZombiePhase::PHASE_NEWSPAPER_MADDENING || mZombiePhase == ZombiePhase::PHASE_DIGGER_RISING ||
      mZombiePhase == ZombiePhase::PHASE_DIGGER_TUNNELING_PAUSE_WITHOUT_AXE ||
      mZombiePhase == ZombiePhase::PHASE_DIGGER_RISE_WITHOUT_AXE ||
      mZombiePhase == ZombiePhase::PHASE_DIGGER_STUNNED || mZombiePhase == ZombiePhase::PHASE_RISING_FROM_GRAVE ||
      mZombiePhase == ZombiePhase::PHASE_IMP_GETTING_THROWN || mZombiePhase == ZombiePhase::PHASE_IMP_LANDING ||
      mZombiePhase == ZombiePhase::PHASE_DANCER_RISING ||
      mZombiePhase == ZombiePhase::PHASE_DANCER_SNAPPING_FINGERS ||
      mZombiePhase == ZombiePhase::PHASE_DANCER_SNAPPING_FINGERS_WITH_LIGHT ||
      mZombiePhase == ZombiePhase::PHASE_DANCER_SNAPPING_FINGERS_HOLD ||
      mZombiePhase == ZombiePhase::PHASE_DOLPHIN_WALKING ||
      mZombiePhase == ZombiePhase::PHASE_DOLPHIN_WALKING_WITHOUT_DOLPHIN ||
      mZombiePhase == ZombiePhase::PHASE_DOLPHIN_INTO_POOL || mZombiePhase == ZombiePhase::PHASE_DOLPHIN_RIDING ||
      mZombiePhase == ZombiePhase::PHASE_DOLPHIN_IN_JUMP || mZombiePhase == ZombiePhase::PHASE_SNORKEL_INTO_POOL ||
      mZombiePhase == ZombiePhase::PHASE_SNORKEL_WALKING || mZombiePhase == ZombiePhase::PHASE_LADDER_PLACING ||
      mZombieHeight == ZombieHeight::HEIGHT_GETTING_BUNGEE_DROPPED ||
      mZombieHeight == ZombieHeight::HEIGHT_UP_LADDER || mZombieHeight == ZombieHeight::HEIGHT_IN_TO_POOL ||
      mZombieHeight == ZombieHeight::HEIGHT_OUT_OF_POOL || IsTangleKelpTarget() ||
      mZombieHeight == ZombieHeight::HEIGHT_FALLING || !mHasHead || IsFlying()) {
    return;
  }

  Zombie *aZombie = FindZombieTarget();
  if (aZombie) {
    EatZombie(aZombie);
    return;
  }

  if (!mStatus.mMindControlled) {
    Plant *aPlant = FindPlantTarget(ZombieAttackType::ATTACKTYPE_CHEW);
    if (aPlant) {
      EatPlant(aPlant);
      return;
    }
  }

  if (mApp->IsIZombieLevel() && mBoard->mChallenge->mIZombie.EatBrain(this)) {
    return;
  }

  if (mIsEating) {
    StopEating();
  }
}

void Zombie::PoolSplash(bool theInToPoolSound) {
  float aOffsetX = 23.0f;
  float aOffsetY = 78.0f;
  if (mZombiePhase == ZombiePhase::PHASE_SNORKEL_WALKING_IN_POOL) {
    aOffsetX -= 37.0f;
    aOffsetY -= -8.0f;
  }

  mApp->AddReanimation(mX + aOffsetX, mY + aOffsetY, mRenderOrder + 1, ReanimationType::REANIM_SPLASH)
      ->OverrideScale(0.8f, 0.8f);
  mApp->AddTodParticle(mX + aOffsetX + 37.0f, mY + aOffsetY + 42.0f, mRenderOrder + 1,
                       ParticleEffect::PARTICLE_PLANTING_POOL);

  if (theInToPoolSound) {
    mApp->PlayFoley(FoleyType::FOLEY_ZOMBIESPLASH);
  } else {
    mApp->PlayFoley(FoleyType::FOLEY_PLANT_WATER);
  }
}

void Zombie::CheckForPool() {
  if (!Zombie::ZombieTypeCanGoInPool(GetType()) || IsFlying()) {
    return;
  }
  if (HasTrait(ZombieTraits::AQUATIC)) {
    return;
  }
  if (mZombieHeight == ZombieHeight::HEIGHT_IN_TO_POOL || mZombieHeight == ZombieHeight::HEIGHT_OUT_OF_POOL) {
    return;
  }

  bool const aIsPoolSquare = mBoard->mGrid.IsPoolSquare(mBoard->mGrid.PixelToGridX(mX + 75, mY), mRow) &&
                             mBoard->mGrid.IsPoolSquare(mBoard->mGrid.PixelToGridX(mX + 45, mY), mRow) && mX < 680;

  if (!mInPool && aIsPoolSquare) {
    if (mBoard->mIce.mIceTrapCounter > 0) {
      mStatus.mIceTrapCounter = mBoard->mIce.mIceTrapCounter;
      mStatus.ApplyChill(*this, true);
    } else {
      mZombieHeight = ZombieHeight::HEIGHT_IN_TO_POOL;
      mInPool = true;
      PoolSplash(true);
    }
  } else if (mInPool && !aIsPoolSquare) {
    mZombieHeight = ZombieHeight::HEIGHT_OUT_OF_POOL;
    StartWalkAnim(0);
    PoolSplash(false);
  }
}

bool Zombie::IsOnHighGround() {
  if (!IsOnBoard() || mRow < 0 || mRow >= MAX_GRID_SIZE_Y) {
    return false;
  }
  int const aGridX = mBoard->mGrid.PixelToGridXKeepOnBoard(mX + 75, mY);
  return aGridX >= 0 && aGridX < MAX_GRID_SIZE_X &&
         mBoard->mGrid.mGridSquareType[aGridX][mRow] == GridSquareType::GRIDSQUARE_HIGH_GROUND;
}

void Zombie::CheckForHighGround() {
  if (mZombieHeight != ZombieHeight::HEIGHT_ZOMBIE_NORMAL) {
    return;
  }

  bool const aIsHighGround = IsOnHighGround();
  if (!mOnHighGround && aIsHighGround) {
    mZombieHeight = ZombieHeight::HEIGHT_UP_TO_HIGH_GROUND;
    mOnHighGround = true;
  } else if (mOnHighGround && !aIsHighGround) {
    mZombieHeight = ZombieHeight::HEIGHT_DOWN_OFF_HIGH_GROUND;
  }
}

void Zombie::EatPlant(Plant *thePlant) {
  if (mZombiePhase == ZombiePhase::PHASE_DANCER_DANCING_IN) {
    mPhaseCounter = 1;
    return;
  }

  if (mYuckyFace) {
    return;
  }

  if (mBoard->mGrid.GetLadderAt(thePlant->mPlantCol, thePlant->mRow) && !HasTrait(ZombieTraits::IGNORES_LADDERS)) {
    StopEating();

    if (mZombieHeight == ZombieHeight::HEIGHT_ZOMBIE_NORMAL && mUseLadderCol != thePlant->mPlantCol) {
      mZombieHeight = ZombieHeight::HEIGHT_UP_LADDER;
      mUseLadderCol = thePlant->mPlantCol;
    }

    return;
  }

  StartEating();
  if ((thePlant->HasTrait(PlantTraits::CHEW_IMMUNE_WHEN_AWAKE) ||
       thePlant->mState == PlantState::STATE_FLOWERPOT_INVULNERABLE ||
       thePlant->mState == PlantState::STATE_LILYPAD_INVULNERABLE ||
       thePlant->mState == PlantState::STATE_SQUASH_LOOK || thePlant->mState == PlantState::STATE_SQUASH_PRE_LAUNCH) &&
      (!thePlant->mIsAsleep)) {
    return;
  }

  if (thePlant->Is<Plants::PotatoMine>() && thePlant->mState != PlantState::STATE_NOTREADY) {
    return;
  }

  bool aTriggered = false;
  if (thePlant->Is<Plants::Blover>()) {
    aTriggered = true;
  }
  if (thePlant->Is<Plants::IceShroom>() && !thePlant->mIsAsleep) {
    aTriggered = true;
  }
  if (aTriggered) {
    thePlant->DoSpecial();
    return;
  }

  if (mStatus.mChilledCounter > 0 && mZombieAge % 2 == 1) {
    return;
  }

  if (int const aSunHealthStep = mApp->IsIZombieLevel() ? thePlant->GetIZombieSunHealthStep() : 0; aSunHealthStep > 0) {
    int const aStageBeforeChew = thePlant->mPlantHealth / aSunHealthStep;
    int const aStageAfterChew = (thePlant->mPlantHealth - DAMAGE_PER_EAT) / aSunHealthStep;
    if (aStageAfterChew < aStageBeforeChew || thePlant->mPlantHealth - DAMAGE_PER_EAT <= 0) {
      mBoard->AddCoin(thePlant->mX, thePlant->mY, CoinType::Of<Coins::Sun>(), CoinMotion::COIN_MOTION_FROM_PLANT);
    }
  }

  thePlant->mPlantHealth -= DAMAGE_PER_EAT;
  thePlant->mRecentlyEatenCountdown = 50;
  if (mApp->IsIZombieLevel() && mJustGotShotCounter < -500 && thePlant->HasTrait(PlantTraits::TOUGH_DEFENSE)) {
    thePlant->mPlantHealth -= DAMAGE_PER_EAT;
  }

  if (thePlant->mPlantHealth <= 0) {
    mApp->PlaySample(SOUND_GULP);

    mBoard->mStats.mPlantsEaten++;
    thePlant->Die();
    mBoard->mChallenge->GetMinigame().ZombieAtePlant(this, thePlant);

    if ((mBoard->mLevel >= 2 && mBoard->mLevel <= 4 && mApp->IsFirstTimeAdventureMode()) && (thePlant->mPlantCol > 4 && mBoard->mPlants.GetSize() < 15 &&
                                                                                             thePlant->Is<Plants::Peashooter>())) {
      mBoard->mTutorial.DisplayAdvice("[ADVICE_PEASHOOTER_DIED]", MessageStyle::MESSAGE_STYLE_HINT_TALL_FAST,
                                      AdviceType::ADVICE_PEASHOOTER_DIED);
    }
  }
}

void Zombie::EatZombie(Zombie *theZombie) {
  theZombie->TakeDamage(DAMAGE_PER_EAT,
                        GetBit(DamageFlags::DAMAGE_BYPASSES_SHIELD) | GetBit(DamageFlags::DAMAGE_DOESNT_CAUSE_FLASH));
  StartEating();
  if (theZombie->mBodyHealth <= 0) {
    mApp->PlaySample(SOUND_GULP);
  }
}

void Zombie::PlayZombieAppearSound() {
  if (auto aAppearSound = GetDefinition().mAppearSound) {
    mApp->PlayFoley(*aAppearSound);
  }
}

void Zombie::StartZombieSound() {
  if (mActiveLoopSound) {
    return;
  }

  if ((mZombiePhase == ZombiePhase::PHASE_JACK_IN_THE_BOX_RUNNING && mHasHead) ||
      mZombiePhase == ZombiePhase::PHASE_DIGGER_TUNNELING) {
    mActiveLoopSound = GetDefinition().mLoopSound;
    if (mActiveLoopSound) {
      mApp->PlayFoley(*mActiveLoopSound);
      mPlayingSong = true;
    }
  }
}

void Zombie::StopZombieSound() {
  StopLoopSound();
}

void Zombie::StopLoopSound() {
  if (mActiveLoopSound) {
    mApp->mSoundSystem->StopFoley(*mActiveLoopSound);
    mActiveLoopSound.reset();
  }
  mPlayingSong = false;
}

float Zombie::GetPosYBasedOnRow(int theRow) {
  if (!IsOnBoard()) {
    return 0.0f;
  }

  if (IsOnHighGround()) {
    if (mAltitude < HIGH_GROUND_HEIGHT) {
      mZombieHeight = ZombieHeight::HEIGHT_UP_TO_HIGH_GROUND;
    }
    mOnHighGround = true;
  }

  float aPosY = mBoard->mGrid.GetPosYBasedOnRow(mPosX + 40.0f, theRow) - 30.0f;
  float const aRowOffsetY = GetDefinition().mRowOffsetY;
  if (aRowOffsetY != 0.0f) {
    aPosY -= aRowOffsetY;
  }

  return aPosY;
}

Zombie::~Zombie() {
  AttachmentDie(mAttachmentID);
  StopLoopSound();
}

void Zombie::SetRow(int theRow) {
  TOD_ASSERT(theRow >= 0 && theRow < MAX_GRID_SIZE_Y);

  mRow = ClampInt(theRow, 0, MAX_GRID_SIZE_Y - 1);
  mRenderOrder = Board::MakeRenderOrder(RenderLayer::RENDER_LAYER_ZOMBIE, mRow, 4);
}

void Zombie::RiseFromGrave(int theCol, int theRow) {
  TOD_ASSERT(mZombiePhase == ZombiePhase::PHASE_ZOMBIE_NORMAL);

  mPosX = mBoard->mGrid.GridToPixelX(theCol, mRow) - 25;
  mPosY = GetPosYBasedOnRow(theRow);
  SetRow(theRow);
  mX = static_cast<int>(mPosX);
  mY = static_cast<int>(mPosY);
  mAltitude = CLIP_HEIGHT_OFF;
  mZombiePhase = ZombiePhase::PHASE_RISING_FROM_GRAVE;
  mPhaseCounter = 150;

  if (mBoard->mScenery.StageHasPool()) {
    mAltitude = -150.0f;
    mInPool = true;
    mPhaseCounter = 50;
    mZombieHeight = ZombieHeight::HEIGHT_ZOMBIE_NORMAL;

    StartWalkAnim(0);
    ReanimIgnoreClipRect("Zombie_duckytube", false);
    ReanimIgnoreClipRect("Zombie_whitewater", false);
    ReanimIgnoreClipRect("Zombie_outerarm_hand", false);
    ReanimIgnoreClipRect("Zombie_innerarm3", false);

    Reanimation *aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
    TodParticleSystem *aParticle = mApp->AddTodParticle(0.0f, 0.0f, 0, ParticleEffect::PARTICLE_ZOMBIE_SEAWEED);
    OverrideParticleScale(aParticle);

    if (aParticle) {
      const ZombieDefinition &aDefinition = GetDefinition();
      aBodyReanim->AttachParticleToTrack(aDefinition.mSeaweedHeadTrack, aParticle, aDefinition.mSeaweedHeadX, 20.0f);
    }

    TodParticleSystem *aParticle2 = mApp->AddTodParticle(0.0f, 0.0f, 0, ParticleEffect::PARTICLE_ZOMBIE_SEAWEED);
    if (aParticle2) {
      OverrideParticleScale(aParticle2);
      aBodyReanim->AttachParticleToTrack("Zombie_outerarm_upper", aParticle2, 5.0f, 5.0f);
    }

    TodParticleSystem *aParticle3 = mApp->AddTodParticle(0.0f, 0.0f, 0, ParticleEffect::PARTICLE_ZOMBIE_SEAWEED);
    if (aParticle3) {
      OverrideParticleScale(aParticle3);
      aBodyReanim->AttachParticleToTrack("Zombie_duckytube", aParticle3, 77.0f, 20.0f);
    }

    PoolSplash(false);
  } else {
    float const aParticleX = mPosX + 60.0f;
    float aParticleY = mPosY + 110.0f;
    if (IsOnHighGround()) {
      aParticleY -= HIGH_GROUND_HEIGHT;
    }

    int const aRenderOrder = Board::MakeRenderOrder(RenderLayer::RENDER_LAYER_PARTICLE, theRow, 0);
    if (mApp->IsWhackAZombieLevel()) {
      mApp->PlayFoley(FoleyType::FOLEY_DIRT_RISE);
      mApp->AddTodParticle(aParticleX, aParticleY, aRenderOrder, ParticleEffect::PARTICLE_WHACK_A_ZOMBIE_RISE);
    } else {
      mApp->PlayFoley(FoleyType::FOLEY_GRAVESTONE_RUMBLE);
      mApp->AddTodParticle(aParticleX, aParticleY, aRenderOrder, ParticleEffect::PARTICLE_ZOMBIE_RISE);
    }
  }
}

bool Zombie::HasTrait(ZombieType theZombieType, ZombieTraits theTrait) {
  return theZombieType && HasFlag(theZombieType->mTraits, theTrait);
}

bool Zombie::HasTrait(ZombieTraits theTrait) const {
  return HasFlag(GetDefinition().mTraits, theTrait);
}

bool Zombie::IsGargantuar() const {
  return HasTrait(ZombieTraits::GARGANTUAR);
}

bool Zombie::IsVehicle() const {
  return HasTrait(ZombieTraits::VEHICLE);
}

bool Zombie::IsZombotany() const {
  return IsZombotany(GetType());
}

bool Zombie::IsZombotany(ZombieType theZombieType) {
  return HasTrait(theZombieType, ZombieTraits::ZOMBOTANY);
}

bool Zombie::ZombieTypeCanGoInPool(ZombieType theZombieType) {
  return HasTrait(theZombieType, ZombieTraits::CAN_ENTER_POOL);
}

bool Zombie::ZombieTypeCanGoOnHighGround(ZombieType theZombieType) {
  return !HasTrait(theZombieType, ZombieTraits::STAYS_OFF_HIGH_GROUND);
}

Rect Zombie::GetZombieRect() {
  Rect aZombieRect = mZombieRect;
  if (IsWalkingBackwards()) {
    aZombieRect.mX = mWidth - aZombieRect.mX - aZombieRect.mWidth;
  }

  ZombieDrawPosition aDrawPos;
  ZombieRenderer::GetDrawPos(*this, aDrawPos);
  aZombieRect.Offset(mX, static_cast<int>(mY + aDrawPos.mBodyY));
  if (aDrawPos.mClipHeight > CLIP_HEIGHT_LIMIT) {
    aZombieRect.mHeight = static_cast<int>(aZombieRect.mHeight - aDrawPos.mClipHeight);
  }

  return aZombieRect;
}

Rect Zombie::GetZombieAttackRect() {
  Rect aAttackRect = mZombieAttackRect;
  if (mZombiePhase == ZombiePhase::PHASE_POLEVAULTER_IN_VAULT || mZombiePhase == ZombiePhase::PHASE_DOLPHIN_IN_JUMP) {
    aAttackRect = Rect(-40, 0, 100, 115);
  }

  if (IsWalkingBackwards()) {
    aAttackRect.mX = mWidth - aAttackRect.mX - aAttackRect.mWidth;
  }

  ZombieDrawPosition aDrawPos;
  ZombieRenderer::GetDrawPos(*this, aDrawPos);
  aAttackRect.Offset(mX, static_cast<int>(mY + aDrawPos.mBodyY));
  if (aDrawPos.mClipHeight > CLIP_HEIGHT_LIMIT) {
    aAttackRect.mHeight = static_cast<int>(aAttackRect.mHeight - aDrawPos.mClipHeight);
  }

  return aAttackRect;
}

bool Zombie::IsTangleKelpTarget() {
  return mZombieHeight == ZombieHeight::HEIGHT_DRAGGED_UNDER || IsGrabbedByTangleKelp();
}

bool Zombie::IsGrabbedByTangleKelp() {
  if (!mBoard->mMayHaveTangleKelpTargets) {
    return false;
  }
  ZombieID const anId = mBoard->ZombieGetID(this);
  return std::ranges::any_of(mBoard->Plants(), [anId](const Plant *thePlant) {
    return thePlant->mTargetZombieID == anId && thePlant->Is<Plants::TangleKelp>();
  });
}

bool Zombie::IsSquashTarget(Plant *theExcept) {
  ZombieID const anId = mBoard->ZombieGetID(this);
  return std::ranges::any_of(mBoard->Plants(), [anId, theExcept](const Plant *thePlant) {
    return thePlant != theExcept && thePlant->mTargetZombieID == anId && thePlant->Is<Plants::Squash>();
  });
}

bool Zombie::IsFlying() const {
  return mZombiePhase == ZombiePhase::PHASE_BALLOON_FLYING || mZombiePhase == ZombiePhase::PHASE_BALLOON_POPPING;
}

void Zombie::UpdateZombieChimney() {
  if (mBoard->mScenery.mBackground == BackgroundType::BACKGROUND_5_ROOF ||
      mBoard->mScenery.mBackground == BackgroundType::BACKGROUND_6_BOSS) {
    mAltitude = TodAnimateCurve(4000, 5000, mBoard->mCutScene->mCutsceneTime, 200, 0, TodCurves::CURVE_EASE_IN);
  }
}

void Zombie::WalkIntoHouse() {
  const ZombieDefinition &aDefinition = GetDefinition();
  AttachmentDetachCrossFadeParticleType(mAttachmentID, ParticleEffect::PARTICLE_ZAMBONI_SMOKE, nullptr);
  mFromWave = Zombie::ZOMBIE_WAVE_WINNER;
  ReanimReenableClipping();

  if (mZombiePhase == ZombiePhase::PHASE_POLEVAULTER_PRE_VAULT) {
    mZombiePhase = ZombiePhase::PHASE_POLEVAULTER_POST_VAULT;
    StartWalkAnim(0);
  }

  if (mBoard->mScenery.mBackground == BackgroundType::BACKGROUND_1_DAY ||
      mBoard->mScenery.mBackground == BackgroundType::BACKGROUND_2_NIGHT ||
      mBoard->mScenery.mBackground == BackgroundType::BACKGROUND_3_POOL ||
      mBoard->mScenery.mBackground == BackgroundType::BACKGROUND_4_FOG) {
    mPosY = 290.0f;
    mRenderOrder = Board::MakeRenderOrder(RenderLayer::RENDER_LAYER_ZOMBIE, 2, 0);

    if (!IsGargantuar() && mZombiePhase == ZombiePhase::PHASE_POLEVAULTER_PRE_VAULT) {
      mPosX += 35.0f;
    } else {
      mPosY += aDefinition.mLawnHouseYOffset;
    }

    if (mBoard->mScenery.StageHasPool()) {
      mPosX -= aDefinition.mPoolHouseBacktrack;
    }
  } else if (mBoard->mScenery.mBackground == BackgroundType::BACKGROUND_5_ROOF ||
             mBoard->mScenery.mBackground == BackgroundType::BACKGROUND_6_BOSS) {
    mPosX = -180.0f;
    mPosY = 250.0f;
    mZombieHeight = ZombieHeight::HEIGHT_IN_TO_CHIMNEY;
    mRenderOrder = Board::MakeRenderOrder(RenderLayer::RENDER_LAYER_GRAVE_STONE, 0, 2);

    auto [aOffsetX, aOffsetY] = aDefinition.mRoofHouseOffset;
    if (aOffsetX != 0.0f) {
      mPosX += aOffsetX;
    }
    if (aOffsetY != 0.0f) {
      mPosY += aOffsetY;
    }

    Reanimation const *aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID);
    if (aBodyReanim && aBodyReanim->TrackExists("anim_idle") && aDefinition.mIdlesInChimney) {
      PlayZombieReanim("anim_idle", ReanimLoopType::REANIM_LOOP, 0, 15.0f);
    }
  }
}

bool Zombie::IsBouncing() const {
  return false;
}

bool Zombie::IsSubmerged() const {
  return false;
}

bool Zombie::IsBobsledTeamWithSled() const {
  return false;
}

bool Zombie::SquishesPlants() const {
  return false;
}

bool Zombie::CanBeChilled() const {
  return true;
}

bool Zombie::CanBeFrozen() const {
  return true;
}

bool Zombie::IsChilledByGroup() {
  return false;
}

void Zombie::LandFlyer(unsigned int /*unused*/) {
}

void Zombie::OnAddedToBoard() {
}

// Parts from the zombie it belongs together with.
void Zombie::OnMindControlled() {
  Zombie *aZombie = mBoard->ZombieTryToGet(mRelatedZombieID);
  if (aZombie) {
    aZombie->mRelatedZombieID = ZombieID::ZOMBIEID_NULL;
    mRelatedZombieID = ZombieID::ZOMBIEID_NULL;
  }
}

void Zombie::OnFrozen() {
}

void Zombie::OnThawed() {
}

void Zombie::OnButtered() {
}

void Zombie::OnButterRemoved() {
}

void Zombie::OnHelmLost() {
}

bool Zombie::CastsShadow() {
  return !HasTrait(ZombieTraits::NO_SHADOW);
}

bool Zombie::IsAboveGround() {
  return mZombieHeight == ZombieHeight::HEIGHT_UP_LADDER || mZombieHeight == ZombieHeight::HEIGHT_FALLING ||
         mZombiePhase == ZombiePhase::PHASE_IMP_GETTING_THROWN || IsBouncing() || IsFlying();
}

ZombieShadow Zombie::GetShadow() {
  if (const auto &aShadow = GetDefinition().mShadow) {
    return *aShadow;
  }
  return {23.0f, 11.0f, GetDefinition().mShadowOffsetY};
}

float Zombie::GetShadowScale(const ZombieShadow &theShadow) {
  return mScaleZombie * theShadow.mScale;
}

void Zombie::DrawBody(Graphics *theGraphics, const ZombieDrawPosition & /*unused*/, Reanimation *theBodyReanim, int theRenderGroup) {
  theBodyReanim->DrawRenderGroup(theGraphics, theRenderGroup);
  if (mCosmetics.mHasSetupZombatar) {
    mCosmetics.ColorZombatarCosmetics(*this);
    theBodyReanim->DrawRenderGroup(theGraphics, RENDER_GROUP_ZOMBATAR_COSMETICS);
  }
}

bool Zombie::AdjustDrawPos(ZombieDrawPosition & /*unused*/) {
  return false;
}

void Zombie::Setup(ZombieSetup & /*unused*/) {
}

void Zombie::UpdateBehavior() {
}

void Zombie::UpdateEveryFrame() {
}

void Zombie::UpdateOnBoard() {
}

void Zombie::UpdateBodyReanim(Reanimation * /*unused*/) {
}

bool Zombie::WalksBackwards() const {
  return false;
}

bool Zombie::IsOutOfReach() {
  return false;
}

bool Zombie::CanBeHitOffScreen() const {
  return false;
}

bool Zombie::LeavesBody() const {
  return true;
}

void Zombie::DropCoins(int theX, int theY) {
  mBoard->mBank.DropLootPiece(theX, theY, GetDefinition().mZombieValue);
}

void Zombie::OnWalk(Reanimation * /*unused*/) {
}

void Zombie::OnBodyDamage(unsigned int theDamageFlags, std::optional<int> /*unused*/, int /*unused*/) {
  UpdateDamageStates(theDamageFlags);
}

void Zombie::OnArmDamage(Reanimation * /*unused*/) {
}

void Zombie::OnArmDropped() {
}

void Zombie::OnDropHead(unsigned int /*unused*/) {
}

void Zombie::OnMowered() {
}

void Zombie::OnBurning() {
}

void Zombie::OnBurnInPlace() {
}

void Zombie::OnBurned() {
}

void Zombie::OnDying() {
}

void Zombie::OnStartDying(float /*unused*/) {
}

bool Zombie::UpdateDying(Reanimation * /*unused*/) {
  return false;
}

void Zombie::OnDeath() {
}
