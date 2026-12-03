#include "ResoddedFramework/UpdateChecker.hpp"

#include <array>
#include <charconv>
#include <cstddef>
#include <memory>
#include <ranges>
#include <string>
#include <string_view>
#include <system_error>

#include <SDL3/SDL_timer.h>

#include "LawnApp.hpp"
#include "SexyAppFramework/HTTPTransfer.hpp"
#include "SexyAppFramework/Version.hpp"
#include "TodLib/TodDebug.hpp"

using namespace Sexy;

std::string UpdateChecker::gUpdateHost;
constinit Version UpdateChecker::gLatestVersion;
bool UpdateChecker::gIsOutdated = false;

UpdateCheckResult UpdateChecker::Check() {
  TodTraceAndLog("[LawnProject] - Checking for any newer versions the mod.");
  HTTPTransfer aTransfer;
  aTransfer.Get(gUpdateHost);

  while (true) {
    int const aResult = aTransfer.GetResultCode();
    if (aResult == HTTPTransfer::RESULT_DONE) {
      break;
    }
    if (aResult == HTTPTransfer::RESULT_NOT_STARTED || aResult == HTTPTransfer::RESULT_NOT_COMPLETED) {
      SDL_Delay(10);
      continue;
    }
    return UpdateCheckResult::RESULT_FAIL;
  }

  const std::string aResponse = aTransfer.GetContent();
  constexpr std::string_view WHITESPACE = " \t\r\n\f\v";
  const auto aFirst = aResponse.find_first_not_of(WHITESPACE);
  if (aFirst == std::string::npos) {
    return UpdateCheckResult::RESULT_INVALID_FORMAT;
  }
  const auto aLast = aResponse.find_last_not_of(WHITESPACE);
  const auto aVersionText = std::string_view(aResponse).substr(aFirst, aLast - aFirst + 1);

  std::array<int, 4> aParts{};
  std::size_t aCount = 0;
  for (const auto aPart : aVersionText | std::views::split('.')) {
    if (aCount == aParts.size() || aPart.empty()) {
      return UpdateCheckResult::RESULT_INVALID_FORMAT;
    }
    const std::string_view aText(aPart);
    const char *const anEnd = std::to_address(aText.end());
    const auto [aNext, anError] = std::from_chars(std::to_address(aText.begin()), anEnd, aParts[aCount]);
    if (anError != std::errc{} || aNext != anEnd || aParts[aCount] < 0) {
      return UpdateCheckResult::RESULT_INVALID_FORMAT;
    }
    ++aCount;
  }
  if (aCount < 3) {
    return UpdateCheckResult::RESULT_INVALID_FORMAT;
  }

  gLatestVersion = Version(aParts[0], aParts[1], aParts[2], aParts[3]);
  gIsOutdated = LawnApp::gVersion.IsOlderThan(gLatestVersion);
  return UpdateCheckResult::RESULT_SUCCESS;
}
