#include "Objects/LawnMower.hpp"

#include "Common/ConstEnums.hpp"
#include "Common/GameConstants.hpp"
#include "Common/Resources.hpp"
#include "Gameplay/Board.hpp"
#include "Gameplay/GameModes.hpp"
#include "Gameplay/LawnGridSize.hpp"
#include "Graphics/ReanimationLawn.hpp"
#include "LawnApp.hpp"
#include "Objects/ZombieDefinition.hpp"
#include "Objects/Zombies/AllZombies.hpp"
#include "SexyAppFramework/Rect.hpp"
#include "SexyAppFramework/SexyAppBase.hpp"
#include "TodLib/Reanimator.hpp"
#include "TodLib/TodCommon.hpp"
#include "TodLib/TodFoley.hpp"

using namespace Sexy;

void LawnMower::LawnMowerInitialize(int theRow) {
  mApp = static_cast<LawnApp *>(gSexyAppBase);
  mRow = theRow;
  mBoard = mApp->mBoard;
  mRenderOrder = Board::MakeRenderOrder(RenderLayer::RENDER_LAYER_LAWN_MOWER, theRow, 0);
  mPosY = mBoard->mGrid.GetPosYBasedOnRow(mPosX + 40.0f, theRow) + 23.0f;

  ReanimationType aReanimType = ReanimationType::REANIM_NONE;
  if (mBoard->mScenery.StageHasRoof()) {
    mMowerType = LawnMowerType::LAWNMOWER_ROOF;
    aReanimType = ReanimationType::REANIM_ROOF_CLEANER;
  } else if (mRow >= 0 && mRow < MAX_GRID_SIZE_Y &&
             mBoard->mGrid.mPlantRow[mRow] == PlantRowType::PLANTROW_POOL &&
             (mApp->mPlayerInfo->mPurchases[static_cast<int>(StoreItem::STORE_ITEM_POOL_CLEANER)] != 0)) {
    mMowerType = LawnMowerType::LAWNMOWER_POOL;
    aReanimType = ReanimationType::REANIM_POOL_CLEANER;
  } else {
    mMowerType = LawnMowerType::LAWNMOWER_LAWN;
    aReanimType = ReanimationType::REANIM_LAWNMOWER;
  }

  Reanimation *aMowerReanim = mApp->AddReanimation(0.0f, 18.0f, mRenderOrder, aReanimType);
  aMowerReanim->mAnimRate = 0.0f;
  aMowerReanim->mLoopType = ReanimLoopType::REANIM_LOOP;
  aMowerReanim->mIsAttachment = true;
  aMowerReanim->OverrideScale(0.85f, 0.85f);
  mReanimID = mApp->ReanimationGetID(aMowerReanim);

  if (mMowerType == LawnMowerType::LAWNMOWER_LAWN) {
    aMowerReanim->SetFramesForLayer("anim_normal");
  } else if (mMowerType == LawnMowerType::LAWNMOWER_POOL) {
    aMowerReanim->OverrideScale(0.8f, 0.8f);
    aMowerReanim->SetFramesForLayer("anim_land");
    aMowerReanim->SetTruncateDisappearingFrames(nullptr, false);
  }

  if (mBoard->mDebug.mSuperMowerMode && mMowerType == LawnMowerType::LAWNMOWER_LAWN) {
    EnableSuperMower(true);
  }
}

