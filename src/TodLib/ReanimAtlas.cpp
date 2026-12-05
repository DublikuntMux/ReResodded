#include "TodLib/ReanimAtlas.hpp"

#include <algorithm>
#include <bit>
#include <cmath>
#include <cstddef>
#include <memory>

#include "SexyAppFramework/Image.hpp"
#include "SexyAppFramework/Rect.hpp"
#include "TodLib/Reanimator.hpp"
#include "TodLib/TodCommon.hpp"
#include "TodLib/TodDebug.hpp"

using namespace Sexy;

ReanimAtlas::ReanimAtlas() = default;

namespace {
bool SortByNonIncreasingHeight(const ReanimAtlasImage &theImage1, const ReanimAtlasImage &theImage2) {
  if (theImage1.mHeight != theImage2.mHeight) {
    return theImage1.mHeight > theImage2.mHeight;
  }
  return theImage1.mWidth > theImage2.mWidth;
}

int GetClosestPowerOf2Above(int theNum) {
  return static_cast<int>(std::bit_ceil(static_cast<unsigned int>(theNum)));
}
} // namespace

int ReanimAtlas::PickAtlasWidth() const {
  int aTotalArea = 0;
  int aMaxWidth = 0;
  for (int i = 0; i < mImageCount; i++) {
    ReanimAtlasImage const *aImage = &mImageArray[i];
    aTotalArea += aImage->mWidth * aImage->mHeight;
    aMaxWidth = std::max(aMaxWidth, aImage->mWidth + 2);
  }

  int const aWidth = FloatRoundToInt(std::sqrt(static_cast<float>(aTotalArea)));
  return GetClosestPowerOf2Above(std::min(std::max(aWidth, aMaxWidth), 2048));
}

bool ReanimAtlas::ImageFits(int theImageCount, const Rect &theRectTest, int theMaxWidth) {
  if (theRectTest.mX + theRectTest.mWidth > theMaxWidth) {
    return false;
  }

  for (int i = 0; i < theImageCount; i++) {
    ReanimAtlasImage const *aImage = &mImageArray[i];
    if (Rect(aImage->mX, aImage->mY, aImage->mWidth, aImage->mHeight).Inflate(1, 1).Intersects(theRectTest)) {
      return false;
    }
  }
  return true;
}

bool ReanimAtlas::ImageFindPlaceOnSide(ReanimAtlasImage *theAtlasImageToPlace, int theImageCount, int theMaxWidth,
                                       bool theToRight) {
  Rect aRectTest;
  aRectTest.mWidth = theAtlasImageToPlace->mWidth + 2;
  aRectTest.mHeight = theAtlasImageToPlace->mHeight + 2;

  for (int i = 0; i < theImageCount; i++) {
    ReanimAtlasImage const *aImage = &mImageArray[i];
    if (theToRight) {
      aRectTest.mX = aImage->mX + aImage->mWidth + 1;
      aRectTest.mY = aImage->mY;
    } else {
      aRectTest.mX = aImage->mX;
      aRectTest.mY = aImage->mY + aImage->mHeight + 1;
    }

    if (ImageFits(theImageCount, aRectTest, theMaxWidth)) {
      theAtlasImageToPlace->mX = aRectTest.mX;
      theAtlasImageToPlace->mY = aRectTest.mY;
      if (theToRight) {
        theAtlasImageToPlace->mX += 1;
      } else {
        theAtlasImageToPlace->mY += 1;
      }

      return true;
    }
  }

  return false;
}

bool ReanimAtlas::ImageFindPlace(ReanimAtlasImage *theAtlasImageToPlace, int theImageCount, int theMaxWidth) {
  return ImageFindPlaceOnSide(theAtlasImageToPlace, theImageCount, theMaxWidth, true) ||
         ImageFindPlaceOnSide(theAtlasImageToPlace, theImageCount, theMaxWidth, false);
}

