#include "Gameplay/BoardScenery.hpp"

#include <array>
#include <cmath>
#include <optional>
#include <span>

#include "Common/ConstEnums.hpp"
#include "Common/GameConstants.hpp"
#include "Common/Resources.hpp"
#include "Gameplay/AdventureLevels.hpp"
#include "Gameplay/Board.hpp"
#include "Gameplay/Challenge.hpp"
#include "Gameplay/Cutscene.hpp"
#include "Gameplay/GameModes.hpp"
#include "Graphics/PoolEffect.hpp"
#include "LawnApp.hpp"
#include "Save/SaveContext.hpp"
#include "SexyAppFramework/Graphics.hpp"
#include "SexyAppFramework/Image.hpp"
#include "SexyAppFramework/MTRand.hpp"
#include "SexyAppFramework/Rect.hpp"
#include "TodLib/Reanimator.hpp"
#include "TodLib/TodCommon.hpp"
#include "TodLib/TodDebug.hpp"

using namespace Sexy;

// @brief Load the background images from their respective ResourceGroups
void BoardScenery::LoadBackgroundImages() const {
  switch (mBackground) {
  case BackgroundType::BACKGROUND_1_DAY:
    TodLoadResources("DelayLoad_Background1");
    if ((mBoard.mApp->IsAdventureMode() && mBoard.mLevel <= 4) || mBoard.mApp->HasTrait(GameModeTraits::UNSODDED)) {
      TodLoadResources("DelayLoad_BackgroundUnsodded");
    }
    break;

  case BackgroundType::BACKGROUND_2_NIGHT:
    TodLoadResources("DelayLoad_Background2");
    break;

  case BackgroundType::BACKGROUND_3_POOL:
    TodLoadResources("DelayLoad_Background3");
    break;

  case BackgroundType::BACKGROUND_4_FOG:
    TodLoadResources("DelayLoad_Background4");
    break;

  case BackgroundType::BACKGROUND_5_ROOF:
    TodLoadResources("DelayLoad_Background5");
    break;

  case BackgroundType::BACKGROUND_6_BOSS:
    TodLoadResources("DelayLoad_Background6");
    break;

  case BackgroundType::BACKGROUND_GREENHOUSE:
    TodLoadResources("DelayLoad_GreenHouseGarden");
    TodLoadResources("DelayLoad_GreenHouseOverlay");
    break;

  case BackgroundType::BACKGROUND_TREEOFWISDOM:
    ReanimatorEnsureDefinitionLoaded(ReanimationType::REANIM_TREEOFWISDOM, true);
    break;

  case BackgroundType::BACKGROUND_ZOMBIQUARIUM:
    TodLoadResources("DelayLoad_Zombiquarium");
    TodLoadResources("DelayLoad_GreenHouseOverlay");
    break;

  case BackgroundType::BACKGROUND_MUSHROOM_GARDEN:
    TodLoadResources("DelayLoad_MushroomGarden");
    break;

  default:
    TOD_ASSERT(false);
    break;
  }
}

// @brief Initiate the BackgroundType, GridType Array and GridItems
void BoardScenery::PickBackground() {
  if (mBoard.mApp->IsAdventureMode()) {
    mBackground = GetAdventureLevel(mBoard.mLevel).mBackground;
  } else if (const std::optional<BackgroundType> aBackground = mBoard.mApp->GetLevelDefinition().mBackground) {
    mBackground = *aBackground;
  } else {
    TOD_ASSERT(false);
  }
  LoadBackgroundImages();

  mBoard.mGrid.InitPlantRows();
  mBoard.mGrid.InitGridSquareTypes();

  MTRand aLevelRNG(mBoard.GetLevelRandSeed());
  if (StageHasGraveStones()) {
    mBoard.mGrid.InitGraveStones(aLevelRNG);
  }
  mBoard.mGrid.PickSpecialGraveStone();
}

