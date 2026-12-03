#include "Gameplay/BoardTutorial.hpp"

#include <string>

#include "Common/ConstEnums.hpp"
#include "Gameplay/Board.hpp"
#include "Gameplay/Challenge.hpp"
#include "Gameplay/CursorObject.hpp"
#include "Gameplay/Cutscene.hpp"
#include "Gameplay/MessageWidget.hpp"
#include "LawnApp.hpp"
#include "Objects/PlantType.hpp"
#include "Objects/SeedPacket.hpp"
#include "Save/SaveContext.hpp"
#include "SexyAppFramework/Rect.hpp"
#include "TodLib/TodDebug.hpp"
#include "TodLib/TodParticle.hpp"

using namespace Sexy;

namespace {
bool gShownMoreSunTutorial = false;
} // namespace

/// @brief Initiate flags for the player
void BoardInitForPlayer() {
  gShownMoreSunTutorial = false;
}

BoardTutorial::BoardTutorial(Board &theBoard) : mBoard(theBoard) {
}

BoardTutorial::~BoardTutorial() = default;

void BoardTutorial::DisplayAdvice(const std::string &theAdvice, MessageStyle theMessageStyle, AdviceType theHelpIndex) {
  if (theHelpIndex < AdviceType::ADVICE_NONE || theHelpIndex >= AdviceType::NUM_ADVICE_TYPES) {
    theHelpIndex = AdviceType::ADVICE_NONE;
  }

  if (theHelpIndex != AdviceType::ADVICE_NONE) {
    if (mHelpDisplayed[theHelpIndex]) {
      return;
    }

    mHelpDisplayed[theHelpIndex] = true;
  }

  mAdvice->SetLabel(theAdvice, theMessageStyle);
  mHelpIndex = theHelpIndex;
}

void BoardTutorial::DisplayAdviceAgain(const std::string &theAdvice, MessageStyle theMessageStyle, AdviceType theHelpIndex) {
  if (static_cast<int>(theHelpIndex) >= 0 && theHelpIndex < AdviceType::NUM_ADVICE_TYPES) {
    mHelpDisplayed[theHelpIndex] = false;
  }
  DisplayAdvice(theAdvice, theMessageStyle, theHelpIndex);
}

void BoardTutorial::ClearAdviceImmediately() {
  ClearAdvice(AdviceType::ADVICE_NONE);
  mAdvice->mDuration = 0;
}

void BoardTutorial::ClearAdvice(AdviceType theHelpIndex) {
  if (theHelpIndex == AdviceType::ADVICE_NONE || theHelpIndex == mHelpIndex) {
    mAdvice->ClearLabel();
    mHelpIndex = AdviceType::ADVICE_NONE;
  }
}

void BoardTutorial::TutorialArrowShow(float theX, float theY) {
  TutorialArrowRemove();
  TodParticleSystem *aParticle = mBoard.mApp->AddTodParticle(
      theX, theY, Board::MakeRenderOrder(RenderLayer::RENDER_LAYER_UI_BOTTOM, 0, 3), ParticleEffect::PARTICLE_SEED_PACKET_PICK);
  mTutorialParticleID = mBoard.mApp->ParticleGetID(aParticle);
}

void BoardTutorial::TutorialArrowRemove() {
  mBoard.mApp->RemoveParticle(mTutorialParticleID);
  mTutorialParticleID = ParticleSystemID::PARTICLESYSTEMID_NULL;
}

