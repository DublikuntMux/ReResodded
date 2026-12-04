#include "Gameplay/Minigames/Minigame.hpp"

#include <string>

#include "Gameplay/Board.hpp"
#include "Gameplay/Challenge.hpp"
#include "Gameplay/GameModes.hpp"
#include "LawnApp.hpp"
#include "Objects/Zombie.hpp"
#include "TodLib/TodCommon.hpp"

Minigame::Minigame(Challenge &theChallenge)
    : mApp(theChallenge.mApp), mBoard(theChallenge.mBoard), mChallenge(&theChallenge) {
}

bool Minigame::UpdateZombieSpawning() {
  return mApp->HasTrait(GameModeTraits::NO_WALK_IN_ZOMBIES);
}

void Minigame::LevelAwardSpawned(Coin * /*theAward*/) {
  for (Zombie *aZombie : mBoard->Zombies()) {
    if (!aZombie->IsDeadOrDying()) {
      aZombie->TakeDamage(1800, 0U);
    }
  }
}

std::string Minigame::GetProgressText() {
  return "";
}

std::string Minigame::FormatProgressText(int theCurrent, int theGoal, const char *theUnit) {
  const std::string aCurrent = TodReplaceNumberString("[PROGRESS_METER_TEXT]", "{CURRENT}", theCurrent);
  const std::string aProgress = TodReplaceNumberString(aCurrent, "{GOAL}", theGoal);
  return TodReplaceString(aProgress, "{UNIT}", theUnit);
}

std::string Minigame::GetGameOverMessage() {
  return "";
}

void Minigame::StartNextStage() {
  mBoard->mCompletion.mLevelComplete = true;
  mBoard->RemoveZombiesForRepick();
}
