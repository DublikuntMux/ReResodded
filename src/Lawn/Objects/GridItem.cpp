#include "Objects/GridItem.hpp"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <numbers>

#include "Common/ConstEnums.hpp"
#include "Common/Resources.hpp"
#include "Gameplay/Board.hpp"
#include "Gameplay/Challenge.hpp"
#include "Gameplay/CursorObject.hpp"
#include "Gameplay/LawnGridSize.hpp"
#include "Gameplay/MessageWidget.hpp"
#include "Gameplay/Minigames/ScaryPotter.hpp"
#include "Gameplay/ZenGarden.hpp"
#include "Graphics/ReanimationLawn.hpp"
#include "LawnApp.hpp"
#include "Objects/Plant.hpp"
#include "Objects/PlantType.hpp"
#include "Objects/Plants/AllPlants.hpp"
#include "Objects/SeedPacket.hpp"
#include "Objects/ZombieDefinition.hpp"
#include "SexyAppFramework/EnumUtils.hpp"
#include "SexyAppFramework/KeyCodes.hpp"
#include "SexyAppFramework/Rect.hpp"
#include "SexyAppFramework/SexyAppBase.hpp"
#include "SexyAppFramework/WidgetManager.hpp"
#include "TodLib/Reanimator.hpp"
#include "TodLib/TodCommon.hpp"
#include "TodLib/TodDebug.hpp"
#include "TodLib/TodFoley.hpp"
#include "TodLib/TodParticle.hpp"

using namespace Sexy;

namespace {
struct PortalVisuals {
  ReanimationType mReanim = ReanimationType::REANIM_PORTAL_CIRCLE;
  ParticleEffect mParticle = ParticleEffect::PARTICLE_PORTAL_CIRCLE;
  float mAppearX = 0.0f;
  float mAppearY = 0.0f;
  float mPulseX = 0.0f;
  float mPulseY = 0.0f;
};

constexpr PortalVisuals CIRCLE_PORTAL{};
constexpr PortalVisuals SQUARE_PORTAL{
    .mReanim = ReanimationType::REANIM_PORTAL_SQUARE,
    .mParticle = ParticleEffect::PARTICLE_PORTAL_SQUARE,
    .mAppearX = -4.0f,
    .mAppearY = 25.0f,
    .mPulseX = -8.0f,
    .mPulseY = 15.0f,
};

struct GridItemDefinition {
  void (GridItem::*mDraw)(Graphics *g) const = nullptr;
  void (GridItem::*mUpdate)() = nullptr;
  Image *const *mImage = nullptr;
  const PortalVisuals *mPortalVisuals = nullptr;
  bool mDrawsChocolatePrompt = false;
};

constexpr GridItemType NUM_GRID_ITEM_TYPES = static_cast<GridItemType>(static_cast<int>(GridItemType::GRIDITEM_IZOMBIE_BRAIN) + 1);

constexpr auto GRID_ITEM_DEFINITIONS = [] {
  EnumArray<GridItemDefinition, NUM_GRID_ITEM_TYPES> aDefinitions{};
  aDefinitions[GridItemType::GRIDITEM_GRAVESTONE] = {.mDraw = &GridItem::DrawGraveStone};
  aDefinitions[GridItemType::GRIDITEM_CRATER] = {.mDraw = &GridItem::DrawCrater};
  aDefinitions[GridItemType::GRIDITEM_LADDER] = {.mDraw = &GridItem::DrawLadder};
  aDefinitions[GridItemType::GRIDITEM_PORTAL_CIRCLE] = {.mUpdate = &GridItem::UpdatePortal, .mPortalVisuals = &CIRCLE_PORTAL};
  aDefinitions[GridItemType::GRIDITEM_PORTAL_SQUARE] = {.mUpdate = &GridItem::UpdatePortal, .mPortalVisuals = &SQUARE_PORTAL};
  aDefinitions[GridItemType::GRIDITEM_RAKE] = {.mUpdate = &GridItem::UpdateRake};
  aDefinitions[GridItemType::GRIDITEM_BRAIN] = {.mImage = &IMAGE_BRAIN};
  aDefinitions[GridItemType::GRIDITEM_SCARY_POT] = {.mDraw = &GridItem::DrawScaryPot, .mUpdate = &GridItem::UpdateScaryPot};
  // GRIDITEM_SQUIRREL isn't drawn, because GOTY doesn't have its image.
  aDefinitions[GridItemType::GRIDITEM_STINKY] = {.mDraw = &GridItem::DrawStinky, .mDrawsChocolatePrompt = true};
  aDefinitions[GridItemType::GRIDITEM_IZOMBIE_BRAIN] = {.mDraw = &GridItem::DrawIZombieBrain, .mUpdate = &GridItem::UpdateBrain};
  return aDefinitions;
}();

const GridItemDefinition &GetGridItemDefinition(GridItemType theType) {
  if (theType < GridItemType::GRIDITEM_NONE || theType >= NUM_GRID_ITEM_TYPES) {
    return GRID_ITEM_DEFINITIONS[GridItemType::GRIDITEM_NONE];
  }

  return GRID_ITEM_DEFINITIONS[theType];
}
} // namespace

