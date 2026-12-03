#include "Objects/Plant.hpp"

#include <array>
#include <format>
#include <string>

#include "Common/ConstEnums.hpp"
#include "Gameplay/Board.hpp"
#include "Gameplay/Challenge.hpp"
#include "Gameplay/CursorObject.hpp"
#include "Gameplay/Cutscene.hpp"
#include "Gameplay/GameModes.hpp"
#include "Gameplay/LawnGridSize.hpp"
#include "Gameplay/ZenGarden.hpp"
#include "Graphics/ReanimationLawn.hpp"
#include "LawnApp.hpp"
#include "Objects/GridItem.hpp"
#include "Objects/PlantDefinition.hpp"
#include "Objects/PlantType.hpp"
#include "Objects/Plants/AllPlants.hpp"
#include "Objects/Projectile.hpp"
#include "Objects/Zombie.hpp"
#include "Save/PlayerInfo.hpp"
#include "SexyAppFramework/Common.hpp"
#include "SexyAppFramework/EnumUtils.hpp"
#include "SexyAppFramework/Point.hpp"
#include "SexyAppFramework/Rect.hpp"
#include "System/Achievements.hpp"
#include "TodLib/Attachment.hpp"
#include "TodLib/EffectSystem.hpp"
#include "TodLib/Reanimator.hpp"
#include "TodLib/TodCommon.hpp"
#include "TodLib/TodDebug.hpp"
#include "TodLib/TodFoley.hpp"
#include "TodLib/TodStringFile.hpp"

using namespace Sexy;

void Plant::PlantInitialize(int theGridX, int theGridY, SeedType theImitaterType) {
  mPlantCol = theGridX;
  mRow = theGridY;
  if (mBoard) {
    mX = mBoard->mGrid.GridToPixelX(theGridX, theGridY);
    mY = mBoard->mGrid.GridToPixelY(theGridX, theGridY);
  }
  mFrameLength = RandRangeInt(12, 18);
  mStartRow = mRow;
  mImitaterType = theImitaterType;
  if (mIsOnBoard && Is<Plants::Imitater>() && !IsValidImitaterType(mImitaterType)) {
    mImitaterType = SeedType::Of<Plants::Sunflower>();
  }
  const PlantDefinition &aPlantDef = GetDefinition();
  mWidth = aPlantDef.mWidth;
  mHeight = 80;
  mLaunchRate = aPlantDef.mLaunchRate;
  mRenderOrder = CalcRenderOrder();

  Reanimation *aBodyReanim = nullptr;
  if (aPlantDef.mReanimationType != ReanimationType::REANIM_NONE) {
    float const aOffsetY = PlantDrawHeightOffset(mBoard, this, GetType(), mPlantCol, mRow);
    aBodyReanim = mApp->AddReanimation(0.0f, aOffsetY, mRenderOrder + 1, aPlantDef.mReanimationType);
    aBodyReanim->mLoopType = ReanimLoopType::REANIM_LOOP;
    aBodyReanim->mAnimRate = RandRangeFloat(10.0f, 15.0f);

    if (aBodyReanim->TrackExists("anim_idle")) {
      aBodyReanim->SetFramesForLayer("anim_idle");
    }

    if (mApp->IsWallnutBowlingLevel() && aBodyReanim->TrackExists("_ground")) {
      aBodyReanim->SetFramesForLayer("_ground");
      if (aPlantDef.mBowlingAnimRate) {
        aBodyReanim->mAnimRate = RandRangeFloat((*aPlantDef.mBowlingAnimRate)[0], (*aPlantDef.mBowlingAnimRate)[1]);
      }
    }

    aBodyReanim->mIsAttachment = true;
    mBodyReanimID = mApp->ReanimationGetID(aBodyReanim);
    mBlinkCountdown = 400 + Sexy::Rand(400);
  }

  if (IsNocturnal(GetType()) && mBoard && !mBoard->mScenery.StageIsNight()) {
    SetSleeping(true);
  }

  if (mLaunchRate > 0) {
    if (MakesSun()) {
      mLaunchCounter = RandRangeInt(300, mLaunchRate / 2);
    } else {
      mLaunchCounter = RandRangeInt(0, mLaunchRate);
    }
  } else {
    mLaunchCounter = 0;
  }

  mPlantHealth = aPlantDef.mHealth;
  if (HasTrait(PlantTraits::SLOW_BLINK)) {
    mBlinkCountdown = 1000 + Sexy::Rand(1000);
  }

  Setup(aBodyReanim);

  if ((mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_BIG_TIME) &&
      HasTrait(PlantTraits::BIG_TIME_GROWTH)) {
    mPlantHealth *= 2;
  }
  mPlantMaxHealth = mPlantHealth;

  if (!HasTrait(PlantTraits::PRIMARY_BASE_IS_GROUND) && IsOnBoard()) {
    TOD_ASSERT(mBoard);
    Plant const *aFlowerPot = mBoard->mGrid.GetFlowerPotAt(mPlantCol, mRow);
    if (aFlowerPot) {
      mApp->ReanimationGet(aFlowerPot->mBodyReanimID)->mAnimRate = 0.0f;
    }
  }
}

