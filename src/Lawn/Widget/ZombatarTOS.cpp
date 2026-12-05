#include "Widget/ZombatarTOS.hpp"

#include <memory>

#include "Common/ConstEnums.hpp"
#include "Common/LawnCommon.hpp"
#include "Common/Resources.hpp"
#include "LawnApp.hpp"
#include "Save/PlayerInfo.hpp"
#include "SexyAppFramework/Checkbox.hpp"
#include "SexyAppFramework/Color.hpp"
#include "SexyAppFramework/KeyCodes.hpp"
#include "SexyAppFramework/Rect.hpp"
#include "SexyAppFramework/Slider.hpp"
#include "SexyAppFramework/WidgetManager.hpp"
#include "TodLib/TodCommon.hpp"
#include "TodLib/TodStringFile.hpp"
#include "Widget/GameButton.hpp"
#include "Widget/GameSelector.hpp"
#include "Widget/LawnDialog.hpp"
#include "Widget/ZombatarWidget.hpp"

using namespace Sexy;

ZombatarTOS::ZombatarTOS(LawnApp *theApp) : LawnDialog(theApp, true, "[ZOMBATAR_TOS_HEADER]", "", "", BUTTONS_NONE) {

  TodLoadResources("DelayLoad_Zombatar");
  mTOSSlider = std::make_unique<Slider>(IMAGE_ZOMBATAR_TOS_SLIDER, IMAGE_ZOMBATAR_TOS_SLIDER_THUMB, ZombatarTOS::ZOMBATAR_TOS_SLIDER, this);
  mTOSSlider->mHorizontal = false;
  mTOSSlider->SetValue(0);

  mBackButton = MakeNewButton(ZombatarTOS::ZOMBATAR_TOS_BACK, this, "", nullptr, Sexy::IMAGE_ZOMBATAR_BACK_BUTTON,
                              Sexy::IMAGE_ZOMBATAR_BACK_BUTTON_HIGHLIGHT, Sexy::IMAGE_ZOMBATAR_BACK_BUTTON_HIGHLIGHT);

  mAcceptButton = MakeNewButton(ZombatarTOS::ZOMBATAR_TOS_ACCEPT, this, "", nullptr, Sexy::IMAGE_ZOMBATAR_ACCEPT_BUTTON,
                                Sexy::IMAGE_ZOMBATAR_ACCEPT_BUTTON_HIGHLIGHT, Sexy::IMAGE_ZOMBATAR_ACCEPT_BUTTON_HIGHLIGHT);
  mAcceptButton->mDisabled = true;

  mTOSCheckbox = MakeNewCheckbox(ZombatarTOS::ZOMBATAR_TOS_CHECKBOX, this, false);

  CalcSize(110, 200);
}

ZombatarTOS::~ZombatarTOS() = default;

void ZombatarTOS::AddedToManager(Sexy::WidgetManager *theWidgetManager) {
  LawnDialog::AddedToManager(theWidgetManager);
  AddWidget(mTOSSlider.get());
  AddWidget(mBackButton.get());
  AddWidget(mAcceptButton.get());
  AddWidget(mTOSCheckbox.get());
}

void ZombatarTOS::RemovedFromManager(Sexy::WidgetManager *theWidgetManager) {
  LawnDialog::RemovedFromManager(theWidgetManager);
  RemoveWidget(mTOSSlider.get());
  RemoveWidget(mBackButton.get());
  RemoveWidget(mAcceptButton.get());
  RemoveWidget(mTOSCheckbox.get());
}

void ZombatarTOS::Resize(int theX, int theY, int theWidth, int theHeight) {
  LawnDialog::Resize(theX, theY, theWidth, theHeight);
  mTOSSlider->Resize(Rect(GetWidth() - 15, GetTop() + 5, 40, 135));
  mBackButton->Resize(GetLeft(), 340, Sexy::IMAGE_ZOMBATAR_BACK_BUTTON->mWidth, Sexy::IMAGE_ZOMBATAR_BACK_BUTTON->mHeight);
  mAcceptButton->Resize(GetWidth() - 60, 340, Sexy::IMAGE_ZOMBATAR_BACK_BUTTON->mWidth, Sexy::IMAGE_ZOMBATAR_BACK_BUTTON->mHeight);
  mTOSCheckbox->Resize(GetWidth() - 110, 335, 46, 45);
}

void ZombatarTOS::Draw(Graphics *g) {
  LawnDialog::Draw(g);
  g->PushState();
  g->ClipRect(Rect(GetLeft(), GetTop(), GetWidth(), mHeight - 260));
  TodDrawStringWrapped(g, "[ZOMBATAR_TOS]", Rect(GetLeft() + 10, static_cast<int>(GetTop() - mTOSSlider->mVal * 510), GetWidth() - 90, mHeight), Sexy::FONT_PICO129, Color(255, 255, 255), DrawStringJustification::DS_ALIGN_LEFT);
  g->PopState();
}

void ZombatarTOS::Update() {
  LawnDialog::Update();
}

void ZombatarTOS::ButtonPress(int /*theId*/, int /*theClickCount*/) {
  mApp->PlaySample(Sexy::SOUND_BUTTONCLICK);
}

void ZombatarTOS::KeyDown(KeyCode theKey) {
  if (theKey == KeyCode::KEYCODE_ESCAPE || theKey == KeyCode::KEYCODE_RETURN || theKey == KeyCode::KEYCODE_SPACE) {
    ButtonDepress(ZOMBATAR_TOS_BACK);
  }
}

void ZombatarTOS::ButtonDepress(int theId) {
  switch (theId) {
  case ZombatarTOS::ZOMBATAR_TOS_BACK:
    mApp->KillDialog(this);
    break;
  case ZombatarTOS::ZOMBATAR_TOS_ACCEPT:
    mApp->KillDialog(this);
    mApp->mGameSelector->ShowZombatar();
    mApp->mPlayerInfo->mAcceptedZombatarTOS = true;
    break;
  default:
    break;
  }
}

void ZombatarTOS::CheckboxChecked(int theId, bool theChecked) {
  if (theId == ZOMBATAR_TOS_CHECKBOX) {
    mAcceptButton->mDisabled = !theChecked;
  }
}
