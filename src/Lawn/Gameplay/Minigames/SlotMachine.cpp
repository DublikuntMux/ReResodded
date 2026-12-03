#include "Gameplay/Minigames/SlotMachine.hpp"

#include <format>

#include "Common/ConstEnums.hpp"
#include "Common/LawnCommon.hpp"
#include "Common/Resources.hpp"
#include "Gameplay/Board.hpp"
#include "Gameplay/BoardWaves.hpp"
#include "Gameplay/Challenge.hpp"
#include "Gameplay/CursorObject.hpp"
#include "Gameplay/MessageWidget.hpp"
#include "Gameplay/Minigames/Minigame.hpp"
#include "Gameplay/ToolTipWidget.hpp"
#include "LawnApp.hpp"
#include "Objects/Coin.hpp"
#include "Objects/CoinType.hpp"
#include "Objects/Coins/UsableSeedPacket.hpp"
#include "Objects/PlantType.hpp"
#include "Objects/SeedPacket.hpp"
#include "SexyAppFramework/Graphics.hpp"
#include "SexyAppFramework/Rect.hpp"
#include "TodLib/Reanimator.hpp"
#include "TodLib/TodCommon.hpp"
#include "TodLib/TodFoley.hpp"
#include "TodLib/TodStringFile.hpp"

using namespace Sexy;

Rect SlotMachine::GetHandleRect() {
  return {mBoard->mSeedBank->mX + 473, mBoard->mSeedBank->mY, 55, 80};
}

void SlotMachine::Update() {
  int const aSunMoney = ClampInt(mBoard->mBank.mSunMoney, 0, 2000);
  if (aSunMoney >= SLOT_MACHINE_WINNING_SCORE - 100) {
    mBoard->mTutorial.DisplayAdvice("[ADVICE_ALMOST_THERE]", MessageStyle::MESSAGE_STYLE_HINT_FAST, AdviceType::ADVICE_ALMOST_THERE);
  }
  if (aSunMoney >= 2000) {
    mChallenge->SpawnLevelAward(4, 2);
    mBoard->mTutorial.ClearAdvice(AdviceType::ADVICE_NONE);
  }
  mBoard->mWaves.mProgressMeterWidth =
      TodAnimateCurve(0, SLOT_MACHINE_WINNING_SCORE, aSunMoney, 0, PROGRESS_METER_COUNTER, TodCurves::CURVE_LINEAR);

  if (!mBoard->mTutorial.mAdvice->IsBeingDisplayed()) {
    std::string const aMsg =
        TodReplaceNumberString("[ADVICE_SLOT_MACHINE_COLLECT_SUN]", "{SCORE}", SLOT_MACHINE_WINNING_SCORE);
    mBoard->mTutorial.DisplayAdvice(aMsg, MessageStyle::MESSAGE_STYLE_SLOT_MACHINE, AdviceType::ADVICE_SLOT_MACHINE_COLLECT_SUN);
  }

  if (mChallenge->mChallengeState != ChallengeState::STATECHALLENGE_SLOT_MACHINE_ROLLING) {
    if (!mBoard->mTutorial.mAdvice->IsBeingDisplayed() && !mBoard->mCompletion.HasLevelAwardDropped()) {
      mBoard->mTutorial.DisplayAdviceAgain("[ADVICE_SLOT_MACHINE_SPIN_AGAIN]", MessageStyle::MESSAGE_STYLE_SLOT_MACHINE,
                                           AdviceType::ADVICE_SLOT_MACHINE_SPIN_AGAIN);
    }
  } else if (mBoard->mSeedBank->mSeedPackets[0].mSlotMachineCountDown <= 0) {
    FinishSpin();
  }

  Reanimation *aHandleReanim = mApp->ReanimationTryToGet(mHandleReanimID);
  if (aHandleReanim) {
    aHandleReanim->Update();
  }
}

