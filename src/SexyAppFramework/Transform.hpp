#pragma once

#include <glm/mat3x3.hpp>

namespace Sexy {

class Transform {
protected:
  mutable glm::mat3 mMatrix{0.0f};
  mutable bool mNeedCalcMatrix = true;
  void MakeComplex();
  void CalcMatrix() const;

public:
  bool mComplex = false;
  bool mHaveRot = false;
  bool mHaveScale = false;
  float mTransX1 = 0;
  float mTransY1 = 0;
  float mTransX2 = 0;
  float mTransY2 = 0;
  float mScaleX = 1;
  float mScaleY = 1;
  float mRot = 0;

  void Reset();

  void Translate(float tx, float ty);
  void RotateRad(float theRot);
  void RotateDeg(float theRot);
  void Scale(float sx, float sy);

  const glm::mat3 &GetMatrix() const;
};

} // namespace Sexy
