#pragma once

#include <memory>

#include "SexyAppFramework/CheckboxListener.hpp"
#include "SexyAppFramework/Graphics.hpp"
#include "SexyAppFramework/KeyCodes.hpp"
#include "SexyAppFramework/SexyAppBase.hpp"
#include "Widget/GameButton.hpp"
#include "Widget/LawnDialog.hpp"

class SettingsDialog : public LawnDialog, public Sexy::CheckboxListener {
protected:
  static constexpr int SETTINGS_BACK = 0;
  static constexpr int SETTINGS_VSYNC = 1;
  static constexpr int SETTINGS_FULLSCREEN = 2;
  static constexpr int SETTINGS_OPEN_SAVE_FOLDER = 3;
  static constexpr int SETTINGS_CHECK_FOR_UPDATES = 4;

public:
  static constexpr Sexy::DialogKey KEY{};

  std::unique_ptr<LawnStoneButton> mApplyButton;
  std::unique_ptr<LawnStoneButton> mSaveFileButton;
  std::unique_ptr<LawnStoneButton> mCheckForUpdatesButton;
  std::unique_ptr<Sexy::Checkbox> mFullscreenCheckbox;
  std::unique_ptr<Sexy::Checkbox> mVSyncCheckbox;

  explicit SettingsDialog(LawnApp *theApp);
  ~SettingsDialog() override;
  void Draw(Sexy::Graphics *g) override;
  void AddedToManager(Sexy::WidgetManager *theWidgetManager) override;
  void RemovedFromManager(Sexy::WidgetManager *theWidgetManager) override;
  void Resize(int theX, int theY, int theWidth, int theHeight) override;
  void ButtonDepress(int theId) override;
  void KeyDown(Sexy::KeyCode theKey) override;
  void CheckboxChecked(int theId, bool theChecked) override;
};
