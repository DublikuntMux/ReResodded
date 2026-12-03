#include "KeyCodes.hpp"

#include <algorithm>
#include <array>
#include <cstring>
#include <string>

#include <SDL3/SDL_keyboard.h>

using namespace Sexy;

namespace {

struct KeyNameEntry {
  SDL_Keycode mSDLKey;
  KeyCode mKeyCode;
};

constexpr auto KEY_CODE_ARRAY = std::to_array<KeyNameEntry>({
    {SDLK_UNKNOWN, KeyCode::KEYCODE_UNKNOWN},
    {SDLK_CANCEL, KeyCode::KEYCODE_CANCEL},
    {SDLK_BACKSPACE, KeyCode::KEYCODE_BACK},
    {SDLK_TAB, KeyCode::KEYCODE_TAB},
    {SDLK_CLEAR, KeyCode::KEYCODE_CLEAR},
    {SDLK_RETURN, KeyCode::KEYCODE_RETURN},
    {SDLK_LSHIFT, KeyCode::KEYCODE_SHIFT},
    {SDLK_RSHIFT, KeyCode::KEYCODE_SHIFT},
    {SDLK_LCTRL, KeyCode::KEYCODE_CONTROL},
    {SDLK_RCTRL, KeyCode::KEYCODE_CONTROL},
    {SDLK_MENU, KeyCode::KEYCODE_MENU},
    {SDLK_PAUSE, KeyCode::KEYCODE_PAUSE},
    {SDLK_CAPSLOCK, KeyCode::KEYCODE_CAPITAL},
    {SDLK_ESCAPE, KeyCode::KEYCODE_ESCAPE},
    {SDLK_SPACE, KeyCode::KEYCODE_SPACE},
    {SDLK_PAGEUP, KeyCode::KEYCODE_PAGEUP},
    {SDLK_PAGEDOWN, KeyCode::KEYCODE_PAGEDOWN},
    {SDLK_END, KeyCode::KEYCODE_END},
    {SDLK_HOME, KeyCode::KEYCODE_HOME},
    {SDLK_LEFT, KeyCode::KEYCODE_LEFT},
    {SDLK_UP, KeyCode::KEYCODE_UP},
    {SDLK_RIGHT, KeyCode::KEYCODE_RIGHT},
    {SDLK_DOWN, KeyCode::KEYCODE_DOWN},
    {SDLK_SELECT, KeyCode::KEYCODE_SELECT},
    {SDLK_EXECUTE, KeyCode::KEYCODE_EXECUTE},
    {SDLK_PRINTSCREEN, KeyCode::KEYCODE_SNAPSHOT},
    {SDLK_INSERT, KeyCode::KEYCODE_INSERT},
    {SDLK_DELETE, KeyCode::KEYCODE_DELETE},
    {SDLK_HELP, KeyCode::KEYCODE_HELP},
    {SDLK_LGUI, KeyCode::KEYCODE_LWIN},
    {SDLK_RGUI, KeyCode::KEYCODE_RWIN},
    {SDLK_APPLICATION, KeyCode::KEYCODE_APPS},
    {SDLK_KP_0, KeyCode::KEYCODE_NUMPAD0},
    {SDLK_KP_1, KeyCode::KEYCODE_NUMPAD1},
    {SDLK_KP_2, KeyCode::KEYCODE_NUMPAD2},
    {SDLK_KP_3, KeyCode::KEYCODE_NUMPAD3},
    {SDLK_KP_4, KeyCode::KEYCODE_NUMPAD4},
    {SDLK_KP_5, KeyCode::KEYCODE_NUMPAD5},
    {SDLK_KP_6, KeyCode::KEYCODE_NUMPAD6},
    {SDLK_KP_7, KeyCode::KEYCODE_NUMPAD7},
    {SDLK_KP_8, KeyCode::KEYCODE_NUMPAD8},
    {SDLK_KP_9, KeyCode::KEYCODE_NUMPAD9},
    {SDLK_KP_MULTIPLY, KeyCode::KEYCODE_MULTIPLY},
    {SDLK_KP_PLUS, KeyCode::KEYCODE_ADD},
    {SDLK_KP_DECIMAL, KeyCode::KEYCODE_SEPARATOR},
    {SDLK_KP_MINUS, KeyCode::KEYCODE_SUBTRACT},
    {SDLK_KP_DECIMAL, KeyCode::KEYCODE_DECIMAL},
    {SDLK_KP_DIVIDE, KeyCode::KEYCODE_DIVIDE},
    {SDLK_F1, KeyCode::KEYCODE_F1},
    {SDLK_F2, KeyCode::KEYCODE_F2},
    {SDLK_F3, KeyCode::KEYCODE_F3},
    {SDLK_F4, KeyCode::KEYCODE_F4},
    {SDLK_F5, KeyCode::KEYCODE_F5},
    {SDLK_F6, KeyCode::KEYCODE_F6},
    {SDLK_F7, KeyCode::KEYCODE_F7},
    {SDLK_F8, KeyCode::KEYCODE_F8},
    {SDLK_F9, KeyCode::KEYCODE_F9},
    {SDLK_F10, KeyCode::KEYCODE_F10},
    {SDLK_F11, KeyCode::KEYCODE_F11},
    {SDLK_F12, KeyCode::KEYCODE_F12},
    {SDLK_F13, KeyCode::KEYCODE_F13},
    {SDLK_F14, KeyCode::KEYCODE_F14},
    {SDLK_F15, KeyCode::KEYCODE_F15},
    {SDLK_F16, KeyCode::KEYCODE_F16},
    {SDLK_F17, KeyCode::KEYCODE_F17},
    {SDLK_F18, KeyCode::KEYCODE_F18},
    {SDLK_F19, KeyCode::KEYCODE_F19},
    {SDLK_F20, KeyCode::KEYCODE_F20},
    {SDLK_F21, KeyCode::KEYCODE_F21},
    {SDLK_F22, KeyCode::KEYCODE_F22},
    {SDLK_F23, KeyCode::KEYCODE_F23},
    {SDLK_F24, KeyCode::KEYCODE_F24},
    {SDLK_NUMLOCKCLEAR, KeyCode::KEYCODE_NUMLOCK},
    {SDLK_SCROLLLOCK, KeyCode::KEYCODE_SCROLL},
});

} // namespace

