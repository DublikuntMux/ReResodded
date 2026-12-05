#include "MTRand.hpp"

#include <cstdint>

#include "Debug.hpp"

bool Sexy::MTRand::gIgnoreAssert = false;

using namespace Sexy;

namespace {
constexpr uint32_t RESULT_MASK = 0x7FFFFFFFU;
int gRandAllowed = 0;

uint32_t ValidSeed(uint32_t theSeed) {
  return theSeed == 0 ? MTRAND_DEFAULT_SEED : theSeed;
}
} // namespace

MTRand::MTRand(uint32_t theSeed) : mEngine(ValidSeed(theSeed)) {}

void MTRand::SetRandAllowed(bool theAllowed) {
  if (theAllowed) {
    if (gRandAllowed > 0) {
      gRandAllowed--;
    } else {
      DebugAssert([] { return false; }, "Random access guard exited without being entered");
    }
  } else {
    gRandAllowed++;
  }
}

void MTRand::SRand(uint32_t theSeed) {
  mEngine.seed(ValidSeed(theSeed));
}

uint32_t MTRand::Next() {
  DebugAssert([&] { return gRandAllowed == 0 || gIgnoreAssert; });
  return static_cast<uint32_t>(mEngine()) & RESULT_MASK;
}

int MTRand::Next(int theRange) {
  if (theRange <= 0) {
    return 0;
  }
  return static_cast<int>(Next() % static_cast<uint32_t>(theRange));
}

float MTRand::Next(float theRange) {
  return static_cast<float>(static_cast<double>(Next()) / static_cast<double>(RESULT_MASK) * theRange);
}
