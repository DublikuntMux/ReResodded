#include "Gameplay/Minigames/PortalCombat.hpp"

#include <array>
#include <cstdlib>
#include <span>

#include "Common/ConstEnums.hpp"
#include "Common/LawnCommon.hpp"
#include "Gameplay/Board.hpp"
#include "Gameplay/Challenge.hpp"
#include "Gameplay/Cutscene.hpp"
#include "Gameplay/ZenGarden.hpp"
#include "LawnApp.hpp"
#include "Objects/GridItem.hpp"
#include "Objects/LawnMower.hpp"
#include "Objects/Plant.hpp"
#include "Objects/Projectile.hpp"
#include "Objects/Zombie.hpp"
#include "SexyAppFramework/Rect.hpp"
#include "TodLib/TodCommon.hpp"
#include "TodLib/TodDebug.hpp"

using namespace Sexy;

void PortalCombat::StartLevel() {
  mChallenge->mChallengeStateCounter = 9000;
  GridItem *aPortal = nullptr;

  aPortal = mBoard->mGridItems.DataArrayAlloc();
  if (aPortal == nullptr) {
    return;
  }
  aPortal->mGridItemType = GridItemType::GRIDITEM_PORTAL_SQUARE;
  aPortal->mGridX = 2;
  aPortal->mGridY = 0;
  aPortal->mRenderOrder = Board::MakeRenderOrder(RenderLayer::RENDER_LAYER_PARTICLE, aPortal->mGridY, 0);
  aPortal->OpenPortal();

  aPortal = mBoard->mGridItems.DataArrayAlloc();
  if (aPortal == nullptr) {
    return;
  }
  aPortal->mGridItemType = GridItemType::GRIDITEM_PORTAL_SQUARE;
  aPortal->mGridX = 9;
  aPortal->mGridY = 1;
  aPortal->mRenderOrder = Board::MakeRenderOrder(RenderLayer::RENDER_LAYER_PARTICLE, aPortal->mGridY, 0);
  aPortal->OpenPortal();

  aPortal = mBoard->mGridItems.DataArrayAlloc();
  if (aPortal == nullptr) {
    return;
  }
  aPortal->mGridItemType = GridItemType::GRIDITEM_PORTAL_CIRCLE;
  aPortal->mGridX = 9;
  aPortal->mGridY = 3;
  aPortal->mRenderOrder = Board::MakeRenderOrder(RenderLayer::RENDER_LAYER_PARTICLE, aPortal->mGridY, 0);
  aPortal->OpenPortal();

  aPortal = mBoard->mGridItems.DataArrayAlloc();
  if (aPortal == nullptr) {
    return;
  }
  aPortal->mGridItemType = GridItemType::GRIDITEM_PORTAL_CIRCLE;
  aPortal->mGridX = 2;
  aPortal->mGridY = 4;
  aPortal->mRenderOrder = Board::MakeRenderOrder(RenderLayer::RENDER_LAYER_PARTICLE, aPortal->mGridY, 0);
  aPortal->OpenPortal();
}

void PortalCombat::UpdatePortal(GridItem *thePortal) {
  GridItem const *anOtherPortal = GetOtherPortal(thePortal);
  if (anOtherPortal == nullptr) {
    return;
  }

  for (Zombie *aZombie : mBoard->Zombies()) {
    if (aZombie->mRow == thePortal->mGridY && aZombie->mLastPortalX != thePortal->mGridX) {
      Rect const aZombieRect = aZombie->GetZombieRect();
      int const aZombieX = aZombieRect.mX + aZombieRect.mWidth / 2;
      int const aPortalX = thePortal->mGridX * 80 + 25;
      if (abs(aZombieX - aPortalX) <= 45) {
        int aDiffX = aZombieX - aZombie->mX;
        if (aZombie->IsWalkingBackwards()) {
          aDiffX -= 60;
        }
        aZombie->mX = anOtherPortal->mGridX * 80 - aDiffX;
        aZombie->mPosX = aZombie->mX;

        aZombie->SetRow(anOtherPortal->mGridY);
        aZombie->mY = static_cast<int>(aZombie->GetPosYBasedOnRow(anOtherPortal->mGridY));
        aZombie->mPosY = aZombie->mY;

        aZombie->mLastPortalX = anOtherPortal->mGridX;
      }
    }
  }

  for (Projectile *aProjectile : mBoard->Projectiles()) {
    if (aProjectile->mMotionType == ProjectileMotion::MOTION_STRAIGHT && aProjectile->mRow == thePortal->mGridY &&
        aProjectile->mLastPortalX != thePortal->mGridX) {
      Rect const aProjectileRect = aProjectile->GetProjectileRect();
      int const aProjectileX = aProjectileRect.mX + aProjectileRect.mWidth / 2;
      int const aPortalX = thePortal->mGridX * 80 + 55;
      if (abs(aProjectileX - aPortalX) <= 40) {
        int const aDeltaY = (anOtherPortal->mGridY - thePortal->mGridY) * 100;
        aProjectile->mX += anOtherPortal->mGridX * 80 - aProjectileX + 60;
        aProjectile->mPosX = aProjectile->mX;

        aProjectile->mRow = anOtherPortal->mGridY;
        aProjectile->mY += aDeltaY;
        aProjectile->mPosY = aProjectile->mY;
        aProjectile->mShadowY += aDeltaY;

        aProjectile->mLastPortalX = anOtherPortal->mGridX;
        aProjectile->mRenderOrder = Board::MakeRenderOrder(RenderLayer::RENDER_LAYER_PROJECTILE, aProjectile->mRow, 0);
      }
    }
  }

  for (LawnMower *aLawnMower : mBoard->LawnMowers()) {
    if (aLawnMower->mMowerState == LawnMowerState::MOWER_TRIGGERED && aLawnMower->mRow == thePortal->mGridY &&
        aLawnMower->mLastPortalX != thePortal->mGridX) {
      int const aMowerX = static_cast<int>(aLawnMower->mPosX + 45);
      int const aPortalX = thePortal->mGridX * 80 + 25;
      if (abs(aMowerX - aPortalX) <= 20) {
        aLawnMower->mPosX = anOtherPortal->mGridX * 80 + 25;
        aLawnMower->mRow = anOtherPortal->mGridY;
        aLawnMower->mPosY = (anOtherPortal->mGridY - thePortal->mGridY) * 100;
        aLawnMower->mLastPortalX = anOtherPortal->mGridX;
        aLawnMower->mRenderOrder = Board::MakeRenderOrder(RenderLayer::RENDER_LAYER_LAWN_MOWER, aLawnMower->mRow, 0);
        aLawnMower->Update();
      }
    }
  }
}

