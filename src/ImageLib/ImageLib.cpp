#include "ImageLib.hpp"

#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <ios>
#include <limits>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <utility>
#include <vector>

#include "Codecs.hpp"
#include <PakInterface.hpp>
#include <StringCompare.hpp>

using namespace ImageLib;

bool Detail::ValidateDimensions(int theWidth, int theHeight, int theChannels) {
  return theWidth > 0 && theHeight > 0 && theChannels > 0 &&
         theWidth <= std::numeric_limits<int>::max() / theChannels / theHeight;
}

bool Detail::WriteBinaryFile(const std::filesystem::path &thePath, std::span<const uint8_t> theBytes) {
  std::ofstream anOutput(thePath, std::ios::binary);
  if (!anOutput) {
    return false;
  }
  if (!theBytes.empty()) {
    // NOLINTNEXTLINE(cppcoreguidelines-pro-type-reinterpret-cast)
    anOutput.write(reinterpret_cast<const char *>(theBytes.data()),
                   static_cast<std::streamsize>(theBytes.size()));
  }
  return static_cast<bool>(anOutput.flush());
}

int Image::GetWidth() const {
  return mWidth;
}

int Image::GetHeight() const {
  return mHeight;
}

uint32_t *Image::GetBits() {
  return mBits.empty() ? nullptr : mBits.data();
}

std::optional<DecodedPixels> ImageLib::DecodeImage(std::span<const uint8_t> theData) {
  if (theData.empty() || theData.size() > static_cast<size_t>(std::numeric_limits<int>::max())) {
    return std::nullopt;
  }

  constexpr std::array<uint8_t, 8> PNG_SIGNATURE = {0x89, 'P', 'N', 'G', 0x0D, 0x0A, 0x1A, 0x0A};
  if (theData.size() >= PNG_SIGNATURE.size() &&
      std::memcmp(theData.data(), PNG_SIGNATURE.data(), PNG_SIGNATURE.size()) == 0) {
    return Detail::DecodePng(theData);
  }
  if (theData.size() >= 3 && theData[0] == 0xFF && theData[1] == 0xD8 && theData[2] == 0xFF) {
    return Detail::DecodeJpeg(theData);
  }
  if (theData.size() >= 6 &&
      (std::memcmp(theData.data(), "GIF87a", 6) == 0 || std::memcmp(theData.data(), "GIF89a", 6) == 0)) {
    return Detail::DecodeGif(theData);
  }
  if (theData.size() >= 54 && theData[0] == 'B' && theData[1] == 'M') {
    return Detail::DecodeBmp(theData);
  }
  return Detail::DecodeTga(theData);
}

bool ImageLib::WritePng(const std::filesystem::path &thePath,
                        int theWidth,
                        int theHeight,
                        int theChannels,
                        std::span<const uint8_t> thePixels) {
  return Detail::EncodePng(thePath, theWidth, theHeight, theChannels, thePixels);
}