GridItem::GridItem() : mApp(static_cast<LawnApp *>(gSexyAppBase)), mBoard(mApp->mBoard) {
}

void GridItem::GridItemDie() {
  mDead = true;

  Reanimation *aGridItemReanim = mApp->ReanimationTryToGet(mGridItemReanimID);
  if (aGridItemReanim) {
    aGridItemReanim->ReanimationDie();
    mGridItemReanimID = ReanimationID::REANIMATIONID_NULL;
  }

  TodParticleSystem *aGridItemParticle = mApp->ParticleTryToGet(mGridItemParticleID);
  if (aGridItemParticle) {
    aGridItemParticle->ParticleSystemDie();
  }
}

void GridItem::DrawGridItemOverlay(Graphics *g) const {
  if (GetGridItemDefinition(mGridItemType).mDrawsChocolatePrompt &&
      mBoard->mTools.mCursorObject->mCursorType == CursorType::CURSOR_TYPE_CHOCOLATE &&
      !mApp->mZenGarden->IsStinkyHighOnChocolate()) {
    g->DrawImage(IMAGE_PLANTSPEECHBUBBLE, static_cast<int>(mPosX + 50.0f), static_cast<int>(mPosY - 36.0f));
    TodDrawImageScaledF(g, IMAGE_CHOCOLATE, mPosX + 63.0f, mPosY - 28.0f, 0.44f, 0.44f);
  }
}

void GridItem::DrawGridItem(Graphics *g) {
  TOD_ASSERT(mGridItemType > GridItemType::GRIDITEM_NONE && mGridItemType < NUM_GRID_ITEM_TYPES);

  const auto &aDefinition = GetGridItemDefinition(mGridItemType);
  if (aDefinition.mDraw) {
    (this->*aDefinition.mDraw)(g);
  } else if (aDefinition.mImage) {
    g->DrawImageF(*aDefinition.mImage, mPosX, mPosY);
  }

  Reanimation *aGridItemReanim = mApp->ReanimationTryToGet(mGridItemReanimID);
  if (aGridItemReanim) {
    aGridItemReanim->Draw(g);
  }

  TodParticleSystem *aGridItemParticle = mApp->ParticleTryToGet(mGridItemParticleID);
  if (aGridItemParticle) {
    aGridItemParticle->Draw(g);
  }
}

void GridItem::DrawIZombieBrain(Graphics *g) const {
  if (mGridItemState == GridItemState::GRIDITEM_STATE_BRAIN_SQUISHED) {
    TodDrawImageScaledF(g, IMAGE_BRAIN, mPosX, mPosY + 20.0f, 1.0f, 0.25f);
    return;
  }

  if (mBoard->mTutorial.mAdvice->mDuration > 0 && mBoard->mTutorial.mHelpIndex == AdviceType::ADVICE_I_ZOMBIE_EAT_ALL_BRAINS) {
    Color const aFlashingColor = GetFlashingColor(mBoard->mMainCounter, 75);
    g->SetColorizeImages(true);
    g->SetColor(aFlashingColor);
  }

  g->DrawImageF(IMAGE_BRAIN, mPosX, mPosY);
  if (mTransparentCounter > 0) {
    g->SetDrawMode(Graphics::DRAWMODE_ADDITIVE);
    g->SetColorizeImages(true);
    g->SetColor(Color(255, 255, 255, ClampInt(mTransparentCounter * 3, 0, 255)));
    g->DrawImageF(IMAGE_BRAIN, mPosX, mPosY);
    g->SetDrawMode(Graphics::DRAWMODE_NORMAL);
    g->SetColorizeImages(false);
  }

  g->SetColorizeImages(false);
}

