#include "Gameplay/Minigames/WhackAZombie.hpp"

#include <algorithm>
#include <array>
#include <span>

#include "Common/ConstEnums.hpp"
#include "Common/LawnCommon.hpp"
#include "Gameplay/Board.hpp"
#include "Gameplay/BoardGrid.hpp"
#include "Gameplay/Challenge.hpp"
#include "Gameplay/CursorObject.hpp"
#include "Gameplay/Cutscene.hpp"
#include "Gameplay/LawnGridSize.hpp"
#include "Gameplay/MessageWidget.hpp"
#include "Gameplay/ZenGarden.hpp"
#include "LawnApp.hpp"
#include "Objects/GridItem.hpp"
#include "Objects/LawnMower.hpp"
#include "Objects/Plant.hpp"
#include "Objects/Plants/AllPlants.hpp"
#include "Objects/Projectile.hpp"
#include "Objects/Zombie.hpp"
#include "Objects/ZombieType.hpp"
#include "SexyAppFramework/Common.hpp"
#include "SexyAppFramework/Rect.hpp"
#include "System/Achievements.hpp"
#include "System/Music.hpp"
#include "TodLib/Reanimator.hpp"
#include "TodLib/TodCommon.hpp"
#include "TodLib/TodFoley.hpp"
#include "Widget/GameButton.hpp"
#include "Widget/StoreScreen.hpp"

using namespace Sexy;

void WhackAZombie::Whack(int theX, int theY) {
  Reanimation *aHammerReanim = mApp->ReanimationTryToGet(mBoard->mTools.mCursorObject->mReanimCursorID);
  if (aHammerReanim) {
    aHammerReanim->mAnimTime = 0.2f;
  }
  mApp->PlayFoley(FoleyType::FOLEY_SWING);

  Zombie *aTopZombie = nullptr;
  for (Zombie *aZombie : mBoard->Zombies()) {
    if (!aZombie->IsDeadOrDying()) {
      Rect const aZombieRect = aZombie->GetZombieRect();
      if (GetCircleRectOverlap(theX, theY - 20, 45, aZombieRect) && (aTopZombie == nullptr || aZombie->mRenderOrder >= aTopZombie->mRenderOrder)) {
        aTopZombie = aZombie;
      }
    }
  }

  if (aTopZombie) {
    if (aTopZombie->mArmor.mHelmType != HelmType::HELMTYPE_NONE) {
      if (aTopZombie->mArmor.mHelmType == HelmType::HELMTYPE_PAIL) {
        mApp->PlayFoley(FoleyType::FOLEY_SHIELD_HIT);
      } else if (aTopZombie->mArmor.mHelmType == HelmType::HELMTYPE_TRAFFIC_CONE) {
        mApp->PlayFoley(FoleyType::FOLEY_PLASTIC_HIT);
      }

      aTopZombie->mArmor.TakeHelmDamage(*aTopZombie, 900, 0U);
    } else {
      mApp->PlayFoley(FoleyType::FOLEY_BONK);
      mApp->AddTodParticle(theX - 3, theY + 9, static_cast<int>(RenderLayer::RENDER_LAYER_ABOVE_UI), ParticleEffect::PARTICLE_POW);
      aTopZombie->DieWithLoot();
      mBoard->mTools.ClearCursor();
    }
  }
}

void WhackAZombie::PlaceGraves(int theGraveCount) {
  int aPickCount = 0;
  std::array<TodWeightedGridArray, 36> aPicks{};

  for (int aCol = 3; aCol < MAX_GRID_SIZE_X; aCol++) {
    for (int aRow = 0; aRow < MAX_GRID_SIZE_Y; aRow++) {
      if (!mBoard->mGrid.CanAddGraveStoneAt(aCol, aRow)) {
        continue;
      }

      TodWeightedGridArray *aPick = &aPicks[aPickCount++];
      aPick->mWeight = mBoard->mGrid.GetTopPlantAt(aCol, aRow, PlantPriority::TOPPLANT_ANY) ? 1 : 100000;
      aPick->mX = aCol;
      aPick->mY = aRow;
    }
  }

  theGraveCount = std::min(theGraveCount, aPickCount);

  if (aPickCount == 0 || theGraveCount <= 0) {
    return;
  }

  for (int i = 0; i < theGraveCount; i++) {
    TodWeightedGridArray *aPick = TodPickFromWeightedGridArray(std::span(aPicks).first(aPickCount));

    for (Plant *aPlant : mBoard->Plants()) {
      if (aPlant->mPlantCol == aPick->mX && aPlant->mRow == aPick->mY) {
        aPlant->Die();
      }
    }

    mBoard->mGrid.AddAGraveStone(aPick->mX, aPick->mY);
    aPick->mWeight = 0;
  }
}