int Plant::CalcRenderOrder() {
  PlantOrder anOrder = PlantOrder::PLANT_ORDER_NORMAL;
  RenderLayer aLayer = RenderLayer::RENDER_LAYER_PLANT;

  SeedType aSeedType = GetType();
  if (Is<Plants::Imitater>() && IsValidImitaterType(mImitaterType)) {
    aSeedType = mImitaterType;
  }

  if (mApp->IsWallnutBowlingLevel()) {
    aLayer = RenderLayer::RENDER_LAYER_PROJECTILE;
  } else if (HasTrait(aSeedType, PlantTraits::ARMOR_OVERLAY)) {
    anOrder = PlantOrder::PLANT_ORDER_PUMPKIN;
  } else if (IsFlying(aSeedType)) {
    anOrder = PlantOrder::PLANT_ORDER_FLYER;
  } else if (HasTrait(aSeedType, PlantTraits::PRIMARY_BASE_IS_GROUND) ||
             (HasTrait(aSeedType, PlantTraits::PRIMARY_BASE_IS_WATER) && mApp->mGameMode != GameMode::GAMEMODE_CHALLENGE_ZEN_GARDEN)) {
    anOrder = PlantOrder::PLANT_ORDER_LILYPAD;
  }

  return Board::MakeRenderOrder(aLayer, mRow, static_cast<int>(anOrder) * 5 - mX + 800);
}

TPoint<float> Plant::GetSleepReanimPosition(float theX, float theY) const {
  const auto &[aOffsetX, aOffsetY] = GetDefinition().mSleepOffset;
  return {theX + 50.0f + aOffsetX, theY + 40.0f + aOffsetY};
}

int Plant::GetPlantingEffectOffsetY() const {
  return GetDefinition().mPlantingEffectY;
}

int Plant::GetFogClearRadius() const {
  return GetDefinition().mFogClearRadius;
}

void Plant::SetSleeping(bool theIsAsleep) {
  if (mIsAsleep == theIsAsleep || NotOnGround()) {
    return;
  }

  mIsAsleep = theIsAsleep;
  if (theIsAsleep) {
    auto const aPosition = GetSleepReanimPosition(mX, mY);
    Reanimation *aSleepReanim =
        mApp->AddReanimation(aPosition.mX, aPosition.mY, mRenderOrder + 2, ReanimationType::REANIM_SLEEPING);
    aSleepReanim->mLoopType = ReanimLoopType::REANIM_LOOP;
    aSleepReanim->mAnimRate = RandRangeFloat(6.0f, 8.0f);
    aSleepReanim->mAnimTime = RandRangeFloat(0.0f, 0.9f);
    mSleepingReanimID = mApp->ReanimationGetID(aSleepReanim);
  } else {
    mApp->RemoveReanimation(mSleepingReanimID);
    mSleepingReanimID = ReanimationID::REANIMATIONID_NULL;
  }

  Reanimation *aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID);
  if (aBodyReanim == nullptr) {
    return;
  }

  if (theIsAsleep) {
    if (!IsInPlay() && HasTrait(PlantTraits::BIG_SLEEP_PREVIEW)) {
      aBodyReanim->SetFramesForLayer("anim_bigsleep");
    } else if (aBodyReanim->TrackExists("anim_sleep")) {
      float const aAnimTime = aBodyReanim->mAnimTime;
      aBodyReanim->StartBlend(20);
      aBodyReanim->SetFramesForLayer("anim_sleep");
      aBodyReanim->mAnimTime = aAnimTime;
    } else {
      aBodyReanim->mAnimRate = 1.0f;
    }

    EndBlink();
  } else {
    if (!IsInPlay() && HasTrait(PlantTraits::BIG_SLEEP_PREVIEW)) {
      aBodyReanim->SetFramesForLayer("anim_bigidle");
    } else if (aBodyReanim->TrackExists("anim_idle")) {
      float const aAnimTime = aBodyReanim->mAnimTime;
      aBodyReanim->StartBlend(20);
      aBodyReanim->SetFramesForLayer("anim_idle");
      aBodyReanim->mAnimTime = aAnimTime;
    }

    if (aBodyReanim->mAnimRate < 2.0f && IsInPlay()) {
      aBodyReanim->mAnimRate = RandRangeFloat(10.0f, 15.0f);
    }
  }
}

