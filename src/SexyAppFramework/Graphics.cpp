#include "Graphics.hpp"

#include <algorithm>
#include <array>
#include <charconv>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <limits>
#include <span>
#include <string>
#include <string_view>

#include "Color.hpp"
#include "Common.hpp"
#include "Debug.hpp"
#include "Font.hpp"
#include "Image.hpp"
#include "Rect.hpp"
#include "SexyAppBase.hpp"
#include "Transform.hpp"
#include "TriVertex.hpp"
#include "UnicodeText.hpp"

using namespace Sexy;

//////////////////////////////////////////////////////////////////////////

void GraphicsState::CopyStateFrom(const GraphicsState *theState) {
  mDestImage = theState->mDestImage;
  mTransX = theState->mTransX;
  mTransY = theState->mTransY;
  mClipRect = theState->mClipRect;
  mFont = theState->mFont;
  mColor = theState->mColor;
  mDrawMode = theState->mDrawMode;
  mColorizeImages = theState->mColorizeImages;
  mWriteColoredString = theState->mWriteColoredString;
  mScaleX = theState->mScaleX;
  mScaleY = theState->mScaleY;
  mScaleOrigX = theState->mScaleOrigX;
  mScaleOrigY = theState->mScaleOrigY;
}

//////////////////////////////////////////////////////////////////////////

Graphics::Graphics(const Graphics &theGraphics) : GraphicsState(theGraphics) {
}

Graphics::Graphics(Image *theDestImage) {
  mTransX = 0;
  mTransY = 0;
  mScaleX = 1;
  mScaleY = 1;
  mScaleOrigX = 0;
  mScaleOrigY = 0;
  mFont = nullptr;
  mDestImage = theDestImage;
  mDrawMode = DRAWMODE_NORMAL;
  mColorizeImages = false;
  mWriteColoredString = true;

  if (mDestImage != nullptr) {
    mClipRect = Rect(0, 0, mDestImage->GetWidth(), mDestImage->GetHeight());
  }
}

void Graphics::PushState() {
  mStateStack.emplace_back();
  mStateStack.back().CopyStateFrom(this);
}

void Graphics::PopState() {
  DebugAssert([&] { return !mStateStack.empty(); });
  if (!mStateStack.empty()) {
    CopyStateFrom(&mStateStack.back());
    mStateStack.pop_back();
  }
}

Sexy::Font *Graphics::GetFont() {
  return mFont;
}

void Graphics::SetFont(Sexy::Font *theFont) {
  mFont = theFont;
}

void Graphics::SetColor(const Color &theColor) {
  mColor = theColor;
}

const Color &Graphics::GetColor() {
  return mColor;
}

void Graphics::SetDrawMode(int theDrawMode) {
  mDrawMode = theDrawMode;
}

int Graphics::GetDrawMode() {
  return mDrawMode;
}

void Graphics::SetColorizeImages(bool theColorizeImages) {
  mColorizeImages = theColorizeImages;
}

bool Graphics::GetColorizeImages() {
  return mColorizeImages;
}

void Graphics::FillRect(int theX, int theY, int theWidth, int theHeight) {
  if (mColor.mAlpha == 0) {
    return;
  }

  Rect const aDestRect = Rect(static_cast<int>(theX + mTransX), static_cast<int>(theY + mTransY), theWidth, theHeight).Intersection(mClipRect);
  mDestImage->FillRect(aDestRect, mColor, mDrawMode);
}

void Graphics::FillRect(const Rect &theRect) {
  FillRect(theRect.mX, theRect.mY, theRect.mWidth, theRect.mHeight);
}

void Graphics::DrawRect(int theX, int theY, int theWidth, int theHeight) {
  if (mColor.mAlpha == 0) {
    return;
  }

  Rect const aDestRect = Rect(static_cast<int>(theX + mTransX), static_cast<int>(theY + mTransY), theWidth, theHeight);
  Rect const aFullDestRect = Rect(static_cast<int>(theX + mTransX), static_cast<int>(theY + mTransY), theWidth + 1, theHeight + 1);
  Rect const aFullClippedRect = aFullDestRect.Intersection(mClipRect);

  if (aFullDestRect == aFullClippedRect) {
    mDestImage->DrawRect(aDestRect, mColor, mDrawMode);
  } else {
    FillRect(theX, theY, theWidth + 1, 1);
    FillRect(theX, theY + theHeight, theWidth + 1, 1);
    FillRect(theX, theY + 1, 1, theHeight - 1);
    FillRect(theX + theWidth, theY + 1, 1, theHeight - 1);
  }
}

void Graphics::DrawRect(const Rect &theRect) {
  DrawRect(theRect.mX, theRect.mY, theRect.mWidth, theRect.mHeight);
}

