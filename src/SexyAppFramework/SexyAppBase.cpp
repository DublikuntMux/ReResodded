// #define SEXY_PERF_ENABLED
// #define SEXY_MEMTRACE

#include "SexyAppBase.hpp"

// Load Win32 through Platform.hpp before curl can include it.
// clang-format off
#include "Platform.hpp"
// clang-format on

#include <algorithm>
#include <array>
#include <atomic>
#include <charconv>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <filesystem>
#include <format>
#include <fstream>
#include <ios>
#include <limits>
#include <map>
#include <memory>
#include <mutex>
#include <optional>
#include <print>
#include <sstream>
#include <string>
#include <system_error>
#include <thread>
#include <utility>
#include <vector>

#include <SDL3/SDL.h>
#include <curl/curl.h>

#include "Common.hpp"
#include "Debug.hpp"
#include "DebugOverlay.hpp"
#include "Demo.hpp"
#include "Dialog.hpp"
#include "EnumUtils.hpp"
#include "ImGui/ImGuiManager.hpp"
#include "Image.hpp"
#include "ImageDump.hpp"
#include "KeyCodes.hpp"
#include "MTRand.hpp"
#include "MusicInterface.hpp"
#include "PerfTimer.hpp"
#include "PropertiesParser.hpp"
#include "Rect.hpp"
#include "Registry.hpp"
#include "Renderer.hpp"
#include "ResourceManager.hpp"
#include "SEHCatcher.hpp"
#include "SharedImage.hpp"
#include "SoundInstance.hpp"
#include "SoundManager.hpp"
#include "SysFont.hpp"
#include "Version.hpp"
#include "Widget.hpp"
#include "WidgetManager.hpp"
#include "Window.hpp"
#include <BuildInfo.hpp>
#include <ImageLib.hpp>
#include <PakInterface.hpp>

using namespace Sexy;

SexyAppBase *Sexy::gSexyAppBase = nullptr;

SEHCatcher Sexy::gSEHCatcher;

Version SexyAppBase::gVersion(BuildInfo::MAJOR, BuildInfo::MINOR, BuildInfo::PATCH, BuildInfo::BUILD);

//////////////////////////////////////////////////////////////////////////

SexyAppBase::SexyAppBase()
    : mTimeLoaded(static_cast<uint32_t>(SDL_GetTicks())),
      mLastDrawTick(static_cast<uint32_t>(Sexy::Platform::GetTicks())),
      mNextDrawTick(static_cast<uint32_t>(Sexy::Platform::GetTicks())) {
  gSexyAppBase = this;

#ifdef _DEBUG
  mOnlyAllowOneCopyToRun = false;
#endif

  // Extract product version
  std::string const aPath = std::filesystem::current_path().string();
  mProductVersion = SexyAppBase::GetProductVersionDLL(aPath);
  mChangeDirTo = GetFileDir(aPath);

  for (int i = 0; i < 256; i++) {
    mAdd8BitMaxTable[i] = i;
  }

  for (int i = 256; i < 512; i++) {
    mAdd8BitMaxTable[i] = 255;
  }

  // Set default strings.  Init could read in overrides from partner.xml
  mProperties.SetString("DIALOG_BUTTON_OK", "OK");
  mProperties.SetString("DIALOG_BUTTON_CANCEL", "CANCEL");

  mProperties.SetString("UPDATE_CHECK_TITLE", "Update Check");
  mProperties.SetString("UPDATE_CHECK_BODY", "Checking if there are any updates available for this product ...");

  mProperties.SetString("UP_TO_DATE_TITLE", "Up to Date");
  mProperties.SetString("UP_TO_DATE_BODY", "There are no updates available for this product at this time.");
  mProperties.SetString("NEW_VERSION_TITLE", "New Version");
  mProperties.SetString("NEW_VERSION_BODY",
                        "There is an update available for this product.  Would you like to visit the web site to download it?");

  mDemo.SetPrefix("popcap");
  mCompanyName = "PopCap";
  mFullCompanyName = "PopCap Games";
  mBuildDate = __DATE__ " " __TIME__;

  mRegistry = std::make_unique<Registry>();
  mDebugOverlay = std::make_unique<DebugOverlay>(*this);
  mWidgetManager = std::make_unique<WidgetManager>(this);
  mResourceManager = std::make_unique<ResourceManager>(this);

  mPrimaryThreadId = std::this_thread::get_id();

  Sexy::SEHCatcher::gApp = this;
}

SexyAppBase::~SexyAppBase() {
  SexyAppBase::Shutdown();
  WaitForLoadingThread();

  if (Renderer::gRenderingPreDrawError && !IsScreenSaver()) {
    auto aButtons = std::to_array<SDL_MessageBoxButtonData>({
        {SDL_MESSAGEBOX_BUTTON_RETURNKEY_DEFAULT, 0, "Yes"},
        {SDL_MESSAGEBOX_BUTTON_ESCAPEKEY_DEFAULT, 1, "No"},
    });
    SDL_MessageBoxData aMsgBoxData{};
    aMsgBoxData.flags = SDL_MESSAGEBOX_WARNING;
    std::string const aTitle =
        mCompanyName + " " + mProperties.GetString("HARDWARE_ACCEL_CONFIRMATION", "Hardware Acceleration Confirmation");
    std::string const aMessage =
        mProperties.GetString("HARDWARE_ACCEL_NOT_WORKING",
                              "Hardware Acceleration may not have been working correctly during this session.\n"
                              "If you noticed graphics problems, you may want to turn off Hardware Acceleration.\n"
                              "Would you like to keep Hardware Acceleration switched on?");
    aMsgBoxData.title = aTitle.c_str();
    aMsgBoxData.message = aMessage.c_str();
    aMsgBoxData.buttons = aButtons.data();
    aMsgBoxData.numbuttons = 2;
    int aResult = 0;
    SDL_ShowMessageBox(&aMsgBoxData, &aResult);

    if (aResult == 1) {
      mRegistry->WriteBoolean("Is3D", false);
    }
  }

  mRegistry->Flush();

  // Free any remaining queued SDL_EVENT_TEXT_INPUT strings
  mDeferredMessages.clear();

  for (auto &aDialog : mDialogMap) {
    mWidgetManager->RemoveWidget(aDialog.second.get());
    aDialog.second.reset();
  }
  mDialogMap.clear();
  mDialogList.clear();
  mSafeDeleteList.clear();

  // Everything below must be released in this order, before SDL itself shuts down.
#if SEXY_USE_CONTROLLER
  for (auto &aGamepad : mGamepads) {
    aGamepad.reset();
  }
#endif

  mWidgetManager.reset();
  mResourceManager.reset();
  mDebugOverlay.reset();

  auto aSharedImageItr = mSharedImageMap.begin();
  while (aSharedImageItr != mSharedImageMap.end()) {
    DebugAssert([&] { return aSharedImageItr->second.mRefCount == 0; });
    mSharedImageMap.erase(aSharedImageItr++);
  }

  curl_global_cleanup();

  if (mFreeTypeLib != nullptr) {
    FT_Done_FreeType(mFreeTypeLib);
    mFreeTypeLib = nullptr;
  }

  mImGuiManager.reset();
  mRenderer.reset();
  mMusicInterface.reset();
  mSoundManager.reset();

  if (mWindow != nullptr) {
    SDL_PropertiesID const aProps = SDL_GetWindowProperties(mWindow->mInternalWindow);
    SDL_SetPointerProperty(aProps, "sexyappframework.userdata", nullptr);
    mWindow.reset();
  }

  gSexyAppBase = nullptr;

  mDemo.Save(mProductVersion, mRandSeed);

  mSystemCursors = {};
  mCachedCursors = {};
  SDL_Quit();

  mSingleInstanceLock.reset();
}

