#include <csetjmp>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <limits>
#include <optional>
#include <span>
#include <vector>

#include <jpeglib.h>

#include "Codecs.hpp"
#include "ImageLib.hpp"

namespace ImageLib::Detail {
namespace {

struct JpegErrorState {
  jpeg_error_mgr mBase{};
  std::jmp_buf mJumpBuffer{};
};

struct JpegDecompressGuard {
  jpeg_decompress_struct mInfo{};

  JpegDecompressGuard() {
    jpeg_create_decompress(&mInfo);
  }
  JpegDecompressGuard(const JpegDecompressGuard &) = delete;
  JpegDecompressGuard &operator=(const JpegDecompressGuard &) = delete;

  ~JpegDecompressGuard() {
    jpeg_destroy_decompress(&mInfo);
  }
};

struct JpegCompressGuard {
  jpeg_compress_struct mInfo{};

  JpegCompressGuard() {
    jpeg_create_compress(&mInfo);
  }
  JpegCompressGuard(const JpegCompressGuard &) = delete;
  JpegCompressGuard &operator=(const JpegCompressGuard &) = delete;

  ~JpegCompressGuard() {
    jpeg_destroy_compress(&mInfo);
  }
};

struct JpegBufferGuard {
  unsigned char *mData = nullptr;

  JpegBufferGuard() = default;
  JpegBufferGuard(const JpegBufferGuard &) = delete;
  JpegBufferGuard &operator=(const JpegBufferGuard &) = delete;

