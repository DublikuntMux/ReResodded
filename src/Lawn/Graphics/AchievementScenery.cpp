#include "Graphics/AchievementScenery.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <vector>

#include "Common/GameConstants.hpp"
#include "Common/Resources.hpp"
#include "Graphics/ImageWidening.hpp"
#include "LawnApp.hpp"
#include "SexyAppFramework/Color.hpp"
#include "SexyAppFramework/Graphics.hpp"
#include "SexyAppFramework/Image.hpp"
#include "SexyAppFramework/Rect.hpp"
#include "TodLib/Definition.hpp"

using namespace Sexy;

namespace {
constexpr int HEADER_HEIGHT = 190;
constexpr int GRASS_FADE_TOP = 158; // where the grass of the header ends
constexpr int GRASS_FADE_BOTTOM = 184;

// The stones of the header, with the letters
constexpr int STONES_LEFT = 98;
constexpr int STONES_TOP = 12;
constexpr int STONES_RIGHT = 664;
constexpr int EARTH_LEFT = 540; // what of the header is right of this gets wider
constexpr int EARTH_RIGHT = 705;

constexpr float PROTECTED_COST = 50000.0f;

// The earth of the main menu reaches far to the right, so that there the header mostly gets wider in its earth.
float GetHeaderCost(int theX, int theY) {
  if (theX < STONES_RIGHT && theY >= STONES_TOP) {
    return PROTECTED_COST;
  }
  return 1.5f * static_cast<float>(std::max(0, theX - EARTH_RIGHT));
}

// The zombies at the bottom stay as they are.
float GetBottomCost(int theX, int theY) {
  struct ProtectedColumns {
    int mLeft;
    int mRight;
    int mTop;
  };
  static constexpr auto ZOMBIES = std::to_array<ProtectedColumns>({
      {160, 292, 55},
      {488, 597, 45},
      {678, 768, 60},
  });
  const bool aIsZombie = std::ranges::any_of(ZOMBIES, [&](const ProtectedColumns &theZombie) {
    return theX >= theZombie.mLeft && theX < theZombie.mRight && theY >= theZombie.mTop;
  });
  return aIsZombie ? PROTECTED_COST : 0.0f;
}

// Where a decoration is and what of it is at the sides. The middle ones are at the center of the hole. Between mLeft and
// mMiddle, and between mMiddleEnd and mRight, an image is stretched if there is something in it.
struct Decoration {
  Image **mImage;
  int mY;
  int mLeft;
  int mMiddle;
  int mMiddleEnd;
  int mRight;
};

// The colors of a row of pixels, without its details.
class ColorRow {
public:
  explicit ColorRow(int theWidth) : mColors(theWidth) {
  }

  // Draws a row of an image over the colors.
  void Blend(Image &theImage, int theX, int theRow) {
    const uint32_t *aBits = theImage.GetBits() + static_cast<size_t>(theRow) * theImage.mWidth;
    for (int x = std::max(0, -theX); x < std::min(theImage.mWidth, static_cast<int>(mColors.size()) - theX); x++) {
      const float anAlpha = static_cast<float>(aBits[x] >> 24u) / 255.0f;
      for (int i = 0; i < 3; i++) {
        mColors[theX + x][i] += (static_cast<float>(aBits[x] >> (8u * static_cast<unsigned>(i)) & 0xFFu) - mColors[theX + x][i]) * anAlpha;
      }
    }
  }

  void Blur() {
    constexpr int RADIUS = 4;
    const std::vector<std::array<float, 3>> aSource = mColors;
    const int aLast = static_cast<int>(aSource.size()) - 1;
    for (int x = 0; x <= aLast; x++) {
      for (int i = 0; i < 3; i++) {
        float aSum = 0.0f;
        for (int anOffset = -RADIUS; anOffset <= RADIUS; anOffset++) {
          aSum += aSource[std::clamp(x + anOffset, 0, aLast)][i];
        }
        mColors[x][i] = aSum / (2 * RADIUS + 1);
      }
    }
  }

  // Blends the color of a column into a pixel.
  uint32_t Apply(int theX, uint32_t thePixel, float theStrength) const {
    uint32_t aResult = thePixel & 0xFF000000u;
    for (int i = 0; i < 3; i++) {
      const auto aValue = static_cast<float>(thePixel >> (8u * static_cast<unsigned>(i)) & 0xFFu);
      aResult |= static_cast<uint32_t>(std::lround(std::lerp(aValue, mColors[theX][i], theStrength))) << (8u * static_cast<unsigned>(i));
    }
    return aResult;
  }

private:
  std::vector<std::array<float, 3>> mColors; // blue, green, red
};
} // namespace

