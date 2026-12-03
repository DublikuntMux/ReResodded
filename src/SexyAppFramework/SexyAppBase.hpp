#pragma once

#include <array>
#include <atomic>
#include <cstdint>
#include <list>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <thread>

#include <ft2build.h>
#include <SDL3/SDL_events.h>
#include <SDL3/SDL_mouse.h>

#include "Buffer.hpp"
#include "ButtonListener.hpp"
#include "Demo.hpp"
#include "EnumUtils.hpp"
#include "Gamepad.hpp"
#include "Handles.hpp"
#include "Platform.hpp" // IWYU pragma: keep (for Windows API - do not remove)
#include "Properties.hpp"
#include "Rect.hpp"
#include "SharedImage.hpp"
#include "Version.hpp"
#include FT_FREETYPE_H

namespace Sexy {

class WidgetManager;
class Image;
class Widget;
class SoundManager;
class MusicInterface;
class HTTPTransfer;
class Dialog;
class Window;
class DebugOverlay;
namespace Platform {
class SingleInstanceLock;
}

class Registry;
class Renderer;
class ImGuiManager;

class ResourceManager;

class WidgetSafeDeleteInfo {
public:
  int mUpdateAppDepth;
  std::unique_ptr<Widget> mWidget;
};

using WidgetSafeDeleteList = std::list<WidgetSafeDeleteInfo>;
using ImageSet = std::set<Image *>;
using DialogMap = std::map<int, std::unique_ptr<Dialog>>;
using DialogList = std::list<Dialog *>;

using StringSexyStringMap = std::map<std::string, std::string>;
struct DeferredMessage {
  SDL_Event mEvent{};
  std::optional<std::string> mText;
};

using MessageList = std::list<DeferredMessage>;

inline constexpr int CURSOR_POINTER = 0;
inline constexpr int CURSOR_HAND = 1;
inline constexpr int CURSOR_DRAGGING = 2;
inline constexpr int CURSOR_TEXT = 3;
inline constexpr int CURSOR_CIRCLE_SLASH = 4;
inline constexpr int CURSOR_SIZEALL = 5;
inline constexpr int CURSOR_SIZENESW = 6;
inline constexpr int CURSOR_SIZENS = 7;
inline constexpr int CURSOR_SIZENWSE = 8;
inline constexpr int CURSOR_SIZEWE = 9;
inline constexpr int CURSOR_WAIT = 10;
inline constexpr int CURSOR_NONE = 11;
inline constexpr int CURSOR_CUSTOM = 12;
inline constexpr int NUM_CURSORS = 13;

inline constexpr int UPDATESTATE_MESSAGES = 0;
inline constexpr int UPDATESTATE_PROCESS_1 = 1;
inline constexpr int UPDATESTATE_PROCESS_2 = 2;
inline constexpr int UPDATESTATE_PROCESS_DONE = 3;

enum class
#ifdef __clang__
    [[clang::flag_enum]]
#endif
    SexyMessageBoxFlags : unsigned int {
      NONE = 0,
      MESSAGEBOX_ERROR = 0x00000001u,
      MESSAGEBOX_WARNING = 0x00000002u,
      MESSAGEBOX_INFORMATION = 0x00000004u,

      MESSAGEBOX_BUTTONS_LEFT_TO_RIGHT = 0x00000010u,
      MESSAGEBOX_BUTTONS_RIGHT_TO_LEFT = 0x00000020u,

      MESSAGEBOX_BTN_OK = 0x00000100u,
      MESSAGEBOX_BTN_CANCEL = 0x00000200u,
      MESSAGEBOX_BTN_YES = 0x00000400u,
      MESSAGEBOX_BTN_NO = 0x00000800u,

      MESSAGEBOX_OK_CANCEL = MESSAGEBOX_BTN_OK | MESSAGEBOX_BTN_CANCEL,
      MESSAGEBOX_YES_NO = MESSAGEBOX_BTN_YES | MESSAGEBOX_BTN_NO,
    };

template <>
inline constexpr bool ENABLE_BITMASK_OPERATORS<SexyMessageBoxFlags> = true;

class SexyAppBase : public ButtonListener {
public:
  uint32_t mRandSeed = 0;