void LawnMower::UpdatePool() {
  bool aIsPoolRange = false;
  if (mPosX > 26.0f && mPosX < 660.0f) {
    aIsPoolRange = true;
  }

  Reanimation *aMowerReanim = mApp->ReanimationGet(mReanimID);
  if (aIsPoolRange && mMowerHeight == MowerHeight::MOWER_HEIGHT_LAND) {
    Reanimation *aSplashReanim =
        mApp->AddReanimation(mPosX + 0.0f, mPosY + 25.0f, mRenderOrder + 1, ReanimationType::REANIM_SPLASH);
    aSplashReanim->OverrideScale(1.2f, 0.8f);
    mApp->AddTodParticle(
        mPosX + 0.0f + 50.0f, mPosY + 0.0f + 42.0f, mRenderOrder + 1, ParticleEffect::PARTICLE_PLANTING_POOL);
    mApp->PlayFoley(FoleyType::FOLEY_ZOMBIESPLASH);
    mMowerHeight = MowerHeight::MOWER_HEIGHT_DOWN_TO_POOL;
  } else if (mMowerHeight == MowerHeight::MOWER_HEIGHT_DOWN_TO_POOL) {
    mAltitude -= 2.0f;
    if (mAltitude <= -28.0f) {
      mAltitude = 0.0f;
      mMowerHeight = MowerHeight::MOWER_HEIGHT_IN_POOL;
      aMowerReanim->PlayReanim("anim_water", ReanimLoopType::REANIM_LOOP, 0, 0.0f);
    }
  } else if (mMowerHeight == MowerHeight::MOWER_HEIGHT_IN_POOL) {
    if (!aIsPoolRange) {
      mAltitude = -28.0f;
      mMowerHeight = MowerHeight::MOWER_HEIGHT_UP_TO_LAND;
      Reanimation *aSplashReanim =
          mApp->AddReanimation(mPosX + 0.0f, mPosY + 25.0f, mRenderOrder + 1, ReanimationType::REANIM_SPLASH);
      aSplashReanim->OverrideScale(1.2f, 0.8f);
      mApp->AddTodParticle(
          mPosX + 0.0f + 50.0f, mPosY + 0.0f + 42.0f, mRenderOrder + 1, ParticleEffect::PARTICLE_PLANTING_POOL);
      mApp->PlayFoley(FoleyType::FOLEY_PLANT_WATER);
      aMowerReanim->PlayReanim("anim_land", ReanimLoopType::REANIM_LOOP, 0, 0.0f);
    }
  } else if (mMowerHeight == MowerHeight::MOWER_HEIGHT_UP_TO_LAND) {
    mAltitude += 2.0f;
    if (mAltitude >= 0.0f) {
      mAltitude = 0.0f;
      mMowerHeight = MowerHeight::MOWER_HEIGHT_LAND;
    }
  }

  if (mMowerHeight == MowerHeight::MOWER_HEIGHT_IN_POOL &&
      aMowerReanim->mLoopType == ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD && aMowerReanim->mLoopCount > 0) {
    aMowerReanim->PlayReanim("anim_water", ReanimLoopType::REANIM_LOOP, 10, 35.0f);
  }
}

void LawnMower::MowZombie(Zombie *theZombie) {
  if (mMowerState == LawnMowerState::MOWER_READY) {
    StartMower();
    mChompCounter = 25;
  } else if (mMowerState == LawnMowerState::MOWER_TRIGGERED) {
    mChompCounter = 50;
  }

  if (mMowerType == LawnMowerType::LAWNMOWER_POOL) {
    mApp->PlayFoley(FoleyType::FOLEY_SHOOP);
    if (mMowerHeight == MowerHeight::MOWER_HEIGHT_IN_POOL) {
      Reanimation *aMowerReanim = mApp->ReanimationGet(mReanimID);
      aMowerReanim->PlayReanim("anim_suck", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 10, 35.0f);
    } else {
      Reanimation *aMowerReanim = mApp->ReanimationGet(mReanimID);
      aMowerReanim->PlayReanim("anim_landsuck", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 10, 35.0f);
    }

    theZombie->DieWithLoot();
  } else {
    mApp->PlayFoley(FoleyType::FOLEY_SPLAT);
    theZombie->MowDown();
  }
}