bool SexyAppBase::IsScreenSaver() const {
  return mIsScreenSaver;
}

bool SexyAppBase::AppCanRestore() {
  return !mIsDisabled;
}

std::unique_ptr<Dialog> SexyAppBase::NewDialog(int theDialogId, bool theIsModal, const std::string &theDialogHeader,
                                               const std::string &theDialogLines, const std::string &theDialogFooter, int theButtonMode) {
  return std::make_unique<Dialog>(nullptr, nullptr, theDialogId, theIsModal, theDialogHeader, theDialogLines, theDialogFooter, theButtonMode);
}

Dialog *SexyAppBase::DoDialog(int theDialogId, bool theIsModal, const std::string &theDialogHeader,
                              const std::string &theDialogLines, const std::string &theDialogFooter, int theButtonMode) {
  KillDialog(theDialogId);

  std::unique_ptr<Dialog> aNewDialog = NewDialog(theDialogId, theIsModal, theDialogHeader, theDialogLines, theDialogFooter, theButtonMode);
  Dialog *aDialog = aNewDialog.get();

  AddDialog(theDialogId, std::move(aNewDialog));

  return aDialog;
}

Dialog *SexyAppBase::GetDialog(int theDialogId) {
  auto const anItr = mDialogMap.find(theDialogId);

  if (anItr != mDialogMap.end()) {
    return anItr->second.get();
  }

  return nullptr;
}

bool SexyAppBase::KillDialog(int theDialogId) {
  auto const anItr = mDialogMap.find(theDialogId);
  if (anItr == mDialogMap.end()) {
    return false;
  }

  std::unique_ptr<Dialog> aDialog = std::move(anItr->second);

  // set the result to something else so DoMainLoop knows that the dialog is gone
  // in case nobody else sets mResult
  if (aDialog->mResult == -1) {
    aDialog->mResult = 0;
  }

  auto const aListItr = std::ranges::find(mDialogList, aDialog.get());
  if (aListItr != mDialogList.end()) {
    mDialogList.erase(aListItr);
  }

  mDialogMap.erase(anItr);

  mWidgetManager->RemoveWidget(aDialog.get());

  if (aDialog->IsModal()) {
    ModalClose();
    mWidgetManager->RemoveBaseModal(aDialog.get());
  }

  SafeDeleteWidget(std::move(aDialog));
  return true;
}

bool SexyAppBase::KillDialog(Dialog *theDialog) {
  return KillDialog(theDialog->mId);
}

int SexyAppBase::GetDialogCount() {
  return static_cast<int>(mDialogMap.size());
}

void SexyAppBase::AddDialog(int theDialogId, std::unique_ptr<Dialog> theDialog) {
  KillDialog(theDialogId);

  Dialog *aDialog = theDialog.get();
  if (aDialog->mWidth == 0) {
    // Set the dialog position ourselves
    int const aWidth = mWidth / 2;
    aDialog->Resize((mWidth - aWidth) / 2, mHeight / 5, aWidth, aDialog->GetPreferredHeight(aWidth));
  }

  mDialogMap[theDialogId] = std::move(theDialog);
  mDialogList.push_back(aDialog);

  mWidgetManager->AddWidget(aDialog);
  if (aDialog->IsModal()) {
    mWidgetManager->AddBaseModal(aDialog);
    ModalOpen();
  }
}

void SexyAppBase::AddDialog(std::unique_ptr<Dialog> theDialog) {
  int const anId = theDialog->mId;
  AddDialog(anId, std::move(theDialog));
}

void SexyAppBase::ModalOpen() {
}

void SexyAppBase::ModalClose() {
}

void SexyAppBase::DialogButtonPress(int theDialogId, int theButtonId) {
  if (theButtonId == Dialog::ID_YES) {
    ButtonPress(2000 + theDialogId);
  } else if (theButtonId == Dialog::ID_NO) {
    ButtonPress(3000 + theDialogId);
  }
}

void SexyAppBase::DialogButtonDepress(int theDialogId, int theButtonId) {
  if (theButtonId == Dialog::ID_YES) {
    ButtonDepress(2000 + theDialogId);
  } else if (theButtonId == Dialog::ID_NO) {
    ButtonDepress(3000 + theDialogId);
  }
}

void SexyAppBase::GotFocus() {
}

void SexyAppBase::LostFocus() {
}

void SexyAppBase::URLOpenFailed(const std::string & /*theURL*/) {
  mIsOpeningURL = false;
}

void SexyAppBase::URLOpenSucceeded(const std::string & /*theURL*/) {
  mIsOpeningURL = false;

  if (mShutdownOnURLOpen) {
    Shutdown();
  }
}

bool SexyAppBase::OpenURL(const std::string &theURL, bool theShutdownOnOpen) {
  if ((!mIsOpeningURL) || (theURL != mOpeningURL)) {
    mShutdownOnURLOpen = theShutdownOnOpen;
    mIsOpeningURL = true;
    mOpeningURL = theURL;
    mOpeningURLTime = SDL_GetTicks();

    if (SDL_OpenURL(theURL.c_str())) {
      return true;
    }
    URLOpenFailed(theURL);
    return false;
  }

  return true;
}

std::string SexyAppBase::GetProductVersionDLL(const std::string &thePath) {
  return Sexy::Platform::GetExecutableVersion(thePath).value_or(std::string{});
}

void SexyAppBase::WaitForLoadingThread() const {
  while (mLoadingThreadStarted && (!mLoadingThreadCompleted)) {
    SDL_Delay(20);
  }
}

void SexyAppBase::SetCursorImage(int theCursorNum, Image *theImage) {
  if ((theCursorNum >= 0) && (theCursorNum < NUM_CURSORS)) {
    mCursorImages[theCursorNum] = theImage;
    mCachedCursors[theCursorNum].reset();
    EnforceCursor();
  }
}