  std::string mBuildDate;

  std::string mCompanyName;
  std::string mFullCompanyName;
  std::string mProdName = "Product";
  std::string mTitle = "SexyApp";
  std::string mChangeDirTo;

  int mRelaxUpdateBacklogCount = 0; // app doesn't try to catch up for this many frames
  Rect mPreferredSize{-1, -1, -1, -1};
  Rect mSavedWindowedSize{-1, -1, -1, -1};
  int mWidth = 1066;
  int mHeight = 600;
  // Width of the screen on each side of the mWidth x mHeight area that widgets are laid out in.
  int mSideWidth = 0;
  double mMusicVolume = 0.85;
  double mSfxVolume = 0.85;
  bool mCmdLineParsed = false;
  bool mSkipSignatureChecks = false;

  bool mOnlyAllowOneCopyToRun = true;
  std::unique_ptr<Platform::SingleInstanceLock> mSingleInstanceLock;
  bool mBetaValidate = false;
  std::array<uint8_t, 512> mAdd8BitMaxTable{};
  std::unique_ptr<WidgetManager> mWidgetManager;
  DialogMap mDialogMap;
  DialogList mDialogList;
  std::thread::id mPrimaryThreadId;
  bool mSEHOccured = false;
  bool mShutdown = false;
  bool mExitToTop = false;
  bool mIsWindowed = true;
  bool mIsPhysWindowed = true;
  bool mFullScreenWindow = false;
  bool mForceFullscreen = false;
  bool mForceWindowed = false;
  bool mInitialized = false;
  bool mProcessInTimer = false;
  uint32_t mTimeLoaded;
  std::unique_ptr<Window> mWindow;
  bool mIsScreenSaver = false;
  bool mAllowMonitorPowersave = true;
  bool mNoDefer = false;
  bool mFullScreenPageFlip = true; // should we page flip in fullscreen?
  bool mTabletPC = false;
  std::unique_ptr<MusicInterface> mMusicInterface;
  bool mReadFromRegistry = false;
  std::string mProductVersion;
  std::array<Image *, NUM_CURSORS> mCursorImages{};
  std::array<CursorHandle, SDL_SYSTEM_CURSOR_COUNT> mSystemCursors;
  std::array<CursorHandle, NUM_CURSORS> mCachedCursors;
  bool mIsOpeningURL = false;
  bool mShutdownOnURLOpen = false;
  std::string mOpeningURL;
  uint32_t mOpeningURLTime = 0;
  uint32_t mLastTimerTime = 0;
  uint32_t mLastBigDelayTime = 0;
  double mUnmutedMusicVolume = 0.0;
  double mUnmutedSfxVolume = 0.0;
  int mMuteCount = 0;
  int mAutoMuteCount = 0;
  bool mMuteOnLostFocus = true;
  ImageSet mImageSet;
  SharedImageMap mSharedImageMap;
  std::atomic<bool> mCleanupSharedImages = false;

  MessageList mDeferredMessages;

  int mNonDrawCount = 0;
  int mFrameTime = 10;

  FT_Library mFreeTypeLib = nullptr;
  std::unique_ptr<Renderer> mRenderer;
  std::unique_ptr<ImGuiManager> mImGuiManager;
  bool mIsDrawing = false;
  bool mLastDrawWasEmpty = false;
  bool mHasPendingDraw = true;
  double mPendingUpdatesAcc = 0.0;
  double mUpdateFTimeAcc = 0.0;
  uint32_t mLastTimeCheck = 0;
  uint32_t mLastTime = 0;
  uint32_t mLastUserInputTick = 0;

