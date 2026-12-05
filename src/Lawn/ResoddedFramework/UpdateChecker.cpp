#include "ResoddedFramework/UpdateChecker.hpp"

#include <array>
#include <charconv>
#include <cstddef>
#include <format>
#include <memory>
#include <optional>
#include <ranges>
#include <sstream>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>
#include <vector>

#include <rapidjson/document.h>
#include <rapidjson/reader.h>

#include "LawnApp.hpp"
#include "SexyAppFramework/Dialog.hpp"
#include "SexyAppFramework/HTTPTransfer.hpp"
#include "SexyAppFramework/KeyCodes.hpp"
#include "SexyAppFramework/ScrollbarWidget.hpp"
#include "SexyAppFramework/TextWidget.hpp"
#include "SexyAppFramework/Version.hpp"
#include "SexyAppFramework/WidgetManager.hpp"
#include "TodLib/TodStringFile.hpp"
#include "Widget/GameButton.hpp"
#include "Widget/LawnDialog.hpp"

namespace {

constexpr auto RELEASE_API = "https://api.github.com/repos/DublikuntMux/ReResodded/releases/latest";
constexpr auto DOWNLOAD_ROOT = "https://github.com/DublikuntMux/ReResodded/releases/download";
constexpr Sexy::DialogKey CHECKING_DIALOG{};

#ifdef _WIN32
#ifdef SEXY_IS_X64
constexpr auto RELEASE_ASSET = "ReResodded-windows-x64.zip";
#else
constexpr auto RELEASE_ASSET = "ReResodded-windows-x86.zip";
#endif
#else
constexpr auto RELEASE_ASSET = "ReResodded-linux-x64.tar.gz";
#endif

std::optional<Sexy::Version> ParseVersion(std::string_view theTag) {
  if (theTag.starts_with('v')) {
    theTag.remove_prefix(1);
  }

  std::array<int, 4> aParts{};
  std::size_t aCount = 0;
  for (const auto aPart : theTag | std::views::split('.')) {
    if (aCount == aParts.size() || aPart.empty() || aPart.front() < '0' || aPart.front() > '9') {
      return std::nullopt;
    }
    const std::string_view aText(aPart);
    const char *const anEnd = std::to_address(aText.end());
    const auto [aNext, anError] = std::from_chars(std::to_address(aText.begin()), anEnd, aParts[aCount]);
    if (anError != std::errc{} || aNext != anEnd) {
      return std::nullopt;
    }
    ++aCount;
  }
  if (aCount < 3) {
    return std::nullopt;
  }

  return Sexy::Version(aParts[0], aParts[1], aParts[2], aCount == 4 ? aParts[3] : -1);
}

bool IsNewerRelease(const Sexy::Version &theLatest) {
  auto aCurrent = LawnApp::gVersion;
  auto aLatest = theLatest;
  if (aCurrent.mBuildNumber == -1) {
    aCurrent.mBuildNumber = 0;
  }
  if (aLatest.mBuildNumber == -1) {
    aLatest.mBuildNumber = 0;
  }
  return aCurrent.IsOlderThan(aLatest);
}

std::string ReadString(const rapidjson::Value &theObject, const char *theKey) {
  if (!theObject.IsObject()) {
    return {};
  }
  const auto anEntry = theObject.FindMember(theKey);
  if (anEntry == theObject.MemberEnd() || !anEntry->value.IsString()) {
    return {};
  }
  return {anEntry->value.GetString(), anEntry->value.GetStringLength()};
}

std::string FindDownload(const rapidjson::Value &theRelease, const std::string &theTag) {
  const auto anAssets = theRelease.FindMember("assets");
  if (anAssets == theRelease.MemberEnd() || !anAssets->value.IsArray()) {
    return {};
  }

  auto anExpectedURL = std::format("{}/{}/{}", DOWNLOAD_ROOT, theTag, RELEASE_ASSET);
  for (const auto &anAsset : anAssets->value.GetArray()) {
    if (ReadString(anAsset, "name") == RELEASE_ASSET &&
        ReadString(anAsset, "browser_download_url") == anExpectedURL) {
      return anExpectedURL;
    }
  }
  return {};
}

class ReleaseDialog final : public LawnDialog {
public:
  ReleaseDialog(LawnApp &theApp, const Sexy::Version &theVersion, const std::string &theNotes, std::string theDownload)
      : LawnDialog(&theApp, true, TodStringTranslate("[UPDATE_AVAILABLE]") + " " + theVersion.ToString(),
                   "", "[DIALOG_BUTTON_OK]", theDownload.empty() ? BUTTONS_FOOTER : BUTTONS_YES_NO),
        mScrollBar(0, &mNotes) {
    if (!theDownload.empty()) {
      mLawnYesButton->SetLabel("[UPDATE_DOWNLOAD]");
      mLawnNoButton->SetLabel("[UPDATE_LATER]");
      SetResultHandler([&theApp, aDownload = std::move(theDownload)](int theResult) {
        if (theResult == ID_YES) {
          theApp.OpenURL(aDownload, false);
        }
      });
    }

    std::vector<std::string> aLines;
    if (!mLawnNoButton) {
      aLines.push_back(TodStringTranslate("[UPDATE_ASSET_UNAVAILABLE]"));
      aLines.emplace_back();
    }
    if (theNotes.empty()) {
      aLines.push_back(TodStringTranslate("[UPDATE_NO_NOTES]"));
    } else {
      std::istringstream aNotes(theNotes);
      for (std::string aLine; std::getline(aNotes, aLine);) {
        if (aLine.ends_with('\r')) {
          aLine.pop_back();
        }
        aLines.push_back(std::move(aLine));
      }
    }

    mNotes.mFont = mLinesFont.get();
    mNotes.mScrollbar = &mScrollBar;
    mNotes.mStickToBottom = false;
    mNotes.SetLines(std::move(aLines));
    mScrollBar.SetInvisIfNoScroll(true);
    CalcSize(340, 260);
  }

