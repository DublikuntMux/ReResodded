#pragma once

#include <memory>

#include "SexyAppFramework/CheckboxListener.hpp"
#include "SexyAppFramework/Dialog.hpp"
#include "SexyAppFramework/Graphics.hpp"
#include "SexyAppFramework/KeyCodes.hpp"
#include "SexyAppFramework/SexyAppBase.hpp"
#include "SexyAppFramework/SliderListener.hpp"

class LawnApp;
class LawnStoneButton;
class NewLawnButton;
namespace Sexy {
class Slider;
class Checkbox;
}; // namespace Sexy

class NewOptionsDialog : public Sexy::Dialog, public Sexy::SliderListener, public Sexy::CheckboxListener {
protected:
  static constexpr int NEW_OPTIONS_DIALOG_ALMANAC = 0;
  static constexpr int NEW_OPTIONS_DIALOG_MAIN_MENU = 1;
  static constexpr int NEW_OPTIONS_DIALOG_RESTART = 2;
  static constexpr int NEW_OPTIONS_DIALOG_UPDATE = 3;
  static constexpr int NEW_OPTIONS_DIALOG_MUSIC_VOLUME = 4;
  static constexpr int NEW_OPTIONS_DIALOG_SOUND_VOLUME = 5;
  static constexpr int NEW_OPTIONS_DIALOG_SETTINGS = 6;

public:
  static constexpr Sexy::DialogKey KEY{};

  LawnApp *mApp;
  std::unique_ptr<Sexy::Slider> mMusicVolumeSlider;
  std::unique_ptr<Sexy::Slider> mSfxVolumeSlider;
  std::unique_ptr<LawnStoneButton> mAlmanacButton;
  std::unique_ptr<LawnStoneButton> mBackToMainButton;
  std::unique_ptr<LawnStoneButton> mRestartButton;
  std::unique_ptr<NewLawnButton> mBackToGameButton;
  std::unique_ptr<NewLawnButton> mSettingsButton;
  bool mFromGameSelector;

  NewOptionsDialog(LawnApp *theApp, bool theFromGameSelector);
  ~NewOptionsDialog() override;

  int GetPreferredHeight(int theWidth) override;
  void AddedToManager(Sexy::WidgetManager *theWidgetManager) override;
  void RemovedFromManager(Sexy::WidgetManager *theWidgetManager) override;
  void Resize(int theX, int theY, int theWidth, int theHeight) override;
  void Draw(Sexy::Graphics *g) override;
  void SliderVal(int theId, double theVal) override;
  void CheckboxChecked(int theId, bool theChecked) override;
  void ButtonPress(int theId) override;
  void ButtonDepress(int theId) override;
  void KeyDown(Sexy::KeyCode theKey) override;
};
