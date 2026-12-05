#include "Objects/Zombies/Boss.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <numbers>
#include <optional>
#include <span>

#include "Common/ConstEnums.hpp"
#include "Common/Resources.hpp"
#include "Gameplay/Board.hpp"
#include "LawnApp.hpp"
#include "Objects/LawnMower.hpp"
#include "Objects/Plant.hpp"
#include "Objects/Zombie.hpp"
#include "Objects/ZombieDefinition.hpp"
#include "Objects/ZombieRenderer.hpp"
#include "Objects/ZombieSetup.hpp"
#include "Objects/ZombieType.hpp"
#include "Objects/Zombies/Bungee.hpp"
#include "Save/SaveContext.hpp"
#include "SexyAppFramework/Common.hpp"
#include "SexyAppFramework/Rect.hpp"
#include "System/Music.hpp"
#include "TodLib/Attachment.hpp"
#include "TodLib/Reanimator.hpp"
#include "TodLib/TodCommon.hpp"
#include "TodLib/TodDebug.hpp"
#include "TodLib/TodFoley.hpp"
#include "TodLib/TodParticle.hpp"

using namespace Sexy;

namespace Zombies {
constinit const ZombieDefinition Boss::DEFINITION = {
    .mReanimationType = ReanimationType::REANIM_BOSS,
    .mZombieValue = 10,
    .mFirstAllowedWave = 1,
    .mPickWeight = 0,
    .mZombieName = "BOSS",
    .mTraits = ZombieTraits::BURN_ONLY_HURTS | ZombieTraits::NO_WALKING | ZombieTraits::DOES_NOT_EAT |
               ZombieTraits::KEEPS_BODY_PARTS | ZombieTraits::IGNORES_NO_BODY_DAMAGE_FLAG |
               ZombieTraits::CHOMPER_ONLY_BITES | ZombieTraits::NO_BUTTER |
               ZombieTraits::NO_SHADOW | ZombieTraits::TARGETABLE_IN_ANY_ROW |
               ZombieTraits::NO_GROAN | ZombieTraits::MOWER_IMMUNE |
               ZombieTraits::UPDATES_DURING_INTRO,
    .mBodyRect = Rect(700, 80, 90, 430),
    .mAttackRect = Rect(0, 0, 0, 0),
    .mDeathAnimRate = 18.0f,
    .mAwardMotion = CoinMotion::COIN_MOTION_FROM_BOSS,
    .mFlashHealthFraction = BOSS_FLASH_HEALTH_FRACTION,
    .mBodyBrokenDivisor = 2,
    .mBodyWornFraction = std::array{4, 5},
    .mIceTrap = std::nullopt,
    .mExtraReanims = std::array{ReanimationType::REANIM_BOSS_DRIVER, ReanimationType::REANIM_BOSS_FIREBALL, ReanimationType::REANIM_BOSS_ICEBALL},
    .mAlmanacPortraitOffset = std::array{-540, -175},
};

void Boss::PlayIdle() {
  mZombiePhase = ZombiePhase::PHASE_BOSS_IDLE;
  mPhaseCounter = RandRangeInt(100, 200);
  PlayZombieReanim("anim_idle", ReanimLoopType::REANIM_LOOP, 0, 6.0f);
}

void Boss::DrawFireBall(Graphics *theGraphics, const ZombieDrawPosition & /*theDrawPos*/) {
  MakeParentGraphicsFrame(theGraphics);

  Reanimation *aFireBallReanim = mApp->ReanimationTryToGet(mFireballReanimID);
  if (aFireBallReanim) {
    aFireBallReanim->DrawRenderGroup(theGraphics, RENDER_GROUP_NORMAL);

    theGraphics->SetDrawMode(Graphics::DRAWMODE_ADDITIVE);
    aFireBallReanim->DrawRenderGroup(theGraphics, RENDER_GROUP_BOSS_FIREBALL_ADDITIVE);

    theGraphics->SetDrawMode(Graphics::DRAWMODE_NORMAL);
    aFireBallReanim->DrawRenderGroup(theGraphics, RENDER_GROUP_BOSS_FIREBALL_TOP);
  }
}

void Boss::DrawBackArm(Graphics *theGraphics, const ZombieDrawPosition &theDrawPos) {
  float aImageOffsetX = 0.0f;
  float aImageOffsetY = 0.0f;
  if (mZombiePhase == ZombiePhase::PHASE_BOSS_DROP_RV) {
    aImageOffsetY = (mTargetRow - 1) * 85.0f - mTargetCol * 20.0f;
    aImageOffsetX = mTargetCol * 80.0f;
  } else if (mZombiePhase == ZombiePhase::PHASE_BOSS_BUNGEES_ENTER || mZombiePhase == ZombiePhase::PHASE_BOSS_BUNGEES_DROP ||
             mZombiePhase == ZombiePhase::PHASE_BOSS_BUNGEES_LEAVE) {
    aImageOffsetX = mTargetCol * 80.0f - 23.0f;
  }

  Reanimation *aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
  aBodyReanim->mOverlayMatrix[2][0] += aImageOffsetX;
  aBodyReanim->mOverlayMatrix[2][1] += aImageOffsetY;
  mRenderer.DrawReanim(*this, theGraphics, theDrawPos, RENDER_GROUP_BOSS_BACK_ARM);
  aBodyReanim->mOverlayMatrix[2][0] -= aImageOffsetX;
  aBodyReanim->mOverlayMatrix[2][1] -= aImageOffsetY;
}

void Boss::StartRVAttack() {
  mStatus.RemoveColdEffects(*this);
  mZombiePhase = ZombiePhase::PHASE_BOSS_DROP_RV;

  mTargetRow = RandRangeInt(0, mBoard->mScenery.StageHas6Rows() ? 4 : 3);

  mTargetCol = RandRangeInt(0, 2);

  PlayZombieReanim("anim_RV_1", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 20, 16.0f);
  mApp->PlayFoley(FoleyType::FOLEY_HYDRAULIC_SHORT);
}

void Boss::RVLanding() {
  for (Plant *aPlant : mBoard->Plants()) {
    if (aPlant->mRow >= mTargetRow && aPlant->mRow <= mTargetRow + 1 && aPlant->mPlantCol >= mTargetCol &&
        aPlant->mPlantCol <= mTargetCol + 2) {
      aPlant->Squish();
    }
  }

  mBoard->ShakeBoard(1, 2);
  mApp->PlaySample(SOUND_RVTHROW);

  mSummonCounter = 500;
  mHeadCounter = 5000;
  if (mMode >= 1) {
    mStompCounter = 4000;
  }
  if (mMode >= 2) {
    mBungeeCounter = 6500;
  }
}

void Boss::SpawnAttack() {
  mStatus.RemoveColdEffects(*this);
  mZombiePhase = ZombiePhase::PHASE_BOSS_SPAWNING;
  if (mMode == 0) {
    mSummonCounter = RandRangeInt(450, 550);
  } else if (mMode == 1) {
    mSummonCounter = RandRangeInt(350, 450);
  } else if (mMode == 2) {
    mSummonCounter = RandRangeInt(150, 250);
  }

  mTargetRow = mBoard->mWaves.PickRowForNewZombie(ZombieType::Of<Normal>());

  const char *aTrackName = nullptr;
  switch (mTargetRow) {
  case 0:
    aTrackName = "anim_spawn_1";
    break;
  case 1:
    aTrackName = "anim_spawn_2";
    break;
  case 2:
    aTrackName = "anim_spawn_3";
    break;
  case 3:
    aTrackName = "anim_spawn_4";
    break;
  case 4:
    aTrackName = "anim_spawn_5";
    break;
  default:
    TOD_ASSERT(mBoard->mScenery.StageHas6Rows());
    aTrackName = "anim_spawn_5";
    break;
  }
  PlayZombieReanim(aTrackName, ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 20, 12.0f);
  mApp->PlayFoley(FoleyType::FOLEY_HYDRAULIC_SHORT);
}

void Boss::SpawnContact() {
  ZombieType aZombieType;
  if (mZombieAge < 3500) {
    aZombieType = ZombieType::Of<Normal>();
  } else if (mZombieAge < 8000) {
    aZombieType = ZombieType::Of<Conehead>();
  } else if (mZombieAge < 12500) {
    aZombieType = ZombieType::Of<Buckethead>();
  } else {
    int aZombieTypeCount = BOSS_ZOMBIE_LIST.size();
    if (mTargetRow == 0) {
      TOD_ASSERT(BOSS_ZOMBIE_LIST[aZombieTypeCount - 1] == ZombieType::Of<Gargantuar>());
      aZombieTypeCount--;
    }

    aZombieType = TodPickFromArray(std::span(BOSS_ZOMBIE_LIST).first(aZombieTypeCount));
  }

  Zombie *aZombie = mBoard->AddZombieInRow(aZombieType, mTargetRow, 0);
  aZombie->mPosX = 600.0f;
}

void Boss::StompAttack() {
  mStatus.RemoveColdEffects(*this);
  mZombiePhase = ZombiePhase::PHASE_BOSS_STOMPING;
  mStompCounter = RandRangeInt(5500, 6500);

  int aRowsCount = 0;
  std::array<int, 4> aRowArray{};
  for (int i = 0; i < 4; i++) {
    if (CanStompRow(i)) {
      aRowArray[aRowsCount] = i;
      aRowsCount++;
    }
  }

  if (aRowsCount == 0) {
    return;
  }

  mTargetRow = TodPickFromArray(std::span(aRowArray).first(aRowsCount));

  const char *aTrackName = nullptr;
  switch (mTargetRow) {
  case 0:
    aTrackName = "anim_stomp_1";
    break;
  case 1:
    aTrackName = "anim_stomp_2";
    break;
  case 2:
    aTrackName = "anim_stomp_3";
    break;
  case 3:
    aTrackName = "anim_stomp_4";
    break;
  default:
    TOD_ASSERT(false);
    break;
  }
  PlayZombieReanim(aTrackName, ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 20, 12.0f);
  mApp->PlayFoley(FoleyType::FOLEY_HYDRAULIC_SHORT);
}

bool Boss::CanStompRow(int theRow) {
  return std::ranges::any_of(mBoard->Plants(), [theRow](Plant *thePlant) {
    return !thePlant->NotOnGround() && thePlant->mRow >= theRow && thePlant->mRow <= theRow + 1 && thePlant->mPlantCol >= 5;
  });
}

void Boss::StompContact() {
  for (Plant *aPlant : mBoard->Plants()) {
    if (aPlant->mRow >= mTargetRow && aPlant->mRow <= mTargetRow + 1 && aPlant->mPlantCol >= 5) {
      aPlant->Squish();
    }
  }

  mBoard->ShakeBoard(1, 4);
  mApp->PlayFoley(FoleyType::FOLEY_THUMP);
}

void Boss::BungeeAttack() {
  mStatus.RemoveColdEffects(*this);
  mZombiePhase = ZombiePhase::PHASE_BOSS_BUNGEES_ENTER;
  mBungeeCounter = RandRangeInt(4000, 5000);
  mTargetCol = RandRangeInt(0, 2);

  PlayZombieReanim("anim_bungee_1_enter", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 20, 12.0f);
  mApp->PlayFoley(FoleyType::FOLEY_HYDRAULIC_SHORT);
  mApp->PlayFoley(FoleyType::FOLEY_BUNGEE_SCREAM);
}

void Boss::BungeeSpawn() {
  mZombiePhase = ZombiePhase::PHASE_BOSS_BUNGEES_DROP;

  for (int i = 0; i < NUM_BOSS_BUNGEES; i++) {
    auto *aBungee = static_cast<Bungee *>(mBoard->AddZombieInRow(ZombieType::Of<Bungee>(), 0, 0));
    aBungee->PickTarget(mTargetCol + i);
    aBungee->mAltitude = aBungee->mPosY - 30.0f;
    mBungeeIDs[i] = mBoard->ZombieGetID(aBungee);
  }
}

void Boss::BungeeLeave() {
  mZombiePhase = ZombiePhase::PHASE_BOSS_BUNGEES_LEAVE;

  for (int i = 0; i < NUM_BOSS_BUNGEES; i++) {
    Zombie *aZombie = mBoard->ZombieTryToGet(mBungeeIDs[i]);
    if (aZombie && aZombie->mStatus.mButteredCounter > 0) {
      aZombie->DieWithLoot();
    }
  }

  PlayZombieReanim("anim_bungee_1_leave", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 20, 18.0f);
}

bool Boss::AreBungeesDone() {
  int aBungeesRemaining = 0;
  for (int i = 0; i < NUM_BOSS_BUNGEES; i++) {
    Zombie const *aZombie = mBoard->ZombieTryToGet(mBungeeIDs[i]);
    if (aZombie) {
      if (aZombie->mZombiePhase == ZombiePhase::PHASE_BUNGEE_RISING) {
        return true;
      }
      aBungeesRemaining++;
    }
  }

  return aBungeesRemaining == 0;
}

void Boss::HeadAttack() {
  mZombiePhase = ZombiePhase::PHASE_BOSS_HEAD_ENTER;
  mHeadCounter = RandRangeInt(4000, 5000);

  PlayZombieReanim("anim_head_enter", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 20, 12.0f);
  mApp->PlayFoley(FoleyType::FOLEY_HYDRAULIC_SHORT);
}

void Boss::HeadSpit() {
  Reanimation *aFireBallReanim = mApp->ReanimationTryToGet(mFireballReanimID);
  if (aFireBallReanim) {
    aFireBallReanim->ReanimationDie();
    mFireballReanimID = ReanimationID::REANIMATIONID_NULL;
  }

  mZombiePhase = ZombiePhase::PHASE_BOSS_HEAD_SPIT;

  mFireballRow = RandRangeInt(0, mBoard->mScenery.StageHas6Rows() ? 5 : 4);

  mIsFireBall = RandRangeInt(0, 1) == 0;

  const char *aTrackName = nullptr;
  switch (mFireballRow) {
  case 0:
    aTrackName = "anim_head_attack_1";
    break;
  case 1:
    aTrackName = "anim_head_attack_2";
    break;
  case 2:
    aTrackName = "anim_head_attack_3";
    break;
  case 3:
    aTrackName = "anim_head_attack_4";
    break;
  case 4:
    aTrackName = "anim_head_attack_5";
    break;

  default:
    TOD_ASSERT(mBoard->mScenery.StageHas6Rows());
    aTrackName = "anim_head_attack_5";
    break;
  }
  PlayZombieReanim(aTrackName, ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 20, 12.0f);

  Reanimation *aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
  if (mIsFireBall) {
    aBodyReanim->SetImageOverride("Boss_eyeglow_red", nullptr);
    aBodyReanim->SetImageOverride("Boss_mouthglow_red", nullptr);
  } else {
    aBodyReanim->SetImageOverride("Boss_eyeglow_red", IMAGE_REANIM_ZOMBIE_BOSS_EYEGLOW_BLUE);
    aBodyReanim->SetImageOverride("Boss_mouthglow_red", IMAGE_REANIM_ZOMBIE_BOSS_MOUTHGLOW_BLUE);
  }

  Reanimation *aHeadReanim = mApp->ReanimationTryToGet(mSpecialHeadReanimID);
  if (aHeadReanim) {
    aHeadReanim->PlayReanim("anim_drive", ReanimLoopType::REANIM_LOOP, 20, 36.0f);
  }
}

void Boss::DestroyIceballInRow(int theRow) {
  if (theRow != mFireballRow) { // This is kinda useless, the check is done outside the function
    return;
  }

  Reanimation *aFireBallReanim = mApp->ReanimationTryToGet(mFireballReanimID);
  if (aFireBallReanim && !mIsFireBall) {
    float const aPosX = aFireBallReanim->mOverlayMatrix[2][0] + 80.0f;
    float const aPosY = aFireBallReanim->mOverlayMatrix[2][1] + 80.0f;
    mApp->AddTodParticle(aPosX, aPosY, 400000, ParticleEffect::PARTICLE_ICEBALL_DEATH);

    aFireBallReanim->ReanimationDie();
    mFireballReanimID = ReanimationID::REANIMATIONID_NULL;
    mBoard->RemoveParticleByType(ParticleEffect::PARTICLE_ICEBALL_TRAIL);
  }
}

void Boss::DestroyFireball() {
  Reanimation *aFireBallReanim = mApp->ReanimationTryToGet(mFireballReanimID);
  if (aFireBallReanim && mIsFireBall) {
    float const aPosX = aFireBallReanim->mOverlayMatrix[2][0] + 80.0f;
    float const aPosY = aFireBallReanim->mOverlayMatrix[2][1] + 40.0f;
    for (int i = 0; i < 6; i++) {
      float const aAngle = 2.0f * std::numbers::pi_v<float> * i / 6.0f + std::numbers::pi_v<float> / 2.0f;
      Reanimation *aReanim = mApp->AddReanimation(aPosX + 60.0f * std::sin(aAngle), aPosY + 60.0f * std::cos(aAngle),
                                                  400000, ReanimationType::REANIM_JALAPENO_FIRE);
      aReanim->mAnimTime = 0.2f;
      aReanim->mLoopType = ReanimLoopType::REANIM_PLAY_ONCE_FULL_LAST_FRAME;
      aReanim->mAnimRate = RandRangeFloat(20.0f, 25.0f);
    }

    aFireBallReanim->ReanimationDie();
    mFireballReanimID = ReanimationID::REANIMATIONID_NULL;
    mBoard->RemoveParticleByType(ParticleEffect::PARTICLE_FIREBALL_TRAIL);
  }
}

void Boss::HeadSpitEffect() {
  if (mIsFireBall) {
    Reanimation *aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
    int const aTrackIndex = aBodyReanim->FindTrackIndex("Boss_jaw");
    ReanimatorTransform aTransform;
    aBodyReanim->GetCurrentTransform(aTrackIndex, &aTransform);
    float const aFlamePosX = mPosX + aTransform.mTransX + 100.0f;
    float const aFlamePosY = mPosY + aTransform.mTransY + 50.0f;
    mApp->AddTodParticle(aFlamePosX, aFlamePosY, mRenderOrder + 2, ParticleEffect::PARTICLE_ZOMBIE_BOSS_FIREBALL);
  } else {
    Reanimation *aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
    int const aTrackIndex = aBodyReanim->FindTrackIndex("Boss_jaw");
    ReanimatorTransform aTransform;
    aBodyReanim->GetCurrentTransform(aTrackIndex, &aTransform);
    float const aFlamePosX = mPosX + aTransform.mTransX + 100.0f;
    float const aFlamePosY = mPosY + aTransform.mTransY + 50.0f;
    TodParticleSystem *aParticle = mApp->AddTodParticle(aFlamePosX, aFlamePosY, mRenderOrder + 2,
                                                        ParticleEffect::PARTICLE_ZOMBIE_BOSS_FIREBALL);
    if (aParticle) {
      aParticle->OverrideImage(nullptr, IMAGE_ZOMBIE_BOSS_ICEBALL_PARTICLES);
    }
  }

  mApp->PlayFoley(FoleyType::FOLEY_BOSS_BOULDER_ATTACK);
}

void Boss::HeadSpitContact() {
  TOD_ASSERT(!mApp->ReanimationTryToGet(mFireballReanimID));

  float const aPosY = mBoard->mGrid.GetPosYBasedOnRow(550.0f, mFireballRow) - 90.0f;
  Reanimation *aFireBallReanim = nullptr;
  if (mIsFireBall) {
    aFireBallReanim = mApp->AddReanimation(455.0f, aPosY, mRenderOrder + 1, ReanimationType::REANIM_BOSS_FIREBALL);
    aFireBallReanim->PlayReanim("anim_form", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 0, 16.0f);
    aFireBallReanim->mIsAttachment = true;
    aFireBallReanim->AssignRenderGroupToTrack("additive", RENDER_GROUP_BOSS_FIREBALL_ADDITIVE);
    aFireBallReanim->AssignRenderGroupToTrack("superglow", RENDER_GROUP_BOSS_FIREBALL_ADDITIVE);
  } else {
    aFireBallReanim = mApp->AddReanimation(455.0f, aPosY, mRenderOrder + 1, ReanimationType::REANIM_BOSS_ICEBALL);
    aFireBallReanim->PlayReanim("anim_form", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 0, 16.0f);
    aFireBallReanim->mIsAttachment = true;
    aFireBallReanim->AssignRenderGroupToTrack("ice_highlight", RENDER_GROUP_BOSS_FIREBALL_ADDITIVE);
  }

  mFireballReanimID = mApp->ReanimationGetID(aFireBallReanim);
  if (Reanimation *aHeadReanim = mApp->ReanimationTryToGet(mSpecialHeadReanimID)) {
    aHeadReanim->PlayReanim("anim_laugh", ReanimLoopType::REANIM_LOOP, 20, 18.0f);
  }
  mApp->PlayFoley(FoleyType::FOLEY_HYDRAULIC_SHORT);
}

void Boss::UpdateFireball() {
  Reanimation *aFireballReanim = mApp->ReanimationTryToGet(mFireballReanimID);
  if (aFireballReanim == nullptr) {
    return;
  }

  float const aSpeed = aFireballReanim->GetTrackVelocity("_ground");
  aFireballReanim->mOverlayMatrix[2][0] -= aSpeed;
  float const aPosX = aFireballReanim->mOverlayMatrix[2][0];
  float const aPosY = mBoard->mGrid.GetPosYBasedOnRow(aPosX + 75.0f, mFireballRow) - 90.0f;
  aFireballReanim->mOverlayMatrix[2][1] = aPosY;

  if (aPosX < -180.0f) {
    aFireballReanim->ReanimationDie();
    mFireballReanimID = ReanimationID::REANIMATIONID_NULL;
  }

  SquishAllInSquare(mBoard->mGrid.PixelToGridX(static_cast<int>(aPosX + 75), static_cast<int>(aPosY)), mFireballRow, ZombieAttackType::ATTACKTYPE_DRIVE_OVER);

  for (LawnMower *aLawnMower : mBoard->LawnMowers()) {
    if (aLawnMower->mMowerState != LawnMowerState::MOWER_SQUISHED && aLawnMower->mRow == mFireballRow &&
        aLawnMower->mPosX > aPosX && aLawnMower->mPosX < aPosX + 50.0f) {
      aLawnMower->SquishMower();
    }
  }

  if (aFireballReanim->mLoopType == ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD && aFireballReanim->mLoopCount > 0) {
    aFireballReanim->PlayReanim("anim_role", ReanimLoopType::REANIM_LOOP, 0, 2.0f);
    aFireballReanim->mRenderOrder = Board::MakeRenderOrder(RenderLayer::RENDER_LAYER_PARTICLE, mFireballRow, 0);
  }

  if (aFireballReanim->mLoopType == ReanimLoopType::REANIM_LOOP && Rand(10) == 0) {
    float const aBallPosX = aPosX + 100.0f + RandRangeFloat(0.0f, 20.0f);
    float const aBallPosY =
        mBoard->mGrid.GetPosYBasedOnRow(aBallPosX - 40.0f, mFireballRow) + 90.0f + RandRangeFloat(-50.0f, 0.0f);
    int const aRenderPosition = Board::MakeRenderOrder(RenderLayer::RENDER_LAYER_GRAVE_STONE, mFireballRow, 6);
    mApp->AddTodParticle(aBallPosX, aBallPosY, aRenderPosition,
                         mIsFireBall ? ParticleEffect::PARTICLE_FIREBALL_TRAIL : ParticleEffect::PARTICLE_ICEBALL_TRAIL);
  }

  aFireballReanim->Update();
}

void Boss::StartDeath() {
  mZombiePhase = ZombiePhase::PHASE_BOSS_HEAD_LEAVE;
  PlayZombieReanim("anim_head_leave", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 0, 24.0f);

  mApp->AddTodParticle(700.0f, 150.0f, 400000, ParticleEffect::PARTICLE_BOSS_EXPLOSION);
  mApp->PlaySample(SOUND_BOSSEXPLOSION);
  mApp->PlayFoley(FoleyType::FOLEY_GARGANTUDEATH);

  OnDeath();
}

void Boss::UpdateOnBoard() {
  Reanimation *aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID);
  if (mApp->mGameScene == GameScenes::SCENE_LEVEL_INTRO) {
    if (aBodyReanim->ShouldTriggerTimedEvent(0.24f) || aBodyReanim->ShouldTriggerTimedEvent(0.79f)) {
      mApp->PlayFoley(FoleyType::FOLEY_THUMP);
      mBoard->ShakeBoard(1, 4);
    }
    return;
  }

