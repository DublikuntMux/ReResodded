#include "Gameplay/CursorObject.hpp"

#include "Common/ConstEnums.hpp"
#include "Common/Resources.hpp"
#include "Gameplay/Board.hpp"
#include "Gameplay/Cutscene.hpp"
#include "Gameplay/GameModes.hpp"
#include "Gameplay/LawnGridSize.hpp"
#include "Gameplay/ZenGarden.hpp"
#include "LawnApp.hpp"
#include "Objects/Plant.hpp"
#include "Objects/PlantType.hpp"
#include "Objects/ZombieType.hpp"
#include "SexyAppFramework/Color.hpp"
#include "SexyAppFramework/WidgetManager.hpp"
#include "TodLib/Reanimator.hpp"

using namespace Sexy;

CursorObject::CursorObject() {
  mX = 0;
  mY = 0;

  if (mApp->IsWhackAZombieLevel()) {
    ReanimatorEnsureDefinitionLoaded(ReanimationType::REANIM_HAMMER, true);
    Reanimation *aHammerReanim = mApp->AddReanimation(-25.0f, 16.0f, 0, ReanimationType::REANIM_HAMMER);
    aHammerReanim->mIsAttachment = true;
    aHammerReanim->PlayReanim("anim_whack_zombie", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 0, 24.0f);
    aHammerReanim->mAnimTime = 1.0f;
    mReanimCursorID = mApp->ReanimationGetID(aHammerReanim);
  }

  mWidth = 80;
  mHeight = 80;
}

void CursorObject::Update() {
  if (mApp->mGameScene != GameScenes::SCENE_PLAYING && !mBoard->mCutScene->IsInShovelTutorial()) {
    mVisible = false;
    return;
  }

  if (!mApp->mWidgetManager->mMouseIn) {
    mVisible = false;
    return;
  }

  Reanimation *aCursorReanim = mApp->ReanimationTryToGet(mReanimCursorID);
  if (aCursorReanim) {
    aCursorReanim->Update();
  }

  mVisible = true;
  {
    mX = mApp->mWidgetManager->mLastMouseX - 25;
    mY = mApp->mWidgetManager->mLastMouseY - 35;
  }
}

void CursorObject::Die() {
  mApp->RemoveReanimation(mReanimCursorID);
}

void CursorObject::Draw(Graphics *g) {
  switch (mCursorType) {
  case CursorType::CURSOR_TYPE_SHOVEL:
    g->DrawImage(IMAGE_SHOVEL, 10, -30);
    break;

  case CursorType::CURSOR_TYPE_WATERING_CAN:
    if (mApp->mPlayerInfo->mPurchases[static_cast<int>(StoreItem::STORE_ITEM_GOLD_WATERINGCAN)] != 0) {
      g->DrawImage(IMAGE_ZEN_GOLDTOOLRETICLE, -62, -37);
      g->DrawImage(IMAGE_WATERINGCANGOLD, -3, 12);
    } else {
      g->DrawImage(IMAGE_WATERINGCAN, -3, 12);
    }
    break;

  case CursorType::CURSOR_TYPE_FERTILIZER:
    g->DrawImage(IMAGE_FERTILIZER, -15, 0);
    break;

  case CursorType::CURSOR_TYPE_BUG_SPRAY:
    g->DrawImage(IMAGE_BUG_SPRAY, -9, -1);
    break;

  case CursorType::CURSOR_TYPE_PHONOGRAPH:
    g->DrawImage(IMAGE_PHONOGRAPH, -17, 10);
    break;

  case CursorType::CURSOR_TYPE_CHOCOLATE:
    g->DrawImage(IMAGE_CHOCOLATE, -2, -8);
    break;

  case CursorType::CURSOR_TYPE_GLOVE:
    g->DrawImage(IMAGE_ZEN_GARDENGLOVE, -17, 15);
    break;

  case CursorType::CURSOR_TYPE_MONEY_SIGN:
    g->DrawImage(IMAGE_ZEN_MONEYSIGN, -17, -10);
    break;

  case CursorType::CURSOR_TYPE_TREE_FOOD:
    g->DrawImage(IMAGE_TREEFOOD, -15, 0);
    break;

  case CursorType::CURSOR_TYPE_WHEELBARROW:
    DrawWheelbarrow(g);
    break;

  case CursorType::CURSOR_TYPE_PLANT_FROM_GLOVE: {
    Plant const *aPlant = mBoard->mPlants.TryGet(static_cast<PlantID>(static_cast<unsigned int>(mGlovePlantID)));
    DrawPottedPlant(g, aPlant ? mApp->mZenGarden->PottedPlantFromIndex(aPlant->mPottedPlantIndex) : nullptr);
    break;
  }

  case CursorType::CURSOR_TYPE_PLANT_FROM_WHEEL_BARROW:
    DrawPottedPlant(g, mApp->mZenGarden->GetPottedPlantInWheelbarrow());
    break;

  case CursorType::CURSOR_TYPE_PLANT_FROM_BANK:
  case CursorType::CURSOR_TYPE_PLANT_FROM_USABLE_COIN:
  case CursorType::CURSOR_TYPE_PLANT_FROM_DUPLICATOR:
    DrawSeed(g);
    break;

  case CursorType::CURSOR_TYPE_HAMMER: {
    Reanimation *aHammerReanim = mApp->ReanimationTryToGet(mReanimCursorID);
    if (aHammerReanim) {
      aHammerReanim->Draw(g);
    }
    break;
  }

  case CursorType::CURSOR_TYPE_COBCANNON_TARGET: {
    HitResult aHitResult;
    mBoard->mHitTest.MouseHitTest(mBoard->mTools.mPrevMouseX, mBoard->mTools.mPrevMouseY, &aHitResult);
    if (aHitResult.mObjectType == GameObjectType::OBJECT_TYPE_NONE && mBoard->mTools.mPrevMouseY >= 80) {
      g->DrawImageCel(IMAGE_COBCANNON_TARGET, -11, 7, 0);
    }

    break;
  }
  default:
    break;
  }
}

