#include <algorithm>
#include <cstdint>
#include <memory>

#include "Common.hpp"
#include "Image.hpp"
#include "Rect.hpp"
#include "Renderer.hpp"
#include "SexyAppBase.hpp"
#include "WidgetManager.hpp"
#include "Window.hpp"

using namespace Sexy;

void SexyAppBase::MakeWindow() {
  if (mWindow != nullptr) {
    // The OpenGL context needs the window
    if (mRenderer != nullptr) {
      mRenderer->Cleanup();
    }
    mWindow.reset();
    mWidgetManager->mImage = nullptr;
  }

  mWindow = std::make_unique<Window>(this);

  SDL_StartTextInput(mWindow->mInternalWindow);

  if (mDemo.IsPlaying() || (mIsWindowed && !mFullScreenWindow)) {
    if (mSavedWindowedSize.mX != -1) {
      SDL_SetWindowSize(mWindow->mInternalWindow, mSavedWindowedSize.mWidth, mSavedWindowedSize.mHeight);

      SDL_SetWindowPosition(mWindow->mInternalWindow, mSavedWindowedSize.mX, mSavedWindowedSize.mY);

      mPreferredSize = mSavedWindowedSize;
      mSavedWindowedSize = Rect(-1, -1, -1, -1);
    } else {
      SDL_Rect aUsableBounds{};
      SDL_GetDisplayUsableBounds(SDL_GetDisplayForWindow(mWindow->mInternalWindow), &aUsableBounds);

      int const aWidth = (mPreferredSize.mWidth == -1) ? GetScreenWidth() : mPreferredSize.mWidth;

      int const aHeight = (mPreferredSize.mHeight == -1) ? mHeight : mPreferredSize.mHeight;

      if (aUsableBounds.w <= aWidth || aUsableBounds.h <= aHeight) {
        SDL_MaximizeWindow(mWindow->mInternalWindow);
      }

      int aPlaceX = aUsableBounds.x + (aUsableBounds.w - aWidth) / 2;
      int aPlaceY = aUsableBounds.y + static_cast<int>((aUsableBounds.h - aHeight) * 0.382f);

      if (mPreferredSize.mX != -1) {
        aPlaceX = mPreferredSize.mX;
        aPlaceY = mPreferredSize.mY;

        int const aSpacing = 4;

        int const aMinX = aUsableBounds.x + aSpacing;
        int const aMinY = aUsableBounds.y + aSpacing;

        int aMaxX = aUsableBounds.x + aUsableBounds.w - aWidth - aSpacing;
        int aMaxY = aUsableBounds.y + aUsableBounds.h - aHeight - aSpacing;
        aMaxX = std::max(aMinX, aMaxX);

        aMaxY = std::max(aMinY, aMaxY);
        aPlaceX = std::clamp(aPlaceX, aMinX, aMaxX);
        aPlaceY = std::clamp(aPlaceY, aMinY, aMaxY);
      }

      SDL_SetWindowSize(mWindow->mInternalWindow, aWidth, aHeight);

      SDL_SetWindowPosition(mWindow->mInternalWindow, aPlaceX, aPlaceY);

      mSavedWindowedSize = Rect(aPlaceX, aPlaceY, aWidth, aHeight);
    }
    mIsPhysWindowed = true;
  } else {
    mIsPhysWindowed = false;
  }
  SDL_SetWindowFocusable(mWindow->mInternalWindow, true);

  SDL_PropertiesID const aProps = SDL_GetWindowProperties(mWindow->mInternalWindow);
  SDL_SetPointerProperty(aProps, "sexyappframework.userdata", this);

  if (mRenderer == nullptr) {
    mRenderer = std::make_unique<Renderer>(this);
  }

  if (InitRenderer() == 0) {
    MsgBox("The game needs OpenGL 3.3 or newer.", "Engine Error", SexyMessageBoxFlags::MESSAGEBOX_ERROR);
    DoExit(1);
  }

  bool aIsActive = mActive;
  mActive = ((SDL_GetWindowFlags(mWindow->mInternalWindow) & SDL_WINDOW_INPUT_FOCUS) != 0u);

  mPhysMinimized = false;
  if (mMinimized) {
    if (mMuteOnLostFocus) {
      Unmute(true);
    }

    mMinimized = false;
    aIsActive = mActive; // set this here so we don't call RehupFocus again.
    RehupFocus();
  }

  if (aIsActive != mActive) {
    RehupFocus();
  }

  mWidgetManager->mImage = mRenderer->GetScreenImage();
  mWidgetManager->MarkAllDirty();
}