void SexyAppBase::TakeScreenshot() {
  ClearUpdateBacklog();
  if (mRenderer == nullptr) {
    return;
  }

  // Get free image name
  std::string anImageDir = "screenshots";
  MkDir(anImageDir);
  anImageDir += '/';

  int aMaxId = 0;
  std::string const anImagePrefix = "image";

  std::string anImageName = anImageDir + anImagePrefix + std::format("{}", aMaxId);

  while (true) {
    anImageName = anImageDir + anImagePrefix + std::format("{}", aMaxId);

    if (!std::filesystem::exists(anImageName + ".png")) {
      break;
    }

    ++aMaxId;
  }

  // Write image
  const auto aPixels = mRenderer->CaptureFrameBuffer();
  ImageLib::WriteImage(anImageName, {mRenderer->mWidth, mRenderer->mHeight, 4, aPixels}, ".png");
}

void SexyAppBase::DumpProgramInfo() const {
  if (mLoadingThreadStarted && !mLoadingThreadCompleted) {
    return;
  }

  DumpImages(mImageSet, GetAppDataFolder() + "_dump");
}

double SexyAppBase::GetLoadingThreadProgress() {
  if (mLoaded) {
    return 1.0;
  }
  if (!mLoadingThreadStarted) {
    return 0.0;
  }
  const int aTotalTasks = mNumLoadingThreadTasks.load();
  if (aTotalTasks == 0) {
    return 0.0;
  }
  return std::min(mCompletedLoadingThreadTasks / static_cast<double>(aTotalTasks), 1.0);
}

void SexyAppBase::WriteToRegistry() {
  mRegistry->WriteInteger("MusicVolume", static_cast<int>(mMusicVolume * 100));
  mRegistry->WriteInteger("SfxVolume", static_cast<int>(mSfxVolume * 100));
  mRegistry->WriteInteger("Muted", (mMuteCount - mAutoMuteCount > 0) ? 1 : 0);
  mRegistry->WriteInteger("ScreenMode", mIsWindowed ? 0 : 1);
  mRegistry->WriteInteger("PreferredX", mPreferredSize.mX);
  mRegistry->WriteInteger("PreferredY", mPreferredSize.mY);
  mRegistry->WriteInteger("PreferredWidth", mPreferredSize.mWidth);
  mRegistry->WriteInteger("PreferredHeight", mPreferredSize.mHeight);
  mRegistry->WriteInteger("CustomCursors", mCustomCursorsEnabled ? 1 : 0);
  mRegistry->WriteInteger("InProgress", 0);
  mRegistry->WriteBoolean("WaitForVSync", mWaitForVSync);
  mRegistry->Flush();
}

void SexyAppBase::ReadFromRegistry() {
  mReadFromRegistry = true;

  int anInt = 0;
  if (mRegistry->ReadInteger("MusicVolume", anInt)) {
    mMusicVolume = anInt / 100.0;
  }

  if (mRegistry->ReadInteger("SfxVolume", anInt)) {
    mSfxVolume = anInt / 100.0;
  }

  if (mRegistry->ReadInteger("Muted", anInt)) {
    mMuteCount = anInt;
  }

  if (mRegistry->ReadInteger("ScreenMode", anInt)) {
    mIsWindowed = anInt == 0;
  }

  mRegistry->ReadInteger("PreferredX", mPreferredSize.mX);
  mRegistry->ReadInteger("PreferredY", mPreferredSize.mY);
  mRegistry->ReadInteger("PreferredWidth", mPreferredSize.mWidth);
  mRegistry->ReadInteger("PreferredHeight", mPreferredSize.mHeight);

  if (mRegistry->ReadInteger("CustomCursors", anInt)) {
    EnableCustomCursors(anInt != 0);
  }

  mRegistry->ReadBoolean("WaitForVSync", mWaitForVSync);

  if (mRegistry->ReadInteger("InProgress", anInt)) {
    mLastShutdownWasGraceful = anInt == 0;
  }

  if (!IsScreenSaver()) {
    mRegistry->WriteInteger("InProgress", 1);
    mRegistry->Flush();
  }
}

bool SexyAppBase::WriteBytesToFile(const std::string &theFileName, const void *theData, unsigned long theDataLen) {
  if (mDemo.IsPlaying()) {
    return !mDemo.ExpectCommand(DemoCommand::FILE_WRITE) || mDemo.mBuffer.ReadBoolean();
  }

  MkDir(GetFileDir(theFileName));
  std::ofstream aFile(theFileName, std::ios::binary);
  bool aSuccess = false;
  if (theDataLen <= static_cast<unsigned long>(std::numeric_limits<std::streamsize>::max())) {
    aSuccess = static_cast<bool>(aFile.write(static_cast<const char *>(theData), static_cast<std::streamsize>(theDataLen)));
  }

  if (mDemo.IsRecording()) {
    mDemo.WriteCommand(DemoCommand::FILE_WRITE);
    mDemo.mBuffer.WriteBoolean(aSuccess);
  }
  return aSuccess;
}

bool SexyAppBase::WriteBufferToFile(const std::string &theFileName, const Buffer *theBuffer) {
  return WriteBytesToFile(theFileName, theBuffer->GetDataPtr(), theBuffer->GetDataLen());
}

bool SexyAppBase::ReadBufferFromFile(const std::string &theFileName, Buffer *theBuffer, bool theDontWriteToDemo) {
  if (mDemo.IsPlaying() && !theDontWriteToDemo) {
    if (!mDemo.ExpectCommand(DemoCommand::FILE_READ) || !mDemo.mBuffer.ReadBoolean()) {
      return false;
    }

    const long aLen = mDemo.mBuffer.ReadLong();
    theBuffer->Clear();
    for (long i = 0; i < aLen; i++) {
      theBuffer->WriteByte(mDemo.mBuffer.ReadByte());
    }
    return true;
  }

  std::optional<std::vector<uint8_t>> aData = gPakInterface.ReadFile(theFileName);
  const bool aSuccess = aData && aData->size() <= INT32_MAX;
  if (aSuccess) {
    theBuffer->Clear();
    theBuffer->SetData(*aData);
  }

  if (mDemo.IsRecording() && !theDontWriteToDemo) {
    mDemo.WriteCommand(DemoCommand::FILE_READ);
    mDemo.mBuffer.WriteBoolean(aSuccess);
    if (aSuccess) {
      mDemo.mBuffer.WriteLong(static_cast<long>(aData->size()));
      mDemo.mBuffer.WriteBytes(aData->data(), static_cast<int>(aData->size()));
    }
  }
  return aSuccess;
}

bool SexyAppBase::FileExists(const std::string &theFileName) {
  if (mDemo.IsPlaying()) {
    return !mDemo.ExpectCommand(DemoCommand::FILE_EXISTS) || mDemo.mBuffer.ReadBoolean();
  }

  const bool anExists = gPakInterface.FileExists(theFileName);
  if (mDemo.IsRecording()) {
    mDemo.WriteCommand(DemoCommand::FILE_EXISTS);
    mDemo.mBuffer.WriteBoolean(anExists);
  }
  return anExists;
}

bool SexyAppBase::EraseFile(const std::string &theFileName) const {
  if (mDemo.IsPlaying()) {
    return true;
  }

  return std::filesystem::remove(theFileName);
}