bool Graphics::DrawLineClipHelper(double *theStartX, double *theStartY, double *theEndX, double *theEndY) {
  double aStartX = *theStartX;
  double aStartY = *theStartY;
  double aEndX = *theEndX;
  double aEndY = *theEndY;

  // Clip X
  if (aStartX > aEndX) {
    std::swap(aStartX, aEndX);
    std::swap(aStartY, aEndY);
  }

  if (aStartX < mClipRect.mX) {
    if (aEndX < mClipRect.mX) {
      return false;
    }

    double const aSlope = (aEndY - aStartY) / (aEndX - aStartX);
    aStartY += (mClipRect.mX - aStartX) * aSlope;
    aStartX = mClipRect.mX;
  }

  if (aEndX >= mClipRect.mX + mClipRect.mWidth) {
    if (aStartX >= mClipRect.mX + mClipRect.mWidth) {
      return false;
    }

    double const aSlope = (aEndY - aStartY) / (aEndX - aStartX);
    aEndY += (mClipRect.mX + mClipRect.mWidth - 1 - aEndX) * aSlope;
    aEndX = mClipRect.mX + mClipRect.mWidth - 1;
  }

  // Clip Y
  if (aStartY > aEndY) {
    std::swap(aStartX, aEndX);
    std::swap(aStartY, aEndY);
  }

  if (aStartY < mClipRect.mY) {
    if (aEndY < mClipRect.mY) {
      return false;
    }

    double const aSlope = (aEndX - aStartX) / (aEndY - aStartY);
    aStartX += (mClipRect.mY - aStartY) * aSlope;

    aStartY = mClipRect.mY;
  }

  if (aEndY >= mClipRect.mY + mClipRect.mHeight) {
    if (aStartY >= mClipRect.mY + mClipRect.mHeight) {
      return false;
    }

    double const aSlope = (aEndX - aStartX) / (aEndY - aStartY);
    aEndX += (mClipRect.mY + mClipRect.mHeight - 1 - aEndY) * aSlope;
    aEndY = mClipRect.mY + mClipRect.mHeight - 1;
  }

  *theStartX = aStartX;
  *theStartY = aStartY;
  *theEndX = aEndX;
  *theEndY = aEndY;

  return true;
}

void Graphics::DrawLine(int theStartX, int theStartY, int theEndX, int theEndY) {
  double aStartX = theStartX + mTransX;
  double aStartY = theStartY + mTransY;
  double aEndX = theEndX + mTransX;
  double aEndY = theEndY + mTransY;

  if (!DrawLineClipHelper(&aStartX, &aStartY, &aEndX, &aEndY)) {
    return;
  }

  mDestImage->DrawLine(aStartX, aStartY, aEndX, aEndY, mColor, mDrawMode);
}

void Graphics::DrawString(const std::string &theString, int theX, int theY) {
  if (mFont != nullptr && mDestImage != nullptr) {
    mFont->DrawString(this, theX, theY, theString, mColor, mClipRect);
  }
}

void Graphics::DrawImage(Sexy::Image *theImage, int theX, int theY) {
  if (theImage == nullptr) {
    return;
  }

  if (mScaleX != 1 || mScaleY != 1) {
    DrawImage(theImage, theX, theY, Rect(0, 0, theImage->mWidth, theImage->mHeight));
    return;
  }

  theX = static_cast<int>(theX + mTransX);
  theY = static_cast<int>(theY + mTransY);

  Rect const aDestRect = Rect(theX, theY, theImage->GetWidth(), theImage->GetHeight()).Intersection(mClipRect);
  Rect const aSrcRect(aDestRect.mX - theX, aDestRect.mY - theY, aDestRect.mWidth, aDestRect.mHeight);

  if ((aSrcRect.mWidth > 0) && (aSrcRect.mHeight > 0)) {
    mDestImage->Blt(
        theImage, aDestRect.mX, aDestRect.mY, aSrcRect, mColorizeImages ? mColor : Color::WHITE, mDrawMode);
  }
}

void Graphics::DrawImage(Image *theImage, int theX, int theY, const Rect &theSrcRect) {
  if (theImage == nullptr) {
    return;
  }

  DebugAssert([&] { return theSrcRect.mX + theSrcRect.mWidth <= theImage->GetWidth(); });
  DebugAssert([&] { return theSrcRect.mY + theSrcRect.mHeight <= theImage->GetHeight(); });

  if ((theSrcRect.mX < 0) || (theSrcRect.mY < 0) ||
      (theSrcRect.mX + theSrcRect.mWidth > theImage->GetWidth()) ||
      (theSrcRect.mY + theSrcRect.mHeight > theImage->GetHeight())) {
    return;
  }

  theX = static_cast<int>(theX + mTransX);
  theY = static_cast<int>(theY + mTransY);

  if (mScaleX != 1 || mScaleY != 1) {
    Rect const aDestRect(static_cast<int>(mScaleOrigX + std::floor((theX - mScaleOrigX) * mScaleX)),
                         static_cast<int>(mScaleOrigY + std::floor((theY - mScaleOrigY) * mScaleY)),
                         static_cast<int>(std::ceil(theSrcRect.mWidth * mScaleX)),
                         static_cast<int>(std::ceil(theSrcRect.mHeight * mScaleY)));
    mDestImage->StretchBlt(theImage,
                           aDestRect,
                           theSrcRect,
                           mClipRect,
                           mColorizeImages ? mColor : Color::WHITE,
                           mDrawMode);
    return;
  }

  Rect const aDestRect = Rect(theX, theY, theSrcRect.mWidth, theSrcRect.mHeight).Intersection(mClipRect);
  Rect const aSrcRect(
      theSrcRect.mX + aDestRect.mX - theX, theSrcRect.mY + aDestRect.mY - theY, aDestRect.mWidth, aDestRect.mHeight);

  if ((aSrcRect.mWidth > 0) && (aSrcRect.mHeight > 0)) {
    mDestImage->Blt(
        theImage, aDestRect.mX, aDestRect.mY, aSrcRect, mColorizeImages ? mColor : Color::WHITE, mDrawMode);
  }
}

void Graphics::DrawImageMirror(Image *theImage, int theX, int theY, bool theMirror) {
  if (theImage == nullptr) {
    return;
  }

  DrawImageMirror(theImage, theX, theY, Rect(0, 0, theImage->mWidth, theImage->mHeight), theMirror);
}

