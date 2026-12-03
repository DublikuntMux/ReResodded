#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <ctime>
#include <filesystem>
#include <format>
#include <string>
#ifdef _WIN32
#include <string_view>
#endif
#include <system_error>

#include <SDL3/SDL.h>
#include <cpptrace/cpptrace.hpp>

#include "Common.hpp"
#include "Platform.hpp"
#include "StringCompare.hpp"

#ifdef _WIN32
#include <processenv.h>
#endif

namespace Sexy::Platform {

namespace {
std::string gStoredCommandLine;
} // namespace

void SetCommandLineArgs(int theArgc, char *const *theArgv) {
  gStoredCommandLine.clear();
  for (int i = 1; i < theArgc; i++) {
    if (i > 1) {
      gStoredCommandLine += ' ';
    }
    std::string aArg = theArgv[i] ? theArgv[i] : "";
    if (aArg.contains(' ') && (aArg.empty() || aArg.front() != '"')) {
      gStoredCommandLine += '"';
      gStoredCommandLine += aArg;
      gStoredCommandLine += '"';
    } else {
      gStoredCommandLine += aArg;
    }
  }
}

std::string GetCommandLineArgs() {
#ifdef _WIN32
  if (gStoredCommandLine.empty()) {
    const char *aRawCommandLine = GetCommandLineA();
    if (aRawCommandLine == nullptr) {
      return {};
    }
    std::string_view aCommandLine(aRawCommandLine);
    if (aCommandLine.starts_with('"')) {
      const size_t aClosingQuote = aCommandLine.find('"', 1);
      if (aClosingQuote == std::string_view::npos) {
        return {};
      }
      aCommandLine.remove_prefix(aClosingQuote + 1);
    }
    const size_t aFirstSpace = aCommandLine.find(' ');
    return aFirstSpace == std::string_view::npos ? std::string() : std::string(aCommandLine.substr(aFirstSpace + 1));
  }
#endif
  return gStoredCommandLine;
}

bool LocalTime(std::time_t theTime, std::tm &theOutTm) {
#ifdef _WIN32
  return localtime_s(&theOutTm, &theTime) == 0;
#else
  return localtime_r(&theTime, &theOutTm) != nullptr;
#endif
}

uint64_t GetTicks() {
  return SDL_GetTicks();
}

std::string ResolvePath(const std::string &thePath) {
  if (!IsPathCaseSensitive()) {
    return thePath;
  }

  std::string aNormalized = thePath;
  std::ranges::replace(aNormalized, '\\', '/');
  std::error_code ec;
  if (std::filesystem::exists(aNormalized, ec)) {
    return aNormalized;
  }

  std::filesystem::path const aInput(aNormalized);
  std::filesystem::path aCur = aInput.is_absolute() ? std::filesystem::path("/") : std::filesystem::path(".");
  for (const auto &aPart : aInput) {
    std::string const aPartStr = aPart.string();
    if (aPartStr.empty() || aPartStr == "/" || aPartStr == ".") {
      continue;
    }
    if (aPartStr == "..") {
      aCur /= aPart;
      continue;
    }
    std::filesystem::path const aDirect = aCur / aPart;
    if (std::filesystem::exists(aDirect, ec)) {
      aCur = aDirect;
      continue;
    }
    bool aFound = false;
    if (std::filesystem::is_directory(aCur, ec)) {
      for (const auto &anEntry : std::filesystem::directory_iterator(aCur, ec)) {
        if (CompareNoCase(anEntry.path().filename().string(), aPartStr) == 0) {
          aCur = anEntry.path();
          aFound = true;
          break;
        }
      }
    }
    if (!aFound) {
      return aNormalized;
    }
  }
  return aCur.string();
}

std::string CaptureStackTrace() {
  std::string aCallStack;
  auto aTrace = cpptrace::generate_trace();
#ifdef _WIN32
  size_t aStartIdx = 0;
  size_t aEndIdx = aTrace.frames.size();
  for (size_t i = 0; i < aTrace.frames.size(); i++) {
    if (aTrace.frames[i].symbol.contains("KiUserExceptionDispatcher")) {
      aStartIdx = i + 1;
    }
    if (aTrace.frames[i].symbol.contains("main")) {
      aEndIdx = i + 1;
      break;
    }
  }
#else
  const size_t aStartIdx = 0;
  const size_t aEndIdx = aTrace.frames.size();
#endif
  aCallStack += "Stack Trace\n";
  aCallStack += std::string(40, '-') + "\n";

  int aDisplayIdx = 0;
  for (size_t i = aStartIdx; i < aEndIdx; i++) {
    auto &f = aTrace.frames[i];
    aCallStack += std::format("  #{} ", aDisplayIdx++);
    if (!f.symbol.empty()) {
      aCallStack += f.symbol;
    } else {
      aCallStack += std::format("{:#x}", f.raw_address);
    }
    if (!f.filename.empty()) {
      aCallStack += std::format("  ({}:{})", GetFileName(f.filename), f.line.value_or(0));
    }
    aCallStack += '\n';
  }
  return aCallStack;
}

} // namespace Sexy::Platform