  Reanimation *aHeadReanim = mApp->ReanimationGet(mSpecialHeadReanimID);
  UpdateFireball();
  UpdateCounters(aHeadReanim);

  switch (mZombiePhase) {
  case ZombiePhase::PHASE_BOSS_ENTER:
    PlayIdle();
    break;
  case ZombiePhase::PHASE_BOSS_IDLE:
    UpdateIdle();
    break;
  case ZombiePhase::PHASE_BOSS_SPAWNING:
    if (aBodyReanim->ShouldTriggerTimedEvent(0.6f)) {
      SpawnContact();
    }
    IdleWhenAnimDone(aBodyReanim);
    break;
  case ZombiePhase::PHASE_BOSS_STOMPING:
    if (aBodyReanim->ShouldTriggerTimedEvent(mTargetRow >= 2 ? 0.55f : 0.5f)) {
      StompContact();
    }
    IdleWhenAnimDone(aBodyReanim);
    break;
  case ZombiePhase::PHASE_BOSS_BUNGEES_ENTER:
    if (aBodyReanim->ShouldTriggerTimedEvent(0.4f)) {
      BungeeSpawn();
    }
    break;
  case ZombiePhase::PHASE_BOSS_BUNGEES_DROP:
    if (AreBungeesDone()) {
      BungeeLeave();
    }
    break;
  case ZombiePhase::PHASE_BOSS_BUNGEES_LEAVE:
    IdleWhenAnimDone(aBodyReanim);
    break;
  case ZombiePhase::PHASE_BOSS_DROP_RV:
    if (aBodyReanim->ShouldTriggerTimedEvent(0.65f)) {
      RVLanding();
    }
    IdleWhenAnimDone(aBodyReanim);
    break;
  case ZombiePhase::PHASE_BOSS_HEAD_ENTER:
  case ZombiePhase::PHASE_BOSS_HEAD_IDLE_BEFORE_SPIT:
  case ZombiePhase::PHASE_BOSS_HEAD_SPIT:
  case ZombiePhase::PHASE_BOSS_HEAD_IDLE_AFTER_SPIT:
  case ZombiePhase::PHASE_BOSS_HEAD_LEAVE:
    UpdateHead(aBodyReanim);
    break;
  default:
    TOD_ASSERT(false);
    break;
  }
}

