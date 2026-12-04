#include <memory>
#include <string>

#include <SDL3/SDL_filesystem.h>

#include "LawnApp.hpp"
#include "SexyAppFramework/Common.hpp"
#include "SexyAppFramework/Platform.hpp"
#include "TodLib/TodStringFile.hpp"

#ifdef WIN32
#include <cstdio>

#include <consoleapi.h>
#include <consoleapi2.h>
#include <minwindef.h>
#include <winnls.h>
#include <winnt.h>
#ifdef __MINGW32__
#include <sec_api/stdio_s.h>
#endif
#endif

using namespace Sexy;

bool (*gAppCloseRequest)();
bool (*gAppHasUsedCheatKeys)();
std::string (*gGetCurrentLevelName)();

namespace {
int LawnMain() {
  Sexy::Platform::InitHeap();

  // make locale UTF-8 so console output displays correctly
  Sexy::Platform::InitLocale();

  TodStringListSetColors(gLawnStringFormats);
  gGetCurrentLevelName = LawnGetCurrentLevelName;
  gAppCloseRequest = LawnGetCloseRequest;
  gAppHasUsedCheatKeys = LawnHasUsedCheatKeys;

  auto anApp = std::make_unique<LawnApp>();
  gLawnApp = anApp.get();
  anApp->mChangeDirTo = ".";
  if (!Sexy::FileExists("main.pak") && !Sexy::FileExists("properties/resources.xml")) {
    if (Sexy::FileExists("../main.pak") || Sexy::FileExists("../properties/resources.xml")) {
      anApp->mChangeDirTo = "..";
    } else if (const char *anExecutableDir = SDL_GetBasePath()) {
      anApp->mChangeDirTo = anExecutableDir;
    }
  }

  anApp->Init();
  anApp->Start();

  anApp->Shutdown();

  return 0;
}

} // namespace

// Windows subsystem entrypoint (doesn't show console when double-clicked)
#ifdef WIN32
int __stdcall WinMain(HINSTANCE /*theInstance*/, HINSTANCE /*thePreviousInstance*/, LPSTR /*theCommandLine*/, int /*theShowCommand*/) {
  // Attach to parent console when launched from a terminal
  if (AttachConsole(ATTACH_PARENT_PROCESS) != 0) {
    std::FILE *aConsoleStream = nullptr;
    freopen_s(&aConsoleStream, "CONOUT$", "w", stdout);
    freopen_s(&aConsoleStream, "CONOUT$", "w", stderr);
    SetConsoleCP(CP_UTF8);
    SetConsoleOutputCP(CP_UTF8);
  }
  return LawnMain();
}
#endif

// Console/GNU/UNIX entrypoint
int main(int argc, char *argv[]) {
  Sexy::Platform::SetCommandLineArgs(argc, argv);
  return LawnMain();
}
