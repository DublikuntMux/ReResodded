/*
Copyright (C) 1997 - 2002, Makoto Matsumoto and Takuji Nishimura,
All rights reserved.

Redistribution and use in source and binary forms, with or without
modification, are permitted provided that the following conditions
are met:

1. Redistributions of source code must retain the above copyright
notice, this list of conditions and the following disclaimer.

2. Redistributions in binary form must reproduce the above copyright
notice, this list of conditions and the following disclaimer in the
documentation and/or other materials provided with the distribution.

3. The names of its contributors may not be used to endorse or promote
products derived from this software without specific prior written
permission.

THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
"AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR
A PARTICULAR PURPOSE ARE DISCLAIMED.  IN NO EVENT SHALL THE COPYRIGHT OWNER OR
CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL,
EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF
LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING
NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS
SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.


Any feedback is very welcome.
http://www.math.sci.hiroshima-u.ac.jp/~m-mat/MT/emt.html
email: m-mat @ math.sci.hiroshima-u.ac.jp (remove space)
*/

#include "MTRand.hpp"

#include <array>
#include <cstdint>
#include <cstring>
#include <string>

#include "Debug.hpp"

bool Sexy::MTRand::gIgnoreAssert = false;

using namespace Sexy;

namespace {
/* Period parameters */
constexpr int MTRAND_M = 397;
constexpr uint32_t MATRIX_A = 0x9908b0dfU;   // constant vector a
constexpr uint32_t UPPER_MASK = 0x80000000U; // most significant w-r bits
constexpr uint32_t LOWER_MASK = 0x7fffffffU; // least significant r bits

/* Tempering parameters */
constexpr uint32_t TEMPERING_MASK_B = 0x9d2c5680U;
constexpr uint32_t TEMPERING_MASK_C = 0xefc60000U;
int gRandAllowed = 0;
} // namespace

MTRand::MTRand(const std::string &theSerialData) : mStateIndex(MTRAND_N + 1) {
  SRand(theSerialData);
  /* mti==MTRAND_N+1 means mt[MTRAND_N] is not initialized */
}

MTRand::MTRand(unsigned long theSeed) {
  SRand(theSeed);
}

MTRand::MTRand() {
  SRand(4357);
}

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

void MTRand::SRand(const std::string &theSerialData) {
  if (theSerialData.size() == MTRAND_N * 4) {
    memcpy(mState.data(), theSerialData.c_str(), MTRAND_N * 4);
  } else {
    SRand(4357);
  }
}

void MTRand::SRand(unsigned long theSeed) {
  if (theSeed == 0) {
    theSeed = 4357;
  }

  /* setting initial seeds to mt[MTRAND_N] using         */
  /* the generator Line 25 of Table 1 in          */
  /* [KNUTH 1981, The Art of Computer Programming */
  /*    Vol. 2 (2nd Ed.), pp102]                  */
  mState[0] = static_cast<uint32_t>(theSeed) & 0xffffffffU;
  for (mStateIndex = 1; mStateIndex < MTRAND_N; mStateIndex++) {
    mState[mStateIndex] = (1812433253U * (mState[mStateIndex - 1] ^ (mState[mStateIndex - 1] >> 30u)) + static_cast<uint32_t>(mStateIndex));
  }
}

unsigned long MTRand::Next() {
  DebugAssert([&] { return gRandAllowed == 0 || gIgnoreAssert; });
  return NextNoAssert();
}

unsigned long MTRand::NextNoAssert() {
  static constexpr std::array<uint32_t, 2> MAG_01 = {0x0U, MATRIX_A};
  /* mag01[x] = x * MATRIX_A  for x=0,1 */

  if (mStateIndex >= MTRAND_N) { /* generate MTRAND_N words at one time */
    int kk = 0;

    for (; kk < MTRAND_N - MTRAND_M; kk++) {
      const uint32_t y = (mState[kk] & UPPER_MASK) | (mState[kk + 1] & LOWER_MASK);
      mState[kk] = mState[kk + MTRAND_M] ^ (y >> 1u) ^ MAG_01[y & 0x1UL];
    }
    for (; kk < MTRAND_N - 1; kk++) {
      const uint32_t y = (mState[kk] & UPPER_MASK) | (mState[kk + 1] & LOWER_MASK);
      mState[kk] = mState[kk + (MTRAND_M - MTRAND_N)] ^ (y >> 1u) ^ MAG_01[y & 0x1UL];
    }
    const uint32_t y = (mState[MTRAND_N - 1] & UPPER_MASK) | (mState[0] & LOWER_MASK);
    mState[MTRAND_N - 1] = mState[MTRAND_M - 1] ^ (y >> 1u) ^ MAG_01[y & 0x1UL];

    mStateIndex = 0;
  }

  uint32_t y = mState[mStateIndex++];
  y ^= y >> 11u;
  y ^= (y << 7u) & TEMPERING_MASK_B;
  y ^= (y << 15u) & TEMPERING_MASK_C;
  y ^= y >> 18u;

  y &= 0x7FFFFFFFu;

  return y;
}

unsigned long MTRand::NextNoAssert(unsigned long theRange) {
  if (theRange == 0) {
    return 0;
  }
  return NextNoAssert() % theRange;
}

unsigned long MTRand::Next(unsigned long theRange) {
  DebugAssert([&] { return gRandAllowed == 0 || gIgnoreAssert; });
  return NextNoAssert(theRange);
}

int MTRand::Next(int theRange) {
  if (theRange <= 0) {
    return 0;
  }
  return static_cast<int>(Next(static_cast<unsigned long>(theRange)));
}

float MTRand::NextNoAssert(float theRange) {
  return static_cast<float>(static_cast<double>(NextNoAssert()) / static_cast<double>(0x7FFFFFFF) * theRange);
}

float MTRand::Next(float theRange) {
  DebugAssert([&] { return gRandAllowed == 0 || gIgnoreAssert; });
  return NextNoAssert(theRange);
}

std::string MTRand::Serialize() const {
  std::string aString;

  aString.resize(MTRAND_N * 4);
  memcpy(aString.data(), mState.data(), MTRAND_N * 4);

  return aString;
}
