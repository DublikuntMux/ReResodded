#include "Graphics/PoolEffect.hpp"

#include <array>
#include <cmath>
#include <numbers>
#include <span>

#include "Common/Resources.hpp"
#include "LawnApp.hpp"
#include "SexyAppFramework/EnumUtils.hpp"
#include "SexyAppFramework/Graphics.hpp"
#include "SexyAppFramework/Image.hpp"
#include "SexyAppFramework/Rect.hpp"
#include "SexyAppFramework/Renderer.hpp"
#include "SexyAppFramework/Shader.hpp"
#include "SexyAppFramework/TriVertex.hpp"
#include "TodLib/TodDebug.hpp"

using namespace Sexy;

void PoolEffect::PoolEffectInitialize(LawnApp *theApp) {
  TodHesitationBracket const aHesitation("PoolEffectInitialize");

  mApp = theApp;
  mPoolCounter = 0;
}

namespace {
// The caustics are 128 x 64 pixels, each of them made from two layers of a gray image that move over each other.
constexpr const char *CAUSTIC_SHADER = R"glsl(
#version 330 core

in vec2 vTexCoord;
in vec4 vColor;

uniform sampler2D uTexture;
uniform vec4 uLayerOffsets; // in pixels of the gray image: u and v of the first layer, u of the second one

out vec4 FragColor;

const vec2 CAUSTIC_SIZE = vec2(128.0, 64.0);
const float GRAY_SIZE = 256.0;
const float ROUNDING = 1.0; // what is lost when the layers are calculated with integers

float GetGray(vec2 thePixel) {
	return textureLod(uTexture, (thePixel + 0.5) / GRAY_SIZE, 0.0).b * 255.0;
}

float GetAlpha(vec2 thePixel) {
	vec2 aPixel = mod(thePixel, CAUSTIC_SIZE) * 2.0;
	float aGray1 = GetGray(vec2(aPixel.x - uLayerOffsets.x, GRAY_SIZE * 2.0 - aPixel.y + uLayerOffsets.y));
	float aGray2 = GetGray(vec2(aPixel.x + uLayerOffsets.z, aPixel.y));
	float aGray = floor((aGray1 + aGray2) / 2.0 - ROUNDING);
	float anAlpha = aGray >= 160.0 ? 255.0 - 2.0 * (aGray - 160.0) : aGray >= 128.0 ? 5.0 * (aGray - 128.0) : 0.0;
	return floor(anAlpha / 3.0) / 255.0;
}

void main() {
	vec2 aPixel = vTexCoord * CAUSTIC_SIZE - 0.5;
	vec2 aFirst = floor(aPixel);
	vec2 aWeight = aPixel - aFirst;
	float anAlpha = mix(mix(GetAlpha(aFirst), GetAlpha(aFirst + vec2(1.0, 0.0)), aWeight.x),
	                    mix(GetAlpha(aFirst + vec2(0.0, 1.0)), GetAlpha(aFirst + vec2(1.0, 1.0)), aWeight.x), aWeight.y);
	FragColor = vec4(vColor.rgb, vColor.a * anAlpha);
}
)glsl";
} // namespace

void PoolEffect::DrawCaustics(Graphics *g, std::span<const TriVertexTriangle> theTriangles) {
  Renderer &aRenderer = *mApp->mRenderer;
  if (mCausticShader == nullptr) {
    mCausticShader = aRenderer.CreateShader(Renderer::DEFAULT_VERTEX_SHADER, CAUSTIC_SHADER);
  }
  if (mCausticShader == nullptr) {
    return;
  }

  // The layers repeat after 256 pixels
  constexpr int PERIOD = 256;
  const auto aGetOffset = [](int theTicks, int theTicksPerPixel) {
    return static_cast<float>(theTicks % (PERIOD * theTicksPerPixel)) / static_cast<float>(theTicksPerPixel);
  };
  mCausticShader->Use();
  mCausticShader->SetUniform("uLayerOffsets", aGetOffset(mPoolCounter + 1, 6), aGetOffset(mPoolCounter, 8), aGetOffset(mPoolCounter, 10), 0.0f);

  aRenderer.mCurrentShader = mCausticShader;
  aRenderer.mCurrentUVWrapMode = TextureUVWrapMode::UV_WRAP;
  g->DrawTrianglesTex(IMAGE_POOL_CAUSTIC_EFFECT, theTriangles);
  aRenderer.mCurrentUVWrapMode = TextureUVWrapMode::UV_CLAMP;
  aRenderer.mCurrentShader = nullptr;
}

