#include "Image.hpp"

#include <algorithm>
#include <cstdint>
#include <cstring>
#include <memory>
#include <print>
#include <span>
#include <utility>
#include <vector>

#include <glad/glad.h>

#include "Color.hpp"
#include "Debug.hpp"
#include "Rect.hpp"
#include "Renderer.hpp"
#include "RenderingTypes.hpp"
#include "SexyAppBase.hpp"
#include "TriVertex.hpp"
#include <ImageLib.hpp>

using namespace Sexy;

namespace {

// Largest pixel count a software buffer may hold
constexpr int64_t MAX_IMAGE_PIXELS = 100000000;

bool IsValidImageSize(int theWidth, int theHeight) {
  return theWidth >= 0 && theHeight >= 0 && static_cast<int64_t>(theWidth) * theHeight <= MAX_IMAGE_PIXELS;
}

// The pixels are followed by a value that shows if something wrote too much.
void CopyBits(std::vector<uint32_t> &theBits, const uint32_t *theSource, size_t thePixelCount) {
  theBits.reserve(thePixelCount + 1);
  theBits.assign(theSource, theSource + thePixelCount);
  theBits.push_back(MEMORYCHECK_ID);
}

} // namespace

Image::Image() : Image(gSexyAppBase) {
}

Image::Image(SexyAppBase *theApp) : mApp(theApp) {
  mApp->AddImage(this);
}

Image::Image(const Image &theImage)
    : mWidth(theImage.mWidth), mHeight(theImage.mHeight), mNumRows(theImage.mNumRows), mNumCols(theImage.mNumCols), mBitsChangedCount(theImage.mBitsChangedCount), mGPUFlags(theImage.mGPUFlags), mHasTrans(theImage.mHasTrans), mHasAlpha(theImage.mHasAlpha), mBitsChanged(theImage.mBitsChanged), mApp(theImage.mApp) {
  if (theImage.mAnimInfo != nullptr) {
    mAnimInfo = std::make_unique<AnimInfo>(*theImage.mAnimInfo);
  }

  const size_t aPixelCount = IsValidImageSize(mWidth, mHeight) ? static_cast<size_t>(mWidth) * static_cast<size_t>(mHeight) : 0;
  if (const uint32_t *aBits = theImage.GetBits(); aBits != nullptr && aPixelCount > 0) {
    CopyBits(mBits, aBits, aPixelCount);
  }

  mApp->AddImage(this);
}

Image::~Image() {
  mApp->RemoveImage(this);
  DeleteRenderTarget();
}

int Image::GetWidth() const {
  return mWidth;
}

int Image::GetHeight() const {
  return mHeight;
}

int Image::GetCelHeight() const {
  return mNumRows > 0 ? mHeight / mNumRows : mHeight;
}

int Image::GetCelWidth() const {
  return mNumCols > 0 ? mWidth / mNumCols : mWidth;
}

Rect Image::GetCelRect(int theCel) const {
  int const h = GetCelHeight();
  int const w = GetCelWidth();
  int const aNumCols = std::max(mNumCols, 1);
  int const x = (theCel % aNumCols) * w;
  int const y = (theCel / aNumCols) * h;

  return {x, y, w, h};
}

Rect Image::GetCelRect(int theCol, int theRow) const {
  int const h = GetCelHeight();
  int const w = GetCelWidth();
  int const x = theCol * w;
  int const y = theRow * h;

  return {x, y, w, h};
}

void AnimInfo::SetPerFrameDelay(int theFrame, int theTime) {
  if (theFrame < 0) {
    return;
  }
  if (static_cast<int>(mPerFrameDelay.size()) <= theFrame) {
    mPerFrameDelay.resize(theFrame + 1);
  }

  mPerFrameDelay[theFrame] = theTime;
}

