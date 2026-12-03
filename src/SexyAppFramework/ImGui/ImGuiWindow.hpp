#pragma once

#include "ImGuiManager.hpp"

namespace Sexy {

class ImGuiWindow {
public:
  explicit ImGuiWindow(ImGuiManager *theManager);

  ImGuiWindow(const ImGuiWindow &) = delete;
  ImGuiWindow &operator=(const ImGuiWindow &) = delete;
  virtual ~ImGuiWindow();

  virtual void Update();

  bool mEnabled = true;

private:
  ImGuiManager *mManager;
};

} // namespace Sexy