bool BoardScenery::StageIsNight() const {
  return mBackground == BackgroundType::BACKGROUND_2_NIGHT || mBackground == BackgroundType::BACKGROUND_4_FOG ||
         mBackground == BackgroundType::BACKGROUND_6_BOSS ||
         mBackground == BackgroundType::BACKGROUND_MUSHROOM_GARDEN ||
         mBackground == BackgroundType::BACKGROUND_ZOMBIQUARIUM;
}

bool BoardScenery::StageHasGraveStones() const {
  if (mBoard.mApp->HasTrait(GameModeTraits::NO_GRAVE_STONES)) {
    return false;
  }

  return mBackground == BackgroundType::BACKGROUND_2_NIGHT;
}

bool BoardScenery::StageHasRoof() const {
  return (mBackground == BackgroundType::BACKGROUND_5_ROOF || mBackground == BackgroundType::BACKGROUND_6_BOSS);
}

bool BoardScenery::StageHasPool() const {
  return (mBackground == BackgroundType::BACKGROUND_3_POOL || mBackground == BackgroundType::BACKGROUND_4_FOG);
}

bool BoardScenery::StageHas6Rows() const {
  return (mBackground == BackgroundType::BACKGROUND_3_POOL || mBackground == BackgroundType::BACKGROUND_4_FOG);
}

bool BoardScenery::StageHasZombieWalkInFromRight() const {
  return !mBoard.mApp->HasTrait(GameModeTraits::NO_WALK_IN_ZOMBIES);
}

bool BoardScenery::StageHasFog() const {
  return !mBoard.mApp->HasTrait(GameModeTraits::NO_FOG) &&
         mBackground == BackgroundType::BACKGROUND_4_FOG;
}

void BoardScenery::UpdatePool() {
  if (StageHasPool() && (mBoard.mIce.mIceTrapCounter == 0) && mBoard.mApp->mGameScene != GameScenes::SCENE_ZOMBIES_WON &&
      !mBoard.mCutScene->IsSurvivalRepick()) {
    mBoard.mApp->mPoolEffect->mPoolCounter++;
  }
  if (mBackground == BackgroundType::BACKGROUND_3_POOL &&
      mPoolSparklyParticleID == ParticleSystemID::PARTICLESYSTEMID_NULL && mBoard.mDrawCount > 0) {
    int const aRenderPosition = Board::MakeRenderOrder(RenderLayer::RENDER_LAYER_GROUND, 2, 0);
    TodParticleSystem *aPoolParticle =
        mBoard.mApp->AddTodParticle(450, 295, aRenderPosition, ParticleEffect::PARTICLE_POOL_SPARKLY);
    mPoolSparklyParticleID = mBoard.mApp->ParticleGetID(aPoolParticle);
  }
}

Image *BoardScenery::GetBackdropImage() const {
  switch (mBackground) {
  case BackgroundType::BACKGROUND_1_DAY:
    return Sexy::IMAGE_BACKGROUND1;
  case BackgroundType::BACKGROUND_2_NIGHT:
    return Sexy::IMAGE_BACKGROUND2;
  case BackgroundType::BACKGROUND_3_POOL:
    return Sexy::IMAGE_BACKGROUND3;
  case BackgroundType::BACKGROUND_4_FOG:
    return Sexy::IMAGE_BACKGROUND4;
  case BackgroundType::BACKGROUND_5_ROOF:
    return Sexy::IMAGE_BACKGROUND5;
  case BackgroundType::BACKGROUND_6_BOSS:
    return Sexy::IMAGE_BACKGROUND6BOSS;
  case BackgroundType::BACKGROUND_MUSHROOM_GARDEN:
    return Sexy::IMAGE_BACKGROUND_MUSHROOMGARDEN;
  case BackgroundType::BACKGROUND_GREENHOUSE:
    return Sexy::IMAGE_BACKGROUND_GREENHOUSE;
  case BackgroundType::BACKGROUND_ZOMBIQUARIUM:
    return Sexy::IMAGE_AQUARIUM1;
  case BackgroundType::BACKGROUND_TREEOFWISDOM:
    return nullptr;
  default:
    TOD_ASSERT(false);
    return nullptr;
  }
}

