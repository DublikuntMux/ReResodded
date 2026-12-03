#include <cmath>
#include <numbers>

#include "Common/ConstEnums.hpp"
#include "Common/Resources.hpp"
#include "Gameplay/Board.hpp"
#include "Gameplay/Challenge.hpp"
#include "Gameplay/Cutscene.hpp"
#include "Gameplay/ZenGarden.hpp"
#include "Graphics/ReanimationLawn.hpp"
#include "LawnApp.hpp"
#include "Objects/Coin.hpp"
#include "Objects/GridItem.hpp"
#include "Objects/Plant.hpp"
#include "Objects/PlantDefinition.hpp"
#include "Objects/PlantType.hpp"
#include "Objects/Projectile.hpp"
#include "Objects/Zombie.hpp"
#include "SexyAppFramework/SexyAppBase.hpp"
#include "System/Achievements.hpp"
#include "TodLib/Attachment.hpp"
#include "TodLib/EffectSystem.hpp"
#include "TodLib/Reanimator.hpp"
#include "TodLib/TodCommon.hpp"
#include "TodLib/TodParticle.hpp"

using namespace Sexy;

float PlantFlowerPotHeightOffset(SeedType theSeedType, float theFlowerPotScale) {
  const PlantPotOffset anOffset = theSeedType ? theSeedType->mPotOffset : PlantPotOffset();
  return -5.0f * theFlowerPotScale + anOffset.mY + (theFlowerPotScale * anOffset.mScaleFix - anOffset.mScaleFix);
}

// Plants on water bob up and down.
namespace {
bool IsPlantFloating(Board *theBoard, SeedType theSeedType, int theCol, int theRow) {
  if (Plant::IsFlying(theSeedType)) {
    return false;
  }
  return theBoard ? theBoard->mGrid.IsPoolSquare(theCol, theRow) : Plant::IsAquatic(theSeedType);
}

float SpikePlantHeightOffset(Board *theBoard, int theCol, int theRow) {
  if (theBoard && theBoard->mGrid.GetFlowerPotAt(theCol, theRow) &&
      gLawnApp->mGameMode != GameMode::GAMEMODE_CHALLENGE_ZEN_GARDEN) {
    return 5.0f;
  }
  if (theBoard && theBoard->mScenery.StageHasRoof()) {
    return 15.0f;
  }
  if (theBoard && theBoard->mGrid.IsPoolSquare(theCol, theRow)) {
    return 0.0f;
  }

  bool const aHas6Rows = (theBoard != nullptr) && theBoard->mScenery.StageHas6Rows();
  int const aBottomRow = aHas6Rows ? 5 : 4;
  if (theRow == aBottomRow && theCol >= 7 && aHas6Rows) {
    return 1.0f;
  }
  if (theRow == aBottomRow && theCol < 7) {
    return 12.0f;
  }
  return 15.0f;
}
} // namespace

float PlantDrawHeightOffset(Board *theBoard, Plant const *thePlant, SeedType theSeedType, int theCol, int theRow) {
  float aHeightOffset = 0.0f;
  if (IsPlantFloating(theBoard, theSeedType, theCol, theRow)) {
    int const aCounter = theBoard ? theBoard->mMainCounter : gLawnApp->mAppCounter;
    float const aPos = theRow * std::numbers::pi_v<float> + theCol * 0.25f * std::numbers::pi_v<float>;
    float const aTime = aCounter * 2.0f * std::numbers::pi_v<float> / 200.0f;
    float const aFloatingHeight = std::sin(aPos + aTime) * 2.0f;
    aHeightOffset += aFloatingHeight;
  }

  if (theBoard && (thePlant == nullptr || !thePlant->mSquished)) {
    Plant const *aPot = theBoard->mGrid.GetFlowerPotAt(theCol, theRow);
    if (aPot && !aPot->mSquished && theSeedType != SeedType::Of<Plants::FlowerPot>()) {
      aHeightOffset += PlantFlowerPotHeightOffset(theSeedType, 1.0f);
    }
  }

  if (theSeedType) {
    aHeightOffset += theSeedType->mHeightOffset;
  }
  if (Plant::HasTrait(theSeedType, PlantTraits::SPIKY)) {
    aHeightOffset += SpikePlantHeightOffset(theBoard, theCol, theRow);
  }
  return aHeightOffset;
}

