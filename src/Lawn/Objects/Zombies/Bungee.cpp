#include "Objects/Zombies/Bungee.hpp"

#include <algorithm>
#include <array>
#include <span>

#include "Common/ConstEnums.hpp"
#include "Common/GameConstants.hpp"
#include "Common/Resources.hpp"
#include "Gameplay/Board.hpp"
#include "Gameplay/Challenge.hpp"
#include "Gameplay/LawnGridSize.hpp"
#include "LawnApp.hpp"
#include "Objects/Plant.hpp"
#include "Objects/PlantDefinition.hpp"
#include "Objects/PlantType.hpp"
#include "Objects/Plants/AllPlants.hpp"
#include "Objects/Zombie.hpp"
#include "Objects/ZombieDefinition.hpp"
#include "Objects/ZombieRenderer.hpp"
#include "Objects/ZombieSetup.hpp"
#include "Objects/Zombies/Boss.hpp"
#include "Save/SaveContext.hpp"
#include "SexyAppFramework/Rect.hpp"
#include "TodLib/Reanimator.hpp"
#include "TodLib/TodCommon.hpp"
#include "TodLib/TodDebug.hpp"
#include "TodLib/TodFoley.hpp"
#include "TodLib/TodParticle.hpp"

using namespace Sexy;

namespace Zombies {
constinit const ZombieDefinition Bungee::DEFINITION = {
    .mReanimationType = ReanimationType::REANIM_BUNGEE,
    .mZombieValue = 3,
    .mFirstAllowedWave = 10,
    .mPickWeight = 1000,
    .mZombieName = "BUNGEE_ZOMBIE",
    .mTraits = ZombieTraits::NO_WALKING | ZombieTraits::DOES_NOT_EAT |
               ZombieTraits::KEEPS_BODY_PARTS | ZombieTraits::MOWER_LEAVES_NO_BODY |
               ZombieTraits::BURNS_IN_PLACE,
    .mBodyHealth = 450,
    .mBodyRect = Rect(-20, 22, 110, 94),
    .mAttackRect = Rect(0, 0, 0, 0),
    .mIceTrap = ZombieOverlay{1.0f, -23.0f, 1.2f},
    .mAlmanacWindowOffset = std::array{-4, 3},
    .mAlmanacPortraitOffset = std::array{15, 0},
    .mPacketCost = 125,
    .mPacketLayout = {0.3f, 1.0f, -1.0f},
};

void Bungee::Setup(ZombieSetup &theSetup) {
  mBodyHealth = GetDefinition().mBodyHealth;
  mAnimFrames = 4;
  mAltitude = BUNGEE_ZOMBIE_HEIGHT + RandRangeInt(0, 150);
  mVelX = 0.0f;

  if (IsOnBoard()) {
    PickTarget(-1);

    if (mDead) {
      theSetup.mCancelled = true;
      return;
    }

    mZombiePhase = ZombiePhase::PHASE_BUNGEE_DIVING;
  } else {
    mZombiePhase = ZombiePhase::PHASE_BUNGEE_CUTSCENE;
    mPhaseCounter = RandRangeInt(0, 200);
  }

  PlayZombieReanim("anim_drop", ReanimLoopType::REANIM_LOOP, 0, 24.0f);
  Reanimation *aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
  aBodyReanim->AssignRenderGroupToPrefix("Zombie_bungi_rightarm_lower2", RENDER_GROUP_ARMS);
  aBodyReanim->AssignRenderGroupToPrefix("Zombie_bungi_rightarm_hand2", RENDER_GROUP_ARMS);
  aBodyReanim->AssignRenderGroupToPrefix("Zombie_bungi_leftarm_lower2", RENDER_GROUP_ARMS);
  aBodyReanim->AssignRenderGroupToPrefix("Zombie_bungi_leftarm_hand2", RENDER_GROUP_ARMS);
  aBodyReanim->SetTruncateDisappearingFrames(nullptr, false);

  theSetup.mRenderLayer = RenderLayer::RENDER_LAYER_GRAVE_STONE;
  theSetup.mRenderOffset = 7;
  mZombieRect = GetDefinition().mBodyRect;
  mZombieAttackRect = GetDefinition().mAttackRect;
  mVariant = false;
}

int Bungee::CountBungeesTargetingSunFlowers() {
  return static_cast<int>(std::ranges::count_if(mBoard->Zombies(), [this](Zombie *theZombie) {
    const Bungee *aBungee = theZombie->IsDeadOrDying() ? nullptr : theZombie->As<Bungee>();
    if (aBungee == nullptr || aBungee->mTargetCol == -1) {
      return false;
    }

    const Plant *aPlant = mBoard->mGrid.GetTopPlantAt(aBungee->mTargetCol, aBungee->mRow, PlantPriority::TOPPLANT_BUNGEE_ORDER);
    return aPlant && aPlant->MakesSun();
  }));
}

void Bungee::PickTarget(int theColumn) {
  bool aAllowSunFlowerTarget = true;
  if (CountBungeesTargetingSunFlowers() == mBoard->CountSunFlowers() - 1) {
    aAllowSunFlowerTarget = false;
  }

  std::array<TodWeightedGridArray, MAX_GRID_SIZE_X * MAX_GRID_SIZE_Y> aPicks{};
  int aPickCount = 0;

  for (int aCol = 0; aCol < MAX_GRID_SIZE_X; aCol++) {
    if (theColumn == -1 || theColumn == aCol) {
      for (int aY = 0; aY < MAX_GRID_SIZE_Y; aY++) {
        int aWeight = 1;
        if (mBoard->mGrid.GetGraveStoneAt(aCol, aY) || mBoard->mGrid.mGridSquareType[aCol][aY] == GridSquareType::GRIDSQUARE_DIRT) {
          continue;
        }

        const Plant *aPlant = mBoard->mGrid.GetTopPlantAt(aCol, aY, PlantPriority::TOPPLANT_BUNGEE_ORDER);
        if (aPlant) {
          if (!aAllowSunFlowerTarget && aPlant->MakesSun()) {
            continue;
          }

          if (aPlant->HasTrait(PlantTraits::BUNGEE_CANNOT_STEAL)) {
            continue;
          }

          aWeight = 10000;
        }

        if (!mBoard->mWaves.BungeeIsTargetingCell(aCol, aY)) {
          aPicks[aPickCount].mX = aCol;
          aPicks[aPickCount].mY = aY;
          aPicks[aPickCount].mWeight = aWeight;
          aPickCount++;
        }
      }
    }
  }

  if (aPickCount == 0) {
    DieNoLoot();
    return;
  }

  TodWeightedGridArray const *aGrid = TodPickFromWeightedGridArray(std::span(aPicks).first(aPickCount));
  mTargetCol = aGrid->mX;
  SetRow(aGrid->mY);
  mPosX = mBoard->mGrid.GridToPixelX(mTargetCol, mRow);
  mPosY = GetPosYBasedOnRow(mRow);
}

void Bungee::DropZombie(Zombie *theDroppedZombie, int theGridX, int theGridY) {
  mTargetCol = theGridX;
  SetRow(theGridY);
  mPosX = mBoard->mGrid.GridToPixelX(mTargetCol, mRow);
  mPosY = GetPosYBasedOnRow(mRow);
  PlayZombieReanim("anim_raise", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 0, 36.0f);
  mRelatedZombieID = mBoard->ZombieGetID(theDroppedZombie);

  theDroppedZombie->mPosX = mPosX - 15.0f;
  theDroppedZombie->SetRow(theGridY);
  theDroppedZombie->mPosY = GetPosYBasedOnRow(theGridY);
  theDroppedZombie->mZombieHeight = ZombieHeight::HEIGHT_GETTING_BUNGEE_DROPPED;
  theDroppedZombie->PlayZombieReanim("anim_idle", ReanimLoopType::REANIM_LOOP, 0, 0.0f);
  theDroppedZombie->mRenderOrder = mRenderOrder + 1;
}

void Bungee::StealTarget() {
  PlayZombieReanim("anim_grab", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 20, 24.0f);

  Plant *aPlant = mBoard->mGrid.GetTopPlantAt(mTargetCol, mRow, PlantPriority::TOPPLANT_BUNGEE_ORDER);
  if (aPlant && !aPlant->NotOnGround()) {
    TOD_ASSERT(!aPlant->Is<Plants::GraveBuster>());

    if (!aPlant->HasTrait(PlantTraits::BUNGEE_CANNOT_STEAL)) {
      mTargetPlantID = mBoard->mPlants.GetId(aPlant);
      aPlant->mOnBungeeState = PlantOnBungeeState::GETTING_GRABBED_BY_BUNGEE;
      mRenderOrder = Board::MakeRenderOrder(RenderLayer::RENDER_LAYER_PROJECTILE, mRow, 0);
    }
  }
}

void Bungee::LiftTarget() {
  PlayZombieReanim("anim_raise", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 0, 36.0f);

  Plant *aPlant = mBoard->mPlants.TryGet(static_cast<PlantID>(static_cast<unsigned int>(mTargetPlantID)));
  if (aPlant == nullptr) {
    return;
  }

  for (Zombie *aZombie : mBoard->Zombies()) {
    auto *aBungee = aZombie->As<Bungee>();
    if (aBungee && aBungee != this && aBungee->mTargetPlantID == mTargetPlantID) {
      aBungee->mTargetPlantID = PlantID::PLANTID_NULL;
    }
  }

  aPlant->mOnBungeeState = PlantOnBungeeState::RISING_WITH_BUNGEE;
  if (mBoard) {
    mBoard->mGrid.InvalidatePlantGrid();
  }
  mApp->PlayFoley(FoleyType::FOLEY_FLOOP);

  Reanimation *aPlantReanim = mApp->ReanimationTryToGet(aPlant->mBodyReanimID);
  if (aPlantReanim) {
    aPlantReanim->mAnimRate = 0.1f;
  }

  if (aPlant->HasTrait(PlantTraits::KEEPS_PUMPKIN_AFLOAT) &&
      mBoard->mGrid.GetTopPlantAt(mTargetCol, mRow, PlantPriority::TOPPLANT_ONLY_PUMPKIN)) {
    mBoard->NewPlant(mTargetCol, mRow, SeedType::Of<Plants::LilyPad>(), SeedType());
  }

  if (mApp->IsIZombieLevel()) {
    mBoard->mChallenge->mIZombie.PlantDropRemainingSun(aPlant);
  }
}

void Bungee::Land() {
  if (mZombiePhase == ZombiePhase::PHASE_BUNGEE_DIVING && mAltitude < 1500.0f && !mApp->IsFinalBossLevel()) {
    mApp->PlayFoley(FoleyType::FOLEY_BUNGEE_SCREAM);
    mZombiePhase = ZombiePhase::PHASE_BUNGEE_DIVING_SCREAMING;
  }

  if (mAltitude > 40.0f) {
    return;
  }

  Plants::UmbrellaLeaf *aPlant = mBoard->mGrid.FindUmbrellaPlant(mTargetCol, mRow);
  if (aPlant) {
    mApp->PlaySample(SOUND_BOING);
    mApp->PlayFoley(FoleyType::FOLEY_UMBRELLA);

    aPlant->DoSpecial();
    aPlant->TakeBlockDamage(20);

    mZombiePhase = ZombiePhase::PHASE_BUNGEE_RISING;
    mRenderOrder = Board::MakeRenderOrder(RenderLayer::RENDER_LAYER_TOP, 0, 1);
    mHitUmbrella = true;

    return;
  }

  if (mAltitude > 0.0f) {
    return;
  }

  mAltitude = 0.0f;
  Zombie *aZombie = mBoard->ZombieTryToGet(mRelatedZombieID);
  if (aZombie) {
    aZombie->mZombieHeight = ZombieHeight::HEIGHT_ZOMBIE_NORMAL;
    aZombie->StartWalkAnim(0);

    mRelatedZombieID = ZombieID::ZOMBIEID_NULL;
    mZombiePhase = ZombiePhase::PHASE_BUNGEE_RISING;
    PlayZombieReanim("anim_raise", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 0, 36.0f);
  } else {
    mZombiePhase = ZombiePhase::PHASE_BUNGEE_AT_BOTTOM;
    mPhaseCounter = 300;
    PlayZombieReanim("anim_idle", ReanimLoopType::REANIM_LOOP, 5, 24.0f);
    mApp->ReanimationGet(mBodyReanimID)->mAnimTime = 0.5f;
  }
}

void Bungee::UpdateEveryFrame() {
  if (IsDeadOrDying() || mStatus.IsImmobilized()) {
    return;
  }

  if (mZombiePhase == ZombiePhase::PHASE_BUNGEE_DIVING || mZombiePhase == ZombiePhase::PHASE_BUNGEE_DIVING_SCREAMING) {
    float const aOldAltitude = mAltitude;
    mAltitude -= 8.0f;
    if (mAltitude <= BUNGEE_ZOMBIE_HEIGHT - 404.0f && aOldAltitude > BUNGEE_ZOMBIE_HEIGHT - 404.0f &&
        mRelatedZombieID == ZombieID::ZOMBIEID_NULL) {
      mApp->PlayFoley(FoleyType::FOLEY_GRASSSTEP);
    }

    Land();
  } else if (mZombiePhase == ZombiePhase::PHASE_BUNGEE_AT_BOTTOM) {
    if (mPhaseCounter <= 0) {
      StealTarget();
      mZombiePhase = ZombiePhase::PHASE_BUNGEE_GRABBING;
    }
  } else if (mZombiePhase == ZombiePhase::PHASE_BUNGEE_GRABBING) {
    Reanimation const *aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
    if (aBodyReanim->mLoopCount > 0) {
      LiftTarget();
      mZombiePhase = ZombiePhase::PHASE_BUNGEE_RISING;
    }
  } else if (mZombiePhase == ZombiePhase::PHASE_BUNGEE_HIT_OUCHY) {
    if (mPhaseCounter <= 0) {
      DieWithLoot();
    }
  } else if (mZombiePhase == ZombiePhase::PHASE_BUNGEE_RISING) {
    mAltitude += 8.0f;
    if (mAltitude >= 600.0f) {
      DieNoLoot();
    }
  } else if (mZombiePhase == ZombiePhase::PHASE_BUNGEE_CUTSCENE) {
    mAltitude = TodAnimateCurve(200, 0, mPhaseCounter, 40, 0, TodCurves::CURVE_SIN_WAVE);
    if (mPhaseCounter <= 0) {
      mPhaseCounter = 200;
    }
  }

  mX = static_cast<int>(mPosX);
  mY = static_cast<int>(mPosY);
}

void Bungee::DropPlant() {
  if (mZombiePhase == ZombiePhase::PHASE_BUNGEE_GRABBING) {
    Plant *aPlant = mBoard->mPlants.TryGet(mTargetPlantID);
    if (aPlant) {
      if (aPlant->mOnBungeeState == PlantOnBungeeState::GETTING_GRABBED_BY_BUNGEE) {
        aPlant->mOnBungeeState = PlantOnBungeeState::NOT_ON_BUNGEE;
      } else if (aPlant->mOnBungeeState == PlantOnBungeeState::RISING_WITH_BUNGEE) {
        aPlant->Die();
      }

      mTargetPlantID = PlantID::PLANTID_NULL;
    }
  }
}

void Bungee::OnDeath() {
  if (mBoard == nullptr) {
    return;
  }

  DropPlant();
  Plant *aPlant = mBoard->mPlants.TryGet(mTargetPlantID);
  if (aPlant) {
    mBoard->mStats.mPlantsEaten++;
    aPlant->Die();
  }

  Zombie *aZombie = mBoard->ZombieTryToGet(mRelatedZombieID);
  if (aZombie && !aZombie->mDead) {
    aZombie->DieNoLoot();
  }
}

void Bungee::DrawBody(Graphics *theGraphics, const ZombieDrawPosition & /*theDrawPos*/, Reanimation * /*theBodyReanim*/, int /*theRenderGroup*/) {
  Reanimation *aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
  DrawCord(theGraphics, -22);
  aBodyReanim->Draw(theGraphics);

  Zombie *aDroppedZombie = mBoard->ZombieTryToGet(mRelatedZombieID);
  if (aDroppedZombie) {
    Graphics aDropGraphics(*theGraphics);
    aDropGraphics.mTransY -= mAltitude;
    aDropGraphics.mTransX += aDroppedZombie->mPosX - mPosX;

    ZombieDrawPosition aDroppedDrawPos;
    ZombieRenderer::GetDrawPos(*aDroppedZombie, aDroppedDrawPos);
    aDroppedZombie->mRenderer.DrawReanim(*aDroppedZombie, &aDropGraphics, aDroppedDrawPos, RENDER_GROUP_NORMAL);
  } else {
    Plant *aPlant = mBoard->mPlants.TryGet(static_cast<PlantID>(static_cast<unsigned int>(mTargetPlantID)));
    if (aPlant) {
      Graphics aPlantGraphics(*theGraphics);
      aPlantGraphics.mTransY += 30.0f - mAltitude;
      if (mZombiePhase == ZombiePhase::PHASE_BUNGEE_RISING && aPlant->IsSpiky()) {
        aPlantGraphics.mTransY -= 34.0f;
      }

      if (aPlant->mPlantCol <= 4 && mBoard->mScenery.StageHasRoof()) {
        aPlantGraphics.mTransY += 10;
      }

      aPlant->Draw(&aPlantGraphics);

      if (aPlant->mSleepingReanimID != ReanimationID::REANIMATIONID_NULL) {
        Reanimation *aSleepReanim = mApp->ReanimationTryToGet(aPlant->mSleepingReanimID);
        if (aSleepReanim != nullptr) {
          aSleepReanim->mRenderOrder = mRenderOrder + 2;
          auto const aPosition = aPlant->GetSleepReanimPosition(aPlantGraphics.mTransX, aPlantGraphics.mTransY);
          aSleepReanim->SetPosition(aPosition.mX, aPosition.mY);
        }
      }

      if (aPlant->mParticleID != ParticleSystemID::PARTICLESYSTEMID_NULL) {
        TodParticleSystem *aParticle = mApp->ParticleTryToGet(aPlant->mParticleID);
        if (aParticle != nullptr) {
          aParticle->mRenderOrder = mRenderOrder + 2;
          float aPosX = aPlantGraphics.mTransX;
          float aPosY = aPlantGraphics.mTransY;
          if (aPlant->Is<Plants::Plantern>()) {
            aPosX += 40.0f;
            aPosY += 40.0f;
          }
          aParticle->SystemMove(aPosX, aPosY);
        }
      }
    }
  }

  aBodyReanim->DrawRenderGroup(theGraphics, RENDER_GROUP_ARMS);
}

void Bungee::DrawTarget(Graphics *theGraphics) {
  if (!IsOnBoard() || mApp->IsFinalBossLevel()) {
    return;
  }

  if (mZombiePhase == ZombiePhase::PHASE_BUNGEE_HIT_OUCHY || mZombiePhase == ZombiePhase::PHASE_BUNGEE_RISING) {
    return;
  }

  if (mRelatedZombieID != ZombieID::ZOMBIEID_NULL) {
    return;
  }

  ZombieDrawPosition aDrawPos;
  ZombieRenderer::GetDrawPos(*this, aDrawPos);
  float aTargetX = mX + 10.0f;
  float aTargetY = mY + 60.0f + aDrawPos.mBodyY + aDrawPos.mImageOffsetY;
  if (mZombiePhase == ZombiePhase::PHASE_BUNGEE_DIVING || mZombiePhase == ZombiePhase::PHASE_BUNGEE_DIVING_SCREAMING) {
    aTargetX += TodAnimateCurveFloat(BUNGEE_ZOMBIE_HEIGHT, BUNGEE_ZOMBIE_HEIGHT - 400, static_cast<int>(mAltitude), 30.0f, 0.0f,
                                     TodCurves::CURVE_LINEAR);
    aTargetY += TodAnimateCurveFloat(BUNGEE_ZOMBIE_HEIGHT, BUNGEE_ZOMBIE_HEIGHT - 400, static_cast<int>(mAltitude), -600.0f,
                                     0.0f, TodCurves::CURVE_LINEAR);
  }

  theGraphics->DrawImageF(IMAGE_BUNGEETARGET, aTargetX, aTargetY + mAltitude);
}

void Bungee::DrawCord(Graphics *theGraphics, int theOffsetX) {
  int const aCordCelHeight = static_cast<int>(IMAGE_BUNGEECORD->GetCelHeight() * mScaleZombie);
  if (aCordCelHeight <= 0) {
    return;
  }
  float aPosX = 0.0f;
  float aPosY = 0.0f;
  GetTrackPosition("Zombie_bungi_body", aPosX, aPosY);

  bool aSetClip = false;
  Boss const *aBoss = IsOnBoard() && mApp->IsFinalBossLevel() ? mBoard->GetBossZombie() : nullptr;
  if (aBoss != nullptr) {
    int aClipAmount = 55;
    if (aBoss->mZombiePhase == ZombiePhase::PHASE_BOSS_BUNGEES_LEAVE) {
      Reanimation const *aBossReanim = mApp->ReanimationGet(aBoss->mBodyReanimID);
      aClipAmount =
          static_cast<int>(TodAnimateCurveFloatTime(0.0f, 0.2f, aBossReanim->mAnimTime, 55.0f, 0.0f, TodCurves::CURVE_LINEAR));
    }

    if (mTargetCol > aBoss->mTargetCol) {
      theGraphics->SetClipRect(Rect(static_cast<int>(-theGraphics->mTransX), static_cast<int>(aClipAmount - theGraphics->mTransY),
                                    theGraphics->mDestImage->mWidth, BOARD_HEIGHT));
      aSetClip = true;
    }
  }

  for (int i = 0; i * aCordCelHeight < aPosY; ++i) {
    float const aY = aPosY - (i + 1) * aCordCelHeight;
    TodDrawImageScaledF(theGraphics, IMAGE_BUNGEECORD, theOffsetX + 61.0f - 4.0f / mScaleZombie, aY - mPosY, mScaleZombie,
                        mScaleZombie);
  }

  if (aSetClip) {
    theGraphics->ClearClipRect();
  }
}

void Bungee::Sync(SaveContext &theContext) {
  Zombie::Sync(theContext);
  SYNC(mTargetCol);
  SYNC(mHitUmbrella);
  SYNC(mTargetPlantID);
}

bool Bungee::CanBeFrozen() const {
  return mZombiePhase == ZombiePhase::PHASE_BUNGEE_AT_BOTTOM;
}

void Bungee::OnBurning() {
  DropPlant();
}

bool Bungee::IsOutOfReach() {
  return mZombiePhase != ZombiePhase::PHASE_BUNGEE_AT_BOTTOM && mZombiePhase != ZombiePhase::PHASE_BUNGEE_GRABBING;
}

// It never walks onto or off it.
void Bungee::CheckForHighGround() {
}

bool Bungee::CastsShadow() {
  return IsOnBoard() && !mHitUmbrella;
}

bool Bungee::IsAboveGround() {
  return true;
}

ZombieShadow Bungee::GetShadow() {
  ZombieShadow aShadow = Zombie::GetShadow();
  aShadow.mOffsetX -= 12.0f;
  aShadow.mBackwardsOffsetX -= 12.0f;
  return aShadow;
}

float Bungee::GetShadowScale(const ZombieShadow & /*theShadow*/) {
  return TodAnimateCurveFloatTime(BUNGEE_ZOMBIE_HEIGHT - 1000.0f, 100.0f, mAltitude, 0.1f, 1.5f, TodCurves::CURVE_LINEAR);
}

bool Bungee::AdjustDrawPos(ZombieDrawPosition &theDrawPos) {
  theDrawPos.mImageOffsetX -= 18.0f;
  ZombieRenderer::RaiseToHighGround(*this, theDrawPos);
  return true;
}
} // namespace Zombies
