#include "Objects/Zombies/Dancers.hpp"

#include <algorithm>
#include <array>

#include "Common/ConstEnums.hpp"
#include "Common/GameConstants.hpp"
#include "Common/Resources.hpp"
#include "Gameplay/Board.hpp"
#include "LawnApp.hpp"
#include "Objects/Zombie.hpp"
#include "Objects/ZombieDefinition.hpp"
#include "Objects/ZombieRenderer.hpp"
#include "Objects/ZombieSetup.hpp"
#include "Objects/ZombieType.hpp"
#include "Save/SaveContext.hpp"
#include "SexyAppFramework/Common.hpp"
#include "System/Achievements.hpp"
#include "TodLib/Reanimator.hpp"
#include "TodLib/TodCommon.hpp"
#include "TodLib/TodDebug.hpp"
#include "TodLib/TodFoley.hpp"

using namespace Sexy;

namespace Zombies {
int DanceGroup::GetDancerFrame() const {
  if (mFromWave == ZOMBIE_WAVE_UI || mStatus.IsImmobilized()) {
    return 0;
  }

  int aFrameLength = 20;
  int aFramesCount = 23;
  if (mZombiePhase == ZombiePhase::PHASE_DANCER_DANCING_IN) {
    aFramesCount = 11;
    aFrameLength = 10;
  }

  if (mBoard) {
    return (mBoard->mMainCounter % (aFrameLength * aFramesCount)) / aFrameLength;
  }
  return (mApp->mAppCounter % (aFrameLength * aFramesCount)) / aFrameLength;
}

ZombiePhase DanceGroup::GetDancerPhase() const {
  int const aFrame = GetDancerFrame();

  if (aFrame <= 11) {
    return ZombiePhase::PHASE_DANCER_DANCING_LEFT;
  }
  if (aFrame <= 12) {
    return ZombiePhase::PHASE_DANCER_WALK_TO_RAISE;
  }
  if (aFrame <= 15) {
    return ZombiePhase::PHASE_DANCER_RAISE_RIGHT_1;
  }
  if (aFrame <= 18) {
    return ZombiePhase::PHASE_DANCER_RAISE_LEFT_1;
  }
  if (aFrame <= 21) {
    return ZombiePhase::PHASE_DANCER_RAISE_RIGHT_2;
  }
  return ZombiePhase::PHASE_DANCER_RAISE_LEFT_2;
}

constinit const ZombieDefinition Dancer::DEFINITION = {
    .mReanimationType = ReanimationType::REANIM_DANCER,
    .mZombieValue = 5,
    .mFirstAllowedWave = 5,
    .mPickWeight = 1000,
    .mZombieName = "DANCING_ZOMBIE",
    .mTraits = ZombieTraits::CONTINUOUS_SPRITE_WALK |
               ZombieTraits::HAS_YUCKY_FACE,
    .mLostArm = {
        .mHiddenTracks = {"Zombie_disco_outerarm_lower", "Zombie_disco_outerhand_point"},
        .mHiddenByPrefix = false,
        .mPositionTrack = "Zombie_disco_outerarm_lower",
        .mStumpTrack = "Zombie_disco_outerarm_upper",
        .mStumpImage = &IMAGE_REANIM_ZOMBIE_DISCO_OUTERARM_UPPER2,
        .mDroppedImage = &IMAGE_REANIM_ZOMBIE_DISCO_OUTERARM_HAND,
    },
    .mFaceDecoration = "Zombie_disco_glasses",
    .mDroppedHeadImage = &IMAGE_ZOMBIEDANCERHEAD,
    .mBoardEdgeX = -130,
    .mFixedWalkSpeed = 0.45f,
    .mDaisiesOffset = std::array{180.0f, 100.0f},
    .mBodyHealth = 500,
    .mHeadParticleLayer = -1,
    .mDeathFallTime = 0.83f,
    .mExtraReanims = std::array{ReanimationType::REANIM_BACKUP_DANCER, ReanimationType::REANIM_NONE, ReanimationType::REANIM_NONE},
    .mPacketCost = 350,
    .mPacketLayout = {0.35f, -3.0f, -7.0f},
};

void Dancer::Setup(ZombieSetup & /*theSetup*/) {
  mScaleZombie =
      0.8f; // Turns out GOTY's Disco + Backup Dancer Zombies are bigger then the normal one... and they scaled them down to 0.8 ... yea i checked the assembly... -Electr0Gunner
  if (!IsOnBoard()) {
    PlayZombieReanim("anim_moonwalk", ReanimLoopType::REANIM_LOOP, 0, 12.0f);
  } else {
    mZombiePhase = ZombiePhase::PHASE_DANCER_DANCING_IN;
    mVelX = 0.5f;
    mPhaseCounter = 300 + Rand(12);
    PlayZombieReanim("anim_moonwalk", ReanimLoopType::REANIM_LOOP, 0, 24.0f);
  }
  mBodyHealth = GetDefinition().mBodyHealth;
  mVariant = false;
}

ZombieID Dancer::SummonBackupDancer(int theRow, int thePosX) {
  if (!mBoard->mWaves.RowCanHaveZombieType(theRow, ZombieType::Of<BackupDancer>())) {
    return ZombieID::ZOMBIEID_NULL;
  }

  Zombie *aZombie = mBoard->mWaves.AddZombie(ZombieType::Of<BackupDancer>(), mFromWave);
  if (aZombie == nullptr) {
    return ZombieID::ZOMBIEID_NULL;
  }

  aZombie->mPosX = thePosX;
  aZombie->mPosY = GetPosYBasedOnRow(theRow);
  aZombie->SetRow(theRow);
  aZombie->mX = static_cast<int>(aZombie->mPosX);
  aZombie->mY = static_cast<int>(aZombie->mPosY);

  aZombie->mAltitude = ZOMBIE_BACKUP_DANCER_RISE_HEIGHT;
  aZombie->mZombiePhase = ZombiePhase::PHASE_DANCER_RISING;
  aZombie->mPhaseCounter = 150;
  aZombie->mRelatedZombieID = mBoard->ZombieGetID(this);

  aZombie->SetAnimRate(0.0f);
  aZombie->mStatus.mMindControlled = mStatus.mMindControlled;
  mBoard->mMayHaveMindControlledZombies |= mStatus.mMindControlled;

  int const aParticleX = static_cast<int>(aZombie->mPosX) + 60;
  int aParticleY = static_cast<int>(aZombie->mPosY) + 110;
  if (aZombie->IsOnHighGround()) {
    aParticleY -= HIGH_GROUND_HEIGHT;
  }
  int const aRenderOrder = Board::MakeRenderOrder(RenderLayer::RENDER_LAYER_PARTICLE, theRow, 0);
  mApp->AddTodParticle(aParticleX, aParticleY, aRenderOrder, ParticleEffect::PARTICLE_DANCER_RISE);
  mApp->PlayFoley(FoleyType::FOLEY_GRAVESTONE_RUMBLE);

  return mBoard->ZombieGetID(aZombie);
}

void Dancer::SummonBackupDancers() {
  if (!mHasHead) {
    return;
  }

  for (int i = 0; i < NUM_BACKUP_DANCERS; i++) {
    if (mBoard->ZombieTryToGet(mBackupDancerIDs[i]) == nullptr) {
      int aRow = 0;
      int aPosX = 0;
      switch (i) {
      case 0:
        aRow = mRow - 1;
        aPosX = static_cast<int>(mPosX);
        break;
      case 1:
        aRow = mRow + 1;
        aPosX = static_cast<int>(mPosX);
        break;
      case 2:
        aRow = mRow;
        aPosX = static_cast<int>(mPosX - 100);
        break;
      case 3:
        aRow = mRow;
        aPosX = static_cast<int>(mPosX + 100);
        break;
      default:
        TOD_ASSERT(false);
        break;
      }

      mBackupDancerIDs[i] = SummonBackupDancer(aRow, aPosX);
    }
  }
}

bool Dancer::NeedsMoreBackupDancers() {
  for (int i = 0; i < NUM_BACKUP_DANCERS; i++) {
    if (mBoard->ZombieTryToGet(mBackupDancerIDs[i]) == nullptr) {
      if (i == 0 && !mBoard->mWaves.RowCanHaveZombieType(mRow - 1, ZombieType::Of<BackupDancer>())) {
        continue;
      }

      if (i == 1 && !mBoard->mWaves.RowCanHaveZombieType(mRow + 1, ZombieType::Of<BackupDancer>())) {
        continue;
      }

      return true;
    }
  }

  return false;
}

void Dancer::UpdateBehavior() {
  if (mIsEating) {
    return;
  }

  if (mSummonCounter > 0) {
    mSummonCounter--;
    if (mSummonCounter == 0) {
      if (GetDancerFrame() == 12 && mHasHead && mPosX < 700.0f) {
        mZombiePhase = ZombiePhase::PHASE_DANCER_SNAPPING_FINGERS_WITH_LIGHT;
        PlayZombieReanim("anim_point", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 20, 24.0f);
      } else {
        mSummonCounter = 1;
      }
    }
  }

  if (mZombiePhase == ZombiePhase::PHASE_DANCER_DANCING_IN) {
    if (mHasHead && mPhaseCounter == 0) {
      mZombiePhase = ZombiePhase::PHASE_DANCER_SNAPPING_FINGERS;
      PlayZombieReanim("anim_point", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 20, 24.0f);
      PickRandomSpeed();
    }
  } else if (mZombiePhase == ZombiePhase::PHASE_DANCER_SNAPPING_FINGERS ||
             mZombiePhase == ZombiePhase::PHASE_DANCER_SNAPPING_FINGERS_WITH_LIGHT) {
    Reanimation const *aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID);
    if (aBodyReanim && aBodyReanim->mLoopCount > 0) {
      if (mZombiePhase == ZombiePhase::PHASE_DANCER_SNAPPING_FINGERS && mBoard->CountZombiesOnScreen() <= 15) {
        mApp->PlayFoley(FoleyType::FOLEY_DANCER);
      }

      SummonBackupDancers();
      mZombiePhase = ZombiePhase::PHASE_DANCER_SNAPPING_FINGERS_HOLD;
      mPhaseCounter = 200;
    }
  } else {
    if (mZombiePhase == ZombiePhase::PHASE_DANCER_SNAPPING_FINGERS_HOLD) {
      if (mPhaseCounter != 0) {
        return;
      }

      mZombiePhase = ZombiePhase::PHASE_DANCER_DANCING_LEFT;
      PlayZombieReanim("anim_walk", ReanimLoopType::REANIM_LOOP, 20, 0.0f);
    }

    Dance();

    if (mHasHead && mSummonCounter == 0 && NeedsMoreBackupDancers()) {
      mSummonCounter = 100;
    }
  }
}

