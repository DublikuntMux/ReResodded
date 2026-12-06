#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <optional>
#include <span>
#include <vector>

#include <gif_lib.h>

#include "Codecs.hpp"
#include "ImageLib.hpp"

namespace ImageLib::Detail {
namespace {

struct GifMemoryReader {
  std::span<const uint8_t> mData;
  size_t mOffset = 0;
};

struct GifGuard {
  GifFileType *mGif = nullptr;

  explicit GifGuard(GifFileType *theGif) : mGif(theGif) {}
  GifGuard(const GifGuard &) = delete;
  GifGuard &operator=(const GifGuard &) = delete;

  ~GifGuard() {
    if (mGif != nullptr) {
      int anError = 0;
      DGifCloseFile(mGif, &anError);
    }
  }
};

// giflib requires this InputFunc callback signature.
// NOLINTNEXTLINE(misc-const-correctness)
int GifReadCallback(GifFileType *theGif, GifByteType *theOut, int theLength) {
  if (theGif == nullptr || theGif->UserData == nullptr || theLength <= 0) {
    return 0;
  }
  auto *aReader = static_cast<GifMemoryReader *>(theGif->UserData);
  const size_t aRemaining = aReader->mData.size() - aReader->mOffset;
  const size_t aToRead = std::min(static_cast<size_t>(theLength), aRemaining);
  if (aToRead > 0) {
    std::memcpy(theOut, aReader->mData.data() + aReader->mOffset, aToRead);
    aReader->mOffset += aToRead;
  }
  return static_cast<int>(aToRead);
}

void CopyGifRow(const GifByteType *theSrcRow,
                int theFrameLeft,
                int theFrameWidth,
                int theCanvasWidth,
                int theDestY,
                const ColorMapObject &theColorMap,
                int theTransparentIndex,
                std::vector<uint8_t> &theRgba) {
  if (theDestY < 0) {
    return;
  }
  for (int x = 0; x < theFrameWidth; ++x) {
    const int aDestX = theFrameLeft + x;
    if (aDestX < 0 || aDestX >= theCanvasWidth) {
      continue;
    }
    const int aColorIndex = theSrcRow[x];
    if (aColorIndex == theTransparentIndex || aColorIndex < 0 || aColorIndex >= theColorMap.ColorCount) {
      continue;
    }
    const GifColorType &aColor = theColorMap.Colors[aColorIndex];
    const size_t aDstOffset = (static_cast<size_t>(theDestY) * static_cast<size_t>(theCanvasWidth) + static_cast<size_t>(aDestX)) * 4;
    theRgba[aDstOffset + 0] = aColor.Red;
    theRgba[aDstOffset + 1] = aColor.Green;
    theRgba[aDstOffset + 2] = aColor.Blue;
    theRgba[aDstOffset + 3] = 255;
  }
}

} // namespace

std::optional<DecodedPixels> DecodeGif(std::span<const uint8_t> theData) {
  if (theData.size() < 6 ||
      (std::memcmp(theData.data(), "GIF87a", 6) != 0 && std::memcmp(theData.data(), "GIF89a", 6) != 0)) {
    return std::nullopt;
  }

  GifMemoryReader aReader{theData, 0};
  int anError = 0;
  const GifGuard aGuard(DGifOpen(&aReader, GifReadCallback, &anError));
  if (aGuard.mGif == nullptr || DGifSlurp(aGuard.mGif) != GIF_OK) {
    return std::nullopt;
  }

  const GifFileType *aGif = aGuard.mGif;
  if (aGif->ImageCount <= 0 || !ValidateDimensions(aGif->SWidth, aGif->SHeight, 4)) {
    return std::nullopt;
  }

  // For animated GIFs the loader reads the first image, which is the only frame we use.
  const SavedImage &aFrame = aGif->SavedImages[0];
  const ColorMapObject *aColorMap = aFrame.ImageDesc.ColorMap != nullptr ? aFrame.ImageDesc.ColorMap : aGif->SColorMap;
  if (aColorMap == nullptr || aFrame.RasterBits == nullptr ||
      aFrame.ImageDesc.Width <= 0 || aFrame.ImageDesc.Height <= 0) {
    return std::nullopt;
  }

  GraphicsControlBlock aGcb{};
  const bool aHasGcb = DGifSavedExtensionToGCB(aGuard.mGif, 0, &aGcb) == GIF_OK;
  const int aTransparentIndex = (aHasGcb && aGcb.TransparentColor != NO_TRANSPARENT_COLOR)
                                    ? aGcb.TransparentColor
                                    : -1;

  const int aCanvasWidth = aGif->SWidth;
  const int aCanvasHeight = aGif->SHeight;
  const size_t aPixelCount = static_cast<size_t>(aCanvasWidth) * static_cast<size_t>(aCanvasHeight);

  DecodedPixels aResult;
  aResult.mWidth = aCanvasWidth;
  aResult.mHeight = aCanvasHeight;
  aResult.mSourceChannels = aTransparentIndex >= 0 ? 4 : 3;
  aResult.mRgba.assign(aPixelCount * 4, 0);

  if (aTransparentIndex < 0 && aGif->SColorMap != nullptr &&
      aGif->SBackGroundColor >= 0 && aGif->SBackGroundColor < aGif->SColorMap->ColorCount) {
    const GifColorType &aBg = aGif->SColorMap->Colors[aGif->SBackGroundColor];
    for (size_t i = 0; i < aPixelCount; ++i) {
      aResult.mRgba[i * 4 + 0] = aBg.Red;
      aResult.mRgba[i * 4 + 1] = aBg.Green;
      aResult.mRgba[i * 4 + 2] = aBg.Blue;
      aResult.mRgba[i * 4 + 3] = 255;
    }
  }

  const int aFrameLeft = aFrame.ImageDesc.Left;
  const int aFrameTop = aFrame.ImageDesc.Top;
  const int aFrameWidth = aFrame.ImageDesc.Width;
  const int aFrameHeight = aFrame.ImageDesc.Height;

  if (aFrame.ImageDesc.Interlace) {
    constexpr std::array<int, 4> PASS_OFFSET = {0, 4, 2, 1};
    constexpr std::array<int, 4> PASS_JUMP = {8, 8, 4, 2};
    int aSrcRow = 0;
    for (size_t aPass = 0; aPass < PASS_OFFSET.size(); ++aPass) {
      for (int y = PASS_OFFSET[aPass]; y < aFrameHeight && aSrcRow < aFrameHeight; y += PASS_JUMP[aPass], ++aSrcRow) {
        const int aDestY = aFrameTop + y;
        if (aDestY >= aCanvasHeight) {
          continue;
        }
        const GifByteType *aRowData = aFrame.RasterBits + static_cast<size_t>(aSrcRow) * static_cast<size_t>(aFrameWidth);
        CopyGifRow(aRowData, aFrameLeft, aFrameWidth, aCanvasWidth, aDestY, *aColorMap, aTransparentIndex, aResult.mRgba);
      }
    }
  } else {
    for (int y = 0; y < aFrameHeight; ++y) {
      const int aDestY = aFrameTop + y;
      if (aDestY >= aCanvasHeight) {
        continue;
      }
      const GifByteType *aRowData = aFrame.RasterBits + static_cast<size_t>(y) * static_cast<size_t>(aFrameWidth);
      CopyGifRow(aRowData, aFrameLeft, aFrameWidth, aCanvasWidth, aDestY, *aColorMap, aTransparentIndex, aResult.mRgba);
    }
  }

  return aResult;
}

} // namespace ImageLib::Detail
