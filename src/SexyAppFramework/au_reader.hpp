#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

struct AuFile {
  uint32_t mSampleRate = 0;
  uint32_t mChannels = 0;
  std::vector<int16_t> mSamples;
};

// Big-endian 32-bit reader
inline uint32_t ReadBigEndian32(const uint8_t *p) {
  return (static_cast<uint32_t>(p[0]) << 24u) | (static_cast<uint32_t>(p[1]) << 16u) | (static_cast<uint32_t>(p[2]) << 8u) | (static_cast<uint32_t>(p[3]));
}

// u-law decoder (G.711 u-law, 8-bit -> 16-bit PCM)
inline int16_t UlawDecode(uint8_t theCode) {
  const unsigned int aCode = static_cast<unsigned int>(theCode) ^ 0xFFu;
  constexpr int BIAS = 0x84;
  const unsigned int aMantissa = ((aCode & 0x0Fu) << 3u) + BIAS;
  const unsigned int anExponent = (aCode & 0x70u) >> 4u;
  const auto aMagnitude = static_cast<int>(aMantissa << anExponent) - BIAS;
  return static_cast<int16_t>((aCode & 0x80u) != 0 ? -aMagnitude : aMagnitude);
}

inline bool LoadAU(const uint8_t *theData, size_t theSize, AuFile &theOut) {
  if (theData == nullptr || theSize < 24) {
    return false;
  }
  const uint32_t aMagic = ReadBigEndian32(theData + 0);
  const uint32_t aOffset = ReadBigEndian32(theData + 4);
  uint32_t const aRawDataSize = ReadBigEndian32(theData + 8);
  const uint32_t aEncoding = ReadBigEndian32(theData + 12);
  const uint32_t aSampleRate = ReadBigEndian32(theData + 16);
  const uint32_t aChannels = ReadBigEndian32(theData + 20);

  if (aMagic != 0x2e736e64u) { // ".snd"
    return false;
  }
  if (aOffset > theSize || aChannels == 0) {
    return false;
  }
  size_t aDataSize = aRawDataSize;
  if (aRawDataSize == 0xFFFFFFFFu) {
    aDataSize = theSize - aOffset;
  }
  if (aDataSize > theSize - aOffset) {
    return false;
  }

  const uint8_t *aAudio = theData + aOffset;
  theOut.mSampleRate = aSampleRate;
  theOut.mChannels = aChannels;
  theOut.mSamples.clear();

  if (aEncoding == 1) { // u-law
    theOut.mSamples.reserve(aDataSize);
    for (size_t i = 0; i < aDataSize; ++i) {
      theOut.mSamples.push_back(UlawDecode(aAudio[i]));
    }
  } else if (aEncoding == 2) { // 8-bit signed linear PCM
    theOut.mSamples.reserve(aDataSize);
    for (size_t i = 0; i < aDataSize; ++i) {
      theOut.mSamples.push_back(static_cast<int16_t>(static_cast<int8_t>(aAudio[i]) * 256));
    }
  } else if (aEncoding >= 3 && aEncoding <= 5) { // Signed big-endian PCM. Keep the high 16 bits.
    const size_t aSampleSize = aEncoding - 1;
    theOut.mSamples.reserve(aDataSize / aSampleSize);
    for (size_t i = 0; i + aSampleSize <= aDataSize; i += aSampleSize) {
      const unsigned int aBits = (static_cast<unsigned int>(aAudio[i]) << 8u) | aAudio[i + 1];
      theOut.mSamples.push_back(static_cast<int16_t>(aBits));
    }
  } else {
    return false; // unsupported encoding
  }
  return true;
}
