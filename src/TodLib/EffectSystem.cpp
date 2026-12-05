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

#include <glm/mat3x3.hpp>
#include <glm/vec2.hpp>

#include "SexyAppFramework/Color.hpp"
#include "SexyAppFramework/Image.hpp"
#include "SexyAppFramework/Rect.hpp"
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

// Returns whether all points are inside of the rectangle or on its border.
namespace {
bool ContainsAll(const Rect &theRect, std::span<const glm::vec2> thePoints) {
  return std::ranges::all_of(thePoints, [&](const glm::vec2 &thePoint) {
    return theRect.mX <= thePoint.x && theRect.mX + theRect.mWidth >= thePoint.x &&
           theRect.mY <= thePoint.y && theRect.mY + theRect.mHeight >= thePoint.y;
  });
}
} // namespace

void TodDrawQuad(Graphics *g,
                 Image *theImage,
                 const glm::mat3 &theMatrix,
                 const Rect &theClipRect,
                 const Color &theColor,
                 int theDrawMode,
                 const Rect &theSrcRect) {
  TOD_ASSERT(theImage != nullptr);
  if (theImage == nullptr) {
    return;
  }
  TOD_ASSERT(theSrcRect.mX >= 0 && theSrcRect.mWidth >= 0 && theSrcRect.mX + theSrcRect.mWidth <= theImage->mWidth);
  TOD_ASSERT(theSrcRect.mY >= 0 && theSrcRect.mHeight >= 0 && theSrcRect.mY + theSrcRect.mHeight <= theImage->mHeight);
  TodSandImageIfNeeded(theImage);

  float const aHalfW = theSrcRect.mWidth * 0.5f;
  float const aHalfH = theSrcRect.mHeight * 0.5f;
  float const aCenterX = theMatrix[2][0] - 0.5f;
  float const aCenterY = theMatrix[2][1] - 0.5f;
  float const aAxisXX = theMatrix[0][0] * aHalfW;
  float const aAxisXY = theMatrix[0][1] * aHalfW;
  float const aAxisYX = theMatrix[1][0] * aHalfH;
  float const aAxisYY = theMatrix[1][1] * aHalfH;
  // Top left, top right, bottom right and bottom left
  const std::array<glm::vec2, 4> aCorners = {{
      {aCenterX - aAxisXX - aAxisYX, aCenterY - aAxisXY - aAxisYY},
      {aCenterX + aAxisXX - aAxisYX, aCenterY + aAxisXY - aAxisYY},
      {aCenterX + aAxisXX + aAxisYX, aCenterY + aAxisXY + aAxisYY},
      {aCenterX - aAxisXX + aAxisYX, aCenterY - aAxisXY + aAxisYY},
  }};

  Image *aDest = g->mDestImage;
  if ((theClipRect.mX == 0 && theClipRect.mY == 0 && theClipRect.mWidth == aDest->mWidth &&
       theClipRect.mHeight == aDest->mHeight) ||
      ContainsAll(theClipRect, aCorners)) {
    aDest->BltQuad(theImage, aCorners, theSrcRect, theColor, theDrawMode);
    return;
  }

  float const aOneOverWidth = 1.0f / theImage->mWidth;
  float const aOneOverHeight = 1.0f / theImage->mHeight;
  float const aTexX1 = aOneOverWidth * theSrcRect.mX;
  float const aTexY1 = aOneOverHeight * theSrcRect.mY;
  float const aTexX2 = aOneOverWidth * (theSrcRect.mX + theSrcRect.mWidth);
  float const aTexY2 = aOneOverHeight * (theSrcRect.mY + theSrcRect.mHeight);
  uint32_t const aTexColor = theColor.ToInt();
  const TriVertex aTopLeft(aCorners[0].x, aCorners[0].y, aTexX1, aTexY1, aTexColor);
  const TriVertex aTopRight(aCorners[1].x, aCorners[1].y, aTexX2, aTexY1, aTexColor);
  const TriVertex aBottomRight(aCorners[2].x, aCorners[2].y, aTexX2, aTexY2, aTexColor);
  const TriVertex aBottomLeft(aCorners[3].x, aCorners[3].y, aTexX1, aTexY2, aTexColor);
  const std::array<TriVertexTriangle, 2> aTriangles = {
      {{aTopLeft, aBottomLeft, aTopRight}, {aTopRight, aBottomLeft, aBottomRight}},
  };

  // A clipped triangle is a convex shape of at most seven vertices, so five triangles
  std::array<TriVertexTriangle, 10> aClippedTriangles;
  size_t aClippedCount = 0;
  TriangleClipper aClipper;
  for (const TriVertexTriangle &aTriangle : aTriangles) {
    const std::span<TriVertex> aClipped = aClipper.Clip(aTriangle,
                                                        theClipRect.mX,
                                                        theClipRect.mX + theClipRect.mWidth,
                                                        theClipRect.mY,
                                                        theClipRect.mY + theClipRect.mHeight);
    for (size_t i = 1; i + 1 < aClipped.size(); i++) {
      aClippedTriangles[aClippedCount++] = {aClipped[0], aClipped[i], aClipped[i + 1]};
    }
  }
  aDest->BltTrianglesTex(theImage, std::span(aClippedTriangles).first(aClippedCount), theClipRect, Color::WHITE, theDrawMode, 0.0f, 0.0f);
}