void SexyAppBase::SEHOccured() {
  SetMusicVolume(0);
  mSEHOccured = true;
  EnforceCursor();
}

std::string SexyAppBase::GetGameSEHInfo() {
  const uint64_t aSecLoaded = (SDL_GetTicks() - mTimeLoaded) / 1000;

  std::string aTimeStr;
  aTimeStr = std::format("{:02}:{:02}:{:02}", (aSecLoaded / 60 / 60), (aSecLoaded / 60) % 60, aSecLoaded % 60);

  // c++20: replace with std::format
  std::ostringstream aInfoStream;
  aInfoStream << "Product: " << mProdName << "\r\n"
              << "Version: " << mProductVersion << "\r\n"
              << "Time Loaded" << aTimeStr << "\r\n"
              << "Fullscreen: " << (mIsWindowed ? "No" : "Yes") << "\r\n"
              << "Primary ThreadId:" << mPrimaryThreadId << "\r\n"
              << "Build Version: " << gVersion.ToString() << "\r\n"
              << "Build Date: " << mBuildDate << "\r\n";

  return aInfoStream.str();
}

void SexyAppBase::ShutdownHook() {
}

void SexyAppBase::Shutdown() {
  if (std::this_thread::get_id() != mPrimaryThreadId) {
    mLoadingFailed = true;
  } else if (!mShutdown) {
    mExitToTop = true;
    mShutdown = true;
    ShutdownHook();

    // Blah
    while (mCursorThreadRunning) {
      SDL_Delay(10);
    }

    if (mMusicInterface != nullptr) {
      mMusicInterface->StopAllMusic();
    }

    RestoreScreenResolution();

    if (mReadFromRegistry) {
      WriteToRegistry();
    }
  }
}

void SexyAppBase::RestoreScreenResolution() {
}

void SexyAppBase::DoExit(int theCode) {
  RestoreScreenResolution();
  exit(theCode);
}

void SexyAppBase::LogScreenSaverError(const std::string &theError) {
  static bool aFirstTime = true;
  std::array<char, 512> aBuf{};

  const char *aFlag = aFirstTime ? "w" : "a+";
  aFirstTime = false;

  const auto aCloseFile = [](std::FILE *theFile) { std::fclose(theFile); };
  const std::unique_ptr<std::FILE, decltype(aCloseFile)> aFile(std::fopen("ScrError.txt", aFlag), aCloseFile);
  if (aFile != nullptr) {
    std::time_t aNow = std::time(nullptr);
    std::tm aTm{};
    if (Sexy::Platform::LocalTime(aNow, aTm)) {
      std::strftime(aBuf.data(), aBuf.size(), "%H:%M:%S", &aTm);
    } else {
      aBuf[0] = '\0';
    }
    std::println(aFile.get(), "{} {} {}", theError, aBuf.data(), static_cast<unsigned long>(Sexy::Platform::GetTicks()));
  }
}

void SexyAppBase::BeginPopup() {
}

void SexyAppBase::EndPopup() {
  if (!mIsPhysWindowed) {
    mNoDefer = false;
  }

  ClearUpdateBacklog();
  ClearKeysDown();

  if (mWidgetManager->mDownButtons != 0) {
    mWidgetManager->DoMouseUps();
    Sexy::Platform::ReleaseMouseCapture();
  }
}

int SexyAppBase::MsgBox(const std::string &theText, const std::string &theTitle, SexyMessageBoxFlags theFlags) {
  if (IsScreenSaver()) {
    LogScreenSaverError(theText);
    return 0;
  }

  BeginPopup();

  std::vector<SDL_MessageBoxButtonData> aButtonVec;

  uint32_t aConvertedFlags = 0;
  if (HasFlag(theFlags, SexyMessageBoxFlags::MESSAGEBOX_ERROR)) {
    aConvertedFlags |= SDL_MESSAGEBOX_ERROR;
  } else if (HasFlag(theFlags, SexyMessageBoxFlags::MESSAGEBOX_WARNING)) {
    aConvertedFlags |= SDL_MESSAGEBOX_WARNING;
  } else {
    aConvertedFlags |= SDL_MESSAGEBOX_INFORMATION;
  }

  if (HasFlag(theFlags, SexyMessageBoxFlags::MESSAGEBOX_BUTTONS_RIGHT_TO_LEFT)) {
    aConvertedFlags |= SDL_MESSAGEBOX_BUTTONS_RIGHT_TO_LEFT;
  } else {
    aConvertedFlags |= SDL_MESSAGEBOX_BUTTONS_LEFT_TO_RIGHT;
  }

  if (HasFlag(theFlags, SexyMessageBoxFlags::MESSAGEBOX_BTN_OK)) {
    aButtonVec.push_back({SDL_MESSAGEBOX_BUTTON_RETURNKEY_DEFAULT, 1, "OK"});
  }
  if (HasFlag(theFlags, SexyMessageBoxFlags::MESSAGEBOX_BTN_CANCEL)) {
    aButtonVec.push_back({SDL_MESSAGEBOX_BUTTON_ESCAPEKEY_DEFAULT, 2, "Cancel"});
  }
  if (HasFlag(theFlags, SexyMessageBoxFlags::MESSAGEBOX_BTN_YES)) {
    aButtonVec.push_back({SDL_MESSAGEBOX_BUTTON_RETURNKEY_DEFAULT, 6, "Yes"});
  }
  if (HasFlag(theFlags, SexyMessageBoxFlags::MESSAGEBOX_BTN_NO)) {
    aButtonVec.push_back({SDL_MESSAGEBOX_BUTTON_ESCAPEKEY_DEFAULT, 7, "No"});
  }
  if (aButtonVec.empty()) {
    aButtonVec.push_back({SDL_MESSAGEBOX_BUTTON_RETURNKEY_DEFAULT, 1, "OK"});
  }

  SDL_MessageBoxData aMsgBoxData{};
  aMsgBoxData.window = nullptr;
  aMsgBoxData.flags = aConvertedFlags;
  aMsgBoxData.title = theTitle.c_str();
  aMsgBoxData.message = theText.c_str();
  aMsgBoxData.buttons = aButtonVec.data();
  aMsgBoxData.numbuttons = static_cast<int>(aButtonVec.size());
  int aResult = 0;
  SDL_ShowMessageBox(&aMsgBoxData, &aResult);

  EndPopup();

  return aResult;
}

void SexyAppBase::Popup(const std::string &theString) {
  if (IsScreenSaver()) {
    LogScreenSaverError(theString);
    return;
  }

  SDL_Window *aInternalWindow = nullptr;
  if (mWindow != nullptr) {
    aInternalWindow = mWindow->mInternalWindow;
  }

  BeginPopup();
  if (!mShutdown) {
    SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, mProperties.GetString("FATAL_ERROR", "FATAL ERROR").c_str(),
                             theString.c_str(), aInternalWindow);
  }

  EndPopup();
}