void Plant::GetPeaHeadOffset(int &theOffsetX, int &theOffsetY) {
  Reanimation *aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID);
  if (aBodyReanim == nullptr) {
    theOffsetX = 0;
    theOffsetY = 0;
    return;
  }

  int aTrackIndex = 0;
  if (aBodyReanim->TrackExists("anim_stem")) {
    aTrackIndex = aBodyReanim->FindTrackIndex("anim_stem");
  } else if (aBodyReanim->TrackExists("anim_idle")) {
    aTrackIndex = aBodyReanim->FindTrackIndex("anim_idle");
  }

  ReanimatorTransform aTransform;
  aBodyReanim->GetCurrentTransform(aTrackIndex, &aTransform);
  theOffsetX = static_cast<int>(aTransform.mTransX);
  theOffsetY = static_cast<int>(aTransform.mTransY);
}

PlantShadow Plant::GetShadow() {
  return GetDefinition().mShadow;
}

void Plant::DrawOverlay(Graphics * /*unused*/) {
}

void Plant::DrawShadow(Sexy::Graphics *g, float theOffsetX, float theOffsetY) {
  PlantShadow aShadow = GetShadow();
  if (!aShadow.mVisible || mOnBungeeState == PlantOnBungeeState::RISING_WITH_BUNGEE) {
    return;
  }

  if (IsOnBoard() && mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_ZEN_GARDEN &&
      mApp->mZenGarden->mGardenType == GardenType::GARDEN_MAIN) {
    return;
  }

  if (Plant::IsFlying(GetType())) {
    aShadow.mOffsetY += 10.0f;
    if (mBoard && (mBoard->mGrid.GetTopPlantAt(mPlantCol, mRow, PlantPriority::TOPPLANT_ONLY_NORMAL_POSITION) ||
                   mBoard->mGrid.GetTopPlantAt(mPlantCol, mRow, PlantPriority::TOPPLANT_ONLY_PUMPKIN))) {
      return;
    }
  }

  Image *aImage = mBoard && mBoard->mScenery.StageIsNight() ? IMAGE_PLANTSHADOW2 : IMAGE_PLANTSHADOW;
  TodDrawImageCelCenterScaledF(g, aImage, theOffsetX + aShadow.mOffsetX, theOffsetY + aShadow.mOffsetY, 0, 0,
                               aShadow.mScale, aShadow.mScale);
}

void Plant::Draw(Graphics *g) {
  float aOffsetX = 0.0f;
  float aOffsetY = PlantDrawHeightOffset(mBoard, this, GetType(), mPlantCol, mRow);
  if (Plant::IsFlying(GetType()) && mSquished) {
    aOffsetY += 30.0f;
  }

  if (mSquished) {
    DrawSquished(g, aOffsetX, aOffsetY);
    return;
  }

  Plant const *aPumpkin = FindPumpkinToDrawBehind();

  DrawShadow(g, aOffsetX, aOffsetY);

  if (Plant::IsFlying(GetType())) {
    int const aCounter = IsOnBoard() ? mBoard->mMainCounter : mApp->mAppCounter;
    float const aTime = (mRow * 97 + mPlantCol * 61 + aCounter) * 0.03f;
    float const aWave = std::sin(aTime) * 2.0f;
    aOffsetY += aWave;
  }

  if (aPumpkin) {
    Reanimation *aPumpkinReanim = mApp->ReanimationGet(aPumpkin->mBodyReanimID);
    Graphics aPumpkinGraphics(*g);
    aPumpkinGraphics.mTransX += aPumpkin->mX - mX;
    aPumpkinGraphics.mTransY += aPumpkin->mY - mY;
    aPumpkinReanim->DrawRenderGroup(&aPumpkinGraphics, 1);
  }

  aOffsetX += mShakeOffsetX;
  aOffsetY += mShakeOffsetY;
  if (IsInPlay() && mApp->IsIZombieLevel()) {
    mBoard->mChallenge->mIZombie.DrawPlant(g, this);
  } else {
    DrawBodyReanim(g, aOffsetX, aOffsetY);
  }

  DrawOverlay(g);
}

void Plant::DrawSquished(Graphics *g, float theOffsetX, float theOffsetY) const {
  theOffsetY += GetDefinition().mSquishedOffsetY;

  g->SetScale(1.0f, 0.25f, 0.0f, 0.0f);
  DrawSeedType(g, GetType(), mImitaterType, DrawVariation::VARIATION_NORMAL, theOffsetX, 60.0f + theOffsetY);
  g->SetScale(1.0f, 1.0f, 0.0f, 0.0f);
}

