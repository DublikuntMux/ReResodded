#include <array>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <limits>
#include <optional>
#include <span>
#include <vector>

#include "Codecs.hpp"
#include "ImageLib.hpp"

namespace ImageLib::Detail {
namespace {

uint16_t ReadLe16(std::span<const uint8_t> theData, size_t theOffset) {
  return static_cast<uint16_t>(static_cast<unsigned int>(theData[theOffset]) |
                               (static_cast<unsigned int>(theData[theOffset + 1]) << 8u));
}

uint32_t ReadLe32(std::span<const uint8_t> theData, size_t theOffset) {
  return static_cast<uint32_t>(theData[theOffset]) |
         (static_cast<uint32_t>(theData[theOffset + 1]) << 8u) |
         (static_cast<uint32_t>(theData[theOffset + 2]) << 16u) |
         (static_cast<uint32_t>(theData[theOffset + 3]) << 24u);
}

void WriteLe16(std::vector<uint8_t> &theOut, uint16_t theValue) {
  const unsigned int aVal = theValue;
  theOut.push_back(static_cast<uint8_t>(aVal & 0xFFu));
  theOut.push_back(static_cast<uint8_t>((aVal >> 8u) & 0xFFu));
}

void WriteLe32(std::vector<uint8_t> &theOut, uint32_t theValue) {
  theOut.push_back(static_cast<uint8_t>(theValue & 0xFFu));
  theOut.push_back(static_cast<uint8_t>((theValue >> 8u) & 0xFFu));
  theOut.push_back(static_cast<uint8_t>((theValue >> 16u) & 0xFFu));
  theOut.push_back(static_cast<uint8_t>((theValue >> 24u) & 0xFFu));
}

std::array<uint8_t, 4> UnpackTgaColor(std::span<const uint8_t> theData,
                                      size_t theOffset,
                                      int theBitsPerPixel,
                                      bool theIsGrayscale,
                                      bool theHasAlphaBits) {
  if (theIsGrayscale) {
    const uint8_t aGray = theData[theOffset];
    const uint8_t anAlpha = theBitsPerPixel == 16 ? theData[theOffset + 1] : 255;
    return {aGray, aGray, aGray, anAlpha};
  }
  if (theBitsPerPixel == 15 || theBitsPerPixel == 16) {
    const unsigned int aValue = ReadLe16(theData, theOffset);
    const auto r = static_cast<uint8_t>((((aValue >> 10u) & 0x1Fu) * 255u + 15u) / 31u);
    const auto g = static_cast<uint8_t>((((aValue >> 5u) & 0x1Fu) * 255u + 15u) / 31u);
    const auto b = static_cast<uint8_t>(((aValue & 0x1Fu) * 255u + 15u) / 31u);
    uint8_t a = 255;
    if (theBitsPerPixel == 16 && theHasAlphaBits) {
      a = (aValue & 0x8000u) != 0u ? 255 : 0;
    }
    return {r, g, b, a};
  }
  if (theBitsPerPixel == 24) {
    return {theData[theOffset + 2], theData[theOffset + 1], theData[theOffset + 0], 255};
  }
  return {theData[theOffset + 2], theData[theOffset + 1], theData[theOffset + 0], theData[theOffset + 3]};
}

bool DecodeTgaPixels(std::span<const uint8_t> theData,
                     size_t &theOffset,
                     size_t thePixelCount,
                     size_t theBytesPerPixel,
                     bool theIsRle,
                     std::vector<uint8_t> &theRaw) {
  theRaw.resize(thePixelCount * theBytesPerPixel);
  if (!theIsRle) {
    if (theData.size() - theOffset < theRaw.size()) {
      return false;
    }
    for (size_t i = 0; i < theRaw.size(); ++i) {
      theRaw[i] = theData[theOffset + i];
    }
    theOffset += theRaw.size();
    return true;
  }

  size_t aWrittenPixels = 0;
  while (aWrittenPixels < thePixelCount) {
    if (theOffset >= theData.size()) {
      return false;
    }
    const uint8_t aPacket = theData[theOffset++];
    const size_t aCount = static_cast<size_t>(aPacket & 0x7Fu) + 1;
    if (aCount > thePixelCount - aWrittenPixels) {
      return false;
    }
    if ((aPacket & 0x80u) != 0u) {
      if (theData.size() - theOffset < theBytesPerPixel) {
        return false;
      }
      for (size_t p = 0; p < aCount; ++p) {
        const size_t aDst = (aWrittenPixels + p) * theBytesPerPixel;
        for (size_t b = 0; b < theBytesPerPixel; ++b) {
          theRaw[aDst + b] = theData[theOffset + b];
        }
      }
      theOffset += theBytesPerPixel;
    } else {
      const size_t aChunkBytes = aCount * theBytesPerPixel;
      if (theData.size() - theOffset < aChunkBytes) {
        return false;
      }
      const size_t aDst = aWrittenPixels * theBytesPerPixel;
      for (size_t i = 0; i < aChunkBytes; ++i) {
        theRaw[aDst + i] = theData[theOffset + i];
      }
      theOffset += aChunkBytes;
    }
    aWrittenPixels += aCount;
  }
  return true;
}

} // namespace

std::optional<DecodedPixels> DecodeBmp(std::span<const uint8_t> theData) {
  if (theData.size() < 54 || theData[0] != 'B' || theData[1] != 'M') {
    return std::nullopt;
  }

  const uint32_t aPixelOffset = ReadLe32(theData, 10);
  const uint32_t aHeaderSize = ReadLe32(theData, 14);
  if (aHeaderSize < 40 || static_cast<size_t>(14) + aHeaderSize > theData.size() || aPixelOffset > theData.size()) {
    return std::nullopt;
  }

  const auto aRawWidth = static_cast<int32_t>(ReadLe32(theData, 18));
  const auto aRawHeight = static_cast<int32_t>(ReadLe32(theData, 22));
  const uint16_t aPlanes = ReadLe16(theData, 26);
  const uint16_t aBitCount = ReadLe16(theData, 28);
  const uint32_t aCompression = ReadLe32(theData, 30);

  if (aPlanes != 1 || aRawWidth <= 0 || aRawHeight == 0 || aRawHeight == std::numeric_limits<int32_t>::min()) {
    return std::nullopt;
  }

  const bool aTopDown = aRawHeight < 0;
  const int aWidth = aRawWidth;
  const int aHeight = aTopDown ? -aRawHeight : aRawHeight;
  if (!ValidateDimensions(aWidth, aHeight, 4)) {
    return std::nullopt;
  }

  if (aCompression != 0 && (aCompression != 3 || aBitCount != 32)) {
    return std::nullopt;
  }
  if (aBitCount != 8 && aBitCount != 24 && aBitCount != 32) {
    return std::nullopt;
  }

  const size_t aBytesPerPixel = aBitCount / 8;
  const size_t aRowStride = ((static_cast<size_t>(aWidth) * aBytesPerPixel) + 3u) & ~size_t{3};
  if (aRowStride > (theData.size() - aPixelOffset) / static_cast<size_t>(aHeight)) {
    return std::nullopt;
  }

  const size_t aPaletteOffset = 14 + static_cast<size_t>(aHeaderSize);
  const uint32_t aUsedColors = ReadLe32(theData, 46);
  size_t aPaletteEntries = 0;
  if (aBitCount == 8) {
    aPaletteEntries = aUsedColors == 0 ? 256u : static_cast<size_t>(aUsedColors);
  }
  if (aBitCount == 8 && (aPaletteOffset > aPixelOffset || aPaletteEntries * 4 > aPixelOffset - aPaletteOffset)) {
    return std::nullopt;
  }

  DecodedPixels aResult;
  aResult.mWidth = aWidth;
  aResult.mHeight = aHeight;
  aResult.mSourceChannels = aBitCount == 32 ? 4 : 3;
  aResult.mRgba.resize(static_cast<size_t>(aWidth) * static_cast<size_t>(aHeight) * 4);

  for (int y = 0; y < aHeight; ++y) {
    const int aDestY = aTopDown ? y : (aHeight - 1 - y);
    const size_t aSrcRow = aPixelOffset + static_cast<size_t>(y) * aRowStride;
    uint8_t *dst = aResult.mRgba.data() + static_cast<size_t>(aDestY) * static_cast<size_t>(aWidth) * 4;
    for (int x = 0; x < aWidth; ++x) {
      if (aBitCount == 8) {
        const size_t anIndex = theData[aSrcRow + static_cast<size_t>(x)];
        if (anIndex >= aPaletteEntries) {
          return std::nullopt;
        }
        const size_t aEntry = aPaletteOffset + anIndex * 4;
        dst[0] = theData[aEntry + 2];
        dst[1] = theData[aEntry + 1];
        dst[2] = theData[aEntry + 0];
        dst[3] = 255;
      } else if (aBitCount == 24) {
        const size_t aSrc = aSrcRow + static_cast<size_t>(x) * 3;
        dst[0] = theData[aSrc + 2];
        dst[1] = theData[aSrc + 1];
        dst[2] = theData[aSrc + 0];
        dst[3] = 255;
      } else {
        const size_t aSrc = aSrcRow + static_cast<size_t>(x) * 4;
        dst[0] = theData[aSrc + 2];
        dst[1] = theData[aSrc + 1];
        dst[2] = theData[aSrc + 0];
        dst[3] = theData[aSrc + 3];
      }
      dst += 4;
    }
  }

  return aResult;
}

bool EncodeBmp(const std::filesystem::path &thePath,
               int theWidth,
               int theHeight,
               int theChannels,
               std::span<const uint8_t> thePixels) {
  if ((theChannels != 3 && theChannels != 4) || !ValidateDimensions(theWidth, theHeight, theChannels)) {
    return false;
  }

  const size_t aSrcStride = static_cast<size_t>(theWidth) * static_cast<size_t>(theChannels);
  if (thePixels.size() < aSrcStride * static_cast<size_t>(theHeight)) {
    return false;
  }

  const size_t aDstStride = (aSrcStride + 3u) & ~size_t{3};
  const size_t aPadding = aDstStride - aSrcStride;
  const size_t anImageBytes = aDstStride * static_cast<size_t>(theHeight);
  constexpr size_t HEADER_SIZE = 54;
  if (anImageBytes > std::numeric_limits<uint32_t>::max() - HEADER_SIZE) {
    return false;
  }

  std::vector<uint8_t> aBuffer;
  aBuffer.reserve(HEADER_SIZE + anImageBytes);

  // BITMAPFILEHEADER (14 bytes)
  aBuffer.push_back('B');
  aBuffer.push_back('M');
  WriteLe32(aBuffer, static_cast<uint32_t>(HEADER_SIZE + anImageBytes));
  WriteLe16(aBuffer, 0);
  WriteLe16(aBuffer, 0);
  WriteLe32(aBuffer, static_cast<uint32_t>(HEADER_SIZE));

  // BITMAPINFOHEADER (40 bytes)
  WriteLe32(aBuffer, 40);
  WriteLe32(aBuffer, static_cast<uint32_t>(theWidth));
  WriteLe32(aBuffer, static_cast<uint32_t>(theHeight));
  WriteLe16(aBuffer, 1);
  WriteLe16(aBuffer, static_cast<uint16_t>(theChannels * 8));
  WriteLe32(aBuffer, 0);
  WriteLe32(aBuffer, static_cast<uint32_t>(anImageBytes));
  WriteLe32(aBuffer, 0);
  WriteLe32(aBuffer, 0);
  WriteLe32(aBuffer, 0);
  WriteLe32(aBuffer, 0);

  for (int y = theHeight - 1; y >= 0; --y) {
    const size_t aRowOffset = static_cast<size_t>(y) * aSrcStride;
    for (int x = 0; x < theWidth; ++x) {
      const size_t aSrc = aRowOffset + static_cast<size_t>(x) * static_cast<size_t>(theChannels);
      aBuffer.push_back(thePixels[aSrc + 2]);
      aBuffer.push_back(thePixels[aSrc + 1]);
      aBuffer.push_back(thePixels[aSrc + 0]);
      if (theChannels == 4) {
        aBuffer.push_back(thePixels[aSrc + 3]);
      }
    }
    for (size_t p = 0; p < aPadding; ++p) {
      aBuffer.push_back(0);
    }
  }

  return WriteBinaryFile(thePath, aBuffer);
}

std::optional<DecodedPixels> DecodeTga(std::span<const uint8_t> theData) {
  if (theData.size() < 18) {
    return std::nullopt;
  }

  const uint8_t anIdLength = theData[0];
  const uint8_t aColorMapType = theData[1];
  const uint8_t anImageType = theData[2];
  const uint16_t aColorMapOrigin = ReadLe16(theData, 3);
  const uint16_t aColorMapLength = ReadLe16(theData, 5);
  const uint8_t aColorMapDepth = theData[7];
  const int aWidth = ReadLe16(theData, 12);
  const int aHeight = ReadLe16(theData, 14);
  const uint8_t aPixelDepth = theData[16];
  const uint8_t aDescriptor = theData[17];

  if (aColorMapType > 1 || !ValidateDimensions(aWidth, aHeight, 4)) {
    return std::nullopt;
  }

  const bool aIsRle = anImageType == 9 || anImageType == 10 || anImageType == 11;
  const uint8_t aBaseType = aIsRle ? static_cast<uint8_t>(anImageType - 8) : anImageType;
  if (aBaseType != 1 && aBaseType != 2 && aBaseType != 3) {
    return std::nullopt;
  }

  const bool aIsColorMapped = aBaseType == 1;
  const bool aIsGrayscale = aBaseType == 3;
  if (aIsColorMapped) {
    if (aColorMapType != 1 || aPixelDepth != 8 ||
        (aColorMapDepth != 15 && aColorMapDepth != 16 && aColorMapDepth != 24 && aColorMapDepth != 32)) {
      return std::nullopt;
    }
  } else if (aIsGrayscale) {
    if (aPixelDepth != 8 && aPixelDepth != 16) {
      return std::nullopt;
    }
  } else if (aPixelDepth != 15 && aPixelDepth != 16 && aPixelDepth != 24 && aPixelDepth != 32) {
    return std::nullopt;
  }

  size_t anOffset = 18 + static_cast<size_t>(anIdLength);
  if (anOffset > theData.size()) {
    return std::nullopt;
  }

  const size_t aColorMapEntryBytes = aColorMapType == 1 ? (static_cast<size_t>(aColorMapDepth) + 7u) / 8u : 0u;
  const size_t aColorMapBytes = aColorMapType == 1 ? static_cast<size_t>(aColorMapLength) * aColorMapEntryBytes : 0u;
  if (aColorMapBytes > theData.size() - anOffset) {
    return std::nullopt;
  }
  const size_t aColorMapOffset = anOffset;
  anOffset += aColorMapBytes;

  const size_t aBytesPerPixel = (static_cast<size_t>(aPixelDepth) + 7u) / 8u;
  const size_t aPixelCount = static_cast<size_t>(aWidth) * static_cast<size_t>(aHeight);
  std::vector<uint8_t> aRaw;
  if (!DecodeTgaPixels(theData, anOffset, aPixelCount, aBytesPerPixel, aIsRle, aRaw)) {
    return std::nullopt;
  }

  const bool aTopOrigin = (aDescriptor & 0x20u) != 0u;
  const bool aRightOrigin = (aDescriptor & 0x10u) != 0u;
  const bool aHasAlphaBits = (aDescriptor & 0x0Fu) != 0u;
  const int aColorDepth = aIsColorMapped ? aColorMapDepth : aPixelDepth;

  DecodedPixels aResult;
  aResult.mWidth = aWidth;
  aResult.mHeight = aHeight;
  if (aIsGrayscale) {
    aResult.mSourceChannels = aPixelDepth == 16 ? 2 : 1;
  } else if (aColorDepth == 32 || (aColorDepth == 16 && aHasAlphaBits)) {
    aResult.mSourceChannels = 4;
  } else {
    aResult.mSourceChannels = 3;
  }
  aResult.mRgba.resize(aPixelCount * 4);

  for (int y = 0; y < aHeight; ++y) {
    const int aDestY = aTopOrigin ? y : (aHeight - 1 - y);
    for (int x = 0; x < aWidth; ++x) {
      const int aDestX = aRightOrigin ? (aWidth - 1 - x) : x;
      const size_t aSrcPixel = static_cast<size_t>(y) * static_cast<size_t>(aWidth) + static_cast<size_t>(x);
      std::array<uint8_t, 4> aColor{};
      if (aIsColorMapped) {
        const uint16_t anIndex = aRaw[aSrcPixel];
        if (anIndex < aColorMapOrigin || static_cast<size_t>(anIndex - aColorMapOrigin) >= aColorMapLength) {
          return std::nullopt;
        }
        const size_t aEntryOffset = aColorMapOffset + static_cast<size_t>(anIndex - aColorMapOrigin) * aColorMapEntryBytes;
        aColor = UnpackTgaColor(theData, aEntryOffset, aColorMapDepth, false, aHasAlphaBits);
      } else {
        aColor = UnpackTgaColor(aRaw, aSrcPixel * aBytesPerPixel, aPixelDepth, aIsGrayscale, aHasAlphaBits);
      }

      const size_t aDstOffset = (static_cast<size_t>(aDestY) * static_cast<size_t>(aWidth) + static_cast<size_t>(aDestX)) * 4;
      aResult.mRgba[aDstOffset + 0] = aColor[0];
      aResult.mRgba[aDstOffset + 1] = aColor[1];
      aResult.mRgba[aDstOffset + 2] = aColor[2];
      aResult.mRgba[aDstOffset + 3] = aColor[3];
    }
  }

  return aResult;
}

bool EncodeTga(const std::filesystem::path &thePath,
               int theWidth,
               int theHeight,
               int theChannels,
               std::span<const uint8_t> thePixels) {
  if ((theChannels != 3 && theChannels != 4) ||
      theWidth <= 0 || theHeight <= 0 ||
      theWidth > std::numeric_limits<uint16_t>::max() ||
      theHeight > std::numeric_limits<uint16_t>::max() ||
      !ValidateDimensions(theWidth, theHeight, theChannels)) {
    return false;
  }

  const size_t aPixelCount = static_cast<size_t>(theWidth) * static_cast<size_t>(theHeight);
  if (thePixels.size() < aPixelCount * static_cast<size_t>(theChannels)) {
    return false;
  }

  std::vector<uint8_t> aBuffer;
  aBuffer.reserve(18 + aPixelCount * static_cast<size_t>(theChannels));

  // 18-byte TGA header: uncompressed true-color, top-left origin.
  aBuffer.push_back(0); // ID length
  aBuffer.push_back(0); // Color map type
  aBuffer.push_back(2); // Uncompressed true-color
  WriteLe16(aBuffer, 0);
  WriteLe16(aBuffer, 0);
  aBuffer.push_back(0);
  WriteLe16(aBuffer, 0);
  WriteLe16(aBuffer, 0);
  WriteLe16(aBuffer, static_cast<uint16_t>(theWidth));
  WriteLe16(aBuffer, static_cast<uint16_t>(theHeight));
  aBuffer.push_back(static_cast<uint8_t>(theChannels * 8));
  aBuffer.push_back(static_cast<uint8_t>(0x20u | (theChannels == 4 ? 8u : 0u)));

  for (size_t i = 0; i < aPixelCount; ++i) {
    const size_t aSrc = i * static_cast<size_t>(theChannels);
    aBuffer.push_back(thePixels[aSrc + 2]);
    aBuffer.push_back(thePixels[aSrc + 1]);
    aBuffer.push_back(thePixels[aSrc + 0]);
    if (theChannels == 4) {
      aBuffer.push_back(thePixels[aSrc + 3]);
    }
  }

  return WriteBinaryFile(thePath, aBuffer);
}

} // namespace ImageLib::Detail
