#pragma once

#include <array>
#include <cstdint>
#include <memory>
#include <vector>

#include "SexyAppFramework/Rect.hpp"

inline constexpr int MAX_REANIM_IMAGES = 64;

class ReanimatorDefinition;
namespace Sexy {
class Image;
}; // namespace Sexy

class ReanimAtlasImage {
public:
  int mX = 0;
  int mY = 0;
  int mWidth = 0;
  int mHeight = 0;
  Sexy::Image *mOriginalImage = nullptr;
};

class ReanimAtlas {
public:
  std::array<ReanimAtlasImage, MAX_REANIM_IMAGES> mImageArray;
  int mImageCount = 0;
  std::unique_ptr<Sexy::Image> mImage;

  ReanimAtlas();

  void ReanimAtlasCreate(const ReanimatorDefinition *theReanimDef);
  void AddImage(Sexy::Image *theImage);
  int FindImage(Sexy::Image *theImage);
  bool ImageFits(int theImageCount, const Sexy::Rect &theRectTest, int theMaxWidth);
  bool ImageFindPlaceOnSide(ReanimAtlasImage *theAtlasImageToPlace,
                            int theImageCount,
                            int theMaxWidth,
                            bool theToRight);
  bool ImageFindPlace(ReanimAtlasImage *theAtlasImageToPlace, int theImageCount, int theMaxWidth);
  bool PlaceAtlasImage(ReanimAtlasImage *theAtlasImageToPlace, int theImageCount, int theMaxWidth);
  int PickAtlasWidth() const;
  void ArrangeImages(int &theAtlasWidth, int &theAtlasHeight);
  // The atlas image shown by a frame of a track, or null
  const ReanimAtlasImage *GetAtlasImage(int theTrackIndex, int theFrame) const {
    const int anIndex = mFrameImages[mTrackStarts[theTrackIndex] + theFrame];
    return anIndex >= 0 ? &mImageArray[anIndex] : nullptr;
  }

private:
  std::vector<int> mTrackStarts;    // where the frames of each track are in mFrameImages
  std::vector<int8_t> mFrameImages; // the index of the image of each frame in mImageArray, or -1
};
