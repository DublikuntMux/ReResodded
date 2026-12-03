#if SEXY_USE_CONTROLLER

#include "Gamepad.hpp"

#include <cmath>
#include <cstdint>
#include <iterator>

#include <SDL3/SDL_log.h>

using namespace Sexy;

Gamepad::Gamepad() {
  SetWeight(0.244f);
}

bool Gamepad::IsConnected() {
  return mInternalGamepad != nullptr && SDL_GamepadConnected(mInternalGamepad.get());
}

void Gamepad::SetWeight(float theWeight) {
  mWeight = theWeight;
}

bool Gamepad::IsButtonDown(GamepadButtons theButton) {
  int const aIdx = static_cast<int>(theButton);
  if (mInternalGamepad == nullptr || aIdx < 0 || aIdx >= static_cast<int>(std::size(mPrevButtons))) {
    return false;
  }
  return SDL_GetGamepadButton(mInternalGamepad.get(), static_cast<SDL_GamepadButton>(theButton));
}

bool Gamepad::IsButtonJustPressed(GamepadButtons theButton) {
  int const aIdx = static_cast<int>(theButton);
  if (mInternalGamepad == nullptr || aIdx < 0 || aIdx >= static_cast<int>(std::size(mPrevButtons))) {
    return false;
  }
  bool const aCurState = SDL_GetGamepadButton(mInternalGamepad.get(), static_cast<SDL_GamepadButton>(theButton));
  return aCurState && !mPrevButtons[aIdx];
}

bool Gamepad::IsButtonJustReleased(GamepadButtons theButton) {
  int const aIdx = static_cast<int>(theButton);
  if (mInternalGamepad == nullptr || aIdx < 0 || aIdx >= static_cast<int>(std::size(mPrevButtons))) {
    return false;
  }
  bool const aCurState = SDL_GetGamepadButton(mInternalGamepad.get(), static_cast<SDL_GamepadButton>(theButton));
  return !aCurState && mPrevButtons[aIdx];
}

float Sexy::Gamepad::GetAxisPosition(SDL_GamepadAxis theAxis) {
  if (mInternalGamepad == nullptr) {
    return 0.0f;
  }
  float const aRawValue = SDL_GetGamepadAxis(mInternalGamepad.get(), theAxis) / 32767.0f;
  float const aFiltered = fabsf(aRawValue) < mWeight ? 0.0f : aRawValue;
  return aFiltered;
}

float Gamepad::GetAxisXPositionRamped() {
  float const v1 = GetLeftAxisXPosition();
  float const v2 = GetLeftAxisYPosition();
  float const v3 = sqrtf(v1 * v1 + v2 * v2);
  if (v3 < mWeight) {
    return 0.0f;
  }

  float const aScale = (v3 - mWeight) / (1.0f - mWeight);
  return (v1 / v3) * aScale;
}

float Gamepad::GetAxisYPositionRamped() {
  float const v1 = GetLeftAxisXPosition();
  float const v2 = GetLeftAxisYPosition();
  float const v3 = sqrtf(v1 * v1 + v2 * v2);
  if (v3 < mWeight) {
    return 0.0f;
  }

  float const aScale = (v3 - mWeight) / (1.0f - mWeight);
  return (v2 / v3) * aScale;
}

float Gamepad::GetLeftAxisXPosition() {
  return GetAxisPosition(SDL_GAMEPAD_AXIS_LEFTX);
}

float Gamepad::GetLeftAxisYPosition() {
  return GetAxisPosition(SDL_GAMEPAD_AXIS_LEFTY);
}

float Gamepad::GetRightAxisXPosition() {
  return GetAxisPosition(SDL_GAMEPAD_AXIS_RIGHTX);
}

float Gamepad::GetRightAxisYPosition() {
  return GetAxisPosition(SDL_GAMEPAD_AXIS_RIGHTY);
}

void Gamepad::AddRumbleEffect(float theLowFrequency, float theHighFrequency, uint32_t theMsDuration) {
  if (mInternalGamepad == nullptr) {
    return;
  }
  SDL_RumbleGamepad(mInternalGamepad.get(), static_cast<uint16_t>(theLowFrequency * UINT16_MAX), static_cast<uint16_t>(theHighFrequency * UINT16_MAX), theMsDuration);
}

void Gamepad::Reset() {
  if (mInternalGamepad == nullptr) {
    return;
  }
  SDL_RumbleGamepad(mInternalGamepad.get(), 0, 0, 0);
}

uint32_t Gamepad::GetGamepadIndex() {
  if (mInternalGamepad == nullptr) {
    return 0;
  }
  return SDL_GetGamepadID(mInternalGamepad.get());
}

void Gamepad::SetGamepadIndex(uint32_t theIndex) {
}

void Gamepad::UpdateStates(float /*unused*/) {
  if (mInternalGamepad == nullptr) {
    return;
  }
  for (int i = 0; i < SDL_GAMEPAD_BUTTON_COUNT; i++) {
    mPrevButtons[i] = SDL_GetGamepadButton(mInternalGamepad.get(), static_cast<SDL_GamepadButton>(i));
  }
}

void Gamepad::HandleButtonDown(int /*unused*/, unsigned int /*unused*/) {
}

void Gamepad::HandleButtonUp(int /*unused*/, unsigned int /*unused*/) {
}

void Gamepad::HandleGameAxisMove(int /*unused*/, int /*unused*/) {
}

void Gamepad::SetDeviceID(uint32_t theId) {
  mInternalGamepad.reset();
  mDeviceID = theId;
  mInternalGamepad.reset(SDL_OpenGamepad(mDeviceID));
}

uint32_t Gamepad::GetDeviceID() const {
  return mDeviceID;
}

void Gamepad::SetListener(SDL_Gamepad *theListener) {
  if (mInternalGamepad.get() != theListener) {
    mInternalGamepad.reset(theListener);
  }
  mDeviceID = mInternalGamepad ? SDL_GetGamepadID(mInternalGamepad.get()) : 0;
}

#endif
