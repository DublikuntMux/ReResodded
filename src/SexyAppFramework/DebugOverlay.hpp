#pragma once

#include <cstdint>
#include <memory>
#include <optional>
#include <string>

#include "Color.hpp"
#include "PerfTimer.hpp"

namespace Sexy {

class Image;
class Graphics;
class SexyAppBase;
class SysFont;

// Shows the frame rate or the mouse position, and the time left of a demo, in a corner of the screen.
class DebugOverlay {
public:
  explicit DebugOverlay(SexyAppBase &theApp);
  ~DebugOverlay();

  bool IsShown() const;
  void Toggle();
  void ShowNextMode();

  void Update();
  void Draw(Graphics &g);

private:
  enum class Mode {
    FPS,
    COORDS,
  };

  void Restart();
  void UpdateFPS();
  void UpdateDemoTimeLeft();
  void DrawText(std::unique_ptr<Image> &theImage, const std::string &theText, std::optional<Color> theTrendColor = std::nullopt);

  SexyAppBase &mApp;
  bool mShown = false;
  Mode mMode = Mode::FPS;
  std::unique_ptr<SysFont> mFont;
  std::unique_ptr<Image> mImage;
  std::unique_ptr<Image> mDemoTimeLeftImage;
  PerfTimer mTimer;
  int mFrameCount = 0;
  int mFPS = 0;
  bool mRestarted = false;
  uint32_t mLastTimeLeftTick = 0;
};

} // namespace Sexy