GridItem *PortalCombat::GetOtherPortal(GridItem *thePortal) {
  for (GridItem *aGridItem : mBoard->GridItems()) {
    if (aGridItem != thePortal && aGridItem->mGridItemType == thePortal->mGridItemType) {
      return aGridItem;
    }
  }
  return nullptr;
}

GridItem *PortalCombat::GetPortalAt(int theGridX, int theGridY) {
  for (GridItem *aGridItem : mBoard->GridItems()) {
    if (aGridItem->mGridX == theGridX && aGridItem->mGridY == theGridY && aGridItem->IsOpenPortal()) {
      return aGridItem;
    }
  }
  return nullptr;
}

void PortalCombat::MoveAPortal() {
  std::array<TodWeightedItem<GridItem *>, MAX_PORTALS> aPickArray;
  int aNumpicks = 0;

  for (GridItem *aGridItem : mBoard->GridItems()) {
    if (aGridItem->IsOpenPortal()) {
      TOD_ASSERT(aNumpicks < MAX_PORTALS);
      if (aNumpicks >= MAX_PORTALS) {
        break;
      }

      aPickArray[aNumpicks].mWeight = 1;
      aPickArray[aNumpicks].mItem = aGridItem;
      aNumpicks++;
    }
  }

  TOD_ASSERT(aNumpicks);
  if (aNumpicks == 0) {
    return;
  }

  GridItem *aPortal = TodPickFromWeightedArray(std::span(aPickArray).first(aNumpicks));
  GridItem const *aOtherPortal = GetOtherPortal(aPortal);
  TOD_ASSERT(aOtherPortal);
  if (aOtherPortal == nullptr) {
    return;
  }

  std::array<TodWeightedGridArray, MAX_PICK_GRID_SIZE> aGridArray{};
  int aGridArrayCount = 0;
  for (int aGridX = 0; aGridX < 10; aGridX++) {
    for (int aGridY = 0; aGridY < 5; aGridY++) {
      if (GetPortalAt(aGridX, aGridY) == nullptr && aOtherPortal->mGridX != aGridX &&
          aOtherPortal->mGridY != aGridY) {
        TOD_ASSERT(aGridArrayCount < MAX_PICK_GRID_SIZE);
        aGridArray[aGridArrayCount].mX = aGridX;
        aGridArray[aGridArrayCount].mY = aGridY;
        aGridArray[aGridArrayCount].mWeight = 1;
        aGridArrayCount++;
      }
    }
  }

  TodWeightedGridArray const *aGrid = TodPickFromWeightedGridArray(std::span(aGridArray).first(aGridArrayCount));
  if (aGrid == nullptr) {
    return;
  }

  GridItem *aNewPortal = mBoard->mGridItems.DataArrayAlloc();
  if (aNewPortal == nullptr) {
    return;
  }

  aNewPortal->mGridItemType = aPortal->mGridItemType;
  aNewPortal->mGridX = aGrid->mX;
  aNewPortal->mGridY = aGrid->mY;
  aNewPortal->mRenderOrder = Board::MakeRenderOrder(RenderLayer::RENDER_LAYER_PARTICLE, aNewPortal->mGridY, 0);
  aNewPortal->OpenPortal();
  aPortal->ClosePortal();
}