namespace {

constexpr int POOL_COLUMNS = 15;
constexpr int POOL_ROWS = 5;

enum class PoolLayer {
  POOL_LAYER_BASE,
  POOL_LAYER_SHADING,
  POOL_LAYER_CAUSTIC,
  NUM_POOL_LAYERS,
};

// How far the waves push the texture of every layer (U depends only on y; V depends only on x)
struct PoolWaves {
  EnumArray<std::array<float, POOL_ROWS + 1>, PoolLayer::NUM_POOL_LAYERS> mOffsetU{};
  EnumArray<std::array<float, POOL_COLUMNS + 1>, PoolLayer::NUM_POOL_LAYERS> mOffsetV{};
};

// The same for every corner of the grid, as [layer][x][y][u, v]
using PoolOffsets = EnumArray<std::array<std::array<std::array<float, 2>, POOL_ROWS + 1>, POOL_COLUMNS + 1>, PoolLayer::NUM_POOL_LAYERS>;

PoolWaves ComputeWaves(int thePoolCounter) {
  const float aPoolPhase = thePoolCounter * (2.0f * std::numbers::pi_v<float>);
  const float aWaveTime1 = aPoolPhase / 800.0f;
  const float aWaveTime2 = aPoolPhase / 150.0f;
  const float aWaveTime3 = aPoolPhase / 900.0f;
  const float aWaveTime4 = aWaveTime1;
  const float aWaveTime5 = aPoolPhase / 110.0f;

  PoolWaves aWaves;
  for (int y = 1; y < 5; y++) {
    const float aYPhase = y * (3.0f * 2.0f * std::numbers::pi_v<float> / 5.0f);
    aWaves.mOffsetU[0][y] = sinf(aYPhase + aWaveTime2) * 0.002f + sinf(aYPhase + aWaveTime1) * 0.005f;
    aWaves.mOffsetU[1][y] = sinf(aYPhase * 0.2f + aWaveTime2) * 0.015f + sinf(aYPhase * 0.2f + aWaveTime1) * 0.012f;
    aWaves.mOffsetU[2][y] = sinf(aYPhase + aWaveTime1 * 1.5f) * 0.004f + sinf(aYPhase + aWaveTime2 * 1.5f) * 0.005f;
  }

  for (int x = 1; x < 15; x++) {
    const float aXPhase = x * (3.0f * 2.0f * std::numbers::pi_v<float> / 15.0f);
    aWaves.mOffsetV[0][x] = sinf(aXPhase + aWaveTime5) * 0.01f + sinf(aXPhase + aWaveTime3) * 0.015f +
                            sinf(aXPhase + aWaveTime4) * 0.005f;
    aWaves.mOffsetV[1][x] = sinf(aXPhase * 0.2f + aWaveTime5) * 0.005f + sinf(aXPhase * 0.2f + aWaveTime3) * 0.015f +
                            sinf(aXPhase * 0.2f + aWaveTime4) * 0.02f;
    aWaves.mOffsetV[2][x] = sinf(aXPhase * 4.0f + aWaveTime5 * 2.5f) * 0.005f +
                            sinf(aXPhase * 2.0f + aWaveTime3 * 2.5f) * 0.04f +
                            sinf(aXPhase * 3.0f + aWaveTime4 * 2.5f) * 0.02f;
  }
  return aWaves;
}

PoolOffsets ComputeOffsets(const PoolWaves &theWaves) {
  PoolOffsets aOffsetArray;
  for (int x = 0; x <= 15; x++) {
    const float aBaseU = x / 15.0f;
    const bool aInteriorX = (x != 0 && x != 15);
    for (int y = 0; y <= 5; y++) {
      const float aBaseV = y / 5.0f;
      if (aInteriorX && y != 0 && y != 5) {
        aOffsetArray[0][x][y][0] = theWaves.mOffsetU[0][y];
        aOffsetArray[0][x][y][1] = theWaves.mOffsetV[0][x];
        aOffsetArray[1][x][y][0] = theWaves.mOffsetU[1][y];
        aOffsetArray[1][x][y][1] = theWaves.mOffsetV[1][x];
        aOffsetArray[2][x][y][0] = aBaseU + theWaves.mOffsetU[2][y];
        aOffsetArray[2][x][y][1] = aBaseV + theWaves.mOffsetV[2][x];
      } else {
        aOffsetArray[0][x][y][0] = 0.0f;
        aOffsetArray[0][x][y][1] = 0.0f;
        aOffsetArray[1][x][y][0] = 0.0f;
        aOffsetArray[1][x][y][1] = 0.0f;
        aOffsetArray[2][x][y][0] = aBaseU;
        aOffsetArray[2][x][y][1] = aBaseV;
      }
    }
  }
  return aOffsetArray;
}

void SetUpWaterVertex(TriVertex &theVertex, const PoolOffsets &theOffsets, PoolLayer theLayer, int theX, int theY, const Rect &theClipRect) {
  const float aGridSquareX = IMAGE_POOL->GetWidth() / 15.0f;
  const float aGridSquareY = IMAGE_POOL->GetHeight() / 5.0f;

  theVertex.mColor = 0xFFFFFFFFUL;
  theVertex.x = theX * aGridSquareX + 35.0f;
  theVertex.y = theY * aGridSquareY + 279.0f;
  theVertex.u = theOffsets[theLayer][theX][theY][0] + theX / 15.0f;
  theVertex.v = theOffsets[theLayer][theX][theY][1] + theY / 5.0f;
  if (!theClipRect.Contains(static_cast<int>(theVertex.x), static_cast<int>(theVertex.y))) {
    theVertex.mColor = 0x00FFFFFFUL;
  }
}

void SetUpCausticVertex(TriVertex &theVertex, const PoolOffsets &theOffsets, int theX, int theY, bool theIsNight, const Rect &theClipRect) {
  theVertex.x = (704.0f / 15.0f) * theX + 45.0f;
  theVertex.y = 30.0f * theY + 288.0f;
  theVertex.u = theOffsets[PoolLayer::POOL_LAYER_CAUSTIC][theX][theY][0] + theX / 15.0f;
  theVertex.v = theOffsets[PoolLayer::POOL_LAYER_CAUSTIC][theX][theY][1] + theY / 5.0f;

  if (!theClipRect.Contains(static_cast<int>(theVertex.x), static_cast<int>(theVertex.y))) {
    theVertex.mColor = 0x00FFFFFFUL;
  } else if (theX == 0 || theX == 15 || theY == 0) {
    theVertex.mColor = 0x20FFFFFFUL;
  } else if (theIsNight) {
    theVertex.mColor = 0x30FFFFFFUL;
  } else {
    theVertex.mColor = theX <= 7 ? 0xC0FFFFFFUL : 0x80FFFFFFUL;
  }
}

} // namespace

