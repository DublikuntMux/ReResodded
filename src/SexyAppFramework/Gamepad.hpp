#pragma once

#if SEXY_USE_CONTROLLER

#include <array>
#include <cstdint>

#include <SDL3/SDL_gamepad.h>

#include "Handles.hpp"

inline constexpr int MAX_GAMEPADS = 4;

namespace Sexy {
enum class GamepadButtons : int {
  BUTTON_SOUTH = SDL_GAMEPAD_BUTTON_SOUTH,
  BUTTON_EAST = 1,
  BUTTON_WEST = 2,
  BUTTON_NORTH = 3,
  BUTTON_BACK = SDL_GAMEPAD_BUTTON_BACK,
  BUTTON_GUIDE = SDL_GAMEPAD_BUTTON_GUIDE,
  BUTTON_START = SDL_GAMEPAD_BUTTON_START,
  BUTTON_LEFT_STICK = SDL_GAMEPAD_BUTTON_LEFT_STICK,
  BUTTON_RIGHT_STICK = 8,
  BUTTON_LEFT_SHOULDER = 9,
  BUTTON_RIGHT_SHOULDER = 10,
  BUTTON_DPAD_UP = 11,
  BUTTON_DPAD_DOWN = 12,
  BUTTON_DPAD_LEFT = 13,
  BUTTON_DPAD_RIGHT = 14,
  BUTTON_COUNT = SDL_GAMEPAD_BUTTON_COUNT,
};

class Gamepad {
public:
  float mWeight = 0.0f;

  Gamepad();
  bool IsConnected();
  void SetWeight(float theWeight);
  bool IsButtonDown(GamepadButtons theButton);
  float GetAxisPosition(SDL_GamepadAxis theAxis);
  float GetLeftAxisXPosition();
  float GetLeftAxisYPosition();
  float GetRightAxisXPosition();
  float GetRightAxisYPosition();
  void AddRumbleEffect(float theLowFrequency, float theHighFrequency, uint32_t theMsDuration);
  void Reset();
  bool IsButtonJustPressed(GamepadButtons theButton);
  bool IsButtonJustReleased(GamepadButtons theButton);
  float GetAxisXPositionRamped();
  float GetAxisYPositionRamped();
  uint32_t GetGamepadIndex();
  void SetGamepadIndex(uint32_t theIndex);
  void Status();
  void UpdateStates(float /*unused*/);
  void HandleButtonDown(int /*unused*/, unsigned int /*unused*/);
  void HandleButtonUp(int /*unused*/, unsigned int /*unused*/);
  void HandleGameAxisMove(int /*unused*/, int /*unused*/);
  void SetDeviceID(uint32_t theId);
  uint32_t GetDeviceID() const;
  void SetListener(SDL_Gamepad *theListener);

private:
  GamepadHandle mInternalGamepad;
  SDL_JoystickID mDeviceID = 0;
  std::array<bool, SDL_GAMEPAD_BUTTON_COUNT> mPrevButtons{};
};

} // namespace Sexy

#endif
