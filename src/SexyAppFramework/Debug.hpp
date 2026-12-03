#pragma once

#include <source_location>

extern thread_local bool gInAssert;

[[noreturn]] void FailDebugAssertion(const char *theMessage, std::source_location theLocation) noexcept;

#ifdef NDEBUG
inline constexpr bool DEBUG_ASSERTIONS_ENABLED = false;
#else
inline constexpr bool DEBUG_ASSERTIONS_ENABLED = true;
#endif

template <typename Predicate>
void DebugAssert(Predicate theCondition,
                 const char *theMessage = "Assertion failed",
                 std::source_location theLocation = std::source_location::current()) {
  if constexpr (DEBUG_ASSERTIONS_ENABLED) {
    if (!theCondition()) {
      FailDebugAssertion(theMessage, theLocation);
    }
  }
}
