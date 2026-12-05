#include "SEHCatcher.hpp"

#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <format>
#include <fstream>
#include <iterator>
#include <print>
#include <string>
#include <string_view>

#include <SDL3/SDL.h>
#include <SDL3/SDL_filesystem.h>
#include <SDL3_mixer/SDL_mixer.h>
#include <glad/glad.h>
#include <imgui.h>
#include <imgui_impl_sdl3.h>         //use SDL3 Renderer for the handler.
#include <imgui_impl_sdlrenderer3.h> //use SDL3 Renderer for the handler.

#include "Platform.hpp"
#include "SexyAppBase.hpp"

#ifdef _WIN32
#include <array>
#include <iomanip>
#include <ios>
#include <sstream>

#include "Demo.hpp"
#include <errhandlingapi.h>
#include <excpt.h>
#include <minwindef.h>
#include <processthreadsapi.h>
#include <winbase.h>
#include <winnt.h>
#endif

using namespace Sexy;

#ifdef _WIN32
LPTOP_LEVEL_EXCEPTION_FILTER SEHCatcher::gPreviousFilter;
#endif
SexyAppBase *SEHCatcher::gApp = nullptr;
bool SEHCatcher::gHasDemoFile = false;
bool SEHCatcher::gDebugError = false;
std::string SEHCatcher::gErrorTitle;
std::string SEHCatcher::gErrorText;
std::string SEHCatcher::gUserText;
std::string SEHCatcher::gUploadFileName;
bool SEHCatcher::gExiting = false;
bool SEHCatcher::gShowUI = true;
bool SEHCatcher::gAllowSubmit = true;

const char *SEHCatcher::gCrashMessage = "An unexpected error has occured!";
std::string SEHCatcher::gSubmitHost;
const char *SEHCatcher::gSubmitErrorMessage = "Failed to redirect to issue page.";

#ifdef _WIN32
namespace {

struct ExceptionDescription {
  DWORD mCode;
  const char *mMessage;
};

constexpr auto EXCEPTION_DESCRIPTIONS = std::to_array<ExceptionDescription>({
    {STATUS_SEGMENT_NOTIFICATION, "Segment Notification"},
    {STATUS_BREAKPOINT, "Breakpoint"},
    {STATUS_SINGLE_STEP, "Single step"},
    {STATUS_WAIT_0, "Wait 0"},
    {STATUS_ABANDONED_WAIT_0, "Abandoned Wait 0"},
    {STATUS_USER_APC, "User APC"},
    {STATUS_TIMEOUT, "Timeout"},
    {STATUS_PENDING, "Pending"},
    {STATUS_GUARD_PAGE_VIOLATION, "Guard Page Violation"},
    {STATUS_DATATYPE_MISALIGNMENT, "Data Type Misalignment"},
    {STATUS_ACCESS_VIOLATION, "Access Violation"},
    {STATUS_IN_PAGE_ERROR, "In Page Error"},
    {STATUS_NO_MEMORY, "No Memory"},
    {STATUS_ILLEGAL_INSTRUCTION, "Illegal Instruction"},
    {STATUS_NONCONTINUABLE_EXCEPTION, "Noncontinuable Exception"},
    {STATUS_INVALID_DISPOSITION, "Invalid Disposition"},
    {STATUS_ARRAY_BOUNDS_EXCEEDED, "Array Bounds Exceeded"},
    {STATUS_FLOAT_DENORMAL_OPERAND, "Float Denormal Operand"},
    {STATUS_FLOAT_DIVIDE_BY_ZERO, "Divide by Zero"},
    {STATUS_FLOAT_INEXACT_RESULT, "Float Inexact Result"},
    {STATUS_FLOAT_INVALID_OPERATION, "Float Invalid Operation"},
    {STATUS_FLOAT_OVERFLOW, "Float Overflow"},
    {STATUS_FLOAT_STACK_CHECK, "Float Stack Check"},
    {STATUS_FLOAT_UNDERFLOW, "Float Underflow"},
    {STATUS_INTEGER_DIVIDE_BY_ZERO, "Integer Divide by Zero"},
    {STATUS_INTEGER_OVERFLOW, "Integer Overflow"},
    {STATUS_PRIVILEGED_INSTRUCTION, "Privileged Instruction"},
    {STATUS_STACK_OVERFLOW, "Stack Overflow"},
    {STATUS_CONTROL_C_EXIT, "Ctrl+C Exit"},
});

} // namespace

#endif

SEHCatcher::SEHCatcher() noexcept {
#ifdef _WIN32
  gPreviousFilter = SetUnhandledExceptionFilter(UnhandledExceptionFilter);
#endif
}

SEHCatcher::~SEHCatcher() {
#ifdef _WIN32
  SetUnhandledExceptionFilter(gPreviousFilter);
#endif
}
#ifdef _WIN32
long __stdcall SEHCatcher::UnhandledExceptionFilter(LPEXCEPTION_POINTERS theException) {
  if (gApp != nullptr) {
    gApp->SEHOccured();
  }

  DoHandleDebugEvent(theException);

  if (!gDebugError) {
    SetErrorMode(SEM_NOGPFAULTERRORBOX);
  }

  return EXCEPTION_CONTINUE_SEARCH;
}
#endif