KeyCode Sexy::GetKeyCodeFromSDLKeycode(const SDL_Keycode theKey) {
  if (theKey >= 'a' && theKey <= 'z') {
    return static_cast<KeyCode>(theKey - 'a' + 'A');
  }
  if (theKey >= static_cast<int>(KeyCode::KEYCODE_ASCIIBEGIN) && theKey <= static_cast<int>(KeyCode::KEYCODE_ASCIIEND)) {
    return static_cast<KeyCode>(theKey);
  }

  const auto *anEntry = std::ranges::find(KEY_CODE_ARRAY, theKey, &KeyNameEntry::mSDLKey);
  return anEntry != KEY_CODE_ARRAY.end() ? anEntry->mKeyCode : KeyCode::KEYCODE_UNKNOWN;
}

KeyCode Sexy::GetKeyCodeFromName(const std::string &theKeyName) {
  if (theKeyName.empty()) {
    return KeyCode::KEYCODE_UNKNOWN;
  }

  if (theKeyName.length() == 1) {
    auto const aKeyNameChar = static_cast<unsigned char>(theKeyName[0]);
    if ((aKeyNameChar >= static_cast<int>(KeyCode::KEYCODE_ASCIIBEGIN)) && (aKeyNameChar <= static_cast<int>(KeyCode::KEYCODE_ASCIIEND))) {
      return static_cast<KeyCode>(aKeyNameChar);
    }
  }

  for (const auto &aEntry : KEY_CODE_ARRAY) {
    if (strcmp(theKeyName.c_str(), SDL_GetKeyName(aEntry.mSDLKey)) == 0) {
      return aEntry.mKeyCode;
    }
  }

  return KeyCode::KEYCODE_UNKNOWN;
}

std::string Sexy::GetKeyNameFromCode(const KeyCode &theKeyCode) {
  if ((theKeyCode >= KeyCode::KEYCODE_ASCIIBEGIN) && (theKeyCode <= KeyCode::KEYCODE_ASCIIEND)) {
    return {1, static_cast<char>(theKeyCode)};
  }

  for (const auto &aEntry : KEY_CODE_ARRAY) {
    if (theKeyCode == aEntry.mKeyCode) {
      return SDL_GetKeyName(aEntry.mSDLKey);
    }
  }

  return "UNKNOWN";
}
