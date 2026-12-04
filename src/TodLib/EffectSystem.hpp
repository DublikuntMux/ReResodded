#pragma once

#include <array>
#include <memory>

#include <glm/fwd.hpp>

#include "SexyAppFramework/Color.hpp"
#include "SexyAppFramework/Graphics.hpp"
#include "SexyAppFramework/Image.hpp"
#include "SexyAppFramework/Rect.hpp"
#include "SexyAppFramework/TriVertex.hpp"

class SaveContext;

inline constexpr int MAX_TRIANGLES = 256;

class TodTriangleGroup {
public:
  Sexy::Image *mImage = nullptr;
  std::array<std::array<Sexy::TriVertex, 3>, MAX_TRIANGLES> mVertArray;
  int mTriangleCount = 0;
  int mDrawMode = Sexy::Graphics::DRAWMODE_NORMAL;

  void DrawGroup(Sexy::Graphics *g);
  void AddTriangle(Sexy::Graphics *g,
                   Sexy::Image *theImage,
                   const glm::mat3 &theMatrix,
                   const Sexy::Rect &theClipRect,
                   const Sexy::Color &theColor,
                   int theDrawMode,
                   const Sexy::Rect &theSrcRect);
};

class Reanimation;
class TodParticleHolder;
class TrailHolder;
class ReanimationHolder;
class AttachmentHolder;
class EffectSystem {
public:
  std::unique_ptr<TodParticleHolder> mParticleHolder;
  std::unique_ptr<TrailHolder> mTrailHolder;
  std::unique_ptr<ReanimationHolder> mReanimationHolder;
  std::unique_ptr<AttachmentHolder> mAttachmentHolder;

  EffectSystem();
  ~EffectSystem();

  void EffectSystemInitialize();
  void EffectSystemFreeAll() const;
  void ProcessDeleteQueue() const;
  void Update() const;

  void Sync(SaveContext &theContext) const;
};
extern EffectSystem *gEffectSystem;