int BoardScenery::GetBackdropX() const {
  Image const *anImage = GetBackdropImage();
  return anImage ? -BOARD_OFFSET - (anImage->mWidth - BACKDROP_WIDTH) / 2 : -BOARD_OFFSET;
}

int BoardScenery::GetBackdropRight() const {
  Image const *anImage = GetBackdropImage();
  return GetBackdropX() + (anImage ? anImage->mWidth : BACKDROP_WIDTH);
}

void BoardScenery::DrawBackdrop(Graphics *g) {
  Image *aBgImage = GetBackdropImage();
  if (mBoard.mLevel == 1 && mBoard.mApp->IsFirstTimeAdventureMode()) {
    g->DrawImage(Sexy::IMAGE_BACKGROUND1UNSODDED, GetBackdropX(), 0);
    int const aWidth =
        TodAnimateCurve(0, 1000, mSodPosition, 0, Sexy::IMAGE_SOD1ROW->GetWidth(), TodCurves::CURVE_LINEAR);
    Rect const aSrcRect(0, 0, aWidth, Sexy::IMAGE_SOD1ROW->GetHeight());
    g->DrawImage(Sexy::IMAGE_SOD1ROW, 239 - BOARD_OFFSET, 265, aSrcRect);
  } else if (((mBoard.mLevel == 2 || mBoard.mLevel == 3) && mBoard.mApp->IsFirstTimeAdventureMode()) ||
             mBoard.mApp->HasTrait(GameModeTraits::UNSODDED)) {
    g->DrawImage(Sexy::IMAGE_BACKGROUND1UNSODDED, GetBackdropX(), 0);
    g->DrawImage(Sexy::IMAGE_SOD1ROW, 239 - BOARD_OFFSET, 265);
    int const aWidth =
        TodAnimateCurve(0, 1000, mSodPosition, 0, Sexy::IMAGE_SOD3ROW->GetWidth(), TodCurves::CURVE_LINEAR);
    Rect const aSrcRect(0, 0, aWidth, Sexy::IMAGE_SOD3ROW->GetHeight());
    g->DrawImage(Sexy::IMAGE_SOD3ROW, 235 - BOARD_OFFSET, 149, aSrcRect);
  } else if (mBoard.mLevel == 4 && mBoard.mApp->IsFirstTimeAdventureMode()) {
    g->DrawImage(Sexy::IMAGE_BACKGROUND1UNSODDED, GetBackdropX(), 0);
    g->DrawImage(Sexy::IMAGE_SOD3ROW, 235 - BOARD_OFFSET, 149);
    int const aWidth = TodAnimateCurve(0, 1000, mSodPosition, 0, 773, TodCurves::CURVE_LINEAR);
    Rect const aSrcRect(232 - BOARD_OFFSET - GetBackdropX(), 0, aWidth, Sexy::IMAGE_BACKGROUND1->GetHeight());
    g->DrawImage(Sexy::IMAGE_BACKGROUND1, 232 - BOARD_OFFSET, 0, aSrcRect);
  } else if (aBgImage) {
    if (IsLawn()) {
      g->DrawImage(aBgImage, GetBackdropX(), 0);
    } else {
      mBoard.mApp->DrawBackground(g, aBgImage);
    }
  }

  if (mBoard.mApp->mGameScene == GameScenes::SCENE_ZOMBIES_WON) {
    DrawHouseDoorBottom(g);
  }
  if (StageHasPool()) {
    mBoard.mApp->mPoolEffect->PoolEffectDraw(g, StageIsNight());
  }
  if (mBoard.mTutorial.mTutorialState == TutorialState::TUTORIAL_LEVEL_1_PLANT_PEASHOOTER) {
    Graphics aClipG(*g);
    aClipG.SetColorizeImages(true);
    aClipG.SetColor(GetFlashingColor(mBoard.mMainCounter, 75));
    aClipG.DrawImage(Sexy::IMAGE_SOD1ROW, 239 - BOARD_OFFSET, 265);
    aClipG.SetColorizeImages(false);
  }
  mBoard.mChallenge->GetMinigame().DrawBackdrop(g);
  DrawWaterAndLight(g);
}

