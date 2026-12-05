#pragma once

#include <memory>

#include "Objects/PlantType.hpp"
#include "SexyAppFramework/Dialog.hpp"
#include "SexyAppFramework/Graphics.hpp"
#include "Widget/LawnDialog.hpp"

class ToolTipWidget;
class ImitaterDialog : public LawnDialog {
public:
  static constexpr Sexy::DialogKey KEY{};

  std::unique_ptr<ToolTipWidget> mToolTip;
  SeedType mToolTipSeed;

  explicit ImitaterDialog(LawnApp *theApp);
  ~ImitaterDialog() override;

  SeedType SeedHitTest(int x, int y);
  void UpdateCursor();
  void Update() override;
  void GetSeedPosition(int theIndex, int &x, int &y);
  void Draw(Sexy::Graphics *g) override;
  void ShowToolTip();
  void RemoveToolTip();
  void MouseDown(int x, int y, int theClickCount) override;
  void MouseUp(int /*x*/, int /*y*/, int /*theClickCount*/) override {
    ;
  }
};