void Graphics::DrawImageMirror(Image *theImage, int theX, int theY, const Rect &theSrcRect, bool theMirror) {
  if (theImage == nullptr) {
    return;
  }

  if (!theMirror) {
    DrawImage(theImage, theX, theY, theSrcRect);
    return;
  }

  theX = static_cast<int>(theX + mTransX);
  theY = static_cast<int>(theY + mTransY);

  DebugAssert([&] { return theSrcRect.mX + theSrcRect.mWidth <= theImage->GetWidth(); });
  DebugAssert([&] { return theSrcRect.mY + theSrcRect.mHeight <= theImage->GetHeight(); });

  if ((theSrcRect.mX < 0) || (theSrcRect.mY < 0) ||
      (theSrcRect.mX + theSrcRect.mWidth > theImage->GetWidth()) ||
      (theSrcRect.mY + theSrcRect.mHeight > theImage->GetHeight())) {
    return;
  }

  Rect const aDestRect = Rect(theX, theY, theSrcRect.mWidth, theSrcRect.mHeight).Intersection(mClipRect);

  int const aTotalClip = theSrcRect.mWidth - aDestRect.mWidth;
  int const aLeftClip = aDestRect.mX - theX;
  int const aRightClip = aTotalClip - aLeftClip;

  Rect const aSrcRect(theSrcRect.mX + aRightClip, theSrcRect.mY + aDestRect.mY - theY, aDestRect.mWidth, aDestRect.mHeight);

  if ((aSrcRect.mWidth > 0) && (aSrcRect.mHeight > 0)) {
    mDestImage->BltMirror(
        theImage, aDestRect.mX, aDestRect.mY, aSrcRect, mColorizeImages ? mColor : Color::WHITE, mDrawMode);
  }
}

void Graphics::DrawImageMirror(Image *theImage, const Rect &theDestRect, const Rect &theSrcRect, bool theMirror) {
  if (theImage == nullptr) {
    return;
  }

  if (!theMirror) {
    DrawImage(theImage, theDestRect, theSrcRect);
    return;
  }

  Rect const aDestRect = Rect(static_cast<int>(theDestRect.mX + mTransX), static_cast<int>(theDestRect.mY + mTransY), theDestRect.mWidth, theDestRect.mHeight);

  mDestImage->StretchBltMirror(
      theImage, aDestRect, theSrcRect, mClipRect, mColorizeImages ? mColor : Color::WHITE, mDrawMode);
}

void Graphics::DrawImage(Image *theImage, int theX, int theY, int theStretchedWidth, int theStretchedHeight) {
  if (theImage == nullptr) {
    return;
  }

  Rect const aDestRect = Rect(static_cast<int>(theX + mTransX), static_cast<int>(theY + mTransY), theStretchedWidth, theStretchedHeight);
  Rect const aSrcRect = Rect(0, 0, theImage->mWidth, theImage->mHeight);

  mDestImage->StretchBlt(
      theImage, aDestRect, aSrcRect, mClipRect, mColorizeImages ? mColor : Color::WHITE, mDrawMode);
}

void Graphics::DrawImage(Image *theImage, const Rect &theDestRect, const Rect &theSrcRect) {
  if (theImage == nullptr) {
    return;
  }

  Rect const aDestRect = Rect(static_cast<int>(theDestRect.mX + mTransX), static_cast<int>(theDestRect.mY + mTransY), theDestRect.mWidth, theDestRect.mHeight);

  mDestImage->StretchBlt(
      theImage, aDestRect, theSrcRect, mClipRect, mColorizeImages ? mColor : Color::WHITE, mDrawMode);
}

void Graphics::DrawImageF(Image *theImage, float theX, float theY) {
  if (theImage == nullptr) {
    return;
  }

  theX += mTransX;
  theY += mTransY;

  Rect const aSrcRect(0, 0, theImage->mWidth, theImage->mHeight);
  mDestImage->BltF(theImage, theX, theY, aSrcRect, mClipRect, mColorizeImages ? mColor : Color::WHITE, mDrawMode);
}

void Graphics::DrawImageF(Image *theImage, float theX, float theY, const Rect &theSrcRect) {
  if (theImage == nullptr) {
    return;
  }

  DebugAssert([&] { return theSrcRect.mX + theSrcRect.mWidth <= theImage->GetWidth(); });
  DebugAssert([&] { return theSrcRect.mY + theSrcRect.mHeight <= theImage->GetHeight(); });

  theX += mTransX;
  theY += mTransY;

  mDestImage->BltF(theImage, theX, theY, theSrcRect, mClipRect, mColorizeImages ? mColor : Color::WHITE, mDrawMode);
}

void Graphics::DrawImageRotated(Image *theImage, int theX, int theY, double theRot, const Rect *theSrcRect) {
  if (theImage == nullptr) {
    return;
  }

  if (theSrcRect == nullptr) {
    int const aRotCenterX = theImage->GetWidth() / 2;
    int const aRotCenterY = theImage->GetHeight() / 2;

    DrawImageRotatedF(theImage, theX, theY, theRot, aRotCenterX, aRotCenterY, theSrcRect);
  } else {
    int const aRotCenterX = theSrcRect->mWidth / 2;
    int const aRotCenterY = theSrcRect->mHeight / 2;

    DrawImageRotatedF(theImage, theX, theY, theRot, aRotCenterX, aRotCenterY, theSrcRect);
  }
}

void Graphics::DrawImageRotatedF(Image *theImage, float theX, float theY, double theRot, const Rect *theSrcRect) {
  if (theImage == nullptr) {
    return;
  }

  if (theSrcRect == nullptr) {
    float const aRotCenterX = theImage->GetWidth() / 2.0f;
    float const aRotCenterY = theImage->GetHeight() / 2.0f;

    DrawImageRotatedF(theImage, theX, theY, theRot, aRotCenterX, aRotCenterY, theSrcRect);
  } else {
    float const aRotCenterX = theSrcRect->mWidth / 2.0f;
    float const aRotCenterY = theSrcRect->mHeight / 2.0f;

    DrawImageRotatedF(theImage, theX, theY, theRot, aRotCenterX, aRotCenterY, theSrcRect);
  }
}

