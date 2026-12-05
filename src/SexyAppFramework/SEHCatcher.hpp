#pragma once

#include <string>

#include "Platform.hpp" // IWYU pragma: keep (for Windows, do not remove)

#ifdef _WIN32
#include <windows.h>

#include <errhandlingapi.h>
#endif

namespace Sexy {

class SexyAppBase;

class SEHCatcher {
public:
  static SexyAppBase *gApp;
  static bool gHasDemoFile;
  static bool gDebugError;
  static std::string gErrorTitle;
  static std::string gErrorText;
  static std::string gUserText;
  static std::string gUploadFileName;
  static const char *gCrashMessage;
  static std::string gSubmitHost;
  static const char *gSubmitErrorMessage;
  static bool gExiting;
  static bool gShowUI;
  static bool gAllowSubmit;

protected:
#ifdef _WIN32
  static LPTOP_LEVEL_EXCEPTION_FILTER gPreviousFilter;
#endif

public:
  static void SEHWindowProc();
#ifdef _WIN32
  static long __stdcall UnhandledExceptionFilter(LPEXCEPTION_POINTERS theException);
  static void DoHandleDebugEvent(LPEXCEPTION_POINTERS theException);
#endif
  static std::string GetFilename(const std::string &thePath);
  static void WriteToFile(const std::string &theErrorText);
  static void ShowErrorDialog(const std::string &theErrorTitle, const std::string &theErrorText);
  static std::string GetSysInfo();

  SEHCatcher() noexcept;
  SEHCatcher(const SEHCatcher &) = delete;
  SEHCatcher &operator=(const SEHCatcher &) = delete;
  ~SEHCatcher();
};

extern SEHCatcher gSEHCatcher;

} // namespace Sexy
