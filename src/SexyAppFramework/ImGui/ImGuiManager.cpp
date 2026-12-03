#include "ImGuiManager.hpp"

#include "ImGuiWindow.hpp"
#include "SexyAppBase.hpp"
#include "Window.hpp"

using namespace Sexy;

ImGuiManager::ImGuiManager(SexyAppBase *theApp) : mApp(theApp) {
}

ImGuiManager::~ImGuiManager() {
  Reset();
}

void ImGuiManager::Frame() const {
  ImGui_ImplOpenGL3_NewFrame();
  ImGui_ImplSDL3_NewFrame();

  ImGui::NewFrame();
  auto const aWindows = mWindows;
  for (const auto &aEntry : aWindows) {
    if (!aEntry || !aEntry->mEnabled) {
      continue;
    }

    aEntry->Update();
  }
  ImGui::Render();
}

void ImGuiManager::Flush() {
  ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
  ImGuiIO const &io = ImGui::GetIO();
  if ((static_cast<unsigned int>(io.ConfigFlags) & static_cast<unsigned int>(ImGuiConfigFlags_ViewportsEnable)) != 0) {
    SDL_Window *aBKWindow = SDL_GL_GetCurrentWindow();
    SDL_GLContext aBKContext = SDL_GL_GetCurrentContext();

    ImGui::UpdatePlatformWindows();
    ImGui::RenderPlatformWindowsDefault();

    SDL_GL_MakeCurrent(aBKWindow, aBKContext);
  }
}

void ImGuiManager::Reset() {
  if (!mHasInitiated) {
    return;
  }

  mHasInitiated = false;

  ImGui_ImplOpenGL3_Shutdown();
  ImGui_ImplSDL3_Shutdown();
  ImGui::DestroyContext();
}

void ImGuiManager::Init() {
  if (mHasInitiated) {
    Reset();
  }
  ImGui::CreateContext();
  ImGuiIO &io = ImGui::GetIO();
  io.IniFilename = nullptr;
  io.ConfigFlags = static_cast<ImGuiConfigFlags>(static_cast<unsigned int>(io.ConfigFlags) |
                                                 static_cast<unsigned int>(ImGuiConfigFlags_ViewportsEnable) |
                                                 static_cast<unsigned int>(ImGuiConfigFlags_NoMouseCursorChange));
  ImGui::StyleColorsDark();

  ImGui_ImplSDL3_InitForOpenGL(mApp->mWindow->mInternalWindow, mApp->mRenderer->mContext);
  ImGui_ImplOpenGL3_Init();
  mHasInitiated = true;
}
