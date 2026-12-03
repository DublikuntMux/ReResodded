#pragma once

#include <array>
#include <cstdint>
#include <string>

namespace Sexy {

inline constexpr int MTRAND_N = 624;

class MTRand {
  std::array<uint32_t, MTRAND_N> mState{}; /* the array for the state vector  */
  int mStateIndex{};

public:
  explicit MTRand(const std::string &theSerialData);
  explicit MTRand(unsigned long theSeed);
  MTRand();

  void SRand(const std::string &theSerialData);
  void SRand(unsigned long theSeed);
  unsigned long NextNoAssert();
  unsigned long Next();
  unsigned long NextNoAssert(unsigned long theRange);
  unsigned long Next(unsigned long theRange);
  int Next(int theRange);
  float NextNoAssert(float theRange);
  float Next(float theRange);

  std::string Serialize() const;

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
