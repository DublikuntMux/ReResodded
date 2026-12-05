#pragma once

#include <cstdint>
#include <format>
#include <string>
#include <string_view>
#include <utility>

#ifdef _DEBUG
#include "SexyAppFramework/Platform.hpp"
#endif

// Traces how long a scope took and logs it when it exceeds mTraceDuration milliseconds.
class TodHesitationBracket {
public:
  std::string mMessage;
  uint64_t mBracketStartTime = 0;
  uint64_t mTraceDuration = 0;

  template <typename... Args>
  explicit TodHesitationBracket(std::format_string<Args...> theFormat, Args &&...theArgs) {
    Start(std::format(theFormat, std::forward<Args>(theArgs)...));
  }
  TodHesitationBracket(const TodHesitationBracket &) = delete;
  TodHesitationBracket &operator=(const TodHesitationBracket &) = delete;
  ~TodHesitationBracket();

private:
  void Start(std::string theMessage);
};

// Message sinks. Lines without a trailing newline get one appended.
void TodLogString(std::string_view theMsg);
void TodLogLine(std::string_view theMsg);
void TodTraceLine(std::string_view theMsg);
void TodTraceAndLogLine(std::string_view theMsg);
void TodTraceWithoutSpammingLine(std::string_view theMsg);
void TodTraceMemory();

template <typename... Args>
void TodLog(std::format_string<Args...> theFormat, Args &&...theArgs) {
  TodLogLine(std::format(theFormat, std::forward<Args>(theArgs)...));
}

template <typename... Args>
void TodTrace(std::format_string<Args...> theFormat, Args &&...theArgs) {
  TodTraceLine(std::format(theFormat, std::forward<Args>(theArgs)...));
}

template <typename... Args>
void TodTraceAndLog(std::format_string<Args...> theFormat, Args &&...theArgs) {
  TodTraceAndLogLine(std::format(theFormat, std::forward<Args>(theArgs)...));
}

template <typename... Args>
void TodTraceWithoutSpamming(std::format_string<Args...> theFormat, Args &&...theArgs) {
  TodTraceWithoutSpammingLine(std::format(theFormat, std::forward<Args>(theArgs)...));
}
void TodAssertFailedMessage(const char *theCondition, const char *theFile, int theLine, std::string_view theMsg) noexcept;

inline void TodAssertFailed(const char *theCondition, const char *theFile, int theLine) noexcept {
  TodAssertFailedMessage(theCondition, theFile, theLine, "");
}

template <typename... Args>
void TodAssertFailed(const char *theCondition, const char *theFile, int theLine, std::format_string<Args...> theFormat,
                     Args &&...theArgs) noexcept {
  try {
    TodAssertFailedMessage(theCondition, theFile, theLine, std::format(theFormat, std::forward<Args>(theArgs)...));
  } catch (...) {
    TodAssertFailedMessage(theCondition, theFile, theLine, "Could not format the assertion message");
  }
}
void TodErrorMessageBox(const std::string &theMessage, const std::string &theTitle);

void TodAssertInitForApp();

extern void (*gBetaSubmitFunc)();

#ifdef _DEBUG
#define TOD_ASSERT(condition, ...)                                                \
  {                                                                               \
    if (!static_cast<bool>(condition)) {                                          \
      TodAssertFailed(#condition, __FILE__, __LINE__ __VA_OPT__(, ) __VA_ARGS__); \
      if (Sexy::Platform::IsDebuggerAttached()) {                                 \
        Sexy::Platform::BreakIntoDebugger();                                      \
      }                                                                           \
      TodTraceMemory();                                                           \
    }                                                                             \
  }
#else
#define TOD_ASSERT(condition, ...) (void)(condition)
#endif
