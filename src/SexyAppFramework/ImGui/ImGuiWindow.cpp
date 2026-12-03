#include "ImGuiWindow.hpp"

#include <algorithm>

#include "ImGui/ImGuiManager.hpp"

using namespace Sexy;

ImGuiWindow::ImGuiWindow(ImGuiManager *theManager) : mManager(theManager) {
  mManager->mWindows.push_back(this);
}

ImGuiWindow::~ImGuiWindow() {
  mManager->mWindows.erase(std::ranges::remove(mManager->mWindows, this).begin(), mManager->mWindows.end());
}

void ImGuiWindow::Update() {
}
