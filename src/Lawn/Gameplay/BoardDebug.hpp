#pragma once

#include <cstdint>
#include <memory>
#include <string>

#include "Common/ConstEnums.hpp"
#include "Objects/PlantType.hpp"
#include "Objects/ZombieType.hpp"
#include "SexyAppFramework/Common.hpp"
#include "SexyAppFramework/KeyCodes.hpp"

class Board;
class SaveContext;
class Plant;
class Zombie;

namespace Sexy {
class Font;
class Graphics;
} // namespace Sexy

class BoardDebug {
public:
  explicit BoardDebug(Board &theBoard);
  ~BoardDebug();

  std::unique_ptr<Sexy::Font> mDebugFont;
#if LAWN_DEBUG_TOOLS
  Zombie *mDebugSelectedZombie = nullptr;
  Plant *mDebugSelectedPlant = nullptr;
#endif
  DebugTextMode mDebugTextMode = DebugTextMode::DEBUG_TEXT_NONE;
  bool mMustacheMode{};
  bool mSuperMowerMode{};
  bool mFutureMode{};
  bool mPinataMode{};
  bool mDanceMode{};
  bool mDaisyMode{};
  bool mSukhbirMode{};
  uint64_t mStartDrawTime = 0;
  uint64_t mIntervalDrawTime = 0;
  int mIntervalDrawCountStart = 0;
  float mMinFPS = 1000.0f;

  /// @brief Draw the debug text based on mDebugTextMode
  /// @param g Graphics object
  void DrawDebugText(Sexy::Graphics *g);
  /// @brief Draw the debug rectangles on the lawn based on mDebugTextMode
  /// @param g Graphics object
  void DrawDebugObjectRects(Sexy::Graphics *g);
  void ResetFPSStats();
  void UpdateFPSStats();
  void DrawSelectedObjectRects(Sexy::Graphics *g) const;
  void HandleCheatKey(SexyChar theChar);
  bool HasLawnGrid() const;
  bool CanShowDebugOverlay(DebugTextMode theMode) const;
  bool CanUseBoardCheats() const;
  bool CanUseGameplayCheats() const;
  bool CanUseWaveCheats() const;
  bool CanSpawnZombieForCheat(ZombieType theType) const;
  void SpawnZombieForCheat(ZombieType theType);
  bool IsEasyPlantingEnabled() const;
  /// @brief Toggle the Mustache Mode
  /// @param theEnableMustache The state of the mode
  void SetMustacheMode(bool theEnableMustache);
  /// @brief Toggle the SuperMower Mode
  /// @param theEnableSuperMower The state of the mode
  void SetSuperMowerMode(bool theEnableSuperMower);
  /// @brief Toggle the Future Mode
  /// @param theEnableFuture The state of the mode
  void SetDanceMode(bool theEnableDance);
  /// @brief Toggle the Future Mode
  /// @param theEnableFuture The state of the mode
  void SetFutureMode(bool theEnableFuture);
  /// @brief Toggle the Future Mode
  /// @param theEnableFuture The state of the mode
  void SetPinataMode(bool theEnablePinata);
  /// @brief Toggle the Daisy Mode
  /// @param theEnableDaisy The state of the mode
  void SetDaisyMode(bool theEnableDaisy);
  /// @brief Toggle the Suknbir Mode
  /// @param theEnableSukhbir The state of the mode
  void SetSukhbirMode(bool theEnableSukhbir);
  /// @brief Process a KeyCode for typing checks
  /// @param theKey KeyCode that has been pressed
  void DoTypingCheck(Sexy::KeyCode theKey);
#if LAWN_DEBUG_TOOLS
  void SelectDebugZombie(int x, int y);
#endif
  void HurryNextSurvivalStage();
  void Sync(SaveContext &theContext);

private:
  Board &mBoard;
  void ZenGardenCheatKey(SexyChar theChar);
  void CheatEnsureOwned(StoreItem theStoreItem) const;
  void CheatFeedNextPottedPlant();
  void TreeOfWisdomCheatKey(SexyChar theChar);
  bool GeneralCheatKey(SexyChar theChar);
  void CheatCompleteStage(bool theSkipSurvivalStages);
  void BossCheatKey(SexyChar theChar);
  bool AddZombieCheatKey(SexyChar theChar);
  void PlayingCheatKey(SexyChar theChar);
  void HurryNextWave();
  void CheatPlantIfPossible(int theGridX, int theGridY, SeedType theSeedType);
  void CheatPrepareLevel();
  void CheatPlantEndlessDefense();
  void CheatAddBobsled();
  std::string GetZombieSpawnDebugText();
  std::string GetMusicDebugText();
  std::string GetMemoryDebugText();
};
