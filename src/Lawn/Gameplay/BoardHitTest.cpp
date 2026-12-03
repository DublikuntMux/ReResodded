#include "Gameplay/BoardHitTest.hpp"

#include "Common/ConstEnums.hpp"
#include "Gameplay/Board.hpp"
#include "Gameplay/Challenge.hpp"
#include "Gameplay/CursorObject.hpp"
#include "Gameplay/Cutscene.hpp"
#include "Gameplay/GameModes.hpp"
#include "Gameplay/ZenGarden.hpp"
#include "LawnApp.hpp"
#include "Objects/PlantDefinition.hpp"
#include "Objects/Plants/AllPlants.hpp"
#include "Objects/SeedPacket.hpp"
#include "TodLib/TodCommon.hpp"
#include "Widget/ContinueDialog.hpp"
#include "Widget/GameButton.hpp"
#include "Widget/LawnDialog.hpp"

using namespace Sexy;

Zombie *BoardHitTest::ZombieHitTest(int theMouseX, int theMouseY) {
  Zombie *aRecord = nullptr;
  for (Zombie *aZombie : mBoard.Zombies()) {
    if (aZombie->mDead || aZombie->IsDeadOrDying()) {
      continue;
    }

    if (mBoard.mApp->mGameScene == GameScenes::SCENE_LEVEL_INTRO && aZombie->IsZombotany()) {
      continue;
    }

    if (aZombie->GetZombieRect().Contains(theMouseX, theMouseY) && (aRecord == nullptr || aZombie->mY > aRecord->mY)) {
      aRecord = aZombie;
    }
  }

  return aRecord;
}

Plant *BoardHitTest::ToolHitTestHelper(HitResult *theHitResult) const {
  theHitResult->mObjectType = GameObjectType::OBJECT_TYPE_PLANT;
  auto *aPlant = static_cast<Plant *>(theHitResult->mObject);
  return (!aPlant->Is<Plants::GraveBuster>() ||
          mBoard.mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_ZEN_GARDEN)
             ? aPlant
             : nullptr;
}

Plant *BoardHitTest::ToolHitTest(int theX, int theY) {
  HitResult aHitResult;
  MouseHitTest(theX, theY, &aHitResult);
  if (aHitResult.mObjectType == GameObjectType::OBJECT_TYPE_PLANT) {
    return ToolHitTestHelper(&aHitResult);
  }
  return nullptr;
}

Plant *BoardHitTest::SpecialPlantHitTest(int x, int y) {
  for (Plant *aPlant : mBoard.Plants()) {
    if (aPlant->HasTrait(PlantTraits::ARMOR_OVERLAY)) {
      float const aMinDist =
          mBoard.mGrid.GetTopPlantAt(aPlant->mPlantCol, aPlant->mRow, PlantPriority::TOPPLANT_ONLY_NORMAL_POSITION) ? 25 : 0;
      float const aDistance = Distance2D(x, y, aPlant->mX + 40, aPlant->mY + 40);
      if (aDistance >= aMinDist && aDistance <= 50 && y > aPlant->mY + 25) {
        return aPlant;
      }
    } else if (Plant::IsFlying(aPlant->GetType()) && Distance2D(x, y, aPlant->mX + 40, aPlant->mY) < 15) {
      return aPlant;
    }
  }
  return nullptr;
}