void Dancer::DrawBody(Graphics *theGraphics, const ZombieDrawPosition & /*theDrawPos*/, Reanimation * /*theBodyReanim*/, int /*theRenderGroup*/) {
  Color aSpotLightColor;
  bool aDrawSpotLight = false;
  if (mZombiePhase != ZombiePhase::PHASE_DANCER_DANCING_IN &&
      mZombiePhase != ZombiePhase::PHASE_DANCER_SNAPPING_FINGERS &&
      mZombiePhase != ZombiePhase::PHASE_ZOMBIE_NORMAL && mZombiePhase != ZombiePhase::PHASE_ZOMBIE_DYING &&
      mApp->mGameScene != GameScenes::SCENE_ZOMBIES_WON) {
    aDrawSpotLight = true;

    switch (mZombieAge >= 700 ? mZombieAge / 100 * 7 % 5 : 0) {
    case 0:
      aSpotLightColor = Color(250, 250, 160);
      break;
    case 1:
      aSpotLightColor = Color(114, 234, 170);
      break;
    case 2:
      aSpotLightColor = Color(216, 126, 202);
      break;
    case 3:
      aSpotLightColor = Color(90, 110, 140);
      break;
    case 4:
      aSpotLightColor = Color(240, 90, 130);
      break;
    }

    theGraphics->SetColorizeImages(true);
    theGraphics->SetColor(aSpotLightColor);
    TodDrawImageScaledF(theGraphics, IMAGE_SPOTLIGHT2, -30.0f, 60.0f, 4.0f, 4.0f);
    theGraphics->SetColorizeImages(false);
  }

  Reanimation *aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
  aBodyReanim->Draw(theGraphics);

  if (aDrawSpotLight) {
    theGraphics->SetColorizeImages(true);
    theGraphics->SetColor(aSpotLightColor);
    TodDrawImageScaledF(theGraphics, IMAGE_SPOTLIGHT, -30.0f, -480.0f, 4.0f, 4.0f);
    theGraphics->SetColorizeImages(false);
  }
}