  int mSleepCount = 0;
  int mDrawCount = 0;
  int mUpdateCount = 0;
  int mUpdateAppState = 0;
  int mUpdateAppDepth = 0;
  double mUpdateMultiplier = 1;
  bool mPaused = false;
  uint32_t mLastDrawTick;
  uint32_t mNextDrawTick;
  int mStepMode = 0; // 0 = off, 1 = step, 2 = waiting for step

  int mCursorNum = CURSOR_POINTER;
  std::unique_ptr<SoundManager> mSoundManager;
  WidgetSafeDeleteList mSafeDeleteList;
  bool mMouseIn = false;
  bool mRunning = false;
  bool mActive = true;
  bool mMinimized = false;
  bool mPhysMinimized = false;
  bool mIsDisabled = false;
  bool mHasFocus = true;
  int mDrawTime = 0;
  std::unique_ptr<DebugOverlay> mDebugOverlay;
  int mScreenBltTime = 0;
  bool mAutoStartLoadingThread = true;
  bool mLoadingThreadStarted = false;
  std::atomic<bool> mLoadingThreadCompleted = false;
  bool mLoaded = false;
  bool mYieldMainThread = false;
  std::atomic<bool> mLoadingFailed = false;
  bool mCursorThreadRunning = false;
  bool mSysCursor = true;
  bool mCustomCursorsEnabled = false;
  bool mCustomCursorDirty = false;
  bool mLastShutdownWasGraceful = true;

  std::atomic<int> mNumLoadingThreadTasks = 0;
  std::atomic<int> mCompletedLoadingThreadTasks = 0;

  // For recording/playback of program control
  Demo mDemo{mUpdateCount};

  bool mDebugKeysEnabled = false;
  bool mEnableMaximizeButton = false;
  bool mCtrlDown = false;
  bool mAltDown = false;

  int mSyncRefreshRate = 100;
  bool mVSyncUpdates = false;
  bool mVSyncBroken = false;
  int mVSyncBrokenCount = 0;
  uint32_t mVSyncBrokenTestStartTick = 0;
  uint32_t mVSyncBrokenTestUpdates = 0;
  bool mWaitForVSync = true;
  bool mUserChanged3DSetting = false;
  uint32_t mMinVidMemory3D = 6;
  uint32_t mRecommendedVidMemory3D = 14;

  Rect mScreenBounds;

  Properties mProperties;
  std::unique_ptr<Registry> mRegistry;
  std::unique_ptr<ResourceManager> mResourceManager;

#if SEXY_USE_CONTROLLER

  int mNumGamepads = 0;
  std::array<std::unique_ptr<Gamepad>, MAX_GAMEPADS> mGamepads;
  bool mUsingGamepad = false;
  bool UsingGamepad() const {
    return mUsingGamepad;
  }

#endif

  static Version gVersion;

protected:
  void RehupFocus();
  void ClearKeysDown();
  bool ProcessDeferredMessages();
  void HandleEvent(const SDL_Event &theEvent);
  void HandleWindowEvent(const SDL_Event &theEvent);
  void HandleFocusEvent(bool theHasFocus);
  void HandleMouseMotionEvent(const SDL_MouseMotionEvent &theEvent);
  void HandleMouseButtonEvent(const SDL_MouseButtonEvent &theEvent);
  void HandleKeyEvent(const SDL_KeyboardEvent &theEvent);
  void HandleTextInputEvent(const SDL_TextInputEvent &theEvent);
#if SEXY_USE_CONTROLLER
  void HandleGamepadEvent(const SDL_Event &theEvent);
#endif
  bool IsMainWindowEvent(const SDL_Event &theEvent) const;
  bool MoveMouseTo(int &theX, int &theY);
  void RecordDemoEvent(const SDL_Event &theEvent);
  void RecordDemoMouseEvent(const SDL_Event &theEvent);
  void UpdateFTimeAcc();
  virtual bool Process(bool theAllowSleep);
  void InitDataFolder();
  void InitInputDevices();
  void CheckWindowFits();

