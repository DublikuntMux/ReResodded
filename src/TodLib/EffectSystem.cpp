#ifdef _MSC_VER
#pragma warning(disable : 4244 4305 4309)
#endif

#include "TodLib/EffectSystem.hpp"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <span>

#include "SexyAppFramework/Color.hpp"
#include "SexyAppFramework/Image.hpp"
#include "SexyAppFramework/Rect.hpp"
#include "SexyAppFramework/SexyVector.hpp"
#include "SexyAppFramework/TriVertex.hpp"
#include "SexyAppFramework/TriangleClipper.hpp"
#include "TodLib/Attachment.hpp"
#include "TodLib/DataArray.hpp"
#include "TodLib/Reanimator.hpp"
#include "TodLib/TodCommon.hpp"
#include "TodLib/TodDebug.hpp"
#include "TodLib/TodParticle.hpp"
#include "TodLib/Trail.hpp"

using namespace Sexy;

EffectSystem *gEffectSystem = nullptr;

EffectSystem::EffectSystem() = default;

EffectSystem::~EffectSystem() {
  // Effects refer to each other across holders, so empty every pool before any holder is destroyed.
  EffectSystemFreeAll();
  gEffectSystem = nullptr;
}

void EffectSystem::EffectSystemInitialize() {
  TOD_ASSERT(!gEffectSystem);
  TOD_ASSERT(!mParticleHolder && !mTrailHolder && !mReanimationHolder && !mAttachmentHolder);

  gEffectSystem = this;
  mParticleHolder = std::make_unique<TodParticleHolder>();
  mTrailHolder = std::make_unique<TrailHolder>();
  mReanimationHolder = std::make_unique<ReanimationHolder>();
  mAttachmentHolder = std::make_unique<AttachmentHolder>();

  mParticleHolder->InitializeHolder();
  mTrailHolder->InitializeHolder();
  mReanimationHolder->InitializeHolder();
  mAttachmentHolder->InitializeHolder();
}

void EffectSystem::EffectSystemFreeAll() const {
  if (mParticleHolder) {
    mParticleHolder->mParticleSystems.DataArrayFreeAll();
    mParticleHolder->mEmitters.DataArrayFreeAll();
    mParticleHolder->mParticles.DataArrayFreeAll();
  }

  if (mTrailHolder) {
    mTrailHolder->mTrails.DataArrayFreeAll();
  }
  if (mReanimationHolder) {
    mReanimationHolder->mReanimations.DataArrayFreeAll();
  }
  if (mAttachmentHolder) {
    mAttachmentHolder->mAttachments.DataArrayFreeAll();
  }
}

void EffectSystem::ProcessDeleteQueue() const {
  for (TodParticleSystem *aParticle : DataArrayObjects(mParticleHolder->mParticleSystems)) {
    if (aParticle->mDead) {
      mParticleHolder->mParticleSystems.DataArrayFree(aParticle);
    }
  }

  for (Trail *aTrail : DataArrayObjects(mTrailHolder->mTrails)) {
    if (aTrail->mDead) {
      mTrailHolder->mTrails.DataArrayFree(aTrail);
    }
  }

  for (Reanimation *aReanim : DataArrayObjects(mReanimationHolder->mReanimations)) {
    if (aReanim->mDead) {
      mReanimationHolder->mReanimations.DataArrayFree(aReanim);
    }
  }

  for (Attachment *aAttachment : DataArrayObjects(mAttachmentHolder->mAttachments)) {
    if (aAttachment->mDead) {
      mAttachmentHolder->mAttachments.DataArrayFree(aAttachment);
    }
  }
}

void EffectSystem::Update() const {
  for (TodParticleSystem *aParticle : DataArrayObjects(mParticleHolder->mParticleSystems)) {
    if (!aParticle->mIsAttachment) {
      aParticle->Update();
    }
  }

  for (Trail *aTrail : DataArrayObjects(mTrailHolder->mTrails)) {
    if (!aTrail->mIsAttachment) {
      aTrail->Update();
    }
  }

  for (Reanimation *aReanim : DataArrayObjects(mReanimationHolder->mReanimations)) {
    if (!aReanim->mIsAttachment) {
      aReanim->Update();
    }
  }
}

void TodTriangleGroup::DrawGroup(Graphics *g) {
  if (mImage && (mTriangleCount != 0)) {
    TodSandImageIfNeeded(mImage);

    g->mDestImage->BltTrianglesTex(
        mImage, std::span(mVertArray).first(mTriangleCount), g->mClipRect, Color::WHITE, mDrawMode, 0.0f, 0.0f);

    mTriangleCount = 0;
  }
}