void BoardTutorial::UpdateTutorial() {
  if (mTutorialTimer > 0) {
    mTutorialTimer--;
  }

  if (mTutorialState == TutorialState::TUTORIAL_LEVEL_1_PICK_UP_PEASHOOTER && mTutorialTimer == 0) {
    DisplayAdvice("[ADVICE_CLICK_PEASHOOTER]", MessageStyle::MESSAGE_STYLE_TUTORIAL_LEVEL1_STAY,
                  AdviceType::ADVICE_NONE);
    TutorialArrowShow(mBoard.mSeedBank->mX + mBoard.mSeedBank->mSeedPackets[0].mX, mBoard.mSeedBank->mY + mBoard.mSeedBank->mSeedPackets[0].mY);
    mTutorialTimer = -1;
  } else if (mTutorialState == TutorialState::TUTORIAL_LEVEL_2_PICK_UP_SUNFLOWER ||
             mTutorialState == TutorialState::TUTORIAL_LEVEL_2_PLANT_SUNFLOWER ||
             mTutorialState == TutorialState::TUTORIAL_LEVEL_2_REFRESH_SUNFLOWER) {
    if (mTutorialTimer == 0) {
      DisplayAdvice("[ADVICE_PLANT_SUNFLOWER2]", MessageStyle::MESSAGE_STYLE_TUTORIAL_LEVEL2,
                    AdviceType::ADVICE_NONE);
      mTutorialTimer = -1;
    } else if (mBoard.mWaves.mZombieCountDown == 750 && mBoard.mWaves.mCurrentWave == 0) {
      DisplayAdvice("[ADVICE_PLANT_SUNFLOWER3]", MessageStyle::MESSAGE_STYLE_TUTORIAL_LEVEL2,
                    AdviceType::ADVICE_NONE);
    }
  } else if ((mTutorialState == TutorialState::TUTORIAL_MORESUN_PICK_UP_SUNFLOWER ||
              mTutorialState == TutorialState::TUTORIAL_MORESUN_PLANT_SUNFLOWER ||
              mTutorialState == TutorialState::TUTORIAL_MORESUN_REFRESH_SUNFLOWER) &&
             (mTutorialTimer == 0)) {
    DisplayAdvice("[ADVICE_PLANT_SUNFLOWER5]", MessageStyle::MESSAGE_STYLE_TUTORIAL_LATER,
                  AdviceType::ADVICE_PLANT_SUNFLOWER5);
    mTutorialTimer = -1;
  }

  if (mBoard.mApp->IsFirstTimeAdventureMode() && mBoard.mLevel >= 3 && mBoard.mLevel != 5 && mBoard.mLevel <= 7 &&
      mTutorialState == TutorialState::TUTORIAL_OFF && mBoard.mWaves.mCurrentWave >= 5 && !gShownMoreSunTutorial &&
      mBoard.mSeedBank->mSeedPackets[1].CanPickUp() && mBoard.CountPlantByType(SeedType::Of<Plants::Sunflower>()) < 3) {
    TOD_ASSERT(!mBoard.ChooseSeedsOnCurrentLevel());
    DisplayAdvice("[ADVICE_PLANT_SUNFLOWER4]", MessageStyle::MESSAGE_STYLE_TUTORIAL_LATER_STAY,
                  AdviceType::ADVICE_NONE);
    gShownMoreSunTutorial = true;
    SetTutorialState(TutorialState::TUTORIAL_MORESUN_PICK_UP_SUNFLOWER);
    mTutorialTimer = 500;
  }
}

