#pragma once

#include <cstdint>
#include <random>

namespace Sexy {

inline constexpr uint32_t MTRAND_DEFAULT_SEED = 4357;

class MTRand {
  std::mt19937 mEngine;

public:
  explicit MTRand(uint32_t theSeed = MTRAND_DEFAULT_SEED);

  void SRand(uint32_t theSeed);
  // Results are kept to 31 bits so seeded sequences (level layouts) and Sexy::Rand() stay non-negative and
  // identical to the original game.
  uint32_t Next();
  int Next(int theRange);
  float Next(float theRange);

  static void SetRandAllowed(bool theAllowed);
  static bool gIgnoreAssert;
};

struct MTAutoDisallowRand {
  MTAutoDisallowRand() {
    MTRand::SetRandAllowed(false);
  }
  MTAutoDisallowRand(const MTAutoDisallowRand &) = delete;
  MTAutoDisallowRand &operator=(const MTAutoDisallowRand &) = delete;

  ~MTAutoDisallowRand() {
    MTRand::SetRandAllowed(true);
  }
};

} // namespace Sexy