void SlotMachine::FinishSpin() {
  Reanimation *aHandleReanim = mApp->ReanimationTryToGet(mHandleReanimID);
  if (aHandleReanim) {
    aHandleReanim->PlayReanim("anim_return", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 0, 24.0f);
  }
  mChallenge->mChallengeState = ChallengeState::STATECHALLENGE_NORMAL;

  SeedType const aPacket1 = mBoard->mSeedBank->mSeedPackets[0].mPacketType;
  SeedType const aPacket2 = mBoard->mSeedBank->mSeedPackets[1].mPacketType;
  SeedType const aPacket3 = mBoard->mSeedBank->mSeedPackets[2].mPacketType;
  if (aPacket1 != aPacket2 || aPacket2 != aPacket3) {
    if (aPacket1 == aPacket2 || aPacket2 == aPacket3 || aPacket1 == aPacket3) {
      mApp->PlayFoley(FoleyType::FOLEY_ART_CHALLENGE);
      SeedType const aSeedType = (aPacket1 == aPacket2 || aPacket1 == aPacket3) ? aPacket1 : aPacket2;
      if (aSeedType == SeedType::Of<Packets::SlotMachineDiamond>()) {
        mBoard->mTutorial.DisplayAdvice("[ADVICE_SLOT_MACHINE_2_DIAMONDS]", MessageStyle::MESSAGE_STYLE_SLOT_MACHINE, AdviceType::ADVICE_NONE);
        mBoard->AddCoin(360, 85, CoinType::Of<Coins::Diamond>(), CoinMotion::COIN_MOTION_COIN);
      } else if (aSeedType == SeedType::Of<Packets::SlotMachineSun>()) {
        mBoard->mTutorial.DisplayAdvice("[ADVICE_SLOT_MACHINE_2_SUNS]", MessageStyle::MESSAGE_STYLE_SLOT_MACHINE, AdviceType::ADVICE_NONE);
        for (int i = 0; i < 4; i++) {
          mBoard->AddCoin(320 + i * 15, 85, CoinType::Of<Coins::Sun>(), CoinMotion::COIN_MOTION_COIN);
        }
      } else {
        mBoard->mTutorial.DisplayAdvice("[ADVICE_SLOT_MACHINE_2_OF_A_KIND]", MessageStyle::MESSAGE_STYLE_SLOT_MACHINE, AdviceType::ADVICE_NONE);
        auto *aCoin = mBoard->AddCoin<Coins::UsableSeedPacket>(360, 85, CoinMotion::COIN_MOTION_COIN);
        if (aCoin) {
          aCoin->mUsableSeedType = aSeedType;
        }
      }
    }
  } else {
    mApp->PlayFoley(FoleyType::FOLEY_ART_CHALLENGE);
    if (aPacket1 == SeedType::Of<Packets::SlotMachineDiamond>()) {
      mBoard->mTutorial.DisplayAdvice("[ADVICE_SLOT_MACHINE_DIAMOND_JACKPOT]", MessageStyle::MESSAGE_STYLE_SLOT_MACHINE, AdviceType::ADVICE_NONE);
      for (int i = 0; i < 5; i++) {
        mBoard->AddCoin(320 + i * 12, 85, CoinType::Of<Coins::Diamond>(), CoinMotion::COIN_MOTION_COIN);
      }
    } else if (aPacket1 == SeedType::Of<Packets::SlotMachineSun>()) {
      mBoard->mTutorial.DisplayAdvice("[ADVICE_SLOT_MACHINE_SUN_JACKPOT]", MessageStyle::MESSAGE_STYLE_SLOT_MACHINE, AdviceType::ADVICE_NONE);
      for (int i = 0; i < 20; i++) {
        mBoard->AddCoin(320 + i * 3, 85, CoinType::Of<Coins::Sun>(), CoinMotion::COIN_MOTION_COIN);
      }
    } else {
      mBoard->mTutorial.DisplayAdvice("[ADVICE_SLOT_MACHINE_3_OF_A_KIND]", MessageStyle::MESSAGE_STYLE_SLOT_MACHINE, AdviceType::ADVICE_NONE);
      for (int i = 0; i < 3; i++) {
        auto *aCoin = mBoard->AddCoin<Coins::UsableSeedPacket>(320 + i * 20, 85, CoinMotion::COIN_MOTION_COIN);
        if (aCoin) {
          aCoin->mUsableSeedType = aPacket1;
        }
      }
    }
  }
}

void SlotMachine::DrawBackdrop(Graphics *g) {
  if (mApp->mGameScene == GameScenes::SCENE_ZOMBIES_WON) {
    return;
  }

  Graphics aBoardParent = Graphics(*g);
  if (mRollCount < 3 && mBoard->mTools.mCursorObject->mCursorType == CursorType::CURSOR_TYPE_NORMAL &&
      mChallenge->mChallengeState != ChallengeState::STATECHALLENGE_SLOT_MACHINE_ROLLING && !mBoard->mCompletion.HasLevelAwardDropped()) {
    aBoardParent.SetColor(GetFlashingColor(mBoard->mMainCounter, 75));
    aBoardParent.SetColorizeImages(true);
  }
  aBoardParent.mTransX = mBoard->mSeedBank->mX - mBoard->mX - mApp->mScreenBounds.mX;
  aBoardParent.mTransY = mBoard->mSeedBank->mY - mBoard->mY;
  Reanimation *aHandleReanim = mApp->ReanimationTryToGet(mHandleReanimID);
  if (aHandleReanim) {
    aHandleReanim->Draw(&aBoardParent);
  }
}