// The back of a pumpkin is drawn together with whatever is behind its front: the plant inside, or else the pumpkin itself.
Plant *Plant::FindPumpkinToDrawBehind() {
  bool const aIsPumpkin = HasTrait(PlantTraits::ARMOR_OVERLAY);
  Plant *aPumpkin = IsOnBoard() ? mBoard->mGrid.GetPumpkinAt(mPlantCol, mRow) : nullptr;
  if (aPumpkin == nullptr) {
    return aIsPumpkin ? this : nullptr;
  }

  Plant const *aPlantInPumpkin = mBoard->mGrid.GetTopPlantAt(mPlantCol, mRow, PlantPriority::TOPPLANT_ONLY_NORMAL_POSITION);
  if (aPlantInPumpkin && (aPlantInPumpkin->mRenderOrder > aPumpkin->mRenderOrder ||
                          aPlantInPumpkin->mOnBungeeState == PlantOnBungeeState::GETTING_GRABBED_BY_BUNGEE)) {
    aPlantInPumpkin = nullptr;
  }

  bool const aDrawPumpkinBack = aPlantInPumpkin == this || (aPlantInPumpkin == nullptr && aIsPumpkin);
  return aDrawPumpkinBack ? aPumpkin : nullptr;
}

void Plant::DrawBodyReanim(Graphics *g, float /*theOffsetX*/, float /*theOffsetY*/) {
  Reanimation *aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID);
  if (aBodyReanim != nullptr) {
    aBodyReanim->Draw(g);
  }
}

void Plant::DrawSeedType(Graphics *g, SeedType theSeedType, SeedType theImitaterType, DrawVariation theDrawVariation,
                         float thePosX, float thePosY) {
  Graphics aSeedG(*g);
  float aOffsetX = 0.0f;
  float aOffsetY = 0.0f;
  SeedType aSeedType = theSeedType;
  DrawVariation aDrawVariation = theDrawVariation;

  if (theSeedType == SeedType::Of<Plants::Imitater>() && IsValidImitaterType(theImitaterType)) {
    aSeedType = theImitaterType;
    aDrawVariation = DrawVariation::VARIATION_IMITATER;
    if (HasTrait(theImitaterType, PlantTraits::IMITATED_LESS_WASHED_OUT)) {
      aDrawVariation = DrawVariation::VARIATION_IMITATER_LESS;
    }
  } else if (theDrawVariation == DrawVariation::VARIATION_NORMAL && theSeedType == SeedType::Of<Plants::TangleKelp>()) {
    aDrawVariation = DrawVariation::VARIATION_AQUARIUM;
  }

  if ((static_cast<LawnApp *>(gSexyAppBase))->mGameMode == GameMode::GAMEMODE_CHALLENGE_BIG_TIME &&
      HasTrait(aSeedType, PlantTraits::BIG_TIME_GROWTH)) {
    aSeedG.mScaleX *= 1.5f;
    aSeedG.mScaleY *= 1.5f;
    aOffsetX = -20.0f;
    aOffsetY = -40.0f;
  }
  if (HasTrait(aSeedType, PlantTraits::FACES_LEFT)) {
    aOffsetX += aSeedG.mScaleX * 80.0f;
    aSeedG.mScaleX *= -1.0f;
  }

  if (aSeedType->mZombieType) {
    gLawnApp->mReanimatorCache->DrawCachedZombie(&aSeedG, thePosX + aOffsetX, thePosY + aOffsetY, aSeedType->mZombieType);
  } else if (aSeedType == SeedType::Of<Plants::GiantWallnut>()) {
    aSeedG.mScaleX *= 1.4f;
    aSeedG.mScaleY *= 1.4f;
    TodDrawImageScaledF(&aSeedG, IMAGE_REANIM_WALLNUT_BODY, thePosX - 53.0f, thePosY - 56.0f, aSeedG.mScaleX,
                        aSeedG.mScaleY);
  } else {
    gLawnApp->mReanimatorCache->DrawCachedPlant(&aSeedG, thePosX + aOffsetX, thePosY + aOffsetY, aSeedType, aDrawVariation);
  }
}
