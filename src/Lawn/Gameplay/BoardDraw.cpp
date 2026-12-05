#include <algorithm>
#include <array>
#include <span>

#include "Common/ConstEnums.hpp"
#include "Common/Resources.hpp"
#include "Gameplay/Board.hpp"
#include "Gameplay/BoardIce.hpp"
#include "Gameplay/Challenge.hpp"
#include "Gameplay/CursorObject.hpp"
#include "Gameplay/Cutscene.hpp"
#include "Gameplay/GameModes.hpp"
#include "Gameplay/LawnGridSize.hpp"
#include "Gameplay/MessageWidget.hpp"
#include "Gameplay/ToolTipWidget.hpp"
#include "Gameplay/ZenGarden.hpp"
#include "LawnApp.hpp"
#include "Objects/GameObject.hpp"
#include "Objects/LawnMower.hpp"
#include "Objects/Plant.hpp"
#include "Objects/Plants/AllPlants.hpp"
#include "Objects/Projectile.hpp"
#include "Objects/SeedPacket.hpp"
#include "Objects/ZombieRenderer.hpp"
#include "Objects/Zombies/AllZombies.hpp"
#include "SexyAppFramework/Color.hpp"
#include "SexyAppFramework/Dialog.hpp"
#include "SexyAppFramework/Graphics.hpp"
#include "SexyAppFramework/WidgetManager.hpp"
#include "TodLib/Reanimator.hpp"
#include "TodLib/TodCommon.hpp"
#include "TodLib/TodDebug.hpp"
#include "TodLib/TodParticle.hpp"
#include "Widget/AlmanacDialog.hpp"
#include "Widget/GameButton.hpp"
#include "Widget/StoreScreen.hpp"

using namespace Sexy;

int Board::MakeRenderOrder(RenderLayer theRenderLayer, int theRow, int theLayerOffset) {
  return theRow * static_cast<int>(RenderLayer::RENDER_LAYER_ROW_OFFSET) + static_cast<int>(theRenderLayer) + theLayerOffset;
}

int Board::GetHouseCameraX() const {
  return -mScenery.GetBackdropX() - mApp->mSideWidth;
}

int Board::GetStreetCameraX() const {
  return mApp->mWidth + mApp->mSideWidth - mScenery.GetBackdropRight();
}

void Board::UpdateLayers() {
  if (mWidgetManager) {
    mWidgetManager->MarkAllDirty();

    for (const auto &aDialog : mApp->mDialogList) {
      mWidgetManager->BringToFront(aDialog.get());
      aDialog->MarkDirty();
    }
  }
}

class RenderItem {
public:
  RenderObjectType mRenderObjectType;
  int mZPos;
  union {
    GameObject *mGameObject;
    Plant *mPlant;
    Zombie *mZombie;
    Coin *mCoin;
    Projectile *mProjectile;
    CursorPreview *mCursorPreview;
    TodParticleSystem *mParticleSytem;
    Reanimation *mReanimation;
    GridItem *mGridItem;
    LawnMower *mMower;
    BossPart mBossPart;
    int mBoardGridY;
  };
};

namespace {
constexpr int MAX_RENDER_ITEMS = 2048;

} // namespace

// Everything the board draws in one frame, to be drawn from the lowest to the highest z position.
class RenderList {
public:
  Zombies::Boss *mBossZombie = nullptr;

  void Add(RenderObjectType theType, int theZPos, void *theObject = nullptr) {
    if (RenderItem *anItem = AddItem(theType, theZPos)) {
      anItem->mGameObject = static_cast<GameObject *>(theObject);
    }
  }

  void AddGameObject(RenderObjectType theType, GameObject *theGameObject) {
    Add(theType, theGameObject->mRenderOrder, theGameObject);
  }

  void AddBossPart(int theZPos, BossPart thePart) {
    if (RenderItem *anItem = AddItem(RenderObjectType::RENDER_ITEM_BOSS_PART, theZPos)) {
      anItem->mGameObject = nullptr;
      anItem->mBossPart = thePart;
    }
  }

  // Adds something that belongs to a row and is no object.
  void AddRow(RenderObjectType theType, int theZPos, int theGridY) {
    if (RenderItem *anItem = AddItem(theType, theZPos)) {
      anItem->mGameObject = nullptr;
      anItem->mBoardGridY = theGridY;
    }
  }

