#include "Widget/TrashBin.hpp"

#include <algorithm>
#include <array>
#include <cmath>

#include "Common/Resources.hpp"
#include "SexyAppFramework/Graphics.hpp"
#include "SexyAppFramework/Image.hpp"
#include "SexyAppFramework/Rect.hpp"
#include "TodLib/TodCommon.hpp"

using namespace Sexy;

namespace {
constexpr int ZOMBIE_PILE_HEIGHT = 70;
constexpr int PLANT_PILE_HEIGHT = 100;
constexpr int COUNT_PER_HD_PIXEL = 125;

int ChooseStack(int thePrevious, int theStacks) {
  if (thePrevious < 0) {
    return RandRangeInt(0, theStacks - 1);
  }
  int const aChoice = RandRangeInt(0, theStacks - 2);
  return aChoice < thePrevious ? aChoice : aChoice + 1;
}

Rect SourceRect(const Image &theImage) {
  return {0, 0, theImage.mWidth, theImage.mHeight};
}
} // namespace

void TrashBin::SetOrigin(float theX, float theY) {
  mOriginX = theX;
  mOriginY = theY;
}

void TrashBin::SetCount(int theCount) {
  mFullPiles = std::clamp(theCount / (COUNT_PER_HD_PIXEL * PileHeight()), 0, MAX_TRASH_PILES);

  const auto aZombiePieces = std::to_array({
      std::array{IMAGE_ZOMBIE_PILE01_STACK01, IMAGE_ZOMBIE_PILE01_STACK02, IMAGE_ZOMBIE_PILE01_STACK03},
      std::array{IMAGE_ZOMBIE_PILE02_STACK01, IMAGE_ZOMBIE_PILE02_STACK02, IMAGE_ZOMBIE_PILE02_STACK03},
      std::array{IMAGE_ZOMBIE_PILE03_STACK01, IMAGE_ZOMBIE_PILE03_STACK02, IMAGE_ZOMBIE_PILE03_STACK03},
  });
  const auto aPlantPieces = std::to_array({
      std::array{IMAGE_PLANT_PILE01_STACK01, IMAGE_PLANT_PILE01_STACK02},
      std::array{IMAGE_PLANT_PILE02_STACK01, IMAGE_PLANT_PILE02_STACK02},
      std::array{IMAGE_PLANT_PILE03_STACK01, IMAGE_PLANT_PILE03_STACK02},
  });

  // Use the first two families at the base, then vary the pieces in the upper pile.
  std::array aPreviousStack = {-1, -1, -1};
  for (int i = 0; i < PieceCount(); ++i) {
    int const aFamily = std::min(i, static_cast<int>(aPreviousStack.size()) - 1);
    int &aStack = aPreviousStack[aFamily];
    aStack = ChooseStack(aStack, mType == Type::ZOMBIE ? 3 : 2);
    mPieces[i] = {
        mType == Type::ZOMBIE ? aZombiePieces[aFamily][aStack] : aPlantPieces[aFamily][aStack],
        RandRangeInt(0, 100) <= 49,
    };
  }
}

int TrashBin::PileHeight() const {
  return mType == Type::ZOMBIE ? ZOMBIE_PILE_HEIGHT : PLANT_PILE_HEIGHT;
}

int TrashBin::PieceCount() const {
  return std::min(mFullPiles + 1, MAX_TRASH_PILES);
}

Image *TrashBin::CanImage() const {
  return mType == Type::ZOMBIE ? IMAGE_ZOMBIE_CAN : IMAGE_PLANT_CAN;
}

Rect TrashBin::ScaledRect(const Image &theImage, int theOffsetX, int theOffsetY) const {
  return {
      static_cast<int>(std::round(mOriginX + theOffsetX * HOUSE_HD_SCALE)),
      static_cast<int>(std::round(mOriginY + theOffsetY * HOUSE_HD_SCALE)),
      static_cast<int>(std::round(theImage.mWidth * HOUSE_HD_SCALE)),
      static_cast<int>(std::round(theImage.mHeight * HOUSE_HD_SCALE)),
  };
}

Rect TrashBin::GetCanRect() const {
  return mType == Type::ZOMBIE ? ScaledRect(*CanImage(), 0, 0) : ScaledRect(*CanImage(), -22, 15);
}

Rect TrashBin::PieceRect(int theIndex) const {
  return ScaledRect(*mPieces[theIndex].mImage, 0, -PileHeight() * (theIndex + 1));
}

void TrashBin::Draw(Graphics &g) const {
  g.DrawImage(CanImage(), GetCanRect(), SourceRect(*CanImage()));

  auto const aDrawPiece = [&](int theIndex) {
    auto const &aPiece = mPieces[theIndex];
    g.DrawImageMirror(aPiece.mImage, PieceRect(theIndex), SourceRect(*aPiece.mImage), aPiece.mMirror);
  };

  if (mFullPiles < MAX_TRASH_PILES) {
    aDrawPiece(mFullPiles);
  }
  for (int i = 0; i < mFullPiles; ++i) {
    aDrawPiece(i);
  }
}

Rect TrashBin::GetHitRect() const {
  const Rect aCan = GetCanRect();
  int aLeft = aCan.mX;
  int aTop = aCan.mY;
  int aRight = aCan.mX + aCan.mWidth;
  int aBottom = aCan.mY + aCan.mHeight;
  for (int i = 0; i < PieceCount(); ++i) {
    const Rect aPiece = PieceRect(i);
    aLeft = std::min(aLeft, aPiece.mX);
    aTop = std::min(aTop, aPiece.mY);
    aRight = std::max(aRight, aPiece.mX + aPiece.mWidth);
    aBottom = std::max(aBottom, aPiece.mY + aPiece.mHeight);
  }
  return {aLeft, aTop, aRight - aLeft, aBottom - aTop};
}
