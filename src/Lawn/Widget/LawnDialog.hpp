#pragma once

#include <memory>
#include <string>

#include "Common/ConstEnums.hpp"
#include "SexyAppFramework/Dialog.hpp"
#include "SexyAppFramework/KeyCodes.hpp"
#include "SexyAppFramework/Point.hpp"
#include "SexyAppFramework/SexyAppBase.hpp"
#include "SexyAppFramework/Widget.hpp"
#include "TodLib/TodCommon.hpp"

constexpr const int DIALOG_HEADER_OFFSET = 45;

class LawnApp;
class LawnDialog;
class Reanimation;
class LawnStoneButton;
class ReanimationWidget;
namespace Sexy {
class Checkbox;
class DialogButton;
class CheckboxListener;
} // namespace Sexy

class ReanimationWidget : public Sexy::Widget {
public:
  LawnApp *mApp;
  Reanimation *mReanim = nullptr;
  LawnDialog *mLawnDialog = nullptr;
  float mPosX = 0.0f;
  float mPosY = 0.0f;

  ReanimationWidget();
  ~ReanimationWidget() override;
  ReanimationWidget(const ReanimationWidget &) = delete;
  ReanimationWidget &operator=(const ReanimationWidget &) = delete;

  void Dispose();
  void Draw(Sexy::Graphics * /*g*/) override;
  void Update() override;
  void AddReanimation(float x, float y, ReanimationType theReanimationType);
};

class LawnDialog : public Sexy::Dialog {
public:
  LawnApp *mApp;
  int mButtonDelay = -1;
  std::unique_ptr<ReanimationWidget> mReanimation;
  bool mDrawStandardBack = true;
  std::unique_ptr<LawnStoneButton> mLawnYesButton;
  std::unique_ptr<LawnStoneButton> mLawnNoButton;
  bool mTallBottom = false;
  bool mVerticalCenterText = true;

  LawnDialog(LawnApp *theApp,
             int theId,
             bool theIsModal,
             const std::string &theDialogHeader,
             const std::string &theDialogLines,
             const std::string &theDialogFooter,
             int theButtonMode);
  ~LawnDialog() override;

  int GetLeft();
  int GetWidth();
  int GetTop();
  virtual void SetButtonDelay(int theDelay);
  void Update() override;
  void ButtonPress(int theId) override;
  void ButtonDepress(int theId) override;
  virtual void CheckboxChecked(int theId, bool theChecked);
  void KeyDown(Sexy::KeyCode theKey) override;
  void AddedToManager(Sexy::WidgetManager *theWidgetManager) override;
  void RemovedFromManager(Sexy::WidgetManager *theWidgetManager) override;
  void Resize(int theX, int theY, int theWidth, int theHeight) override;
  void Draw(Sexy::Graphics *g) override;
  void CalcSize(int theExtraX, int theExtraY);

private:
  Sexy::Point CalcRequiredSize(int theExtraX, int theExtraY);
};

class GameOverDialog : public LawnDialog {
public:
  std::unique_ptr<Sexy::DialogButton> mMenuButton;

  GameOverDialog(LawnApp *theApp, const std::string &theMessage, bool theShowChallengeName);
  ~GameOverDialog() override;

  void ButtonDepress(int theId) override;
  void AddedToManager(Sexy::WidgetManager *theWidgetManager) override;
  void RemovedFromManager(Sexy::WidgetManager *theWidgetManager) override;
  void MouseDrag(int x, int y) override;
};