void GridItem::DrawGraveStone(Graphics *g) const {
  if (mGridItemCounter <= 0) {
    return;
  }
  if (mGridX < 0 || mGridX >= MAX_GRID_SIZE_X || mGridY < 0 || mGridY >= MAX_GRID_SIZE_Y) {
    return;
  }

  int const aHeightPosition = TodAnimateCurve(0, 100, mGridItemCounter, 1000, 0, TodCurves::CURVE_EASE_IN_OUT);
  int const aGridCelLook = mBoard->mGrid.mGridCelLook[mGridX][mGridY];
  int const aGridCelOffsetX = mBoard->mGrid.mGridCelOffset[mGridX][mGridY][0];
  int const aGridCelOffsetY = mBoard->mGrid.mGridCelOffset[mGridX][mGridY][1];
  int const aCelWidth = IMAGE_TOMBSTONES->GetCelWidth();
  int const aCelHeight = IMAGE_TOMBSTONES->GetCelHeight();
  int const aGraveCol = aGridCelLook % 5;
  int aGraveRow = 0;
  if (mGridY == 0) {
    aGraveRow = 1;
  } else if (mGridItemState == GridItemState::GRIDITEM_STATE_GRAVESTONE_SPECIAL) {
    aGraveRow = 0;
  } else {
    aGraveRow = 2 + aGridCelLook % 2;
  }

  int const aVisibleHeight = TodAnimateCurve(0, 1000, aHeightPosition, aCelHeight, 0, TodCurves::CURVE_EASE_IN_OUT);
  int const aExtraBottomClip = TodAnimateCurve(0, 50, aHeightPosition, 0, 14, TodCurves::CURVE_EASE_IN_OUT);
  int const aVisibleHeightDirt = TodAnimateCurve(500, 1000, aHeightPosition, aCelHeight, 0, TodCurves::CURVE_EASE_IN_OUT);
  int aExtraTopClip = 0;
  Plant const *aPlant = mBoard->mGrid.GetTopPlantAt(mGridX, mGridY, PlantPriority::TOPPLANT_ONLY_NORMAL_POSITION);
  if (aPlant && aPlant->mState == PlantState::STATE_GRAVEBUSTER_EATING) {
    aExtraTopClip = static_cast<int>(TodAnimateCurveFloat(400, 0, aPlant->mStateCountdown, 10.0f, 40.0f, TodCurves::CURVE_LINEAR));
  }

  Rect const aSrcRect(aCelWidth * aGraveCol, aCelHeight * aGraveRow + aExtraTopClip, aCelWidth,
                      aVisibleHeight - aExtraBottomClip - aExtraTopClip);
  Rect const aSrcRectDirt(aCelWidth * aGraveCol, aCelHeight * aGraveRow, aCelWidth, aVisibleHeightDirt);
  int const x = mBoard->mGrid.GridToPixelX(mGridX, mGridY) + aGridCelOffsetX - 4;
  int const y = mBoard->mGrid.GridToPixelY(mGridX, mGridY) + aCelHeight + aGridCelOffsetY - 9;
  g->DrawImage(IMAGE_TOMBSTONES, x, y - aVisibleHeight + aExtraTopClip, aSrcRect);
  g->DrawImage(IMAGE_TOMBSTONE_MOUNDS, x, y - aVisibleHeightDirt, aSrcRectDirt);
}