bool Plant::IsOnHighGround() {
  return (mBoard != nullptr) && mPlantCol >= 0 && mPlantCol < MAX_GRID_SIZE_X && mRow >= 0 && mRow < MAX_GRID_SIZE_Y &&
         mBoard->mGrid.mGridSquareType[mPlantCol][mRow] == GridSquareType::GRIDSQUARE_HIGH_GROUND;
}

void Plant::RemoveEffects() {
  mApp->RemoveParticle(mParticleID);
  mApp->RemoveReanimation(mBodyReanimID);
  mApp->RemoveReanimation(mHeadReanimID);
  mApp->RemoveReanimation(mHeadReanimID2);
  mApp->RemoveReanimation(mHeadReanimID3);
  mApp->RemoveReanimation(mLightReanimID);
  mApp->RemoveReanimation(mBlinkReanimID);
  mApp->RemoveReanimation(mSleepingReanimID);
}

void Plant::Squish() {
  if (mBoard == nullptr || NotOnGround()) {
    return;
  }

  if (!mIsAsleep && SpecialWhenSquished()) {
    DoSpecial();
    return;
  }
  if (!CanBeSquished()) {
    return;
  }

  mRenderOrder = Board::MakeRenderOrder(RenderLayer::RENDER_LAYER_GRAVE_STONE, mRow, 8);
  mSquished = true;
  mBoard->mGrid.InvalidatePlantGrid();
  mDisappearCountdown = 500;
  mApp->PlayFoley(FoleyType::FOLEY_SQUISH);
  RemoveEffects();

  GridItem *aLadder = mBoard->mGrid.GetLadderAt(mPlantCol, mRow);
  if (aLadder) {
    aLadder->GridItemDie();
  }

  if (mApp->IsIZombieLevel()) {
    mBoard->mChallenge->mIZombie.PlantDropRemainingSun(this);
  }
}

void Plant::UpdateAbilities() {
  if (!IsInPlay()) {
    return;
  }

  if (mState == PlantState::STATE_DOINGSPECIAL || mSquished) {
    mDisappearCountdown--;
    if (mDisappearCountdown < 0) {
      Die();
      return;
    }
  }

  if (mWakeUpCounter > 0) {
    mWakeUpCounter--;
    if (mWakeUpCounter == 60) {
      mApp->PlayFoley(FoleyType::FOLEY_WAKEUP);
    }
    if (mWakeUpCounter == 0) {
      SetSleeping(false);
    }
  }

  if (mIsAsleep || mSquished || mOnBungeeState != PlantOnBungeeState::NOT_ON_BUNGEE) {
    return;
  }

  UpdateShooting();

  if (mStateCountdown > 0) {
    mStateCountdown--;
  }

  if (mApp->IsWallnutBowlingLevel()) {
    UpdateBowling();
    return;
  }

  UpdateBehavior();

  if (GetDefinition().mIsShooter) {
    UpdateShooter();
  }
  if (mDoSpecialCountdown > 0) {
    mDoSpecialCountdown--;
    if (mDoSpecialCountdown == 0) {
      DoSpecial();
    }
  }
}

bool Plant::IsPartOfUpgradableTo(SeedType theUpgradedType) {
  if (theUpgradedType == SeedType::Of<Plants::CobCannon>() && Is<Plants::KernelPult>()) {
    return mBoard->mGrid.IsValidCobCannonSpot(mPlantCol, mRow) || mBoard->mGrid.IsValidCobCannonSpot(mPlantCol - 1, mRow);
  }

  return IsUpgradableTo(theUpgradedType);
}

