#pragma once

#include <memory>

#include "SexyAppFramework/Dialog.hpp"
#include "SexyAppFramework/Graphics.hpp"
#include "SexyAppFramework/KeyCodes.hpp"
#include "SexyAppFramework/Rect.hpp"
#include "SexyAppFramework/Widget.hpp"
#include "Widget/LawnDialog.hpp"

class LawnApp;
class LawnScrollbar;

enum class TrashStatsMode : int {
  ZOMBIES_KILLED,
  PLANTS,
};

enum class PlantStatsTab : int {
  PLANTED,
  LOST,
};

class TrashStatsDialog : public LawnDialog {
public:
  static constexpr Sexy::DialogKey KEY{};

  TrashStatsMode mMode;
  PlantStatsTab mPlantTab = PlantStatsTab::PLANTED;
  std::unique_ptr<LawnScrollbar> mScrollbar;
  bool mHoveredPlantedTab = false;
  bool mHoveredLostTab = false;

  TrashStatsDialog(LawnApp *theApp, TrashStatsMode theMode);
  ~TrashStatsDialog() override;

  void Resize(int theX, int theY, int theWidth, int theHeight) override;
  void AddedToManager(Sexy::WidgetManager *theWidgetManager) override;
  void RemovedFromManager(Sexy::WidgetManager *theWidgetManager) override;
  void Update() override;
  void Draw(Sexy::Graphics *g) override;
  void MouseMove(int x, int y) override;
  void MouseDown(int x, int y, int theClickCount) override;
  void MouseWheel(int theDelta) override;
  void KeyDown(Sexy::KeyCode theKey) override;
  void ButtonDepress(int theId) override;

private:
  Sexy::Rect GetPlantedTabRect();
  Sexy::Rect GetLostTabRect();
  Sexy::Rect GetSummaryRect();
  Sexy::Rect GetListRect();
  int GetEntryCount() const;
  void UpdateScrollbarRange();
  void CloseDialog();
};
