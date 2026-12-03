#include "Window.hpp"

#include "SexyAppBase.hpp"

#ifdef _WIN32
#include <windef.h>
#endif

using namespace Sexy;

Window::Window(SexyAppBase *theApp)
    : mApp(theApp),
      mInternalWindow(SDL_CreateWindow(theApp->mTitle.c_str(), theApp->GetScreenWidth(), theApp->mHeight,
                                       SDL_WINDOW_RESIZABLE | SDL_WINDOW_OPENGL |
                                           (theApp->mIsWindowed ? 0 : SDL_WINDOW_FULLSCREEN))) {
}

Window::~Window() {
  SDL_DestroyWindow(mInternalWindow);
}

#ifdef _WIN32

HWND Window::GetHWND() const {
  const SDL_PropertiesID aProperties = SDL_GetWindowProperties(mInternalWindow);
  return static_cast<HWND>(SDL_GetPointerProperty(aProperties, SDL_PROP_WINDOW_WIN32_HWND_POINTER, nullptr));
}

#endif