  void Sort() {
    std::ranges::stable_sort(mItems.begin(), mItems.begin() + mCount, {}, &RenderItem::mZPos);
  }

  std::span<const RenderItem> Items() const {
    return std::span(mItems).first(mCount);
  }

private:
  std::array<RenderItem, MAX_RENDER_ITEMS> mItems{};
  int mCount = 0;

  RenderItem *AddItem(RenderObjectType theType, int theZPos) {
    TOD_ASSERT(mCount < MAX_RENDER_ITEMS);
    if (mCount >= MAX_RENDER_ITEMS) {
      return nullptr;
    }

    RenderItem &anItem = mItems[mCount++];
    anItem.mRenderObjectType = theType;
    anItem.mZPos = theZPos;
    return &anItem;
  }
};

void Board::AddBossRenderItems(RenderList &theList, Zombies::Boss *theBossZombie) const {
  int aBackLegRow = 1;
  int aFrontLegRow = 3;
  int aBackArmRow = 4;
  if (theBossZombie->IsDeadOrDying()) {
    aBackArmRow = 1;
  } else if (theBossZombie->mZombiePhase == ZombiePhase::PHASE_BOSS_STOMPING) {
    Reanimation const *aBossReanim = mApp->ReanimationTryToGet(theBossZombie->mBodyReanimID);
    if (aBossReanim && aBossReanim->mAnimTime > 0.25f && aBossReanim->mAnimTime < 0.75f) {
      if (theBossZombie->mTargetRow == 1) {
        aBackLegRow = 2;
      } else if (theBossZombie->mTargetRow == 3) {
        aFrontLegRow = 4;
      }
    }
  }

  theList.AddBossPart(MakeRenderOrder(RenderLayer::RENDER_LAYER_BOSS, aBackLegRow, 2), BossPart::BOSS_PART_BACK_LEG);
  theList.AddBossPart(MakeRenderOrder(RenderLayer::RENDER_LAYER_BOSS, aFrontLegRow, 2), BossPart::BOSS_PART_FRONT_LEG);
  theList.AddBossPart(MakeRenderOrder(RenderLayer::RENDER_LAYER_BOSS, 4, 2), BossPart::BOSS_PART_MAIN);
  theList.AddBossPart(MakeRenderOrder(RenderLayer::RENDER_LAYER_BOSS, aBackArmRow, 3), BossPart::BOSS_PART_BACK_ARM);

  Reanimation const *aBallReanim = mApp->ReanimationTryToGet(theBossZombie->mFireballReanimID);
  if (aBallReanim) {
    theList.AddBossPart(aBallReanim->mRenderOrder, BossPart::BOSS_PART_FIREBALL);
  }
}

void Board::DrawGameObjects(Graphics *g) {
  RenderList aRenderList;
  AddPlantRenderItems(aRenderList);
  for (Coin *aCoin : Coins()) {
    aRenderList.AddGameObject(RenderObjectType::RENDER_ITEM_COIN, aCoin);
  }
  AddZombieRenderItems(aRenderList);
  AddObjectRenderItems(aRenderList);
  AddUIRenderItems(aRenderList);
  aRenderList.AddGameObject(RenderObjectType::RENDER_ITEM_CURSOR_PREVIEW, mTools.mCursorPreview.get());

  aRenderList.Sort();
  for (const RenderItem &aRenderItem : aRenderList.Items()) {
    DrawRenderItem(g, aRenderItem, aRenderList.mBossZombie);
  }
}

void Board::AddPlantRenderItems(RenderList &theList) {
  for (Plant *aPlant : Plants()) {
    if (aPlant->mOnBungeeState != PlantOnBungeeState::NOT_ON_BUNGEE) {
      continue;
    }

    theList.AddGameObject(RenderObjectType::RENDER_ITEM_PLANT, aPlant);

    if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_ZEN_GARDEN && aPlant->mPottedPlantIndex != -1) {
      theList.Add(RenderObjectType::RENDER_ITEM_PLANT_OVERLAY,
                  MakeRenderOrder(RenderLayer::RENDER_LAYER_PARTICLE, 0, aPlant->mY), aPlant);
    }

    const auto *aMagnet = aPlant->As<Plants::Magnet>();
    if (aMagnet && aMagnet->DrawsItemsOnTop()) {
      theList.Add(RenderObjectType::RENDER_ITEM_PLANT_MAGNET_ITEMS,
                  MakeRenderOrder(RenderLayer::RENDER_LAYER_TOP, 0, -1), aPlant);
    }
  }
}

