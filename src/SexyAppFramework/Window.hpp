#pragma once

#include <SDL3/SDL.h>

#include "Platform.hpp" // IWYU pragma: keep (for Windows, do not remove)

#ifdef _WIN32
#include <windef.h>
#endif

namespace Sexy {
class SexyAppBase;

class Window {
public:
  SexyAppBase *mApp;
  SDL_Window *mInternalWindow;

  explicit Window(SexyAppBase *theApp);
  ~Window();
  Window(const Window &) = delete;
  Window &operator=(const Window &) = delete;

#ifdef _WIN32
  HWND GetHWND() const;
#endif
};

} // namespace Sexy
