#pragma once

#include <array>
#include <cstdint>
namespace Sexy {

///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
class TriVertex {
public:
  float x{}, y{}, u{}, v{};
  uint32_t mColor = 0; // ARGB (0 = use color specified in function call)

  TriVertex() = default;
  TriVertex(float theX, float theY) : x(theX), y(theY) {
  }
  TriVertex(float theX, float theY, float theU, float theV) : x(theX), y(theY), u(theU), v(theV) {
  }
  TriVertex(float theX, float theY, float theU, float theV, uint32_t theColor)
      : x(theX), y(theY), u(theU), v(theV), mColor(theColor) {
  }
};

using TriVertexTriangle = std::array<TriVertex, 3>;

} // namespace Sexy