void Graphics::DrawImageRotated(
    Image *theImage, int theX, int theY, double theRot, int theRotCenterX, int theRotCenterY, const Rect *theSrcRect) {
  if (theImage == nullptr) {
    return;
  }

  DrawImageRotatedF(theImage, theX, theY, theRot, theRotCenterX, theRotCenterY, theSrcRect);
}

void Graphics::DrawImageRotatedF(Image *theImage,
                                 float theX,
                                 float theY,
                                 double theRot,
                                 float theRotCenterX,
                                 float theRotCenterY,
                                 const Rect *theSrcRect) {
  if (theImage == nullptr) {
    return;
  }

  theX += mTransX;
  theY += mTransY;

  if (theSrcRect == nullptr) {
    Rect const aSrcRect(0, 0, theImage->mWidth, theImage->mHeight);
    mDestImage->BltRotated(theImage,
                           theX,
                           theY,
                           aSrcRect,
                           mClipRect,
                           mColorizeImages ? mColor : Color::WHITE,
                           mDrawMode,
                           theRot,
                           theRotCenterX,
                           theRotCenterY);
  } else {
    mDestImage->BltRotated(theImage,
                           theX,
                           theY,
                           *theSrcRect,
                           mClipRect,
                           mColorizeImages ? mColor : Color::WHITE,
                           mDrawMode,
                           theRot,
                           theRotCenterX,
                           theRotCenterY);
  }
}

void Graphics::DrawImageMatrix(Image *theImage, const glm::mat3 &theMatrix, float x, float y) {
  if (theImage == nullptr) {
    return;
  }

  Rect const aSrcRect(0, 0, theImage->mWidth, theImage->mHeight);
  mDestImage->BltMatrix(theImage,
                        x + mTransX,
                        y + mTransY,
                        theMatrix,
                        mClipRect,
                        mColorizeImages ? mColor : Color::WHITE,
                        mDrawMode,
                        aSrcRect);
}

void Graphics::DrawImageMatrix(Image *theImage, const glm::mat3 &theMatrix, const Rect &theSrcRect, float x, float y) {
  if (theImage == nullptr) {
    return;
  }

  mDestImage->BltMatrix(theImage,
                        x + mTransX,
                        y + mTransY,
                        theMatrix,
                        mClipRect,
                        mColorizeImages ? mColor : Color::WHITE,
                        mDrawMode,
                        theSrcRect);
}

void Graphics::DrawImageTransformHelper(
    Image *theImage, const Transform &theTransform, const Rect &theSrcRect, float x, float y, bool theUseFloat) {
  if (theImage == nullptr) {
    return;
  }

  if (theTransform.mComplex || theUseFloat) {
    DrawImageMatrix(theImage, theTransform.GetMatrix(), theSrcRect, x, y);
    return;
  }

  // Translate into appropriate graphics call
  float const w2 = theSrcRect.mWidth / 2.0f;
  float const h2 = theSrcRect.mHeight / 2.0f;

  if (theTransform.mHaveRot) {
    float const rx = w2 - theTransform.mTransX1;
    float const ry = h2 - theTransform.mTransY1;

    x = x + theTransform.mTransX2 - rx + 0.5f;
    y = y + theTransform.mTransY2 - ry + 0.5f;

    DrawImageRotated(theImage, static_cast<int>(x), static_cast<int>(y), theTransform.mRot,
                     static_cast<int>(rx), static_cast<int>(ry), &theSrcRect);
  } else if (theTransform.mHaveScale) {
    bool aMirror = false;
    if (theTransform.mScaleX == -1) {
      if (theTransform.mScaleY == 1) {
        x = x + theTransform.mTransX1 + theTransform.mTransX2 - w2 + 0.5f;
        y = y + theTransform.mTransY1 + theTransform.mTransY2 - h2 + 0.5f;
        DrawImageMirror(theImage, static_cast<int>(x), static_cast<int>(y), theSrcRect);
        return;
      }
      aMirror = true;
    }

    float const sw = w2 * theTransform.mScaleX;
    float const sh = h2 * theTransform.mScaleY;

    x = x + theTransform.mTransX2 - sw;
    y = y + theTransform.mTransY2 - sh;

    Rect const aDestRect(static_cast<int>(x), static_cast<int>(y), static_cast<int>(sw * 2), static_cast<int>(sh * 2));
    DrawImageMirror(theImage, aDestRect, theSrcRect, aMirror);
  } else {
    x = x + theTransform.mTransX1 + theTransform.mTransX2 - w2 + 0.5f;
    y = y + theTransform.mTransY1 + theTransform.mTransY2 - h2 + 0.5f;

    DrawImage(theImage, static_cast<int>(x), static_cast<int>(y), theSrcRect);
  }
}

void Graphics::DrawImageTransform(Image *theImage, const Transform &theTransform, float x, float y) {
  if (theImage == nullptr) {
    return;
  }

  DrawImageTransformHelper(theImage, theTransform, Rect(0, 0, theImage->mWidth, theImage->mHeight), x, y, false);
}

void Graphics::DrawImageTransformF(Image *theImage, const Transform &theTransform, float x, float y) {
  if (theImage == nullptr) {
    return;
  }

  DrawImageTransformHelper(theImage, theTransform, Rect(0, 0, theImage->mWidth, theImage->mHeight), x, y, true);
}

void Graphics::DrawImageTransform(
    Image *theImage, const Transform &theTransform, const Rect &theSrcRect, float x, float y) {
  if (theImage == nullptr) {
    return;
  }

  DrawImageTransformHelper(theImage, theTransform, theSrcRect, x, y, false);
}

