#include "Gameplay/Minigames/Minigame.hpp"

#include <string>

#include "Gameplay/Board.hpp"
#include "Gameplay/Challenge.hpp"
#include "Gameplay/GameModes.hpp"
#include "LawnApp.hpp"
#include "Objects/Zombie.hpp"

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

std::string Minigame::GetGameOverMessage() {
  return "";
}

void Minigame::StartNextStage() {
  mBoard->mCompletion.mLevelComplete = true;
  mBoard->RemoveZombiesForRepick();
}
