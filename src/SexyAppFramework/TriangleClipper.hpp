#pragma once

#include <array>
#include <cstddef>
#include <span>

#include "TriVertex.hpp"

namespace Sexy {

// Clips triangles to a rectangle.
class TriangleClipper {
public:
  // Returns the vertices of the clipped shape, which is convex. They stay valid until the next call.
  std::span<TriVertex> Clip(std::span<const TriVertex, 3> theTriangle, float theLeft, float theRight, float theTop, float theBottom);

private:
  // Each side of the rectangle adds at most one vertex to the triangle.
  static constexpr size_t MAX_VERTICES = 3 + 4;

  class Shape {
  public:
    std::array<TriVertex, MAX_VERTICES> mVertices;
    size_t mCount = 0;

    void Add(const TriVertex &theVertex) {
      if (mCount < MAX_VERTICES) {
        mVertices[mCount++] = theVertex;
      }
    }
  };

  template <float TriVertex::*COORD, typename IsOutside>
  static void ClipEdge(const Shape &theSource, Shape &theDest, float theEdge, IsOutside theIsOutside);

  Shape mShape;
};

} // namespace Sexy
