#include "Gameplay/Minigames/LastStand.hpp"

#include <algorithm>
#include <string>

#include "Common/ConstEnums.hpp"
#include "Common/GameConstants.hpp"
#include "Common/Resources.hpp"
#include "Gameplay/Board.hpp"
#include "Gameplay/Challenge.hpp"
#include "Gameplay/MessageWidget.hpp"
#include "LawnApp.hpp"
#include "Objects/Plant.hpp"
#include "Objects/SeedPacket.hpp"
#include "TodLib/TodCommon.hpp"
#include "Widget/GameButton.hpp"

using namespace Sexy;

void LastStand::Update() {
  if (mBoard->mCompletion.mNextSurvivalStageCounter == 0 && mChallenge->mChallengeState == ChallengeState::STATECHALLENGE_NORMAL &&
      mBoard->mStoreButton->mBtnNoDraw) {
    GameButton *aButton = mBoard->mStoreButton.get();
    aButton->mBtnNoDraw = false;
    aButton->mDisabled = false;

    if (mChallenge->mSurvivalStage == 0) {
      aButton->SetLabel("[START_ONSLAUGHT]");
      aButton->Resize(300, 559, 210, 46);
    } else {
      aButton->SetLabel("[CONTINUE_ONSLAUGHT]");
      aButton->Resize(270, 559, 257, 46);
    }
  }

  if (mChallenge->mChallengeState == ChallengeState::STATECHALLENGE_LAST_STAND_ONSLAUGHT && mApp->mGameScene == GameScenes::SCENE_PLAYING) {
    mChallenge->mChallengeStateCounter++;
  }
}

void LastStand::CompletedStage() {
  mApp->PlaySample(Sexy::SOUND_HUGE_WAVE);
  mChallenge->mChallengeState = ChallengeState::STATECHALLENGE_NORMAL;
  mBoard->mSeedBank->RefreshAllPackets();

  for (Plant *aPlant : mBoard->Plants()) {
    if (aPlant->mState == PlantState::STATE_CHOMPER_DIGESTING || aPlant->mState == PlantState::STATE_COBCANNON_ARMING ||
        aPlant->mState == PlantState::STATE_MAGNETSHROOM_SUCKING || aPlant->mState == PlantState::STATE_MAGNETSHROOM_CHARGING) {
      aPlant->mStateCountdown = std::min(aPlant->mStateCountdown, 200);
    }
  }

  std::string const aFlagStr = LawnApp::Pluralize(mBoard->mCompletion.GetSurvivalFlagsCompleted(), "[ONE_FLAG]", "[COUNT_FLAGS]");
  std::string const aMsg = TodReplaceString("[SUCCESSFULLY_DEFENDED]", "{FLAGS}", aFlagStr);
  mBoard->mTutorial.DisplayAdvice(aMsg, MessageStyle::MESSAGE_STYLE_BIG_MIDDLE_FAST, AdviceType::ADVICE_NONE);

  mChallenge->mSurvivalStage++;
  mBoard->mCompletion.mLevelComplete = false;
  mBoard->mWaves.InitZombieWaves();
}

void LastStand::StartLevel() {
  if (mChallenge->mSurvivalStage == 0) {
    mBoard->mTutorial.DisplayAdvice(TodReplaceNumberString("[ADVICE_SURVIVE_FLAGS]", "{FLAGS}", LAST_STAND_FLAGS),
                                    MessageStyle::MESSAGE_STYLE_BIG_MIDDLE_FAST, AdviceType::ADVICE_SURVIVE_FLAGS);
  }
}

bool LastStand::UpdateZombieSpawning() {
  return mChallenge->mChallengeState != ChallengeState::STATECHALLENGE_LAST_STAND_ONSLAUGHT;
}

void LastStand::StoreButtonClicked() {
  mChallenge->mChallengeState = ChallengeState::STATECHALLENGE_LAST_STAND_ONSLAUGHT;
  mBoard->mStoreButton->mBtnNoDraw = true;
  mBoard->mStoreButton->mDisabled = true;
  mBoard->mWaves.mZombieCountDown = 10;
  mBoard->mWaves.mZombieCountDownStart = 10;
}

std::string LastStand::GetGameOverMessage() {
  std::string const aFlagStr = LawnApp::Pluralize(mBoard->mCompletion.GetSurvivalFlagsCompleted(), "[ONE_FLAG]", "[COUNT_FLAGS]");
  return TodReplaceString("[LAST_STAND_DEATH_MESSAGE]", "{FLAGS}", aFlagStr);
}

void LastStand::StartNextStage() {
  mBoard->mTutorial.ClearAdvice(AdviceType::ADVICE_NONE);
}
