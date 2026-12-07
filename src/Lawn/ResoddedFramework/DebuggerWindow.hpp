#pragma once

#if LAWN_DEBUG_TOOLS

#include <array>

#include "Common/ConstEnums.hpp"
#include "Objects/CoinType.hpp"
#include "Objects/Plant.hpp"
#include "Objects/PlantType.hpp"
#include "Objects/Zombie.hpp"
#include "Objects/ZombieType.hpp"
#include "SexyAppFramework/ImGui/ImGuiWindow.hpp"

class Board;
class LawnApp;
class PlayerInfo;

class DebuggerWindow : public Sexy::ImGuiWindow {
public:
  explicit DebuggerWindow(LawnApp *theApp);

  void Update() override;

private:
  // ── State ─────────────────────────────────────────────────────────────
  LawnApp *mApp;

  // Board → Plants
  Plant *mSelectedPlant = nullptr;
  SeedType mQuickPlantSeed = SeedType::Of<Plants::Peashooter>();
  int mQuickPlantCol = 0;
  int mQuickPlantRow = 0;

  // Board → Zombies
  ZombieType mSpawnZombieType = ZombieType::Of<Zombies::Normal>();
  int mSpawnZombieRow = 0;
  int mWaveEditorWaveIdx = 0;

  // Board → Cheats
  int mAddSunAmount = 100;
  CoinType mSpawnCoinType = CoinType::Of<Coins::Gold>();
  int mSpawnCoinMotion = static_cast<int>(CoinMotion::COIN_MOTION_COIN); // index into CoinMotion

  // Debug panel
  bool mShowImGuiDemo = false;
  bool mDebugDrawGrid = false;
  bool mDebugDrawRects = false;

  // App panel
  int mFastLoadModeIdx = 0;

  // Save → Records
  std::array<char, 64> mChallengeFilter{};

  // ── Helpers ────────────────────────────────────────────────────────────
  void DrawBoardTab();
  void DrawBoardCheats();
  void DrawBoardPlants();
  void DrawQuickPlant(Board &theBoard);
  void DrawBoardZombies();
  void DrawZombieSpawn(Board &theBoard);
  void DrawBoardWaves();
  void DrawBoardStats();
  void DrawSaveFileTab();
  bool DrawProfileInfo(PlayerInfo &theProfile, bool &theProgressChanged) const;
  bool DrawProfileAchievements(PlayerInfo &theProfile) const;
  bool DrawProfileRecords(PlayerInfo &theProfile);
  static bool DrawProfilePurchases(PlayerInfo &theProfile);
  void DrawDebugTab();
  void DrawAppTab();
  void DrawReanimCache();

  static const char *SeedTypeName(SeedType theType);
  static const char *ZombieTypeName(ZombieType theType);
  static const char *GameModeName(int theMode);
  static const char *GameSceneName(int theScene);
  static const char *ZombiePhaseName(ZombiePhase p);
  static const char *PlantStateName(PlantState s);
  static const char *DebugTextModeName(DebugTextMode m);
  static const char *CoinTypeName(CoinType c);
  static const char *CoinMotionName(CoinMotion m);
  static const char *GetVariationString(DrawVariation v);
};

#endif
