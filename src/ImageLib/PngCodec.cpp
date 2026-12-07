#include <csetjmp>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <limits>
#include <optional>
#include <span>
#include <vector>

#include <png.h>

#include "Codecs.hpp"
#include "ImageLib.hpp"
#include <pngconf.h>

namespace ImageLib::Detail {
namespace {

struct PngMemoryReader {
  std::span<const uint8_t> mData;
  size_t mOffset = 0;
};

struct PngReadGuard {
  png_structp mPng = nullptr;
  png_infop mInfo = nullptr;

  PngReadGuard() = default;
  PngReadGuard(const PngReadGuard &) = delete;
  PngReadGuard &operator=(const PngReadGuard &) = delete;

  ~PngReadGuard() {
    if (mPng != nullptr) {
      png_destroy_read_struct(&mPng, &mInfo, nullptr);
    }
  }
};

struct PngWriteGuard {
  png_structp mPng = nullptr;
  png_infop mInfo = nullptr;

  PngWriteGuard() = default;
  PngWriteGuard(const PngWriteGuard &) = delete;
  PngWriteGuard &operator=(const PngWriteGuard &) = delete;

  ~PngWriteGuard() {
    if (mPng != nullptr) {
      png_destroy_write_struct(&mPng, &mInfo);
    }
  }
};

void PngErrorCallback(png_structp thePng, png_const_charp /*theMessage*/) {
  png_longjmp(thePng, 1);
}

void PngWarningCallback(png_structp /*thePng*/, png_const_charp /*theMessage*/) {}

void PngReadCallback(png_structp thePng, png_bytep theOut, size_t theCount) {
  auto *aReader = static_cast<PngMemoryReader *>(png_get_io_ptr(thePng));
  if (aReader == nullptr || theCount > aReader->mData.size() - aReader->mOffset) {
    png_error(thePng, "Unexpected end of PNG data");
  }
  std::memcpy(theOut, aReader->mData.data() + aReader->mOffset, theCount);
  aReader->mOffset += theCount;
}

void PngWriteCallback(png_structp thePng, png_bytep theData, size_t theLength) {
  auto *aBuffer = static_cast<std::vector<uint8_t> *>(png_get_io_ptr(thePng));
  if (aBuffer == nullptr) {
    png_error(thePng, "Invalid PNG output buffer");
  }
  aBuffer->insert(aBuffer->end(), theData, theData + theLength);
}

void PngFlushCallback(png_structp /*thePng*/) {}

int SourceChannelsForPng(png_byte theColorType, bool theHasTrns) {
  switch (theColorType) {
  case PNG_COLOR_TYPE_GRAY:
    return theHasTrns ? 2 : 1;
  case PNG_COLOR_TYPE_GRAY_ALPHA:
    return 2;
  case PNG_COLOR_TYPE_PALETTE:
  case PNG_COLOR_TYPE_RGB:
    return theHasTrns ? 4 : 3;
  case PNG_COLOR_TYPE_RGBA:
    return 4;
  default:
    return 0;
  }
}

// Keep non-trivial C++ objects outside the setjmp frame.
bool ReadPngInto(const PngReadGuard &theGuard,
                 PngMemoryReader &theReader,
                 DecodedPixels &theResult,
                 std::vector<png_bytep> &theRows) {
  // libpng's C error-handling API requires setjmp/longjmp.
  // NOLINTNEXTLINE(modernize-avoid-setjmp-longjmp)
  if (setjmp(png_jmpbuf(theGuard.mPng)) != 0) {
    return false;
  }

  png_set_read_fn(theGuard.mPng, &theReader, PngReadCallback);
  png_read_info(theGuard.mPng, theGuard.mInfo);

  const png_uint_32 aRawWidth = png_get_image_width(theGuard.mPng, theGuard.mInfo);
  const png_uint_32 aRawHeight = png_get_image_height(theGuard.mPng, theGuard.mInfo);
  if (aRawWidth == 0 || aRawHeight == 0 ||
      aRawWidth > static_cast<png_uint_32>(std::numeric_limits<int>::max()) ||
      aRawHeight > static_cast<png_uint_32>(std::numeric_limits<int>::max())) {
    return false;
  }

  const int aWidth = static_cast<int>(aRawWidth);
  const int aHeight = static_cast<int>(aRawHeight);
  if (!ValidateDimensions(aWidth, aHeight, 4)) {
    return false;
  }

  const png_byte aColorType = png_get_color_type(theGuard.mPng, theGuard.mInfo);
  const png_byte aBitDepth = png_get_bit_depth(theGuard.mPng, theGuard.mInfo);
  const bool aHasTrns = png_get_valid(theGuard.mPng, theGuard.mInfo, PNG_INFO_tRNS) != 0;

  if (aBitDepth == 16) {
    png_set_strip_16(theGuard.mPng);
  }
  if (aColorType == PNG_COLOR_TYPE_PALETTE) {
    png_set_palette_to_rgb(theGuard.mPng);
  }
  if (aColorType == PNG_COLOR_TYPE_GRAY && aBitDepth < 8) {
    png_set_expand_gray_1_2_4_to_8(theGuard.mPng);
  }
  if (aHasTrns) {
    png_set_tRNS_to_alpha(theGuard.mPng);
  }
  if (aColorType == PNG_COLOR_TYPE_RGB || aColorType == PNG_COLOR_TYPE_GRAY || aColorType == PNG_COLOR_TYPE_PALETTE) {
    png_set_filler(theGuard.mPng, 0xFF, PNG_FILLER_AFTER);
  }
  if (aColorType == PNG_COLOR_TYPE_GRAY || aColorType == PNG_COLOR_TYPE_GRAY_ALPHA) {
    png_set_gray_to_rgb(theGuard.mPng);
  }

  png_read_update_info(theGuard.mPng, theGuard.mInfo);

  const size_t aRowBytes = static_cast<size_t>(aWidth) * 4;
  if (png_get_rowbytes(theGuard.mPng, theGuard.mInfo) != aRowBytes) {
    return false;
  }

  theResult.mWidth = aWidth;
  theResult.mHeight = aHeight;
  theResult.mSourceChannels = SourceChannelsForPng(aColorType, aHasTrns);
  theResult.mRgba.resize(aRowBytes * static_cast<size_t>(aHeight));

  theRows.resize(static_cast<size_t>(aHeight));
  for (int y = 0; y < aHeight; ++y) {
    theRows[static_cast<size_t>(y)] = theResult.mRgba.data() + static_cast<size_t>(y) * aRowBytes;
  }

  png_read_image(theGuard.mPng, theRows.data());
  png_read_end(theGuard.mPng, nullptr);
  return true;
}

bool WritePngToBuffer(const PngWriteGuard &theGuard,
                      int theWidth,
                      int theHeight,
                      int theChannels,
                      int theColorType,
                      std::span<const uint8_t> thePixels,
                      std::vector<uint8_t> &theBuffer) {
  // libpng's C error-handling API requires setjmp/longjmp.
  // NOLINTNEXTLINE(modernize-avoid-setjmp-longjmp)
  if (setjmp(png_jmpbuf(theGuard.mPng)) != 0) {
    return false;
  }

  png_set_write_fn(theGuard.mPng, &theBuffer, PngWriteCallback, PngFlushCallback);
  png_set_IHDR(theGuard.mPng,
               theGuard.mInfo,
               static_cast<png_uint_32>(theWidth),
               static_cast<png_uint_32>(theHeight),
               8,
               theColorType,
               PNG_INTERLACE_NONE,
               PNG_COMPRESSION_TYPE_DEFAULT,
               PNG_FILTER_TYPE_DEFAULT);
  png_write_info(theGuard.mPng, theGuard.mInfo);

  const size_t aRowBytes = static_cast<size_t>(theWidth) * static_cast<size_t>(theChannels);
  for (int y = 0; y < theHeight; ++y) {
    png_write_row(theGuard.mPng, thePixels.data() + static_cast<size_t>(y) * aRowBytes);
  }

  png_write_end(theGuard.mPng, nullptr);
  return true;
}

} // namespace

std::optional<DecodedPixels> DecodePng(std::span<const uint8_t> theData) {
  if (theData.size() < 8 || png_sig_cmp(theData.data(), 0, 8) != 0) {
    return std::nullopt;
  }

  PngReadGuard aGuard;
  aGuard.mPng = png_create_read_struct(PNG_LIBPNG_VER_STRING, nullptr, PngErrorCallback, PngWarningCallback);
  if (aGuard.mPng == nullptr) {
    return std::nullopt;
  }
  aGuard.mInfo = png_create_info_struct(aGuard.mPng);
  if (aGuard.mInfo == nullptr) {
    return std::nullopt;
  }

  PngMemoryReader aReader{theData, 0};
  DecodedPixels aResult;
  std::vector<png_bytep> aRows;
  if (!ReadPngInto(aGuard, aReader, aResult, aRows)) {
    return std::nullopt;
  }
  return aResult;
}

bool EncodePng(const std::filesystem::path &thePath,
               int theWidth,
               int theHeight,
               int theChannels,
               std::span<const uint8_t> thePixels) {
  int aColorType = 0;
  switch (theChannels) {
  case 1:
    aColorType = PNG_COLOR_TYPE_GRAY;
    break;
  case 3:
    aColorType = PNG_COLOR_TYPE_RGB;
    break;
  case 4:
    aColorType = PNG_COLOR_TYPE_RGBA;
    break;
  default:
    return false;
  }

  if (!ValidateDimensions(theWidth, theHeight, theChannels)) {
    return false;
  }

  const size_t anExpectedBytes = static_cast<size_t>(theWidth) * static_cast<size_t>(theHeight) * static_cast<size_t>(theChannels);
  if (thePixels.size() < anExpectedBytes) {
    return false;
  }

  PngWriteGuard aGuard;
  aGuard.mPng = png_create_write_struct(PNG_LIBPNG_VER_STRING, nullptr, PngErrorCallback, PngWarningCallback);
  if (aGuard.mPng == nullptr) {
    return false;
  }
  aGuard.mInfo = png_create_info_struct(aGuard.mPng);
  if (aGuard.mInfo == nullptr) {
    return false;
  }

  std::vector<uint8_t> aBuffer;
  if (!WritePngToBuffer(aGuard, theWidth, theHeight, theChannels, aColorType, thePixels, aBuffer)) {
    return false;
  }
  return WriteBinaryFile(thePath, aBuffer);
}

} // namespace ImageLib::Detail
