#include "Widget/CheatDialog.hpp"

#include <cctype>
#include <charconv>
#include <cstddef>
#include <cstdint>
#include <format>
#include <limits>
#include <memory>
#include <string_view>
#include <system_error>

#include "Common/ConstEnums.hpp"
#include "Common/GameConstants.hpp"
#include "Common/LawnCommon.hpp"
#include "Common/Resources.hpp"
#include "LawnApp.hpp"
#include "Save/PlayerInfo.hpp"
#include "SexyAppFramework/Common.hpp"
#include "SexyAppFramework/WidgetManager.hpp"
#include "System/Music.hpp"
#include "TodLib/TodCommon.hpp"
#include "Widget/ChallengeScreen.hpp"
#include "Widget/LawnDialog.hpp"

using namespace Sexy;

CheatDialog::CheatDialog(LawnApp *theApp)
    : LawnDialog(
          theApp, true, "CHEAT", "Enter New Level:", "", Dialog::BUTTONS_OK_CANCEL) {
  mVerticalCenterText = false;
  mLevelEditWidget = CreateEditWidget(0, this, this);
  mLevelEditWidget->mMaxChars = 12;
  mLevelEditWidget->AddWidthCheckFont(FONT_BRIANNETOD12, 220);

  std::string aCheatStr;
  if (mApp->mGameMode != GameMode::GAMEMODE_ADVENTURE) {
    aCheatStr = std::format("C{}", static_cast<int>(mApp->mGameMode));
  } else if (mApp->HasFinishedAdventure()) {
    aCheatStr = std::format("F{}", LawnApp::GetStageString(mApp->mPlayerInfo->GetLevel()));
  } else {
    aCheatStr = LawnApp::GetStageString(mApp->mPlayerInfo->GetLevel());
  }
  mLevelEditWidget->SetText(aCheatStr, true);

  CalcSize(110, 40);
}

int CheatDialog::GetPreferredHeight(int theWidth) {
  return LawnDialog::GetPreferredHeight(theWidth);
}

void CheatDialog::Resize(int theX, int theY, int theWidth, int theHeight) {
  LawnDialog::Resize(theX, theY, theWidth, theHeight);
  mLevelEditWidget->Resize(
      mContentInsets.mLeft + 12, mHeight - 155, mWidth - mContentInsets.mLeft - mContentInsets.mRight - 24, 28);
}

void CheatDialog::AddedToManager(WidgetManager *theWidgetManager) {
  LawnDialog::AddedToManager(theWidgetManager);
  AddWidget(mLevelEditWidget.get());
}

void CheatDialog::RemovedFromManager(WidgetManager *theWidgetManager) {
  LawnDialog::RemovedFromManager(theWidgetManager);
  RemoveWidget(mLevelEditWidget.get());
}

void CheatDialog::Draw(Graphics *g) {
  LawnDialog::Draw(g);
  DrawEditBox(g, mLevelEditWidget.get());
}

void CheatDialog::EditWidgetText(int /*theId*/, const std::string & /*theString*/) {
  ButtonDepress(ID_OK);
}

void CheatDialog::OnDialogResult(int theResult) {
  const bool anAccepted = theResult == ID_OK;
  if (anAccepted && !ApplyCheat()) {
    return;
  }

  auto *anApp = mApp;
  anApp->KillDialog(this);
  if (anAccepted) {
    anApp->mMusic->StopAllMusic();
    anApp->mBoardResult = BoardResult::BOARDRESULT_CHEAT;
    anApp->PreNewGame(anApp->mGameMode, false);
  }
}

bool CheatDialog::AllowChar(int /*theId*/, SexyChar theChar) {
  return (isdigit(static_cast<unsigned char>(theChar)) != 0) || theChar == '-' || theChar == 'c' || theChar == 'C' ||
         theChar == 'f' || theChar == 'F';
}

namespace {
bool ReadCheatNumber(std::string_view &theInput, int &theValue) {
  if (theInput.empty()) {
    return false;
  }
  const char *const anEnd = std::to_address(theInput.end());
  const auto [aNext, anError] = std::from_chars(std::to_address(theInput.begin()), anEnd, theValue);
  if (anError != std::errc{}) {
    return false;
  }
  theInput.remove_prefix(static_cast<std::size_t>(aNext - theInput.data()));
  return true;
}
} // namespace

bool CheatDialog::ApplyCheat() {
  std::string_view anInput = mLevelEditWidget->mString;
  const bool anIsChallenge = anInput.starts_with('c') || anInput.starts_with('C');
  const bool aFinishedAdventure = anInput.starts_with('f') || anInput.starts_with('F');
  if (anIsChallenge || aFinishedAdventure) {
    anInput.remove_prefix(1);
  }

  int aNumber = 0;
  int aLevel = -1;
  if (ReadCheatNumber(anInput, aNumber)) {
    if (anIsChallenge && anInput.empty()) {
      mApp->mGameMode = static_cast<GameMode>(ClampInt(aNumber, 0, NUM_CHALLENGE_MODES));
      return true;
    }
    if (!anIsChallenge && anInput.empty()) {
      aLevel = aNumber;
    } else if (!anIsChallenge && anInput.starts_with('-')) {
      anInput.remove_prefix(1);
      int aSubArea = 0;
      if (ReadCheatNumber(anInput, aSubArea) && anInput.empty()) {
        const auto aCombinedLevel = (static_cast<int64_t>(aNumber) - 1) * LEVELS_PER_AREA + aSubArea;
        if (aCombinedLevel > 0 && aCombinedLevel <= std::numeric_limits<int>::max()) {
          aLevel = static_cast<int>(aCombinedLevel);
        }
      }
    }
  }

  if (aLevel <= 0) {
    mApp->ShowDialog("Enter Level",
                     "Invalid Level. Do 'number' or 'area-subarea' or 'Cnumber' or 'Farea-subarea'.",
                     "OK",
                     Dialog::BUTTONS_FOOTER);
    return false;
  }

  mApp->mGameMode = GameMode::GAMEMODE_ADVENTURE;
  mApp->mPlayerInfo->SetLevel(aLevel);
  mApp->mPlayerInfo->mFinishedAdventure = aFinishedAdventure ? 1 : 0;
  mApp->WriteCurrentUserConfig();
  return true;
}
