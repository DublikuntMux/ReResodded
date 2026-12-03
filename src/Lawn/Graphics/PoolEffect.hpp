#pragma once

#include <span>

#include "SexyAppFramework/TriVertex.hpp"

namespace Sexy {
class Graphics;
class Shader;
}; // namespace Sexy

class LawnApp;
class PoolEffect {
public:
  LawnApp *mApp = nullptr;
  int mPoolCounter = 0;

  void PoolEffectInitialize(LawnApp *theApp);
  void PoolEffectDraw(Sexy::Graphics *g, bool theIsNight);
  void PoolEffectUpdate();

private:
  Sexy::Shader *mCausticShader = nullptr;

  void DrawCaustics(Sexy::Graphics *g, std::span<const Sexy::TriVertexTriangle> theTriangles);
};