void Board::AddZombieRenderItems(RenderList &theList) {
  for (Zombie *aZombie : Zombies()) {
    if (auto *aBoss = aZombie->As<Zombies::Boss>()) {
      theList.mBossZombie = aBoss;
      AddBossRenderItems(theList, aBoss);
      continue;
    }

    theList.AddGameObject(RenderObjectType::RENDER_ITEM_ZOMBIE, aZombie);

    if (ZombieRenderer::HasShadow(*aZombie)) {
      theList.Add(RenderObjectType::RENDER_ITEM_ZOMBIE_SHADOW,
                  MakeRenderOrder(RenderLayer::RENDER_LAYER_GROUND, aZombie->mRow, 3), aZombie);
    }

    if (aZombie->Is<Zombies::Bungee>()) {
      theList.Add(RenderObjectType::RENDER_ITEM_ZOMBIE_BUNGEE_TARGET,
                  MakeRenderOrder(RenderLayer::RENDER_LAYER_PROJECTILE, aZombie->mRow, 1), aZombie);
    }
  }
}

// Adds projectiles, mowers, effects, grid items and ice.
void Board::AddObjectRenderItems(RenderList &theList) {
  for (Projectile *aProjectile : Projectiles()) {
    theList.AddGameObject(RenderObjectType::RENDER_ITEM_PROJECTILE, aProjectile);
    theList.Add(RenderObjectType::RENDER_ITEM_PROJECTILE_SHADOW,
                MakeRenderOrder(RenderLayer::RENDER_LAYER_GROUND, aProjectile->mRow, 3), aProjectile);
  }
  for (LawnMower *aLawnMower : LawnMowers()) {
    theList.Add(RenderObjectType::RENDER_ITEM_MOWER, aLawnMower->mRenderOrder, aLawnMower);
  }
  for (TodParticleSystem *aParticle : Particles()) {
    if (!aParticle->mIsAttachment) {
      theList.Add(RenderObjectType::RENDER_ITEM_PARTICLE, aParticle->mRenderOrder, aParticle);
    }
  }
  for (Reanimation *aReanimation : Reanimations()) {
    if (!aReanimation->mIsAttachment) {
      theList.Add(RenderObjectType::RENDER_ITEM_REANIMATION, aReanimation->mRenderOrder, aReanimation);
    }
  }
  for (GridItem *aGridItem : GridItems()) {
    theList.Add(RenderObjectType::RENDER_ITEM_GRID_ITEM, aGridItem->mRenderOrder, aGridItem);

    if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_ZEN_GARDEN &&
        aGridItem->mGridItemType == GridItemType::GRIDITEM_STINKY) {
      theList.Add(RenderObjectType::RENDER_ITEM_GRID_ITEM_OVERLAY,
                  MakeRenderOrder(RenderLayer::RENDER_LAYER_PARTICLE, 0, static_cast<int>(aGridItem->mPosY - 30.0f)), aGridItem);
    }
  }
  for (int i = 0; i < MAX_GRID_SIZE_Y; i++) {
    if (mIce.mIceTimer[i] != 0) {
      theList.AddRow(RenderObjectType::RENDER_ITEM_ICE, BoardIce::GetIceZPos(i), i);
    }
  }
}

int Board::GetBottomUIZPos() const {
  bool const aIsPlaying =
      mApp->mGameScene == GameScenes::SCENE_PLAYING || mApp->mGameScene == GameScenes::SCENE_ZOMBIES_WON;
  if (mTimeStopCounter <= 0 &&
      (aIsPlaying || mCutScene->IsAfterSeedChooser() || mCutScene->IsInShovelTutorial() ||
       mTutorial.mHelpIndex == AdviceType::ADVICE_CLICK_TO_CONTINUE)) {
    return MakeRenderOrder(RenderLayer::RENDER_LAYER_UI_BOTTOM, 0, 1);
  }
  return MakeRenderOrder(RenderLayer::RENDER_LAYER_ABOVE_UI, 0, 0);
}

