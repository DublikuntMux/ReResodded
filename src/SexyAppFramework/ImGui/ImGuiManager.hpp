#pragma once

#include <vector>

#include <imgui.h>
#include <imgui_impl_opengl3.h>
#include <imgui_impl_sdl3.h>

#include "../Renderer.hpp"

namespace Sexy {

class SexyAppBase;
class ImGuiWindow;

class ImGuiManager {
public:
  explicit ImGuiManager(SexyAppBase *theApp);
  ~ImGuiManager();
  ImGuiManager(const ImGuiManager &) = delete;
  ImGuiManager &operator=(const ImGuiManager &) = delete;
  void Reset();
  void Frame() const;
  static void Flush();

  void Init();

  std::vector<ImGuiWindow *> mWindows;
  bool mHasInitiated = false;

private:
  SexyAppBase *mApp;
};

} // namespace Sexy