  void AddedToManager(Sexy::WidgetManager *theManager) override {
    LawnDialog::AddedToManager(theManager);
    AddWidget(&mNotes);
    AddWidget(&mScrollBar);
  }

  void RemovedFromManager(Sexy::WidgetManager *theManager) override {
    RemoveWidget(&mScrollBar);
    RemoveWidget(&mNotes);
    LawnDialog::RemovedFromManager(theManager);
  }

  void Resize(int theX, int theY, int theWidth, int theHeight) override {
    LawnDialog::Resize(theX, theY, theWidth, theHeight);
    constexpr int SCROLLBAR_WIDTH = 20;
    const int aTop = GetTop();
    const int aHeight = mLawnYesButton->mY - aTop - 12;
    const int aTextWidth = GetWidth() - SCROLLBAR_WIDTH;
    mNotes.Resize(GetLeft(), aTop, aTextWidth, aHeight);
    mScrollBar.ResizeScrollbar(GetLeft() + aTextWidth, aTop, SCROLLBAR_WIDTH, aHeight);
  }

  void MouseWheel(int theDelta) override {
    mScrollBar.SetValue(mScrollBar.mValue - theDelta * 3.0);
  }

  void KeyDown(Sexy::KeyCode theKey) override {
    if (theKey == Sexy::KeyCode::KEYCODE_UP || theKey == Sexy::KeyCode::KEYCODE_DOWN) {
      MouseWheel(theKey == Sexy::KeyCode::KEYCODE_UP ? 1 : -1);
    } else if (!mLawnNoButton && theKey == Sexy::KeyCode::KEYCODE_ESCAPE) {
      ButtonDepress(ID_OK);
    } else {
      LawnDialog::KeyDown(theKey);
    }
  }

private:
  Sexy::TextWidget mNotes;
  Sexy::ScrollbarWidget mScrollBar;
};

void ShowStatus(LawnApp &theApp, const char *theMessage) {
  theApp.ShowDialog("[UPDATE_TITLE]", theMessage, "[DIALOG_BUTTON_OK]", Sexy::Dialog::BUTTONS_FOOTER);
}

} // namespace

UpdateChecker::UpdateChecker() = default;
UpdateChecker::~UpdateChecker() = default;

void UpdateChecker::Start(LawnApp &theApp, bool theManual) {
  if (theApp.mDemo.IsPlaying() || theApp.mDemo.IsRecording()) {
    if (theManual) {
      ShowStatus(theApp, "[UPDATE_DEMO_UNAVAILABLE]");
    }
    return;
  }

  if (!mTransfer) {
    mTransfer = std::make_unique<Sexy::HTTPTransfer>();
    mTransfer->Get(RELEASE_API);
  }
  if (theManual && !mManual) {
    mManual = true;
    theApp.ShowDialog("[UPDATE_TITLE]", "[UPDATE_CHECKING]", "", Sexy::Dialog::BUTTONS_NONE,
                      {.mKey = &CHECKING_DIALOG});
  }
}

void UpdateChecker::Poll(LawnApp &theApp) {
  if (!mTransfer || (!mManual && (!theApp.mGameSelector || !theApp.mDialogList.empty()))) {
    return;
  }

  const int aResult = mTransfer->GetResultCode();
  if (aResult == Sexy::HTTPTransfer::RESULT_NOT_STARTED || aResult == Sexy::HTTPTransfer::RESULT_NOT_COMPLETED) {
    return;
  }

  auto aTransfer = std::move(mTransfer);
  const bool aManual = std::exchange(mManual, false);
  if (aManual) {
    theApp.KillDialog(CHECKING_DIALOG);
  }

  if (aResult == Sexy::HTTPTransfer::RESULT_NOT_FOUND) {
    if (aManual) {
      ShowStatus(theApp, "[UPDATE_NO_RELEASE]");
    }
    return;
  }

  if (aResult != Sexy::HTTPTransfer::RESULT_DONE) {
    if (aManual) {
      ShowStatus(theApp, "[UPDATE_CHECK_FAILED]");
    }
    return;
  }

  const auto aContent = aTransfer->GetContent();
  rapidjson::Document aRelease;
  if (!aContent.contains('\0')) {
    aRelease.Parse<rapidjson::kParseValidateEncodingFlag | rapidjson::kParseIterativeFlag>(aContent.data(), aContent.size());
  }
  const auto aTag = ReadString(aRelease, "tag_name");
  const auto aVersion = ParseVersion(aTag);
  if (!aVersion) {
    if (aManual) {
      ShowStatus(theApp, "[UPDATE_CHECK_FAILED]");
    }
    return;
  }

  if (!IsNewerRelease(*aVersion)) {
    if (aManual) {
      ShowStatus(theApp, "[UPDATE_CURRENT]");
    }
    return;
  }

  auto aDialog = std::make_unique<ReleaseDialog>(theApp, *aVersion, ReadString(aRelease, "body"), FindDownload(aRelease, aTag));
  LawnApp::CenterDialog(aDialog.get(), aDialog->mWidth, aDialog->mHeight);
  auto *aFocus = aDialog.get();
  theApp.AddDialog(std::move(aDialog));
  theApp.mWidgetManager->SetFocus(aFocus);
}
