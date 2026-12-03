#pragma once

#include <memory>

#include "SexyAppFramework/SexyAppBase.hpp"
#include "Widget/LawnDialog.hpp"

class ContinueDialog : public LawnDialog {
public:
  static constexpr Sexy::DialogKey KEY{};

  static constexpr int CONTINUE_DIALOG_CONTINUE = 0;
  static constexpr int CONTINUE_DIALOG_NEW_GAME = 1;

  std::unique_ptr<Sexy::DialogButton> mContinueButton;
  std::unique_ptr<Sexy::DialogButton> mNewGameButton;

  explicit ContinueDialog(LawnApp *theApp);

  int GetPreferredHeight(int theWidth) override;
  void Resize(int theX, int theY, int theWidth, int theHeight) override;
  void AddedToManager(Sexy::WidgetManager *theWidgetManager) override;
  void RemovedFromManager(Sexy::WidgetManager *theWidgetManager) override;
  void ButtonDepress(int theId) override;
  void RestartLoopingSounds();
};