void WhackAZombie::SpawnZombies() {
  if (mBoard->mWaves.mCurrentWave == mBoard->mWaves.mNumWaves && mBoard->mWaves.mZombieCountDown == 0) {
    return;
  }

  mBoard->mWaves.mZombieCountDown--;
  if (mBoard->mWaves.mZombieCountDown == 100 && mBoard->mWaves.mCurrentWave > 0) {
    int const aNumGraves = 5 - mBoard->mGrid.GetGraveStonesCount();
    PlaceGraves(std::max(1, aNumGraves));
  }
  if (mBoard->mWaves.mZombieCountDown == 5) {
    mBoard->mWaves.NextWaveComing();
  }
  if (mBoard->mWaves.mZombieCountDown == 0) {
    mBoard->mWaves.mZombieCountDown = 2000;
    mBoard->mWaves.mZombieCountDownStart = mBoard->mWaves.mZombieCountDown;
    mBoard->mWaves.mCurrentWave++;
    mChallenge->mChallengeStateCounter = mBoard->mWaves.mCurrentWave == mBoard->mWaves.mNumWaves ? 300 : 1;
  } else if (mBoard->mWaves.mZombieCountDown < 300) {
    return;
  }

  if (--mChallenge->mChallengeStateCounter == 0) {
    int const aPhase = ClampInt((mBoard->mWaves.mCurrentWave - 1) * 6 / 12, 0, 5);
    std::array<const int, 6> aDoubleChance = {0, 30, 10, 10, 15, 18};
    std::array<const int, 6> aTripleChance = {0, 0, 0, 0, 10, 13};
    std::array<const int, 6> aPailChance = {0, 0, 0, 10, 15, 15};
    std::array<const int, 6> aConeChance = {0, 0, 30, 30, 30, 30};
    int aZombieCount = 1;
    ZombieType aZombieType = ZombieType::Of<Zombies::Normal>();
    int const aNumHit = Rand(100);
    int const aTypeHit = Rand(100);
    bool const aIsFinalWave = mBoard->mWaves.mCurrentWave == mBoard->mWaves.mNumWaves;

    if (aIsFinalWave) {
      aZombieCount = 20;
    } else if (aNumHit < aTripleChance[aPhase]) {
      aZombieCount = 3;
    } else if (aNumHit < aTripleChance[aPhase] + aDoubleChance[aPhase]) {
      aZombieCount = 2;
    }

    if (aTypeHit < aPailChance[aPhase] && aZombieCount < 3) {
      aZombieType = ZombieType::Of<Zombies::Buckethead>();
    } else if (aTypeHit < aPailChance[aPhase] + aConeChance[aPhase]) {
      aZombieType = ZombieType::Of<Zombies::Conehead>();
    }

    std::array<TodWeightedItem<GridItem *>, MAX_GRAVE_STONES> aGridPicks;
    int aGridPicksCount = 0;

    for (GridItem *aGridItem : mBoard->GridItems()) {
      if (aGridItem->mGridItemType == GridItemType::GRIDITEM_GRAVESTONE && aGridPicksCount < MAX_GRAVE_STONES) {
        Plant const *aPlant =
            mBoard->mGrid.GetTopPlantAt(aGridItem->mGridX, aGridItem->mGridY, PlantPriority::TOPPLANT_ONLY_NORMAL_POSITION);
        if (aPlant == nullptr || !aPlant->Is<Plants::GraveBuster>()) {
          aGridPicks[aGridPicksCount].mItem = aGridItem;
          aGridPicks[aGridPicksCount].mWeight = 1;
          aGridPicksCount++;
        }
      }
    }
    float aMaxSpeed = TodAnimateCurve(1, 12, mBoard->mWaves.mCurrentWave, 1, 3, TodCurves::CURVE_EASE_IN);
    aZombieCount = std::min(aZombieCount, aGridPicksCount);

    for (int i = 0; i < aZombieCount; i++) {
      TodWeightedItem<GridItem *> *aGrid = TodPickWeighted(std::span(aGridPicks).first(aGridPicksCount));
      GridItem const *aGraveStone = aGrid->mItem;
      aGrid->mWeight = 0;

      if (aIsFinalWave) {
        aZombieType = Rand(2) == 0 ? ZombieType::Of<Zombies::Conehead>() : ZombieType::Of<Zombies::Buckethead>();
        aMaxSpeed = 2;
      }

      Zombie *aZombie = mBoard->mWaves.AddZombie(aZombieType, mBoard->mWaves.mCurrentWave);
      if (aZombie == nullptr) {
        break;
      }

      aZombie->RiseFromGrave(aGraveStone->mGridX, aGraveStone->mGridY);
      aZombie->mPhaseCounter = 50;
      aZombie->mVelX = RandRangeFloat(0.5f, aMaxSpeed);
      aZombie->UpdateAnimSpeed();
    }

    int const aStateCounterMin = TodAnimateCurve(1, 12, mBoard->mWaves.mCurrentWave, 100, 30, TodCurves::CURVE_LINEAR);
    int const aStateCounterMax = TodAnimateCurve(1, 12, mBoard->mWaves.mCurrentWave, 200, 60, TodCurves::CURVE_LINEAR);
    mChallenge->mChallengeStateCounter = RandRangeInt(aStateCounterMin, aStateCounterMax);
    if (aIsFinalWave) {
      mBoard->mWaves.mZombieCountDown = 0;
      mChallenge->mChallengeStateCounter = 0;
    }
  }
}

