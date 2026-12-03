#include "Debug.hpp"

#include <cstdio>
#include <cstdlib>
#include <print>
#include <source_location>

thread_local bool gInAssert = false;

void FailDebugAssertion(const char *theMessage, std::source_location theLocation) noexcept {
  gInAssert = true;
  try {
    std::println(stderr, "{}:{}: {}: {}", theLocation.file_name(),
                 static_cast<unsigned int>(theLocation.line()), theLocation.function_name(), theMessage);
  } catch (...) {
    std::fputs(theMessage, stderr);
    std::fputc('\n', stderr);
  }
  std::abort();
}
