#pragma once

#include <memory>

#include "SexyAppFramework/ButtonListenerWidget.hpp"
#include "SexyAppFramework/Graphics.hpp"
#include "SexyAppFramework/Image.hpp"
#include "SexyAppFramework/KeyCodes.hpp"
#include "SexyAppFramework/Widget.hpp"

enum class TitleState : int {
  TITLESTATE_WAITING_FOR_FIRST_DRAW,
  TITLESTATE_POPCAP_LOGO,
  TITLESTATE_PARTNER_LOGO,
  TITLESTATE_SCREEN,
};

namespace Sexy {
class HyperlinkWidget;
}

class LawnApp;

class TitleScreen : public Sexy::ButtonListenerWidget {
public:
  static constexpr int TITLE_SCREEN_START = 0;
  static constexpr int TITLE_SCREEN_REGISTER = 1;

  std::unique_ptr<Sexy::HyperlinkWidget> mStartButton;
  float mCurBarWidth = 0.0f;
  float mTotalBarWidth = 314.0f;
  float mBarVel = 0.2f;
  float mBarStartProgress = 0.0f;
  bool mRegisterClicked = false;
  bool mLoadingThreadComplete = false;
  int mTitleAge = 0;
  Sexy::KeyCode mQuickLoadKey = Sexy::KeyCode::KEYCODE_UNKNOWN;
  bool mNeedRegister = false;
  bool mNeedShowRegisterBox = false;
  bool mDrawnYet = false;
  bool mNeedToInit = true;
  float mPrevLoadingPercent = 0.0f;
  TitleState mTitleState = TitleState::TITLESTATE_WAITING_FOR_FIRST_DRAW;
  int mTitleStateCounter = 0;
  int mTitleStateDuration = 0;
  bool mDisplayPartnerLogo;
  LawnApp *mApp;

  explicit TitleScreen(LawnApp *theApp);
  ~TitleScreen() override;

  void Update() override;
  void Draw(Sexy::Graphics *g) override;
  void Resize(int theX, int theY, int theWidth, int theHeight) override;
  void AddedToManager(Sexy::WidgetManager *theWidgetManager) override;
  void RemovedFromManager(Sexy::WidgetManager *theWidgetManager) override;
  void ButtonPress(int theId) override;
  void ButtonDepress(int theId) override;
  void MouseDown(int x, int y, int theClickCount) override;
  void KeyDown(Sexy::KeyCode theKey) override;
  void SetRegistered();
  static void DrawToPreload(Sexy::Graphics *g);

private:
  void DrawBlackScreen(Sexy::Graphics *g);
  void DrawCenteredLogo(Sexy::Graphics *g, Sexy::Image *theLogo, int theAlpha);
  void DrawPopcapLogo(Sexy::Graphics *g);
  void DrawPartnerLogo(Sexy::Graphics *g);
  void DrawLoadingScreen(Sexy::Graphics *g);
  void DrawLoadingBar(Sexy::Graphics *g) const;

  void ChangeState(TitleState theState, int theDuration);
  void StartLoading();
  void InitLoadingBar(float theCurrentProgress);
  void UpdateStartButtonPosition() const;
  void UpdateBarWidth();
  void UpdateBarVelocity(float theLoadingPercent);
  void UpdateLoadingThread();
  bool QuickLoad();
  void LoadPastGameSelector() const;
  void AddSprouts(float thePrevWidth) const;
};
