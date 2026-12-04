#pragma once

#include <chrono>
#include <optional>
#include <string>
#include <string_view>

class LawnApp;

class DiscordPresence {
public:
  DiscordPresence() = default;
  ~DiscordPresence();
  DiscordPresence(const DiscordPresence &) = delete;
  DiscordPresence &operator=(const DiscordPresence &) = delete;

  void Initialize();
  void Update(const LawnApp &theApp);
  void Shutdown();

private:
  struct Activity {
    std::string mDetails;
    std::string_view mState;
    std::string_view mBadgePath;
    bool operator==(const Activity &) const = default;
  };

  static Activity DescribeScene(const LawnApp &theApp);
  static Activity DescribeLevel(const LawnApp &theApp, std::string_view theState);
  static void DescribeDialog(const LawnApp &theApp, Activity &theActivity);

  bool mInitialized = false;
  std::chrono::steady_clock::time_point mNextUpdate = std::chrono::steady_clock::time_point::min();
  std::optional<Activity> mLastActivity;
};
