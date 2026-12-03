#include <algorithm>
#include <cmath>
#include <cstdint>
#include <utility>

#include <SDL3/SDL_timer.h>

#include "Debug.hpp"
#include "Demo.hpp"
#include "Gamepad.hpp"
#include "MusicInterface.hpp"
#include "PerfTimer.hpp"
#include "Platform.hpp"
#include "SexyAppBase.hpp"
#include "WidgetManager.hpp"

using namespace Sexy;

void SexyAppBase::ClearUpdateBacklog(bool theRelaxForASecond) {
  mLastTimeCheck = Sexy::Platform::GetTicks();
  mUpdateFTimeAcc = 0.0;

  if (theRelaxForASecond) {
    mRelaxUpdateBacklogCount = 1000;
  }
}

void SexyAppBase::UpdateFrames() {
  mUpdateCount++;

  if (!mMinimized) {
    mWidgetManager->UpdateFrame();
  }

  mMusicInterface->Update();
  CleanSharedImages();

#if SEXY_USE_CONTROLLER
  for (int i = 0; i < MAX_GAMEPADS; i++) {
    if (mGamepads[i] != nullptr) {
      mGamepads[i]->UpdateStates(1.0f);
    }
  }
#endif
}

void SexyAppBase::DoUpdateFramesF(float theFrac) {
  if (mVSyncUpdates && (!mMinimized)) {
    mWidgetManager->UpdateFrameF(theFrac);
  }
}

bool SexyAppBase::DoUpdateFrames() {
  SEXY_AUTO_PERF("SexyAppBase::DoUpdateFrames");

  if (mDemo.IsPlaying()) {
    if (mLoadingThreadCompleted && (!mLoaded) && mDemo.mLoadingComplete) {
      mLoaded = true;
      Sexy::Platform::SetCurrentThreadPriorityNormal();
      mYieldMainThread = false;
      LoadingThreadCompleted();
    }

    // Commands of this update are handled before it
    if (mLoaded == mDemo.mLoadingComplete && !mDemo.IsUpToDate()) {
      UpdateFrames();
      return true;
    }

    return false;
  }
  if (mLoadingThreadCompleted && (!mLoaded)) {
    Sexy::Platform::SetCurrentThreadPriorityNormal();
    mLoaded = true;
    mYieldMainThread = false;
    LoadingThreadCompleted();

    if (mDemo.IsRecording()) {
      mDemo.WriteCommand(DemoCommand::LOADING_COMPLETE);
    }
  }

  UpdateFrames();
  return true;
}

void SexyAppBase::UpdateFTimeAcc() {
  uint32_t const aCurTime = Sexy::Platform::GetTicks();

  if (mLastTimeCheck != 0) {
    const auto aDeltaTime = static_cast<int>(aCurTime - mLastTimeCheck);

    mUpdateFTimeAcc = std::min(mUpdateFTimeAcc + aDeltaTime, 200.0);

    if (mRelaxUpdateBacklogCount > 0) {
      mRelaxUpdateBacklogCount = std::max(mRelaxUpdateBacklogCount - aDeltaTime, 0);
    }
  }

  mLastTimeCheck = aCurTime;
}

// Runs the updates that belong to one drawn frame after its first one.
void SexyAppBase::FinishFrameUpdates(double theUpdatesPerUpdateF) {
  mPendingUpdatesAcc += theUpdatesPerUpdateF;
  mPendingUpdatesAcc -= 1.0;
  ProcessSafeDeleteList();

  // Process any extra updates
  while (mPendingUpdatesAcc >= 1.0) {
    // These should just be IDLE commands we have to clear out
    ProcessDemo();

    ++mNonDrawCount;
    bool aHasRealUpdate = DoUpdateFrames();
    DebugAssert([&] { return aHasRealUpdate; });

    if (!aHasRealUpdate) {
      break;
    }

    ProcessSafeDeleteList();
    mPendingUpdatesAcc -= 1.0;
  }

  DoUpdateFramesF(static_cast<float>(theUpdatesPerUpdateF));
  ProcessSafeDeleteList();
}