bool ImageLib::WriteImage(const std::string &theFileName,
                          const ImageView &theImage,
                          const std::string &theExtension,
                          bool theAddExtension) {
  if (theImage.mWidth <= 0 || theImage.mHeight <= 0) {
    return false;
  }

  const bool aIsJpg = (CompareNoCase(theExtension, ".jpg") == 0 || CompareNoCase(theExtension, ".jpeg") == 0);
  const int aOutChannels = !aIsJpg && theImage.mNumChannels == 4 ? 4 : 3;
  if (!Detail::ValidateDimensions(theImage.mWidth, theImage.mHeight, aOutChannels)) {
    return false;
  }
  const size_t aPixelCount = static_cast<size_t>(theImage.mWidth) * static_cast<size_t>(theImage.mHeight);

  if (theImage.mBits.size() < aPixelCount) {
    return false;
  }

  std::vector<uint8_t> aData(aPixelCount * static_cast<size_t>(aOutChannels));
  const uint32_t *aBits = theImage.mBits.data();
  uint8_t *dst = aData.data();

  if (aOutChannels == 4) {
    for (size_t i = 0; i < aPixelCount; ++i) {
      const uint32_t px = aBits[i];
      dst[0] = static_cast<uint8_t>((px >> 16u) & 0xFFu);
      dst[1] = static_cast<uint8_t>((px >> 8u) & 0xFFu);
      dst[2] = static_cast<uint8_t>(px & 0xFFu);
      dst[3] = static_cast<uint8_t>((px >> 24u) & 0xFFu);
      dst += 4;
    }
  } else {
    for (size_t i = 0; i < aPixelCount; ++i) {
      const uint32_t px = aBits[i];
      dst[0] = static_cast<uint8_t>((px >> 16u) & 0xFFu);
      dst[1] = static_cast<uint8_t>((px >> 8u) & 0xFFu);
      dst[2] = static_cast<uint8_t>(px & 0xFFu);
      dst += 3;
    }
  }

  const std::filesystem::path aFilename(theAddExtension ? theFileName + theExtension : theFileName);

  if (aIsJpg) {
    return Detail::EncodeJpeg(aFilename, theImage.mWidth, theImage.mHeight, aData);
  }
  if (CompareNoCase(theExtension, ".png") == 0) {
    return Detail::EncodePng(aFilename, theImage.mWidth, theImage.mHeight, aOutChannels, aData);
  }
  if (CompareNoCase(theExtension, ".bmp") == 0) {
    return Detail::EncodeBmp(aFilename, theImage.mWidth, theImage.mHeight, aOutChannels, aData);
  }
  if (CompareNoCase(theExtension, ".tga") == 0) {
    return Detail::EncodeTga(aFilename, theImage.mWidth, theImage.mHeight, aOutChannels, aData);
  }

  return false;
}

int ImageLib::gAlphaComposeColor = 0xFFFFFF;
bool ImageLib::gAutoLoadAlpha = true;

namespace {

enum class ImageSource {
  LOOSE,
  PACKED,
};

struct DecodedImage {
  std::unique_ptr<Image> mImage;
  bool mHasAlpha = false;
};

DecodedImage LoadImage(const std::string &theFileName, ImageSource theSource) {
  auto const aFile = theSource == ImageSource::LOOSE ? gPakInterface.ReadLooseFile(theFileName)
                                                     : gPakInterface.ReadPackedFile(theFileName);
  if (!aFile || aFile->empty()) {
    return {};
  }

  auto aDecoded = DecodeImage(*aFile);
  if (!aDecoded || !Detail::ValidateDimensions(aDecoded->mWidth, aDecoded->mHeight, 4)) {
    return {};
  }

  constexpr int CHANNELS = 4;
  const size_t aPixelCount = static_cast<size_t>(aDecoded->mWidth) * static_cast<size_t>(aDecoded->mHeight);
  std::vector<uint32_t> aBits;
  aBits.reserve(aPixelCount);
  const uint8_t *src = aDecoded->mRgba.data();
  for (size_t i = 0; i < aPixelCount; ++i) {
    aBits.push_back((static_cast<uint32_t>(src[3]) << 24u) |
                    (static_cast<uint32_t>(src[0]) << 16u) |
                    (static_cast<uint32_t>(src[1]) << 8u) |
                    static_cast<uint32_t>(src[2]));
    src += CHANNELS;
  }

  auto anImage = std::make_unique<Image>();
  anImage->mWidth = aDecoded->mWidth;
  anImage->mHeight = aDecoded->mHeight;
  anImage->mBits = std::move(aBits);
  anImage->mNumChannels = CHANNELS;

  return {std::move(anImage), aDecoded->mSourceChannels == 2 || aDecoded->mSourceChannels == 4};
}

DecodedImage ProbeImage(const std::string &theStem, const std::string &theExtension, ImageSource theSource) {
  constexpr std::array EXTENSIONS = {".png", ".jpg", ".gif", ".tga", ".jpeg", ".bmp"};
  for (const char *anExtension : EXTENSIONS) {
    if (theExtension.empty() || CompareNoCase(theExtension, anExtension) == 0) {
      if (auto aDecoded = LoadImage(theStem + anExtension, theSource); aDecoded.mImage) {
        return aDecoded;
      }
    }
  }
  return {};
}

std::unique_ptr<Image> ProbeMask(const std::string &theStem,
                                 size_t theNameStart,
                                 const std::string &theExtension,
                                 ImageSource theSource) {
  auto aPrefixed = ProbeImage(theStem.substr(0, theNameStart) + "_" + theStem.substr(theNameStart), theExtension, theSource);
  if (aPrefixed.mImage) {
    return std::move(aPrefixed.mImage);
  }
  return ProbeImage(theStem + "_", theExtension, theSource).mImage;
}

} // namespace