#ifdef _WIN32
void SEHCatcher::DoHandleDebugEvent(LPEXCEPTION_POINTERS theException) {
  const std::string anErrorTitle;
  std::string aDebugDump;

  ///////////////////////////
  // first name the exception
  std::string_view aMessage;
  for (const auto &aDescription : EXCEPTION_DESCRIPTIONS) {
    if (aDescription.mCode == theException->ExceptionRecord->ExceptionCode) {
      aMessage = aDescription.mMessage;
      break;
    }
  }

  std::ostringstream aExceptionInfo;

  if (!aMessage.empty()) {
    aExceptionInfo << "Exception: " << aMessage;
  } else {
    aExceptionInfo << "Unknown exception: ";
  }
  aExceptionInfo << std::hex;
  aExceptionInfo << "(code 0x" << theException->ExceptionRecord->ExceptionCode << ") ";
#ifdef SEXY_IS_X64
  aExceptionInfo << "at address 0x" << std::setw(16) << theException->ExceptionRecord->ExceptionAddress;
#endif
#ifdef SEXY_IS_X86
  aExceptionInfo << "at address 0x" << std::setw(8) << theException->ExceptionRecord->ExceptionAddress;
#endif
  aExceptionInfo << " in thread 0x" << GetCurrentThreadId() << "\r\n";

  aDebugDump += aExceptionInfo.str();

  aDebugDump += '\n';
#ifdef DEBUG
  aDebugDump += Sexy::Platform::CaptureStackTrace();
  aDebugDump += '\n';
#endif
  aDebugDump += GetSysInfo();

  if (gApp) {
    const std::string aGameSEHInfo = gApp->GetGameSEHInfo();
    if (!aGameSEHInfo.empty()) {
      aDebugDump += '\n';
      aDebugDump += aGameSEHInfo;
    }

    gApp->CopyToClipboard(aDebugDump);
  }

  WriteToFile(aDebugDump);

  if (gApp) {
    if (gApp->mDemo.IsRecording()) {
      // Make sure we have enough update block things in there to
      //  get to the final crashing update
      gApp->mDemo.WriteCommand(DemoCommand::IDLE);
      gApp->mDemo.Save(gApp->mProductVersion, gApp->mRandSeed);
      gUploadFileName = gApp->mDemo.GetFileName();
    }

    gHasDemoFile = gApp->mDemo.IsRecording();
    const std::string anUploadFile = gApp->NotifyCrashHook();
    if (!anUploadFile.empty()) {
      gUploadFileName = anUploadFile;
      gHasDemoFile = true;
    }

    gApp->mDemo.Stop();
  }

  if (gShowUI) {
    ShowErrorDialog(anErrorTitle, aDebugDump);
  } else {
    std::println(stderr, "[SexyAppFramework] - FATAL ERROR:\n{}", aDebugDump);
  }
}
#endif

std::string SEHCatcher::GetFilename(const std::string &thePath) {
  int const aLastSlash = std::max(static_cast<int>(thePath.rfind('\\')), static_cast<int>(thePath.rfind('/')));

  if (aLastSlash >= 0) {
    return thePath.substr(aLastSlash + 1);
  }
  return thePath;
}

void SEHCatcher::SEHWindowProc() {
  SDL_Event e;
  while (SDL_PollEvent(&e)) {
    if (e.type == SDL_EVENT_QUIT) {
      gExiting = true;
    }
    ImGui_ImplSDL3_ProcessEvent(&e);
  }
}

void SEHCatcher::WriteToFile(const std::string &theErrorText) {
  const char *aBasePath = SDL_GetBasePath();
  if (aBasePath == nullptr) {
    return;
  }

  const std::string_view aBasePathUtf8(aBasePath);
  const std::filesystem::path anExecutableDir(std::u8string(aBasePathUtf8.begin(), aBasePathUtf8.end()));
  std::ofstream aStream(anExecutableDir / "crash.txt");
  aStream << theErrorText.c_str() << '\n';
}

