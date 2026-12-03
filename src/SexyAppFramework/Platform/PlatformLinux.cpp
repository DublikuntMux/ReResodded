#include <fcntl.h>
#include <malloc.h>
#include <sys/file.h>
#include <sys/utsname.h>
#include <unistd.h>

#include <array>
#include <charconv>
#include <clocale>
#include <cstdlib>
#include <filesystem>
#include <format>
#include <fstream>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <system_error>

#include <SDL3/SDL.h>

#include "Platform.hpp"

namespace Sexy::Platform {

const char *GetPlatformName() {
  return "Linux";
}

std::string GetSystemInfo() {
  std::string aInfo;
  struct utsname uts{};
  if (uname(&uts) == 0) {
    aInfo += std::format("Linux: {} {} ({})\n", uts.sysname, uts.release, uts.machine);
  }
  return aInfo;
}

void InitLocale() {
  if (std::setlocale(LC_ALL, "en_US.UTF-8") == nullptr &&
      std::setlocale(LC_ALL, "C.UTF-8") == nullptr) {
    std::setlocale(LC_ALL, "");
  }
}

void InitHeap() {
  // The C library would raise the threshold when blocks are freed.
  mallopt(M_MMAP_THRESHOLD, 128 * 1024);
  mallopt(M_ARENA_MAX, 2);
}

std::optional<std::string> GetExecutableVersion(const std::string & /*thePath*/) {
  return std::nullopt;
}

std::string GetDefaultAppDataFolder() {
  if (const char *aXdg = std::getenv("XDG_CONFIG_HOME"); aXdg && aXdg[0] != '\0') {
    std::string aPath = std::filesystem::path(aXdg).string();
    if (!aPath.empty() && aPath.back() != '/') {
      aPath += '/';
    }
    return aPath;
  }
  if (const char *aHome = std::getenv("HOME"); aHome && aHome[0] != '\0') {
    return std::filesystem::path(aHome).string() + "/.config/";
  }
  return "./";
}

bool IsPathCaseSensitive() {
  return true;
}

bool AllowAllAccess(const std::string & /*unused*/) {
  return false;
}

bool OpenFolderInFileManager(const std::string &thePath) {
  return SDL_OpenURL(("file://" + thePath).c_str());
}

std::string FindSystemFont(const std::string &theFace) {
  auto const aFallbackFonts = std::to_array<const char *>({
      "/usr/share/fonts/TTF/DejaVuSans.ttf",
      "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
      "/usr/share/fonts/liberation/LiberationSans-Regular.ttf",
      "/usr/share/fonts/TTF/LiberationSans-Regular.ttf",
      "/usr/share/fonts/noto/NotoSans-Regular.ttf",
      "/usr/share/fonts/Adwaita/AdwaitaSans-Regular.ttf",
      "/usr/share/fonts/gnu-free/FreeSans.ttf",
  });

  std::error_code ec;
  if (!theFace.empty()) {
    auto const aFontDirs = std::to_array<const char *>({
        "/usr/share/fonts",
        "/usr/local/share/fonts",
    });
    for (const char *aDir : aFontDirs) {
      std::string aDirect = std::string(aDir) + "/" + theFace + ".ttf";
      if (std::filesystem::exists(aDirect, ec)) {
        return aDirect;
      }
    }
  }

  for (const char *aPath : aFallbackFonts) {
    if (std::filesystem::exists(aPath, ec)) {
      return aPath;
    }
  }
  return "";
}

void SetCurrentThreadPriorityNormal() {
  SDL_SetCurrentThreadPriority(SDL_THREAD_PRIORITY_NORMAL);
}

void ReleaseMouseCapture() {
  SDL_CaptureMouse(false);
}

bool IsDebuggerAttached() {
  constexpr std::string_view TRACER_PID = "TracerPid:";
  std::ifstream aStatus("/proc/self/status");
  std::string aLine;
  while (std::getline(aStatus, aLine)) {
    if (!aLine.starts_with(TRACER_PID)) {
      continue;
    }
    const auto aStart = aLine.find_first_not_of(" \t", TRACER_PID.size());
    if (aStart == std::string::npos) {
      return false;
    }
    int aPid = 0;
    const auto aResult = std::from_chars(aLine.data() + aStart, aLine.data() + aLine.size(), aPid);
    return aResult.ec == std::errc{} && aPid != 0;
  }
  return false;
}

namespace {

class LinuxInstanceLock final : public SingleInstanceLock {
public:
  explicit LinuxInstanceLock(const std::string &thePath)
      : mFile(open(thePath.c_str(), O_CREAT | O_RDWR | O_CLOEXEC, 0666)) {
  }
  LinuxInstanceLock(const LinuxInstanceLock &) = delete;
  LinuxInstanceLock &operator=(const LinuxInstanceLock &) = delete;
  ~LinuxInstanceLock() override {
    if (mFile >= 0) {
      close(mFile);
    }
  }

  bool TryLock() const {
    // If the temporary directory is unavailable, allow the game to start.
    return mFile < 0 || flock(mFile, LOCK_EX | LOCK_NB) == 0;
  }

private:
  int mFile;
};

} // namespace

std::unique_ptr<SingleInstanceLock> AcquireSingleInstanceLock(const std::string &theName) {
  const std::string aPath = "/tmp/" + theName + "_single_instance.lock";
  auto aLock = std::make_unique<LinuxInstanceLock>(aPath);
  if (!aLock->TryLock()) {
    return nullptr;
  }
  return aLock;
}

} // namespace Sexy::Platform
