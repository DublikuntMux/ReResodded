#include <algorithm>
#include <cmath>
#include <cstdint>
#include <memory>
#include <string_view>
#include <utility>

#include "Buffer.hpp"
#include "Common.hpp"
#include "Debug.hpp"
#include "Demo.hpp"
#include "Gamepad.hpp"
#include "ImGui/ImGuiManager.hpp"
#include "KeyCodes.hpp"
#include "Point.hpp"
#include "Rect.hpp"
#include "Renderer.hpp"
#include "SexyAppBase.hpp"
#include "WidgetManager.hpp"
#include "Window.hpp"

using namespace Sexy;

namespace {

// The button number used by widgets and demos: 1 is left, -1 is right, 3 is middle.
int GetButtonNumber(uint8_t theSDLButton) {
  switch (theSDLButton) {
  case SDL_BUTTON_LEFT:
    return 1;
  case SDL_BUTTON_RIGHT:
    return -1;
  case SDL_BUTTON_MIDDLE:
    return 3;
  default:
    return 0;
  }
}

} // namespace

bool SexyAppBase::IsMainWindowEvent(const SDL_Event &theEvent) const {
  return SDL_GetWindowFromEvent(&theEvent) == mWindow->mInternalWindow;
}

void SexyAppBase::RecordDemoMouseEvent(const SDL_Event &theEvent) {
  Buffer &aBuffer = mDemo.mBuffer;
  const Point aPos(static_cast<int>(theEvent.button.x), static_cast<int>(theEvent.button.y));
  const Point aDiff = aPos - mDemo.mLastMousePos;
  if (abs(aDiff.mX) >= 32 || abs(aDiff.mY) >= 32) {
    mDemo.WriteCommand(DemoCommand::MOUSE_POSITION);
    aBuffer.WriteNumBits(aPos.mX, 12);
    aBuffer.WriteNumBits(aPos.mY, 12);
  } else if (aDiff != Point(0, 0)) {
    mDemo.WriteShortCommand(ShortDemoCommand::MOUSE_MOVE);
    aBuffer.WriteNumBits(aDiff.mX, 6);
    aBuffer.WriteNumBits(aDiff.mY, 6);
  }

  const int aBtnNum = GetButtonNumber(theEvent.button.button);
  if (aBtnNum != 0) {
    mDemo.WriteShortCommand(ShortDemoCommand::MOUSE_BUTTON);
    aBuffer.WriteNumBits(theEvent.type == SDL_EVENT_MOUSE_BUTTON_DOWN ? 1 : 0, 1);
    aBuffer.WriteNumBits(aBtnNum, 3);
  }

  mDemo.mLastMousePos = aPos;
}

void SexyAppBase::RecordDemoEvent(const SDL_Event &theEvent) {
  switch (theEvent.type) {
  case SDL_EVENT_WINDOW_FOCUS_LOST:
  case SDL_EVENT_WINDOW_FOCUS_GAINED:
    if (IsMainWindowEvent(theEvent)) {
      mDemo.WriteCommand(DemoCommand::ACTIVATE_APP);
      mDemo.mBuffer.WriteNumBits((theEvent.type != SDL_EVENT_WINDOW_FOCUS_LOST) ? 1 : 0, 1);
    }
    break;
  case SDL_EVENT_WINDOW_MAXIMIZED:
  case SDL_EVENT_WINDOW_MINIMIZED:
    mDemo.WriteCommand(DemoCommand::SIZE);
    mDemo.mBuffer.WriteBoolean(theEvent.type == SDL_EVENT_WINDOW_MINIMIZED);
    break;
  case SDL_EVENT_MOUSE_MOTION:
  case SDL_EVENT_MOUSE_BUTTON_DOWN:
  case SDL_EVENT_MOUSE_BUTTON_UP:
    RecordDemoMouseEvent(theEvent);
    break;
  case SDL_EVENT_MOUSE_WHEEL:
    mDemo.WriteCommand(DemoCommand::MOUSE_WHEEL);
    mDemo.mBuffer.WriteNumBits(static_cast<int>(theEvent.wheel.y), 8);
    break;
  case SDL_EVENT_KEY_DOWN:
  case SDL_EVENT_KEY_UP:
    mDemo.WriteCommand(theEvent.type == SDL_EVENT_KEY_DOWN ? DemoCommand::KEY_DOWN : DemoCommand::KEY_UP);
    mDemo.mBuffer.WriteNumBits(static_cast<int>(theEvent.key.key), 8);
    break;
  case SDL_EVENT_TEXT_INPUT:
    mDemo.WriteCommand(DemoCommand::KEY_CHAR);
    mDemo.mBuffer.WriteNumBits(static_cast<int>(sizeof(SexyChar) == 2), 1);
    if (theEvent.text.text != nullptr) {
      mDemo.mBuffer.WriteNumBits(static_cast<int>(theEvent.text.text[0]), sizeof(SexyChar) * 8);
    } else {
      mDemo.mBuffer.WriteNumBits(0, sizeof(SexyChar) * 8);
    }
    break;
  case SDL_EVENT_QUIT:
    if (IsMainWindowEvent(theEvent)) {
      mDemo.WriteCommand(DemoCommand::CLOSE);
    }
    break;
  }
}