void AnimInfo::Compute(int theNumCels, int theBeginFrameTime, int theEndFrameTime) {
  int i = 0;

  mNumCels = theNumCels;
  if (mNumCels <= 0) {
    mNumCels = 1;
  }

  if (mFrameDelay <= 0) {
    mFrameDelay = 1;
  }

  if (mAnimType == AnimType::ANIM_TYPE_PING_PONG && mNumCels > 1) {
    mFrameMap.resize(theNumCels * 2 - 2);
    int aIndex = 0;
    for (i = 0; i < theNumCels; i++) {
      mFrameMap[aIndex++] = i;
    }
    for (i = theNumCels - 2; i >= 1; i--) {
      mFrameMap[aIndex++] = i;
    }
  }

  if (!mFrameMap.empty()) {
    mNumCels = static_cast<int>(mFrameMap.size());
  }

  if (theBeginFrameTime > 0) {
    SetPerFrameDelay(0, theBeginFrameTime);
  }

  if (theEndFrameTime > 0) {
    SetPerFrameDelay(mNumCels - 1, theEndFrameTime);
  }

  if (!mPerFrameDelay.empty()) {
    mTotalAnimTime = 0;
    mPerFrameDelay.resize(mNumCels);

    for (i = 0; i < mNumCels; i++) {
      if (mPerFrameDelay[i] <= 0) {
        mPerFrameDelay[i] = mFrameDelay;
      }

      mTotalAnimTime += mPerFrameDelay[i];
    }
  } else {
    mTotalAnimTime = mFrameDelay * mNumCels;
  }

  if (!mFrameMap.empty()) {
    mFrameMap.resize(mNumCels);

    // Frame map entries are cel indices and must stay inside the image strip
    const int aMaxCel = std::max(theNumCels, 1) - 1;
    for (int &aCel : mFrameMap) {
      aCel = std::clamp(aCel, 0, aMaxCel);
    }
  }
}

int AnimInfo::GetPerFrameCel(int theTime) {
  const int aCount = std::min(mNumCels, static_cast<int>(mPerFrameDelay.size()));
  for (int i = 0; i < aCount; i++) {
    theTime -= mPerFrameDelay[i];
    if (theTime < 0) {
      return i;
    }
  }

  return std::max(0, aCount - 1);
}

int AnimInfo::GetCel(int theTime) {
  if (mTotalAnimTime <= 0 || mNumCels <= 0) {
    return mFrameMap.empty() ? 0 : mFrameMap[0];
  }
  theTime = std::max(theTime, 0);

  if (mAnimType == AnimType::ANIM_TYPE_ONCE && theTime >= mTotalAnimTime) {
    if (!mFrameMap.empty()) {
      return mFrameMap[mFrameMap.size() - 1];
    }
    return mNumCels - 1;
  }

  theTime = theTime % mTotalAnimTime;

  int aFrame = 0;
  if (!mPerFrameDelay.empty()) {
    aFrame = GetPerFrameCel(theTime);
  } else {
    aFrame = (theTime / std::max(mFrameDelay, 1)) % mNumCels;
  }

  if (mFrameMap.empty()) {
    return aFrame;
  }
  if (aFrame < 0 || aFrame >= static_cast<int>(mFrameMap.size())) {
    return 0;
  }
  return mFrameMap[aFrame];
}

int Image::GetAnimCel(int theTime) const {
  if (mAnimInfo == nullptr) {
    return 0;
  }
  return mAnimInfo->GetCel(theTime);
}

Rect Image::GetAnimCelRect(int theTime) const {
  int const aCel = GetAnimCel(theTime);
  int const aCelWidth = GetCelWidth();
  int const aCelHeight = GetCelHeight();
  if (mNumCols > 1) {
    return {aCel * aCelWidth, 0, aCelWidth, mHeight};
  }
  return {0, aCel * aCelHeight, mWidth, aCelHeight};
}

void Image::CopyAttributes(Image *theFrom) {
  mNumCols = theFrom->mNumCols;
  mNumRows = theFrom->mNumRows;
  mAnimInfo.reset();
  if (theFrom->mAnimInfo != nullptr) {
    mAnimInfo = std::make_unique<AnimInfo>(*theFrom->mAnimInfo);
  }
}

