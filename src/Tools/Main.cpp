#include <algorithm>
#include <charconv>
#include <cmath>
#include <cstdio>
#include <exception>
#include <filesystem>
#include <format>
#include <fstream>
#include <ios>
#include <iterator>
#include <print>
#include <stdexcept>
#include <string>
#include <string_view>
#include <system_error>
#include <vector>

#include "Definitions.hpp"
#include "Files.hpp"
#include "FontBuilder.hpp"
#include "Pak.hpp"
#include "Resources.hpp"

namespace Tools {

std::string ReadFile(const fs::path &thePath) {
  std::ifstream anInput(thePath, std::ios::binary);
  if (!anInput) {
    throw std::runtime_error(std::format("Cannot read '{}'", thePath.string()));
  }
  return {std::istreambuf_iterator<char>(anInput), std::istreambuf_iterator<char>()};
}

void WriteFile(const fs::path &thePath, std::string_view theData) {
  if (thePath.has_parent_path()) {
    fs::create_directories(thePath.parent_path());
  }
  std::ofstream anOutput(thePath, std::ios::binary);
  anOutput.write(theData.data(), static_cast<std::streamsize>(theData.size()));
  if (!anOutput.flush()) {
    throw std::runtime_error(std::format("Cannot write '{}'", thePath.string()));
  }
}

std::string_view OptionValue(Arguments theArgs, size_t &theIndex) {
  const auto aFlag = theArgs[theIndex];
  if (++theIndex == theArgs.size()) {
    throw std::invalid_argument(std::format("Missing value for {}", aFlag));
  }
  return theArgs[theIndex];
}

bool WantsHelp(Arguments theArgs) {
  return theArgs.empty() || std::ranges::find_if(theArgs, [](std::string_view theArg) {
                              return theArg == "--help" || theArg == "-h";
                            }) != theArgs.end();
}

int ParseInt(std::string_view theText) {
  if (theText.starts_with('+')) {
    theText.remove_prefix(1);
  }
  if (theText.empty()) {
    throw std::invalid_argument("Expected an integer");
  }
  int aValue{};
  const char *anEnd = theText.data() + theText.size();
  // from_chars takes a bounded input range.
  // NOLINTNEXTLINE(bugprone-suspicious-stringview-data-usage)
  const auto [aNext, anError] = std::from_chars(theText.data(), anEnd, aValue);
  if (anError != std::errc{} || aNext != anEnd) {
    throw std::invalid_argument(std::format("Invalid integer '{}'", theText));
  }
  return aValue;
}

float ParseFloat(std::string_view theText) {
  if (theText.starts_with('+')) {
    theText.remove_prefix(1);
  }
  if (theText.empty()) {
    throw std::invalid_argument("Expected a number");
  }
  float aValue{};
  const char *anEnd = theText.data() + theText.size();
  // from_chars takes a bounded input range.
  // NOLINTNEXTLINE(bugprone-suspicious-stringview-data-usage)
  const auto [aNext, anError] = std::from_chars(theText.data(), anEnd, aValue);
  if (anError != std::errc{} || aNext != anEnd || !std::isfinite(aValue)) {
    throw std::invalid_argument(std::format("Invalid number '{}'", theText));
  }
  return aValue;
}

} // namespace Tools

// TodLib expects these process hooks from its host.
extern std::string (*gGetCurrentLevelName)();
extern bool (*gAppCloseRequest)();

namespace {
// Signature must match TodLib's gGetCurrentLevelName function pointer.
// NOLINTNEXTLINE(modernize-use-string-view)
std::string GetToolsLevelName() {
  return "ResoddedTools";
}
bool GetToolsCloseRequest() {
  return false;
}
} // namespace

constinit std::string (*gGetCurrentLevelName)() = &GetToolsLevelName;
constinit bool (*gAppCloseRequest)() = &GetToolsCloseRequest;

int main(int argc, char **argv) {
  using namespace Tools;
  try {
    std::vector<std::string_view> anArgs(argv + 1, argv + argc);
    if (anArgs.empty() || (anArgs.size() == 1 && anArgs.front() == "--gui")) {
      return RunGui();
    }
    const auto aModule = anArgs.front();
    const auto aRemaining = Arguments(anArgs).subspan(1);
    if (aModule == "font") {
      return RunFont(aRemaining);
    }
    if (aModule == "pak") {
      return RunPak(aRemaining);
    }
    if (aModule == "resource") {
      return RunResource(aRemaining);
    }
    if (aModule == "reanim" || aModule == "particle" || aModule == "trail") {
      return RunDefinition(aModule, aRemaining);
    }
    if (aModule == "-h" || aModule == "--help") {
      std::print("Usage: ResoddedTools [--gui | <font|pak|resource|reanim|particle|trail> <command> ...]\n"
                 "Run ResoddedTools <module> --help for module options.\n");
      return 0;
    }
    throw std::invalid_argument(std::format("Unknown module '{}'. See --help.", aModule));
  } catch (const std::invalid_argument &anError) {
    std::fputs(anError.what(), stderr);
    std::fputc('\n', stderr);
    return 2;
  } catch (const std::exception &anError) {
    std::fputs(anError.what(), stderr);
    std::fputc('\n', stderr);
    return 1;
  } catch (...) {
    std::fputs("Unexpected error\n", stderr);
    return 1;
  }
}