constinit const ZombieDefinition BackupDancer::DEFINITION = {
    .mReanimationType = ReanimationType::REANIM_BACKUP_DANCER,
    .mZombieValue = 1,
    .mFirstAllowedWave = 1,
    .mPickWeight = 0,
    .mZombieName = "BACKUP_DANCER",
    .mTraits = ZombieTraits::SPAWNED_ONLY | ZombieTraits::CONTINUOUS_SPRITE_WALK |
               ZombieTraits::HAS_YUCKY_FACE,
    .mLostArm = {
        .mHiddenTracks = {"Zombie_disco_outerarm_lower", "Zombie_disco_outerhand"},
        .mHiddenByPrefix = false,
        .mPositionTrack = "Zombie_disco_outerarm_lower",
        .mStumpTrack = nullptr,
        .mStumpImage = nullptr,
        .mDroppedImage = &IMAGE_REANIM_ZOMBIE_BACKUP_INNERARM_HAND,
    },
    .mFaceDecoration = "Zombie_backup_stash",
    .mDroppedHeadImage = &IMAGE_ZOMBIEBACKUPDANCERHEAD,
    .mBoardEdgeX = -130,
    .mFixedWalkSpeed = 0.45f,
    .mDaisiesOffset = std::array{180.0f, 100.0f},
    .mDeathFallTime = 0.83f,
    .mAlmanacWindowOffset = std::array{-8, 5},
};