void Boss::UpdateCounters(Reanimation *theHeadReanim) {
  if (mStatus.mIceTrapCounter != 0) {
    theHeadReanim->mAnimRate = 0.0f;
    return;
  }

  for (int *aCounter : {&mSummonCounter, &mBungeeCounter, &mStompCounter, &mHeadCounter}) {
    if (*aCounter > 0) {
      --*aCounter;
    }
  }

  if (mStatus.mChilledCounter > 0) {
    theHeadReanim->mAnimRate = 6.0f;
  } else if (theHeadReanim->mAnimRate == 0.0f) {
    theHeadReanim->mAnimRate = 12.0f;
  }
}

void Boss::IdleWhenAnimDone(const Reanimation *theBodyReanim) {
  if (theBodyReanim->mLoopCount > 0) {
    PlayIdle();
  }
}

void Boss::UpdateIdle() {
  if (mBodyHealth == 1) {
    PlayDeathAnim(0U);
    return;
  }

  if (mPhaseCounter > 0) {
    return;
  }

  int const aDamageIndex = GetBodyDamageIndex();
  if (aDamageIndex != mMode) {
    mMode = aDamageIndex;
    if (mMode == 1) {
      BungeeAttack();
    } else {
      StartRVAttack();
    }
  } else if (mStompCounter == 0) {
    StompAttack();
  } else if (mBungeeCounter == 0) {
    if (Rand(mApp->IsAdventureMode() ? 4 : 2) == 0) {
      mBungeeCounter = RandRangeInt(4000, 5000);
      StartRVAttack();
    } else {
      BungeeAttack();
    }
  } else if (mHeadCounter == 0) {
    HeadAttack();
  } else if (mSummonCounter == 0) {
    SpawnAttack();
  } else {
    mPhaseCounter = RandRangeInt(100, 200);
  }
}

