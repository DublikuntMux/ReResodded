#include "Gameplay/BoardFog.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdlib>
#include <numbers>

#include "Common/ConstEnums.hpp"
#include "Common/Resources.hpp"
#include "Gameplay/AdventureLevels.hpp"
#include "Gameplay/Board.hpp"
#include "Gameplay/Challenge.hpp"
#include "Gameplay/LawnGridSize.hpp"
#include "LawnApp.hpp"
#include "Save/SaveContext.hpp"
#include "SexyAppFramework/Graphics.hpp"
#include "TodLib/TodCommon.hpp"

using namespace Sexy;

void BoardFog::ClearFogAroundPlant(Plant *thePlant, int theSize) {
  int aFogFadeOutSpeed = 6;
  if (mFogBlownCountDown > 0 && mFogBlownCountDown < 2000) {
    aFogFadeOutSpeed = 2;
  } else if (mFogBlownCountDown > 0) {
    aFogFadeOutSpeed = 40;
  }

  int const aLeft = std::max(0, LeftFogColumn());
  int const aFogOffsetX = static_cast<int>((mFogOffset + 50) / 100);
  int aStartX = thePlant->mPlantCol - theSize - aFogOffsetX;
  int aEndX = thePlant->mPlantCol + theSize - aFogOffsetX;
  aStartX = std::max(aStartX, aLeft);
  aEndX = std::min(aEndX, MAX_GRID_SIZE_X - 1);

  int aStartY = thePlant->mRow - theSize;
  int aEndY = thePlant->mRow + theSize;
  aStartY = std::max(aStartY, 0);
  aEndY = std::min(aEndY, MAX_GRID_SIZE_Y);

  for (int x = aStartX; x <= aEndX; x++) {
    for (int y = aStartY; y <= aEndY; y++) {
      int const aDistX = abs(x + aFogOffsetX - thePlant->mPlantCol);
      int const aDistY = abs(y - thePlant->mRow);
      if (theSize == 4) {
        if (aDistX > 3 || aDistY > 2) {
          continue;
        }
        if (aDistX + aDistY == 5) {
          continue;
        }
      } else if (aDistX + aDistY > theSize) {
        continue;
      }

      mGridCelFog[x][y] = std::max(mGridCelFog[x][y] - aFogFadeOutSpeed, 0);
    }
  }
}

void BoardFog::UpdateFog() {
  if (!mBoard.mScenery.StageHasFog()) {
    return;
  }

  int aFogFadeInSpeed = 3;
  if (mFogBlownCountDown > 0 && mFogBlownCountDown < 2000) {
    aFogFadeInSpeed = 1;
  } else if (mFogBlownCountDown > 0) {
    aFogFadeInSpeed = 20;
  }

  int const aLeft = std::max(0, LeftFogColumn());
  for (int x = aLeft; x < MAX_GRID_SIZE_X; x++) {
    for (int y = 0; y < MAX_GRID_SIZE_Y + 1; y++) {
      int const aFogMax = x == aLeft ? 200 : 255;
      mGridCelFog[x][y] = std::min(mGridCelFog[x][y] + aFogFadeInSpeed, aFogMax);
    }
  }

  for (Plant *aPlant : mBoard.Plants()) {
    if (aPlant->NotOnGround()) {
      continue;
    }

    if (int const aRadius = aPlant->GetFogClearRadius(); aRadius > 0) {
      ClearFogAroundPlant(aPlant, aRadius);
    }
  }
}

int BoardFog::LeftFogColumn() const {
  if (mBoard.mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_AIR_RAID) {
    return 6;
  }
  if (!mBoard.mApp->IsAdventureMode()) {
    return 5;
  }
  return GetAdventureLevel(mBoard.mLevel).mLeftFogColumn;
}

void BoardFog::UpdateFogOffset() {
  if (mBoard.mScenery.StageHasFog() && mFogBlownCountDown > 0) {
    float const aMaxFogOffset = 1065.0f - LeftFogColumn() * 80.0f;
    if (mBoard.mApp->mGameScene == GameScenes::SCENE_LEVEL_INTRO) {
      mFogOffset = TodAnimateCurveFloat(200, 0, mFogBlownCountDown, aMaxFogOffset, 0, TodCurves::CURVE_EASE_OUT);
    } else if (mFogBlownCountDown < 2000) {
      mFogOffset = TodAnimateCurveFloat(2000, 0, mFogBlownCountDown, aMaxFogOffset, 0, TodCurves::CURVE_EASE_OUT);
    } else if (mFogOffset < aMaxFogOffset) {
      mFogOffset =
          TodAnimateCurveFloatTime(-5.0f, aMaxFogOffset, mFogOffset * 1.1f, 0.0f, aMaxFogOffset, TodCurves::CURVE_LINEAR);
    }
  }
}

void BoardFog::UpdateFogCountDown() {
  if (mFogBlownCountDown > 0) {
    mFogBlownCountDown--;
  }
}

void BoardFog::DrawFog(Graphics *g) {
  const float aTime = mBoard.mMainCounter * (std::numbers::pi_v<float> * 2.0f);
  const float aTime900 = aTime / 900.0f;
  const float aTime500 = aTime / 500.0f;

  std::array<float, MAX_GRID_SIZE_Y + 1> aSinY{};
  for (int y = 0; y < MAX_GRID_SIZE_Y + 1; y++) {
    aSinY[y] = 4.0f * sinf(aTime900 + 6.0f * std::numbers::pi_v<float> * y / (MAX_GRID_SIZE_Y + 1));
  }

  g->SetColorizeImages(true);
  for (int x = 0; x < MAX_GRID_SIZE_X; x++) {
    const float aBasePosX = x * 80.0f + mFogOffset - 15.0f;
    const float aSinX = 8.0f * sinf(aTime500 + 6.0f * std::numbers::pi_v<float> * x / MAX_GRID_SIZE_X);
    for (int y = 0; y < MAX_GRID_SIZE_Y + 1; y++) {
      int const aFadeAmount = mGridCelFog[x][y];
      if (aFadeAmount == 0) {
        continue;
      }

      const int aCelLook = mBoard.mGrid.mGridCelLook[x][y % MAX_GRID_SIZE_Y];
      const float aPosY = y * 85.0f + 20.0f;
      const int aCelCol = aCelLook % 8;
      const float aMotion = 13.0f + aSinY[y] + aSinX;
      const int aColorVariant = static_cast<int>(255.0f - aCelLook * 1.5f - aMotion * 1.5f);
      const int aLightnessVariant = static_cast<int>(255.0f - aCelLook - aMotion);

      g->SetColor(Color(aColorVariant, aColorVariant, aLightnessVariant, aFadeAmount));
      g->DrawImageCel(IMAGE_FOG, static_cast<int>(aBasePosX), static_cast<int>(aPosY), aCelCol, 0);

      if (x == MAX_GRID_SIZE_X - 1) {
        for (int aOffsetX = 80; aOffsetX <= 80 + mBoard.mApp->mSideWidth; aOffsetX += 80) {
          g->DrawImageCel(IMAGE_FOG, static_cast<int>(aBasePosX + aOffsetX), static_cast<int>(aPosY), aCelCol, 0);
        }
      }
    }
  }
  g->SetColorizeImages(false);
}

void BoardFog::Sync(SaveContext &theContext) {
  SYNC(mGridCelFog);
  SYNC(mFogOffset);
  SYNC(mFogBlownCountDown);
}