  struct FrameTiming {
    bool mIsVSynched = false;
    double mFrameTime = 0.0; // in milliseconds
    double mUpdatesPerUpdateF = 1.0;
  };
  FrameTiming GetFrameTiming() const;
  void FinishFrameUpdates(double theUpdatesPerUpdateF);
  bool StartFrameUpdate(const FrameTiming &theTiming, uint32_t theTick);
  void FinishFrameUpdate(const FrameTiming &theTiming);
  void TestVSync(uint32_t theTick);

  virtual void UpdateFrames();
  virtual bool DoUpdateFrames();
  virtual void DoUpdateFramesF(float theFrac);
  virtual void MakeWindow();

  // Loading thread methods
  virtual void LoadingThreadCompleted();
  static void LoadingThreadProcStub(void *theArg);

  void WaitForLoadingThread() const;
  void ProcessSafeDeleteList();
  void RestoreScreenResolution();
  void DoExit(int theCode);

  void TakeScreenshot();
  void DumpProgramInfo() const;
  void ShowMemoryUsage();

  // Demo recording helpers
  void ProcessDemo();
  void PlayDemoCommand(DemoCommand theCommand);
  void PlayShortDemoCommand(ShortDemoCommand theCommand);
  void PlayDemoWindowSize(bool theIsMinimized);

public:
  SexyAppBase();
  ~SexyAppBase() override;

  void ButtonPress(int /*theId*/) override {
  }
  void ButtonPress(int theId, int /*theClickCount*/) override {
    ButtonPress(theId);
  }
  void ButtonDepress(int /*theId*/) override {
  }
  void ButtonDownTick(int /*theId*/) override {
  }
  void ButtonMouseEnter(int /*theId*/) override {
  }
  void ButtonMouseLeave(int /*theId*/) override {
  }
  void ButtonMouseMove(int /*theId*/, int /*theX*/, int /*theY*/) override {
  }

  // Common overrides:
  virtual void InitHook();
  virtual void ShutdownHook();
  virtual void LoadingThreadProc();
  virtual void WriteToRegistry();
  virtual void ReadFromRegistry();
  virtual std::unique_ptr<Dialog> NewDialog(int theDialogId,
                                            bool theIsModal,
                                            const std::string &theDialogHeader,
                                            const std::string &theDialogLines,
                                            const std::string &theDialogFooter,
                                            int theButtonMode);
  virtual void PreDisplayHook();
  virtual void EnforceCursor();

  // Public methods
  virtual void BeginPopup();
  virtual void EndPopup();
  virtual int MsgBox(const std::string &theText, const std::string &theTitle, SexyMessageBoxFlags theFlags);
  virtual void Popup(const std::string &theString);
  virtual void LogScreenSaverError(const std::string &theError);
  // Deletes the widget once no update that may still use it is running.
  virtual void SafeDeleteWidget(std::unique_ptr<Widget> theWidget);

  virtual void URLOpenFailed(const std::string &theURL);
  virtual void URLOpenSucceeded(const std::string &theURL);
  virtual bool OpenURL(const std::string &theURL, bool theShutdownOnOpen);
  virtual std::string GetProductVersionDLL(const std::string &thePath);

  virtual void SEHOccured();
  virtual std::string GetGameSEHInfo();
  virtual void Shutdown();

  virtual void DoParseCmdLine();
  virtual void ParseCmdLine(const std::string &theCmdLine);
  virtual void HandleCmdLineParam(const std::string &theParamName, const std::string &theParamValue);
  virtual void HandleNotifyGameMessage(
      int theType,
      int theParam); // for HWND_BROADCAST of mNotifyGameMessage (0-1000 are reserved for SexyAppBase for theType)
  virtual void HandleGameAlreadyRunning();

  virtual void Start();
  virtual void Init();
  virtual void PreRendererInitHook();
  virtual void PostRendererInitHook();
  virtual bool ChangeDirHook(const char *theIntendedPath);
  virtual void PlaySample(int theSoundNum);
  virtual void PlaySample(int theSoundNum, int thePan);