void BoardScenery::DrawWaterAndLight(Graphics *g) const {
  if (mBackground == BackgroundType::BACKGROUND_ZOMBIQUARIUM) {
    int const aWaveTime = abs(mBoard.mMainCounter / 8 % 22 - 11);
    g->SetDrawMode(Graphics::DRAWMODE_ADDITIVE);
    g->DrawImageCel(Sexy::IMAGE_WAVESIDE, -mBoard.mApp->mSideWidth, 40, aWaveTime);
    for (int x = 0; x < BOARD_WIDTH; x += Sexy::IMAGE_WAVECENTER->mWidth) {
      g->DrawImageCel(Sexy::IMAGE_WAVECENTER, x, 40, aWaveTime);
    }
    TodDrawImageCelScaled(g, Sexy::IMAGE_WAVESIDE, BOARD_WIDTH + mBoard.mApp->mSideWidth, 40, 0, aWaveTime, -1.0f, 1.0f);
    g->SetDrawMode(Graphics::DRAWMODE_NORMAL);
  }

  if (mBackground == BackgroundType::BACKGROUND_GREENHOUSE || mBackground == BackgroundType::BACKGROUND_ZOMBIQUARIUM) {
    g->SetDrawMode(Graphics::DRAWMODE_ADDITIVE);
    const int aWidth = GetBackdropImage()->mWidth;
    g->DrawImage(
        IMAGE_BACKGROUND_GREENHOUSE_OVERLAY, Rect((BOARD_WIDTH - aWidth) / 2, 0, aWidth, BOARD_HEIGHT),
        Rect(0, 0, IMAGE_BACKGROUND_GREENHOUSE_OVERLAY->mWidth, IMAGE_BACKGROUND_GREENHOUSE_OVERLAY->mHeight));
    g->SetDrawMode(Graphics::DRAWMODE_NORMAL);
  }
}

bool BoardScenery::IsLawn() const {
  switch (mBackground) {
  case BackgroundType::BACKGROUND_MUSHROOM_GARDEN:
  case BackgroundType::BACKGROUND_GREENHOUSE:
  case BackgroundType::BACKGROUND_ZOMBIQUARIUM:
  case BackgroundType::BACKGROUND_TREEOFWISDOM:
    return false;
  default:
    return true;
  }
}

std::span<Image **const> BoardScenery::GetBushImages() const {
  static const auto DAY_BUSHES = std::to_array({&IMAGE_BUSH_DAY_0, &IMAGE_BUSH_DAY_1, &IMAGE_BUSH_DAY_2, &IMAGE_BUSH_DAY_3, &IMAGE_BUSH_DAY_4});
  static const auto NIGHT_BUSHES = std::to_array({&IMAGE_BUSH_NIGHT_0, &IMAGE_BUSH_NIGHT_1, &IMAGE_BUSH_NIGHT_2, &IMAGE_BUSH_NIGHT_3, &IMAGE_BUSH_NIGHT_4});
  static const auto POOL_BUSHES = std::to_array({&IMAGE_BUSH_POOL_0, &IMAGE_BUSH_POOL_1, &IMAGE_BUSH_POOL_2, &IMAGE_BUSH_POOL_3, &IMAGE_BUSH_POOL_4, &IMAGE_BUSH_POOL_5});
  static const auto FOG_BUSHES = std::to_array({&IMAGE_BUSH_FOG_0, &IMAGE_BUSH_FOG_1, &IMAGE_BUSH_FOG_2, &IMAGE_BUSH_FOG_3, &IMAGE_BUSH_FOG_4, &IMAGE_BUSH_FOG_5});

  switch (mBackground) {
  case BackgroundType::BACKGROUND_1_DAY:
    return DAY_BUSHES;
  case BackgroundType::BACKGROUND_2_NIGHT:
    return NIGHT_BUSHES;
  case BackgroundType::BACKGROUND_3_POOL:
    return POOL_BUSHES;
  case BackgroundType::BACKGROUND_4_FOG:
    return FOG_BUSHES;
  default:
    return {};
  }
}

constexpr int BUSH_X = 642;
constexpr int BUSH_RUSTLE_TIME = 70;