AchievementScenery::AchievementScenery(LawnApp *theApp) : mApp(theApp) {
  MakeHeader();
  MakeBottom();
}

AchievementScenery::~AchievementScenery() = default;

int AchievementScenery::GetTileHeight() {
  return IMAGE_ACHEESEMENTS_HOLE_TILE->mHeight;
}

void AchievementScenery::MakeHeader() {
  Image &anImage = *IMAGE_SELECTORSCREEN_ACHIEVEMENTS_BG;
  const int aSide = mApp->mSideWidth;
  const auto aParts = std::to_array<WidenedPart>({
      {0, STONES_LEFT, aSide, 6.0f},
      {EARTH_LEFT, anImage.mWidth - EARTH_LEFT, aSide, 60.0f, GetHeaderCost},
  });
  mHeader = WidenImage(anImage, aParts, HEADER_HEIGHT);
  FadeMenuIntoHeader();
}

void AchievementScenery::MakeBottom() {
  Image &anImage = *IMAGE_ACHEESEMENTS_CHINA;
  const int aMiddle = anImage.mWidth / 2;
  const int aSide = mApp->mSideWidth;
  const auto aParts = std::to_array<WidenedPart>({
      {0, aMiddle, aSide, 6.0f, GetBottomCost},
      {aMiddle, anImage.mWidth - aMiddle, aSide, 6.0f, GetBottomCost},
  });
  mBottom = WidenImage(anImage, aParts, anImage.mHeight);
}

// The header is below the main menu, so that its upper edge gets the colors of the menu's lower edge.
void AchievementScenery::FadeMenuIntoHeader() {
  struct MenuLayer {
    const char *mImageName;
    int mX;
    int mY;
  };
  static constexpr auto MENU_LAYERS = std::to_array<MenuLayer>({
      {"IMAGE_REANIM_SELECTORSCREEN_BG_CENTER", 80, 250},
      {"IMAGE_REANIM_SELECTORSCREEN_BG_LEFT", -WIDE_SCREEN_SIDE, -80},
      {"IMAGE_REANIM_SELECTORSCREEN_BG_RIGHT", 71, 41},
  });
  constexpr int MENU_ROW = BOARD_HEIGHT - 2;

  ColorRow aColors(mHeader->mWidth);
  for (const MenuLayer &aLayer : MENU_LAYERS) {
    Image *anImage = nullptr;
    if (!DefinitionLoadImage(&anImage, aLayer.mImageName) || anImage == nullptr) {
      return;
    }
    const int aRow = MENU_ROW - aLayer.mY;
    if (aRow >= 0 && aRow < anImage->mHeight) {
      aColors.Blend(*anImage, mApp->mSideWidth + aLayer.mX, aRow);
    }
  }
  aColors.Blur();

  constexpr float FADE_HEIGHT = 44.0f;        // at the sides
  constexpr float STONES_FADE_HEIGHT = 18.0f; // must not color the stones
  constexpr float TRANSITION_WIDTH = 60.0f;
  constexpr float BUSHES_LEFT = 20.0f; // The menu has bushes there, below which is the header's own grass
  constexpr float BUSHES_RIGHT = 315.0f;
  constexpr float STONES_FADE_RIGHT = 667.0f;
  uint32_t *aPixel = mHeader->GetBits();
  for (int y = 0; y < mHeader->mHeight; y++) {
    for (int x = 0; x < mHeader->mWidth; x++, aPixel++) {
      const auto aBoardX = static_cast<float>(x - mApp->mSideWidth);
      const float aBushDistance = std::max(BUSHES_LEFT - aBoardX, aBoardX - BUSHES_RIGHT);
      const float aStrength = std::clamp(aBushDistance / TRANSITION_WIDTH, 0.0f, 1.0f);
      const float aStonesDistance = std::max(BUSHES_LEFT - aBoardX, aBoardX - STONES_FADE_RIGHT);
      const float aHeight = std::lerp(STONES_FADE_HEIGHT, FADE_HEIGHT, std::clamp(aStonesDistance / TRANSITION_WIDTH, 0.0f, 1.0f));
      if (aStrength > 0.0f && static_cast<float>(y) < aHeight) {
        *aPixel = aColors.Apply(x, *aPixel, aStrength * std::pow(1.0f - static_cast<float>(y) / aHeight, 1.3f));
      }
    }
  }
  mHeader->BitsChanged();
}

