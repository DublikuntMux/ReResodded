#include "ImageLib.hpp"

#include <array>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include <stb_image.h>
#include <stb_image_write.h>

#include <PakInterface.hpp>
#include <StringCompare.hpp>

using namespace ImageLib;

int Image::GetWidth() const {
  return mWidth;
}

int Image::GetHeight() const {
  return mHeight;
}

uint32_t *Image::GetBits() {
  return mBits.empty() ? nullptr : mBits.data();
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
  if (theImage.mWidth > std::numeric_limits<int>::max() / aOutChannels / theImage.mHeight) {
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

  std::string const aFilename = theAddExtension ? theFileName + theExtension : theFileName;

  int ok = 0;
  if (aIsJpg) {
    ok = stbi_write_jpg(aFilename.c_str(), theImage.mWidth, theImage.mHeight, 3, aData.data(), 100);
  } else if (CompareNoCase(theExtension, ".png") == 0) {
    ok = stbi_write_png(aFilename.c_str(),
                        theImage.mWidth,
                        theImage.mHeight,
                        aOutChannels,
                        aData.data(),
                        theImage.mWidth * aOutChannels);
  } else if (CompareNoCase(theExtension, ".bmp") == 0) {
    ok = stbi_write_bmp(aFilename.c_str(), theImage.mWidth, theImage.mHeight, aOutChannels, aData.data());
  } else if (CompareNoCase(theExtension, ".tga") == 0) {
    ok = stbi_write_tga(aFilename.c_str(), theImage.mWidth, theImage.mHeight, aOutChannels, aData.data());
  }

  return ok != 0;
}

int ImageLib::gAlphaComposeColor = 0xFFFFFF;
bool ImageLib::gAutoLoadAlpha = true;

namespace {

enum class ImageSource { Loose,
                         Packed };

struct DecodedImage {
  std::unique_ptr<Image> mImage;
  bool mHasAlpha = false;
};

DecodedImage LoadImage(const std::string &theFileName, ImageSource theSource) {
  auto const aFile = theSource == ImageSource::Loose ? gPakInterface.ReadLooseFile(theFileName)
                                                     : gPakInterface.ReadPackedFile(theFileName);
  if (!aFile || aFile->empty() || aFile->size() > INT32_MAX) {
    return {};
  }

  int aWidth = 0;
  int aHeight = 0;
  int aSourceChannels = 0;
  constexpr int CHANNELS = 4;
  // For animated GIFs the loader reads the first image, which is the only frame we use.
  const std::unique_ptr<uint8_t, decltype(&stbi_image_free)> aDecodedImage(
      stbi_load_from_memory(aFile->data(), static_cast<int>(aFile->size()), &aWidth, &aHeight, &aSourceChannels, CHANNELS),
      stbi_image_free);
  if (!aDecodedImage || aWidth <= 0 || aHeight <= 0 ||
      aWidth > std::numeric_limits<int>::max() / CHANNELS / aHeight) {
    return {};
  }

  const size_t aPixelCount = static_cast<size_t>(aWidth) * static_cast<size_t>(aHeight);
  std::vector<uint32_t> aBits;
  aBits.reserve(aPixelCount);
  const uint8_t *src = aDecodedImage.get();
  for (size_t i = 0; i < aPixelCount; ++i) {
    aBits.push_back((static_cast<uint32_t>(src[3]) << 24u) |
                    (static_cast<uint32_t>(src[0]) << 16u) |
                    (static_cast<uint32_t>(src[1]) << 8u) |
                    static_cast<uint32_t>(src[2]));
    src += CHANNELS;
  }

  auto anImage = std::make_unique<Image>();
  anImage->mWidth = aWidth;
  anImage->mHeight = aHeight;
  anImage->mBits = std::move(aBits);
  anImage->mNumChannels = CHANNELS;

  return {std::move(anImage), aSourceChannels == 2 || aSourceChannels == 4};
}

DecodedImage ProbeImage(const std::string &theStem, const std::string &theExtension, ImageSource theSource) {
  constexpr std::array EXTENSIONS = {".png", ".jpg", ".gif", ".tga"};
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
  auto aLooseImage = ProbeImage(aFilename, anExt, ImageSource::Loose);
  const bool aHasLooseAlpha = aLooseImage.mImage && aLooseImage.mHasAlpha;
  auto anImage = aLooseImage.mImage ? std::move(aLooseImage.mImage) : ProbeImage(aFilename, anExt, ImageSource::Packed).mImage;
  if (!theLookForAlphaImage || !gAutoLoadAlpha) {
    return anImage;
  }

  // Keep the replacement's own alpha unless the pack also provides a mask.
  auto anAlphaImage = ProbeMask(aFilename, aNameStart, anExt, ImageSource::Loose);
  if (!anAlphaImage && !aHasLooseAlpha) {
    anAlphaImage = ProbeMask(aFilename, aNameStart, anExt, ImageSource::Packed);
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