void SexyAppBase::SafeDeleteWidget(std::unique_ptr<Widget> theWidget) {
  mSafeDeleteList.push_back({mUpdateAppDepth, std::move(theWidget)});
}

void SexyAppBase::HandleNotifyGameMessage(int theType, int theParam) {
}

void SexyAppBase::RehupFocus() {
  bool const aWantHasFocus = mActive && !mMinimized;

  if (aWantHasFocus != mHasFocus) {
    mHasFocus = aWantHasFocus;

    if (mHasFocus) {
      if (mMuteOnLostFocus) {
        Unmute(true);
      }

      mWidgetManager->GotFocus();
      GotFocus();
    } else {
      if (mMuteOnLostFocus) {
        Mute(true);
      }

      mWidgetManager->LostFocus();
      LostFocus();

      Sexy::Platform::ReleaseMouseCapture();
      mWidgetManager->DoMouseUps();
    }
  }
}

void SexyAppBase::ClearKeysDown() {
  if (mWidgetManager != nullptr) // fix stuck alt-key problem
  {
    for (int aKeyNum = 0; aKeyNum < 0xFF; aKeyNum++) {
      mWidgetManager->mKeyDown[aKeyNum] = false;
    }
  }
  mCtrlDown = false;
  mAltDown = false;
}

void SexyAppBase::ShowMemoryUsage() {
  if (mLoadingThreadStarted && !mLoadingThreadCompleted) {
    return;
  }

  uint32_t aNumTextures = 0;
  uint32_t aUsed = 0;

  if (mRenderer != nullptr) {
    RenderingInfo const anInfo = Renderer::GetRenderingInfo();
    aNumTextures = anInfo.mNumTextures;
    aUsed = anInfo.mUsedVideoMemory;
  }

  auto anItr = mImageSet.begin();
  using FormatUsage = std::pair<int, int>;
  using FormatMap = std::map<PixelFormat, FormatUsage>;
  FormatMap aFormatMap;
  int aTextureMemory = 0;
  while (anItr != mImageSet.end()) {
    Image const *anImage = *anItr;
    if (anImage->mGPUData != nullptr) {
      TextureData const *aData = anImage->mGPUData.get();
      aTextureMemory += aData->mTexMemSize;

      FormatUsage &aUsage = aFormatMap[aData->mPixelFormat];
      aUsage.first++;
      aUsage.second += aData->mTexMemSize;
    }

    ++anItr;
  }

  std::string aStr;

  aStr += std::format("Num Images: {}\n", static_cast<int>(mImageSet.size()));
  aStr += std::format("Num Sounds: {}\n", mSoundManager ? mSoundManager->GetNumSounds() : 0);
  aStr += "Video Memory:\n";

  aStr += std::format("Used: {} KB\n", aUsed != UINT32_MAX ? CommaSeperate(static_cast<int>(aUsed / 1024)).c_str() : "N/A");

  aStr += std::format("Texture Memory: {} KB\n", CommaSeperate(aTextureMemory / 1024));
  aStr += std::format("Num Textures: {} \n\n", aNumTextures);

  FormatUsage aUsage = aFormatMap[PixelFormat::PIXEL_FORMAT_A8R8G8B8];
  aStr += std::format("A8R8G8B8: {} - {} KB\n", aUsage.first, CommaSeperate(aUsage.second / 1024));
  aUsage = aFormatMap[PixelFormat::PIXEL_FORMAT_A4R4G4B4];
  aStr += std::format("A4R4G4B4: {} - {} KB\n", aUsage.first, CommaSeperate(aUsage.second / 1024));

  MsgBox(aStr, "Video Stats", SexyMessageBoxFlags::MESSAGEBOX_BTN_OK);
  mLastTime = Sexy::Platform::GetTicks();
}

bool SexyAppBase::IsAltKeyUsed() {
  SDL_Keymod const mod = SDL_GetModState();
  return (mod & SDL_KMOD_ALT) != 0u;
}

bool SexyAppBase::DebugKeyDown(int theKey) {
  if (theKey == static_cast<int>(KeyCode::KEYCODE_F3)) {
    if (mWidgetManager->mKeyDown[static_cast<int>(KeyCode::KEYCODE_SHIFT)]) {
      mDebugOverlay->ShowNextMode();
    } else {
      mDebugOverlay->Toggle();
    }

    mWidgetManager->MarkAllDirty();
  } else if (theKey == static_cast<int>(KeyCode::KEYCODE_F8)) {
    ShowMemoryUsage();
    return true;
  } else if (theKey == static_cast<int>(KeyCode::KEYCODE_F10)) {
#ifndef RELEASEFINAL
    if (mWidgetManager->mKeyDown[static_cast<int>(KeyCode::KEYCODE_CONTROL)]) {
      if (mUpdateMultiplier == 0.25) {
        mUpdateMultiplier = 1.0;
      } else {
        mUpdateMultiplier = 0.25;
      }
    } else if (mWidgetManager->mKeyDown[static_cast<int>(KeyCode::KEYCODE_SHIFT)]) {
      mStepMode = 0;
      ClearUpdateBacklog();
    } else {
      mStepMode = 1;
    }
#endif

    return true;
  } else if (theKey == static_cast<int>(KeyCode::KEYCODE_F11)) {
    if (mWidgetManager->mKeyDown[static_cast<int>(KeyCode::KEYCODE_SHIFT)]) {
      DumpProgramInfo();
    } else {
      TakeScreenshot();
    }

    return true;
  } else if (theKey == static_cast<int>(KeyCode::KEYCODE_F2)) {
    bool const aIsPerfOn = !SexyPerf::IsPerfOn();
    if (aIsPerfOn) {
      ClearUpdateBacklog();
      SexyPerf::BeginPerf();
    } else {
      SexyPerf::EndPerf();
      MsgBox(SexyPerf::GetResults(), "Perf Results", SexyMessageBoxFlags::MESSAGEBOX_BTN_OK);
      ClearUpdateBacklog();
    }
  } else {
    return false;
  }

  return false;
}

bool SexyAppBase::DebugKeyDownAsync(int /*theKey*/, bool /*theCtrlDown*/, bool /*theAltDown*/) {
  return false;
}

void SexyAppBase::CloseRequestAsync() {
}

// return file name that you want to upload
std::string SexyAppBase::NotifyCrashHook() {
  return "";
}

void SexyAppBase::LoadingThreadProc() {
}

void SexyAppBase::LoadingThreadCompleted() {
}

void SexyAppBase::LoadingThreadProcStub(void *theArg) {
  auto *aSexyApp = static_cast<SexyAppBase *>(theArg);

  aSexyApp->LoadingThreadProc();

  std::print("[SexyAppFramework] - Resource Loading Time: {}\n", static_cast<int>(SDL_GetTicks() - aSexyApp->mTimeLoaded));

  aSexyApp->mLoadingThreadCompleted = true;
}

