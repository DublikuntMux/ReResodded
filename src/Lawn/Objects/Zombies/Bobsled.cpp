#include "Objects/Zombies/Bobsled.hpp"

#include <algorithm>
#include <array>

#include "Common/ConstEnums.hpp"
#include "Common/GameConstants.hpp"
#include "Common/Resources.hpp"
#include "Gameplay/Board.hpp"
#include "Gameplay/LawnGridSize.hpp"
#include "LawnApp.hpp"
#include "Objects/Zombie.hpp"
#include "Objects/ZombieDefinition.hpp"
#include "Objects/ZombieRenderer.hpp"
#include "Objects/ZombieSetup.hpp"
#include "Save/SaveContext.hpp"
#include "SexyAppFramework/Rect.hpp"
#include "TodLib/Reanimator.hpp"
#include "TodLib/TodCommon.hpp"
#include "TodLib/TodDebug.hpp"

using namespace Sexy;

namespace Zombies {
constinit const ZombieDefinition Bobsled::DEFINITION = {
    .mReanimationType = ReanimationType::REANIM_BOBSLED,
    .mZombieValue = 3,
    .mFirstAllowedWave = 10,
    .mPickWeight = 2000,
    .mZombieName = "ZOMBIE_BOBSLED_TEAM",
    .mTraits = ZombieTraits::SPAWNED_ONLY | ZombieTraits::STAYS_OFF_HIGH_GROUND | ZombieTraits::CONTINUOUS_SPRITE_WALK |
               ZombieTraits::NO_DAISIES,
    .mLostArm = {
        .mStumpTrack = "Zombie_dolphinrider_outerarm_upper",
        .mStumpImage = &IMAGE_REANIM_ZOMBIE_BOBSLED_OUTERARM_UPPER2,
        .mDroppedImage = &IMAGE_REANIM_ZOMBIE_BOBSLED_OUTERARM_HAND,
    },
    .mDroppedHeadImage = &IMAGE_ZOMBIEBOBSLEDHEAD,
    .mHelmHealth = 300,
    .mBodyRect = Rect(-50, 0, 275, 115),
    .mChewEvents = std::array{0.33f, 0.83f},
    .mDeathFallTime = 0.81f,
    .mImageOffset = std::array{0, -12},
    .mShadow = ZombieShadow{20.0f, 13.0f, 13.0f},
    .mAlmanacWindowOffset = std::array{0, -8},
};

void Bobsled::Setup(ZombieSetup &theSetup) {
  theSetup.mRenderOffset = 3;

  if (theSetup.mParentZombie) {
    auto &aLeader = static_cast<Bobsled &>(*theSetup.mParentZombie);
    const auto aFreePlace = std::ranges::find(aLeader.mFollowerIDs, ZombieID::ZOMBIEID_NULL);
    TOD_ASSERT(aFreePlace != aLeader.mFollowerIDs.end());
    const int aPosition = static_cast<int>(aFreePlace - aLeader.mFollowerIDs.begin());
    if (aFreePlace != aLeader.mFollowerIDs.end()) {
      *aFreePlace = mBoard->ZombieGetID(this);
    }
    mRelatedZombieID = mBoard->ZombieGetID(&aLeader);

    mPosX = aLeader.mPosX + (aPosition + 1) * 50;
    if (aPosition == 0) {
      theSetup.mRenderOffset = 1;
      mAltitude = 9.0f;
    } else if (aPosition == 1) {
      theSetup.mRenderOffset = 2;
      mAltitude = -7.0f;
    } else {
      theSetup.mRenderOffset = 0;
      mAltitude = 9.0f;
    }
  } else {
    mPosX = WIDE_BOARD_WIDTH + 80;
    mZombieRect = GetDefinition().mBodyRect;
    mArmor.mHelmType = HelmType::HELMTYPE_BOBSLED;
    mArmor.mHelmHealth = GetDefinition().mHelmHealth;
    mAltitude = -10.0f;
  }

  mVelX = 0.6f;
  mZombiePhase = ZombiePhase::PHASE_BOBSLED_SLIDING;
  mPhaseCounter = 500;
  mVariant = false;

  if (mFromWave == ZOMBIE_WAVE_CUTSCENE) {
    PlayZombieReanim("anim_jump", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 0, 20.0f);
    mApp->ReanimationGet(mBodyReanimID)->mAnimTime = 1.0f;
    mAltitude = 18.0f;
  } else if (IsOnBoard()) {
    PlayZombieReanim("anim_push", ReanimLoopType::REANIM_LOOP, 0, 30.0f);
  }
}

void Bobsled::OnHelmLost() {
  Crash();
}

void Bobsled::Crash() {
  mAltitude = 0.0f;
  mZombieRect = Rect(36, 0, 42, 115);
  mZombiePhase = ZombiePhase::PHASE_BOBSLED_CRASHING;
  mPhaseCounter = BOBSLED_CRASH_TIME;
  StartWalkAnim(0);

  Reanimation const *aLeaderReanim = mApp->ReanimationGet(mBodyReanimID);
  for (int i = 0; i < NUM_FOLLOWERS; i++) {
    Bobsled *aFollower = GetFollower(i);
    if (aFollower == nullptr) {
      continue;
    }
    aFollower->mZombiePhase = ZombiePhase::PHASE_BOBSLED_CRASHING;
    aFollower->mPhaseCounter = BOBSLED_CRASH_TIME;
    aFollower->mPosY = GetPosYBasedOnRow(mRow);
    aFollower->mAltitude = 0.0f;
    aFollower->StartWalkAnim(0);

    Reanimation *aFollowerReanim = mApp->ReanimationGet(aFollower->mBodyReanimID);
    if (aFollowerReanim) {
      aFollower->mVelX = mVelX;
      aFollowerReanim->mAnimTime = RandRangeFloat(0.0f, 1.0f);
      aFollowerReanim->mAnimRate = aLeaderReanim->mAnimRate;
    }
  }
}

void Bobsled::UpdateBehavior() {
  if (mZombiePhase == ZombiePhase::PHASE_BOBSLED_CRASHING) {
    if (mPhaseCounter == 0) {
      mZombiePhase = ZombiePhase::PHASE_ZOMBIE_NORMAL;
      if (GetPosition() == 0) {
        for (int i = 0; i < NUM_FOLLOWERS; i++) {
          Bobsled *aZombie = GetFollower(i);
          mFollowerIDs[i] = ZombieID::ZOMBIEID_NULL;
          if (aZombie) {
            aZombie->mRelatedZombieID = ZombieID::ZOMBIEID_NULL;
            aZombie->PickRandomSpeed();
          }
        }
        PickRandomSpeed();
      }
    }
    return;
  }

  if (mZombiePhase == ZombiePhase::PHASE_BOBSLED_SLIDING) {
    if (mPhaseCounter == 0) {
      mZombiePhase = ZombiePhase::PHASE_BOBSLED_BOARDING;
      PlayZombieReanim("anim_jump", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 0, 20.0f);
    }
  } else {
    if (mZombiePhase != ZombiePhase::PHASE_BOBSLED_BOARDING) {
      return;
    }

    Reanimation const *aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
    int const aCounter = static_cast<int>(aBodyReanim->mAnimTime * 50.0f);
    int const aPosition = GetPosition();
    if (aPosition == 1 || aPosition == 3) {
      mAltitude = TodAnimateCurveFloat(0, 50, aCounter, 8.0f, 18.0f, TodCurves::CURVE_LINEAR);
    } else {
      mAltitude = TodAnimateCurveFloat(0, 50, aCounter, -9.0f, 18.0f, TodCurves::CURVE_LINEAR);
    }
  }

  if (mRow >= 0 && mRow < MAX_GRID_SIZE_Y) {
    mBoard->mIce.mIceTimer[mRow] = std::max(500, mBoard->mIce.mIceTimer[mRow]);
    if (mPosX + 10.0f < mBoard->mIce.mIceMinX[mRow] && GetPosition() == 0) {
      TakeDamage(6, GetBit(DamageFlags::DAMAGE_DOESNT_CAUSE_FLASH));
    }
  }
}

void Bobsled::OnAddedToBoard() {
  if (!IsOnBoard()) {
    return;
  }

  for (int i = 0; i < NUM_FOLLOWERS; i++) {
    if (mBoard->AddFollower(*this) == nullptr) {
      break;
    }
  }
}

Bobsled *Bobsled::GetRelated() const {
  Zombie *aZombie = mBoard->ZombieTryToGet(mRelatedZombieID);
  return aZombie ? aZombie->As<Bobsled>() : nullptr;
}

Bobsled *Bobsled::GetFollower(int theIndex) const {
  return static_cast<Bobsled *>(mBoard->ZombieTryToGet(mFollowerIDs[theIndex]));
}

Bobsled *Bobsled::GetLeaderOfTeam() {
  return mRelatedZombieID == ZombieID::ZOMBIEID_NULL ? this : GetRelated();
}

// The whole team dies with one of them.
void Bobsled::OnDeath() {
  if (!IsBobsledTeamWithSled() || !IsOnBoard()) {
    return;
  }

  Bobsled *aLeader = GetLeaderOfTeam();
  if (aLeader == nullptr) {
    return;
  }

  if (!aLeader->mDead) {
    aLeader->DieNoLoot();
  }
  for (int i = 0; i < NUM_FOLLOWERS; i++) {
    Bobsled *aFollower = aLeader->GetFollower(i);
    if (aFollower && !aFollower->mDead) {
      aFollower->DieNoLoot();
    }
  }
}

void Bobsled::OnBurned() {
  if (!IsBobsledTeamWithSled()) {
    return;
  }

  Bobsled *aLeader = GetLeaderOfTeam();
  if (aLeader == nullptr) {
    return;
  }

  aLeader->ApplyBurn();
  for (int i = 0; i < NUM_FOLLOWERS; i++) {
    if (Bobsled *aFollower = aLeader->GetFollower(i)) {
      aFollower->DieNoLoot();
    }
  }
}

Bobsled *Bobsled::GetLeader() {
  if (mFromWave == ZOMBIE_WAVE_CUTSCENE) {
    return this;
  }

  switch (GetPosition()) {
  case -1:
    return nullptr;
  case 0:
    return this;
  default:
    return GetRelated();
  }
}

int Bobsled::GetPosition() const {
  if (mRelatedZombieID == ZombieID::ZOMBIEID_NULL) {
    return mFollowerIDs[0] == ZombieID::ZOMBIEID_NULL ? -1 : 0;
  }

  const Bobsled *aLeader = GetRelated();
  if (aLeader == nullptr) {
    return -1;
  }

  const auto aPlace = std::ranges::find(aLeader->mFollowerIDs, mBoard->ZombieGetID(this));
  TOD_ASSERT(aPlace != aLeader->mFollowerIDs.end());
  return aPlace != aLeader->mFollowerIDs.end() ? static_cast<int>(aPlace - aLeader->mFollowerIDs.begin()) + 1 : -1;
}

bool Bobsled::IsBobsledTeamWithSled() const {
  return GetPosition() != -1;
}

// Each member draws the portion of the shared sled at its render depth.
void Bobsled::DrawSled(Graphics *theGraphics, const ZombieDrawPosition &theDrawPos, bool theBeforeZombie) {
  Bobsled const *aZombieLeader = GetLeader();
  if (aZombieLeader == nullptr) {
    return;
  }

  SledParts const aParts = GetPartsToDraw(theBeforeZombie);
  float aOffsetX = aZombieLeader->mPosX + theDrawPos.mImageOffsetX - mPosX - 76.0f;
  float aOffsetY = 15.0f;
  int aBobsledDamageStatus = 0;
  if (mZombiePhase == ZombiePhase::PHASE_BOBSLED_CRASHING) {
    aBobsledDamageStatus = 3;
    int const aAlpha = TodAnimateCurve(30, 0, mPhaseCounter, 255, 0, TodCurves::CURVE_LINEAR);
    aOffsetX += (BOBSLED_CRASH_TIME - mPhaseCounter) * mVelX / ZOMBIE_LIMP_SPEED_FACTOR;
    aOffsetX -= TodAnimateCurveFloat(BOBSLED_CRASH_TIME, 0, mPhaseCounter, 0.0f, 50.0f, TodCurves::CURVE_EASE_OUT);
    aOffsetY += TodAnimateCurveFloat(BOBSLED_CRASH_TIME, 75, mPhaseCounter, 5.0f, 10.0f, TodCurves::CURVE_LINEAR);
    if (aAlpha != 255) {
      theGraphics->SetColorizeImages(true);
      theGraphics->SetColor(Color(255, 255, 255, aAlpha));
    }
  } else {
    aBobsledDamageStatus = aZombieLeader->mArmor.GetHelmDamageIndex();
  }

  if (mZombiePhase == ZombiePhase::PHASE_ZOMBIE_BURNED) {
    theGraphics->SetColorizeImages(true);
    theGraphics->SetColor(Color::BLACK);
  }

  DrawParts(theGraphics, aParts, aBobsledDamageStatus, aOffsetX, aOffsetY);

  if (aZombieLeader->mJustGotShotCounter > 0) {
    theGraphics->SetDrawMode(Graphics::DRAWMODE_ADDITIVE);
    theGraphics->SetColorizeImages(true);
    int const aGrayness = aZombieLeader->mJustGotShotCounter * 10;
    theGraphics->SetColor(Color(aGrayness, aGrayness, aGrayness, 255));
    DrawParts(theGraphics, aParts, aBobsledDamageStatus, aOffsetX, aOffsetY);
    theGraphics->SetDrawMode(Graphics::DRAWMODE_NORMAL);
  }

  theGraphics->SetColorizeImages(false);
}

Bobsled::SledParts Bobsled::GetPartsToDraw(bool theBeforeZombie) {
  if (mFromWave == ZOMBIE_WAVE_CUTSCENE) {
    return {.mFront = !theBeforeZombie, .mBack = theBeforeZombie};
  }

  int const aPosition = GetPosition();
  bool const aBehindThird = aPosition == 2 && theBeforeZombie;
  switch (mZombiePhase) {
  case ZombiePhase::PHASE_BOBSLED_CRASHING: {
    bool const aBeforeLeader = aPosition == 0 && !theBeforeZombie;
    return {.mFront = aBeforeLeader, .mBack = aBeforeLeader};
  }

  case ZombiePhase::PHASE_BOBSLED_SLIDING:
  case ZombiePhase::PHASE_ZOMBIE_BURNED:
    return {.mFront = aBehindThird, .mBack = aBehindThird};

  case ZombiePhase::PHASE_BOBSLED_BOARDING: {
    Reanimation const *aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
    if (aBodyReanim->mAnimTime < 0.5f) {
      return {.mFront = aBehindThird, .mBack = aBehindThird};
    }
    return {.mFront = aPosition == 0 && !theBeforeZombie, .mBack = aPosition == 3 && theBeforeZombie};
  }

  default:
    return {};
  }
}

void Bobsled::DrawParts(Graphics *theGraphics, SledParts theParts, int theDamageStatus, float theOffsetX, float theOffsetY) {
  if (theParts.mBack && theDamageStatus != 3) {
    theGraphics->DrawImageF(IMAGE_ZOMBIE_BOBSLED_INSIDE, theOffsetX, theOffsetY);
  }
  if (theParts.mFront) {
    const std::array aImages{IMAGE_ZOMBIE_BOBSLED1, IMAGE_ZOMBIE_BOBSLED2, IMAGE_ZOMBIE_BOBSLED3, IMAGE_ZOMBIE_BOBSLED4};
    int const anIndex = theDamageStatus >= 0 && theDamageStatus < 3 ? theDamageStatus : 3;
    Image *aImage = aImages[anIndex];
    theGraphics->DrawImageF(aImage, theOffsetX, theOffsetY);
  }
}

void Bobsled::DrawBody(Graphics *theGraphics, const ZombieDrawPosition &theDrawPos, Reanimation *theBodyReanim,
                       int theRenderGroup) {
  DrawSled(theGraphics, theDrawPos, true);
  theBodyReanim->DrawRenderGroup(theGraphics, theRenderGroup);
  DrawSled(theGraphics, theDrawPos, false);
}

bool Bobsled::CanBeChilled() const {
  return !IsBobsledTeamWithSled();
}

// Who sits behind the leader
bool Bobsled::IsOutOfReach() {
  return GetPosition() > 0;
}

bool Bobsled::CanBeHitOffScreen() const {
  return true;
}

void Bobsled::Sync(SaveContext &theContext) {
  Zombie::Sync(theContext);
  SYNC(mFollowerIDs);
}
} // namespace Zombies