// This test fails if we're in fullscreen and "don't vsync" has been forced
// in Advanced settings up Display Properties
void SexyAppBase::TestVSync(uint32_t theTick) {
  mVSyncBrokenTestUpdates++;
  if (mVSyncBrokenTestUpdates < static_cast<uint32_t>((1000 + mFrameTime - 1) / mFrameTime)) {
    return;
  }

  // It has to be running 33% fast to be "broken" (25% = 1/0.800)
  if (theTick - mVSyncBrokenTestStartTick <= 800) {
    // The test has to fail 3 times in a row before we decide that
    //  vsync is broken overall
    mVSyncBrokenCount++;
    if (mVSyncBrokenCount >= 3) {
      mVSyncBroken = true;
    }
  } else {
    mVSyncBrokenCount = 0;
  }

  mVSyncBrokenTestStartTick = theTick;
  mVSyncBrokenTestUpdates = 0;
}

// Returns whether it was time for an update.
bool SexyAppBase::StartFrameUpdate(const FrameTiming &theTiming, uint32_t theTick) {
  // mNonDrawCount is used to make sure we draw the screen at least
  // 10 times per second, even if it means we have to slow down
  // the updates to make it draw 10 times per second in "game time"
  if (++mNonDrawCount >= static_cast<int>(ceil(10 * mUpdateMultiplier)) && mLoaded) {
    return false;
  }

  // Synch'ed to vertical refresh, so update as soon as possible after draw
  bool const aDoUpdate = theTiming.mIsVSynched
                             ? !mHasPendingDraw || mUpdateFTimeAcc >= static_cast<int>(theTiming.mFrameTime * 0.75)
                             : mUpdateFTimeAcc >= theTiming.mFrameTime;
  if (!aDoUpdate) {
    return false;
  }

  if (!mDemo.IsPlaying() && mUpdateMultiplier == 1.0) {
    TestVSync(theTick);
  }

  if (DoUpdateFrames()) {
    mUpdateAppState = UPDATESTATE_PROCESS_2;
  }

  mHasPendingDraw = true;
  return true;
}

void SexyAppBase::FinishFrameUpdate(const FrameTiming &theTiming) {
  mUpdateAppState = UPDATESTATE_PROCESS_DONE;
  FinishFrameUpdates(theTiming.mUpdatesPerUpdateF);

  // Don't let mUpdateFTimeAcc dip below 0
  //  Subtract an extra 0.2ms, because sometimes refresh rates have some
  //  fractional component that gets truncated, and it's better to take off
  //  too much to keep our timing tending toward occuring right after
  //  redraws
  if (theTiming.mIsVSynched) {
    mUpdateFTimeAcc = std::max(mUpdateFTimeAcc - theTiming.mFrameTime - 0.2f, 0.0);
  } else {
    mUpdateFTimeAcc -= theTiming.mFrameTime;
  }

  if (mRelaxUpdateBacklogCount > 0) {
    mUpdateFTimeAcc = 0;
  }
}

SexyAppBase::FrameTiming SexyAppBase::GetFrameTiming() const {
  FrameTiming aTiming;
  aTiming.mIsVSynched = !mDemo.IsPlaying() && mVSyncUpdates && !mLastDrawWasEmpty && !mVSyncBroken;
  if (mVSyncUpdates) {
    aTiming.mFrameTime = (1000.0 / mSyncRefreshRate) / mUpdateMultiplier;
    aTiming.mUpdatesPerUpdateF = static_cast<float>(1000.0 / (mFrameTime * mSyncRefreshRate));
  } else {
    aTiming.mFrameTime = mFrameTime / mUpdateMultiplier;
  }
  return aTiming;
}