bool BoardHitTest::MouseHitTestPlant(int x, int y, HitResult *theHitResult) {
  if (mBoard.mTools.mCursorObject->mCursorType == CursorType::CURSOR_TYPE_COBCANNON_TARGET ||
      mBoard.mTools.mCursorObject->mCursorType == CursorType::CURSOR_TYPE_HAMMER) {
    return false;
  }

  Plant *aPlant = SpecialPlantHitTest(x, y);
  if (aPlant) {
    theHitResult->mObject = aPlant;
    theHitResult->mObjectType = GameObjectType::OBJECT_TYPE_PLANT;
    return true;
  }

  int const aGridX = mBoard.mGrid.PixelToGridX(x, y);
  int const aGridY = mBoard.mGrid.PixelToGridY(x, y);
  if (mBoard.mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_ZEN_GARDEN) {
    aPlant = mBoard.mGrid.GetTopPlantAt(aGridX, aGridY, PlantPriority::TOPPLANT_ZEN_TOOL_ORDER);
    if (mBoard.mTools.mCursorObject->mCursorType == CursorType::CURSOR_TYPE_WATERING_CAN &&
        (!aPlant || !mBoard.mApp->mZenGarden->PlantCanBeWatered(aPlant))) {
      Plant *aTopPlant = mBoard.mGrid.GetTopPlantAt(mBoard.mGrid.PixelToGridX(x - 30, y - 20), mBoard.mGrid.PixelToGridY(x - 30, y - 20),
                                                    PlantPriority::TOPPLANT_ZEN_TOOL_ORDER);
      if (aTopPlant && mBoard.mApp->mZenGarden->PlantCanBeWatered(aTopPlant)) {
        aPlant = aTopPlant;
      }
    }
  } else {
    aPlant = mBoard.mGrid.GetTopPlantAt(aGridX, aGridY, PlantPriority::TOPPLANT_DIGGING_ORDER);
    if (aPlant && aPlant->HasTrait(PlantTraits::IS_PLANTING_BASE) &&
        mBoard.mGrid.GetTopPlantAt(aGridX, aGridY, PlantPriority::TOPPLANT_ONLY_PUMPKIN)) {
      return false;
    }
  }

  if (aPlant == nullptr) {
    return false;
  }
  if (mBoard.mTools.mCursorObject->mCursorType == CursorType::CURSOR_TYPE_CHOCOLATE &&
      !mBoard.mApp->mZenGarden->PlantCanHaveChocolate(aPlant)) {
    theHitResult->mObject = nullptr;
    theHitResult->mObjectType = GameObjectType::OBJECT_TYPE_NONE;
    return false;
  }

  theHitResult->mObject = aPlant;
  theHitResult->mObjectType = GameObjectType::OBJECT_TYPE_PLANT;
  return true;
}

bool BoardHitTest::MouseHitTest(int x, int y, HitResult *theHitResult) {
  if (mBoard.mCompletion.mBoardFadeOutCounter >= 0 || mBoard.IsScaryPotterDaveTalking()) {
    theHitResult->mObject = nullptr;
    theHitResult->mObjectType = GameObjectType::OBJECT_TYPE_NONE;
    return false;
  }

  if (mBoard.mMenuButton->IsMouseOver() && mBoard.CanInteractWithBoardButtons()) {
    theHitResult->mObjectType = GameObjectType::OBJECT_TYPE_MENU_BUTTON;
    return true;
  }
  if (mBoard.mStoreButton && mBoard.mStoreButton->IsMouseOver() && mBoard.CanInteractWithBoardButtons()) {
    theHitResult->mObjectType = GameObjectType::OBJECT_TYPE_STORE_BUTTON;
    return true;
  }

  CursorType const aCursor = mBoard.mTools.mCursorObject->mCursorType;
  if (mBoard.mSeedBank->MouseHitTest(x, y, theHitResult) &&
      (aCursor == CursorType::CURSOR_TYPE_NORMAL || aCursor == CursorType::CURSOR_TYPE_COBCANNON_TARGET ||
       aCursor == CursorType::CURSOR_TYPE_HAMMER)) {
    return true;
  }

  if (mBoard.mTools.mShowShovel && mBoard.mTools.GetShovelButtonRect().Contains(x, y) && mBoard.CanInteractWithBoardButtons()) {
    theHitResult->mObjectType = GameObjectType::OBJECT_TYPE_SHOVEL;
    return true;
  }

  if (MouseHitTestCoin(x, y, *theHitResult) || MouseHitTestStinky(x, y, *theHitResult)) {
    return true;
  }

  if (mBoard.mApp->mGameMode == GameMode::GAMEMODE_TREE_OF_WISDOM &&
      mBoard.mTools.mCursorObject->mCursorType == CursorType::CURSOR_TYPE_TREE_FOOD &&
      mBoard.mChallenge->mTreeOfWisdom.HitTest(x, y, theHitResult)) {
    return true;
  }

  if (MouseHitTestZenTool(x, y, *theHitResult) || MouseHitTestPlant(x, y, theHitResult) ||
      MouseHitTestScaryPot(x, y, *theHitResult)) {
    return true;
  }

  if (mBoard.mApp->IsSlotMachineLevel() && mBoard.mChallenge->mSlotMachine.GetHandleRect().Contains(x, y) &&
      mBoard.mChallenge->mChallengeState == ChallengeState::STATECHALLENGE_NORMAL && !mBoard.mCompletion.HasLevelAwardDropped()) {
    theHitResult->mObjectType = GameObjectType::OBJECT_TYPE_SLOT_MACHINE_HANDLE;
    return true;
  }

  theHitResult->mObject = nullptr;
  theHitResult->mObjectType = GameObjectType::OBJECT_TYPE_NONE;
  return false;
}