void CursorObject::DrawWheelbarrow(Graphics *g) {
  PottedPlant *aPottedPlant = mApp->mZenGarden->GetPottedPlantInWheelbarrow();
  if (aPottedPlant == nullptr) {
    g->DrawImage(IMAGE_ZEN_WHEELBARROW, -20, -30);
    return;
  }

  g->DrawImage(IMAGE_ZEN_WHEELBARROW, -20, -23);
  if (aPottedPlant->mPlantAge == PottedPlantAge::PLANTAGE_SMALL) {
    mApp->mZenGarden->DrawPottedPlant(g, 10.0f, -35.0f, aPottedPlant, 0.6f, true);
  } else if (aPottedPlant->mPlantAge == PottedPlantAge::PLANTAGE_MEDIUM) {
    mApp->mZenGarden->DrawPottedPlant(g, 15.0f, -25.0f, aPottedPlant, 0.5f, true);
  } else {
    mApp->mZenGarden->DrawPottedPlant(g, 21.0f, -15.0f, aPottedPlant, 0.4f, true);
  }
}

void CursorObject::DrawPottedPlant(Graphics *g, PottedPlant *thePottedPlant) {
  if (thePottedPlant == nullptr) {
    return;
  }

  if (mBoard->mScenery.mBackground == BackgroundType::BACKGROUND_MUSHROOM_GARDEN ||
      mBoard->mScenery.mBackground == BackgroundType::BACKGROUND_ZOMBIQUARIUM) {
    mApp->mZenGarden->DrawPottedPlant(g, -10.0f, -10.0f, thePottedPlant, 1.0f, false);
  } else {
    mApp->mZenGarden->DrawPottedPlant(g, -22.0f, -38.0f, thePottedPlant, 1.0f, true);
  }
}

void CursorObject::DrawSeed(Graphics *g) {
  float aOffsetX = -10.0f;
  float aOffsetY = PlantDrawHeightOffset(mBoard, nullptr, mType, -1, -1) - 10.0f;
  if (Plant::IsFlying(mType) || mType == SeedType::Of<Plants::GraveBuster>()) {
    aOffsetY += 30.0f;
  }
  aOffsetY -= 15.0f;
  if (mApp->IsIZombieLevel()) {
    aOffsetX -= 55.0f;
    aOffsetY -= 70.0f;
  }

  Plant::DrawSeedType(g, mType, mImitaterType, DrawVariation::VARIATION_NORMAL, aOffsetX, aOffsetY);
}

CursorPreview::CursorPreview() {
  mX = 0;
  mY = 0;
  mVisible = false;
  mWidth = 80;
  mHeight = 80;
}

