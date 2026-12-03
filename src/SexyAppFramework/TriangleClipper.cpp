#include "TriangleClipper.hpp"

#include <cstddef>
#include <cstdint>
#include <functional>
#include <span>

#include "TriVertex.hpp"

using namespace Sexy;

namespace {

uint32_t InterpolateColor(uint32_t theInside, uint32_t theOutside, float theDelta) {
  uint32_t aColor = 0;
  for (const unsigned int aShift : {24u, 16u, 8u, 0u}) {
    const auto anInside = static_cast<int>((theInside >> aShift) & 0xFFu);
    const auto anOutside = static_cast<int>((theOutside >> aShift) & 0xFFu);
    aColor |= static_cast<uint32_t>(anOutside + (anInside - anOutside) * theDelta) << aShift;
  }
  return aColor;
}

TriVertex Interpolate(const TriVertex &theInside, const TriVertex &theOutside, float theDelta) {
  return {theOutside.x + (theInside.x - theOutside.x) * theDelta,
          theOutside.y + (theInside.y - theOutside.y) * theDelta,
          theOutside.u + (theInside.u - theOutside.u) * theDelta,
          theOutside.v + (theInside.v - theOutside.v) * theDelta,
          InterpolateColor(theInside.mColor, theOutside.mColor, theDelta)};
}

} // namespace

template <float TriVertex::*COORD, typename IsOutside>
void TriangleClipper::ClipEdge(const Shape &theSource, Shape &theDest, float theEdge, IsOutside theIsOutside) {
  theDest.mCount = 0;
  for (size_t i = 0; i < theSource.mCount; i++) {
    const TriVertex &aCurrent = theSource.mVertices[i];
    const TriVertex &aNext = theSource.mVertices[(i + 1) % theSource.mCount];
    const bool aCurrentOutside = theIsOutside(aCurrent.*COORD, theEdge);
    const bool aNextOutside = theIsOutside(aNext.*COORD, theEdge);

    if (!aCurrentOutside) {
      theDest.Add(aCurrent);
    }
    if (aCurrentOutside != aNextOutside) {
      const TriVertex &anInside = aCurrentOutside ? aNext : aCurrent;
      const TriVertex &anOutside = aCurrentOutside ? aCurrent : aNext;
      theDest.Add(Interpolate(anInside, anOutside, (theEdge - anOutside.*COORD) / (anInside.*COORD - anOutside.*COORD)));
    }
  }
}

std::span<TriVertex> TriangleClipper::Clip(std::span<const TriVertex, 3> theTriangle, float theLeft, float theRight, float theTop, float theBottom) {
  mShape.mCount = 0;
  for (const TriVertex &aVertex : theTriangle) {
    mShape.Add(aVertex);
  }

  Shape aBuffer;
  ClipEdge<&TriVertex::x>(mShape, aBuffer, theLeft, std::less<>());
  ClipEdge<&TriVertex::x>(aBuffer, mShape, theRight, std::greater<>());
  ClipEdge<&TriVertex::y>(mShape, aBuffer, theTop, std::less<>());
  ClipEdge<&TriVertex::y>(aBuffer, mShape, theBottom, std::greater<>());
  return std::span(mShape.mVertices).first(mShape.mCount);
}
