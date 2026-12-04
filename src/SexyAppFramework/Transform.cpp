#include "Transform.hpp"

#include <glm/trigonometric.hpp>

namespace Sexy {
namespace {

glm::mat3 TranslationMatrix(float x, float y) {
  glm::mat3 aMatrix(1.0f);
  aMatrix[2] = {x, y, 1.0f};
  return aMatrix;
}

glm::mat3 RotationMatrix(float theRadians) {
  // Positive angles rotate counterclockwise in screen coordinates.
  const float aCos = glm::cos(theRadians);
  const float aSin = glm::sin(theRadians);
  return {{aCos, -aSin, 0.0f}, {aSin, aCos, 0.0f}, {0.0f, 0.0f, 1.0f}};
}

} // namespace

void Transform::Reset() {
  mNeedCalcMatrix = true;
  mComplex = false;
  mTransX1 = mTransY1 = 0;
  mTransX2 = mTransY2 = 0;
  mScaleX = mScaleY = 1;
  mRot = 0;
  mHaveRot = false;
  mHaveScale = false;
}

void Transform::Translate(float tx, float ty) {
  if (!mComplex) {
    mNeedCalcMatrix = true;
    if (mHaveRot || mHaveScale) {
      mTransX2 += tx;
      mTransY2 += ty;
    } else {
      mTransX1 += tx;
      mTransY1 += ty;
    }
  } else {
    mMatrix = TranslationMatrix(tx, ty) * mMatrix;
  }
}

void Transform::RotateRad(float theRot) {
  if (!mComplex) {
    if (mHaveScale) {
      MakeComplex();
      mMatrix = RotationMatrix(theRot) * mMatrix;
    } else {
      mNeedCalcMatrix = true;
      mHaveRot = true;
      mRot += theRot;
    }
  } else {
    mMatrix = RotationMatrix(theRot) * mMatrix;
  }
}

void Transform::RotateDeg(float theRot) {
  Transform::RotateRad(glm::radians(theRot));
}

void Transform::Scale(float sx, float sy) {
  if (!mComplex) {
    if (mHaveRot || mTransX1 != 0 || mTransY1 != 0 || (sx < 0 && mScaleX * sx != -1) || sy < 0) {
      MakeComplex();
    } else {
      mNeedCalcMatrix = true;
      mHaveScale = true;
      mScaleX *= sx;
      mScaleY *= sy;
      return;
    }
  }
  const glm::mat3 aScale({sx, 0.0f, 0.0f}, {0.0f, sy, 0.0f}, {0.0f, 0.0f, 1.0f});
  mMatrix = aScale * mMatrix;
}

void Transform::MakeComplex() {
  if (!mComplex) {
    mComplex = true;
    CalcMatrix();
  }
}

void Transform::CalcMatrix() const {
  if (mNeedCalcMatrix) {
    mNeedCalcMatrix = false;

    mMatrix = TranslationMatrix(mTransX1, mTransY1);

    if (mHaveScale) {
      mMatrix[0][0] = mScaleX;
      mMatrix[1][1] = mScaleY;
    } else if (mHaveRot) {
      mMatrix = RotationMatrix(mRot) * mMatrix;
    }

    if (mTransX2 != 0 || mTransY2 != 0) {
      mMatrix = TranslationMatrix(mTransX2, mTransY2) * mMatrix;
    }
  }
}

const glm::mat3 &Transform::GetMatrix() const {
  CalcMatrix();
  return mMatrix;
}

} // namespace Sexy