void SexyAppBase::HandleFocusEvent(bool theHasFocus) {
  if (theHasFocus) {
    if (gInAssert || mSEHOccured || mShutdown) {
      return;
    }

    mActive = true;
    RehupFocus();
    if (!mIsWindowed) {
      mWidgetManager->MarkAllDirty();
    }
    if (mIsOpeningURL) {
      mIsOpeningURL = false;
      URLOpenFailed(mOpeningURL);
    }
    return;
  }

  mActive = false;
  RehupFocus();
  if (mIsOpeningURL) {
    mIsOpeningURL = false;
    URLOpenSucceeded(mOpeningURL);
  }
}

void SexyAppBase::HandleWindowEvent(const SDL_Event &theEvent) {
  switch (theEvent.type) {
  case SDL_EVENT_WINDOW_FOCUS_GAINED:
  case SDL_EVENT_WINDOW_FOCUS_LOST:
    HandleFocusEvent(theEvent.type == SDL_EVENT_WINDOW_FOCUS_GAINED);
    break;
  case SDL_EVENT_WINDOW_MINIMIZED:
    mMinimized = true;
    RehupFocus();
    break;
  case SDL_EVENT_WINDOW_MAXIMIZED:
  case SDL_EVENT_WINDOW_RESTORED:
    mMinimized = false;
    RehupFocus();
    mWidgetManager->MarkAllDirty();
    break;
  case SDL_EVENT_WINDOW_MOVED:
    if (IsMainWindowEvent(theEvent) && mIsWindowed) {
      mPreferredSize.mX = theEvent.window.data1;
      mPreferredSize.mY = theEvent.window.data2;
    }
    break;
  case SDL_EVENT_WINDOW_RESIZED:
    if (IsMainWindowEvent(theEvent) && !mShutdown) {
      mPreferredSize.mWidth = theEvent.window.data1;
      mPreferredSize.mHeight = theEvent.window.data2;
      mMinimized = (SDL_GetWindowFlags(mWindow->mInternalWindow) & SDL_WINDOW_MINIMIZED) != 0;

      if (!mMinimized) {
        mWidgetManager->MarkAllDirty();
      }
      RehupFocus();
      mRenderer->UpdateViewport();
      mWidgetManager->Resize(mScreenBounds, mRenderer->mPresentationRect);
    }
    break;
  case SDL_EVENT_WINDOW_DISPLAY_CHANGED:
    mWidgetManager->SysColorChangedAll();
    mWidgetManager->MarkAllDirty();
    break;
  }
}

// Sends the mouse to a window position. Returns false if it is outside the drawn area.
bool SexyAppBase::MoveMouseTo(int &theX, int &theY) {
  const Rect &aRect = mRenderer->mPresentationRect;
  if (theX < aRect.mX || theX >= aRect.mX + aRect.mWidth || theY < aRect.mY || theY >= aRect.mY + aRect.mHeight ||
      theX <= 0 || theY <= 0) {
    return false;
  }

  mWidgetManager->RemapMouse(theX, theY);
  mLastUserInputTick = mLastTimerTime;
  mWidgetManager->MouseMove(theX, theY);
  return true;
}