void Boss::UpdateHead(Reanimation *theBodyReanim) {
  switch (mZombiePhase) {
  case ZombiePhase::PHASE_BOSS_HEAD_ENTER:
    if (GetBodyDamageIndex() == 2 && theBodyReanim->ShouldTriggerTimedEvent(0.37f)) {
      ApplySmokeParticles(true);
    }

    if (theBodyReanim->ShouldTriggerTimedEvent(0.55f)) {
      mApp->PlayFoley(FoleyType::FOLEY_HYDRAULIC);
    }

    if (theBodyReanim->mLoopCount > 0) {
      mZombiePhase = ZombiePhase::PHASE_BOSS_HEAD_IDLE_BEFORE_SPIT;
      PlayZombieReanim("anim_head_idle", ReanimLoopType::REANIM_LOOP, 0, 12.0f);
      mPhaseCounter = 500;
    }
    break;

  case ZombiePhase::PHASE_BOSS_HEAD_IDLE_BEFORE_SPIT:
    if (mBodyHealth == 1) {
      StartDeath();
    } else if (mPhaseCounter == 0) {
      HeadSpit();
    }
    break;

  case ZombiePhase::PHASE_BOSS_HEAD_SPIT:
    UpdateHeadSpit(theBodyReanim);
    break;

  case ZombiePhase::PHASE_BOSS_HEAD_IDLE_AFTER_SPIT:
    if (mBodyHealth == 1) {
      StartDeath();
    } else if (mPhaseCounter == 0) {
      mZombiePhase = ZombiePhase::PHASE_BOSS_HEAD_LEAVE;
      PlayZombieReanim("anim_head_leave", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 0, 12.0f);
    }
    break;

  case ZombiePhase::PHASE_BOSS_HEAD_LEAVE:
    if (theBodyReanim->ShouldTriggerTimedEvent(0.23f)) {
      mStatus.mChilledCounter = 0;
      UpdateAnimSpeed();
    }

    if (theBodyReanim->ShouldTriggerTimedEvent(0.48f) || theBodyReanim->ShouldTriggerTimedEvent(0.8f)) {
      mApp->PlayFoley(FoleyType::FOLEY_THUMP);
    }

    if (theBodyReanim->mLoopCount > 0) {
      ApplySmokeParticles(false);
      PlayIdle();
    }
    break;

  default:
    break;
  }
}

