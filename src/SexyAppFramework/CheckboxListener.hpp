#pragma once

namespace Sexy {

class CheckboxListener {
public:
  virtual ~CheckboxListener() = default;

  virtual void CheckboxChecked(int theId, bool theChecked) = 0;
};

} // namespace Sexy
