#include <algorithm>
#include <cstdint>

#include <SDL3/SDL_timer.h>
#include <SDL3/SDL_video.h>

#include "DebugOverlay.hpp"
#include "Graphics.hpp"
#include "ImGui/ImGuiManager.hpp"
#include "MTRand.hpp"
#include "PerfTimer.hpp"
#include "Platform.hpp"
#include "Rect.hpp"
#include "Renderer.hpp"
#include "SexyAppBase.hpp"
#include "UnicodeText.hpp"
#include "WidgetManager.hpp"

using namespace Sexy;

namespace {

bool gIsFailing = false;

} // namespace

void SexyAppBase::Redraw(Rect *theClipRect) {
  SEXY_AUTO_PERF("SexyAppBase::Redraw");

  // Do mIsDrawing check because we could enter here at a bad time if any windows messages
  //  are processed during WidgetManager->Draw
  if (mIsDrawing || mShutdown) {
    return;
  }

  mImGuiManager->Frame();

  static uint32_t aRetryTick = 0;
  if (!mRenderer->Redraw(theClipRect)) {
    Renderer::gRenderingPreDrawError = false; // something wrong happened!!!
    if (!gIsFailing) {
      gIsFailing = true;
    }

    uint32_t const aTick = SDL_GetTicks();
    if ((mActive || (aTick - aRetryTick > 1000 && mIsPhysWindowed)) && (!mMinimized)) {
      aRetryTick = aTick;

      mWidgetManager->mImage = nullptr;

      SDL_DisplayID const aPrimaryDisplay = SDL_GetPrimaryDisplay();
      const SDL_DisplayMode *aMode = SDL_GetCurrentDisplayMode(aPrimaryDisplay);

      // Re-check resolution at this point, because we hit here when you change your resolution.
      if (aMode && (GetScreenWidth() >= aMode->w || mHeight >= aMode->h) && mIsWindowed) {
        if (mForceWindowed) {
          Popup("Please set your desktop color depth to 16 bit.");
          Shutdown();
          return;
        }
        mForceFullscreen = true;

        SwitchScreenMode(false, false);
        return;
      }

      InitRenderer();

      mWidgetManager->mImage = mRenderer->GetScreenImage();
      mWidgetManager->MarkAllDirty();

      mLastTime = Sexy::Platform::GetTicks();
    }
  } else {
    mUnicodeText->TrimCache();
    if (gIsFailing) {
      // gDebugStream << SDL_GetTicks() << " Redraw succeeded" << std::endl;
      gIsFailing = false;
      aRetryTick = 0;
    }
  }
}

bool SexyAppBase::DrawDirtyStuff() {
  SEXY_AUTO_PERF("SexyAppBase::DrawDirtyStuff");
  MTAutoDisallowRand const aDisallowRand;

  if (gIsFailing) // just try to reinit
  {
    Redraw(nullptr);
    mHasPendingDraw = false;
    mLastDrawWasEmpty = true;
    return false;
  }

  mDebugOverlay->Update();

  uint32_t const aStartTime = Sexy::Platform::GetTicks();

  mIsDrawing = true;
  bool const aDrewScreen = mWidgetManager->DrawScreen();
  mIsDrawing = false;

#if SEXY_USE_CONTROLLER
  if (mUsingGamepad) {
    SDL_HideCursor();
  }
#endif

  if ((aDrewScreen || (aStartTime - mLastDrawTick >= 1000)) && (static_cast<int>(aStartTime - mNextDrawTick) >= 0)) {
    mLastDrawWasEmpty = false;

    mDrawCount++;

    uint32_t const aMidTime = Sexy::Platform::GetTicks();

    mDrawTime += static_cast<int>(aMidTime - aStartTime);

    Graphics g(mRenderer->GetScreenImage());
    mDebugOverlay->Draw(g);

    uint32_t const aPreScreenBltTime = Sexy::Platform::GetTicks();
    mLastDrawTick = aPreScreenBltTime;

    Redraw(nullptr);

    // This is our one UpdateFTimeAcc if we are vsynched
    UpdateFTimeAcc();

    uint32_t const aEndTime = Sexy::Platform::GetTicks();

    mScreenBltTime = static_cast<int>(aEndTime - aPreScreenBltTime);

#ifdef _DEBUG
#endif

    if (mLoadingThreadStarted && (!mLoadingThreadCompleted)) {
      const auto aTotalTime = static_cast<int>(aEndTime - aStartTime);

      mNextDrawTick += 35 + std::max(aTotalTime, 15);

      if (static_cast<int>(aEndTime - mNextDrawTick) >= 0) {
        mNextDrawTick = aEndTime;
      }
    } else {
      mNextDrawTick = aEndTime;
    }

    mHasPendingDraw = false;

    return true;
  }
  mHasPendingDraw = false;
  mLastDrawWasEmpty = true;
  return false;
}