void Graphics::DrawImageTransformF(
    Image *theImage, const Transform &theTransform, const Rect &theSrcRect, float x, float y) {
  if (theImage == nullptr) {
    return;
  }

  DrawImageTransformHelper(theImage, theTransform, theSrcRect, x, y, true);
}

void Graphics::DrawTriangleTex(Image *theTexture, const TriVertex &v1, const TriVertex &v2, const TriVertex &v3) {
  std::array<std::array<TriVertex, 3>, 1> v = {{{v1, v2, v3}}};
  mDestImage->BltTrianglesTex(theTexture,
                              v,
                              mClipRect,
                              mColorizeImages ? mColor : Color::WHITE,
                              mDrawMode,
                              mTransX,
                              mTransY);
}

void Graphics::DrawTrianglesTex(Image *theTexture, std::span<const TriVertexTriangle> theTriangles) {
  mDestImage->BltTrianglesTex(theTexture,
                              theTriangles,
                              mClipRect,
                              mColorizeImages ? mColor : Color::WHITE,
                              mDrawMode,
                              mTransX,
                              mTransY);
}

void Graphics::ClearClipRect() {
  mClipRect = Rect(0, 0, mDestImage->GetWidth(), mDestImage->GetHeight());
}

void Graphics::SetClipRect(int theX, int theY, int theWidth, int theHeight) {
  mClipRect = Rect(0, 0, mDestImage->GetWidth(), mDestImage->GetHeight())
                  .Intersection(Rect(static_cast<int>(theX + mTransX), static_cast<int>(theY + mTransY), theWidth, theHeight));
}

void Graphics::SetClipRect(const Rect &theRect) {
  SetClipRect(theRect.mX, theRect.mY, theRect.mWidth, theRect.mHeight);
}

void Graphics::ClipRect(int theX, int theY, int theWidth, int theHeight) {
  mClipRect = mClipRect.Intersection(Rect(static_cast<int>(theX + mTransX), static_cast<int>(theY + mTransY), theWidth, theHeight));
}

void Graphics::ClipRect(const Rect &theRect) {
  ClipRect(theRect.mX, theRect.mY, theRect.mWidth, theRect.mHeight);
}

void Graphics::Translate(int theTransX, int theTransY) {
  mTransX += theTransX;
  mTransY += theTransY;
}

void Graphics::TranslateF(float theTransX, float theTransY) {
  mTransX += theTransX;
  mTransY += theTransY;
}

void Graphics::SetScale(float theScaleX, float theScaleY, float theOrigX, float theOrigY) {
  mScaleX = theScaleX;
  mScaleY = theScaleY;
  mScaleOrigX = theOrigX + mTransX;
  mScaleOrigY = theOrigY + mTransY;
}

int Graphics::StringWidth(const std::string &theString) {
  return mFont->StringWidth(theString);
}

void Graphics::DrawImageBox(const Rect &theDest, Image *theComponentImage) {
  if (theComponentImage == nullptr) {
    return;
  }

  DrawImageBox(Rect(0, 0, theComponentImage->mWidth, theComponentImage->mHeight), theDest, theComponentImage);
}

void Graphics::DrawImageBox(const Rect &theSrc, const Rect &theDest, Image *theComponentImage) {
  if (theComponentImage == nullptr) {
    return;
  }

  if (theSrc.mWidth <= 0 || theSrc.mHeight <= 0) {
    return;
  }

  int const cw = theSrc.mWidth / 3;
  int const ch = theSrc.mHeight / 3;
  int const cx = theSrc.mX;
  int const cy = theSrc.mY;
  int const cmw = theSrc.mWidth - cw * 2;
  int const cmh = theSrc.mHeight - ch * 2;

  // Draw 4 corners
  DrawImage(theComponentImage, theDest.mX, theDest.mY, Rect(cx, cy, cw, ch));
  DrawImage(theComponentImage, theDest.mX + theDest.mWidth - cw, theDest.mY, Rect(cx + cw + cmw, cy, cw, ch));
  DrawImage(theComponentImage, theDest.mX, theDest.mY + theDest.mHeight - ch, Rect(cx, cy + ch + cmh, cw, ch));
  DrawImage(theComponentImage,
            theDest.mX + theDest.mWidth - cw,
            theDest.mY + theDest.mHeight - ch,
            Rect(cx + cw + cmw, cy + ch + cmh, cw, ch));

  // Draw top and bottom
  Graphics aVertClip(*this);
  aVertClip.ClipRect(theDest.mX + cw, theDest.mY, theDest.mWidth - cw * 2, theDest.mHeight);
  int aCol = 0;
  int aRow = 0;
  for (aCol = 0; aCol < (theDest.mWidth - cw * 2 + cmw - 1) / cmw; aCol++) {
    aVertClip.DrawImage(theComponentImage, theDest.mX + cw + aCol * cmw, theDest.mY, Rect(cx + cw, cy, cmw, ch));
    aVertClip.DrawImage(theComponentImage,
                        theDest.mX + cw + aCol * cmw,
                        theDest.mY + theDest.mHeight - ch,
                        Rect(cx + cw, cy + ch + cmh, cmw, ch));
  }

  // Draw sides
  Graphics aHorzClip(*this);
  aHorzClip.ClipRect(theDest.mX, theDest.mY + ch, theDest.mWidth, theDest.mHeight - ch * 2);
  for (aRow = 0; aRow < (theDest.mHeight - ch * 2 + cmh - 1) / cmh; aRow++) {
    aHorzClip.DrawImage(theComponentImage, theDest.mX, theDest.mY + ch + aRow * cmh, Rect(cx, cy + ch, cw, cmh));
    aHorzClip.DrawImage(theComponentImage,
                        theDest.mX + theDest.mWidth - cw,
                        theDest.mY + ch + aRow * cmh,
                        Rect(cx + cw + cmw, cy + ch, cw, cmh));
  }

  // Draw middle
  Graphics aMidClip(*this);
  aMidClip.ClipRect(theDest.mX + cw, theDest.mY + ch, theDest.mWidth - cw * 2, theDest.mHeight - ch * 2);
  for (aCol = 0; aCol < (theDest.mWidth - cw * 2 + cmw - 1) / cmw; aCol++) {
    for (aRow = 0; aRow < (theDest.mHeight - ch * 2 + cmh - 1) / cmh; aRow++) {
      aMidClip.DrawImage(theComponentImage,
                         theDest.mX + cw + aCol * cmw,
                         theDest.mY + ch + aRow * cmh,
                         Rect(cx + cw, cy + ch, cmw, cmh));
    }
  }
}