void SexyAppBase::StartLoadingThread() {
  if (!mLoadingThreadStarted) {
    mYieldMainThread = true;
    mLoadingThreadStarted = true;
    std::thread(LoadingThreadProcStub, this).detach();
  }
}

void SexyAppBase::ProcessSafeDeleteList() {
  MTAutoDisallowRand const aDisallowRand;

  auto anItr = mSafeDeleteList.begin();
  while (anItr != mSafeDeleteList.end()) {
    if (mUpdateAppDepth <= anItr->mUpdateAppDepth) {
      anItr = mSafeDeleteList.erase(anItr);
    } else {
      ++anItr;
    }
  }
}

int SexyAppBase::InitRenderer() {
  PreRendererInitHook();
  bool const aResult = mRenderer->Init();
  DemoSyncRefreshRate();
  if (aResult) {
    mScreenBounds.mX = (mWidth - mRenderer->mWidth) / 2;
    mScreenBounds.mY = (mHeight - mRenderer->mHeight) / 2;
    mScreenBounds.mWidth = mRenderer->mWidth;
    mScreenBounds.mHeight = mRenderer->mHeight;
    mRenderer->UpdateViewport();
    mWidgetManager->Resize(mScreenBounds, mRenderer->mPresentationRect);
    PostRendererInitHook();
  }

  if (aResult && mImGuiManager != nullptr) {
    mImGuiManager->Init();
  }

  return static_cast<int>(aResult);
}

void SexyAppBase::Start() {
  if (mShutdown) {
    return;
  }

  if (mAutoStartLoadingThread) {
    StartLoadingThread();
  }

  SDL_ShowWindow(mWindow->mInternalWindow);

  uint32_t const aStartTime = SDL_GetTicks();

  mRunning = true;
  mLastTime = aStartTime;
  mLastUserInputTick = aStartTime;
  mLastTimerTime = aStartTime;

  DoMainLoop();
  ProcessSafeDeleteList();

  mRunning = false;

  WaitForLoadingThread();

  std::print("[SexyAppFramework] - Seconds       = {:g}\n", (SDL_GetTicks() - aStartTime) / 1000.0);

  std::print("[SexyAppFramework] - Sleep Count   = {}\n", mSleepCount);

  std::print("[SexyAppFramework] - Update Count  = {}\n", mUpdateCount);

  std::print("[SexyAppFramework] - Draw Count    = {}\n", mDrawCount);

  std::print("[SexyAppFramework] - Draw Time     = {}\n", mDrawTime);

  std::print("[SexyAppFramework] - Screen Blt    = {}\n", mScreenBltTime);

  if (mDrawTime + mScreenBltTime > 0) {
    std::print("[SexyAppFramework] - Avg FPS       = {}\r\n", (mDrawCount * 1000) / (mDrawTime + mScreenBltTime));
  }

  WriteToRegistry();
}

bool SexyAppBase::LoadProperties(const std::string &theFileName, bool theRequired) {
  Buffer aBuffer;
  if (!ReadBufferFromFile(theFileName, &aBuffer)) {
    if (!theRequired) {
      return true;
    }
    Popup(mProperties.GetString("UNABLE_OPEN_PROPERTIES", "Unable to open properties file ") + theFileName);
    return false;
  }

  PropertiesParser aPropertiesParser(mProperties);

  // Load required language-file properties
  if (!aPropertiesParser.ParsePropertiesBuffer(aBuffer)) {
    Popup(aPropertiesParser.GetErrorText());
    return false;
  }
  return true;
}

bool SexyAppBase::LoadProperties() {
  // Load required language-file properties
  return LoadProperties("properties\\default.xml", true);
}

void SexyAppBase::LoadResourceManifest() {
  if (!mResourceManager->ParseResourcesFile("properties\\resources.xml")) {
    ShowResourceError(true);
  }
}

void SexyAppBase::ShowResourceError(bool theDoExit) {
  Popup(mResourceManager->GetErrorText());
  if (theDoExit) {
    DoExit(0);
  }
}

void SexyAppBase::DoParseCmdLine() {
  std::string const aCmdLine = Sexy::Platform::GetCommandLineArgs();
  if (!aCmdLine.empty()) {
    ParseCmdLine(aCmdLine);
  }
  mCmdLineParsed = true;
}

void SexyAppBase::ParseCmdLine(const std::string &theCmdLine) {
  // Command line example:  -play -demofile="game demo.dmo"
  // Results in HandleCmdLineParam("-play", ""); HandleCmdLineParam("-demofile", "game demo.dmo");
  std::string aCurParamName;
  std::string aCurParamValue;

  bool aInQuote = false;
  bool aOnValue = false;

  for (int i = 0; i < static_cast<int>(theCmdLine.length()); i++) {
    char const c = theCmdLine[i];
    bool aAtEnd = false;

    if (c == '"') {
      aInQuote = !aInQuote;

      if (!aInQuote) {
        aAtEnd = true;
      }
    } else if ((c == ' ') && (!aInQuote)) {
      aAtEnd = true;
    } else if (c == '=') {
      aOnValue = true;
    } else if (aOnValue) {
      aCurParamValue += c;
    } else {
      aCurParamName += c;
    }

    if (i == static_cast<int>(theCmdLine.length()) - 1) {
      aAtEnd = true;
    }

    if (aAtEnd && !aCurParamName.empty()) {
      HandleCmdLineParam(aCurParamName, aCurParamValue);
      aCurParamName = "";
      aCurParamValue = "";
      aOnValue = false;
    }
  }
}

void SexyAppBase::HandleCmdLineParam(const std::string &theParamName, const std::string &theParamValue) {
  if (theParamName == "-version") {
    // Just print version info and then quit

    std::string const aVersionString = "Product: " + mProdName + "\r\n" + "Version: " + mProductVersion + "\r\n" +
                                       "Build Version: " + gVersion.ToString() + "\r\n" + "Build Date: " + mBuildDate;

    MsgBox(aVersionString, "Version Info", SexyMessageBoxFlags::MESSAGEBOX_INFORMATION | SexyMessageBoxFlags::MESSAGEBOX_BTN_OK);
    DoExit(0);
  } else if (theParamName == "-play") {
    mDemo.SetPlaying();
  } else if (theParamName == "-record") {
    mDemo.SetRecording();
  } else if (theParamName == "-recnum" || theParamName == "-playnum") {
    int aNumber = 0;
    const char *const anEnd = theParamValue.data() + theParamValue.size();
    const auto aResult = std::from_chars(theParamValue.data(), anEnd, aNumber);
    if (aResult.ec != std::errc{} || aResult.ptr != anEnd) {
      aNumber = 0;
    }
    if (theParamName == "-recnum") {
      mDemo.RecordNumbered(aNumber > 0 ? aNumber : 5);
    } else {
      mDemo.PlayNumbered(std::max(aNumber, 1) - 1);
    }
  } else if (theParamName == "-demofile") {
    mDemo.SetFileName(theParamValue);
  } else if (theParamName == "-crash") {
    // Try to access NULL
    char *a = nullptr;
    *a = '!';
  } else if (theParamName == "-screensaver") {
    mIsScreenSaver = true;
  } else if (theParamName == "-changedir") {
    mChangeDirTo = theParamValue;
  } else {
    Popup(mProperties.GetString("INVALID_COMMANDLINE_PARAM", "Invalid command line parameter: ") + theParamName);
    DoExit(0);
  }
}