void BackupDancer::Setup(ZombieSetup & /*theSetup*/) {
  mScaleZombie = 0.8f;

  if (!IsOnBoard()) {
    PlayZombieReanim("anim_armraise", ReanimLoopType::REANIM_LOOP, 0, 12.0f);
  }
  mZombiePhase = ZombiePhase::PHASE_DANCER_DANCING_LEFT;
  mVariant = false;
}

void BackupDancer::UpdateBehavior() {
  if (mIsEating) {
    return;
  }

  if (mZombiePhase == ZombiePhase::PHASE_DANCER_RISING) {
    mAltitude =
        TodAnimateCurve(150, 0, mPhaseCounter, ZOMBIE_BACKUP_DANCER_RISE_HEIGHT, 0, TodCurves::CURVE_LINEAR);

    if (mPhaseCounter != 0) {
      return;
    }

    if (IsOnHighGround()) {
      mAltitude = HIGH_GROUND_HEIGHT;
    }
  }

  Dance();
}

// In step with all dancers.
void DanceGroup::Dance() {
  ZombiePhase const aDancerPhase = GetDancerPhase();
  if (aDancerPhase != mZombiePhase) {
    switch (aDancerPhase) {
    case ZombiePhase::PHASE_DANCER_DANCING_LEFT:
      mZombiePhase = aDancerPhase;
      PlayZombieReanim("anim_walk", ReanimLoopType::REANIM_LOOP, 10, 0.0f);
      break;

    case ZombiePhase::PHASE_DANCER_WALK_TO_RAISE:
      mZombiePhase = aDancerPhase;
      PlayZombieReanim("anim_armraise", ReanimLoopType::REANIM_LOOP, 10, 18.0f);
      if (Reanimation *aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID)) {
        aBodyReanim->mAnimTime = 0.6f;
      }
      break;

    case ZombiePhase::PHASE_DANCER_RAISE_LEFT_1:
    case ZombiePhase::PHASE_DANCER_RAISE_RIGHT_1:
    case ZombiePhase::PHASE_DANCER_RAISE_LEFT_2:
    case ZombiePhase::PHASE_DANCER_RAISE_RIGHT_2:
      mZombiePhase = aDancerPhase;
      PlayZombieReanim("anim_armraise", ReanimLoopType::REANIM_LOOP, 10, 18.0f);
      break;
    default:
      break;
    }
  }
}