void Graphics::DrawImageCel(Image *theImageStrip, int theX, int theY, int theCel) {
  if (theImageStrip == nullptr || theImageStrip->mNumCols <= 0) {
    return;
  }

  DrawImageCel(theImageStrip, theX, theY, theCel % theImageStrip->mNumCols, theCel / theImageStrip->mNumCols);
}

void Graphics::DrawImageCel(Image *theImageStrip, const Rect &theDestRect, int theCel) {
  if (theImageStrip == nullptr || theImageStrip->mNumCols <= 0) {
    return;
  }

  DrawImageCel(theImageStrip, theDestRect, theCel % theImageStrip->mNumCols, theCel / theImageStrip->mNumCols);
}

void Graphics::DrawImageCel(Image *theImageStrip, int theX, int theY, int theCelCol, int theCelRow) {
  if (theImageStrip == nullptr) {
    return;
  }

  if (theCelRow < 0 || theCelCol < 0 || theCelRow >= theImageStrip->mNumRows || theCelCol >= theImageStrip->mNumCols) {
    return;
  }

  int const aCelWidth = theImageStrip->mWidth / theImageStrip->mNumCols;
  int const aCelHeight = theImageStrip->mHeight / theImageStrip->mNumRows;
  Rect const aSrcRect(aCelWidth * theCelCol, aCelHeight * theCelRow, aCelWidth, aCelHeight);

  DrawImage(theImageStrip, theX, theY, aSrcRect);
}

void Graphics::DrawImageAnim(Image *theImageAnim, int theX, int theY, int theTime) {
  if (theImageAnim == nullptr) {
    return;
  }

  DrawImageCel(theImageAnim, theX, theY, theImageAnim->GetAnimCel(theTime));
}

void Graphics::DrawImageCel(Image *theImageStrip, const Rect &theDestRect, int theCelCol, int theCelRow) {
  if (theImageStrip == nullptr) {
    return;
  }

  if (theCelRow < 0 || theCelCol < 0 || theCelRow >= theImageStrip->mNumRows || theCelCol >= theImageStrip->mNumCols) {
    return;
  }

  int const aCelWidth = theImageStrip->mWidth / theImageStrip->mNumCols;
  int const aCelHeight = theImageStrip->mHeight / theImageStrip->mNumRows;
  Rect const aSrcRect(aCelWidth * theCelCol, aCelHeight * theCelRow, aCelWidth, aCelHeight);

  DrawImage(theImageStrip, theDestRect, aSrcRect);
}

int Graphics::WriteString(const std::string &theString,
                          int theX,
                          int theY,
                          int theWidth,
                          int theJustification,
                          bool theDrawString,
                          int theOffset,
                          int theLength,
                          int theOldColor) {
  if (theOldColor == -1) {
    theOldColor = static_cast<int>(mColor.ToInt());
  }

  if (theDrawString) {
    switch (theJustification) {
    case 0:
      theX += (theWidth -
               WriteString(theString, theX, theY, theWidth, -1, false, theOffset, theLength, theOldColor)) /
              2;
      break;
    case 1:
      theX +=
          theWidth - WriteString(theString, theX, theY, theWidth, -1, false, theOffset, theLength, theOldColor);
      break;
    default:
      break;
    }
  }

  theOffset = std::max(theOffset, 0);
  if (theLength < 0 || theOffset + theLength > static_cast<int>(theString.length())) {
    theLength = static_cast<int>(theString.length());
  } else {
    theLength = theOffset + theLength;
  }

  std::string aString;
  int aXOffset = 0;

  for (int i = theOffset; i < theLength; i++) {
    if ((theString[i] == '^') && mWriteColoredString) {
      if (i + 1 < theLength && theString[i + 1] == '^') // literal '^'
      {
        aString += '^';
        i++;
      } else if (i > theLength - 8) { // badly formatted color specification
        break;
      } else // change color instruction
      {
        uint32_t aColor = 0;
        if (theString[i + 1] == 'o') {
          if (strncmp(theString.c_str() + i + 1, "oldclr", 6) == 0) {
            aColor = theOldColor;
          }
        } else {
          for (unsigned int aDigitNum = 0; aDigitNum < 6; ++aDigitNum) {
            const char aChar = theString[i + aDigitNum + 1];
            unsigned int aVal = 0;

            if ((aChar >= '0') && (aChar <= '9')) {
              aVal = static_cast<unsigned int>(aChar - '0');
            } else if ((aChar >= 'A') && (aChar <= 'F')) {
              aVal = static_cast<unsigned int>(aChar - 'A') + 10u;
            } else if ((aChar >= 'a') && (aChar <= 'f')) {
              aVal = static_cast<unsigned int>(aChar - 'a') + 10u;
            }

            aColor |= aVal << ((5u - aDigitNum) * 4u);
          }
        }

        if (theDrawString) {
          DrawString(aString, theX + aXOffset, theY);
          SetColor(Color(static_cast<int>(aColor), GetColor().mAlpha));
        }

        i += 7;

        aXOffset += GetFont()->StringWidth(aString);

        aString = "";
      }
    } else {
      aString += theString[i];
    }
  }

  if (theDrawString) {
    DrawString(aString, theX + aXOffset, theY);
  }

  aXOffset += GetFont()->StringWidth(aString);

  return aXOffset;
}