void GridItem::DrawStinky(Graphics *g) const {
  Reanimation *aStinkyReanim = mApp->ReanimationGet(mGridItemReanimID);
  float const aOriginalTime = aStinkyReanim->mAnimTime;
  for (int i = std::min(mMotionTrailCount, NUM_MOTION_TRAIL_FRAMES) - 1; i >= 0; i--) {
    if ((i % 2) != 0) {
      MotionTrailFrame const &aFrame = mMotionTrailFrames[i];
      float const aDiffX = aFrame.mPosX - mPosX;
      float const aDiffY = aFrame.mPosY - mPosY;

      int const anAlpha = TodAnimateCurve(0, 11, i, 64, 16, TodCurves::CURVE_LINEAR);
      g->SetColor(Color(255, 255, 255, anAlpha));
      g->SetColorizeImages(true);
      aStinkyReanim->mAnimTime = aFrame.mAnimTime;

      g->mTransX += aDiffX;
      g->mTransY += aDiffY;
      aStinkyReanim->Draw(g);

      g->SetColorizeImages(false);
      g->mTransX -= aDiffX;
      g->mTransY -= aDiffY;
    }
  }
  aStinkyReanim->mAnimTime = aOriginalTime;

  if (mGridItemType == GridItemType::GRIDITEM_STINKY && mHighlighted) {
    aStinkyReanim->mEnableExtraAdditiveDraw = true;
    aStinkyReanim->mExtraAdditiveColor = Color(255, 255, 255, 196);
  }
  aStinkyReanim->Draw(g);
  aStinkyReanim->mEnableExtraAdditiveDraw = false;
}

void GridItem::DrawCrater(Graphics *g) const {
  float aXPos = mBoard->mGrid.GridToPixelX(mGridX, mGridY) - 8.0f;
  float aYPos = mBoard->mGrid.GridToPixelY(mGridX, mGridY) + 40.0f;
  if (mGridItemCounter < 25) {
    int const anAlpha = TodAnimateCurve(25, 0, mGridItemCounter, 255, 0, TodCurves::CURVE_LINEAR);
    g->SetColor(Color(255, 255, 255, anAlpha));
    g->SetColorizeImages(true);
  }

  bool const aFading = mGridItemCounter < 9000;
  Image *aImage = IMAGE_CRATER;
  int aCelCol = 0;

  if (mBoard->mGrid.IsPoolSquare(mGridX, mGridY)) {
    if (mBoard->mScenery.StageIsNight()) {
      aImage = IMAGE_CRATER_WATER_NIGHT;
    } else {
      aImage = IMAGE_CRATER_WATER_DAY;
    }

    if (aFading) {
      aCelCol = 1;
    }

    float const aPos = mGridY * std::numbers::pi_v<float> + mGridX * std::numbers::pi_v<float> * 0.25f;
    float const aTime = mBoard->mMainCounter * std::numbers::pi_v<float> * 2.0f / 200.0f;
    aYPos += std::sin(aPos + aTime) * 2.0f;
  } else if (mBoard->mScenery.StageHasRoof()) {
    if (mGridX < 5) {
      aImage = IMAGE_CRATER_ROOF_LEFT;
      aXPos += 16.0f;
      aYPos += -16.0f;
    } else {
      aImage = IMAGE_CRATER_ROOF_CENTER;
      aXPos += 18.0f;
      aYPos += -9.0f;
    }

    if (aFading) {
      aCelCol = 1;
    }
  } else if (mBoard->mScenery.StageIsNight()) {
    aCelCol = 1;
    if (aFading) {
      aImage = IMAGE_CRATER_FADING;
    }
  } else if (aFading) {
    aImage = IMAGE_CRATER_FADING;
  }

  TodDrawImageCelF(g, aImage, aXPos, aYPos, aCelCol, 0);
  g->SetColorizeImages(false);
}