void SexyAppBase::HandleMouseMotionEvent(const SDL_MouseMotionEvent &theEvent) {
  if (gInAssert || mSEHOccured) {
    return;
  }

#if SEXY_USE_CONTROLLER
  if (mUsingGamepad) {
    // If this is genuine physical mouse movement (SDL flags SDL_MOUSEMOTION_RELATIVE
    // as relative==true for mouse warp injections), revert to mouse mode.
    // SDL3 sets event.motion.which == SDL_TOUCH_MOUSEID for touch/synthetic events.
    bool const aIsPhysical = theEvent.which != SDL_TOUCH_MOUSEID && (std::abs(theEvent.xrel) > 2 || std::abs(theEvent.yrel) > 2);
    if (!aIsPhysical) {
      return;
    }

    mUsingGamepad = false;
    EnforceCursor();
  }
#endif

  auto x = static_cast<int>(theEvent.x);
  auto y = static_cast<int>(theEvent.y);
  if (MoveMouseTo(x, y) && !mMouseIn) {
    mMouseIn = true;
    EnforceCursor();
  }
}

void SexyAppBase::HandleMouseButtonEvent(const SDL_MouseButtonEvent &theEvent) {
  if (gInAssert || mSEHOccured) {
    return;
  }

#if SEXY_USE_CONTROLLER
  // Do NOT revert to mouse mode on a button event alone — SDL3 on Windows
  // can fire synthetic button events without any physical mouse movement.
  // We switch back only when actual motion is detected (see HandleMouseMotionEvent).
  if (mUsingGamepad) {
    return;
  }
#endif

  auto x = static_cast<int>(theEvent.x);
  auto y = static_cast<int>(theEvent.y);
  if (!MoveMouseTo(x, y)) {
    return;
  }

  if (!mMouseIn) {
    if (mDemo.IsRecording()) {
      mDemo.WriteCommand(DemoCommand::MOUSE_ENTER);
    }

    mMouseIn = true;
    EnforceCursor();
  }

  int const aBtnCode = GetButtonNumber(theEvent.button);
  if (theEvent.type == SDL_EVENT_MOUSE_BUTTON_DOWN) {
    mWidgetManager->MouseDown(x, y, aBtnCode);
  } else {
    mWidgetManager->MouseUp(x, y, aBtnCode);
  }
}

void SexyAppBase::HandleKeyEvent(const SDL_KeyboardEvent &theEvent) {
  KeyCode const aKeyCode = GetKeyCodeFromSDLKeycode(theEvent.key);
  mLastUserInputTick = mLastTimerTime;

  if (theEvent.type == SDL_EVENT_KEY_UP) {
    mWidgetManager->KeyUp(aKeyCode);
  } else if (!mDebugKeysEnabled || !DebugKeyDown(static_cast<int>(aKeyCode))) {
    mWidgetManager->KeyDown(aKeyCode);
  }
}

void SexyAppBase::HandleTextInputEvent(const SDL_TextInputEvent &theEvent) {
  mLastUserInputTick = mLastTimerTime;
  if (theEvent.text == nullptr) {
    return;
  }

  std::string_view const aText = theEvent.text;
  const auto anEnd = utf8::find_invalid(aText.begin(), aText.end());
  for (auto anItr = aText.begin(); anItr != anEnd;) {
    mWidgetManager->KeyChar(static_cast<SexyChar>(utf8::unchecked::next(anItr)));
  }
}