namespace {

// Returns how many characters after a '^' don't take up space: one for an escaped "^^", more for a color.
size_t GetColorSpecifierLength(const std::string &theLine, size_t thePos) {
  if (thePos + 1 >= theLine.length()) {
    return 0;
  }
  if (theLine[thePos + 1] == '^') {
    return 1;
  }
  return std::min<size_t>(8, theLine.length() - thePos);
}

void ReportLineWidth(int *theMaxWidth, int *theLastWidth, int theWidth) {
  if (theMaxWidth != nullptr) {
    *theMaxWidth = std::max(*theMaxWidth, theWidth);
  }
  if (theLastWidth != nullptr) {
    *theLastWidth = theWidth;
  }
}

std::string ReadUnicodeColorSpans(std::string_view theText, const Color &theColor, UnicodeTextOptions &theOptions) {
  std::string aText;
  aText.reserve(theText.size());
  Color aColor = theColor;
  unsigned int aSpanStart = 0;
  const auto anAddSpan = [&] {
    const auto anEnd = static_cast<unsigned int>(aText.size());
    if (aSpanStart < anEnd) {
      theOptions.mSpans.push_back({aSpanStart, anEnd, theOptions.mPixelSize, aColor});
      aSpanStart = anEnd;
    }
  };

  while (!theText.empty()) {
    if (theText.starts_with("^^")) {
      aText.push_back('^');
      theText.remove_prefix(2);
      continue;
    }
    if (theText.size() >= 8 && theText.front() == '^' && theText[7] == '^') {
      const auto aSpecifier = theText.substr(1, 6);
      const bool aReset = aSpecifier == "oldclr";
      unsigned int aValue = 0;
      const auto aResult = std::from_chars(aSpecifier.data(), aSpecifier.data() + aSpecifier.size(), aValue, 16);
      if (aReset || aResult.ptr == aSpecifier.data() + aSpecifier.size()) {
        anAddSpan();
        aColor = aReset ? theColor : Color(static_cast<int>(aValue), theColor.mAlpha);
        theText.remove_prefix(8);
        continue;
      }
    }
    aText.push_back(theText.front());
    theText.remove_prefix(1);
  }
  anAddSpan();
  if (theOptions.mSpans.size() == 1 && theOptions.mSpans.front().mColor == theColor) {
    theOptions.mSpans.clear();
  }
  return aText;
}

} // namespace