void SexyAppBase::PreDisplayHook() {
}

void SexyAppBase::PreRendererInitHook() {
}

void SexyAppBase::PostRendererInitHook() {
}

bool SexyAppBase::ChangeDirHook(const char * /*theIntendedPath*/) {
  return false;
}

void SexyAppBase::InitPropertiesHook() {
  // Load properties if we need to
  LoadProperties("properties/partner.xml", false);

  mProdName = mProperties.GetString("ProdName", mProdName);
  mIsWindowed = mProperties.GetBoolean("DefaultWindowed", mIsWindowed);

  std::string const aNewTitle = mProperties.GetString("Title", "");
  if (!aNewTitle.empty()) {
    mTitle = aNewTitle + " " + mProductVersion;
  }
}

void SexyAppBase::InitHook() {
}

void SexyAppBase::InitDataFolder() {
  std::string const aDataPath = GetAppDataFolder() + mFullCompanyName + "/" + mProdName;
  SetAppDataFolder(aDataPath + "/");
  MkDir(aDataPath);
  mDemo.ResolveFileName();
}

void SexyAppBase::InitInputDevices() {
  int aTouchDeviceLength = 0;
  SDL_TouchID *aDevicesDummy = SDL_GetTouchDevices(&aTouchDeviceLength);
  if (aTouchDeviceLength > 0) // check for tablet pc
  {
    mTabletPC = true;
    mFullScreenPageFlip = false; // so that tablet keyboard can show up
  } else {
    mTabletPC = false;
  }

  SDL_free(aDevicesDummy);

  for (int i = 0; i < SDL_SYSTEM_CURSOR_COUNT; i++) {
    mSystemCursors[i].reset(SDL_CreateSystemCursor(static_cast<SDL_SystemCursor>(i)));
  }
}

// Falls back to fullscreen if the window would not fit on the screen.
void SexyAppBase::CheckWindowFits() {
  SDL_DisplayID const aPrimaryDisplay = SDL_GetPrimaryDisplay();
  const SDL_DisplayMode *aMode = SDL_GetCurrentDisplayMode(aPrimaryDisplay);

  if (mIsWindowed && !mFullScreenWindow && aMode != nullptr &&
      (GetScreenWidth() >= aMode->w || mHeight >= aMode->h)) {
    mIsWindowed = false;
    mForceFullscreen = true;
  }
}

void SexyAppBase::Init() {
  SEHCatcher::gCrashMessage = "An unexpected error has occured!  Pressing 'Send Report' "
                              "will send us helpful debugging information that may help "
                              "us resolve this issue in the future.\n\n"
                              "Contact the developers so this issue can be fixed.";

  SEHCatcher::gSubmitErrorMessage =
      "Failed to redirect to issue page.  Please check your Internet connection.\n"
      "If you are on a dial-up connection, you may have to manually connect to your ISP.";

  SEHCatcher::gSubmitHost = "www.popcap.com";
  std::print("[SexyAppFramework] - Product: {}\n", mProdName);
  std::print("[SexyAppFramework] - BuildVersion: {}\n", gVersion.ToString());
  std::print("[SexyAppFramework] - BuildDate: {}\n", mBuildDate);

  mPrimaryThreadId = std::this_thread::get_id();

  if (mShutdown) {
    return;
  }

  if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMEPAD)) {
    DoExit(0);
  }

  mImGuiManager = std::make_unique<ImGuiManager>(this);

  if (FT_Init_FreeType(&mFreeTypeLib) != 0) {
    DoExit(0);
  }

  curl_global_init(CURL_GLOBAL_DEFAULT);

  InitDataFolder();
  InitPropertiesHook();
  ReadFromRegistry();

  if (!mCmdLineParsed) {
    DoParseCmdLine();
  }

  if (IsScreenSaver()) {
    mOnlyAllowOneCopyToRun = false;
  }

  InitInputDevices();

  // Change directory
  if (!mChangeDirTo.empty() && !ChangeDirHook(mChangeDirTo.c_str())) {
    std::error_code anError;
    std::filesystem::current_path(mChangeDirTo, anError);
    if (anError) {
      SDL_Log("Could not switch to the requested working directory: %s", anError.message().c_str());
    }
  }

  gPakInterface.AddPakFile("main.pak");

  if (mOnlyAllowOneCopyToRun) {
    mSingleInstanceLock = Sexy::Platform::AcquireSingleInstanceLock(mProdName);
    if (mSingleInstanceLock == nullptr) {
      HandleGameAlreadyRunning();
    }
  }

  mRandSeed = SDL_GetTicks();
  SRand(mRandSeed);

  // Set up demo recording stuff
  if (mDemo.IsPlaying()) {
    mRegistry->SetReadOnly(true);
    std::string anError;
    if (!mDemo.Load(mProductVersion, mRandSeed, anError)) {
      mDemo.Stop();
      Popup(anError);
      DoExit(0);
    }
    SRand(mRandSeed);
  }

  srand(SDL_GetTicks());

  // Let app do something before showing window, or switching to fullscreen mode
  // NOTE: Moved call to PreDisplayHook above mIsWindowed and GetSystemsMetrics
  // checks because the checks below use values that could change in PreDisplayHook.
  // PreDisplayHook must call mWidgetManager->Resize if it changes mWidth or mHeight.
  PreDisplayHook();

  mWidgetManager->Resize(Rect(0, 0, mWidth, mHeight), Rect(0, 0, mWidth, mHeight));

  CheckWindowFits();
  MakeWindow();

  if (mDemo.IsPlaying()) {
    mDemo.ExpectCommand(DemoCommand::VIDEO_DATA);
    mIsWindowed = mDemo.mBuffer.ReadBoolean();
    mSyncRefreshRate = mDemo.mBuffer.ReadByte();
  }

  if (mSoundManager == nullptr) {
    mSoundManager = std::make_unique<SoundManager>();
  }

  SetSfxVolume(mSfxVolume);

  mMusicInterface = std::make_unique<MusicInterface>(mSoundManager->GetMixer());

  SetMusicVolume(mMusicVolume);

  if (IsScreenSaver()) {
    SetCursor(CURSOR_NONE);
  }

  InitHook();

  mInitialized = true;
}

void SexyAppBase::HandleGameAlreadyRunning() {
  if (mOnlyAllowOneCopyToRun) {
    Popup("You can only run one instance of this game");
    DoExit(0);
  }
}

void SexyAppBase::CopyToClipboard(const std::string &theString) const {
  if (mDemo.IsPlaying()) {
    return;
  }

  SDL_SetClipboardText(theString.c_str());
}