// Adds the backdrop, the user interface and what covers the whole lawn.
void Board::AddUIRenderItems(RenderList &theList) {
  theList.Add(RenderObjectType::RENDER_ITEM_BACKDROP, MakeRenderOrder(RenderLayer::RENDER_LAYER_BACKDROP, 0, 0));
  theList.Add(RenderObjectType::RENDER_ITEM_BOTTOM_UI, GetBottomUIZPos());
  theList.Add(RenderObjectType::RENDER_ITEM_COIN_BANK, MakeRenderOrder(RenderLayer::RENDER_LAYER_COIN_BANK, 0, 0));
  theList.Add(RenderObjectType::RENDER_ITEM_TOP_UI, MakeRenderOrder(RenderLayer::RENDER_LAYER_UI_TOP, 0, 0));
  theList.Add(RenderObjectType::RENDER_ITEM_SCREEN_FADE,
              MakeRenderOrder(RenderLayer::RENDER_LAYER_SCREEN_FADE, 0, 0));

  if (mApp->mGameScene == GameScenes::SCENE_ZOMBIES_WON) {
    theList.Add(RenderObjectType::RENDER_ITEM_DOOR_MASK,
                mScenery.StageHasRoof() ? MakeRenderOrder(RenderLayer::RENDER_LAYER_GRAVE_STONE, 0, 4)
                                        : MakeRenderOrder(RenderLayer::RENDER_LAYER_GRAVE_STONE, 3, 2));
  }
  if (mScenery.StageHasRoof() && !mApp->IsFinalBossLevel()) // it would hide Zomboss
  {
    theList.Add(RenderObjectType::RENDER_ITEM_POLE, MakeRenderOrder(RenderLayer::RENDER_LAYER_TOP, 0, 1));
  }
  const int aBushCount = static_cast<int>(mScenery.GetBushImages().size());
  if (aBushCount > 0) {
    theList.Add(RenderObjectType::RENDER_ITEM_BUSH_BASE, MakeRenderOrder(RenderLayer::RENDER_LAYER_LAWN, 0, 1));
  }
  for (int i = 0; i < aBushCount; i++) {
    theList.AddRow(RenderObjectType::RENDER_ITEM_BUSH, MakeRenderOrder(RenderLayer::RENDER_LAYER_LAWN, i + 1, 999), i);
  }
  if (mScenery.StageHasFog()) {
    theList.Add(RenderObjectType::RENDER_ITEM_FOG, MakeRenderOrder(RenderLayer::RENDER_LAYER_FOG, 0, 0));
  }
  if (mApp->HasTrait(GameModeTraits::RAIN)) {
    theList.Add(RenderObjectType::RENDER_ITEM_STORM, MakeRenderOrder(RenderLayer::RENDER_LAYER_FOG, 0, 3));
  }
}

namespace {
// Calls theDraw with g translated to the object, unless the object is invisible.
template <typename TDraw>
void DrawAtObject(Graphics *g, GameObject *theObject, TDraw theDraw) {
  if (theObject->BeginDraw(g)) {
    theDraw();
    theObject->EndDraw(g);
  }
}
} // namespace