void Image::BitsChanged() {
  mBitsChanged = true;
  mBitsChangedCount++;

  // Verify secret value at end to protect against overwrite
  if (!mBits.empty()) {
    DebugAssert([&] { return mBits[mWidth * mHeight] == MEMORYCHECK_ID; });
  }

  DeleteRenderTarget();
}

void Image::CommitBits() {
  if (!mBitsChanged) {
    return;
  }
  mBitsChanged = false;

  mHasTrans = mBits.empty();
  mHasAlpha = false;
  if (mBits.empty()) {
    return;
  }

  for (int i = 0; i < mWidth * mHeight; i++) {
    const uint32_t anAlpha = mBits[i] >> 24u;
    if (anAlpha == 0) {
      mHasTrans = true;
    } else if (anAlpha != 255) {
      mHasAlpha = true;
    }
  }
}

void Image::SetBits(uint32_t *theBits, int theWidth, int theHeight, bool theCommitBits) {
  if (theBits == nullptr || theBits == mBits.data() || !IsValidImageSize(theWidth, theHeight)) {
    return;
  }

  CopyBits(mBits, theBits, static_cast<size_t>(theWidth) * static_cast<size_t>(theHeight));
  mWidth = theWidth;
  mHeight = theHeight;

  BitsChanged();
  if (theCommitBits) {
    CommitBits();
  }
}

void Image::Create(int theWidth, int theHeight) {
  mBits = std::vector<uint32_t>{};

  if (!IsValidImageSize(theWidth, theHeight)) {
    theWidth = theHeight = 0;
  }

  mWidth = theWidth;
  mHeight = theHeight;

  // All zeros --> trans + alpha
  mHasTrans = true;
  mHasAlpha = true;

  BitsChanged();
}

uint32_t *Image::GetBits() {
  if (std::as_const(*this).GetBits() == nullptr) {
    return nullptr;
  }
  return mBits.data();
}

const uint32_t *Image::GetBits() const {
  if (mBits.empty()) {
    if (!IsValidImageSize(mWidth, mHeight)) {
      return nullptr;
    }

    const size_t aPixelCount = static_cast<size_t>(mWidth) * mHeight;
    mBits.resize(aPixelCount + 1);
    mBits.back() = MEMORYCHECK_ID;
    ReadBits();
  }

  return mBits.data();
}

void Image::ReadBits() const {
  const size_t aSize = static_cast<size_t>(mWidth) * mHeight * sizeof(uint32_t);
  if (mFBO != 0) {
    glBindFramebuffer(GL_FRAMEBUFFER, mFBO);
    glReadBuffer(GL_COLOR_ATTACHMENT0);
    glReadPixels(0, 0, mWidth, mHeight, GL_BGRA, GL_UNSIGNED_BYTE, mBits.data());
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    return;
  }
  if (IsAsInFile()) {
    const std::unique_ptr<ImageLib::Image> aFileImage = ImageLib::GetImage(mFilePath, true);
    if (aFileImage != nullptr && aFileImage->GetWidth() == mWidth && aFileImage->GetHeight() == mHeight) {
      memcpy(mBits.data(), aFileImage->GetBits(), aSize);
      return;
    }
  }
}

bool Image::IsAsInFile() const {
  return mBitsChangedCount == mFileBitsChangedCount;
}

void Image::ReleaseBits() {
  // Small images are needed again more often than they are worth it.
  constexpr int MIN_PIXELS = 128 * 128;
  if (mBits.empty() || !IsAsInFile() || mWidth * mHeight < MIN_PIXELS) {
    return;
  }
  CommitBits();
  mBits = std::vector<uint32_t>{};
}