void Boss::UpdateHeadSpit(Reanimation *theBodyReanim) {
  if (theBodyReanim->ShouldTriggerTimedEvent(0.37f)) {
    HeadSpitEffect();
  }

  if (theBodyReanim->ShouldTriggerTimedEvent(0.42f)) {
    HeadSpitContact();
  }

  if (theBodyReanim->mLoopCount > 0) {
    Reanimation *aHeadReanim = mApp->ReanimationTryToGet(mSpecialHeadReanimID);
    if (aHeadReanim) {
      aHeadReanim->PlayReanim("anim_idle", ReanimLoopType::REANIM_LOOP, 20, 18.0f);
    }
    mZombiePhase = ZombiePhase::PHASE_BOSS_HEAD_IDLE_AFTER_SPIT;
    PlayZombieReanim("anim_head_idle", ReanimLoopType::REANIM_LOOP, 0, 12.0f);
    mPhaseCounter = 300;
  }
}

void Boss::OnDeath() {
  if (!IsOnBoard()) {
    return;
  }

  Reanimation *aFireBallReanim = mApp->ReanimationTryToGet(mFireballReanimID);
  if (aFireBallReanim) {
    aFireBallReanim->ReanimationDie();
    mFireballReanimID = ReanimationID::REANIMATIONID_NULL;

    DestroyIceballInRow(mTargetRow);
    DestroyFireball();
  }

  mApp->mMusic->FadeOut(200);

  for (Zombie *aZombie : mBoard->Zombies()) {
    if (aZombie != this && !aZombie->IsDeadOrDying()) {
      aZombie->DieWithLoot();
    }
  }

  mStatus.RemoveColdEffects(*this);
}