// Returns whether all points are inside of the rectangle or on its border.
namespace {
bool ContainsAll(const Rect &theRect, std::span<const SexyVector2> thePoints) {
  return std::ranges::all_of(thePoints, [&](const SexyVector2 &thePoint) {
    return theRect.mX <= thePoint.x && theRect.mX + theRect.mWidth >= thePoint.x &&
           theRect.mY <= thePoint.y && theRect.mY + theRect.mHeight >= thePoint.y;
  });
}
} // namespace

void TodTriangleGroup::AddTriangle(Graphics *g,
                                   Image *theImage,
                                   const SexyMatrix3 &theMatrix,
                                   const Rect &theClipRect,
                                   const Color &theColor,
                                   int theDrawMode,
                                   const Rect &theSrcRect) {
  TOD_ASSERT(theImage != nullptr);
  if (theImage == nullptr) {
    return;
  }

  if (mTriangleCount > 0 && (mDrawMode != theDrawMode || mImage != theImage)) {
    DrawGroup(g);
  }
  mImage = theImage;
  mDrawMode = theDrawMode;

  float const aHalfW = theSrcRect.mWidth * 0.5f;
  float const aHalfH = theSrcRect.mHeight * 0.5f;
  float const aCenterX = theMatrix.m02 - 0.5f;
  float const aCenterY = theMatrix.m12 - 0.5f;
  float const aAxisXX = theMatrix.m00 * aHalfW;
  float const aAxisXY = theMatrix.m10 * aHalfW;
  float const aAxisYX = theMatrix.m01 * aHalfH;
  float const aAxisYY = theMatrix.m11 * aHalfH;

  const std::array<SexyVector2, 4> tp = {
      SexyVector2(aCenterX - aAxisXX - aAxisYX, aCenterY - aAxisXY - aAxisYY),
      SexyVector2(aCenterX - aAxisXX + aAxisYX, aCenterY - aAxisXY + aAxisYY),
      SexyVector2(aCenterX + aAxisXX - aAxisYX, aCenterY + aAxisXY - aAxisYY),
      SexyVector2(aCenterX + aAxisXX + aAxisYX, aCenterY + aAxisXY + aAxisYY),
  };

  TOD_ASSERT(theSrcRect.mX >= 0 && theSrcRect.mWidth >= 0 && theSrcRect.mX + theSrcRect.mWidth <= mImage->mWidth);
  TOD_ASSERT(theSrcRect.mY >= 0 && theSrcRect.mHeight >= 0 && theSrcRect.mY + theSrcRect.mHeight <= mImage->mHeight);

  float const aOneOverWidth = 1.0f / mImage->mWidth;
  float const aOneOverHeight = 1.0f / mImage->mHeight;
  float const aTexX1 = aOneOverWidth * theSrcRect.mX;
  float const aTexY1 = aOneOverHeight * theSrcRect.mY;
  float const aTexX2 = aOneOverWidth * (theSrcRect.mX + theSrcRect.mWidth);
  float const aTexY2 = aOneOverHeight * (theSrcRect.mY + theSrcRect.mHeight);
  uint32_t const aTexColor = theColor.ToInt();

  const TriVertex aTopLeft(tp[0].x, tp[0].y, aTexX1, aTexY1, aTexColor);
  const TriVertex aBottomLeft(tp[1].x, tp[1].y, aTexX1, aTexY2, aTexColor);
  const TriVertex aTopRight(tp[2].x, tp[2].y, aTexX2, aTexY1, aTexColor);
  const TriVertex aBottomRight(tp[3].x, tp[3].y, aTexX2, aTexY2, aTexColor);
  const std::array<TriVertexTriangle, 2> aTriangles = {
      {{aTopLeft, aBottomLeft, aTopRight}, {aTopRight, aBottomLeft, aBottomRight}},
  };

  const bool aClipsToScreen = theClipRect == Rect(0, 0, g->mDestImage->mWidth, g->mDestImage->mHeight);
  if (mTriangleCount + 2 <= MAX_TRIANGLES &&
      (aClipsToScreen || ContainsAll(theClipRect, tp))) {
    for (const TriVertexTriangle &aTriangle : aTriangles) {
      mVertArray[mTriangleCount++] = aTriangle;
    }
    if (mTriangleCount == MAX_TRIANGLES) {
      DrawGroup(g);
    }
    return;
  }

  TriangleClipper aClipper;
  for (const TriVertexTriangle &aTriangle : aTriangles) {
    const std::span<TriVertex> aClipped = aClipper.Clip(aTriangle,
                                                        theClipRect.mX,
                                                        theClipRect.mX + theClipRect.mWidth,
                                                        theClipRect.mY,
                                                        theClipRect.mY + theClipRect.mHeight);
    for (size_t i = 1; i + 1 < aClipped.size(); i++) {
      mVertArray[mTriangleCount] = {aClipped[0], aClipped[i], aClipped[i + 1]};
      if (++mTriangleCount == MAX_TRIANGLES) {
        DrawGroup(g);
      }
    }
  }
}