void SexyAppBase::SwitchScreenMode(bool theWantWindowed, bool theForce) {
  if (mIsWindowed) {
    SDL_GetWindowSize(mWindow->mInternalWindow, &mSavedWindowedSize.mWidth, &mSavedWindowedSize.mHeight);

    SDL_GetWindowPosition(mWindow->mInternalWindow, &mSavedWindowedSize.mX, &mSavedWindowedSize.mY);
  }

  if (mForceFullscreen) {
    theWantWindowed = false;
  }

  if (mIsWindowed == theWantWindowed && !theForce) {
    return;
  }

  // Always make the app windowed when playing demos, in order to
  //  make it easier to track down bugs.  We place this after the
  //  sanity check just so things get re-initialized and stuff

  mIsWindowed = theWantWindowed;

  MakeWindow();

  mLastTime = GetTicks();
}

void SexyAppBase::SwitchScreenMode() {
  SwitchScreenMode(mIsWindowed, true);
}

void SexyAppBase::EnforceCursor() {
#if SEXY_USE_CONTROLLER
  // While a gamepad is active, always keep the hardware cursor hidden.
  // This guard must wrap ALL SDL_ShowCursor() calls below, not just the early-return,
  // because the game can reach EnforceCursor from widget hover/focus paths.
  if (mUsingGamepad) {
    SDL_HideCursor();
    return;
  }
#endif

  bool aWantSysCursor = true;
  SDL_SystemCursor aNativeCursor = SDL_SYSTEM_CURSOR_DEFAULT;

  switch (mCursorNum) {
  case CURSOR_HAND:
    aNativeCursor = SDL_SYSTEM_CURSOR_POINTER;
    break;
  case CURSOR_DRAGGING:
    aNativeCursor = SDL_SYSTEM_CURSOR_MOVE;
    break;
  case CURSOR_TEXT:
    aNativeCursor = SDL_SYSTEM_CURSOR_TEXT;
    break;
  case CURSOR_CIRCLE_SLASH:
    aNativeCursor = SDL_SYSTEM_CURSOR_NOT_ALLOWED;
    break;
  case CURSOR_SIZEALL:
    aNativeCursor = SDL_SYSTEM_CURSOR_MOVE;
    break;
  case CURSOR_SIZENESW:
    aNativeCursor = SDL_SYSTEM_CURSOR_NESW_RESIZE;
    break;
  case CURSOR_SIZENS:
    aNativeCursor = SDL_SYSTEM_CURSOR_NS_RESIZE;
    break;
  case CURSOR_SIZENWSE:
    aNativeCursor = SDL_SYSTEM_CURSOR_NWSE_RESIZE;
    break;
  case CURSOR_SIZEWE:
    aNativeCursor = SDL_SYSTEM_CURSOR_EW_RESIZE;
    break;
  case CURSOR_WAIT:
    aNativeCursor = SDL_SYSTEM_CURSOR_WAIT;
    break;
  case CURSOR_NONE:
    SDL_HideCursor();
    return;
  case CURSOR_POINTER:
  default:
    break;
  }

  if (mSEHOccured || (!mMouseIn)) {
    if (mSystemCursors[SDL_SYSTEM_CURSOR_DEFAULT]) {
      SDL_SetCursor(mSystemCursors[SDL_SYSTEM_CURSOR_DEFAULT].get());
    }
    SDL_ShowCursor();
  } else {
    if (mCursorNum < 0 || mCursorNum >= NUM_CURSORS || (mCursorImages[mCursorNum] == nullptr) ||
        ((!mDemo.IsPlaying()) && (!mCustomCursorsEnabled))) {
      if (mSystemCursors[aNativeCursor]) {
        SDL_SetCursor(mSystemCursors[aNativeCursor].get());
      }
      SDL_ShowCursor();
    } else {
      if (!mCachedCursors[mCursorNum]) {
        SDL_Surface *aSurface =
            SDL_CreateSurfaceFrom(mCursorImages[mCursorNum]->mWidth, mCursorImages[mCursorNum]->mHeight,
                                  SDL_PIXELFORMAT_ARGB8888, mCursorImages[mCursorNum]->GetBits(),
                                  mCursorImages[mCursorNum]->mWidth * static_cast<int>(sizeof(uint32_t)));

        SDL_Cursor *aCursor = SDL_CreateColorCursor(aSurface, 0, 0);
        mCachedCursors[mCursorNum].reset(aCursor);

        SDL_DestroySurface(aSurface);
      }
      if (mCachedCursors[mCursorNum]) {
        SDL_SetCursor(mCachedCursors[mCursorNum].get());
      }
      SDL_ShowCursor();
      aWantSysCursor = false;
    }
  }

  mSysCursor = aWantSysCursor;
}