void Image::CopyPixels(Image &theSource, int theX, int theY) {
  const uint32_t *aSourceBits = theSource.GetBits();
  uint32_t *aBits = GetBits();
  if (aSourceBits == nullptr || aBits == nullptr) {
    return;
  }

  const int aFirstX = std::max(0, -theX);
  const int aLastX = std::min(theSource.mWidth, mWidth - theX);
  const int aFirstY = std::max(0, -theY);
  const int aLastY = std::min(theSource.mHeight, mHeight - theY);
  for (int y = aFirstY; y < aLastY; y++) {
    for (int x = aFirstX; x < aLastX; x++) {
      const uint32_t aPixel = aSourceBits[y * theSource.mWidth + x];
      if (aPixel >> 24u != 0) {
        aBits[(theY + y) * mWidth + theX + x] = aPixel;
      }
    }
  }

  BitsChanged();
}

TextureHandle Image::GetTexture() {
  mApp->mRenderer->CreateImageTexture(this);
  return mGPUData->mTexID;
}

void Image::MakeRenderTarget() {
  if (mFBO != 0) {
    return;
  }

  mApp->mRenderer->AddImage(this);
  glGenTextures(1, &mTexID);
  glBindTexture(GL_TEXTURE_2D, mTexID);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, mWidth, mHeight, 0, GL_BGRA, GL_UNSIGNED_BYTE, GetBits());
  glBindTexture(GL_TEXTURE_2D, 0);
  Renderer::gGLTextureCount++;

  glGenFramebuffers(1, &mFBO);
  glBindFramebuffer(GL_FRAMEBUFFER, mFBO);
  glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, mTexID, 0);
  if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
    std::print("[SexyAppFramework] - OpenGL Framebuffer setup failed: {}\n", glCheckFramebufferStatus(GL_FRAMEBUFFER));
  }
  glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

void Image::DeleteRenderTarget() {
  if (mFBO == 0) {
    return;
  }

  glDeleteFramebuffers(1, &mFBO);
  glDeleteTextures(1, &mTexID);
  mFBO = 0;
  mTexID = 0;
  Renderer::gGLTextureCount--;
}

void Image::FillRect(const Rect &theRect, const Color &theColor, int theDrawMode) {
  mApp->mRenderer->DrawOn(*this, [&] { mApp->mRenderer->FillRect(theRect, theColor, theDrawMode); });
}

void Image::DrawRect(const Rect &theRect, const Color &theColor, int theDrawMode) {
  FillRect(Rect(theRect.mX, theRect.mY, theRect.mWidth + 1, 1), theColor, theDrawMode);
  FillRect(Rect(theRect.mX, theRect.mY + theRect.mHeight, theRect.mWidth + 1, 1), theColor, theDrawMode);
  FillRect(Rect(theRect.mX, theRect.mY + 1, 1, theRect.mHeight - 1), theColor, theDrawMode);
  FillRect(Rect(theRect.mX + theRect.mWidth, theRect.mY + 1, 1, theRect.mHeight - 1), theColor, theDrawMode);
}

void Image::DrawLine(double theStartX, double theStartY, double theEndX, double theEndY, const Color &theColor, int theDrawMode) {
  mApp->mRenderer->DrawOn(*this, [&] { mApp->mRenderer->DrawLine(theStartX, theStartY, theEndX, theEndY, theColor, theDrawMode); });
}

void Image::Blt(Image *theImage, int theX, int theY, const Rect &theSrcRect, const Color &theColor, int theDrawMode) {
  mApp->mRenderer->DrawOn(*this, [&] { mApp->mRenderer->Blt(theImage, theX, theY, theSrcRect, theColor, theDrawMode); });
}

void Image::BltF(Image *theImage,
                 float theX,
                 float theY,
                 const Rect &theSrcRect,
                 const Rect &theClipRect,
                 const Color &theColor,
                 int theDrawMode) {
  const FRect aClipRect(theClipRect.mX, theClipRect.mY, theClipRect.mWidth, theClipRect.mHeight);
  FRect aDestRect(theX, theY, theSrcRect.mWidth, theSrcRect.mHeight);
  const FRect anIntersect = aDestRect.Intersection(aClipRect);
  if (anIntersect.mWidth == 0 || anIntersect.mHeight == 0) {
    return;
  }

  mApp->mRenderer->DrawOn(*this, [&] {
    if (anIntersect.mWidth != aDestRect.mWidth || anIntersect.mHeight != aDestRect.mHeight) {
      mApp->mRenderer->BltClipF(theImage, theX, theY, theSrcRect, theClipRect, theColor, theDrawMode);
    } else {
      mApp->mRenderer->Blt(theImage, theX, theY, theSrcRect, theColor, theDrawMode);
    }
  });
}

