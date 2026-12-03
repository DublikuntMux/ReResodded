#pragma once

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <type_traits>
#include <vector>

inline constexpr uint32_t COMPILED_DEFINITION_MAGIC = 0x43444631U;

// ====================================================================================================
// Compress definition data header
// ----------------------------------------------------------------------------------------------------
// Header defining the important data of a compiled definition.
// ====================================================================================================
class CompiledDefinitionHeader {
public:
  uint32_t mCookie;           // Cache values ​​used for compression verification
  uint32_t mUncompressedSize; // Length of uncompressed data
  uint32_t mDataOffset;       // Where the data starts
};

class DefinitionCompiler {
public:
  std::vector<uint8_t> mBuffer;

  void Write(const void *theSrc, size_t theSize) {
    size_t const anOffset = mBuffer.size();
    mBuffer.resize(anOffset + theSize);
    memcpy(mBuffer.data() + anOffset, theSrc, theSize);
  }

  template <typename T>
  void Write(const T &theValue) {
    static_assert(std::is_trivially_copyable_v<T>, "Type cannot be copied");
    Write(&theValue, sizeof(T));
  }
};