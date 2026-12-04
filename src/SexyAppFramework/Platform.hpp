#pragma once

// Unified Platform header.
// platform-specific APIs isolated inside src/SexyAppFramework/Platform/.

#include <cstdint>
#include <ctime>
#include <memory>
#include <optional>
#include <string>

#if !defined(_WIN32) && (!defined(__linux__) || defined(__ANDROID__))
#error "Unsupported platform! Implement a backend in src/SexyAppFramework/Platform/."
#endif

#ifdef _WIN32
// Include windows.h first so the Win32 headers below see its definitions.
#include <windows.h>
#include <accctrl.h>
#include <mmsystem.h>
#include <shellapi.h>

#undef _UNICODE
#undef UNICODE

#ifdef LoadImage
#undef LoadImage // it would rename functions with this name
#endif
#ifdef DrawText
#undef DrawText
#endif
#ifdef GetObject
#undef GetObject // conflicts with RapidJSON's GetObject
#endif

#endif

namespace Sexy::Platform {

inline void BreakIntoDebugger() noexcept {
#ifdef _MSC_VER
  __debugbreak();
#else
  __builtin_trap();
#endif
}

const char *GetPlatformName();
std::string GetSystemInfo();

void InitLocale();
// Has the heap give large blocks that are freed back to the system.
void InitHeap();
void SetCommandLineArgs(int theArgc, char *const *theArgv);
std::string GetCommandLineArgs();
std::optional<std::string> GetExecutableVersion(const std::string &thePath);

std::string GetDefaultAppDataFolder();
bool IsPathCaseSensitive();
std::string ResolvePath(const std::string &thePath);
bool AllowAllAccess(const std::string &theFileName);
bool OpenFolderInFileManager(const std::string &thePath);

std::string FindSystemFont(const std::string &theFace);

bool LocalTime(std::time_t theTime, std::tm &theOutTm);
uint64_t GetTicks();

void SetCurrentThreadPriorityNormal();
void ReleaseMouseCapture();

bool IsDebuggerAttached();
std::string CaptureStackTrace();

class SingleInstanceLock {
public:
  virtual ~SingleInstanceLock() = default;

protected:
  SingleInstanceLock() = default;
};

std::unique_ptr<SingleInstanceLock> AcquireSingleInstanceLock(const std::string &theName);

} // namespace Sexy::Platform