bool Plant::IsUpgradableTo(SeedType theUpgradedType) {
  if (!theUpgradedType || !theUpgradedType->mUpgrade || theUpgradedType->mUpgrade->mBase != GetType()) {
    return false;
  }

  if (theUpgradedType == SeedType::Of<Plants::CobCannon>()) {
    return mBoard->mGrid.IsValidCobCannonSpot(mPlantCol, mRow);
  }

  if (theUpgradedType == SeedType::Of<Plants::Cattail>()) {
    Plant const *aPlant = mBoard->mGrid.GetTopPlantAt(mPlantCol, mRow, PlantPriority::TOPPLANT_ONLY_NORMAL_POSITION);
    return aPlant == nullptr || aPlant->GetType() != theUpgradedType;
  }
  return true;
}

bool Plant::IsOnBoard() {
  if (!mIsOnBoard) {
    return false;
  }

  TOD_ASSERT(mBoard);
  return mBoard != nullptr;
}

bool Plant::IsInPlay() {
  return IsOnBoard() && !mApp->HasTrait(GameModeTraits::GARDEN);
}

void Plant::Update() {
  if (!IsOnBoard() || mApp->mGameScene == GameScenes::SCENE_PLAYING ||
      (mApp->mGameScene == GameScenes::SCENE_LEVEL_INTRO && mApp->IsWallnutBowlingLevel()) ||
      mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_ZEN_GARDEN || mApp->HasTrait(GameModeTraits::SCRIPTED_CUTSCENE)) {
    UpdateAbilities();
    Animate();

    if (mPlantHealth < 0) {
      Die();
    }

    UpdateReanim();
  }
}

bool Plant::NotOnGround() {
  return mSquished || mOnBungeeState == PlantOnBungeeState::RISING_WITH_BUNGEE || mDead;
}

void Plant::MouseDown(int x, int y, int theClickCount) {
  if (theClickCount < 0) {
    return;
  }

  if (mState == PlantState::STATE_COBCANNON_READY) {
    mBoard->mTools.ClearCursor();
    mBoard->mTools.mCursorObject->mType = SeedType();
    mBoard->mTools.mCursorObject->mCursorType = CursorType::CURSOR_TYPE_COBCANNON_TARGET;
    mBoard->mTools.mCursorObject->mSeedBankIndex = -1;
    mBoard->mTools.mCursorObject->mCoinID = CoinID::COINID_NULL;
    mBoard->mTools.mCursorObject->mCobCannonPlantID = mBoard->mPlants.GetId(this);
    mBoard->mTools.mCobCannonCursorDelayCounter = 30;
    mBoard->mTools.mCobCannonMouseX = x;
    mBoard->mTools.mCobCannonMouseY = y;
  }
}

void Plant::Die() {
  if (!mDead && IsOnBoard() && mApp->mPlayerInfo &&
      mApp->mGameScene == GameScenes::SCENE_PLAYING && !mApp->HasTrait(GameModeTraits::GARDEN) && !mApp->IsIZombieLevel()) {
    mApp->mPlayerInfo->RecordPlantLost(GetType());
  }
  mDead = true;
  if (mBoard) {
    mBoard->mGrid.InvalidatePlantGrid();
  }
  RemoveEffects();

  if (!Plant::IsFlying(GetType()) && IsOnBoard()) {
    Plant const *aPumpkin = mBoard->mGrid.GetPumpkinAt(mPlantCol, mRow);
    GridItem *aLadder = mBoard->mGrid.GetLadderAt(mPlantCol, mRow);
    if (aLadder && !aPumpkin) {
      aLadder->GridItemDie();
    }
  }

  if (IsOnBoard()) {
    Plant const *aTopPlant = mBoard->mGrid.GetTopPlantAt(mPlantCol, mRow, PlantPriority::TOPPLANT_BUNGEE_ORDER);
    Plant const *aFlowerPot = mBoard->mGrid.GetFlowerPotAt(mPlantCol, mRow);
    if (aFlowerPot && aTopPlant == aFlowerPot) {
      Reanimation *aPotReanim = mApp->ReanimationGet(aFlowerPot->mBodyReanimID);
      aPotReanim->mAnimRate = RandRangeFloat(10.0f, 15.0f);
    }
  }
#if LAWN_DEBUG_TOOLS
  if (mBoard != nullptr && mBoard->mDebug.mDebugSelectedPlant == this) {
    mBoard->mDebug.mDebugSelectedPlant = nullptr;
  }
#endif
}

