#pragma once

#include <array>

#include "Common/GameConstants.hpp"
#include "SexyAppFramework/Rect.hpp"

namespace Sexy {
class Graphics;
class Image;
} // namespace Sexy

inline constexpr float HOUSE_HD_SCALE = static_cast<float>(BOARD_HEIGHT) / 720.0f;

class TrashBin {
public:
  enum class Type {
    PLANT,
    ZOMBIE,
  };

  explicit TrashBin(Type theType) : mType(theType) {}

  void SetOrigin(float theX, float theY);
  void SetCount(int theCount);
  void Draw(Sexy::Graphics &g) const;
  Sexy::Rect GetCanRect() const;
  Sexy::Rect GetHitRect() const;

private:
  static constexpr int MAX_TRASH_PILES = 10;

  struct PilePiece {
    Sexy::Image *mImage = nullptr;
    bool mMirror = false;
  };

  Type mType;
  std::array<PilePiece, MAX_TRASH_PILES> mPieces{};
  int mFullPiles = 0;
  float mOriginX = 0.0f;
  float mOriginY = 0.0f;

  int PileHeight() const;
  int PieceCount() const;
  Sexy::Image *CanImage() const;
  Sexy::Rect ScaledRect(const Sexy::Image &theImage, int theOffsetX, int theOffsetY) const;
  Sexy::Rect PieceRect(int theIndex) const;
};