bool SexyAppBase::Process(bool theAllowSleep) {
  if (mLoadingFailed) {
    Shutdown();
  }

  const FrameTiming aTiming = GetFrameTiming();

  if (mPaused || mUpdateMultiplier <= 0) {
    mUpdateAppState = UPDATESTATE_PROCESS_DONE;
    if (theAllowSleep) {
      SDL_Delay(mFrameTime);
    }

    ProcessSafeDeleteList();
    return true;
  }

  const uint32_t aStartTime = Sexy::Platform::GetTicks();
  int aCumSleepTime = 0;

  // When we are VSynching, only calculate this FTimeAcc right after drawing
  if (!aTiming.mIsVSynched) {
    UpdateFTimeAcc();
  }

  bool aDidUpdate = false;
  if (mUpdateAppState == UPDATESTATE_PROCESS_1) {
    aDidUpdate = StartFrameUpdate(aTiming, aStartTime);
  } else if (mUpdateAppState == UPDATESTATE_PROCESS_2) {
    FinishFrameUpdate(aTiming);
    aDidUpdate = true;
  }

  if (!aDidUpdate) {
    mUpdateAppState = UPDATESTATE_PROCESS_DONE;
    mNonDrawCount = 0;

    // Let us take into account the time it took to draw dirty stuff
    const double aRemainingMs = aTiming.mFrameTime - mUpdateFTimeAcc;
    if (mHasPendingDraw) {
      DrawDirtyStuff();
    } else if (aRemainingMs > 0.25) {
      if (!theAllowSleep) {
        return false;
      }

      // Wait till next processing cycle using sub-ms precision to avoid busy-spin
      ++mSleepCount;
      SDL_DelayNS(static_cast<uint64_t>(aRemainingMs * 1000000.0));

      aCumSleepTime += static_cast<int>(aRemainingMs);
    }
  }

  if (mYieldMainThread) {
    // This is to make sure that the title screen doesn't take up any more than
    // 1/3 of the processor time

    uint32_t const anEndTime = Sexy::Platform::GetTicks();
    const int anElapsedTime = static_cast<int>(anEndTime - aStartTime) - aCumSleepTime;
    int const aLoadingYieldSleepTime = std::min(250, (anElapsedTime * 2) - aCumSleepTime);

    if (aLoadingYieldSleepTime >= 0) {
      if (!theAllowSleep) {
        return false;
      }

      SDL_Delay(aLoadingYieldSleepTime);
    }
  }

  ProcessSafeDeleteList();
  return true;
}

void SexyAppBase::DoMainLoop() {
  while (!mShutdown) {
    if (mExitToTop) {
      mExitToTop = false;
    }
    UpdateApp();
  }
}

bool SexyAppBase::UpdateAppStep(bool *theUpdated) {
  if (theUpdated != nullptr) {
    *theUpdated = false;
  }

  if (mExitToTop) {
    return false;
  }

  if (mUpdateAppState == UPDATESTATE_PROCESS_DONE) {
    mUpdateAppState = UPDATESTATE_MESSAGES;
  }

  mUpdateAppDepth++;

  // We update in two stages to avoid doing a Process if our loop termination
  //  condition has already been met by processing windows messages
  if (mUpdateAppState == UPDATESTATE_MESSAGES) {
    SDL_Event anEvent;
    while (SDL_PollEvent(&anEvent) && !mShutdown) {
      bool aPushMessage = true;
      if (!mDeferredMessages.empty()) {
        // Don't add any more messages after WM_CLOSE
        const SDL_Event &aMsg = mDeferredMessages.back().mEvent;

        if (aMsg.type == SDL_EVENT_QUIT) {
          aPushMessage = false;
        }
      }

      if (aPushMessage) {
        DeferredMessage aMessage{anEvent, {}};
        if (anEvent.type == SDL_EVENT_TEXT_INPUT) {
          if (anEvent.text.text != nullptr) {
            aMessage.mText.emplace(anEvent.text.text);
          }
          aMessage.mEvent.text.text = nullptr;
        }
        mDeferredMessages.push_back(std::move(aMessage));
      }
      if (anEvent.type == SDL_EVENT_QUIT) {
        CloseRequestAsync();
        break;
      }
    }

    ProcessDemo();
    if (!ProcessDeferredMessages()) {
      mUpdateAppState = UPDATESTATE_PROCESS_1;
    }
  } else {
    // Process changes state by itself
    if (mStepMode != 0) {
      if (mStepMode == 2) {
        SDL_Delay(mFrameTime);
        mUpdateAppState = UPDATESTATE_PROCESS_DONE; // skip actual update until next step
      } else {
        mStepMode = 2;
        DoUpdateFrames();
        DoUpdateFramesF(1.0f);
        DrawDirtyStuff();
      }
    } else {
      int const anOldUpdateCnt = mUpdateCount;
      Process(true);
      if (theUpdated != nullptr) {
        *theUpdated = mUpdateCount != anOldUpdateCnt;
      }
    }
  }

  mUpdateAppDepth--;

  return true;
}

bool SexyAppBase::UpdateApp() {
  bool aUpdated = false;
  for (;;) {
    if (!UpdateAppStep(&aUpdated)) {
      return false;
    }
    if (aUpdated) {
      return true;
    }
  }
}