int Graphics::WriteWordWrapped(const Rect &theRect,
                               const std::string &theLine,
                               int theLineSpacing,
                               int theJustification,
                               int *theMaxWidth,
                               int theMaxChars,
                               int *theLastWidth) {
  Color const anOrigColor = GetColor();
  const auto anOrigColorInt = static_cast<int>(
      anOrigColor.mAlpha == 255 ? anOrigColor.ToInt() & 0x00FFFFFFu : anOrigColor.ToInt());

  const auto aLineLength = static_cast<int>(std::min(
      theLine.size(), static_cast<size_t>(std::numeric_limits<int>::max())));
  if (theMaxChars < 0) {
    theMaxChars = aLineLength;
  }

  Font *aFont = GetFont();

  if (gSexyAppBase && gSexyAppBase->mUnicodeText &&
      (std::ranges::any_of(theLine, [](unsigned char c) { return c >= 0x80; }) || aFont->NeedsUnicodeLayout(theLine))) {
    const int aByteCount = std::min(aLineLength, theMaxChars);
    std::string_view aText(theLine.data(), static_cast<size_t>(aByteCount));
    aText = aText.substr(0, static_cast<size_t>(utf8::find_invalid(aText.begin(), aText.end()) - aText.begin()));

    auto anOptions = aFont->GetUnicodeOptions();
    anOptions.mWrapWidth = std::max(1, theRect.mWidth);
    anOptions.mLineSpacing = theLineSpacing == -1 ? aFont->GetLineSpacingOffset() : theLineSpacing - aFont->GetHeight();
    anOptions.mIndent = theLastWidth != nullptr ? *theLastWidth : 0;
    anOptions.mAlignment = theJustification == 0 ? TextAlignment::Center : theJustification == 1 ? TextAlignment::Right
                                                                                                 : TextAlignment::Left;

    std::string aStyledText;
    if (mWriteColoredString && aText.find('^') != std::string_view::npos) {
      aStyledText = ReadUnicodeColorSpans(aText, anOrigColor, anOptions);
      aText = aStyledText;
    }
    const auto aLayout = gSexyAppBase->mUnicodeText->Layout(aText, anOptions, mDestImage != nullptr);
    const int aTopOffset = aFont->GetAscent() - aFont->GetAscentPadding() - aLayout.mBaseline;
    if (mDestImage != nullptr && aLayout.mImage != nullptr) {
      const float aX = theRect.mX + mTransX + aLayout.mInk.mX;
      const float aY = theRect.mY + mTransY + aTopOffset + aLayout.mInk.mY;
      const Rect aSrc(0, 0, aLayout.mInk.mWidth, aLayout.mInk.mHeight);
      if (anOptions.mShadow) {
        mDestImage->BltF(aLayout.mImage, aX + 1, aY + 1, aSrc, mClipRect, Color(0, 0, 0, anOrigColor.mAlpha),
                         mDrawMode);
      }
      mDestImage->BltF(aLayout.mImage,
                       aX, aY, aSrc,
                       mClipRect,
                       anOptions.mSpans.empty() ? anOrigColor : Color::WHITE,
                       mDrawMode);
    }
    if (theMaxWidth != nullptr) {
      *theMaxWidth = aLayout.mWidth;
    }
    if (theLastWidth != nullptr) {
      *theLastWidth = aLayout.mLastLineWidth + (aLayout.mLineCount == 1 ? anOptions.mIndent : 0);
    }
    return aLayout.mLineCount != 0 ? std::max(0, aLayout.mHeight + aTopOffset) : 0;
  }

  int aYOffset = aFont->GetAscent() - aFont->GetAscentPadding();

  if (theLineSpacing == -1) {
    theLineSpacing = aFont->GetLineSpacing();
  }

  int aCurPos = 0;
  int aLineStartPos = 0;
  int anIndentX = theLastWidth != nullptr ? *theLastWidth : 0;
  int aCurWidth = anIndentX;
  SexyChar aCurChar = 0;
  SexyChar aPrevChar = 0;
  int aSpacePos = -1;
  int aMaxWidth = 0;
  // Writes a part of the line. Returns its width, or -1 if that was past the last character to write.
  auto const aWriteLine = [&](int theOffset, int theLength) {
    if (theOffset + theLength > theMaxChars) {
      theLength = theMaxChars - theOffset;
      if (theLength <= 0) {
        return -1;
      }
    }
    return WriteString(theLine, theRect.mX + anIndentX, theRect.mY + aYOffset, theRect.mWidth, theJustification, true, theOffset, theLength, anOrigColorInt);
  };

  while (aCurPos < aLineLength) {
    aCurChar = static_cast<unsigned char>(theLine[aCurPos]);
    if (aCurChar == '^' && mWriteColoredString) // Handle special color modifier
    {
      const auto aSkipped = static_cast<int>(GetColorSpecifierLength(theLine, aCurPos));
      aCurPos += aSkipped;
      if (aSkipped > 1) {
        continue; // skip the color specifier when calculating the width
      }
    } else if (aCurChar == ' ') {
      aSpacePos = aCurPos;
    } else if (aCurChar == '\n') {
      aCurWidth = theRect.mWidth + 1; // force word wrap
      aSpacePos = aCurPos;
      aCurPos++; // skip enter on next go round
    }

    aCurWidth += aFont->CharWidthKern(aCurChar, aPrevChar);
    aPrevChar = aCurChar;

    if (aCurWidth <= theRect.mWidth) {
      aCurPos++;
      continue;
    }

    int aWrittenWidth = 0;
    if (aSpacePos != -1) {
      const auto aPhysPos = static_cast<int>(theRect.mY + aYOffset + mTransY);
      if ((aPhysPos >= mClipRect.mY) && (aPhysPos < mClipRect.mY + mClipRect.mHeight + theLineSpacing)) {
        aWriteLine(aLineStartPos, aSpacePos - aLineStartPos);
      }

      aWrittenWidth = aCurWidth + anIndentX;

      if (aWrittenWidth < 0) {
        break;
      }

      aCurPos = aSpacePos + 1;
      if (aCurChar != '\n') {
        const auto aNextWord = theLine.find_first_not_of(' ', aCurPos);
        aCurPos = static_cast<int>(std::min(aNextWord, static_cast<size_t>(aLineLength)));
      }
    } else {
      if (aCurPos < aLineStartPos + 1) {
        aCurPos++; // ensure at least one character gets written
      }

      aWrittenWidth = aWriteLine(aLineStartPos, aCurPos - aLineStartPos);

      if (aWrittenWidth < 0) {
        break;
      }

      ReportLineWidth(theMaxWidth, theLastWidth, aWrittenWidth);
    }

    aMaxWidth = std::max(aWrittenWidth, aMaxWidth);

    aLineStartPos = aCurPos;
    aSpacePos = -1;
    aCurWidth = 0;
    aPrevChar = 0;
    anIndentX = 0;
    aYOffset += theLineSpacing;
  }

  if (aLineStartPos < aLineLength) // write the last piece
  {
    int const aWrittenWidth = aWriteLine(aLineStartPos, aLineLength - aLineStartPos);

    if (aWrittenWidth >= 0) {
      aMaxWidth = std::max(aWrittenWidth, aMaxWidth);

      ReportLineWidth(theMaxWidth, theLastWidth, aWrittenWidth);

      aYOffset += theLineSpacing;
    }
  } else if (aCurChar == '\n') {
    aYOffset += theLineSpacing;
    if (theLastWidth != nullptr) {
      *theLastWidth = 0;
    }
  }

  SetColor(anOrigColor);

  if (theMaxWidth != nullptr) {
    *theMaxWidth = aMaxWidth;
  }

  return aYOffset + aFont->GetDescent() - theLineSpacing;
}

int Graphics::DrawStringColor(const std::string &theLine, int theX, int theY, int theOldColor) {
  return WriteString(theLine, theX, theY, -1, -1, true, 0, -1, theOldColor);
}

int Graphics::DrawStringWordWrapped(const std::string &theLine,
                                    int theX,
                                    int theY,
                                    int theWrapWidth,
                                    int theLineSpacing,
                                    int theJustification,
                                    int *theMaxWidth) {
  int const aYOffset = mFont->GetAscent() - mFont->GetAscentPadding();

  Rect const aRect(theX, theY - aYOffset, theWrapWidth, 0);
  return WriteWordWrapped(aRect, theLine, theLineSpacing, theJustification, theMaxWidth);
}

int Graphics::GetWordWrappedHeight(int theWidth, const std::string &theLine, int theLineSpacing, int *theMaxWidth) {
  Graphics aTestG;
  aTestG.SetFont(mFont);
  int const aHeight = aTestG.WriteWordWrapped(Rect(0, 0, theWidth, 0), theLine, theLineSpacing, -1, theMaxWidth);

  return aHeight;
}