bool BoardHitTest::MouseHitTestCoin(int x, int y, HitResult &theHitResult) {
  if (mBoard.mTools.mCursorObject->mCursorType != CursorType::CURSOR_TYPE_NORMAL &&
      mBoard.mTools.mCursorObject->mCursorType != CursorType::CURSOR_TYPE_HAMMER) {
    return false;
  }

  Coin const *aTopCoin = nullptr;
  for (Coin *aCoin : mBoard.Coins()) {
    HitResult aHitResultCoin;
    if (aCoin->MouseHitTest(x, y, &aHitResultCoin)) {
      aCoin = static_cast<Coin *>(aHitResultCoin.mObject);
      if (aTopCoin == nullptr || aCoin->mRenderOrder >= aTopCoin->mRenderOrder) {
        theHitResult.mObjectType = aHitResultCoin.mObjectType;
        theHitResult.mObject = aCoin;
        aTopCoin = aCoin;
      }
    }
  }
  return aTopCoin != nullptr;
}

bool BoardHitTest::MouseHitTestStinky(int x, int y, HitResult &theHitResult) const {
  if (mBoard.mApp->mGameMode != GameMode::GAMEMODE_CHALLENGE_ZEN_GARDEN) {
    return false;
  }

  bool const aCanFeed = mBoard.mTools.mCursorObject->mCursorType == CursorType::CURSOR_TYPE_CHOCOLATE &&
                        !mBoard.mApp->mZenGarden->IsStinkyHighOnChocolate();
  bool const aCanWake = mBoard.mTools.mCursorObject->mCursorType == CursorType::CURSOR_TYPE_NORMAL && mBoard.mApp->mZenGarden->IsStinkySleeping();
  if (!aCanFeed && !aCanWake) {
    return false;
  }

  GridItem const *aStinky = mBoard.mApp->mZenGarden->GetStinky();
  if (aStinky == nullptr || !Rect(static_cast<int>(aStinky->mPosX - 6), static_cast<int>(aStinky->mPosY - 10), 84, 90).Contains(x, y)) {
    return false;
  }

  theHitResult.mObjectType = GameObjectType::OBJECT_TYPE_STINKY;
  return true;
}

bool BoardHitTest::MouseHitTestZenTool(int x, int y, HitResult &theHitResult) {
  if (!mBoard.mApp->HasTrait(GameModeTraits::GARDEN)) {
    return false;
  }

  if (!mBoard.CanInteractWithBoardButtons()) {
    return false;
  }

  for (int i = static_cast<int>(GameObjectType::OBJECT_TYPE_WATERING_CAN); i <= static_cast<int>(GameObjectType::OBJECT_TYPE_NEXT_GARDEN);
       i++) {
    auto const aTool = static_cast<GameObjectType>(i);
    if (!mBoard.mTools.CanUseGameObject(aTool) ||
        (aTool == GameObjectType::OBJECT_TYPE_TREE_FOOD && !mBoard.mChallenge->mTreeOfWisdom.CanFeed())) {
      continue;
    }

    Rect aButtonRect = mBoard.mTools.GetShovelButtonRect();
    mBoard.mTools.GetZenButtonRect(aTool, aButtonRect);

    if (aButtonRect.Contains(x, y)) {
      theHitResult.mObjectType = aTool;
      return true;
    }
  }
  return false;
}

bool BoardHitTest::MouseHitTestScaryPot(int x, int y, HitResult &theHitResult) {
  if (!mBoard.mApp->IsScaryPotterLevel() || mBoard.mTools.mCursorObject->mCursorType != CursorType::CURSOR_TYPE_NORMAL ||
      mBoard.mChallenge->mChallengeState == ChallengeState::STATECHALLENGE_SCARY_POTTER_MALLETING ||
      mBoard.mApp->mGameScene != GameScenes::SCENE_PLAYING ||
      mBoard.mApp->GetDialog(GameOverDialog::KEY) != nullptr ||
      mBoard.mApp->GetDialog(ContinueDialog::KEY) != nullptr) {
    return false;
  }

  GridItem *aScaryPot = mBoard.mGrid.GetGridItemAt(GridItemType::GRIDITEM_SCARY_POT, mBoard.mGrid.PixelToGridX(x, y), mBoard.mGrid.PixelToGridY(x, y));
  if (aScaryPot == nullptr) {
    return false;
  }

  theHitResult.mObject = aScaryPot;
  theHitResult.mObjectType = GameObjectType::OBJECT_TYPE_SCARY_POT;
  return true;
}