void Image::BltRotated(Image *theImage,
                       float theX,
                       float theY,
                       const Rect &theSrcRect,
                       const Rect &theClipRect,
                       const Color &theColor,
                       int theDrawMode,
                       double theRot,
                       float theRotCenterX,
                       float theRotCenterY) {
  mApp->mRenderer->DrawOn(*this, [&] {
    mApp->mRenderer->BltRotated(theImage, theX, theY, theClipRect, theColor, theDrawMode, theRot, theRotCenterX, theRotCenterY, theSrcRect);
  });
}

void Image::StretchBlt(Image *theImage,
                       const Rect &theDestRect,
                       const Rect &theSrcRect,
                       const Rect &theClipRect,
                       const Color &theColor,
                       int theDrawMode) {
  mApp->mRenderer->DrawOn(*this, [&] {
    mApp->mRenderer->StretchBlt(theImage, theDestRect, theSrcRect, theClipRect, theColor, theDrawMode);
  });
}

void Image::BltMatrix(Image *theImage,
                      float x,
                      float y,
                      const glm::mat3 &theMatrix,
                      const Rect &theClipRect,
                      const Color &theColor,
                      int theDrawMode,
                      const Rect &theSrcRect) {
  mApp->mRenderer->DrawOn(*this, [&] {
    mApp->mRenderer->BltTransformed(theImage, theClipRect, theColor, theDrawMode, theSrcRect, theMatrix, x, y, true);
  });
}

void Image::BltQuad(Image *theImage,
                    std::span<const glm::vec2, 4> theCorners,
                    const Rect &theSrcRect,
                    const Color &theColor,
                    int theDrawMode) {
  mApp->mRenderer->DrawOn(*this, [&] { mApp->mRenderer->BltQuad(theImage, theCorners, theSrcRect, theColor, theDrawMode); });
}

void Image::BltTrianglesTex(Image *theTexture,
                            std::span<const TriVertexTriangle> theTriangles,
                            const Rect & /*theClipRect*/,
                            const Color &theColor,
                            int theDrawMode,
                            float tx,
                            float ty) {
  mApp->mRenderer->DrawOn(*this, [&] {
    mApp->mRenderer->DrawTrianglesTex(theTriangles, theColor, theDrawMode, theTexture, tx, ty);
  });
}

void Image::BltMirror(
    Image *theImage, int theX, int theY, const Rect &theSrcRect, const Color &theColor, int theDrawMode) {
  mApp->mRenderer->DrawOn(*this, [&] { mApp->mRenderer->BltMirror(theImage, theX, theY, theSrcRect, theColor, theDrawMode); });
}

void Image::StretchBltMirror(Image *theImage,
                             const Rect &theDestRect,
                             const Rect &theSrcRect,
                             const Rect &theClipRect,
                             const Color &theColor,
                             int theDrawMode) {
  mApp->mRenderer->DrawOn(*this, [&] {
    mApp->mRenderer->StretchBlt(theImage, theDestRect, theSrcRect, theClipRect, theColor, theDrawMode, true);
  });
}

void Image::BltRawTexture(TextureHandle theTexture,
                          int theTexWidth,
                          int theTexHeight,
                          const Rect &theDestRect,
                          const Rect &theSrcRect,
                          const Rect &theClipRect,
                          const Color &theColor,
                          int theDrawMode) {
  mApp->mRenderer->DrawOn(*this, [&] {
    mApp->mRenderer->BltRawTexture(theTexture, theTexWidth, theTexHeight, theDestRect, theSrcRect, theClipRect, theColor, theDrawMode);
  });
}
