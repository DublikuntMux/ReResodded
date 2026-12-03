#pragma once

#include <string>

#include "SexyAppFramework/Version.hpp"

enum class UpdateCheckResult : int {
  RESULT_SUCCESS,
  RESULT_INVALID_FORMAT,
  RESULT_FAIL,
};

class UpdateChecker {
public:
  static std::string gUpdateHost;
  static Sexy::Version gLatestVersion;
  static bool gIsOutdated;

  static UpdateCheckResult Check();

private:
};