std::string SexyAppBase::GetClipboard() {
  std::string aString;
  char *aText = SDL_GetClipboardText();
  if (aText != nullptr) {
    aString = aText;
    SDL_free(aText);
  }
  return aString;
}

void SexyAppBase::SetCursor(int theCursorNum) {
  mCursorNum = theCursorNum;
#if SEXY_USE_CONTROLLER
  if (mUsingGamepad) {
    return;
  }
#endif
  EnforceCursor();
}

int SexyAppBase::GetCursor() const {
  return mCursorNum;
}

void SexyAppBase::EnableCustomCursors(bool theEnabled) {
  mCustomCursorsEnabled = theEnabled;
  EnforceCursor();
}

std::unique_ptr<Image> SexyAppBase::GetImage(const std::string &theFileName, bool theCommitBits) {
  std::unique_ptr<ImageLib::Image> aLoadedImage = ImageLib::GetImage(theFileName, true);

  if (aLoadedImage == nullptr) {
    return nullptr;
  }

  std::unique_ptr<Image> anImage = std::make_unique<Image>(this);
  anImage->mFilePath = theFileName;
  anImage->SetBits(aLoadedImage->GetBits(), aLoadedImage->GetWidth(), aLoadedImage->GetHeight(), theCommitBits);
  if (!aLoadedImage->mIsAlphaOnly) { // its color is not in the file
    anImage->mFileBitsChangedCount = anImage->mBitsChangedCount;
  }

  return anImage;
}

void SexyAppBase::PlaySample(int theSoundNum) {
  if (!mSoundManager) {
    return;
  }

  SoundInstance *aSoundInstance = mSoundManager->GetSoundInstance(theSoundNum);
  if (aSoundInstance != nullptr) {
    aSoundInstance->Play(false, true);
  }
}

void SexyAppBase::PlaySample(int theSoundNum, int thePan) {
  if (!mSoundManager) {
    return;
  }

  SoundInstance *aSoundInstance = mSoundManager->GetSoundInstance(theSoundNum);
  if (aSoundInstance != nullptr) {
    aSoundInstance->SetPan(thePan);
    aSoundInstance->Play(false, true);
  }
}

bool SexyAppBase::IsMuted() {
  return mMuteCount > 0;
}

void SexyAppBase::Mute(bool theAutoMute) {
  mMuteCount++;
  if (theAutoMute) {
    mAutoMuteCount++;
  }

  SetMusicVolume(mMusicVolume);
  SetSfxVolume(mSfxVolume);
}

void SexyAppBase::Unmute(bool theAutoMute) {
  if (mMuteCount > 0) {
    mMuteCount--;
    if (theAutoMute) {
      mAutoMuteCount--;
    }
  }

  SetMusicVolume(mMusicVolume);
  SetSfxVolume(mSfxVolume);
}

double SexyAppBase::GetMusicVolume() {
  return mMusicVolume;
}

void SexyAppBase::SetMusicVolume(double theVolume) {
  mMusicVolume = theVolume;

  if (mMusicInterface != nullptr) {
    mMusicInterface->SetVolume((mMuteCount > 0) ? 0.0 : mMusicVolume);
  }
}

double SexyAppBase::GetSfxVolume() {
  return mSfxVolume;
}

void SexyAppBase::SetSfxVolume(double theVolume) {
  mSfxVolume = theVolume;

  if (mSoundManager != nullptr) {
    mSoundManager->SetVolume((mMuteCount > 0) ? 0.0 : mSfxVolume);
  }
}

double SexyAppBase::GetMasterVolume() {
  return mSoundManager->GetMasterVolume();
}

void SexyAppBase::SetMasterVolume(double theMasterVolume) {
  mSfxVolume = theMasterVolume;
  mSoundManager->SetMasterVolume(mSfxVolume);
}

void SexyAppBase::AddImage(Image *theImage) {
  if (mRenderer) {
    auto const aLock = std::scoped_lock(mRenderer->mCritSect);
    mImageSet.insert(theImage);
  } else {
    mImageSet.insert(theImage);
  }
}

void SexyAppBase::RemoveImage(Image *theImage) {
  if (mRenderer) {
    auto const aLock = std::scoped_lock(mRenderer->mCritSect);
    mImageSet.erase(theImage);
    mRenderer->RemoveImage(theImage);
  } else {
    mImageSet.erase(theImage);
  }
}

void SexyAppBase::ReleaseLargeImageBits() {
  constexpr int MIN_PIXELS = 256 * 256;
  auto const aLock = std::scoped_lock(mRenderer->mCritSect);
  for (Image *anImage : mImageSet) {
    if (anImage->mWidth * anImage->mHeight >= MIN_PIXELS) {
      anImage->ReleaseBits();
    }
  }
}

void SexyAppBase::DemoSyncRefreshRate() {
  mSyncRefreshRate = mRenderer->mRefreshRate;

  if (mDemo.IsRecording()) {
    mDemo.WriteCommand(DemoCommand::VIDEO_DATA);
    mDemo.mBuffer.WriteBoolean(mIsWindowed);
    auto const aByte = static_cast<uint8_t>(mSyncRefreshRate);
    mDemo.mBuffer.WriteByte(aByte);
  }
}

SharedImageRef SexyAppBase::GetSharedImage(const std::string &theFileName, const std::string &theVariant, bool *theIsNew) {
  std::string const anUpperFileName = StringToUpper(theFileName);
  std::string const anUpperVariant = StringToUpper(theVariant);

  std::pair<SharedImageMap::iterator, bool> aResultPair;
  SharedImageRef aSharedImageRef;

  {
    auto const aLock = std::scoped_lock(mRenderer->mCritSect);
    aResultPair = mSharedImageMap.try_emplace(SharedImageMap::key_type(anUpperFileName, anUpperVariant));
    aSharedImageRef = &aResultPair.first->second;
  }

  if (theIsNew != nullptr) {
    *theIsNew = aResultPair.second;
  }

  if (aResultPair.second) {
    // Pass in a '!' as the first char of the file name to create a new image
    if ((!theFileName.empty()) && (theFileName[0] == '!')) {
      aSharedImageRef.mSharedImage->mImage = std::make_unique<Image>(this);
    } else {
      aSharedImageRef.mSharedImage->mImage = GetImage(theFileName, false);
    }
  }

  return aSharedImageRef;
}

void SexyAppBase::CleanSharedImages() {
  if (!mCleanupSharedImages.load(std::memory_order_acquire) || mRenderer == nullptr) {
    return;
  }

  auto const aLock = std::scoped_lock(mRenderer->mCritSect);

  if (mCleanupSharedImages.exchange(false, std::memory_order_acq_rel)) {
    auto aSharedImageItr = mSharedImageMap.begin();
    while (aSharedImageItr != mSharedImageMap.end()) {
      if (aSharedImageItr->second.mRefCount == 0) {
        mSharedImageMap.erase(aSharedImageItr++);
      } else {
        ++aSharedImageItr;
      }
    }
  }
}