void BoardTutorial::SetTutorialState(TutorialState theTutorialState) {
  switch (theTutorialState) {
  case TutorialState::TUTORIAL_LEVEL_1_PICK_UP_PEASHOOTER:
    if (mBoard.mPlants.GetSize() == 0) {
      float const aPosX = mBoard.mSeedBank->mX + mBoard.mSeedBank->mSeedPackets[0].mX;
      float const aPosY = mBoard.mSeedBank->mY + mBoard.mSeedBank->mSeedPackets[0].mY;
      TutorialArrowShow(aPosX, aPosY);
      DisplayAdvice("[ADVICE_CLICK_SEED_PACKET]", MessageStyle::MESSAGE_STYLE_TUTORIAL_LEVEL1_STAY,
                    AdviceType::ADVICE_NONE);
    } else {
      DisplayAdvice("[ADVICE_ENOUGH_SUN]", MessageStyle::MESSAGE_STYLE_TUTORIAL_LEVEL1_STAY,
                    AdviceType::ADVICE_NONE);
      mTutorialTimer = 400;
    }
    break;

  case TutorialState::TUTORIAL_LEVEL_1_PLANT_PEASHOOTER:
    mTutorialTimer = -1;
    TutorialArrowRemove();
    if (mBoard.mPlants.GetSize() == 0) {
      DisplayAdvice("[ADVICE_CLICK_ON_GRASS]", MessageStyle::MESSAGE_STYLE_TUTORIAL_LEVEL1_STAY,
                    AdviceType::ADVICE_NONE);
    } else {
      ClearAdvice(AdviceType::ADVICE_NONE);
    }
    break;

  case TutorialState::TUTORIAL_LEVEL_1_REFRESH_PEASHOOTER:
    DisplayAdvice("[ADVICE_PLANTED_PEASHOOTER]", MessageStyle::MESSAGE_STYLE_TUTORIAL_LEVEL1_STAY,
                  AdviceType::ADVICE_NONE);
    mBoard.mBank.mSunCountDown = 400;
    break;

  case TutorialState::TUTORIAL_LEVEL_1_COMPLETED:
    DisplayAdvice("[ADVICE_ZOMBIE_ONSLAUGHT]", MessageStyle::MESSAGE_STYLE_TUTORIAL_LEVEL1,
                  AdviceType::ADVICE_NONE);
    mBoard.mWaves.mZombieCountDown = 99;
    mBoard.mWaves.mZombieCountDownStart = mBoard.mWaves.mZombieCountDown;
    break;

  case TutorialState::TUTORIAL_LEVEL_2_PICK_UP_SUNFLOWER:
  case TutorialState::TUTORIAL_MORESUN_PICK_UP_SUNFLOWER:
    TutorialArrowShow(mBoard.mSeedBank->mX + mBoard.mSeedBank->mSeedPackets[1].mX, mBoard.mSeedBank->mY + mBoard.mSeedBank->mSeedPackets[1].mY);
    break;

  case TutorialState::TUTORIAL_LEVEL_2_PLANT_SUNFLOWER:
  case TutorialState::TUTORIAL_LEVEL_2_REFRESH_SUNFLOWER:
  case TutorialState::TUTORIAL_MORESUN_PLANT_SUNFLOWER:
  case TutorialState::TUTORIAL_MORESUN_REFRESH_SUNFLOWER:
    TutorialArrowRemove();
    break;

  case TutorialState::TUTORIAL_LEVEL_2_COMPLETED:
    if (mBoard.mWaves.mCurrentWave == 0) {
      mBoard.mWaves.mZombieCountDown = 999;
      mBoard.mWaves.mZombieCountDownStart = mBoard.mWaves.mZombieCountDown;
    }
    break;

  case TutorialState::TUTORIAL_SLOT_MACHINE_PULL:
    DisplayAdvice("[ADVICE_SLOT_MACHINE_PULL]", MessageStyle::MESSAGE_STYLE_SLOT_MACHINE,
                  AdviceType::ADVICE_SLOT_MACHINE_PULL);
    break;

  case TutorialState::TUTORIAL_SLOT_MACHINE_COMPLETED:
    ClearAdvice(AdviceType::ADVICE_SLOT_MACHINE_PULL);
    break;

  case TutorialState::TUTORIAL_SHOVEL_PICKUP: {
    DisplayAdvice("[ADVICE_CLICK_SHOVEL]", MessageStyle::MESSAGE_STYLE_HINT_STAY, AdviceType::ADVICE_NONE);
    Rect const aShovelButtonRect = mBoard.mTools.GetShovelButtonRect();
    int const aPosX = aShovelButtonRect.mX + aShovelButtonRect.mWidth / 2 - 25;
    int const aPosY = aShovelButtonRect.mY + aShovelButtonRect.mHeight - 65;
    TutorialArrowShow(aPosX, aPosY);
    break;
  }

  case TutorialState::TUTORIAL_SHOVEL_DIG:
    DisplayAdvice("[ADVICE_CLICK_PLANT]", MessageStyle::MESSAGE_STYLE_HINT_STAY, AdviceType::ADVICE_NONE);
    TutorialArrowRemove();
    break;

  case TutorialState::TUTORIAL_SHOVEL_KEEP_DIGGING:
    DisplayAdvice("[ADVICE_KEEP_DIGGING]", MessageStyle::MESSAGE_STYLE_HINT_STAY, AdviceType::ADVICE_NONE);
    break;

  case TutorialState::TUTORIAL_SHOVEL_COMPLETED:
    ClearAdvice(AdviceType::ADVICE_NONE);
    mBoard.mCutScene->mCutsceneTime = 1500;
    mBoard.mCutScene->mCrazyDaveDialogStart = 2410;
    break;
  default:
    break;
  }

  mTutorialState = theTutorialState;
}