void SEHCatcher::ShowErrorDialog(const std::string &theErrorTitle, const std::string &theErrorText) {
  if (!theErrorTitle.empty()) {
    std::println(stderr, "[SexyAppFramework] - FATAL ERROR ({}):\n{}", theErrorTitle, theErrorText);
  } else {
    std::println(stderr, "[SexyAppFramework] - FATAL ERROR:\n{}", theErrorText);
  }

  gExiting = false;
  gErrorTitle = theErrorTitle;
  gErrorText = theErrorText;
  // ImGui based Crash Handler from PopLib
  ImGuiContext *aPrevCtx = ImGui::GetCurrentContext();
  SDL_Init(SDL_INIT_VIDEO);
  SDL_Window *aWindow = SDL_CreateWindow("Fatal Error", 600, 400, 0);
  SDL_Renderer *aRenderer = SDL_CreateRenderer(aWindow, nullptr);

  IMGUI_CHECKVERSION();
  ImGuiContext *aLocalImGuiCTX = ImGui::CreateContext();
  ImGui::SetCurrentContext(aLocalImGuiCTX);
  ImGuiIO &io = ImGui::GetIO();
  io.IniFilename = nullptr;
  ImGui::StyleColorsDark();

  ImGui_ImplSDL3_InitForSDLRenderer(aWindow, aRenderer);
  ImGui_ImplSDLRenderer3_Init(aRenderer);

  // @ThePixelMoon: Oopsie!
  SDL_SetClipboardText(gErrorText.c_str()); // we're not lying.

  while (!gExiting) {
    SEHWindowProc();

    ImGui_ImplSDLRenderer3_NewFrame();
    ImGui_ImplSDL3_NewFrame();
    ImGui::NewFrame();

    int aWindowWidth = 0;
    int aWindowHeight = 0;
    SDL_GetWindowSize(aWindow, &aWindowWidth, &aWindowHeight);

    ImGui::SetNextWindowSize(ImVec2(aWindowWidth, aWindowHeight), ImGuiCond_Always);
    ImGui::SetNextWindowPos(ImGui::GetMainViewport()->GetCenter(), ImGuiCond_Always, ImVec2(0.5f, 0.5f));

    ImGui::Begin("An unexpected error has occurred!", nullptr,
                 static_cast<ImGuiWindowFlags>(static_cast<unsigned int>(ImGuiWindowFlags_NoResize) | static_cast<unsigned int>(ImGuiWindowFlags_NoCollapse) | static_cast<unsigned int>(ImGuiWindowFlags_NoMove) | static_cast<unsigned int>(ImGuiWindowFlags_NoSavedSettings)));

    ImGui::TextWrapped("%s", gCrashMessage);
    ImGui::Spacing();

    float const aContentHeight = ImGui::GetContentRegionAvail().y;
    float const aLogHeight = 180.0f;
    float const aButtonHeight = 30.0f;
    float const aSpacingE = 10.0f;
    float const aReservedBottom = aLogHeight + aButtonHeight + aSpacingE * 3;
    ImGui::Dummy(ImVec2(0.0f, aContentHeight - aReservedBottom));

    ImGui::BeginChild("ErrorDetails", ImVec2(0, 200), 1, ImGuiWindowFlags_HorizontalScrollbar);
    ImGui::TextWrapped("%s", gErrorText.c_str());
    ImGui::EndChild();

    ImGui::Spacing();

    float const aButtonWidth = 120.0f;
    float const aSpacing = ImGui::GetStyle().ItemSpacing.x;

    int const aNumButtons = 2;

    float const aTotalWidth = aNumButtons * aButtonWidth + (aNumButtons - 1) * aSpacing;
    float const aAvailWidth = ImGui::GetContentRegionAvail().x;
    float const aStartX = (aAvailWidth - aTotalWidth) * 0.5f;
    ImGui::SetCursorPosX(aStartX);

    if (ImGui::Button("Send Issue", ImVec2(aButtonWidth, 0))) {
      if (!SDL_OpenURL(gSubmitHost.c_str())) {
        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Error", gSubmitErrorMessage, aWindow);
      }

      gExiting = true;
    }
    ImGui::SameLine();
    if (ImGui::Button("Close Now", ImVec2(aButtonWidth, 0))) {
      gExiting = true;
    }

    ImGui::End();

    ImGui::Render();
    SDL_SetRenderDrawColor(aRenderer, 240, 240, 240, 255);
    SDL_RenderClear(aRenderer);
    ImGui_ImplSDLRenderer3_RenderDrawData(ImGui::GetDrawData(), aRenderer);
    SDL_RenderPresent(aRenderer);

    SDL_Delay(16);
  }
  ImGui_ImplSDLRenderer3_Shutdown();
  ImGui_ImplSDL3_Shutdown();

  ImGui::DestroyContext(aLocalImGuiCTX);
  if (aRenderer) {
    SDL_DestroyRenderer(aRenderer);
  }
  if (aWindow) {
    SDL_DestroyWindow(aWindow);
  }

  if (aPrevCtx) {
    ImGui::SetCurrentContext(aPrevCtx);
  }
}

std::string SEHCatcher::GetSysInfo() {
  std::string aDebugDump = Sexy::Platform::GetSystemInfo();

  if (gApp != nullptr) {
    aDebugDump += std::format("SDL - {}.{}.{}\r\n", SDL_MAJOR_VERSION, SDL_MINOR_VERSION, SDL_MICRO_VERSION);

    std::string aVersionString = "Unknown";
    if (const GLubyte *aGLVersion = glGetString(GL_VERSION)) {
      const auto *anEnd = std::ranges::find(aGLVersion, std::unreachable_sentinel, GLubyte{});
      aVersionString.assign(aGLVersion, anEnd);
    }
    aDebugDump += std::format("OpenGL - {}\r\n", aVersionString);
    int const aMixerVer = MIX_Version();
    aDebugDump += std::format("SDL_mixer - {}.{}.{}\r\n", SDL_VERSIONNUM_MAJOR(aMixerVer),
                              SDL_VERSIONNUM_MINOR(aMixerVer), SDL_VERSIONNUM_MICRO(aMixerVer));
  }

  return aDebugDump;
}
