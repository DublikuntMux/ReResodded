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

// Draws theSrcRect of theImage centered on the translation of theMatrix, which also scales, rotates and skews it.
// What is outside of theClipRect is cut off.
void TodDrawQuad(Sexy::Graphics *g,
                 Sexy::Image *theImage,
                 const glm::mat3 &theMatrix,
                 const Sexy::Rect &theClipRect,
                 const Sexy::Color &theColor,
                 int theDrawMode,
                 const Sexy::Rect &theSrcRect);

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
