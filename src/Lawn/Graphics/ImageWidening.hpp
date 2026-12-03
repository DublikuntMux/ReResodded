#pragma once

#include <memory>
#include <span>

namespace Sexy {
class Image;
}

// A part of an image, as high as it, that gets wider.
struct WidenedPart {
  int mLeft = 0;
  int mWidth = 0;
  int mNewColumns = 0;
  // The higher it is, the more evenly the new columns are spread.
  float mReuseCost = 0.0f;
  // How much to avoid changing a pixel of the image, or null
  float (*mCost)(int theX, int theY) = nullptr;
};

/// @brief Makes an image wider without stretching what it shows: the new columns are put where little is to be seen
/// @param theParts From left to right. What is between them doesn't change.
/// @param theHeight How many rows of the image to use
std::unique_ptr<Sexy::Image> WidenImage(Sexy::Image &theImage, std::span<const WidenedPart> theParts, int theHeight);
