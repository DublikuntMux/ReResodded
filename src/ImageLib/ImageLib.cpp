#include "ImageLib.hpp"

#include <cstddef>
#include <cstdint>
#include <limits>
#include <memory>
#include <optional>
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

std::unique_ptr<Image> ImageLib::GetImageBackend(const std::string &theFileName, const std::string &theExtension) {
  std::optional<std::vector<uint8_t>> aFile = gPakInterface.ReadFile(theFileName + theExtension);
  if (!aFile || aFile->empty() || aFile->size() > INT32_MAX) {
    return nullptr;
  }

  const std::vector<uint8_t> &aData = *aFile;
  const size_t aReadSize = aData.size();

  int aWidth = 0;
  int aHeight = 0;
  constexpr int CHANNELS = 4;
  // For animated GIFs the loader reads the first image, which is the only frame we use.
  const std::unique_ptr<uint8_t, decltype(&stbi_image_free)> aDecodedImage(
      stbi_load_from_memory(aData.data(), static_cast<int>(aReadSize), &aWidth, &aHeight, nullptr, CHANNELS),
      stbi_image_free);
  if (!aDecodedImage || aWidth <= 0 || aHeight <= 0 ||
      aWidth > std::numeric_limits<int>::max() / CHANNELS / aHeight) {
    return nullptr;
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

  return anImage;
}

std::unique_ptr<Image> ImageLib::GetImage(const std::string &theFileName, bool theLookForAlphaImage) {
  if (!gAutoLoadAlpha) {
    theLookForAlphaImage = false;
  }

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

  std::unique_ptr<Image> anImage;

  // Probe most common formats first (.png, .jpg, .gif, .tga) to minimize failed opens
  if ((anImage == nullptr) && ((CompareNoCase(anExt, ".png") == 0) || anExt.empty())) {
    anImage = GetImageBackend(aFilename, ".png");
  }

  if ((anImage == nullptr) && ((CompareNoCase(anExt, ".jpg") == 0) || anExt.empty())) {
    anImage = GetImageBackend(aFilename, ".jpg");
  }

  if ((anImage == nullptr) && ((CompareNoCase(anExt, ".gif") == 0) || anExt.empty())) {
    anImage = GetImageBackend(aFilename, ".gif");
  }

  if ((anImage == nullptr) && ((CompareNoCase(anExt, ".tga") == 0) || anExt.empty())) {
    anImage = GetImageBackend(aFilename, ".tga");
  }

  // Check for alpha images
  std::unique_ptr<Image> anAlphaImage;
  if (theLookForAlphaImage) {
    // Check _ImageName
    anAlphaImage = GetImage(theFileName.substr(0, aNameStart) + "_" +
                                theFileName.substr(aNameStart),
                            false);

    // Check ImageName_
    if (anAlphaImage == nullptr) {
      anAlphaImage = GetImage(theFileName + "_", false);
    }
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