int Plant::GetCost(SeedType theSeedType, SeedType theImitaterType) {
  const PlantDefinition &aDefinition = theSeedType == SeedType::Of<Plants::Imitater>() && IsValidImitaterType(theImitaterType) ? *theImitaterType : *theSeedType;
  if (gLawnApp->HasTrait(GameModeTraits::BEGHOULED) && theSeedType->mBeghouledCost) {
    return *theSeedType->mBeghouledCost;
  }
  return aDefinition.mZombieType ? aDefinition.mZombieType->mPacketCost : aDefinition.mSeedCost;
}

std::string Plant::GetNameString(SeedType theSeedType, SeedType theImitaterType) {
  const PlantDefinition &aPlantDef = (*theSeedType);
  std::string const aName = std::format("[{}]", aPlantDef.mPlantName);
  std::string aTranslatedName = TodStringTranslate(aName);

  if (theSeedType == SeedType::Of<Plants::Imitater>() && IsValidImitaterType(theImitaterType)) {
    const PlantDefinition &aImitaterDef = (*theImitaterType);
    std::string const aImitaterName = std::format("[{}]", aImitaterDef.mPlantName);
    std::string aTranslatedImitaterName = TodStringTranslate(aImitaterName);
    return std::format("{} {}", aTranslatedName, aTranslatedImitaterName);
  }

  return aTranslatedName;
}

bool Plant::IsValidImitaterType(SeedType theImitaterType) {
  return IsPlantType(theImitaterType) && theImitaterType != SeedType::Of<Plants::Imitater>();
}

std::string Plant::GetToolTip(SeedType theSeedType) {
  const PlantDefinition &aPlantDef = (*theSeedType);
  std::string const aToolTip = std::format("[{}_TOOLTIP]", aPlantDef.mPlantName);
  return TodStringTranslate(aToolTip);
}

int Plant::GetRefreshTime(SeedType theSeedType, SeedType theImitaterType) {
  const bool aIsImitation = theSeedType == SeedType::Of<Plants::Imitater>() && IsValidImitaterType(theImitaterType);
  return aIsImitation ? theImitaterType->mRefreshTime : theSeedType->mRefreshTime;
}

bool Plant::HasTrait(SeedType theSeedType, PlantTraits theTrait) {
  return theSeedType && HasFlag(theSeedType->mTraits, theTrait);
}

bool Plant::HasTrait(PlantTraits theTrait) const {
  return HasFlag(GetDefinition().mTraits, theTrait);
}

bool Plant::IsNocturnal(SeedType theSeedType) {
  return HasTrait(theSeedType, PlantTraits::NOCTURNAL);
}

bool Plant::IsAquatic(SeedType theSeedType) {
  return HasTrait(theSeedType, PlantTraits::AQUATIC);
}

bool Plant::IsFlying(SeedType theSeedType) {
  return HasTrait(theSeedType, PlantTraits::FLYING);
}

bool Plant::IsUpgrade(SeedType theSeedType) {
  return HasTrait(theSeedType, PlantTraits::UPGRADE);
}

Rect Plant::GetPlantRect() {
  const PlantCollision &aCollision = GetDefinition().mCollision;
  int const aWidth = aCollision.mFixedWidth > 0 ? aCollision.mFixedWidth : mWidth + aCollision.mWidthDelta;
  int const aHeight = aCollision.mFixedHeight > 0 ? aCollision.mFixedHeight : mHeight;
  return {mX + aCollision.mX, mY, aWidth, aHeight};
}

void Plant::PreloadPlantResources(SeedType theSeedType) {
  const PlantDefinition &aPlantDef = (*theSeedType);
  if (aPlantDef.mReanimationType != ReanimationType::REANIM_NONE) {
    ReanimatorEnsureDefinitionLoaded(aPlantDef.mReanimationType, true);
  }

  for (ReanimationType const aReanim : theSeedType->mExtraReanims) {
    if (aReanim != ReanimationType::REANIM_NONE) {
      ReanimatorEnsureDefinitionLoaded(aReanim, true);
    }
  }
  if (Plant::IsNocturnal(theSeedType)) {
    ReanimatorEnsureDefinitionLoaded(ReanimationType::REANIM_SLEEPING, true);
  }
}

const PlantDefinition &Plant::GetDefinition() const {
  return *GetType();
}

void Plant::DoSpecial() {
}

void Plant::OnVehicleHit() {
  Die();
}

void Plant::Setup(Reanimation * /*unused*/) {
}

void Plant::UpdateBehavior() {
}

bool Plant::SpecialWhenSquished() const {
  return HasTrait(PlantTraits::SPECIAL_WHEN_SQUISHED);
}

bool Plant::CanBeSquished() const {
  return true;
}
