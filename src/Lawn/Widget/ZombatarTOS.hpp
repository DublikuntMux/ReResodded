#pragma once

#include <memory>

#include "SexyAppFramework/CheckboxListener.hpp"
#include "SexyAppFramework/Graphics.hpp"
#include "SexyAppFramework/KeyCodes.hpp"
#include "SexyAppFramework/SexyAppBase.hpp"
#include "SexyAppFramework/SliderListener.hpp"
#include "Widget/GameButton.hpp"
#include "Widget/LawnDialog.hpp"

class LawnApp;
namespace Sexy {
class Slider;
class Checkbox;
}; // namespace Sexy

class ZombatarTOS : public LawnDialog, public Sexy::SliderListener, public Sexy::CheckboxListener {
protected:
  static constexpr int ZOMBATAR_TOS_SLIDER = 0;
  static constexpr int ZOMBATAR_TOS_ACCEPT = 1;
  static constexpr int ZOMBATAR_TOS_BACK = 2;
  static constexpr int ZOMBATAR_TOS_CHECKBOX = 3;

public:
  static constexpr Sexy::DialogKey KEY{};

  std::unique_ptr<Sexy::Slider> mTOSSlider;
  std::unique_ptr<NewLawnButton> mBackButton;
  std::unique_ptr<NewLawnButton> mAcceptButton;
  std::unique_ptr<Sexy::Checkbox> mTOSCheckbox;

  explicit ZombatarTOS(LawnApp *theApp);
  ~ZombatarTOS() override;

  void Draw(Sexy::Graphics *g) override;
  void Update() override;
  void AddedToManager(Sexy::WidgetManager *theWidgetManager) override;
  void RemovedFromManager(Sexy::WidgetManager *theWidgetManager) override;
  void Resize(int theX, int theY, int theWidth, int theHeight) override;
  using LawnDialog::ButtonPress;
  void ButtonPress(int theId, int theClickCount) override;
  void ButtonDepress(int theId) override;
  void KeyDown(Sexy::KeyCode theKey) override;
  void CheckboxChecked(int theId, bool theChecked) override;
  void SliderVal(int /*theId*/, double /*theVal*/) override {
  }
};