#if SEXY_USE_CONTROLLER
void SexyAppBase::HandleGamepadEvent(const SDL_Event &theEvent) {
  switch (theEvent.type) {
  case SDL_EVENT_GAMEPAD_BUTTON_DOWN:
    mUsingGamepad = true;
    break;
  case SDL_EVENT_GAMEPAD_AXIS_MOTION:
    if (mGamepads[0] != nullptr && fabsf(theEvent.gaxis.value / 32767.0f) > mGamepads[0]->mWeight) {
      mUsingGamepad = true;
    }
    break;
  case SDL_EVENT_GAMEPAD_ADDED: {
    const auto aSlot = std::ranges::find(mGamepads, nullptr, &std::unique_ptr<Gamepad>::get);
    if (aSlot != mGamepads.end()) {
      *aSlot = std::make_unique<Gamepad>();
      (*aSlot)->SetDeviceID(theEvent.gdevice.which);
    }
    break;
  }
  case SDL_EVENT_GAMEPAD_REMOVED: {
    const auto aSlot = std::ranges::find_if(mGamepads, [&](const std::unique_ptr<Gamepad> &theGamepad) {
      return theGamepad != nullptr && theGamepad->GetDeviceID() == theEvent.gdevice.which;
    });
    if (aSlot != mGamepads.end()) {
      aSlot->reset();
    }
    break;
  }
  }
}
#endif

void SexyAppBase::HandleEvent(const SDL_Event &theEvent) {
  switch (theEvent.type) {
  case SDL_EVENT_MOUSE_MOTION:
    HandleMouseMotionEvent(theEvent.motion);
    break;
  case SDL_EVENT_MOUSE_BUTTON_DOWN:
  case SDL_EVENT_MOUSE_BUTTON_UP:
    HandleMouseButtonEvent(theEvent.button);
    break;
  case SDL_EVENT_MOUSE_WHEEL:
#if SEXY_USE_CONTROLLER
    if (mUsingGamepad) {
      break; // Ignore mouse wheel while gamepad is active to prevent cursor flicker
    }
#endif
    mWidgetManager->MouseWheel(static_cast<int>(theEvent.wheel.y));
    break;
  case SDL_EVENT_KEY_DOWN:
  case SDL_EVENT_KEY_UP:
    HandleKeyEvent(theEvent.key);
    break;
  case SDL_EVENT_TEXT_INPUT:
    HandleTextInputEvent(theEvent.text);
    break;
  default:
    HandleWindowEvent(theEvent);
#if SEXY_USE_CONTROLLER
    HandleGamepadEvent(theEvent);
#endif
    break;
  }
}

bool SexyAppBase::ProcessDeferredMessages() {
  while (!mDeferredMessages.empty()) {
    DeferredMessage aMessage = std::move(mDeferredMessages.front());
    mDeferredMessages.pop_front();
    SDL_Event &anEvent = aMessage.mEvent;
    if (anEvent.type == SDL_EVENT_TEXT_INPUT && aMessage.mText) {
      anEvent.text.text = aMessage.mText->c_str();
    }

    ImGui_ImplSDL3_ProcessEvent(&anEvent);
    if (ImGui::GetIO().WantCaptureMouse) {
      break;
    }
    if (mDemo.IsRecording() && !mShutdown) {
      RecordDemoEvent(anEvent);
    }

    if (!mDemo.IsPlaying()) {
      HandleEvent(anEvent);
    }

    // Closing the game must bypass all demo calls, otherwise we will get
    //  all sorts of weird asserts because we are changing
    //  program flow
    if (anEvent.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED || anEvent.type == SDL_EVENT_QUIT) {
      mDemo.Abandon();
      Shutdown();
    }
  }

  return !mDeferredMessages.empty();
}

void SexyAppBase::PlayShortDemoCommand(ShortDemoCommand theCommand) {
  Buffer const &aBuffer = mDemo.mBuffer;
  Point &aMousePos = mDemo.mLastMousePos;
  switch (theCommand) {
  case ShortDemoCommand::MOUSE_MOVE: {
    const int aDeltaX = aBuffer.ReadNumBits(6, true);
    const int aDeltaY = aBuffer.ReadNumBits(6, true);
    aMousePos += Point(aDeltaX, aDeltaY);
    mWidgetManager->MouseMove(aMousePos.mX, aMousePos.mY);
    break;
  }
  case ShortDemoCommand::MOUSE_BUTTON: {
    const bool aDown = aBuffer.ReadNumBits(1, false) != 0;
    const int aBtnNum = aBuffer.ReadNumBits(3, true);
    if (aDown) {
      mWidgetManager->MouseDown(aMousePos.mX, aMousePos.mY, aBtnNum);
    } else {
      mWidgetManager->MouseUp(aMousePos.mX, aMousePos.mY, aBtnNum);
    }
    break;
  }
  }
}

