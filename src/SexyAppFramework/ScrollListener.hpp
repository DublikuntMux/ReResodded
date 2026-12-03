#pragma once

namespace Sexy {

class ScrollListener {
public:
  virtual ~ScrollListener() = default;

  virtual void ScrollPosition(int theId, double thePosition) = 0;
};

} // namespace Sexy