void Boss::SetupReanim() {
  Reanimation *aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
  aBodyReanim->AssignRenderGroupToPrefix("Boss_innerleg", RENDER_GROUP_BOSS_BACK_LEG);
  aBodyReanim->AssignRenderGroupToPrefix("Boss_outerleg", RENDER_GROUP_BOSS_FRONT_LEG);
  aBodyReanim->AssignRenderGroupToPrefix("Boss_body2", RENDER_GROUP_BOSS_FRONT_LEG);
  aBodyReanim->AssignRenderGroupToPrefix("Boss_innerarm", RENDER_GROUP_BOSS_BACK_ARM);
  aBodyReanim->AssignRenderGroupToPrefix("Boss_RV", RENDER_GROUP_BOSS_BACK_ARM);

  Reanimation *aHeadReanim = mApp->AddReanimation(0.0f, 0.0f, 0, ReanimationType::REANIM_BOSS_DRIVER);
  aHeadReanim->PlayReanim("anim_idle", ReanimLoopType::REANIM_LOOP, 0, 18.0f);
  mSpecialHeadReanimID = mApp->ReanimationGetID(aHeadReanim);

  ReanimatorTrackInstance *aTrackInstance = aBodyReanim->GetTrackInstanceByName("Boss_head2");
  AttachEffect *aAttachEffect = AttachReanim(aTrackInstance->mAttachmentID, aHeadReanim, 28.0f, -84.0f);
  aBodyReanim->mFrameBasePose = 0;
  aAttachEffect->mOffset[0][0] = 1.2f;
  aAttachEffect->mOffset[1][1] = 1.2f;
  aAttachEffect->mDontDrawIfParentHidden = true;
}