void PoolEffect::PoolEffectDraw(Sexy::Graphics *g, bool theIsNight) {
  const PoolOffsets aOffsets = ComputeOffsets(ComputeWaves(mPoolCounter));

  constexpr std::array<int, 6> INDEX_OFFSET_X = {0, 0, 1, 0, 1, 1};
  constexpr std::array<int, 6> INDEX_OFFSET_Y = {0, 1, 1, 0, 1, 0};
  EnumArray<std::array<std::array<TriVertex, 3>, POOL_COLUMNS * POOL_ROWS * 2>, PoolLayer::NUM_POOL_LAYERS> aVertArray;

  for (int x = 0; x < POOL_COLUMNS; x++) {
    for (int y = 0; y < POOL_ROWS; y++) {
      for (const PoolLayer aLayer : {PoolLayer::POOL_LAYER_BASE, PoolLayer::POOL_LAYER_SHADING, PoolLayer::POOL_LAYER_CAUSTIC}) {
        const int aFirstTriangle = (x * POOL_ROWS + y) * 2;
        for (int aVertIndex = 0; aVertIndex < 6; aVertIndex++) {
          TriVertex &aVert = aVertArray[aLayer][aFirstTriangle + aVertIndex / 3][aVertIndex % 3];
          int const aIndexX = x + INDEX_OFFSET_X[aVertIndex];
          int const aIndexY = y + INDEX_OFFSET_Y[aVertIndex];
          if (aLayer == PoolLayer::POOL_LAYER_CAUSTIC) {
            SetUpCausticVertex(aVert, aOffsets, aIndexX, aIndexY, theIsNight, g->mClipRect);
          } else {
            SetUpWaterVertex(aVert, aOffsets, aLayer, aIndexX, aIndexY, g->mClipRect);
          }
        }
      }
    }
  }

  if (theIsNight) {
    g->DrawTrianglesTex(IMAGE_POOL_BASE_NIGHT, aVertArray[PoolLayer::POOL_LAYER_BASE]);
    g->DrawTrianglesTex(IMAGE_POOL_SHADING_NIGHT, aVertArray[PoolLayer::POOL_LAYER_SHADING]);
  } else {
    g->DrawTrianglesTex(IMAGE_POOL_BASE, aVertArray[PoolLayer::POOL_LAYER_BASE]);
    g->DrawTrianglesTex(IMAGE_POOL_SHADING, aVertArray[PoolLayer::POOL_LAYER_SHADING]);
  }

  DrawCaustics(g, aVertArray[PoolLayer::POOL_LAYER_CAUSTIC]);
}

void PoolEffect::PoolEffectUpdate() {
  ++mPoolCounter;
}
