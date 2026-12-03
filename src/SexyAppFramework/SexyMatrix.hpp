#pragma once

#include <array>

#include "SexyVector.hpp"

namespace Sexy {

///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
class SexyMatrix3 {
public:
  union {
    std::array<std::array<float, 3>, 3> m;
    struct
    {
      float m00, m01, m02;
      float m10, m11, m12;
      float m20, m21, m22;
    };
  };

  void ZeroMatrix();
  void LoadIdentity();

  SexyVector2 operator*(const SexyVector2 &theVec) const;
  SexyVector3 operator*(const SexyVector3 &theVec) const;
  SexyMatrix3 operator*(const SexyMatrix3 &theMat) const;
  const SexyMatrix3 &operator*=(const SexyMatrix3 &theMat);
};

class SexyMatrix4 {
public:
  union {
    std::array<std::array<float, 4>, 4> m;

    struct
    {
      float m00, m01, m02, m03;
      float m10, m11, m12, m13;
      float m20, m21, m22, m23;
      float m30, m31, m32, m33;
    };
  };

  void ZeroMatrix();
  void LoadIdentity();

  SexyVector2 operator*(const SexyVector2 &theVec) const;
  SexyVector3 operator*(const SexyVector3 &theVec) const;
  SexyVector4 operator*(const SexyVector4 &theVec) const;

  SexyMatrix4 operator*(const SexyMatrix4 &theMat) const;
  const SexyMatrix4 &operator*=(const SexyMatrix4 &theMat);
};

///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
class SexyTransform2D : public SexyMatrix3 {
public:
  SexyTransform2D();
  explicit SexyTransform2D(bool theLoadIdentity);
  explicit SexyTransform2D(const SexyMatrix3 &theMatrix);

  using SexyMatrix3::operator=;

  void Translate(float tx, float ty);

  // Rotate has been replaced by RotateRad.
  // NOTE:  If you had Rotate(angle) you should now use RotateRad(-angle).
  // This is to make positive rotations go counter-clockwise when using screen coordinates.
  void RotateRad(float theRot);
  void RotateDeg(float theRot);
  void Scale(float sx, float sy);
};

///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
class Transform {
protected:
  mutable SexyTransform2D mMatrix;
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

  Transform();

  void Reset();

  void Translate(float tx, float ty);
  void RotateRad(float theRot);
  void RotateDeg(float theRot);
  void Scale(float sx, float sy);

  const SexyTransform2D &GetMatrix() const;
};

} // namespace Sexy