std::unique_ptr<Image> ImageLib::GetImage(const std::string &theFileName, bool theLookForAlphaImage) {
  const size_t aLastDotPos = theFileName.rfind('.');
  const size_t aSlashPos = theFileName.find_last_of("/\\");
  const size_t aNameStart = aSlashPos == std::string::npos ? 0U : aSlashPos + 1U;

  std::string anExt;
  std::string aFilename;

  if (aLastDotPos != std::string::npos && aLastDotPos >= aNameStart) {
    anExt = theFileName.substr(aLastDotPos);
    aFilename = theFileName.substr(0, aLastDotPos);
  } else {
    aFilename = theFileName;
  }

  // A loose image can replace an archived image even when its format differs.
  auto aLooseImage = ProbeImage(aFilename, anExt, ImageSource::LOOSE);
  const bool aHasLooseAlpha = aLooseImage.mImage && aLooseImage.mHasAlpha;
  auto anImage = aLooseImage.mImage ? std::move(aLooseImage.mImage) : ProbeImage(aFilename, anExt, ImageSource::PACKED).mImage;
  if (!theLookForAlphaImage || !gAutoLoadAlpha) {
    return anImage;
  }

  // Keep the replacement's own alpha unless the pack also provides a mask.
  auto anAlphaImage = ProbeMask(aFilename, aNameStart, anExt, ImageSource::LOOSE);
  if (!anAlphaImage && !aHasLooseAlpha) {
    anAlphaImage = ProbeMask(aFilename, aNameStart, anExt, ImageSource::PACKED);
  }

  // Compose alpha channel with image
  if (anAlphaImage != nullptr) {
    if (anImage != nullptr) {
      if ((anImage->mWidth == anAlphaImage->mWidth) &&
          (anImage->mHeight == anAlphaImage->mHeight) &&
          !anImage->mBits.empty() && !anAlphaImage->mBits.empty() &&
          anImage->mWidth > 0 && anImage->mHeight > 0) {
        uint32_t *aBits1 = anImage->mBits.data();
        const uint32_t *aBits2 = anAlphaImage->mBits.data();
        const size_t aSize = static_cast<size_t>(anImage->mWidth) * static_cast<size_t>(anImage->mHeight);

        for (size_t i = 0; i < aSize; i++) {
          aBits1[i] = (aBits1[i] & 0x00FFFFFFu) | ((aBits2[i] & 0xFFu) << 24u);
        }
      }
    } else {
      const uint32_t aColor = static_cast<uint32_t>(gAlphaComposeColor) & 0x00FFFFFFu;
      anImage = std::move(anAlphaImage);
      anImage->mIsAlphaOnly = true;

      if (!anImage->mBits.empty() && anImage->mWidth > 0 && anImage->mHeight > 0) {
        uint32_t *aBits1 = anImage->mBits.data();
        const size_t aSize = static_cast<size_t>(anImage->mWidth) * static_cast<size_t>(anImage->mHeight);
        for (size_t i = 0; i < aSize; i++) {
          aBits1[i] = aColor | ((aBits1[i] & 0xFFu) << 24u);
        }
      }
    }
  }

  return anImage;
}