void LawnMower::Update() {
  if (mMowerState == LawnMowerState::MOWER_SQUISHED) {
    mSquishedCounter--;
    if (mSquishedCounter <= 0) {
      Die();
    }
    return;
  }

  if (mMowerState == LawnMowerState::MOWER_ROLLING_IN) {
    mRollingInCounter++;
    mPosX = TodAnimateCurveFloat(0, 100, mRollingInCounter, -160.0f, -21.0f, TodCurves::CURVE_EASE_IN_OUT);
    if (mRollingInCounter == 100) {
      mMowerState = LawnMowerState::MOWER_READY;
    }
    return;
  }

  if (mApp->mGameScene != GameScenes::SCENE_PLAYING && !mApp->HasTrait(GameModeTraits::SCRIPTED_CUTSCENE)) {
    return;
  }

  Rect const aAttackRect = GetLawnMowerAttackRect();
  for (Zombie *aZombie : mBoard->Zombies()) {
    if (aZombie->HasTrait(ZombieTraits::MOWER_IMMUNE)) {
      continue;
    }

    if ((aZombie->mRow - mRow) != 0) {
      continue;
    }

    if (aZombie->mZombiePhase != ZombiePhase::PHASE_ZOMBIE_MOWERED && !aZombie->IsTangleKelpTarget() &&
        aZombie->EffectedByDamage(
            GetBit(DamageRangeFlags::DAMAGES_GROUND) | GetBit(DamageRangeFlags::DAMAGES_SUBMERGED) |
            GetBit(DamageRangeFlags::DAMAGES_FLYING) | GetBit(DamageRangeFlags::DAMAGES_DOG) |
            GetBit(DamageRangeFlags::DAMAGES_OFF_GROUND) | GetBit(DamageRangeFlags::DAMAGES_DYING) |
            GetBit(DamageRangeFlags::DAMAGES_UNDERGROUND))) {
      Rect const aZombieRect = aZombie->GetZombieRect();
      int const aOverlap = GetRectOverlap(aAttackRect, aZombieRect);
      if ((aOverlap > aZombie->GetDefinition().mMowerMinOverlap) && (mMowerState != LawnMowerState::MOWER_READY ||
                                                                     (!aZombie->Is<Zombies::Bungee>() && aZombie->mHasHead))) {
        MowZombie(aZombie);
      }
    }
  }

  if (mMowerState != LawnMowerState::MOWER_TRIGGERED && mMowerState != LawnMowerState::MOWER_SQUISHED) {
    return;
  }

  float aSpeed = 3.33f;
  if (mMowerType == LawnMowerType::LAWNMOWER_POOL) {
    aSpeed = 2.5f;
  }
  if (mChompCounter > 0) {
    mChompCounter--;
    aSpeed = TodAnimateCurveFloat(50, 0, mChompCounter, aSpeed, 1.0f, TodCurves::CURVE_BOUNCE_SLOW_MIDDLE);
  }
  mPosX += aSpeed;
  mPosY = mBoard->mGrid.GetPosYBasedOnRow(mPosX + 40.0f, mRow) + 23.0f;

  if (mMowerType == LawnMowerType::LAWNMOWER_POOL) {
    UpdatePool();
  }
  if (mMowerType == LawnMowerType::LAWNMOWER_LAWN &&
      mRow >= 0 && mRow < MAX_GRID_SIZE_Y &&
      mBoard->mGrid.mPlantRow[mRow] == PlantRowType::PLANTROW_POOL &&
      mPosX > 50.0f) {
    Reanimation *aSplashReanim =
        mApp->AddReanimation(mPosX, mPosY + 25.0f, mRenderOrder + 1, ReanimationType::REANIM_SPLASH);
    aSplashReanim->OverrideScale(1.2f, 0.8f);
    mApp->AddTodParticle(mPosX + 50.0f, mPosY + 67.0f, mRenderOrder + 1, ParticleEffect::PARTICLE_PLANTING_POOL);
    mApp->PlaySample(SOUND_ZOMBIE_ENTERING_WATER);
    mApp->mSoundSystem->StopFoley(FoleyType::FOLEY_LAWNMOWER);
    Die();
  }
  if (mPosX > WIDE_BOARD_WIDTH) {
    Die();
  }

  mApp->ReanimationGet(mReanimID)->Update();
}

