#include "Gameplay/BoardIce.hpp"

#include "Common/ConstEnums.hpp"
#include "Common/GameConstants.hpp"
#include "Common/Resources.hpp"
#include "Gameplay/Board.hpp"
#include "Gameplay/LawnGridSize.hpp"
#include "LawnApp.hpp"
#include "Save/SaveContext.hpp"
#include "SexyAppFramework/Graphics.hpp"
#include "SexyAppFramework/Image.hpp"
#include "SexyAppFramework/Rect.hpp"
#include "TodLib/TodCommon.hpp"
#include "TodLib/TodDebug.hpp"
#include "TodLib/TodParticle.hpp"

using namespace Sexy;

void BoardIce::UpdateIce() {
  UpdateIceTrails();
  if (mIceTrapCounter > 0) {
    mIceTrapCounter--;
    if (mIceTrapCounter == 0) {
      TodParticleSystem *aPoolSparklyParticle = mBoard.mApp->ParticleTryToGet(mBoard.mScenery.mPoolSparklyParticleID);
      if (aPoolSparklyParticle) {
        aPoolSparklyParticle->mDontUpdate = false;
      }
    }
  }
}

void BoardIce::UpdateIceTrails() {
  for (int aRow = 0; aRow < MAX_GRID_SIZE_Y; aRow++) {
    if (mIceTimer[aRow] != 0) {
      mIceTimer[aRow]--;
      TodParticleSystem *aParticleIce = mBoard.mApp->ParticleTryToGet(mIceParticleID[aRow]);
      if (mIceTimer[aRow] == 0) {
        mIceMinX[aRow] = BOARD_ICE_START;
        if (aParticleIce) {
          aParticleIce->ParticleSystemDie();
        }
      } else {
        float const aPosX = mIceMinX[aRow];
        float const aPosY = mBoard.mGrid.GridToPixelY(8, aRow);
        if (aParticleIce) {
          aParticleIce->SystemMove(aPosX, aPosY);
        } else {
          int const aRenderPosition = Board::MakeRenderOrder(RenderLayer::RENDER_LAYER_GROUND, aRow, 3);
          aParticleIce =
              mBoard.mApp->AddTodParticle(aPosX, aPosY, aRenderPosition, ParticleEffect::PARTICLE_ICE_SPARKLE);
          mIceParticleID[aRow] = mBoard.mApp->ParticleGetID(aParticleIce);
        }
      }

      int const anAlpha = ClampInt(mIceTimer[aRow] / 10, 0, 255);
      if (aParticleIce) {
        aParticleIce->OverrideColor(nullptr, Color(255, 255, 255, anAlpha));
      }
    }
  }
}

int BoardIce::GetIceZPos(int theRow) {
  return Board::MakeRenderOrder(RenderLayer::RENDER_LAYER_GROUND, theRow, 2);
}

bool BoardIce::IsIceAt(int theGridX, int theGridY) {
  TOD_ASSERT(theGridY >= 0 && theGridY < MAX_GRID_SIZE_Y);
  if (theGridY < 0 || theGridY >= MAX_GRID_SIZE_Y) {
    return false;
  }

  if (mIceTimer[theGridY] == 0 || mIceMinX[theGridY] > 750) {
    return false;
  }

  return theGridX >= mBoard.mGrid.PixelToGridXKeepOnBoard(mIceMinX[theGridY] + 12, 0);
}

void BoardIce::DrawIce(Graphics *g, int theGridY) {
  if (theGridY < 0 || theGridY >= MAX_GRID_SIZE_Y) {
    return;
  }
  int const aPosY = mBoard.mGrid.GridToPixelY(8, theGridY) + 20;
  int const aHeight = Sexy::IMAGE_ICE->GetHeight();
  int const aWidth = Sexy::IMAGE_ICE->GetWidth();
  if (aWidth <= 0 || aHeight <= 0) {
    return;
  }
  int const anAlpha = ClampInt(255 * mIceTimer[theGridY] / 10, 0, 255);
  if (anAlpha < 255) {
    g->SetColorizeImages(true);
    g->SetColor(Color(255, 255, 255, anAlpha));
  }

  int const aBeginningX = mIceMinX[theGridY] + 13;
  int aDeltaX = 0;
  for (int aPosX = aBeginningX; aPosX < BOARD_WIDTH; aPosX += aDeltaX) {
    if (aPosX == aBeginningX) {
      aDeltaX = (BOARD_WIDTH - aBeginningX) % aWidth;
      if (aDeltaX == 0) {
        aDeltaX = aWidth;
      }
    } else {
      aDeltaX = aWidth;
    }
    Rect const aRepeatSrcRect(aWidth - aDeltaX, 0, aDeltaX, aHeight);
    Rect const aRepeatDstRect(aPosX, aPosY, aDeltaX, aHeight);
    g->DrawImage(Sexy::IMAGE_ICE, aRepeatDstRect, aRepeatSrcRect);
  }
  g->DrawImage(Sexy::IMAGE_ICE_CAP, mIceMinX[theGridY], aPosY);
  g->SetColorizeImages(false);
}

void BoardIce::Sync(SaveContext &theContext) {
  SYNC(mIceMinX);
  SYNC(mIceTimer);
  SYNC(mIceParticleID);
  SYNC(mIceTrapCounter);
}