  ~JpegBufferGuard() {
    // libjpeg's jpeg_mem_dest allocates with malloc and requires free.
    // NOLINTNEXTLINE(cppcoreguidelines-no-malloc)
    std::free(mData);
  }
};

void JpegErrorExit(j_common_ptr theCommon) {
  auto *aState = static_cast<JpegErrorState *>(theCommon->client_data);
  // libjpeg's C error-handling API requires setjmp/longjmp.
  // NOLINTNEXTLINE(modernize-avoid-setjmp-longjmp)
  std::longjmp(aState->mJumpBuffer, 1);
}

void JpegOutputMessage(j_common_ptr /*theCommon*/) {}

void InitErrorState(JpegErrorState &theState, j_common_ptr theCommon) {
  theCommon->err = jpeg_std_error(&theState.mBase);
  theState.mBase.error_exit = JpegErrorExit;
  theState.mBase.output_message = JpegOutputMessage;
  theCommon->client_data = &theState;
}

// Keep non-trivial C++ objects outside the setjmp frame.
bool ReadJpegInto(JpegDecompressGuard &theGuard,
                  JpegErrorState &theError,
                  std::span<const uint8_t> theData,
                  DecodedPixels &theResult,
                  std::vector<JSAMPLE> &theScanline) {
  // NOLINTNEXTLINE(modernize-avoid-setjmp-longjmp)
  if (setjmp(theError.mJumpBuffer) != 0) {
    return false;
  }

  jpeg_mem_src(&theGuard.mInfo, theData.data(), static_cast<unsigned long>(theData.size()));
  if (jpeg_read_header(&theGuard.mInfo, TRUE) != JPEG_HEADER_OK) {
    return false;
  }

  const bool aIsCmyk = theGuard.mInfo.jpeg_color_space == JCS_CMYK || theGuard.mInfo.jpeg_color_space == JCS_YCCK;
  theResult.mSourceChannels = theGuard.mInfo.jpeg_color_space == JCS_GRAYSCALE ? 1 : 3;
  theGuard.mInfo.out_color_space = aIsCmyk ? JCS_CMYK : JCS_RGB;

  jpeg_start_decompress(&theGuard.mInfo);

  if (theGuard.mInfo.output_width == 0 || theGuard.mInfo.output_height == 0 ||
      theGuard.mInfo.output_width > static_cast<JDIMENSION>(std::numeric_limits<int>::max()) ||
      theGuard.mInfo.output_height > static_cast<JDIMENSION>(std::numeric_limits<int>::max())) {
    return false;
  }

  const int aWidth = static_cast<int>(theGuard.mInfo.output_width);
  const int aHeight = static_cast<int>(theGuard.mInfo.output_height);
  if (!ValidateDimensions(aWidth, aHeight, 4)) {
    return false;
  }

  const int anOutComponents = theGuard.mInfo.output_components;
  if ((aIsCmyk && anOutComponents != 4) || (!aIsCmyk && anOutComponents != 3)) {
    return false;
  }

  theResult.mWidth = aWidth;
  theResult.mHeight = aHeight;
  theResult.mRgba.resize(static_cast<size_t>(aWidth) * static_cast<size_t>(aHeight) * 4);
  theScanline.resize(static_cast<size_t>(aWidth) * static_cast<size_t>(anOutComponents));

  JSAMPROW aRowPtr = theScanline.data();
  for (int y = 0; y < aHeight; ++y) {
    if (jpeg_read_scanlines(&theGuard.mInfo, &aRowPtr, 1) != 1) {
      return false;
    }

    uint8_t *dst = theResult.mRgba.data() + static_cast<size_t>(y) * static_cast<size_t>(aWidth) * 4;
    if (aIsCmyk) {
      for (int x = 0; x < aWidth; ++x) {
        const size_t aSrcIndex = static_cast<size_t>(x) * 4;
        const uint32_t k = theScanline[aSrcIndex + 3];
        dst[0] = static_cast<uint8_t>((static_cast<uint32_t>(theScanline[aSrcIndex + 0]) * k) / 255u);
        dst[1] = static_cast<uint8_t>((static_cast<uint32_t>(theScanline[aSrcIndex + 1]) * k) / 255u);
        dst[2] = static_cast<uint8_t>((static_cast<uint32_t>(theScanline[aSrcIndex + 2]) * k) / 255u);
        dst[3] = 255;
        dst += 4;
      }
    } else {
      for (int x = 0; x < aWidth; ++x) {
        const size_t aSrcIndex = static_cast<size_t>(x) * 3;
        dst[0] = theScanline[aSrcIndex + 0];
        dst[1] = theScanline[aSrcIndex + 1];
        dst[2] = theScanline[aSrcIndex + 2];
        dst[3] = 255;
        dst += 4;
      }
    }
  }

  jpeg_finish_decompress(&theGuard.mInfo);
  return true;
}

bool WriteJpegToBuffer(JpegCompressGuard &theGuard,
                       JpegErrorState &theError,
                       int theWidth,
                       int theHeight,
                       std::span<const uint8_t> theRgb,
                       std::vector<JSAMPLE> &theScanline,
                       JpegBufferGuard &theOutBuffer,
                       unsigned long &theOutSize) {
  // NOLINTNEXTLINE(modernize-avoid-setjmp-longjmp)
  if (setjmp(theError.mJumpBuffer) != 0) {
    return false;
  }

  jpeg_mem_dest(&theGuard.mInfo, &theOutBuffer.mData, &theOutSize);

  theGuard.mInfo.image_width = static_cast<JDIMENSION>(theWidth);
  theGuard.mInfo.image_height = static_cast<JDIMENSION>(theHeight);
  theGuard.mInfo.input_components = 3;
  theGuard.mInfo.in_color_space = JCS_RGB;

  jpeg_set_defaults(&theGuard.mInfo);
  jpeg_set_quality(&theGuard.mInfo, 100, TRUE);
  jpeg_start_compress(&theGuard.mInfo, TRUE);

  const size_t aRowBytes = static_cast<size_t>(theWidth) * 3;
  theScanline.resize(aRowBytes);
  JSAMPROW aRowPtr = theScanline.data();
  for (int y = 0; y < theHeight; ++y) {
    std::memcpy(theScanline.data(), theRgb.data() + static_cast<size_t>(y) * aRowBytes, aRowBytes);
    jpeg_write_scanlines(&theGuard.mInfo, &aRowPtr, 1);
  }

  jpeg_finish_compress(&theGuard.mInfo);
  return true;
}

} // namespace

std::optional<DecodedPixels> DecodeJpeg(std::span<const uint8_t> theData) {
  if (theData.size() < 3 || theData[0] != 0xFF || theData[1] != 0xD8 || theData[2] != 0xFF ||
      theData.size() > std::numeric_limits<unsigned long>::max()) {
    return std::nullopt;
  }

  JpegDecompressGuard aGuard;
  JpegErrorState anError;
  // NOLINTNEXTLINE(cppcoreguidelines-pro-type-reinterpret-cast)
  InitErrorState(anError, reinterpret_cast<j_common_ptr>(&aGuard.mInfo));

  DecodedPixels aResult;
  std::vector<JSAMPLE> aScanline;
  if (!ReadJpegInto(aGuard, anError, theData, aResult, aScanline)) {
    return std::nullopt;
  }
  return aResult;
}

bool EncodeJpeg(const std::filesystem::path &thePath,
                int theWidth,
                int theHeight,
                std::span<const uint8_t> theRgb) {
  if (!ValidateDimensions(theWidth, theHeight, 3)) {
    return false;
  }

  const size_t anExpectedBytes = static_cast<size_t>(theWidth) * static_cast<size_t>(theHeight) * 3;
  if (theRgb.size() < anExpectedBytes) {
    return false;
  }

  JpegCompressGuard aGuard;
  JpegErrorState anError;
  // NOLINTNEXTLINE(cppcoreguidelines-pro-type-reinterpret-cast)
  InitErrorState(anError, reinterpret_cast<j_common_ptr>(&aGuard.mInfo));

  std::vector<JSAMPLE> aScanline;
  JpegBufferGuard anOutBuffer;
  unsigned long anOutSize = 0;
  if (!WriteJpegToBuffer(aGuard, anError, theWidth, theHeight, theRgb, aScanline, anOutBuffer, anOutSize) ||
      anOutBuffer.mData == nullptr) {
    return false;
  }

  return WriteBinaryFile(thePath, std::span<const uint8_t>(anOutBuffer.mData, anOutSize));
}

} // namespace ImageLib::Detail
