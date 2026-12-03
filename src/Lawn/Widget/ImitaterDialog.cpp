#include "Widget/ImitaterDialog.hpp"

#include <memory>

#include "Common/ConstEnums.hpp"
#include "Common/GameConstants.hpp"
#include "Gameplay/ToolTipWidget.hpp"
#include "LawnApp.hpp"
#include "Objects/Plant.hpp"
#include "Objects/PlantType.hpp"
#include "Objects/SeedPacket.hpp"
#include "SexyAppFramework/SexyAppBase.hpp"
#include "SexyAppFramework/WidgetManager.hpp"
#include "TodLib/TodCommon.hpp"
#include "Widget/GameButton.hpp"
#include "Widget/LawnDialog.hpp"
#include "Widget/SeedChooserScreen.hpp"

using namespace Sexy;

ImitaterDialog::ImitaterDialog(LawnApp *theApp)
    : LawnDialog(theApp,
                 static_cast<int>(Dialogs::DIALOG_IMITATER),
                 true,
                 "[CHOOSE_SEED_TO_COPY]",
                 "",
                 "[DIALOG_BUTTON_OK]",
                 Dialog::BUTTONS_YES_NO) {
  CalcSize(IMITATER_DIALOG_WIDTH - mWidth, IMITATER_DIALOG_HEIGHT - mHeight);
  mToolTip = std::make_unique<ToolTipWidget>();
  mClip = false;
  mLawnYesButton->mBtnNoDraw = true;
  mLawnYesButton->mMouseVisible = false;
  mLawnNoButton->mBtnNoDraw = true;
  mLawnNoButton->mMouseVisible = false;
}

ImitaterDialog::~ImitaterDialog() = default;

SeedType ImitaterDialog::SeedHitTest(int x, int y) {
  for (SeedType aSeedType : SeedType::Range(SeedType::Of<Plants::Peashooter>(), SeedType::Of<Plants::GatlingPea>())) {
    if (mApp->SeedTypeAvailable(aSeedType)) {
      int aSeedX = 0;
      int aSeedY = 0;
      GetSeedPosition(aSeedType.GetIndex(), aSeedX, aSeedY);
      if (Rect(aSeedX, aSeedY, SEED_PACKET_WIDTH, SEED_PACKET_HEIGHT).Contains(x, y)) {
        return aSeedType;
      }
    }
  }
  return {};
}

void ImitaterDialog::UpdateCursor() {
  SeedType const aSeedType = SeedHitTest(mApp->mWidgetManager->mLastMouseX - mX, mApp->mWidgetManager->mLastMouseY - mY);
  if (aSeedType != SeedType() && !mApp->mSeedChooserScreen->SeedNotAllowedToPick(aSeedType)) {
    mApp->SetCursor(CURSOR_HAND);
  } else {
    mApp->SetCursor(CURSOR_POINTER);
  }
}

void ImitaterDialog::Update() {
  LawnDialog::Update();
  ShowToolTip();
  UpdateCursor();
}

void ImitaterDialog::GetSeedPosition(int theIndex, int &x, int &y) {
  x = (theIndex % 8) * (SEED_PACKET_WIDTH + 1) + mWidth / 2 - 210;
  y = (theIndex / 8) * (SEED_PACKET_HEIGHT + 1) + 112;
}

void ImitaterDialog::Draw(Graphics *g) {
  LawnDialog::Draw(g);
  for (SeedType const aSeedType : SeedType::Range(SeedType::Of<Plants::Peashooter>(), SeedType::Of<Plants::GatlingPea>())) {
    if (mApp->SeedTypeAvailable(aSeedType)) {
      int aSeedX = 0;
      int aSeedY = 0;
      GetSeedPosition(aSeedType.GetIndex(), aSeedX, aSeedY);
      bool const aGrayed = mApp->mSeedChooserScreen->SeedNotAllowedToPick(aSeedType) ||
                           (mApp->mSeedChooserScreen->SeedNotRecommendedToPick(aSeedType) != 0u);
      DrawSeedPacket(g, aSeedX, aSeedY, SeedType::Of<Plants::Imitater>(), aSeedType, 0, aGrayed ? 115 : 255, true, false);
    }
  }
  mToolTip->Draw(g);
}

void ImitaterDialog::ShowToolTip() {
  if (!mApp->mWidgetManager->mMouseIn || !mApp->mActive) {
    RemoveToolTip();
    return;
  }

  SeedType const aSeedType = SeedHitTest(mApp->mWidgetManager->mLastMouseX - mX, mApp->mWidgetManager->mLastMouseY - mY);
  if (aSeedType == SeedType()) {
    RemoveToolTip();
  } else if (aSeedType != mToolTipSeed) {
    RemoveToolTip();
    unsigned int const aRecFlags = mApp->mSeedChooserScreen->SeedNotRecommendedToPick(aSeedType);
    if (mApp->mSeedChooserScreen->SeedNotAllowedToPick(aSeedType)) {
      mToolTip->SetWarningText("[NOT_ALLOWED_ON_THIS_LEVEL]");
    } else if (aRecFlags != 0u) {
      if (TestBit(aRecFlags, NotRecommend::NOT_RECOMMENDED_NOCTURNAL)) {
        mToolTip->SetWarningText("[NOCTURNAL_WARNING]");
      } else {
        mToolTip->SetWarningText("[NOT_RECOMMENDED_FOR_LEVEL]");
      }
    } else {
      mToolTip->SetWarningText("");
    }
    mToolTip->SetTitle(Plant::GetNameString(SeedType::Of<Plants::Imitater>(), aSeedType));
    mToolTip->SetLabel(Plant::GetToolTip(aSeedType));

    int aSeedX = 0;
    int aSeedY = 0;
    GetSeedPosition(aSeedType.GetIndex(), aSeedX, aSeedY);
    mToolTip->mX = (SEED_PACKET_WIDTH - mToolTip->mWidth) / 2 + aSeedX;
    mToolTip->mY = SEED_PACKET_HEIGHT + aSeedY;
    mToolTip->mVisible = true;
    mToolTipSeed = aSeedType;
  }
}

void ImitaterDialog::RemoveToolTip() {
  mToolTip->mVisible = false;
  mToolTipSeed = SeedType();
}

void ImitaterDialog::MouseDown(int x, int y, int theClickCount) {
  SeedType const aSeedType = SeedHitTest(x, y);
  if (aSeedType != SeedType()) {
    SeedChooserScreen *aSeedChooser = mApp->mSeedChooserScreen.get();
    if (!aSeedChooser->SeedNotAllowedToPick(aSeedType)) {
      ChosenSeed &aImitater = aSeedChooser->mChosenSeeds[SeedType::Of<Plants::Imitater>()];
      aImitater.mSeedState = ChosenSeedState::SEED_IN_CHOOSER;
      aImitater.mImitaterType = aSeedType;
      aImitater.mX = aSeedChooser->mImitaterButton->mX;
      aImitater.mY = aSeedChooser->mImitaterButton->mY;
      aSeedChooser->ClickedSeedInChooser(aImitater);
      aSeedChooser->UpdateImitaterButton();
      mApp->KillDialog(mId);
    }
  } else {
    LawnDialog::MouseDown(x, y, theClickCount);
  }
}