bool SlotMachine::UpdateToolTip(int theX, int theY) {

  HitResult aHitResult;
  mBoard->mHitTest.MouseHitTest(theX, theY, &aHitResult);
  if (aHitResult.mObjectType != GameObjectType::OBJECT_TYPE_SLOT_MACHINE_HANDLE ||
      mBoard->mTools.mCursorObject->mCursorType != CursorType::CURSOR_TYPE_NORMAL ||
      mChallenge->mChallengeState != ChallengeState::STATECHALLENGE_NORMAL) {
    return false;
  }

  if (!mBoard->mBank.CanTakeSunMoney(25)) {
    mBoard->mTools.mToolTip->SetWarningText("[NOT_ENOUGH_SUN]");
  }

  Rect const aSlotMachineHandleRect = GetHandleRect();
  mBoard->mTools.mToolTip->SetLabel("[SLOT_MACHINE_PULL_TOOLTIP]");
  mBoard->mTools.mToolTip->SetPosition(aSlotMachineHandleRect.mX + 15, aSlotMachineHandleRect.mY + 65);
  mBoard->mTools.mToolTip->mVisible = true;
  mBoard->mTools.mToolTip->mCenter = true;
  return true;
}

SlotMachine::SlotMachine(Challenge &theChallenge) : Minigame(theChallenge) {
  if (!mApp->IsSlotMachineLevel()) {
    return;
  }

  Rect const aHandleRect = GetHandleRect();
  ReanimatorEnsureDefinitionLoaded(ReanimationType::REANIM_SLOT_MACHINE_HANDLE, true);
  Reanimation *aHandleReanim =
      mApp->AddReanimation(aHandleRect.mX - 377, aHandleRect.mY - 20, 0, ReanimationType::REANIM_SLOT_MACHINE_HANDLE);
  aHandleReanim->mIsAttachment = true;
  aHandleReanim->mAnimRate = 0;
  mHandleReanimID = mApp->ReanimationGetID(aHandleReanim);
}

void SlotMachine::StartLevel() {
  mBoard->mTutorial.SetTutorialState(TutorialState::TUTORIAL_SLOT_MACHINE_PULL);
}

bool SlotMachine::MouseDown(int /*x*/, int /*y*/, int /*theClickCount*/, HitResult *theHitResult) {
  if (theHitResult->mObjectType != GameObjectType::OBJECT_TYPE_SLOT_MACHINE_HANDLE ||
      mBoard->mTools.mCursorObject->mCursorType != CursorType::CURSOR_TYPE_NORMAL ||
      mChallenge->mChallengeState != ChallengeState::STATECHALLENGE_NORMAL) {
    return false;
  }

  if (mBoard->mBank.TakeSunMoney(25)) {
    for (int i = 0; i < 3; i++) {
      mBoard->mSeedBank->mSeedPackets[i].SlotMachineStart();
    }

    Reanimation *aHandleReanim = mApp->ReanimationTryToGet(mHandleReanimID);
    if (aHandleReanim) {
      aHandleReanim->PlayReanim("anim_pull", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 0, 36.0f);
    }

    mChallenge->mChallengeState = ChallengeState::STATECHALLENGE_SLOT_MACHINE_ROLLING;
    mBoard->mTutorial.SetTutorialState(TutorialState::TUTORIAL_SLOT_MACHINE_COMPLETED);
    mBoard->mTutorial.ClearAdvice(AdviceType::ADVICE_NONE);
    mRollCount++;
    mApp->PlaySample(Sexy::SOUND_SLOT_MACHINE);
  }
  return true;
}

std::string SlotMachine::GetProgressText() {
  return std::format("{} / {} {}", ClampInt(mBoard->mBank.mSunMoney, 0, SLOT_MACHINE_WINNING_SCORE), SLOT_MACHINE_WINNING_SCORE, TodStringTranslate("[SUN]"));
}