bool DanceGroup::ZombieNotWalking() {
  if (Zombie::ZombieNotWalking()) {
    return true;
  }

  Dancer const *aLeader = GetLeader();
  if (aLeader == nullptr) {
    return false;
  }

  const auto aIsStopped = [](const Zombie *theZombie) { return theZombie && (theZombie->mStatus.IsImmobilized() || theZombie->mIsEating); };
  return aIsStopped(aLeader) || std::ranges::any_of(aLeader->GetBackupDancers(), aIsStopped);
}

bool DanceGroup::IsChilledByGroup() {
  Dancer const *aLeader = GetLeader();
  if (aLeader == nullptr) {
    return false;
  }

  const auto aIsChilled = [](const Zombie *theZombie) { return theZombie && theZombie->mStatus.mChilledCounter > 0; };
  return aIsChilled(aLeader) || std::ranges::any_of(aLeader->GetBackupDancers(), aIsChilled);
}

DanceGroup::~DanceGroup() {
  StopMusic();
}

void DanceGroup::StopZombieSound() {
  StopMusic();
  Zombie::StopZombieSound();
}

// Unless others of them still dance.
void DanceGroup::StopMusic() {
  const auto aIsDancing = [](Zombie *theZombie) {
    return theZombie->mHasHead && !theZombie->IsDeadOrDying() && theZombie->IsOnBoard() && theZombie->Is<DanceGroup>();
  };
  if (mBoard == nullptr || std::ranges::none_of(mBoard->Zombies(), aIsDancing)) {
    mApp->mSoundSystem->StopFoley(FoleyType::FOLEY_DANCER);
  }
}

Dancer *Dancer::GetLeader() {
  return this;
}

std::array<Zombie *, DanceGroup::NUM_BACKUP_DANCERS> Dancer::GetBackupDancers() const {
  std::array<Zombie *, NUM_BACKUP_DANCERS> aDancers{};
  std::ranges::transform(mBackupDancerIDs, aDancers.begin(), [this](ZombieID theID) { return mBoard->ZombieTryToGet(theID); });
  return aDancers;
}

void Dancer::RemoveBackupDancer(ZombieID theDancerID) {
  std::ranges::replace(mBackupDancerIDs, theDancerID, ZombieID::ZOMBIEID_NULL);
}

// Its backup dancers are no longer its own.
void Dancer::OnMindControlled() {
  mApp->mAchievements->GiveAchievement(AchievementID::ACHIEVEMENT_DISCO_IS_UNDEAD);
  mBackupDancerIDs.fill(ZombieID::ZOMBIEID_NULL);
}

void Dancer::OnArmDropped() {
  ReanimShowTrack("Zombie_disco_outerhand", RENDER_GROUP_HIDDEN);
}

void Dancer::Sync(SaveContext &theContext) {
  Zombie::Sync(theContext);
  SYNC(mBackupDancerIDs);
}

Dancer *BackupDancer::GetLeader() {
  Zombie *aZombie = mBoard->ZombieTryToGet(mRelatedZombieID);
  return aZombie ? aZombie->As<Dancer>() : nullptr;
}

void BackupDancer::OnMindControlled() {
  if (Dancer *aLeader = GetLeader()) {
    aLeader->RemoveBackupDancer(mBoard->ZombieGetID(this));
  }
  mRelatedZombieID = ZombieID::ZOMBIEID_NULL;
}
} // namespace Zombies
