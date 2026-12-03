#include "TodLib/TodDebug.hpp"

#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <format>
#include <iomanip>
#include <print>
#include <sstream>
#include <string>
#include <string_view>
#include <utility>

#include <SDL3/SDL_messagebox.h>

#include "SexyAppFramework/Common.hpp"
#include "SexyAppFramework/Debug.hpp"
#include "SexyAppFramework/Platform.hpp"

#ifdef _WIN32
#include "SexyAppFramework/SEHCatcher.hpp"
#include <errhandlingapi.h>
#include <excpt.h>
#include <minwinbase.h>
#include <winbase.h>
#include <winnt.h>
#endif

using namespace Sexy;

namespace {
std::string gLogFileName;
}

void TodHesitationBracket::Start(std::string theMessage) {
  mTraceDuration = 100;
  mMessage = std::move(theMessage);
  mBracketStartTime = GetTicks();
}

TodHesitationBracket::~TodHesitationBracket() {
  const uint64_t aDuration = GetTicks() - mBracketStartTime;
  if (aDuration > mTraceDuration) {
    try {
      TodTraceAndLog("[Hesitation Trace: Duration: {} ms | {}]", aDuration, mMessage);
    } catch (...) {
      std::fputs("[TodLib] - Could not log hesitation trace\n", stderr);
    }
  }
}

void TodErrorMessageBox(const std::string &theMessage, const std::string &theTitle) {
  TodTraceAndLog("[TodLib] - {}.{}", theMessage, theTitle);
  SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, theTitle.c_str(), theMessage.c_str(), nullptr);
}

void TodTraceMemory() {
}

namespace {
std::string WithTrailingNewline(std::string_view theMsg) {
  std::string aLine(theMsg);
  if (aLine.empty() || aLine.back() != '\n') {
    aLine += '\n';
  }
  return aLine;
}

#ifdef _WIN32
void TodReportAssert() {
  __try {
    RaiseException(EXCEPTION_NONCONTINUABLE_EXCEPTION, EXCEPTION_NONCONTINUABLE, 0, nullptr);
  } __except (Sexy::SEHCatcher::UnhandledExceptionFilter(GetExceptionInformation()), EXCEPTION_EXECUTE_HANDLER) {
  }
}

long __stdcall TodUnhandledExceptionFilter(LPEXCEPTION_POINTERS theException) {
  if (gInAssert) {
    TodLog("[TodLib] - Exception during exception processing");
  } else {
    gInAssert = true;
    TodLog("\n[TodLib] - Unhandled Exception");
    Sexy::SEHCatcher::UnhandledExceptionFilter(theException);
    gInAssert = false;
  }

  return EXCEPTION_EXECUTE_HANDLER;
}
#endif
} // namespace

void TodAssertFailedMessage(const char *theCondition, const char *theFile, int theLine, std::string_view theMsg) noexcept try {
  const std::string aFormattedMsg = WithTrailingNewline(theMsg);
  const std::string aBuffer =
      *theCondition != '\0'
          ? std::format("\n{}({})\nassertion failed: '{}'\n{}\n", theFile, theLine, theCondition, aFormattedMsg)
          : std::format("\n{}({})\nassertion failed: {}\n", theFile, theLine, aFormattedMsg);
  TodTrace("[TodLib] - {}", aBuffer);

  if (!Sexy::Platform::IsDebuggerAttached()) {
    if (gInAssert) {
      TodLog("[TodLib] - Assert during exception processing");
      exit(0);
    }

    gInAssert = true;
#ifdef _WIN32
    TodReportAssert();
#else
    TodErrorMessageBox(aBuffer, "TodLib - Assert");
#endif
    gInAssert = false;
    exit(0);
  }
} catch (...) {
  std::fputs(theFile, stderr);
  std::fputs(": assertion failed: ", stderr);
  std::fputs(theCondition, stderr);
  std::fputc('\n', stderr);
  std::exit(0);
}

void TodLogLine(std::string_view theMsg) {
  TodLogString(WithTrailingNewline(theMsg));
}

void TodLogString(std::string_view theMsg) {
  FILE *f = fopen(gLogFileName.c_str(), "a");
  if (f == nullptr) {
    std::print("[TodLib] - Failed to open log file: {}\n", gLogFileName);
    return;
  }
  if (!theMsg.empty() && fwrite(theMsg.data(), theMsg.size(), 1, f) != 1) {
    std::print("[TodLib] - Failed to write to log file: {}\n", gLogFileName);
  }
  fclose(f);
}

void TodTraceLine(std::string_view theMsg) {
  std::print("{}", WithTrailingNewline(theMsg));
}

void TodTraceAndLogLine(std::string_view theMsg) {
  const std::string aLine = WithTrailingNewline(theMsg);
  std::print("{}", aLine);
  TodLogString(aLine);
}

void TodTraceWithoutSpammingLine(std::string_view theMsg) {
  static uint64_t aLastTraceTime = 0;
  auto const aTime = static_cast<uint64_t>(std::time(nullptr));
  if (aTime <= aLastTraceTime) {
    return;
  }
  aLastTraceTime = aTime;
  std::print("{}", WithTrailingNewline(theMsg));
}

void (*gBetaSubmitFunc)() = nullptr;

void TodAssertInitForApp() {
  std::chrono::system_clock::time_point const aNow = std::chrono::system_clock::now();
  std::time_t t = std::chrono::system_clock::to_time_t(aNow);
  std::tm aLocalTime{};
  if (!Sexy::Platform::LocalTime(t, aLocalTime)) {
    return;
  }

  std::ostringstream aOss;
  aOss << std::put_time(&aLocalTime, "%d-%m-%Y-%H.%M");
  std::string aTimestamp = aOss.str();

  MkDir("logs");
  std::string const aFullPath = GetFullPath("logs/");
  gLogFileName = std::format("{}log-{}.txt", aFullPath, aTimestamp);

  std::ostringstream aStarted;
  aStarted << std::put_time(&aLocalTime, "%a %b %d %H:%M:%S %Y");
  TodTraceAndLog("[TodLib] - Started {}", aStarted.str());
#ifdef _WIN32
  SetUnhandledExceptionFilter(TodUnhandledExceptionFilter);
#endif
}
