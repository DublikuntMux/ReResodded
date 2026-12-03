#include "DebugOverlay.hpp"

#include <cmath>
#include <cstdint>
#include <format>
#include <memory>
#include <optional>
#include <string>

#include <SDL3/SDL_timer.h>

#include "Color.hpp"
#include "Graphics.hpp"
#include "Image.hpp"
#include "Renderer.hpp"
#include "SexyAppBase.hpp"
#include "SysFont.hpp"
#include "WidgetManager.hpp"

using namespace Sexy;

static constexpr int OVERLAY_WIDTH = 50;
static constexpr int OVERLAY_MARGIN = 10;
static constexpr int OVERLAY_SPACING = 5;

DebugOverlay::DebugOverlay(SexyAppBase &theApp) : mApp(theApp) {
}

DebugOverlay::~DebugOverlay() = default;

bool DebugOverlay::IsShown() const {
  return mShown;
}

void DebugOverlay::Toggle() {
  mShown = !mShown;
  Restart();
}

void DebugOverlay::ShowNextMode() {
  mShown = true;
  mMode = mMode == Mode::FPS ? Mode::COORDS : Mode::FPS;
  Restart();
}

void DebugOverlay::Restart() {
  mTimer.Start();
  mFrameCount = 0;
  mFPS = 0;
  mRestarted = true;
}

// The trend is a colored line at the right side.
void DebugOverlay::DrawText(std::unique_ptr<Image> &theImage, const std::string &theText, std::optional<Color> theTrendColor) {
  if (mFont == nullptr) {
    mFont = std::make_unique<SysFont>(&mApp, "Tahoma", 10);
  }
  if (theImage == nullptr) {
    theImage = std::make_unique<Image>(&mApp);
    theImage->Create(OVERLAY_WIDTH, mFont->GetHeight() + 4);
  }

  Graphics g(theImage.get());
  g.SetFont(mFont.get());
  g.SetColor(Color::BLACK);
  g.FillRect(0, 0, theImage->GetWidth(), theImage->GetHeight());
  if (theTrendColor) {
    g.SetColor(*theTrendColor);
    g.FillRect(theImage->GetWidth() - 2, 0, 2, theImage->GetHeight());
  }
  g.SetColor(Color::WHITE);
  g.DrawString(theText, 2, mFont->GetAscent());
}

void DebugOverlay::UpdateFPS() {
  mFrameCount++;
  if (mTimer.GetDuration() < 1000 && !mRestarted) {
    return;
  }

  mTimer.Stop();
  const int aPrevFPS = mFPS;
  mFPS = mRestarted ? 0 : static_cast<int>(std::lround(mFrameCount * 1000.0 / mTimer.GetDuration()));
  mRestarted = false;
  mTimer.Start();
  mFrameCount = 0;

  DrawText(mImage, std::format("FPS: {}", mFPS), aPrevFPS <= mFPS ? Color(0, 255, 0) : Color(255, 0, 0));
}

void DebugOverlay::UpdateDemoTimeLeft() {
  const uint32_t aTick = SDL_GetTicks();
  if (mDemoTimeLeftImage != nullptr && aTick - mLastTimeLeftTick < 1000 / mApp.mUpdateMultiplier) {
    return;
  }
  mLastTimeLeftTick = aTick;

  const int aSeconds = (mApp.mDemo.mLength - mApp.mUpdateCount) * mApp.mFrameTime / 1000;
  DrawText(mDemoTimeLeftImage, std::format("{:02}:{:02}:{:02}", aSeconds / 3600, (aSeconds / 60) % 60, aSeconds % 60));
}

void DebugOverlay::Update() {
  if (!mShown) {
    return;
  }

  switch (mMode) {
  case Mode::FPS:
    UpdateFPS();
    break;
  case Mode::COORDS:
    DrawText(mImage, std::format("{},{}", mApp.mWidgetManager->mLastMouseX, mApp.mWidgetManager->mLastMouseY));
    break;
  }

  if (mApp.mDemo.IsPlaying()) {
    UpdateDemoTimeLeft();
  }
}

void DebugOverlay::Draw(Graphics &g) {
  if (!mShown || mImage == nullptr) {
    return;
  }

  int aY = mApp.mHeight - mImage->GetHeight() - OVERLAY_MARGIN;
  g.DrawImage(mImage.get(), mApp.mWidth - mImage->GetWidth() - OVERLAY_MARGIN, aY);

  if (mApp.mDemo.IsPlaying() && mDemoTimeLeftImage != nullptr) {
    aY -= mDemoTimeLeftImage->GetHeight() + OVERLAY_SPACING;
    g.DrawImage(mDemoTimeLeftImage.get(), mApp.mWidth - mDemoTimeLeftImage->GetWidth() - OVERLAY_MARGIN, aY);
  }
}
