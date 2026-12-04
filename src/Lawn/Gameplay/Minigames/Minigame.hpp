#pragma once

#include <string>

#include "Common/ConstEnums.hpp"
#include "Objects/PlantType.hpp"

namespace Sexy {
class Graphics;
}

class Board;
class Challenge;
class Coin;
class HitResult;
class LawnApp;
class Plant;
class SaveContext;
class Zombie;

// What a minigame can do differently from an ordinary level. Challenge asks the minigame of the current level.
class Minigame {
public:
  explicit Minigame(Challenge &theChallenge);
  Minigame(const Minigame &) = delete;
  Minigame &operator=(const Minigame &) = delete;
  virtual ~Minigame() = default;

  virtual void InitLevel() {
  }
  virtual void StartLevel() {
  }
  virtual void Update() {
  }
  virtual void UpdatePaused() {
  }
  virtual void DrawBackdrop(Sexy::Graphics *g) {
  }

  /// @return True if the mouse is over something of the minigame
  virtual bool MouseMove(int /*x*/, int /*y*/) {
    return false;
  }
  /// @return True if the click was for the minigame
  virtual bool MouseDown(int /*x*/, int /*y*/, int /*theClickCount*/, HitResult * /*theHitResult*/) {
    return false;
  }
  virtual void MouseUp(int x, int y) {
  }
  /// @return True if the minigame shows its own tool tip
  virtual bool UpdateToolTip(int /*theX*/, int /*theY*/) {
    return false;
  }
  virtual void ClearCursor() {
  }

  /// @return True if no waves of zombies come
  virtual bool UpdateZombieSpawning();
  virtual PlantingReason CanPlantAt(int /*theGridX*/, int /*theGridY*/, SeedType /*theSeedType*/) {
    return PlantingReason::PLANTING_OK;
  }

  /// The level's board is about to go away
  virtual void Leave() {
  }
  virtual void UseTool(int x, int y, CursorType theCursorType) {
  }
  virtual void GotoNextGarden() {
  }
  virtual void StoreButtonClicked() {
  }

  /// @return What the progress meter tells about the goal, empty to show the flags
  virtual std::string GetProgressText();
  /// @return What is said when the player loses, empty if the zombies walk into the house
  virtual std::string GetGameOverMessage();
  /// The pause after a stage of the level is over
  virtual void StartNextStage();
  virtual void LevelAwardSpawned(Coin *theAward);
  virtual void PlantAdded(Plant *thePlant) {
  }
  virtual void ZombieAtePlant(Zombie *theZombie, Plant *thePlant) {
  }

protected:
  static std::string FormatProgressText(int theCurrent, int theGoal, const char *theUnit);

  LawnApp *mApp;
  Board *mBoard;
  Challenge *mChallenge;
};