void Boss::DrawPart(Graphics *theGraphics, BossPart theBossPart) {
  ZombieDrawPosition aDrawPos;
  ZombieRenderer::GetDrawPos(*this, aDrawPos);

  switch (theBossPart) {
  case BossPart::BOSS_PART_BACK_LEG:
    mRenderer.DrawReanim(*this, theGraphics, aDrawPos, RENDER_GROUP_BOSS_BACK_LEG);
    break;
  case BossPart::BOSS_PART_FRONT_LEG:
    mRenderer.DrawReanim(*this, theGraphics, aDrawPos, RENDER_GROUP_BOSS_FRONT_LEG);
    break;
  case BossPart::BOSS_PART_MAIN:
    mRenderer.DrawReanim(*this, theGraphics, aDrawPos, 0);
    break;
  case BossPart::BOSS_PART_BACK_ARM:
    DrawBackArm(theGraphics, aDrawPos);
    break;
  case BossPart::BOSS_PART_FIREBALL:
    DrawFireBall(theGraphics, aDrawPos);
    break;
  default:
    break;
  }
}

void Boss::ApplySmokeParticles(bool theEnable) {
  Reanimation *aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID);
  if (aBodyReanim == nullptr) {
    return;
  }
  ReanimatorTrackInstance *aTrackInstance = aBodyReanim->GetTrackInstanceByName("Boss_head");
  AttachmentDetachCrossFadeParticleType(aTrackInstance->mAttachmentID, ParticleEffect::PARTICLE_ZAMBONI_SMOKE,
                                        nullptr);

  if (theEnable) {
    TodParticleSystem *aParticle1 = mApp->AddTodParticle(0.0f, 0.0f, 0, ParticleEffect::PARTICLE_ZAMBONI_SMOKE);
    TodParticleSystem *aParticle2 = mApp->AddTodParticle(0.0f, 0.0f, 0, ParticleEffect::PARTICLE_ZAMBONI_SMOKE);
    if (aParticle1) {
      AttachEffect *aAttachEffect = aBodyReanim->AttachParticleToTrack("Boss_head", aParticle1, 120.0f, 30.0f);
      aAttachEffect->mDontDrawIfParentHidden = true;
      aAttachEffect->mDontPropogateColor = true;
    }
    if (aParticle2) {
      AttachEffect *aAttachEffect = aBodyReanim->AttachParticleToTrack("Boss_head", aParticle2, 205.0f, 58.0f);
      aAttachEffect->mDontDrawIfParentHidden = true;
      aAttachEffect->mDontPropogateColor = true;
    }

    if (mBodyHealth < mBodyMaxHealth / BOSS_FLASH_HEALTH_FRACTION) {
      TodParticleSystem *aParticle3 = mApp->AddTodParticle(0.0f, 0.0f, 0, ParticleEffect::PARTICLE_ZAMBONI_SMOKE);
      if (aParticle3) {
        AttachEffect *aAttachEffect =
            aBodyReanim->AttachParticleToTrack("Boss_head", aParticle3, 193.0f, 27.0f);
        aAttachEffect->mDontDrawIfParentHidden = true;
        aAttachEffect->mDontPropogateColor = true;
      }
    }
  }
}

void Boss::Setup(ZombieSetup &theSetup) {
  mPosX = 0.0f;
  mPosY = 0.0f;
  mZombieRect = GetDefinition().mBodyRect;
  mZombieAttackRect = GetDefinition().mAttackRect;
  theSetup.mRenderLayer = RenderLayer::RENDER_LAYER_TOP;
  mBodyHealth = mApp->IsAdventureMode() ? 40000 : 60000;
  if (IsOnBoard()) {
    PlayZombieReanim("anim_enter", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 0, 12.0f);
    mSummonCounter = 500;
    mHeadCounter = 5000;
    mZombiePhase = ZombiePhase::PHASE_BOSS_ENTER;
  } else {
    PlayZombieReanim("anim_head_idle", ReanimLoopType::REANIM_LOOP, 0, 12.0f);
  }
  SetupReanim();
}