void BoardTutorial::UpdateFirstFrameTutorial() {
  if (mBoard.mMainCounter == 1 && mBoard.mApp->IsFirstTimeAdventureMode()) {
    if (mBoard.mLevel == 1) {
      SetTutorialState(TutorialState::TUTORIAL_LEVEL_1_PICK_UP_PEASHOOTER);
    } else if (mBoard.mLevel == 2) {
      SetTutorialState(TutorialState::TUTORIAL_LEVEL_2_PICK_UP_SUNFLOWER);
      DisplayAdvice("[ADVICE_PLANT_SUNFLOWER1]", MessageStyle::MESSAGE_STYLE_TUTORIAL_LEVEL2,
                    AdviceType::ADVICE_NONE);
      mTutorialTimer = 500;
    }
  }
}

void BoardTutorial::AdvanceTutorialAfterPlanting(SeedType theSeedType) {
  if (mTutorialState == TutorialState::TUTORIAL_LEVEL_1_PLANT_PEASHOOTER) {
    SetTutorialState(mBoard.mPlants.GetSize() >= 2 ? TutorialState::TUTORIAL_LEVEL_1_COMPLETED
                                                   : TutorialState::TUTORIAL_LEVEL_1_REFRESH_PEASHOOTER);
  } else if (mTutorialState == TutorialState::TUTORIAL_LEVEL_2_PLANT_SUNFLOWER) {
    int const aSunFlowersCount = mBoard.CountSunFlowers();
    bool const aPlantedSecondSunflower = theSeedType == SeedType::Of<Plants::Sunflower>() && aSunFlowersCount == 2;
    if (aPlantedSecondSunflower) {
      DisplayAdvice("[ADVICE_MORE_SUNFLOWERS]", MessageStyle::MESSAGE_STYLE_TUTORIAL_LEVEL2,
                    AdviceType::ADVICE_NONE);
    }

    if (!aPlantedSecondSunflower && aSunFlowersCount >= 3) {
      SetTutorialState(TutorialState::TUTORIAL_LEVEL_2_COMPLETED);
    } else if (!mBoard.mSeedBank->mSeedPackets[1].CanPickUp()) {
      SetTutorialState(TutorialState::TUTORIAL_LEVEL_2_REFRESH_SUNFLOWER);
    } else {
      SetTutorialState(TutorialState::TUTORIAL_LEVEL_2_PICK_UP_SUNFLOWER);
    }
  } else if (mTutorialState == TutorialState::TUTORIAL_MORESUN_PLANT_SUNFLOWER) {
    if (mBoard.CountSunFlowers() >= 3) {
      SetTutorialState(TutorialState::TUTORIAL_MORESUN_COMPLETED);
      DisplayAdvice("[ADVICE_PLANT_SUNFLOWER5]", MessageStyle::MESSAGE_STYLE_TUTORIAL_LATER,
                    AdviceType::ADVICE_PLANT_SUNFLOWER5);
      mTutorialTimer = -1;
    } else if (!mBoard.mSeedBank->mSeedPackets[1].CanPickUp()) {
      SetTutorialState(TutorialState::TUTORIAL_MORESUN_REFRESH_SUNFLOWER);
    } else {
      SetTutorialState(TutorialState::TUTORIAL_MORESUN_PICK_UP_SUNFLOWER);
    }
  }
}

void BoardTutorial::Sync(SaveContext &theContext) {
  SYNC(mTutorialState);
  SYNC(mTutorialParticleID);
  SYNC(mTutorialTimer);
  SYNC(mHelpDisplayed);
  SYNC(mHelpIndex);
  theContext.Sync("advice", *mAdvice);
}
