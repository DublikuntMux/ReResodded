#include <windows.h>
#include <accctrl.h>
#include <shellapi.h>

#include <algorithm>
#include <array>
#include <clocale>
#include <cstdlib>
#include <filesystem>
#include <format>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <system_error>
#include <vector>

#include "Platform.hpp"
#include <aclapi.h>
#include <debugapi.h>
#include <errhandlingapi.h>
#include <handleapi.h>
#include <minwindef.h>
#include <processthreadsapi.h>
#include <securitybaseapi.h>
#include <synchapi.h>
#include <sysinfoapi.h>
#include <winerror.h>
#include <winnt.h>
#include <winver.h>

namespace Sexy::Platform {

const char *GetPlatformName() {
  return "Windows";
}

std::string GetSystemInfo() {
  std::string aInfo;
  OSVERSIONINFOA aVersionInfo{};
  aVersionInfo.dwOSVersionInfoSize = sizeof(OSVERSIONINFOA);
  if (GetVersionExA(&aVersionInfo) != 0) {
    aInfo += "Windows Ver: ";
    aInfo += (aVersionInfo.dwPlatformId == VER_PLATFORM_WIN32_NT) ? "NT " : "9x ";
    aInfo += std::format("{}.{} {} Build {}\n",
                         aVersionInfo.dwMajorVersion,
                         aVersionInfo.dwMinorVersion,
                         aVersionInfo.szCSDVersion,
                         aVersionInfo.dwBuildNumber);
  }
  return aInfo;
}

void InitLocale() {
  std::setlocale(LC_ALL, "en_us.UTF-8");
}

void InitHeap() {
  // It already does.
}

std::optional<std::string> GetExecutableVersion(const std::string &thePath) {
  constexpr DWORD MAX_VERSION_SIZE = 1024U * 1024U;
  const DWORD aSize = GetFileVersionInfoSizeA(thePath.c_str(), nullptr);
  if (aSize == 0 || aSize > MAX_VERSION_SIZE) {
    return std::nullopt;
  }

  std::vector<char> aVersionBuffer(aSize);
  if (GetFileVersionInfoA(thePath.c_str(), 0, aSize, aVersionBuffer.data()) == 0) {
    return std::nullopt;
  }

  void *aValue = nullptr;
  unsigned int aLength = 0;
  if (VerQueryValueA(aVersionBuffer.data(), R"(\StringFileInfo\040904B0\ProductVersion)", &aValue, &aLength) == 0 ||
      aValue == nullptr || aLength == 0) {
    return std::nullopt;
  }
  const auto *aBuffer = static_cast<const char *>(aValue);
  const char *aBegin = aVersionBuffer.data();
  const char *aEnd = aBegin + aVersionBuffer.size();
  if (aBuffer < aBegin || aBuffer >= aEnd || *aBuffer == '\0') {
    return std::nullopt;
  }
  const std::string_view aProductVersion(aBuffer, std::min<std::size_t>(aLength, aEnd - aBuffer));
  return std::string(aProductVersion.substr(0, aProductVersion.find('\0')));
}

std::string GetDefaultAppDataFolder() {
  if (const char *aLocalAppData = std::getenv("LOCALAPPDATA"); aLocalAppData && aLocalAppData[0] != '\0') {
    return std::filesystem::path(aLocalAppData).string() + "/";
  }
  return "./";
}

bool IsPathCaseSensitive() {
  return false;
}

bool AllowAllAccess(const std::string &theFileName) {
  alignas(DWORD) std::array<unsigned char, SECURITY_MAX_SID_SIZE> aEveryoneSid{};
  DWORD aSidSize = aEveryoneSid.size();
  if (CreateWellKnownSid(WinWorldSid, nullptr, aEveryoneSid.data(), &aSidSize) == 0) {
    return false;
  }

  EXPLICIT_ACCESS_A anAccess{};
  anAccess.grfAccessPermissions = STANDARD_RIGHTS_ALL | SPECIFIC_RIGHTS_ALL;
  anAccess.grfAccessMode = SET_ACCESS;
  anAccess.grfInheritance = SUB_CONTAINERS_AND_OBJECTS_INHERIT;
  BuildTrusteeWithSidA(&anAccess.Trustee, aEveryoneSid.data());
  anAccess.Trustee.TrusteeType = TRUSTEE_IS_WELL_KNOWN_GROUP;

  PACL anAcl = nullptr;
  if (SetEntriesInAclA(1, &anAccess, nullptr, &anAcl) != ERROR_SUCCESS) {
    return false;
  }

  SECURITY_DESCRIPTOR aDescriptor{};
  const bool aResult = InitializeSecurityDescriptor(&aDescriptor, SECURITY_DESCRIPTOR_REVISION) != 0 &&
                       SetSecurityDescriptorDacl(&aDescriptor, TRUE, anAcl, FALSE) != 0 &&
                       SetFileSecurityA(theFileName.c_str(), DACL_SECURITY_INFORMATION, &aDescriptor) != 0;
  LocalFree(anAcl);
  return aResult;
}

bool OpenFolderInFileManager(const std::string &thePath) {
  SHELLEXECUTEINFOA anOpenInfo{};
  anOpenInfo.cbSize = sizeof(anOpenInfo);
  anOpenInfo.lpVerb = "open";
  anOpenInfo.lpFile = thePath.c_str();
  anOpenInfo.nShow = SW_SHOWDEFAULT;
  return ShellExecuteExA(&anOpenInfo) != 0;
}

std::string FindSystemFont(const std::string &theFace) {
  std::string aPath = "C:/Windows/Fonts/" + theFace + ".ttf";
  std::error_code anError;
  if (std::filesystem::exists(aPath, anError)) {
    return aPath;
  }
  return "";
}

void SetCurrentThreadPriorityNormal() {
  ::SetThreadPriority(::GetCurrentThread(), THREAD_PRIORITY_NORMAL);
}

void ReleaseMouseCapture() {
  ::ReleaseCapture();
}

bool IsDebuggerAttached() {
  return IsDebuggerPresent() != 0;
}

namespace {

class WindowsInstanceLock final : public SingleInstanceLock {
public:
  explicit WindowsInstanceLock(const std::string &theName)
      : mMutex(CreateMutexA(nullptr, TRUE, theName.c_str())),
        mOwnsMutex(mMutex != nullptr && ::GetLastError() != ERROR_ALREADY_EXISTS) {
  }
  WindowsInstanceLock(const WindowsInstanceLock &) = delete;
  WindowsInstanceLock &operator=(const WindowsInstanceLock &) = delete;
  ~WindowsInstanceLock() override {
    if (mMutex != nullptr) {
      ::CloseHandle(mMutex);
    }
  }

  bool OwnsMutex() const {
    return mOwnsMutex;
  }

private:
  HANDLE mMutex;
  bool mOwnsMutex;
};

} // namespace

std::unique_ptr<SingleInstanceLock> AcquireSingleInstanceLock(const std::string &theName) {
  auto aLock = std::make_unique<WindowsInstanceLock>(theName + "_OnlyAllowOneCopyToRun_Mutex");
  if (!aLock->OwnsMutex()) {
    return nullptr;
  }
  return aLock;
}

} // namespace Sexy::Platform