void Boss::OnBodyDamage(unsigned int theDamageFlags, std::optional<int> theNewDamageIndex, int theHealthBeforeDamage) {
  if (!TestBit(theDamageFlags, static_cast<int>(DamageFlags::DAMAGE_DOESNT_CAUSE_FLASH))) {
    mApp->PlayFoley(FoleyType::FOLEY_SHIELD_HIT);
  }

  Reanimation *aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
  if (theNewDamageIndex == 1) {
    aBodyReanim->SetImageOverride("Boss_head", IMAGE_REANIM_ZOMBIE_BOSS_HEAD_DAMAGE1);
    aBodyReanim->SetImageOverride("Boss_jaw", IMAGE_REANIM_ZOMBIE_BOSS_JAW_DAMAGE1);
    aBodyReanim->SetImageOverride("Boss_outerarm_hand", IMAGE_REANIM_ZOMBIE_BOSS_OUTERARM_HAND_DAMAGE1);
    aBodyReanim->SetImageOverride("Boss_outerarm_thumb2", IMAGE_REANIM_ZOMBIE_BOSS_OUTERARM_THUMB_DAMAGE1);
    aBodyReanim->SetImageOverride("Boss_innerleg_foot", IMAGE_REANIM_ZOMBIE_BOSS_FOOT_DAMAGE1);
  } else if (theNewDamageIndex == 2) {
    aBodyReanim->SetImageOverride("Boss_head", IMAGE_REANIM_ZOMBIE_BOSS_HEAD_DAMAGE2);
    aBodyReanim->SetImageOverride("Boss_jaw", IMAGE_REANIM_ZOMBIE_BOSS_JAW_DAMAGE2);
    aBodyReanim->SetImageOverride("Boss_outerarm_hand", IMAGE_REANIM_ZOMBIE_BOSS_OUTERARM_HAND_DAMAGE2);
    aBodyReanim->SetImageOverride("Boss_outerarm_thumb2", IMAGE_REANIM_ZOMBIE_BOSS_OUTERARM_THUMB_DAMAGE2);
    aBodyReanim->SetImageOverride("Boss_outerleg_foot", IMAGE_REANIM_ZOMBIE_BOSS_FOOT_DAMAGE2);
    ApplySmokeParticles(true);
  }

  int const aFlashHealth = mBodyMaxHealth / BOSS_FLASH_HEALTH_FRACTION;
  if (theHealthBeforeDamage >= aFlashHealth && mBodyHealth < aFlashHealth) {
    mApp->AddTodParticle(770.0f, 260.0f, Board::MakeRenderOrder(RenderLayer::RENDER_LAYER_TOP, 0, 0),
                         ParticleEffect::PARTICLE_BOSS_EXPLOSION);
    mApp->PlayFoley(FoleyType::FOLEY_BOSS_EXPLOSION_SMALL);
    ApplySmokeParticles(true);
  }

  // The boss only dies while its head is down or it stands idle.
  mBodyHealth = std::max(mBodyHealth, 1);
}

void Boss::OnStartDying(float theAnimRate) {
  OnDeath();
  Reanimation *aHeadReanim = mApp->ReanimationGet(mSpecialHeadReanimID);
  aHeadReanim->PlayReanim("anim_death", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 20, theAnimRate);
}

bool Boss::UpdateDying(Reanimation *theBodyReanim) {
  static constexpr auto EXPLOSION_TIMES = std::to_array<float>(
      {0.1f, 0.12f, 0.15f, 0.19f, 0.2f, 0.26f, 0.3f, 0.4f, 0.42f, 0.5f, 0.58f, 0.61f, 0.71f});
  if (std::ranges::any_of(EXPLOSION_TIMES, [&](float theTime) { return theBodyReanim->ShouldTriggerTimedEvent(theTime); })) {
    float const aExplosionPosX = RandRangeFloat(600.0f, 750.0f);
    float const aExplosionPosY = RandRangeFloat(50.0f, 300.0f);
    mApp->AddTodParticle(aExplosionPosX, aExplosionPosY, static_cast<int>(RenderLayer::RENDER_LAYER_TOP),
                         ParticleEffect::PARTICLE_BOSS_EXPLOSION);
    mApp->PlayFoley(FoleyType::FOLEY_BOSS_EXPLOSION_SMALL);
  }

  Reanimation *aHeadReanim = mApp->ReanimationTryToGet(mSpecialHeadReanimID);
  if (theBodyReanim->ShouldTriggerTimedEvent(0.93f)) {
    mBoard->ShakeBoard(1, 2);
    mApp->PlayFoley(FoleyType::FOLEY_BOSS_EXPLOSION_SMALL);
    mApp->PlayFoley(FoleyType::FOLEY_THUMP);
  }

  if (theBodyReanim->ShouldTriggerTimedEvent(0.99f)) {
    aHeadReanim->PlayReanim("anim_flag", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 20, 30.0f);
  }

  if (aHeadReanim->IsAnimPlaying("anim_flag") && aHeadReanim->mLoopCount > 0) {
    aHeadReanim->PlayReanim("anim_flag_loop", ReanimLoopType::REANIM_LOOP, 20, 17.0f);
  }

  if (theBodyReanim->mLoopCount > 0) {
    DropLoot();
  }
  return true;
}

void Boss::Sync(SaveContext &theContext) {
  Zombie::Sync(theContext);
  SYNC(mMode);
  SYNC(mTargetRow);
  SYNC(mBungeeCounter);
  SYNC(mStompCounter);
  SYNC(mHeadCounter);
  SYNC(mFireballReanimID);
  SYNC(mFireballRow);
  SYNC(mIsFireBall);
  SYNC(mTargetCol);
  SYNC(mBungeeIDs);
}

bool Boss::CanBeChilled() const {
  return mZombiePhase == ZombiePhase::PHASE_BOSS_HEAD_IDLE_BEFORE_SPIT || mZombiePhase == ZombiePhase::PHASE_BOSS_HEAD_IDLE_AFTER_SPIT ||
         mZombiePhase == ZombiePhase::PHASE_BOSS_HEAD_SPIT;
}

// Only its head can be hit, when it is down.
bool Boss::IsOutOfReach() {
  const float anAnimTime = mApp->ReanimationGet(mBodyReanimID)->mAnimTime;
  return (mZombiePhase == ZombiePhase::PHASE_BOSS_HEAD_ENTER && anAnimTime < 0.5f) ||
         (mZombiePhase == ZombiePhase::PHASE_BOSS_HEAD_LEAVE && anAnimTime > 0.5f) ||
         (mZombiePhase != ZombiePhase::PHASE_BOSS_HEAD_IDLE_BEFORE_SPIT && mZombiePhase != ZombiePhase::PHASE_BOSS_HEAD_IDLE_AFTER_SPIT &&
          mZombiePhase != ZombiePhase::PHASE_BOSS_HEAD_SPIT);
}
} // namespace Zombies
