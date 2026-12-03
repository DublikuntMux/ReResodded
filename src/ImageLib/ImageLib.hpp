#pragma once

#include <cstdint>
#include <memory>
#include <span>
#include <string>
#include <vector>

namespace ImageLib {

class Image {
public:
  int mWidth = 0;
  int mHeight = 0;
  int mNumChannels = 0;
  bool mIsAlphaOnly = false; // there is no image with the colors
  std::vector<uint32_t> mBits;

  int GetWidth() const;
  int GetHeight() const;
  uint32_t *GetBits();
};

struct ImageView {
  int mWidth;
  int mHeight;
  int mNumChannels;
  std::span<const uint32_t> mBits;
};

bool WriteImage(const std::string &theFileName,
                const ImageView &theImage,
                const std::string &theExtension,
                bool theAddExtension = true);
extern int gAlphaComposeColor;
extern bool gAutoLoadAlpha;

std::unique_ptr<Image> GetImageBackend(const std::string &theFileName, const std::string &theExtension);
std::unique_ptr<Image> GetImage(const std::string &theFileName, bool theLookForAlphaImage = true);

} // namespace ImageLib