  virtual double GetMasterVolume();
  virtual double GetMusicVolume();
  virtual double GetSfxVolume();
  virtual bool IsMuted();

  virtual void SetMasterVolume(double theMasterVolume);
  virtual void SetMusicVolume(double theVolume);
  virtual void SetSfxVolume(double theVolume);
  virtual void Mute(bool theAutoMute);
  virtual void Unmute(bool theAutoMute);

  void StartLoadingThread();
  virtual double GetLoadingThreadProgress();

  void CopyToClipboard(const std::string &theString) const;
  static std::string GetClipboard();

  void SetCursor(int theCursorNum);
  int GetCursor() const;
  void EnableCustomCursors(bool theEnabled);
  virtual std::unique_ptr<Image> GetImage(const std::string &theFileName, bool theCommitBits);
  virtual SharedImageRef GetSharedImage(const std::string &theFileName,
                                        const std::string &theVariant,
                                        bool *theIsNew);

  void CleanSharedImages();
  void SetCursorImage(int theCursorNum, Image *theImage);

  void AddImage(Image *theImage);
  void RemoveImage(Image *theImage);
  // Frees the memory of the pixels of large images that can be loaded again when they are drawn.
  void ReleaseLargeImageBits();
  virtual void SwitchScreenMode();
  virtual void SwitchScreenMode(bool theWantWindowed, bool theForce);

  virtual Dialog *DoDialog(int theDialogId,
                           bool theIsModal,
                           const std::string &theDialogHeader,
                           const std::string &theDialogLines,
                           const std::string &theDialogFooter,
                           int theButtonMode);
  virtual Dialog *GetDialog(int theDialogId);
  virtual void AddDialog(int theDialogId, std::unique_ptr<Dialog> theDialog);
  void AddDialog(std::unique_ptr<Dialog> theDialog);
  virtual bool KillDialog(int theDialogId);
  virtual bool KillDialog(Dialog *theDialog);
  virtual int GetDialogCount();
  virtual void ModalOpen();
  virtual void ModalClose();
  void DialogButtonPress(int theDialogId, int theButtonId);
  void DialogButtonDepress(int theDialogId, int theButtonId);

  virtual void GotFocus();
  virtual void LostFocus();
  virtual bool IsAltKeyUsed();
  virtual bool DebugKeyDown(int theKey);
  virtual bool DebugKeyDownAsync(int theKey, bool theCtrlDown, bool theAltDown);
  virtual void CloseRequestAsync();
  // Is the game in "High Quality"
  // [DEPRECATED] Returns true
  // [DEPRECATED] Returns true
  void DemoSyncRefreshRate();
  virtual std::string NotifyCrashHook(); // return file name that you want to upload

  virtual bool DrawDirtyStuff();
  virtual void Redraw(Rect *theClipRect);

  // Properties access methods
  bool LoadProperties(const std::string &theFileName, bool theRequired);
  bool LoadProperties();
  virtual void InitPropertiesHook();

  // Resource access methods
  void LoadResourceManifest();
  void ShowResourceError(bool theDoExit = false);

  // File access methods
  bool WriteBufferToFile(const std::string &theFileName, const Buffer *theBuffer);
  bool ReadBufferFromFile(const std::string &theFileName, Buffer *theBuffer, bool theDontWriteToDemo = false); // UNICODE
  bool WriteBytesToFile(const std::string &theFileName, const void *theData, unsigned long theDataLen);
  bool FileExists(const std::string &theFileName);
  bool EraseFile(const std::string &theFileName) const;

  // Misc methods
  virtual void DoMainLoop();
  virtual bool UpdateAppStep(bool *theUpdated);
  virtual bool UpdateApp();
  int InitRenderer();

  int GetScreenWidth() const {
    return mWidth + 2 * mSideWidth;
  }

  void ClearUpdateBacklog(bool theRelaxForASecond = false);
  bool IsScreenSaver() const;
  virtual bool AppCanRestore();
};

extern SexyAppBase *gSexyAppBase;
}; // namespace Sexy
