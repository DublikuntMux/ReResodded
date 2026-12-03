#include "Graphics/ImageWidening.hpp"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <memory>
#include <span>
#include <utility>
#include <vector>

#include "SexyAppFramework/Image.hpp"
#include "SexyAppFramework/Parallel.hpp"

using namespace Sexy;

namespace {
constexpr int MAX_SEAMS_AT_ONCE = 8;

// Values for the pixels of a part of an image.
template <typename T>
class Grid {
public:
  int mWidth;
  int mHeight;

  Grid(int theWidth, int theHeight, T theValue = {}) : mWidth(theWidth), mHeight(theHeight), mValues(static_cast<size_t>(theWidth) * theHeight, theValue) {
  }

  T *operator[](int theY) {
    return mValues.data() + static_cast<size_t>(theY) * mWidth;
  }

  const T *operator[](int theY) const {
    return mValues.data() + static_cast<size_t>(theY) * mWidth;
  }

  // Takes one value out of every row. The rows stay as far apart in memory.
  void Remove(const std::vector<int> &theSeam, int theUsedWidth) {
    for (int y = 0; y < mHeight; y++) {
      T *aRow = (*this)[y];
      std::copy(aRow + theSeam[y] + 1, aRow + theUsedWidth, aRow + theSeam[y]);
    }
  }

private:
  std::vector<T> mValues;
};

int GetDifference(uint32_t thePixel1, uint32_t thePixel2) {
  int aDifference = 0;
  for (unsigned aShift = 0; aShift < 32; aShift += 8) {
    aDifference += std::abs(static_cast<int>(thePixel1 >> aShift & 0xFFu) - static_cast<int>(thePixel2 >> aShift & 0xFFu));
  }
  return aDifference;
}

uint32_t GetAverage(uint32_t thePixel1, uint32_t thePixel2) {
  return (thePixel1 & thePixel2) + (((thePixel1 ^ thePixel2) & 0xFEFEFEFEu) >> 1u);
}

// How much there is to see at every pixel.
Grid<float> GetEnergy(const Grid<uint32_t> &thePixels, const Grid<float> &theCosts) {
  constexpr float VERTICAL_WEIGHT = 0.3f;
  Grid<float> anEnergy(thePixels.mWidth, thePixels.mHeight);
  for (int y = 0; y < thePixels.mHeight; y++) {
    const uint32_t *aRow = thePixels[y];
    const uint32_t *aNextRow = thePixels[std::min(y + 1, thePixels.mHeight - 1)];
    for (int x = 0; x < thePixels.mWidth; x++) {
      anEnergy[y][x] = static_cast<float>(GetDifference(aRow[x], aRow[std::min(x + 1, thePixels.mWidth - 1)]) + GetDifference(aRow[x], aRow[std::max(x - 1, 0)])) +
                       VERTICAL_WEIGHT * static_cast<float>(GetDifference(aRow[x], aNextRow[x])) + theCosts[y][x];
    }
  }
  return anEnergy;
}

// Finds the connected line from the top to the bottom that has the least to see. theSums is room for what it calculates.
std::vector<int> FindSeam(const Grid<float> &theEnergy, Grid<float> &theSums, int theUsedWidth) {
  theSums = theEnergy;
  for (int y = 1; y < theSums.mHeight; y++) {
    const float *aPrevious = theSums[y - 1];
    float *aRow = theSums[y];
    const int aLast = theUsedWidth - 1;
    aRow[0] += std::min(aPrevious[0], aPrevious[std::min(1, aLast)]);
    for (int x = 1; x < aLast; x++) {
      aRow[x] += std::min({aPrevious[x - 1], aPrevious[x], aPrevious[x + 1]});
    }
    if (aLast > 0) {
      aRow[aLast] += std::min(aPrevious[aLast - 1], aPrevious[aLast]);
    }
  }

  std::vector<int> aSeam(theSums.mHeight);
  const auto aFindLowest = [&](int theY, int theLeft, int theRight) {
    const float *aRow = theSums[theY];
    return static_cast<int>(std::min_element(aRow + theLeft, aRow + theRight) - aRow);
  };
  aSeam.back() = aFindLowest(theSums.mHeight - 1, 0, theUsedWidth);
  for (int y = theSums.mHeight - 2; y >= 0; y--) {
    aSeam[y] = aFindLowest(y, std::max(aSeam[y + 1] - 1, 0), std::min(aSeam[y + 1] + 2, theUsedWidth));
  }
  return aSeam;
}

// Doubles the pixels of the seams that have the least to see.
void AddSeams(Grid<uint32_t> &thePixels, Grid<float> &theCosts, int theCount, float theReuseCost) {
  const int aWidth = thePixels.mWidth;
  const int aHeight = thePixels.mHeight;
  Grid<float> anEnergy = GetEnergy(thePixels, theCosts);
  Grid<float> aSums(aWidth, aHeight);
  Grid<int> aColumns(aWidth, aHeight);
  Grid<char> anIsDoubled(aWidth, aHeight);
  for (int y = 0; y < aHeight; y++) {
    for (int x = 0; x < aWidth; x++) {
      aColumns[y][x] = x;
    }
  }
  for (int i = 0; i < theCount; i++) {
    const std::vector<int> aSeam = FindSeam(anEnergy, aSums, aWidth - i);
    for (int y = 0; y < aHeight; y++) {
      anIsDoubled[y][aColumns[y][aSeam[y]]] = 1;
    }
    anEnergy.Remove(aSeam, aWidth - i);
    aColumns.Remove(aSeam, aWidth - i);
  }

  Grid<uint32_t> aNewPixels(aWidth + theCount, aHeight);
  Grid<float> aNewCosts(aWidth + theCount, aHeight);
  for (int y = 0; y < aHeight; y++) {
    int aNewX = 0;
    for (int x = 0; x < aWidth; x++) {
      const uint32_t aPixel = thePixels[y][x];
      aNewPixels[y][aNewX] = aPixel;
      aNewCosts[y][aNewX] = theCosts[y][x];
      ++aNewX;
      if (anIsDoubled[y][x] == 0) {
        continue;
      }

      aNewCosts[y][aNewX - 1] += theReuseCost;
      aNewPixels[y][aNewX] = GetAverage(aPixel, thePixels[y][std::min(x + 1, aWidth - 1)]);
      aNewCosts[y][aNewX] = theCosts[y][x] + theReuseCost;
      ++aNewX;
    }
  }
  thePixels = std::move(aNewPixels);
  theCosts = std::move(aNewCosts);
}
} // namespace