void Board::DrawRenderItem(Graphics *g, const RenderItem &theItem, Zombies::Boss *theBossZombie) {
  switch (theItem.mRenderObjectType) {
  case RenderObjectType::RENDER_ITEM_PLANT:
    DrawAtObject(g, theItem.mPlant, [&] { theItem.mPlant->Draw(g); });
    break;
  case RenderObjectType::RENDER_ITEM_PLANT_OVERLAY:
    DrawAtObject(g, theItem.mPlant, [&] { mApp->mZenGarden->DrawPlantOverlay(g, theItem.mPlant); });
    break;
  case RenderObjectType::RENDER_ITEM_PLANT_MAGNET_ITEMS:
    DrawAtObject(g, theItem.mPlant, [&] { static_cast<Plants::Magnet *>(theItem.mPlant)->DrawMagnetItems(g); });
    break;
  case RenderObjectType::RENDER_ITEM_MOWER:
    theItem.mMower->Draw(g);
    break;
  case RenderObjectType::RENDER_ITEM_ZOMBIE:
    DrawAtObject(g, theItem.mZombie, [&] { theItem.mZombie->mRenderer.Draw(*theItem.mZombie, g); });
    break;
  case RenderObjectType::RENDER_ITEM_ZOMBIE_SHADOW:
    DrawAtObject(g, theItem.mZombie, [&] { ZombieRenderer::DrawShadow(*theItem.mZombie, g); });
    break;
  case RenderObjectType::RENDER_ITEM_ZOMBIE_BUNGEE_TARGET:
    static_cast<Zombies::Bungee *>(theItem.mZombie)->DrawTarget(g);
    break;
  case RenderObjectType::RENDER_ITEM_BOSS_PART:
    if (theBossZombie) {
      DrawAtObject(g, theBossZombie, [&] { theBossZombie->DrawPart(g, theItem.mBossPart); });
    }
    break;
  case RenderObjectType::RENDER_ITEM_COIN:
    DrawAtObject(g, theItem.mCoin, [&] { theItem.mCoin->Draw(g); });
    break;
  case RenderObjectType::RENDER_ITEM_PROJECTILE:
    DrawAtObject(g, theItem.mProjectile, [&] { theItem.mProjectile->Draw(g); });
    break;
  case RenderObjectType::RENDER_ITEM_PROJECTILE_SHADOW:
    DrawAtObject(g, theItem.mProjectile, [&] { theItem.mProjectile->DrawShadow(g); });
    break;
  case RenderObjectType::RENDER_ITEM_CURSOR_PREVIEW:
    DrawAtObject(g, theItem.mCursorPreview, [&] { theItem.mCursorPreview->Draw(g); });
    break;
  case RenderObjectType::RENDER_ITEM_GRID_ITEM:
    theItem.mGridItem->DrawGridItem(g);
    break;
  case RenderObjectType::RENDER_ITEM_GRID_ITEM_OVERLAY:
    theItem.mGridItem->DrawGridItemOverlay(g);
    break;
  case RenderObjectType::RENDER_ITEM_ICE:
    mIce.DrawIce(g, theItem.mBoardGridY);
    break;
  case RenderObjectType::RENDER_ITEM_PARTICLE:
    theItem.mParticleSytem->Draw(g);
    break;
  case RenderObjectType::RENDER_ITEM_REANIMATION:
    theItem.mReanimation->Draw(g);
    break;
  case RenderObjectType::RENDER_ITEM_COIN_BANK:
    mBank.DrawUICoinBank(g);
    break;
  case RenderObjectType::RENDER_ITEM_BACKDROP:
    mScenery.DrawBackdrop(g);
    break;
  case RenderObjectType::RENDER_ITEM_BUSH_BASE:
    mScenery.DrawBushBase(g);
    break;
  case RenderObjectType::RENDER_ITEM_BUSH:
    mScenery.DrawBush(g, theItem.mBoardGridY);
    break;
  case RenderObjectType::RENDER_ITEM_POLE:
    mScenery.DrawPole(g);
    break;
  case RenderObjectType::RENDER_ITEM_DOOR_MASK:
    mScenery.DrawHouseDoorTop(g);
    break;
  case RenderObjectType::RENDER_ITEM_BOTTOM_UI:
    DrawUIBottom(g);
    break;
  case RenderObjectType::RENDER_ITEM_TOP_UI:
    DrawUITop(g);
    break;
  case RenderObjectType::RENDER_ITEM_FOG:
    mFog.DrawFog(g);
    break;
  case RenderObjectType::RENDER_ITEM_STORM:
    mChallenge->mWeather.Draw(g);
    break;
  case RenderObjectType::RENDER_ITEM_SCREEN_FADE:
    mCompletion.DrawFadeOut(g);
    break;
  default:
    TOD_ASSERT(false);
    break;
  }
}

