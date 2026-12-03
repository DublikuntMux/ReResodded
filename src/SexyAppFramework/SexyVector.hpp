#pragma once

#include <cmath>

namespace Sexy {

///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
class SexyVector2 {
public:
  float x = 0.0f, y = 0.0f;

  SexyVector2() = default;
  SexyVector2(float theX, float theY) : x(theX), y(theY) {
  }

  float Dot(const SexyVector2 &v) const {
    return x * v.x + y * v.y;
  }
  SexyVector2 operator+(const SexyVector2 &v) const {
    return {x + v.x, y + v.y};
  }
  SexyVector2 operator-(const SexyVector2 &v) const {
    return {x - v.x, y - v.y};
  }
  SexyVector2 operator-() const {
    return {-x, -y};
  }
  SexyVector2 operator*(float t) const {
    return {t * x, t * y};
  }
  SexyVector2 operator/(float t) const {
    return {x / t, y / t};
  }
  void operator+=(const SexyVector2 &v) {
    x += v.x;
    y += v.y;
  }
  void operator-=(const SexyVector2 &v) {
    x -= v.x;
    y -= v.y;
  }
  void operator*=(float t) {
    x *= t;
    y *= t;
  }
  void operator/=(float t) {
    x /= t;
    y /= t;
  }

  bool operator==(const SexyVector2 &v) const {
    return x == v.x && y == v.y;
  }
  bool operator!=(const SexyVector2 &v) const {
    return x != v.x || y != v.y;
  }

  float Magnitude() const {
    return sqrtf(x * x + y * y);
  }
  float MagnitudeSquared() const {
    return x * x + y * y;
  }

  SexyVector2 Normalize() const {
    float const aMag = Magnitude();
    return aMag != 0 ? (*this) / aMag : *this;
  }

  SexyVector2 Perp() const {
    return {-y, x};
  }
};

///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
class SexyVector3 {
public:
  float x = 0.0f, y = 0.0f, z = 0.0f;

  SexyVector3() = default;
  SexyVector3(float theX, float theY, float theZ) : x(theX), y(theY), z(theZ) {
  }

  float Dot(const SexyVector3 &v) const {
    return x * v.x + y * v.y + z * v.z;
  }
  SexyVector3 Cross(const SexyVector3 &v) const {
    return {y * v.z - z * v.y, z * v.x - x * v.z, x * v.y - y * v.x};
  }
  SexyVector3 operator+(const SexyVector3 &v) const {
    return {x + v.x, y + v.y, z + v.z};
  }
  SexyVector3 operator-(const SexyVector3 &v) const {
    return {x - v.x, y - v.y, z - v.z};
  }
  SexyVector3 operator*(float t) const {
    return {t * x, t * y, t * z};
  }
  SexyVector3 operator/(float t) const {
    return {x / t, y / t, z / t};
  }
  float Magnitude() const {
    return sqrtf(x * x + y * y + z * z);
  }

  SexyVector3 Normalize() const {
    float const aMag = Magnitude();
    return aMag != 0 ? (*this) / aMag : *this;
  }
};

class SexyVector4 {
public:
  float x = 0.0f, y = 0.0f, z = 0.0f, w = 0.0f;

  SexyVector4() = default;
  SexyVector4(float theX, float theY, float theZ, float theW) : x(theX), y(theY), z(theZ), w(theW) {
  }

  float Dot(const SexyVector4 &v) const {
    return x * v.x + y * v.y + z * v.z;
  }
  SexyVector4 Cross(const SexyVector4 &v) const {
    return {y * v.z - z * v.y, z * v.x - x * v.z, x * v.y - y * v.x, 0.0f};
  }
  SexyVector4 operator+(const SexyVector4 &v) const {
    return {x + v.x, y + v.y, z + v.z, z + v.w};
  }
  SexyVector4 operator-(const SexyVector4 &v) const {
    return {x - v.x, y - v.y, z - v.z, z - v.w};
  }
  SexyVector4 operator*(float t) const {
    return {t * x, t * y, t * z, t * w};
  }
  SexyVector4 operator/(float t) const {
    return {x / t, y / t, z / t, w / t};
  }
  float Magnitude() const {
    return sqrtf(x * x + y * y + z * z + w * w);
  }

  SexyVector4 Normalize() const {
    float const aMag = Magnitude();
    return aMag != 0 ? (*this) / aMag : *this;
  }
};
}; // namespace Sexy