void SexyAppBase::PlayDemoWindowSize(bool theIsMinimized) {
  if (!mShutdown && theIsMinimized != mMinimized) {
    mMinimized = theIsMinimized;

    // We don't want any sounds (or music) playing while its minimized
    if (mMinimized) {
      Mute(true);
    } else {
      Unmute(true);
      mWidgetManager->MarkAllDirty();
    }
  }

  RehupFocus();
}

void SexyAppBase::PlayDemoCommand(DemoCommand theCommand) {
  Buffer const &aBuffer = mDemo.mBuffer;
  switch (theCommand) {
  case DemoCommand::MOUSE_POSITION:
    mDemo.mLastMousePos.mX = aBuffer.ReadNumBits(12, false);
    mDemo.mLastMousePos.mY = aBuffer.ReadNumBits(12, false);
    mWidgetManager->MouseMove(mDemo.mLastMousePos.mX, mDemo.mLastMousePos.mY);
    break;
  case DemoCommand::ACTIVATE_APP:
    mActive = aBuffer.ReadNumBits(1, false) != 0;
    RehupFocus();
    if (mActive && !mIsWindowed) {
      mWidgetManager->MarkAllDirty();
    }
    if (mIsOpeningURL && !mActive) {
      URLOpenSucceeded(mOpeningURL);
    }
    break;
  case DemoCommand::SIZE:
    PlayDemoWindowSize(aBuffer.ReadBoolean());
    break;
  case DemoCommand::MOUSE_WHEEL:
    mWidgetManager->MouseWheel(aBuffer.ReadNumBits(8, true));
    break;
  case DemoCommand::KEY_DOWN:
    mWidgetManager->KeyDown(static_cast<KeyCode>(aBuffer.ReadNumBits(8, false)));
    break;
  case DemoCommand::KEY_UP:
    mWidgetManager->KeyUp(static_cast<KeyCode>(aBuffer.ReadNumBits(8, false)));
    break;
  case DemoCommand::KEY_CHAR: {
    const int aNumBytes = aBuffer.ReadNumBits(1, false) + 1;
    mWidgetManager->KeyChar(static_cast<SexyChar>(aBuffer.ReadNumBits(8 * aNumBytes, false)));
    break;
  }
  case DemoCommand::CLOSE:
    Shutdown();
    break;
  case DemoCommand::MOUSE_ENTER:
    mMouseIn = true;
    EnforceCursor();
    break;
  case DemoCommand::MOUSE_EXIT:
    mWidgetManager->MouseExit(mDemo.mLastMousePos.mX, mDemo.mLastMousePos.mY);
    mMouseIn = false;
    EnforceCursor();
    break;
  case DemoCommand::LOADING_COMPLETE:
    mDemo.mLoadingComplete = true;
    break;
  case DemoCommand::VIDEO_DATA:
    mIsWindowed = aBuffer.ReadBoolean();
    mSyncRefreshRate = aBuffer.ReadByte();
    break;
  case DemoCommand::IDLE:
    break;
  default:
    DebugAssert([] { return false; }, "Invalid demo command");
    break;
  }
}

void SexyAppBase::ProcessDemo() {
  if (!mDemo.IsPlaying()) {
    return;
  }

  // At end of demo buffer?  How dare you!
  DebugAssert([&] { return !mDemo.mBuffer.AtEnd(); });

  while (!mShutdown && mDemo.HasCommandsNow()) {
    if (!mDemo.PrepareCommand()) {
      continue;
    }

    mDemo.FinishCommand();
    if (mDemo.IsShortCommand()) {
      PlayShortDemoCommand(mDemo.GetShortCommand());
    } else {
      PlayDemoCommand(mDemo.GetCommand());
    }
  }
}