std::unique_ptr<Image> WidenImage(Image &theImage, std::span<const WidenedPart> theParts, int theHeight) {
  const uint32_t *aBits = theImage.GetBits();
  std::vector<Grid<uint32_t>> aWidenedParts(theParts.size(), Grid<uint32_t>(0, 0));
  ParallelFor(theParts.size(), [&](size_t theIndex) {
    const WidenedPart &aPart = theParts[theIndex];
    Grid<uint32_t> aPixels(aPart.mWidth, theHeight);
    Grid<float> aCosts(aPart.mWidth, theHeight);
    for (int y = 0; y < theHeight; y++) {
      std::copy_n(aBits + static_cast<size_t>(y) * theImage.mWidth + aPart.mLeft, aPart.mWidth, aPixels[y]);
      for (int x = 0; x < aPart.mWidth && aPart.mCost != nullptr; x++) {
        aCosts[y][x] = aPart.mCost(aPart.mLeft + x, y);
      }
    }
    for (int aLeft = aPart.mNewColumns; aLeft > 0; aLeft -= MAX_SEAMS_AT_ONCE) {
      AddSeams(aPixels, aCosts, std::min(aLeft, MAX_SEAMS_AT_ONCE), aPart.mReuseCost);
    }
    aWidenedParts[theIndex] = std::move(aPixels);
  });

  int aNewWidth = theImage.mWidth;
  for (const WidenedPart &aPart : theParts) {
    aNewWidth += aPart.mNewColumns;
  }
  std::vector<uint32_t> aNewBits(static_cast<size_t>(aNewWidth) * theHeight);
  const auto aCopy = [&](const uint32_t *theSource, int theSourceWidth, int theX, int theWidth) {
    for (int y = 0; y < theHeight; y++) {
      std::copy_n(theSource + static_cast<size_t>(y) * theSourceWidth, theWidth, aNewBits.begin() + static_cast<ptrdiff_t>(y) * aNewWidth + theX);
    }
  };

  int aX = 0;
  int aNewX = 0;
  for (size_t i = 0; i < theParts.size(); i++) {
    const WidenedPart &aPart = theParts[i];
    aCopy(aBits + aX, theImage.mWidth, aNewX, aPart.mLeft - aX);
    aNewX += aPart.mLeft - aX;

    const Grid<uint32_t> &aPixels = aWidenedParts[i];
    aCopy(aPixels[0], aPixels.mWidth, aNewX, aPixels.mWidth);
    aNewX += aPixels.mWidth;
    aX = aPart.mLeft + aPart.mWidth;
  }
  aCopy(aBits + aX, theImage.mWidth, aNewX, theImage.mWidth - aX);

  auto aNewImage = std::make_unique<Image>();
  aNewImage->SetBits(aNewBits.data(), aNewWidth, theHeight);
  return aNewImage;
}