void PortalCombat::Update() {
  for (GridItem *aGridItem : mBoard->GridItems()) {
    if (aGridItem->IsOpenPortal()) {
      UpdatePortal(aGridItem);
    }
  }

  if (mBoard->mCompletion.HasLevelAwardDropped()) {
    mBoard->mTutorial.ClearAdvice(AdviceType::ADVICE_PORTAL_RELOCATING);
  } else {
    mChallenge->mChallengeStateCounter--;
    if (mChallenge->mChallengeStateCounter == 500) {
      mBoard->mTutorial.DisplayAdviceAgain("[ADVICE_PORTAL_RELOCATING]", MessageStyle::MESSAGE_STYLE_HINT_FAST, AdviceType::ADVICE_PORTAL_RELOCATING);
    } else if (mChallenge->mChallengeStateCounter <= 0) {
      mBoard->mTutorial.ClearAdvice(AdviceType::ADVICE_PORTAL_RELOCATING);
      mChallenge->mChallengeStateCounter = 6000;
      MoveAPortal();
    }
  }
}

float PortalCombat::GetRowSpawnWeight(int theGridY) {
  if (GetDistanceToMower(theGridY) < 5) {
    return 0.01f;
  }

  for (GridItem const *aGridItem : mBoard->GridItems()) {
    if (aGridItem->IsOpenPortal() && aGridItem->mGridY == theGridY) {
      return 1.0f;
    }
  }

  return 0.2f;
}

GridItem *PortalCombat::GetPortalToLeft(int theGridX, int theGridY) {
  GridItem *aGridItemRecord = nullptr;

  for (GridItem *aGridItem : mBoard->GridItems()) {
    if ((aGridItem->IsOpenPortal() && aGridItem->mGridX < theGridX && aGridItem->mGridY == theGridY) && (aGridItemRecord == nullptr || aGridItemRecord->mGridX < aGridItem->mGridX)) {
      aGridItemRecord = aGridItem;
    }
  }

  return aGridItemRecord;
}

int PortalCombat::GetDistanceToMower(int theGridY) {
  int aGridX = 10;
  int aGridY = theGridY;
  int aDistance = 0;

  while (aDistance < 40) {
    GridItem *aPortal = GetPortalToLeft(aGridX, aGridY);
    if (aPortal == nullptr) {
      aDistance += aGridX;
      break;
    }

    GridItem const *aOtherPortal = GetOtherPortal(aPortal);
    TOD_ASSERT(aOtherPortal);
    if (aOtherPortal == nullptr) {
      aDistance += aGridX;
      break;
    }

    aDistance += aGridX - aPortal->mGridX;
    aGridX = aOtherPortal->mGridX;
    aGridY = aOtherPortal->mGridY;
  }

  return aDistance;
}

GridItem *PortalCombat::GetPortalToRight(int theGridX, int theGridY) {
  GridItem *aGridItemRecord = nullptr;

  for (GridItem *aGridItem : mBoard->GridItems()) {
    if ((aGridItem->IsOpenPortal() && aGridItem->mGridX > theGridX && aGridItem->mGridY == theGridY) && (!aGridItemRecord || aGridItemRecord->mGridX > aGridItem->mGridX)) {
      aGridItemRecord = aGridItem;
    }
  }

  return aGridItemRecord;
}

// BONUS
GridItem *PortalCombat::GetPortalLeftRight(int theGridX, int theGridY, bool theToLeft) {
  GridItem *aGridItemRecord = nullptr;

  for (GridItem *aGridItem : mBoard->GridItems()) {
    int const aPortalX = aGridItem->mGridX;
    if (aPortalX == theGridX) {
      continue;
    }

    bool const aIsDir = (aPortalX > theGridX) != theToLeft;
    if ((aGridItem->IsOpenPortal() && aIsDir && aGridItem->mGridY == theGridY) && (!aGridItemRecord || ((aGridItemRecord->mGridX > aPortalX) != theToLeft))) {
      aGridItemRecord = aGridItem;
    }
  }

  return aGridItemRecord;
}
// BONUS_END

bool PortalCombat::CanTargetZombieWithPortals(Plant *thePlant, Zombie *theZombie) {
  int aGridX = thePlant->mPlantCol;
  int aGridY = thePlant->mRow;

  for (int i = 0; i < 3; i++) {
    GridItem *aPortal = GetPortalToRight(aGridX, aGridY);
    if (aGridY == theZombie->mRow) {
      int const aRangeLeft = aGridX * 80;
      int const aRangeRight = aPortal ? aPortal->mGridX * 80 : 800;
      if (theZombie->mX > aRangeLeft && theZombie->mX < aRangeRight) {
        return true;
      }
    }

    if (aPortal) {
      GridItem const *aOtherPortal = GetOtherPortal(aPortal);
      if (aOtherPortal) {
        aGridX = aOtherPortal->mGridX;
        aGridY = aOtherPortal->mGridY;
        continue;
      }
    }
    break;
  }
  return false;
}