void GridItem::DrawScaryPot(Graphics *g) const {
  int const aImageCol = static_cast<int>(mGridItemState) - static_cast<int>(GridItemState::GRIDITEM_STATE_SCARY_POT_QUESTION);
  TOD_ASSERT(aImageCol >= 0 && aImageCol < 3);

  int const aXPos = mBoard->mGrid.GridToPixelX(mGridX, mGridY) - 5;
  int const aYPos = mBoard->mGrid.GridToPixelY(mGridX, mGridY) - 15;
  TodDrawImageCelCenterScaledF(g, IMAGE_PLANTSHADOW2, aXPos - 5.0f, aYPos + 72.0f, 0, 0, 1.3f, 1.3f);

  if (mTransparentCounter > 0) {
    g->DrawImageCel(IMAGE_SCARY_POT, aXPos, aYPos, aImageCol, 0);

    Graphics aInsideGraphics(*g);
    if (mScaryPotType == ScaryPotType::SCARYPOT_SEED) {
      aInsideGraphics.mScaleX = 0.7f;
      aInsideGraphics.mScaleY = 0.7f;
      DrawSeedPacket(&aInsideGraphics, aXPos + 23.0f, aYPos + 33.0f, mSeedType, SeedType(), 0.0f, 255,
                     false, false);
    } else if (mScaryPotType == ScaryPotType::SCARYPOT_ZOMBIE) {
      const auto aAppearance = mZombieType ? mZombieType->mPotAppearance : ZombiePotAppearance();
      aInsideGraphics.mScaleX = aAppearance.mScale;
      aInsideGraphics.mScaleY = aAppearance.mScale;
      mApp->mReanimatorCache->DrawCachedZombie(&aInsideGraphics, aXPos + aAppearance.mOffsetX, aYPos + aAppearance.mOffsetY, mZombieType);
    } else if (mScaryPotType == ScaryPotType::SCARYPOT_SUN) {
      int const aSuns = ScaryPotter::CountSunInPot(this);

      Reanimation aReanim;
      aReanim.ReanimationInitializeType(0.0f, 0.0f, ReanimationType::REANIM_SUN);
      aReanim.OverrideScale(0.5f, 0.5f);

      for (int i = 0; i < aSuns; i++) {
        float aOffsetX = 42.0f;
        float aOffsetY = 62.0f;
        switch (i) {
        case 1:
          aOffsetX += 3.0f;
          aOffsetY -= 20.0f;
          break;
        case 2:
          aOffsetX -= 6.0f;
          aOffsetY -= 10.0f;
          break;
        case 3:
          aOffsetX += 6.0f;
          aOffsetY -= 5.0f;
          break;
        case 4:
          aOffsetX += 5.0f;
          aOffsetY -= 15.0f;
          break;
        default:
          break;
        }

        aReanim.SetPosition(aXPos + aOffsetX, aYPos + aOffsetY);
        aReanim.Draw(g);
      }
    }

    int const aAlpha = TodAnimateCurve(0, 50, mTransparentCounter, 255, 58, TodCurves::CURVE_LINEAR);
    g->SetColorizeImages(true);
    g->SetColor(Color(255, 255, 255, aAlpha));
  }

  g->DrawImageCel(IMAGE_SCARY_POT, aXPos, aYPos, aImageCol, 1);
  if (mHighlighted) {
    g->SetDrawMode(Graphics::DRAWMODE_ADDITIVE);
    g->SetColorizeImages(true);
    if (mTransparentCounter == 0) {
      g->SetColor(Color(255, 255, 255, 196));
    }
    g->DrawImageCel(IMAGE_SCARY_POT, aXPos, aYPos, aImageCol, 1);
    g->SetDrawMode(Graphics::DRAWMODE_NORMAL);
  }

  g->SetColorizeImages(false);
}

void GridItem::DrawLadder(Graphics *g) const {
  int const aXPos = mBoard->mGrid.GridToPixelX(mGridX, mGridY);
  int const aYPos = mBoard->mGrid.GridToPixelY(mGridX, mGridY);
  TodDrawImageScaledF(g, IMAGE_REANIM_ZOMBIE_LADDER_5, aXPos + 25.0f, aYPos - 4.0f, 0.8f, 0.8f);
}