void LawnMower::Draw(Graphics *g) const {
  if (!mVisible) {
    return;
  }

  if (mMowerHeight != MowerHeight::MOWER_HEIGHT_UP_TO_LAND &&
      mMowerHeight != MowerHeight::MOWER_HEIGHT_DOWN_TO_POOL && mMowerHeight != MowerHeight::MOWER_HEIGHT_IN_POOL &&
      mMowerState != LawnMowerState::MOWER_SQUISHED) {
    int aShadowType = 0;
    float const aScaleX = 1.0f;
    float aScaleY = 1.0f;
    if (mBoard->mScenery.StageIsNight()) {
      aShadowType = 1;
    }

    float aShadowX = mPosX - 7.0f;
    float aShadowY = mPosY - mAltitude + 47.0f;
    if (mMowerType == LawnMowerType::LAWNMOWER_POOL) {
      aShadowX -= 17.0f;
      aShadowY -= 8.0f;
    }
    if (mMowerType == LawnMowerType::LAWNMOWER_ROOF) {
      aShadowX -= 9.0f;
      aShadowY -= 36.0f;
      aScaleY = 1.2f;
      if (mMowerState == LawnMowerState::MOWER_TRIGGERED) {
        aShadowY += 36.0f;
      }
    }

    if (aShadowType == 0) {
      TodDrawImageCelCenterScaledF(g, IMAGE_PLANTSHADOW, aShadowX, aShadowY, 0, 0, aScaleX, aScaleY);
    } else {
      TodDrawImageCelCenterScaledF(g, IMAGE_PLANTSHADOW2, aShadowX, aShadowY, 0, 0, aScaleX, aScaleY);
    }
  }

  Graphics aMowerGraphics(*g);
  aMowerGraphics.mTransX += mPosX + 6.0f;
  aMowerGraphics.mTransY += mPosY - mAltitude;
  if (mMowerType == LawnMowerType::LAWNMOWER_POOL) {
    if (mMowerState == LawnMowerState::MOWER_TRIGGERED) {
      aMowerGraphics.mTransY -= 7.0f;
      aMowerGraphics.mTransX -= 10.0f;
    } else {
      aMowerGraphics.mTransY -= 33.0f;
    }

    if (mMowerHeight == MowerHeight::MOWER_HEIGHT_UP_TO_LAND ||
        mMowerHeight == MowerHeight::MOWER_HEIGHT_DOWN_TO_POOL) {
      aMowerGraphics.SetClipRect(-50, -50, 150, static_cast<int>(132 + mAltitude));
    }
  } else if (mMowerType == LawnMowerType::LAWNMOWER_ROOF) {
    if (mMowerState == LawnMowerState::MOWER_TRIGGERED) {
      aMowerGraphics.mTransY -= 4.0f;
      aMowerGraphics.mTransX -= 10.0f;
    } else {
      aMowerGraphics.mTransY -= 40.0f;
    }
  }

  if (mMowerState == LawnMowerState::MOWER_TRIGGERED || mMowerState == LawnMowerState::MOWER_SQUISHED) {
    mApp->ReanimationGet(mReanimID)->Draw(&aMowerGraphics);
  } else {
    LawnMowerType aMowerType = mMowerType;
    if (mMowerType == LawnMowerType::LAWNMOWER_LAWN && mBoard->mDebug.mSuperMowerMode) {
      aMowerType = LawnMowerType::LAWNMOWER_SUPER_MOWER;
    }
    mApp->mReanimatorCache->DrawCachedMower(&aMowerGraphics, 0.0f, 19.0f, aMowerType);
  }
}

void LawnMower::Die() {
  mDead = true;
  mApp->RemoveReanimation(mReanimID);
  if (mBoard->mCompletion.mBonusLawnMowersRemaining > 0 && !mBoard->mCompletion.HasLevelAwardDropped()) {
    LawnMower *aLawnMower = mBoard->mLawnMowers.DataArrayAlloc();
    aLawnMower->LawnMowerInitialize(mRow);
    aLawnMower->mMowerState = LawnMowerState::MOWER_ROLLING_IN;
    mBoard->mCompletion.mBonusLawnMowersRemaining--;
  }
}

void LawnMower::StartMower() {
  if (mMowerState == LawnMowerState::MOWER_TRIGGERED) {
    return;
  }

  Reanimation *aMowerReanim = mApp->ReanimationGet(mReanimID);
  if (mMowerType == LawnMowerType::LAWNMOWER_POOL) {
    aMowerReanim->mAnimRate = 35.0f;
    mApp->PlayFoley(FoleyType::FOLEY_POOL_CLEANER);
  } else {
    aMowerReanim->mAnimRate = 70.0f;
    mApp->PlayFoley(FoleyType::FOLEY_LAWNMOWER);
  }

  if (mRow >= 0 && mRow < MAX_GRID_SIZE_Y) {
    mBoard->mWaves.mWaveRowGotLawnMowered[mRow] = mBoard->mWaves.mCurrentWave;
  }
  mBoard->mStats.mTriggeredLawnMowers++;
  mMowerState = LawnMowerState::MOWER_TRIGGERED;
}

void LawnMower::SquishMower() {
  Reanimation *aMowerReanim = mApp->ReanimationTryToGet(mReanimID);
  if (aMowerReanim) {
    aMowerReanim->OverrideScale(0.85f, 0.22f);
    aMowerReanim->SetPosition(-11.0f, 65.0f);
  }

  mMowerState = LawnMowerState::MOWER_SQUISHED;
  mSquishedCounter = 500;
  mApp->PlayFoley(FoleyType::FOLEY_SQUISH);
}

Rect LawnMower::GetLawnMowerAttackRect() const {
  return {static_cast<int>(mPosX), static_cast<int>(mPosY), 50, 80};
}

void LawnMower::EnableSuperMower(bool theEnable) const {
  if (mMowerType == LawnMowerType::LAWNMOWER_LAWN) {
    mApp->ReanimationGet(mReanimID)->SetFramesForLayer(theEnable ? "anim_tricked" : "anim_normal");
  }
}