void WhackAZombie::Update() {
  mChallenge->SlideInSeedBank();

  if (mBoard->mBank.mSunMoney > 0 && mBoard->mTutorial.mTutorialState == TutorialState::TUTORIAL_OFF) {
    mBoard->mTutorial.SetTutorialState(TutorialState::TUTORIAL_WHACK_A_ZOMBIE_BEFORE_PICK_SEED);
    mBoard->mTutorial.mTutorialTimer = 1500;
  }
  if (mBoard->mTutorial.mTutorialState == TutorialState::TUTORIAL_WHACK_A_ZOMBIE_BEFORE_PICK_SEED && mBoard->mTutorial.mTutorialTimer == 0) {
    mBoard->mTutorial.SetTutorialState(TutorialState::TUTORIAL_WHACK_A_ZOMBIE_PICK_SEED);
    mBoard->mTutorial.mTutorialTimer = 400;
  }
  if (mBoard->mTutorial.mTutorialState == TutorialState::TUTORIAL_WHACK_A_ZOMBIE_PICK_SEED && mBoard->mTutorial.mTutorialTimer == 0) {
    mBoard->mTutorial.SetTutorialState(TutorialState::TUTORIAL_WHACK_A_ZOMBIE_COMPLETED);
  }
}

void WhackAZombie::StartLevel() {
  mBoard->mTools.mCursorObject->mCursorType = CursorType::CURSOR_TYPE_HAMMER;
}

bool WhackAZombie::MouseDown(int x, int y, int theClickCount, HitResult *theHitResult) {
  if (theHitResult->mObjectType != GameObjectType::OBJECT_TYPE_NONE ||
      mBoard->mTools.mCursorObject->mCursorType != CursorType::CURSOR_TYPE_HAMMER || theClickCount < 0) {
    return false;
  }

  Whack(x, y);
  return true;
}

void WhackAZombie::ClearCursor() {
  if (!mBoard->mCompletion.HasLevelAwardDropped()) {
    mBoard->mTools.mCursorObject->mCursorType = CursorType::CURSOR_TYPE_HAMMER;
  }
}

bool WhackAZombie::UpdateZombieSpawning() {
  SpawnZombies();
  return true;
}
