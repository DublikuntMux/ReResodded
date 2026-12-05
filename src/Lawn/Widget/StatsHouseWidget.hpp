#pragma once

#include <array>
#include <memory>
#include <string>

#include "SexyAppFramework/ButtonListenerWidget.hpp"
#include "SexyAppFramework/KeyCodes.hpp"
#include "Widget/TrashBin.hpp"

class LawnApp;
class Reanimation;
class ToolTipWidget;

class StatsHouseWidget : public Sexy::ButtonListenerWidget {
public:
  explicit StatsHouseWidget(LawnApp *theApp);
  ~StatsHouseWidget() override;

  void SyncStats();
  void Draw(Sexy::Graphics *g) override;
  void Update() override;
  void KeyDown(Sexy::KeyCode theKey) override;
  void MouseDown(int x, int y, int theClickCount) override;
  void MouseUp(int x, int y, int theLastDownButtonId) override;

private:
  LawnApp *mApp;
  std::array<std::unique_ptr<Reanimation>, 5> mSceneLayers;
  TrashBin mZombieTrashBin{TrashBin::Type::ZOMBIE};
  TrashBin mPlantTrashBin{TrashBin::Type::PLANT};
  std::unique_ptr<ToolTipWidget> mToolTip;
  std::string mTitle;
  std::string mZombieCount;
  std::string mPlantCount;
  std::array<std::string, 6> mRecordValues;
  int mHouseLevel = 0;
  bool mBackHovered = false;
  bool mBackPressed = false;

  bool IsOnScreen() const;
  bool CanInteract() const;
  void DrawBackPedestal(Sexy::Graphics *g) const;
  void DrawPlaques(Sexy::Graphics *g) const;
  void DrawRecords(Sexy::Graphics *g) const;
  void UpdateTooltip();
  void GoBack();
};