void GridItem::AddGraveStoneParticles() const {
  if (mGridX < 0 || mGridX >= MAX_GRID_SIZE_X || mGridY < 0 || mGridY >= MAX_GRID_SIZE_Y) {
    return;
  }

  int const aXOffset = mBoard->mGrid.mGridCelOffset[mGridX][mGridY][0];
  int const aYOffset = mBoard->mGrid.mGridCelOffset[mGridX][mGridY][1];
  int const aXPos = mBoard->mGrid.GridToPixelX(mGridX, mGridY) + 14 + aXOffset;
  int const aYPos = mBoard->mGrid.GridToPixelY(mGridX, mGridY) + 78 + aYOffset;
  mApp->AddTodParticle(aXPos, aYPos, mRenderOrder + 1, ParticleEffect::PARTICLE_GRAVE_STONE_RISE);
  mApp->PlayFoley(FoleyType::FOLEY_DIRT_RISE);
}

void GridItem::OpenPortal() {
  float aXPos = mGridX * 80.0f - 6.0f;
  float aYPos = mBoard->mGrid.GridToPixelY(0, mGridY) - 65.0f;
  Reanimation *aPortalReanim = mApp->ReanimationTryToGet(mGridItemReanimID);
  if (aPortalReanim == nullptr) {
    const auto *aVisuals = GetGridItemDefinition(mGridItemType).mPortalVisuals;
    const auto &aPortal = aVisuals ? *aVisuals : CIRCLE_PORTAL;
    aYPos += aPortal.mAppearY;
    aXPos += aPortal.mAppearX;
    aPortalReanim = mApp->AddReanimation(aXPos, aYPos, 0, aPortal.mReanim);
    aPortalReanim->mIsAttachment = true;
    mGridItemReanimID = mApp->ReanimationGetID(aPortalReanim);
  } else {
    aPortalReanim->SetPosition(aXPos, aYPos);
  }

  TodParticleSystem *aPortalParticle = mApp->ParticleTryToGet(mGridItemParticleID);
  if (aPortalParticle) {
    aPortalParticle->ParticleSystemDie();
    mGridItemParticleID = ParticleSystemID::PARTICLESYSTEMID_NULL;
  }

  aPortalReanim->PlayReanim("anim_appear", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 0, 12.0f);
  mApp->PlayFoley(FoleyType::FOLEY_PORTAL);
}

void GridItem::ClosePortal() {
  Reanimation *aPortalReanim = mApp->ReanimationTryToGet(mGridItemReanimID);
  if (aPortalReanim) {
    aPortalReanim->PlayReanim("anim_dissapear", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 0, 12.0f);
  }

  TodParticleSystem *aPortalParticle = mApp->ParticleTryToGet(mGridItemParticleID);
  if (aPortalParticle) {
    aPortalParticle->ParticleSystemDie();
    mGridItemParticleID = ParticleSystemID::PARTICLESYSTEMID_NULL;
  }

  mGridItemState = GridItemState::GRIDITEM_STATE_PORTAL_CLOSED;
}

bool GridItem::IsOpenPortal() const {
  return mGridItemState != GridItemState::GRIDITEM_STATE_PORTAL_CLOSED &&
         GetGridItemDefinition(mGridItemType).mPortalVisuals != nullptr;
}

void GridItem::UpdatePortal() {
  Reanimation *aPortalReanim = mApp->ReanimationGet(mGridItemReanimID);
  if (mGridItemState == GridItemState::GRIDITEM_STATE_PORTAL_CLOSED) {
    if (aPortalReanim->mLoopCount > 0) {
      GridItemDie();
    }
  } else if (aPortalReanim->mLoopType == ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD && aPortalReanim->mLoopCount > 0) {
    aPortalReanim->PlayReanim("anim_pulse", ReanimLoopType::REANIM_LOOP, 0, 12.0f);

    const auto *aVisuals = GetGridItemDefinition(mGridItemType).mPortalVisuals;
    const auto &aPortal = aVisuals ? *aVisuals : CIRCLE_PORTAL;
    float aXPos = mGridX * 80.0f + 13.0f;
    float aYPos = mBoard->mGrid.GridToPixelY(0, mGridY) - 39.0f;
    aXPos += aPortal.mPulseX;
    aYPos += aPortal.mPulseY;

    TodParticleSystem *aParticle = mApp->AddTodParticle(aXPos, aYPos, 0, aPortal.mParticle);
    mGridItemParticleID = mApp->ParticleGetID(aParticle);
  }
}