void BoardScenery::RustleBush(int theRow) {
  if (theRow >= 0 && theRow < static_cast<int>(GetBushImages().size())) {
    mBushRustleCounters[theRow] = BUSH_RUSTLE_TIME;
  }
}

void BoardScenery::UpdateBushes() {
  for (int &aCounter : mBushRustleCounters) {
    if (aCounter > 0) {
      aCounter--;
    }
  }
}

void BoardScenery::DrawBushBase(Graphics *g) const {
  g->DrawImage(StageIsNight() ? IMAGE_BUSH_BASE_NIGHT : IMAGE_BUSH_BASE, BUSH_X, 0);
}

void BoardScenery::DrawBush(Graphics *g, int theRow) {
  const int aCounter = mBushRustleCounters[theRow];
  const float aStrength = static_cast<float>(aCounter) / BUSH_RUSTLE_TIME;
  const float aPhase = static_cast<float>(BUSH_RUSTLE_TIME - aCounter) * 0.45f;
  g->DrawImageF(*GetBushImages()[theRow], BUSH_X + 5.0f * aStrength * std::sin(aPhase), 2.0f * aStrength * std::sin(aPhase * 1.7f));
}

void BoardScenery::DrawPole(Graphics *g) {
  constexpr float POLE_X = 773.0f;
  constexpr float CAMERA_SPEED = 1.5f; // how much faster than the board it moves
  g->DrawImageF(StageIsNight() ? IMAGE_POLE_NIGHT : IMAGE_POLE, POLE_X + CAMERA_SPEED * mBoard.mX, 0.0f);
}

void BoardScenery::DrawHouseDoorBottom(Graphics *g) const {
  switch (mBackground) {
  case BackgroundType::BACKGROUND_1_DAY:
    g->DrawImage(Sexy::IMAGE_BACKGROUND1_GAMEOVER_INTERIOR_OVERLAY, -126, 225);
    break;
  case BackgroundType::BACKGROUND_2_NIGHT:
    g->DrawImage(Sexy::IMAGE_BACKGROUND2_GAMEOVER_INTERIOR_OVERLAY, -125, 196);
    break;
  case BackgroundType::BACKGROUND_3_POOL:
    g->DrawImage(Sexy::IMAGE_BACKGROUND3_GAMEOVER_INTERIOR_OVERLAY, -171, 241);
    break;
  case BackgroundType::BACKGROUND_4_FOG:
    g->DrawImage(Sexy::IMAGE_BACKGROUND4_GAMEOVER_INTERIOR_OVERLAY, -172, 246);
    break;
  default:
    break;
  }
}

void BoardScenery::DrawHouseDoorTop(Graphics *g) const {
  switch (mBackground) {
  case BackgroundType::BACKGROUND_1_DAY:
    g->DrawImage(Sexy::IMAGE_BACKGROUND1_GAMEOVER_MASK, -130, 202);
    break;
  case BackgroundType::BACKGROUND_2_NIGHT:
    g->DrawImage(Sexy::IMAGE_BACKGROUND2_GAMEOVER_MASK, -128, 207);
    break;
  case BackgroundType::BACKGROUND_3_POOL:
    g->DrawImage(Sexy::IMAGE_BACKGROUND3_GAMEOVER_MASK, -172, 234);
    break;
  case BackgroundType::BACKGROUND_4_FOG:
    g->DrawImage(Sexy::IMAGE_BACKGROUND4_GAMEOVER_MASK, -173, 133);
    break;
  case BackgroundType::BACKGROUND_5_ROOF:
    g->DrawImage(Sexy::IMAGE_BACKGROUND5_GAMEOVER_MASK, -220, 81);
    break;
  case BackgroundType::BACKGROUND_6_BOSS:
    g->DrawImage(Sexy::IMAGE_BACKGROUND6_GAMEOVER_MASK, -220, 81);
    break;
  default:
    break;
  }
}

void BoardScenery::Sync(SaveContext &theContext) {
  SYNC(mBackground);
  SYNC(mSodPosition);
  SYNC(mPoolSparklyParticleID);
}