void CursorPreview::Update() {
  if (mApp->mGameScene != GameScenes::SCENE_PLAYING && !mBoard->mCutScene->IsInShovelTutorial()) {
    mVisible = false;
    return;
  }

  SeedType const aSeedType = mBoard->mTools.GetSeedTypeInCursor();
  int const aMouseX = mApp->mWidgetManager->mLastMouseX;
  int const aMouseY = mApp->mWidgetManager->mLastMouseY;
  mGridX = mBoard->mGrid.PlantingPixelToGridX(aMouseX, aMouseY, aSeedType);
  mGridY = mBoard->mGrid.PlantingPixelToGridY(aMouseX, aMouseY, aSeedType);
  if (mGridX >= 0 && mGridX < MAX_GRID_SIZE_X && mGridY >= 0 && mGridY < MAX_GRID_SIZE_Y) {
    bool const aHasPlant = mBoard->mTools.IsPlantInCursor() ||
                           (mBoard->mTools.mCursorObject->mCursorType == CursorType::CURSOR_TYPE_WHEELBARROW &&
                            mApp->mZenGarden->GetPottedPlantInWheelbarrow() != nullptr);
    if (aHasPlant && mBoard->mGrid.CanPlantAt(mGridX, mGridY, aSeedType) == PlantingReason::PLANTING_OK) {
      mX = mBoard->mGrid.GridToPixelX(mGridX, mGridY);
      mY = mBoard->mGrid.GridToPixelY(mGridX, mGridY);
      mVisible = true;
      return;
    }
  }

  mVisible = false;
}

void CursorPreview::Draw(Graphics *g) {
  SeedType const aSeedType = mBoard->mTools.GetSeedTypeInCursor();
  if (aSeedType == SeedType()) {
    return;
  }

  g->SetColorizeImages(true);
  g->SetColor(Color(255, 255, 255, 100));

  PottedPlant *aPottedPlant = nullptr;
  if (mBoard->mTools.mCursorObject->mCursorType == CursorType::CURSOR_TYPE_WHEELBARROW ||
      mBoard->mTools.mCursorObject->mCursorType == CursorType::CURSOR_TYPE_PLANT_FROM_WHEEL_BARROW) {
    aPottedPlant = mApp->mZenGarden->GetPottedPlantInWheelbarrow();
  } else if (mBoard->mTools.mCursorObject->mCursorType == CursorType::CURSOR_TYPE_PLANT_FROM_GLOVE) {
    Plant const *aGlovePlant = mBoard->mPlants.TryGet(static_cast<PlantID>(static_cast<unsigned int>(mBoard->mTools.mCursorObject->mGlovePlantID)));
    if (aGlovePlant) {
      aPottedPlant = mApp->mZenGarden->PottedPlantFromIndex(aGlovePlant->mPottedPlantIndex);
    }
  }

  if (aPottedPlant) {
    bool aDrawPot = true;
    if (mBoard->mScenery.mBackground == BackgroundType::BACKGROUND_MUSHROOM_GARDEN ||
        mBoard->mScenery.mBackground == BackgroundType::BACKGROUND_ZOMBIQUARIUM) {
      aDrawPot = false;
    }
    mApp->mZenGarden->DrawPottedPlant(g, 0.0f, 0.0f, aPottedPlant, 1.0f, aDrawPot);
  } else {
    float aOffsetX = 0.0f;
    float aOffsetY = 0.0f;
    if (mApp->IsIZombieLevel()) {
      float aHeight = PlantDrawHeightOffset(mBoard, nullptr, aSeedType, mGridX, mGridY);
      if (aSeedType == SeedType::Of<Packets::ZombiePacket<Zombies::Gargantuar>>()) {
        aHeight -= 30.0f;
      }

      aOffsetY = aHeight - 78.0f;
      aOffsetX = -49.0f;
    } else {
      aOffsetY = PlantDrawHeightOffset(mBoard, nullptr, aSeedType, mGridX, mGridY);
      aOffsetX = 0.0f;
    }

    Plant::DrawSeedType(g,
                        mBoard->mTools.mCursorObject->mType,
                        mBoard->mTools.mCursorObject->mImitaterType,
                        DrawVariation::VARIATION_NORMAL,
                        aOffsetX,
                        aOffsetY);
  }

  if (mApp->HasTrait(GameModeTraits::PLANT_WHOLE_COLUMNS)) {
    for (int y = 0; y < MAX_GRID_SIZE_Y; y++) {
      if (y != mGridY && mBoard->mGrid.CanPlantAt(mGridX, y, aSeedType) == PlantingReason::PLANTING_OK) {
        float const aOffsetY = 85.0f * (y - mGridY) + PlantDrawHeightOffset(mBoard, nullptr, aSeedType, mGridX, y);
        Plant::DrawSeedType(g,
                            mBoard->mTools.mCursorObject->mType,
                            mBoard->mTools.mCursorObject->mImitaterType,
                            DrawVariation::VARIATION_NORMAL,
                            0.0f,
                            aOffsetY);
      }
    }
  }

  g->SetColorizeImages(false);
}