void GridItem::UpdateScaryPot() {
  if (mApp->mTodCheatKeys && mApp->mWidgetManager->mKeyDown[static_cast<int>(KeyCode::KEYCODE_SHIFT)]) {
    if (mTransparentCounter < 50) {
      mTransparentCounter++;
    }
    return;
  }

  for (Plant *aPlant : mBoard->Plants()) {
    if (aPlant->Is<Plants::Plantern>() && !aPlant->NotOnGround()) {
      int const aDiffX = abs(aPlant->mPlantCol - mGridX);
      int const aDiffY = abs(aPlant->mRow - mGridY);
      if (std::max(aDiffX, aDiffY) <= 1) {
        if (mTransparentCounter < 50) {
          mTransparentCounter++;
        }
        return;
      }
    }
  }

  if (mTransparentCounter > 0) {
    mTransparentCounter--;
  }
}

void GridItem::UpdateBrain() {
  if (mGridItemState == GridItemState::GRIDITEM_STATE_BRAIN_SQUISHED) {
    mGridItemCounter--;
    if (mGridItemCounter <= 0) {
      GridItemDie();
    }
  }

  if (mTransparentCounter > 0) {
    mTransparentCounter--;
  }
}

void GridItem::Update() {
  Reanimation *aGridItemReanim = mApp->ReanimationTryToGet(mGridItemReanimID);
  if (aGridItemReanim) {
    aGridItemReanim->Update();
  }

  TodParticleSystem *aGridItemParticle = mApp->ParticleTryToGet(mGridItemParticleID);
  if (aGridItemParticle) {
    aGridItemParticle->Update();
  }

  const auto &aDefinition = GetGridItemDefinition(mGridItemType);
  if (aDefinition.mUpdate) {
    (this->*aDefinition.mUpdate)();
  }
}

Zombie *GridItem::RakeFindZombie() const {
  Rect const aRakeRect(static_cast<int>(mPosX), static_cast<int>(mPosY), 63, 80);

  for (Zombie *aZombie : mBoard->Zombies()) {
    if (!aZombie->IsDeadOrDying() && !aZombie->IsBobsledTeamWithSled() && aZombie->mRow - mGridY == 0 &&
        aZombie->EffectedByDamage(GetBit(DamageRangeFlags::DAMAGES_GROUND))) {
      Rect const aZombieRect = aZombie->GetZombieRect();
      if (GetRectOverlap(aRakeRect, aZombieRect) >= 0) {
        return aZombie;
      }
    }
  }

  return nullptr;
}

void GridItem::UpdateRake() {
  if (mGridItemState == GridItemState::GRIDITEM_STATE_RAKE_ATTRACTING ||
      mGridItemState == GridItemState::GRIDITEM_STATE_RAKE_WAITING) {
    if (RakeFindZombie()) {
      Reanimation *aRakeReanim = mApp->ReanimationGet(mGridItemReanimID);
      aRakeReanim->mAnimRate = 20.0f;
      mGridItemCounter = 200;
      mGridItemState = GridItemState::GRIDITEM_STATE_RAKE_TRIGGERED;
      mApp->PlayFoley(FoleyType::FOLEY_SWING);
    }
  } else if (mGridItemState == GridItemState::GRIDITEM_STATE_RAKE_TRIGGERED) {
    Reanimation const *aRakeReanim = mApp->ReanimationGet(mGridItemReanimID);
    if (aRakeReanim && aRakeReanim->ShouldTriggerTimedEvent(0.8f)) {
      Zombie *aZombie = RakeFindZombie();
      if (aZombie) {
        aZombie->TakeDamage(1800, 0U);
        mApp->PlayFoley(FoleyType::FOLEY_BONK);
      }
    }

    mGridItemCounter--;
    if (mGridItemCounter == 0) {
      GridItemDie();
    }
  }
}