void Board::DrawTopRightUI(Graphics *g) const {
  if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_ZEN_GARDEN) {
    if (mChallenge->mChallengeState == ChallengeState::STATECHALLENGE_ZEN_FADING) {
      mMenuButton->mY =
          TodAnimateCurve(50, 0, mChallenge->mChallengeStateCounter, -10, -50, TodCurves::CURVE_EASE_IN_OUT);
      mStoreButton->mX =
          TodAnimateCurve(50, 0, mChallenge->mChallengeStateCounter, 678 + mApp->mSideWidth, mApp->mWidth + mApp->mSideWidth, TodCurves::CURVE_EASE_IN_OUT);
    } else {
      mMenuButton->mY = -10;
      mStoreButton->mX = 678 + mApp->mSideWidth;
    }
  }

  if (mTutorial.mTutorialState == TutorialState::TUTORIAL_ZEN_GARDEN_COMPLETED) {
    g->SetColorizeImages(true);
    g->SetColor(GetFlashingColor(mMainCounter, 75));
  }
  mMenuButton->Draw(g);
  g->SetColorizeImages(false);

  if (mSpeedButton && !mSpeedButton->mBtnNoDraw) {
    mSpeedButton->Draw(g);
    // Tinted like the stone buttons' green inset label font
    bool const aBright = mApp->mSpeedUp || mSpeedButton->IsMouseOver();
    int const aPressOffset = mSpeedButton->IsButtonDown() != mApp->mSpeedUp ? 1 : 0;
    g->SetColorizeImages(true);
    g->SetColor(aBright ? Color(1, 233, 1) : Color(0, 196, 0));
    g->DrawImage(IMAGE_SPEEDUP,
                 mSpeedButton->mX + (mSpeedButton->mWidth - IMAGE_SPEEDUP->mWidth) / 2 + aPressOffset,
                 mSpeedButton->mY + (mSpeedButton->mHeight - IMAGE_SPEEDUP->mHeight) / 2 - 2 + aPressOffset);
    g->SetColorizeImages(false);
  }

  if (mStoreButton && mApp->mGameMode != GameMode::GAMEMODE_CHALLENGE_LAST_STAND) {
    if (mTutorial.mTutorialState == TutorialState::TUTORIAL_ZEN_GARDEN_VISIT_STORE) {
      g->SetColorizeImages(true);
      g->SetColor(GetFlashingColor(mMainCounter, 75));
    }
    mStoreButton->Draw(g);
    g->SetColorizeImages(false);
  }
}

void Board::DrawUIBottom(Graphics *g) const {
  if (mApp->mGameScene != GameScenes::SCENE_ZOMBIES_WON) {
    if (mSeedBank->BeginDraw(g)) {
      mSeedBank->Draw(g);
      mSeedBank->EndDraw(g);
    }

    if (mTutorial.mAdvice->mMessageStyle == MessageStyle::MESSAGE_STYLE_SLOT_MACHINE) {
      mTutorial.mAdvice->Draw(g);
    }
  }

  mTools.DrawShovel(g);
  DrawTopRightUI(g);
}

bool Board::IsScaryPotterDaveTalking() const {
  return mApp->IsScaryPotterLevel() && mCompletion.mNextSurvivalStageCounter > 0 &&
         mApp->mCrazyDaveState != CrazyDaveState::CRAZY_DAVE_OFF;
}

void Board::DrawUITop(Graphics *g) {
  if (mTimeStopCounter > 0) {
    g->SetColor(Color(200, 200, 200, 210));
    g->FillRect(mApp->mScreenBounds);
  }

  if (mApp->mGameScene == GameScenes::SCENE_PLAYING || mApp->mGameMode == GameMode::GAMEMODE_TREE_OF_WISDOM) {
    Graphics aRightHud(*g);
    aRightHud.Translate(mApp->mSideWidth - mX, 0);
    mWaves.DrawProgressMeter(&aRightHud);
    mCompletion.DrawLevel(&aRightHud);
  }
  if (mStoreButton && mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_LAST_STAND) {
    mStoreButton->Draw(g);
  }

  if (mApp->mGameMode == GameMode::GAMEMODE_INTRO) {
    mCutScene->DrawIntro(g);
  }

  if (mApp->mGameScene == GameScenes::SCENE_LEVEL_INTRO || mApp->HasTrait(GameModeTraits::GARDEN) || IsScaryPotterDaveTalking()) {
    Graphics aScreenSpace(*g);
    aScreenSpace.mTransX -= mX;
    aScreenSpace.mTransY -= mY;
    mApp->DrawCrazyDave(&aScreenSpace);
  }

  if (mTutorial.mAdvice->mMessageStyle != MessageStyle::MESSAGE_STYLE_SLOT_MACHINE) {
    mTutorial.mAdvice->Draw(g);
  }

  if (mTimeStopCounter == 0 && mTools.mCursorObject->BeginDraw(g)) {
    mTools.mCursorObject->Draw(g);
    mTools.mCursorObject->EndDraw(g);
  }

  mTools.mToolTip->Draw(g);
  mDebug.DrawSelectedObjectRects(g);
  mDebug.DrawDebugText(g);
  mDebug.DrawDebugObjectRects(g);
}

void Board::Draw(Graphics *g) {
  if (mApp->GetDialog(StoreScreen::KEY) || mApp->GetDialog(AlmanacDialog::KEY)) {
    return;
  }

  mDebug.UpdateFPSStats();

  mDrawCount++;
  DrawGameObjects(g);
}
