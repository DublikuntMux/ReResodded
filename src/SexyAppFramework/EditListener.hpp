#pragma once

#include <string>

#include "Common.hpp"
#include "KeyCodes.hpp"

namespace Sexy {

class EditListener {
public:
  virtual ~EditListener() = default;

  virtual void EditWidgetText(int theId, const std::string &theString) = 0;
  virtual bool AllowKey(int theId, KeyCode theKey) = 0;
  virtual bool AllowChar(int theId, SexyChar theChar) = 0;
  virtual bool AllowText(int theId, const std::string &theText) = 0;
};

} // namespace Sexy
