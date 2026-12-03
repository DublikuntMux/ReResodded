#pragma once

namespace Sexy {

class SliderListener {
public:
  virtual ~SliderListener() = default;

  virtual void SliderVal(int theId, double theVal) = 0;
};

} // namespace Sexy