// Draws an image as wide as the screen: its sides move to the edges, and theLeft to theMiddle and theMiddleEnd to theRight
// are stretched.
void AchievementScenery::DrawWithMovedSides(Graphics *g, Image *theImage, int theY, int theLeft, int theMiddle, int theMiddleEnd, int theRight) {
  const int aSide = mApp->mSideWidth;
  const int aHeight = theImage->mHeight;
  const auto aDraw = [&](int theSourceLeft, int theSourceRight, int theDestLeft, int theDestRight) {
    if (theSourceRight > theSourceLeft) {
      g->DrawImage(theImage, Rect(theDestLeft, theY, theDestRight - theDestLeft, aHeight), Rect(theSourceLeft, 0, theSourceRight - theSourceLeft, aHeight));
    }
  };
  aDraw(0, theLeft, -aSide, theLeft - aSide);
  aDraw(theLeft, theMiddle, theLeft - aSide, theMiddle);
  aDraw(theMiddle, theMiddleEnd, theMiddle, theMiddleEnd);
  aDraw(theMiddleEnd, theRight, theMiddleEnd, theRight + aSide);
  aDraw(theRight, theImage->mWidth, theRight + aSide, theImage->mWidth + aSide);
}

// The grass fades into the hole below it.
void AchievementScenery::DrawHeader(Graphics *g) {
  Image *aHole = IMAGE_SELECTORSCREEN_ACHIEVEMENTS_BG;
  const int aMiddle = aHole->mWidth / 2;
  DrawWithMovedSides(g, aHole, 0, WALL_LEFT, aMiddle, aMiddle, aHole->mWidth - WALL_RIGHT);

  const auto aDrawStrip = [&](int theY, int theHeight, int theAlpha) {
    g->SetColor(Color(255, 255, 255, theAlpha));
    g->DrawImage(mHeader.get(), -mApp->mSideWidth, theY, Rect(0, theY, mHeader->mWidth, theHeight));
  };
  g->SetColorizeImages(true);
  aDrawStrip(0, GRASS_FADE_TOP, 255);
  for (int y = GRASS_FADE_TOP; y < GRASS_FADE_BOTTOM; y++) {
    aDrawStrip(y, 1, 255 * (GRASS_FADE_BOTTOM - y) / (GRASS_FADE_BOTTOM - GRASS_FADE_TOP));
  }
  g->SetColorizeImages(false);
}

void AchievementScenery::Draw(Graphics *g, int theVisibleTop, int theHeight, int theDecorationOffset) {
  const auto anIsVisible = [=](int theY, int theImageHeight) {
    return theY + theImageHeight > theVisibleTop && theY < theVisibleTop + BOARD_HEIGHT;
  };

  const int aHeaderHeight = IMAGE_SELECTORSCREEN_ACHIEVEMENTS_BG->mHeight;
  if (anIsVisible(0, aHeaderHeight)) {
    DrawHeader(g);
  }

  Image *aTile = IMAGE_ACHEESEMENTS_HOLE_TILE;
  const int aTileMiddle = aTile->mWidth / 2;
  for (int y = aHeaderHeight; y < theHeight; y += aTile->mHeight) {
    if (anIsVisible(y, aTile->mHeight)) {
      DrawWithMovedSides(g, aTile, y, WALL_LEFT, aTileMiddle, aTileMiddle, aTile->mWidth - WALL_RIGHT);
    }
  }

  constexpr auto DECORATIONS = std::to_array<Decoration>({
      {&IMAGE_ACHEESEMENTS_BOOKWORM, AchievementScenery::FIRST_DECORATION_Y, 257, 257, 595, 595},
      {&IMAGE_ACHEESEMENTS_BEJEWELED, 2250, 265, 265, 600, 600},
      {&IMAGE_ACHEESEMENTS_CHUZZLE, 4500, 230, 230, 540, 540},
      {&IMAGE_ACHEESEMENTS_PEGGLE, 6750, 230, 230, 515, 515},
      {&IMAGE_ACHEESEMENTS_PIPE, 9000, 70, 150, 470, 550},
      {&IMAGE_ACHEESEMENTS_ZUMA, 11250, 330, 330, 581, 581},
  });
  for (const Decoration &aDecoration : DECORATIONS) {
    const int aY = aDecoration.mY + theDecorationOffset;
    if (anIsVisible(aY, (*aDecoration.mImage)->mHeight)) {
      DrawWithMovedSides(g, *aDecoration.mImage, aY, aDecoration.mLeft, aDecoration.mMiddle, aDecoration.mMiddleEnd, aDecoration.mRight);
    }
  }

  const int aBottomY = theHeight - mBottom->mHeight - 50;
  if (anIsVisible(aBottomY, mBottom->mHeight)) {
    g->DrawImage(mBottom.get(), -mApp->mSideWidth, aBottomY);
  }
}