bool ReanimAtlas::PlaceAtlasImage(ReanimAtlasImage *theAtlasImageToPlace, int theImageCount, int theMaxWidth) {
  if (theImageCount == 0) {
    theAtlasImageToPlace->mX = 1;
    theAtlasImageToPlace->mY = 1;
    return true;
  }

  if (ImageFindPlace(theAtlasImageToPlace, theImageCount, theMaxWidth)) {
    return true;
  }

  TOD_ASSERT(false);
  return false;
}

void ReanimAtlas::ArrangeImages(int &theAtlasWidth, int &theAtlasHeight) {
  std::stable_sort(mImageArray.begin(), mImageArray.begin() + mImageCount, SortByNonIncreasingHeight);
  theAtlasWidth = PickAtlasWidth();
  theAtlasHeight = 0;

  for (int i = 0; i < mImageCount; i++) {
    ReanimAtlasImage *aImage = &mImageArray[i];
    PlaceAtlasImage(aImage, i, theAtlasWidth);

    int const aImageHeight = GetClosestPowerOf2Above(aImage->mY + aImage->mHeight);
    theAtlasHeight = std::max(aImageHeight, theAtlasHeight);
  }
}

void ReanimAtlas::AddImage(Image *theImage) {
  if (theImage->mNumCols == 1 && theImage->mNumRows == 1) {
    TOD_ASSERT(mImageCount < MAX_REANIM_IMAGES);
    if (mImageCount >= MAX_REANIM_IMAGES) { // Images that don't fit are drawn without the atlas
      return;
    }

    ReanimAtlasImage *aImage = &mImageArray[mImageCount++];
    aImage->mHeight = theImage->mHeight;
    aImage->mWidth = theImage->mWidth;
    aImage->mOriginalImage = theImage;
  }
}

int ReanimAtlas::FindImage(Image *theImage) {
  for (int i = 0; i < mImageCount; i++) {
    if (mImageArray[i].mOriginalImage == theImage) {
      return i;
    }
  }

  return -1;
}

void ReanimAtlas::ReanimAtlasCreate(const ReanimatorDefinition *theReanimDef) {
  for (int aTrackIndex = 0; aTrackIndex < theReanimDef->mTrackCount; aTrackIndex++) {
    ReanimatorTrack const *aTrack = &theReanimDef->mTracks[aTrackIndex];
    for (int aKeyIndex = 0; aKeyIndex < aTrack->mTransformCount; aKeyIndex++) {
      Image *aImage = aTrack->mTransforms[aKeyIndex].mImage;
      if (aImage != nullptr && aImage->mWidth <= 254 && aImage->mHeight <= 254 && FindImage(aImage) < 0) {
        AddImage(aImage);
      }
    }
  }

  int aAtlasWidth = 0;
  int aAtlasHeight = 0;
  ArrangeImages(aAtlasWidth, aAtlasHeight);

  mImage = std::make_unique<Image>();
  mImage->Create(std::max(1, aAtlasWidth), std::max(1, aAtlasHeight));
  for (int aImageIndex = 0; aImageIndex < mImageCount; aImageIndex++) {
    ReanimAtlasImage const *aImage = &mImageArray[aImageIndex];
    mImage->CopyPixels(*aImage->mOriginalImage, aImage->mX, aImage->mY);
    aImage->mOriginalImage->ReleaseBits();
  }

  static_assert(MAX_REANIM_IMAGES <= INT8_MAX);
  mTrackStarts.resize(theReanimDef->mTrackCount);
  for (int aTrackIndex = 0; aTrackIndex < theReanimDef->mTrackCount; aTrackIndex++) {
    ReanimatorTrack const *aTrack = &theReanimDef->mTracks[aTrackIndex];
    mTrackStarts[aTrackIndex] = static_cast<int>(mFrameImages.size());
    for (int aKeyIndex = 0; aKeyIndex < aTrack->mTransformCount; aKeyIndex++) {
      Image *aImage = aTrack->mTransforms[aKeyIndex].mImage;
      mFrameImages.push_back(static_cast<int8_t>(aImage != nullptr ? FindImage(aImage) : -1));
    }
  }
  FixPixelsOnAlphaEdgeForBlending(mImage.get());
}
