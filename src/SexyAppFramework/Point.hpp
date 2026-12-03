#pragma once

namespace Sexy {

template <class T>
class TPoint {
public:
  T mX{};
  T mY{};

  TPoint(T theX, T theY) : mX(theX), mY(theY) {
  }

  TPoint() = default;

  bool operator==(const TPoint &p) const {
    return ((p.mX == mX) && (p.mY == mY));
  }

  bool operator!=(const TPoint &p) const {
    return ((p.mX != mX) || (p.mY != mY));
  }

  TPoint operator+(const TPoint &p) const {
    return TPoint(mX + p.mX, mY + p.mY);
  }
  TPoint operator-(const TPoint &p) const {
    return TPoint(mX - p.mX, mY - p.mY);
  }
  TPoint operator*(const TPoint &p) const {
    return TPoint(mX * p.mX, mY * p.mY);
  }
  TPoint operator/(const TPoint &p) const {
    return TPoint(mX / p.mX, mY / p.mY);
  }
  TPoint &operator+=(const TPoint &p) {
    mX += p.mX;
    mY += p.mY;
    return *this;
  }
  TPoint &operator-=(const TPoint &p) {
    mX -= p.mX;
    mY -= p.mY;
    return *this;
  }
  TPoint &operator*=(const TPoint &p) {
    mX *= p.mX;
    mY *= p.mY;
    return *this;
  }
  TPoint &operator/=(const TPoint &p) {
    mX /= p.mX;
    mY /= p.mY;
    return *this;
  }
  TPoint operator*(T s) const {
    return TPoint(mX * s, mY * s);
  }
  TPoint operator/(T s) const {
    return TPoint(mX / s, mY / s);
  }
};

using Point = TPoint<int>;
using FPoint = TPoint<double>;
}; // namespace Sexy
