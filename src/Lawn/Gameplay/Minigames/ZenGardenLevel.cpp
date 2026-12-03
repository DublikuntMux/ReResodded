#include "Gameplay/Minigames/ZenGardenLevel.hpp"

#include "Common/ConstEnums.hpp"
#include "Gameplay/Board.hpp"
#include "Gameplay/Challenge.hpp"
#include "Gameplay/ZenGarden.hpp"
#include "LawnApp.hpp"

using namespace Sexy;

void ZenGardenLevel::InitLevel() {
  mApp->mZenGarden->mGardenType = GardenType::GARDEN_MAIN;
  mApp->mZenGarden->ZenGardenInitLevel(false);
}

void ZenGardenLevel::Leave() {
  mApp->mZenGarden->LeaveGarden();
}

void ZenGardenLevel::DrawBackdrop(Graphics *g) {
  mApp->mZenGarden->DrawBackdrop(g);
}

bool ZenGardenLevel::MouseMove(int /*x*/, int /*y*/) {
  if (mApp->mActive) {
    if (mChallenge->mChallengeState == ChallengeState::STATECHALLENGE_ZEN_FADING) {
      mChallenge->mChallengeState = ChallengeState::STATECHALLENGE_NORMAL;
    }
    mChallenge->mChallengeStateCounter = 3000;
  }
  return false;
}

void ZenGardenLevel::UseTool(int x, int y, CursorType theCursorType) {
  mApp->mZenGarden->MouseDownWithTool(x, y, theCursorType);
}

void ZenGardenLevel::GotoNextGarden() {
  mApp->mZenGarden->GotoNextGarden();
}

void ZenGardenLevel::StoreButtonClicked() {
  mBoard->mTutorial.ClearAdviceImmediately();
  mApp->mZenGarden->OpenStore();
}
