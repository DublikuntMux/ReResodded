#include "Gameplay/BoardDebug.hpp"
#if LAWN_DEBUG_TOOLS

#include <algorithm>
#include <array>
#include <cctype>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <ctime>
#include <format>
#include <limits>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include <glad/glad.h>

#include "Common/ConstEnums.hpp"
#include "Common/GameConstants.hpp"
#include "Gameplay/Board.hpp"
#include "Gameplay/BoardWaves.hpp"
#include "Gameplay/Challenge.hpp"
#include "Gameplay/GameModes.hpp"
#include "Gameplay/LawnGridSize.hpp"
#include "Gameplay/ZenGarden.hpp"
#include "Graphics/ReanimationLawn.hpp"
#include "LawnApp.hpp"
#include "Objects/CoinType.hpp"
#include "Objects/Plant.hpp"
#include "Objects/PlantType.hpp"
#include "Objects/ZombieDefinition.hpp"
#include "Objects/ZombieType.hpp"
#include "ResoddedFramework/DebuggerWindow.hpp"
#include "Save/PlayerInfo.hpp"
#include "SexyAppFramework/EnumUtils.hpp"
#include "SexyAppFramework/ImGui/ImGuiWindow.hpp"
#include "SexyAppFramework/MTRand.hpp"
#include "System/Achievements.hpp"
#include "TodLib/Attachment.hpp"
#include "TodLib/EffectSystem.hpp"
#include "TodLib/Reanimator.hpp"
#include "TodLib/TodParticle.hpp"
#include "TodLib/TodStringFile.hpp"
#include "TodLib/Trail.hpp"
#include "Widget/ChallengeScreen.hpp"
#include "Widget/GameSelector.hpp"
#include "Widget/StatsHouseWidget.hpp"

using namespace Sexy;

// ─────────────────────────────────────────────────────────────
// Static name helpers  (no hardcoded gameplay values)
// ─────────────────────────────────────────────────────────────
namespace {
constexpr auto SCROLL_TABLE_FLAGS = static_cast<ImGuiTableFlags>(
    static_cast<unsigned>(ImGuiTableFlags_Borders) | static_cast<unsigned>(ImGuiTableFlags_ScrollY) |
    static_cast<unsigned>(ImGuiTableFlags_RowBg));
} // namespace

const char *DebuggerWindow::SeedTypeName(SeedType theType) {
  return theType ? theType->mPlantName : "???";
}
const char *DebuggerWindow::ZombieTypeName(ZombieType theType) {
  return theType ? theType->mZombieName : "???";
}
const char *DebuggerWindow::GameModeName(int theMode) {
  return GetChallengeDefinition(theMode).mChallengeName;
}

const char *DebuggerWindow::GameSceneName(int theScene) {
  switch (static_cast<GameScenes>(theScene)) {
  case GameScenes::SCENE_LOADING:
    return "SCENE_LOADING";
  case GameScenes::SCENE_MENU:
    return "SCENE_MENU";
  case GameScenes::SCENE_LEVEL_INTRO:
    return "SCENE_LEVEL_INTRO";
  case GameScenes::SCENE_PLAYING:
    return "SCENE_PLAYING";
  case GameScenes::SCENE_ZOMBIES_WON:
    return "SCENE_ZOMBIES_WON";
  case GameScenes::SCENE_AWARD:
    return "SCENE_AWARD";
  case GameScenes::SCENE_CREDIT:
    return "SCENE_CREDIT";
  case GameScenes::SCENE_CHALLENGE:
    return "SCENE_CHALLENGE";
  default:
    return "Other";
  }
}

const char *DebuggerWindow::GetVariationString(DrawVariation v) {
  switch (v) {
  case DrawVariation::VARIATION_NORMAL:
    return "NORMAL";
  case DrawVariation::VARIATION_IMITATER:
    return "IMITATER";
  case DrawVariation::VARIATION_MARIGOLD_WHITE:
    return "MARIGOLD_WHITE";
  case DrawVariation::VARIATION_MARIGOLD_MAGENTA:
    return "MARIGOLD_MAGENTA";
  case DrawVariation::VARIATION_MARIGOLD_ORANGE:
    return "MARIGOLD_ORANGE";
  case DrawVariation::VARIATION_MARIGOLD_PINK:
    return "MARIGOLD_PINK";
  case DrawVariation::VARIATION_MARIGOLD_LIGHT_BLUE:
    return "MARIGOLD_LIGHT_BLUE";
  case DrawVariation::VARIATION_MARIGOLD_RED:
    return "MARIGOLD_RED";
  case DrawVariation::VARIATION_MARIGOLD_BLUE:
    return "MARIGOLD_BLUE";
  case DrawVariation::VARIATION_MARIGOLD_VIOLET:
    return "MARIGOLD_VIOLET";
  case DrawVariation::VARIATION_MARIGOLD_LAVENDER:
    return "MARIGOLD_LAVENDER";
  case DrawVariation::VARIATION_MARIGOLD_YELLOW:
    return "MARIGOLD_YELLOW";
  case DrawVariation::VARIATION_MARIGOLD_LIGHT_GREEN:
    return "MARIGOLD_LIGHT_GREEN";
  case DrawVariation::VARIATION_ZEN_GARDEN:
    return "ZEN_GARDEN";
  case DrawVariation::VARIATION_ZEN_GARDEN_WATER:
    return "ZEN_GARDEN_WATER";
  case DrawVariation::VARIATION_SPROUT_NO_FLOWER:
    return "SPROUT_NO_FLOWER";
  case DrawVariation::VARIATION_IMITATER_LESS:
    return "IMITATER_LESS";
  case DrawVariation::VARIATION_AQUARIUM:
    return "AQUARIUM";
  default: {
    static thread_local std::string aBuf;
    aBuf = std::format("UNKNOWN | {}", static_cast<int>(v));
    return aBuf.c_str();
  }
  }
}
const char *DebuggerWindow::ZombiePhaseName(ZombiePhase p) {
  switch (p) {
  case ZombiePhase::PHASE_ZOMBIE_NORMAL:
    return "ZOMBIE_NORMAL";
  case ZombiePhase::PHASE_ZOMBIE_DYING:
    return "ZOMBIE_DYING";
  case ZombiePhase::PHASE_ZOMBIE_BURNED:
    return "ZOMBIE_BURNED";
  case ZombiePhase::PHASE_ZOMBIE_MOWERED:
    return "ZOMBIE_MOWERED";
  case ZombiePhase::PHASE_DIGGER_TUNNELING:
    return "DIGGER_TUNNELING";
  case ZombiePhase::PHASE_POGO_BOUNCING:
    return "POGO_BOUNCING";
  case ZombiePhase::PHASE_BUNGEE_DIVING:
    return "BUNGEE_DIVING";
  case ZombiePhase::PHASE_DANCER_DANCING_IN:
    return "DANCER_DANCING_IN";
  default: {
    static thread_local std::string aBuf;
    aBuf = std::format("UNKNOWN | {}", static_cast<int>(p));
    return aBuf.c_str();
  }
  }
}
const char *DebuggerWindow::PlantStateName(PlantState s) {
  switch (s) {
  case PlantState::STATE_NOTREADY:
    return "NOTREADY";
  case PlantState::STATE_READY:
    return "READY";
  case PlantState::STATE_DOINGSPECIAL:
    return "DOINGSPECIAL";
  case PlantState::STATE_SQUASH_RISING:
    return "SQUASH_RISING";
  case PlantState::STATE_SQUASH_FALLING:
    return "SQUASH_FALLING";
  case PlantState::STATE_CHOMPER_BITING:
    return "CHOMPER_BITING";
  case PlantState::STATE_POTATO_ARMED:
    return "POTATO_ARMED";
  case PlantState::STATE_COBCANNON_READY:
    return "COBCANNON_READY";
  case PlantState::STATE_COBCANNON_FIRING:
    return "COBCANNON_FIRING";
  default: {
    static thread_local std::string aBuf;
    aBuf = std::format("UNKNOWN | {}", static_cast<int>(s));
    return aBuf.c_str();
  }
  }
}
const char *DebuggerWindow::DebugTextModeName(DebugTextMode m) {
  switch (m) {
  case DebugTextMode::DEBUG_TEXT_NONE:
    return "None";
  case DebugTextMode::DEBUG_TEXT_ZOMBIE_SPAWN:
    return "Zombie Spawn";
  case DebugTextMode::DEBUG_TEXT_MUSIC:
    return "Music";
  case DebugTextMode::DEBUG_TEXT_MEMORY:
    return "Memory";
  case DebugTextMode::DEBUG_TEXT_COLLISION:
    return "Collision";
  case DebugTextMode::DEBUG_TEXT_GRID:
    return "Grid";

  default: {
    static thread_local std::string aBuf;
    aBuf = std::format("UNKNOWN | {}", static_cast<int>(m));
    return aBuf.c_str();
  }
  }
}
const char *DebuggerWindow::CoinTypeName(CoinType c) {
  if (c == CoinType::Of<Coins::Silver>()) {
    return "Silver";
  }
  if (c == CoinType::Of<Coins::Gold>()) {
    return "Gold";
  }
  if (c == CoinType::Of<Coins::Diamond>()) {
    return "Diamond";
  }
  if (c == CoinType::Of<Coins::Sun>()) {
    return "Sun (50)";
  }
  if (c == CoinType::Of<Coins::SmallSun>()) {
    return "Small Sun (15)";
  }
  if (c == CoinType::Of<Coins::LargeSun>()) {
    return "Large Sun (50)";
  }
  if (c) {
    static thread_local std::string aBuf;
    aBuf = std::string(c.GetName());
    return aBuf.c_str();
  }
  return "Other";
}
const char *DebuggerWindow::CoinMotionName(CoinMotion m) {
  switch (m) {
  case CoinMotion::COIN_MOTION_FROM_SKY:
    return "From Sky";
  case CoinMotion::COIN_MOTION_FROM_SKY_SLOW:
    return "Sky Slow";
  case CoinMotion::COIN_MOTION_FROM_PLANT:
    return "From Plant";
  case CoinMotion::COIN_MOTION_COIN:
    return "Coin";
  case CoinMotion::COIN_MOTION_LAWNMOWER_COIN:
    return "From Lawnmower";
  case CoinMotion::COIN_MOTION_FROM_PRESENT:
    return "From Present";
  case CoinMotion::COIN_MOTION_FROM_BOSS:
    return "From Boss";
  default:
    return "Other";
  }
}

// ─────────────────────────────────────────────────────────────
// Constructor / Destructor
// ─────────────────────────────────────────────────────────────
DebuggerWindow::DebuggerWindow(LawnApp *theApp) : ImGuiWindow(theApp->mImGuiManager.get()), mApp(theApp) {
}

// ─────────────────────────────────────────────────────────────
// Main Update
// ─────────────────────────────────────────────────────────────
void DebuggerWindow::Update() {
  MTRand::gIgnoreAssert = true;
  ImGui::Begin("LawnTools", nullptr, ImGuiWindowFlags_MenuBar);

  if (ImGui::BeginMenuBar()) {
    if (ImGui::BeginMenu("View")) {
      ImGui::MenuItem("ImGui Demo", nullptr, &mShowImGuiDemo);
      ImGui::EndMenu();
    }
    ImGui::EndMenuBar();
  }
  if (mShowImGuiDemo) {
    ImGui::ShowDemoWindow(&mShowImGuiDemo);
  }

  if (ImGui::BeginTabBar("LawnTabs")) {
    if (ImGui::BeginTabItem("Board")) {
      DrawBoardTab();
      ImGui::EndTabItem();
    }
    if (ImGui::BeginTabItem("Save")) {
      DrawSaveFileTab();
      ImGui::EndTabItem();
    }
    if (ImGui::BeginTabItem("Debug")) {
      DrawDebugTab();
      ImGui::EndTabItem();
    }
    if (ImGui::BeginTabItem("App")) {
      DrawAppTab();
      ImGui::EndTabItem();
    }
    if (ImGui::BeginTabItem("Reanimation Cache")) {
      DrawReanimCache();
      ImGui::EndTabItem();
    }
    ImGui::EndTabBar();
  }
  ImGui::End();
  MTRand::gIgnoreAssert = false;
}

// ─────────────────────────────────────────────────────────────
// Board tab
// ─────────────────────────────────────────────────────────────
void DebuggerWindow::DrawBoardTab() {
  if (mApp->mBoard == nullptr) {
    ImGui::TextDisabled("No board active");
    return;
  }

  if (ImGui::BeginTabBar("BoardTabs")) {
    if (ImGui::BeginTabItem("Cheats")) {
      DrawBoardCheats();
      ImGui::EndTabItem();
    }
    if (ImGui::BeginTabItem("Plants")) {
      DrawBoardPlants();
      ImGui::EndTabItem();
    }
    if (ImGui::BeginTabItem("Zombies")) {
      DrawBoardZombies();
      ImGui::EndTabItem();
    }
    if (ImGui::BeginTabItem("Waves")) {
      DrawBoardWaves();
      ImGui::EndTabItem();
    }
    if (ImGui::BeginTabItem("Stats")) {
      DrawBoardStats();
      ImGui::EndTabItem();
    }
    ImGui::EndTabBar();
  }
}

static constexpr auto G_C_TYPES = std::to_array<CoinType>({
    CoinType::Of<Coins::Silver>(),
    CoinType::Of<Coins::Gold>(),
    CoinType::Of<Coins::Diamond>(),
    CoinType::Of<Coins::Sun>(),
    CoinType::Of<Coins::SmallSun>(),
    CoinType::Of<Coins::LargeSun>(),
});

constexpr auto COIN_MOTIONS = std::to_array<CoinMotion>({
    CoinMotion::COIN_MOTION_FROM_SKY,
    CoinMotion::COIN_MOTION_FROM_SKY_SLOW,
    CoinMotion::COIN_MOTION_FROM_PLANT,
    CoinMotion::COIN_MOTION_COIN,
    CoinMotion::COIN_MOTION_LAWNMOWER_COIN,
    CoinMotion::COIN_MOTION_FROM_PRESENT,
    CoinMotion::COIN_MOTION_FROM_BOSS,
});

// ─────────────────────────────────────────────────────────────
// Cheats sub-tab
// ─────────────────────────────────────────────────────────────
void DebuggerWindow::DrawBoardCheats() {
  Board *b = mApp->mBoard;
  if (!b->mDebug.CanUseGameplayCheats()) {
    ImGui::TextDisabled("Lawn cheats are unavailable on this screen");
    return;
  }

  // Sun
  ImGui::SeparatorText("Sun / Economy");
  ImGui::SetNextItemWidth(120);
  ImGui::InputInt("Sun Money", &b->mBank.mSunMoney);
  ImGui::SameLine();
  ImGui::SetNextItemWidth(80);
  ImGui::InputInt("##addamt", &mAddSunAmount);
  ImGui::SameLine();
  if (ImGui::Button("+Sun")) {
    b->mBank.AddSunMoney(mAddSunAmount);
  }
  ImGui::SameLine();
  if (ImGui::Button("Max")) {
    b->mBank.mSunMoney = 9990;
  }

  // Spawn coin
  ImGui::SetNextItemWidth(130);
  {
    const char *aCPreview = CoinTypeName(mSpawnCoinType);
    if (ImGui::BeginCombo("Coin Type", aCPreview)) {
      for (CoinType const aType : G_C_TYPES) {
        bool const sel = (mSpawnCoinType == aType);
        if (ImGui::Selectable(CoinTypeName(aType), sel)) {
          mSpawnCoinType = aType;
        }
        if (sel) {
          ImGui::SetItemDefaultFocus();
        }
      }
      ImGui::EndCombo();
    }
  }
  ImGui::SetNextItemWidth(130);
  {
    const char *aMotionPreview = CoinMotionName(COIN_MOTIONS[mSpawnCoinMotion < static_cast<int>(CoinMotion::NUM_COIN_MOTIONS) ? mSpawnCoinMotion : 0]);
    if (ImGui::BeginCombo("Motion Type", aMotionPreview)) {
      for (int i = 0; i < static_cast<int>(CoinMotion::NUM_COIN_MOTIONS); i++) {
        bool const sel = (mSpawnCoinMotion == i);
        if (ImGui::Selectable(CoinMotionName(COIN_MOTIONS[i]), sel)) {
          mSpawnCoinMotion = i;
        }
        if (sel) {
          ImGui::SetItemDefaultFocus();
        }
      }
      ImGui::EndCombo();
    }
  }

  if (ImGui::Button("Spawn Coin")) {
    int const aSafeMotion = std::clamp(mSpawnCoinMotion, 0, static_cast<int>(CoinMotion::NUM_COIN_MOTIONS) - 1);
    b->AddCoin(BOARD_WIDTH / 2, BOARD_HEIGHT / 2, mSpawnCoinType, COIN_MOTIONS[aSafeMotion]);
  }

  // Cheat modes
  ImGui::SeparatorText("Cheat Modes");
  bool mu = b->mDebug.mMustacheMode;
  if (ImGui::Checkbox("Mustache", &mu)) {
    b->mDebug.SetMustacheMode(mu);
  }
  ImGui::SameLine();
  bool sm = b->mDebug.mSuperMowerMode;
  if (ImGui::Checkbox("SuperMower", &sm)) {
    b->mDebug.SetSuperMowerMode(sm);
  }
  ImGui::SameLine();
  bool fu = b->mDebug.mFutureMode;
  if (ImGui::Checkbox("Future", &fu)) {
    b->mDebug.SetFutureMode(fu);
  }

  bool pi = b->mDebug.mPinataMode;
  if (ImGui::Checkbox("Pinata", &pi)) {
    b->mDebug.SetPinataMode(pi);
  }
  ImGui::SameLine();
  bool da = b->mDebug.mDanceMode;
  if (ImGui::Checkbox("Dance", &da)) {
    b->mDebug.SetDanceMode(da);
  }
  ImGui::SameLine();
  bool di = b->mDebug.mDaisyMode;
  if (ImGui::Checkbox("Daisy", &di)) {
    b->mDebug.SetDaisyMode(di);
  }
  ImGui::SameLine();
  bool su = b->mDebug.mSukhbirMode;
  if (ImGui::Checkbox("Sukhbir", &su)) {
    b->mDebug.SetSukhbirMode(su);
  }

  // Time / Flow controls
  ImGui::SeparatorText("Time Control");

  bool aPaused = b->mPaused;
  if (ImGui::Checkbox("Paused", &aPaused)) {
    b->Pause(aPaused);
  }

  // Fog
  ImGui::SeparatorText("Fog");
  if (b->mScenery.StageHasFog()) {
    ImGui::SliderFloat("Fog Offset", &b->mFog.mFogOffset, -200.0f, 800.0f);
    if (ImGui::Button("Blow All Fog")) {
      b->mFog.mFogBlownCountDown = 4000;
    }
  } else {
    ImGui::TextDisabled("(no fog on this level)");
  }

  // Actions
  ImGui::SeparatorText("Actions");
  if (ImGui::Button("Kill All Zombies")) {
    b->RemoveAllZombies();
  }
  ImGui::SameLine();
  if (ImGui::Button("End Level")) {
    mApp->EndLevel();
    return;
  }
  ImGui::SameLine();
  if (ImGui::Button("Fade Out Level")) {
    b->mCompletion.FadeOutLevel();
  }

  ImGui::BeginDisabled(!b->mDebug.CanUseWaveCheats());
  if (ImGui::Button("Skip to Last Wave")) {
    b->mWaves.mCurrentWave = b->mWaves.mNumWaves - 1;
    b->mWaves.mZombieCountDown = 1;
  }
  ImGui::SameLine();
  if (ImGui::Button("Trigger Huge Wave")) {
    b->mWaves.mHugeWaveCountDown = 1;
  }
  ImGui::EndDisabled();

  ImGui::BeginDisabled(b->mApp->HasTrait(GameModeTraits::NO_LAWN_MOWERS));
  ImGui::SetNextItemWidth(120);
  ImGui::InputInt("Bonus Mowers", &b->mCompletion.mBonusLawnMowersRemaining);
  ImGui::EndDisabled();
  ImGui::InputInt("Time Stop Ctr", &b->mTimeStopCounter);
  ImGui::InputInt("Shake (X)", &b->mShakeAmountX);
  ImGui::InputInt("Shake (Y)", &b->mShakeAmountY);
  if (ImGui::Button("Do Shake")) {
    b->ShakeBoard(b->mShakeAmountX, b->mShakeAmountY);
  }
}

// ─────────────────────────────────────────────────────────────
// Plants sub-tab
// ─────────────────────────────────────────────────────────────
void DebuggerWindow::DrawQuickPlant(Board &theBoard) {
  ImGui::SeparatorText("Quick Plant");
  // Seed combo
  static std::array<char, 64> aSeedFilter{};
  ImGui::SetNextItemWidth(160);
  const char *aSeedPreview = SeedTypeName(mQuickPlantSeed);
  if (ImGui::BeginCombo("Seed##qp", aSeedPreview)) {
    ImGui::InputText("Filter", aSeedFilter.data(), aSeedFilter.size());
    for (SeedType const aSeedType : AllPlants()) {
      const char *aName = SeedTypeName(aSeedType);
      if (aSeedFilter.front() != '\0' && strstr(aName, aSeedFilter.data()) == nullptr) {
        continue;
      }
      bool const sel = (mQuickPlantSeed == aSeedType);
      if (ImGui::Selectable(aName, sel)) {
        mQuickPlantSeed = aSeedType;
      }
      if (sel) {
        ImGui::SetItemDefaultFocus();
      }
    }
    ImGui::EndCombo();
  }
  ImGui::SameLine();
  ImGui::SetNextItemWidth(60);
  ImGui::InputInt("Col##qp", &mQuickPlantCol);
  mQuickPlantCol = std::max(0, std::min(mQuickPlantCol, MAX_GRID_SIZE_X - 1));
  ImGui::SameLine();
  ImGui::SetNextItemWidth(60);
  ImGui::InputInt("Row##qp", &mQuickPlantRow);
  mQuickPlantRow = std::clamp(mQuickPlantRow, 0, theBoard.mScenery.StageHas6Rows() ? 5 : 4);
  ImGui::SameLine();
  if (ImGui::Button("Plant!") && theBoard.mGrid.CanPlantAt(mQuickPlantCol, mQuickPlantRow, mQuickPlantSeed) == PlantingReason::PLANTING_OK) {
    theBoard.AddPlant(mQuickPlantCol, mQuickPlantRow, mQuickPlantSeed);
  }
}

void DebuggerWindow::DrawBoardPlants() {
  Board *b = mApp->mBoard;
  if (!b->mDebug.CanUseGameplayCheats()) {
    ImGui::TextDisabled("Plants controls are unavailable on this screen");
    return;
  }

  DrawQuickPlant(*b);

  // Plant inspector table
  ImGui::SeparatorText("Plant Inspector");
  if (mApp->mBoard->mDebug.mDebugSelectedPlant) {
    Plant *p = mApp->mBoard->mDebug.mDebugSelectedPlant;
    ImGui::Text("Selected: %s  Col=%d Row=%d", SeedTypeName(p->GetType()), p->mPlantCol, p->mRow);
    ImGui::PushID("selplant");

    int hp = p->mPlantHealth;
    if (ImGui::InputInt("HP", &hp)) {
      p->mPlantHealth = std::max(0, hp);
    }
    ImGui::SameLine();
    if (ImGui::Button("Full HP")) {
      p->mPlantHealth = p->mPlantMaxHealth;
    }

    ImGui::InputInt("Max HP", &p->mPlantMaxHealth);
    ImGui::InputInt("Launch Rate", &p->mLaunchRate);
    ImGui::InputInt("State Countdown", &p->mStateCountdown);
    ImGui::Checkbox("Is Asleep", &p->mIsAsleep);
    ImGui::SameLine();
    ImGui::Checkbox("Squished", &p->mSquished);
    ImGui::SameLine();
    ImGui::Checkbox("Dead", &p->mDead);

    if (ImGui::Button("Kill Plant")) {
      p->Die();
    }
    ImGui::SameLine();
    if (ImGui::Button("Squish Plant")) {
      p->Squish();
    }
    ImGui::SameLine();
    if (ImGui::Button("Do Special")) {
      p->DoSpecial();
    }
    ImGui::SameLine();
    if (ImGui::Button("Deselect")) {
      mApp->mBoard->mDebug.mDebugSelectedPlant = nullptr;
    }
    ImGui::PopID();
    ImGui::Separator();
  }

  // Table of all plants
  ImGui::Text("Total Plants: %d", b->mPlants.GetSize());
  if (ImGui::BeginTable("PlantTable", 7,
                        SCROLL_TABLE_FLAGS)) {
    ImGui::TableSetupScrollFreeze(0, 1);
    ImGui::TableSetupColumn("Type");
    ImGui::TableSetupColumn("Col");
    ImGui::TableSetupColumn("Row");
    ImGui::TableSetupColumn("HP");
    ImGui::TableSetupColumn("MaxHP");
    ImGui::TableSetupColumn("State");
    ImGui::TableSetupColumn("Action");
    ImGui::TableHeadersRow();

    int idx = 0;
    for (Plant *aPlant : b->Plants()) {
      ImGui::PushID(idx++);
      ImGui::TableNextRow();
      ImGui::TableSetColumnIndex(0);
      ImGui::TextUnformatted(SeedTypeName(aPlant->GetType()));
      ImGui::TableSetColumnIndex(1);
      ImGui::Text("%d", aPlant->mPlantCol);
      ImGui::TableSetColumnIndex(2);
      ImGui::Text("%d", aPlant->mRow);
      ImGui::TableSetColumnIndex(3);
      {
        int hp = aPlant->mPlantHealth;
        ImGui::SetNextItemWidth(70);
        if (ImGui::InputInt("##hp", &hp)) {
          aPlant->mPlantHealth = std::max(0, hp);
        }
      }
      ImGui::TableSetColumnIndex(4);
      ImGui::Text("%d", aPlant->mPlantMaxHealth);
      ImGui::TableSetColumnIndex(5);
      ImGui::TextUnformatted(PlantStateName(aPlant->mState));
      ImGui::TableSetColumnIndex(6);
      if (ImGui::SmallButton("Select")) {
        b->mDebug.mDebugSelectedPlant = aPlant;
        mSelectedPlant = aPlant;
      }
      ImGui::SameLine();
      if (ImGui::SmallButton("Kill")) {
        aPlant->Die();
      }
      ImGui::SameLine();
      if (ImGui::SmallButton("Heal")) {
        aPlant->mPlantHealth = aPlant->mPlantMaxHealth;
      }
      ImGui::PopID();
    }
    ImGui::EndTable();
  }

  ImGui::Separator();
  if (ImGui::Button("Kill ALL Plants")) {
    for (Plant *aP : b->Plants()) {
      aP->Die();
    }
  }
  ImGui::SameLine();
  if (ImGui::Button("Heal ALL Plants")) {
    for (Plant *aP : b->Plants()) {
      aP->mPlantHealth = aP->mPlantMaxHealth;
    }
  }
}

// ─── Zombies ─────────────────────────────────────────────────
void DebuggerWindow::DrawZombieSpawn(Board &theBoard) {
  ImGui::SeparatorText("Debug Spawn");
  static std::array<char, 64> aZFilter{};
  ImGui::SetNextItemWidth(180);
  const char *aZPrev = ZombieTypeName(mSpawnZombieType);
  if (ImGui::BeginCombo("Type##zsp", aZPrev)) {
    ImGui::InputText("Filter##zf", aZFilter.data(), aZFilter.size());
    for (ZombieType const aType : ZombieType::All()) {
      if (!theBoard.mDebug.CanSpawnZombieForCheat(aType)) {
        continue;
      }
      const char *n = ZombieTypeName(aType);
      if ((aZFilter.front() != 0) && !strstr(n, aZFilter.data())) {
        continue;
      }
      bool const s = (mSpawnZombieType == aType);
      if (ImGui::Selectable(n, s)) {
        mSpawnZombieType = aType;
      }
      if (s) {
        ImGui::SetItemDefaultFocus();
      }
    }
    ImGui::EndCombo();
  }
  ImGui::SameLine();
  ImGui::SetNextItemWidth(60);
  ImGui::InputInt("Row##zsp", &mSpawnZombieRow);
  mSpawnZombieRow = std::clamp(mSpawnZombieRow, 0, theBoard.mScenery.StageHas6Rows() ? 5 : 4);
  ImGui::SameLine();
  ImGui::BeginDisabled(!theBoard.mDebug.CanSpawnZombieForCheat(mSpawnZombieType) ||
                       !theBoard.mWaves.RowCanHaveZombieType(mSpawnZombieRow, mSpawnZombieType));
  if (ImGui::Button("Spawn##z")) {
    theBoard.AddZombieInRow(mSpawnZombieType, mSpawnZombieRow, Zombie::ZOMBIE_WAVE_DEBUG);
  }
  ImGui::EndDisabled();
  ImGui::SameLine();
  if (ImGui::Button("Kill All##z")) {
    theBoard.RemoveAllZombies();
  }
}

void DebuggerWindow::DrawBoardZombies() {
  Board *b = mApp->mBoard;
  if (!b->mDebug.CanUseGameplayCheats()) {
    ImGui::TextDisabled("Zombies controls are unavailable on this screen");
    return;
  }

  DrawZombieSpawn(*b);

  // Selected zombie inspector
  ImGui::SeparatorText("Selected Zombie");
  if (b->mDebug.mDebugSelectedZombie) {
    Zombie *z = b->mDebug.mDebugSelectedZombie;
    const ZombieDefinition &def = z->GetDefinition();
    ImGui::Text("%s | Row %d | Wave %d", def.mZombieName, z->mRow, z->mFromWave);
    ImGui::Text("Pos: %.1f, %.1f  Vel: %.2f", z->mPosX, z->mPosY, z->mVelX);
    ImGui::Text("Phase: %s", ZombiePhaseName(z->mZombiePhase));
    ImGui::PushID("selz");

    ImGui::InputInt("Body HP", &z->mBodyHealth);
    ImGui::SameLine();
    if (ImGui::Button("Full")) {
      z->mBodyHealth = z->mBodyMaxHealth;
    }
    if (z->mArmor.mHelmType != HelmType::HELMTYPE_NONE) {
      ImGui::InputInt("Helm HP", &z->mArmor.mHelmHealth);
    }
    if (z->mArmor.mShieldType != ShieldType::SHIELDTYPE_NONE) {
      ImGui::InputInt("Shield HP", &z->mArmor.mShieldHealth);
    }

    ImGui::InputInt("Chilled", &z->mStatus.mChilledCounter);
    ImGui::InputInt("Buttered", &z->mStatus.mButteredCounter);
    ImGui::Checkbox("MindControl", &z->mStatus.mMindControlled);
    ImGui::SameLine();
    ImGui::Checkbox("InPool", &z->mInPool);
    ImGui::SameLine();
    ImGui::Checkbox("BlowAway", &z->mBlowingAway);

    ImGui::SliderFloat("Scale", &z->mScaleZombie, 0.1f, 5.0f);
    ImGui::SliderFloat("VelX", &z->mVelX, -5.0f, 0.0f);

    if (ImGui::Button("Chill")) {
      z->mStatus.ApplyChill(*z, false);
    }
    ImGui::SameLine();
    if (ImGui::Button("Butter")) {
      z->mStatus.ApplyButter(*z);
    }
    ImGui::SameLine();
    if (ImGui::Button("Burn")) {
      z->ApplyBurn();
    }
    ImGui::SameLine();
    if (ImGui::Button("Kill (Loot)")) {
      z->DieWithLoot();
    }
    ImGui::SameLine();
    if (ImGui::Button("Kill (No Loot)")) {
      z->DieNoLoot();
    }
    ImGui::SameLine();
    if (ImGui::Button("Deselect")) {
      b->mDebug.mDebugSelectedZombie = nullptr;
    }

    ImGui::PopID();
    ImGui::Separator();
  } else {
    ImGui::TextDisabled("Click a zombie in-game to select it");
  }

  // Zombie list table
  ImGui::SeparatorText("All Zombies");
  ImGui::Text("Count: %d", b->mZombies.GetSize());
  if (ImGui::BeginTable("ZTable", 6,
                        SCROLL_TABLE_FLAGS,
                        ImVec2(0, 220))) {
    ImGui::TableSetupScrollFreeze(0, 1);
    ImGui::TableSetupColumn("Type");
    ImGui::TableSetupColumn("Row");
    ImGui::TableSetupColumn("BodyHP");
    ImGui::TableSetupColumn("Phase");
    ImGui::TableSetupColumn("Chill");
    ImGui::TableSetupColumn("Act");
    ImGui::TableHeadersRow();
    int idx = 0;
    for (Zombie *z : b->Zombies()) {
      ImGui::PushID(idx++);
      ImGui::TableNextRow();
      ImGui::TableSetColumnIndex(0);
      ImGui::TextUnformatted(ZombieTypeName(z->GetType()));
      ImGui::TableSetColumnIndex(1);
      ImGui::Text("%d", z->mRow);
      ImGui::TableSetColumnIndex(2);
      {
        int hp = z->mBodyHealth;
        ImGui::SetNextItemWidth(55);
        if (ImGui::InputInt("##bh", &hp)) {
          z->mBodyHealth = hp;
        }
      }
      ImGui::TableSetColumnIndex(3);
      ImGui::TextUnformatted(ZombiePhaseName(z->mZombiePhase));
      ImGui::TableSetColumnIndex(4);
      ImGui::Text("%d", z->mStatus.mChilledCounter);
      ImGui::TableSetColumnIndex(5);
      if (ImGui::SmallButton("Sel")) {
        b->mDebug.mDebugSelectedZombie = z;
      }
      ImGui::SameLine();
      if (ImGui::SmallButton("Kill")) {
        z->DieWithLoot();
      }
      ImGui::PopID();
    }
    ImGui::EndTable();
  }
}

// ─── Wave editor ─────────────────────────────────────────────
void DebuggerWindow::DrawBoardWaves() {
  Board *b = mApp->mBoard;
  if (!b->mDebug.CanUseWaveCheats()) {
    ImGui::TextDisabled("Waves controls are unavailable on this screen");
    return;
  }

  ImGui::Text("Waves: %d  Current: %d  Spawned: %d",
              b->mWaves.mNumWaves, b->mWaves.mCurrentWave, b->mWaves.mTotalSpawnedWaves);

  ImGui::InputInt("ZombieCountDown", &b->mWaves.mZombieCountDown);
  ImGui::SameLine();
  if (ImGui::Button("Trigger Next")) {
    b->mWaves.mZombieCountDown = 1;
  }

  ImGui::InputInt("HugeWaveCountDown", &b->mWaves.mHugeWaveCountDown);
  ImGui::Separator();

  // Wave selector
  int const aMaxWave = std::min(b->mWaves.mNumWaves, MAX_ZOMBIE_WAVES) - 1;
  if (aMaxWave >= 0) {
    mWaveEditorWaveIdx = std::clamp(mWaveEditorWaveIdx, 0, aMaxWave);
    ImGui::SetNextItemWidth(120);
    ImGui::SliderInt("Edit Wave##we", &mWaveEditorWaveIdx, 0, aMaxWave);
  }

  int const wi = mWaveEditorWaveIdx;
  if (wi >= 0 && wi < std::min(b->mWaves.mNumWaves, MAX_ZOMBIE_WAVES)) {
    ImGui::Text("Wave %d  (%d zombies)", wi, b->mWaves.NumberZombiesInWave(wi));
    if (ImGui::BeginTable("WaveTable", 2,
                          SCROLL_TABLE_FLAGS,
                          ImVec2(0, 200))) {
      ImGui::TableSetupColumn("Slot");
      ImGui::TableSetupColumn("Type");
      ImGui::TableHeadersRow();
      for (int s = 0; s < MAX_ZOMBIES_IN_WAVE; s++) {
        ZombieType const zt = b->mWaves.mZombiesInWave[wi][s];
        if (zt == ZombieType()) {
          break;
        }
        ImGui::PushID(s);
        ImGui::TableNextRow();
        ImGui::TableSetColumnIndex(0);
        ImGui::Text("%d", s);
        ImGui::TableSetColumnIndex(1);
        {
          ImGui::SetNextItemWidth(160);
          if (ImGui::BeginCombo("##wzt", ZombieTypeName(zt))) {
            for (ZombieType const t : ZombieType::All()) {
              if (!b->mDebug.CanSpawnZombieForCheat(t)) {
                continue;
              }
              bool const sel = (zt == t);
              if (ImGui::Selectable(ZombieTypeName(t), sel)) {
                b->mWaves.mZombiesInWave[wi][s] = t;
              }
              if (sel) {
                ImGui::SetItemDefaultFocus();
              }
            }
            ImGui::EndCombo();
          }
          ImGui::SameLine();
          const ZombieType aType = b->mWaves.mZombiesInWave[wi][s];
          ImGui::BeginDisabled(!b->mDebug.CanSpawnZombieForCheat(aType));
          if (ImGui::SmallButton("Spawn Now")) {
            b->mDebug.SpawnZombieForCheat(aType);
          }
          ImGui::EndDisabled();
        }
        ImGui::PopID();
      }
      ImGui::EndTable();
    }
  }
}

// ─── Stats ───────────────────────────────────────────────────
void DebuggerWindow::DrawBoardStats() {
  Board *b = mApp->mBoard;
  ImGui::SeparatorText("Game Objects");
  ImGui::Text("Plants:      %d", b->mPlants.GetSize());
  ImGui::Text("Zombies:     %d", b->mZombies.GetSize());
  ImGui::Text("Projectiles: %d", b->mProjectiles.GetSize());
  ImGui::Text("Coins:       %d", b->mCoins.GetSize());
  if (b->mDebug.HasLawnGrid()) {
    ImGui::Text("Mowers:      %d", b->mLawnMowers.mSize);
  }
  ImGui::Text("Grid Items:  %d", b->mGridItems.mSize);

  ImGui::SeparatorText("Effects");
  ImGui::Text("Reanimations:    %d", mApp->mEffectSystem->mReanimationHolder->mReanimations.mSize);
  ImGui::Text("Particle Systems:%d", mApp->mEffectSystem->mParticleHolder->mParticleSystems.mSize);
  ImGui::Text("Particles:       %d", mApp->mEffectSystem->mParticleHolder->mParticles.mSize);
  ImGui::Text("Trails:          %d", mApp->mEffectSystem->mTrailHolder->mTrails.mSize);
  ImGui::Text("Attachments:     %d", mApp->mEffectSystem->mAttachmentHolder->mAttachments.mSize);

  ImGui::SeparatorText("Counters");
  if (b->mDebug.HasLawnGrid()) {
    ImGui::Text("Sun Money:        %d", b->mBank.mSunMoney);
    ImGui::Text("Sun Count Down:   %d", b->mBank.mSunCountDown);
    ImGui::Text("Suns Fallen:      %d", b->mBank.mNumSunsFallen);
  }
  if (b->mDebug.CanUseWaveCheats()) {
    ImGui::Text("Wave:             %d / %d", b->mWaves.mCurrentWave, b->mWaves.mNumWaves);
    ImGui::Text("Total Spawned:    %d", b->mWaves.mTotalSpawnedWaves);
  }
  int const aActiveSecs = b->mStats.mPlayTimeActiveLevel / 100;
  ImGui::Text("Play Time Active: %02d:%02d", aActiveSecs / 60, aActiveSecs % 60);
  ImGui::Text("Main Counter:     %d", b->mMainCounter);
  ImGui::Text("Min FPS:          %.1f", b->mDebug.mMinFPS);
  ImGui::Text("Draw Count:       %d", b->mDrawCount);

  ImGui::SeparatorText("Session Stats");
  ImGui::Text("Graves Cleared:   %d", b->mStats.mGravesCleared);
  ImGui::Text("Plants Eaten:     %d", b->mStats.mPlantsEaten);
  ImGui::Text("Plants Shoveled:  %d", b->mStats.mPlantsShoveled);
  ImGui::Text("Coins Collected:  %d", b->mStats.mCoinsCollected);
  ImGui::Text("Diamonds:         %d", b->mStats.mDiamondsCollected);
  ImGui::Text("Gargantuars CC:   %d", b->mStats.mGargantuarsKillsByCornCob);
  ImGui::Text("Triggered Mowers: %d", b->mStats.mTriggeredLawnMowers);

  ImGui::Separator();
  if (ImGui::Button("Reset Session Stats")) {
    b->mStats.mGravesCleared = b->mStats.mPlantsEaten = b->mStats.mPlantsShoveled = 0;
    b->mStats.mCoinsCollected = b->mStats.mDiamondsCollected = b->mStats.mPottedPlantsCollected = 0;
    b->mStats.mChocolateCollected = b->mStats.mTriggeredLawnMowers = 0;
    b->mStats.mGargantuarsKillsByCornCob = 0;
  }
}

// ─── Save File ───────────────────────────────────────────────
namespace {
bool InputProfileInt(const char *theLabel, int &theValue, int theMin = 0, int theMax = std::numeric_limits<int>::max()) {
  int aValue = theValue;
  if (!ImGui::InputInt(theLabel, &aValue)) {
    return false;
  }

  aValue = std::clamp(aValue, theMin, theMax);
  if (theValue == aValue) {
    return false;
  }
  theValue = aValue;
  return true;
}

bool DrawHouseCounter(const char *theLabel, int &theCount) {
  bool aChanged = InputProfileInt(theLabel, theCount);
  ImGui::PushID(theLabel);
  for (const auto &[aLabel, aCount] : std::array{
           std::pair{"0", 0},
           std::pair{"10k", 10000},
           std::pair{"50k", 50000},
           std::pair{"100k", 100000},
       }) {
    ImGui::SameLine();
    if (ImGui::SmallButton(aLabel) && theCount != aCount) {
      theCount = aCount;
      aChanged = true;
    }
  }
  ImGui::PopID();
  return aChanged;
}

template <std::size_t N>
bool DrawTotalHouseCounter(const char *theLabel, std::array<int, N> &theCounts, int theDefaultIndex, int theCurrentTotal) {
  int aTotal = theCurrentTotal;
  if (!DrawHouseCounter(theLabel, aTotal)) {
    return false;
  }
  if (aTotal == 0) {
    theCounts.fill(0);
    return true;
  }
  if (aTotal > theCurrentTotal) {
    auto const aDefault = static_cast<std::size_t>(theDefaultIndex);
    int64_t const aNext = static_cast<int64_t>(theCounts[aDefault]) + static_cast<int64_t>(aTotal - theCurrentTotal);
    theCounts[aDefault] = static_cast<int>(std::min<int64_t>(aNext, std::numeric_limits<int>::max()));
    return true;
  }
  int aToRemove = theCurrentTotal - aTotal;
  for (int &aCount : theCounts) {
    int const aTake = std::min(aCount, aToRemove);
    aCount -= aTake;
    aToRemove -= aTake;
    if (aToRemove == 0) {
      break;
    }
  }
  return true;
}

int &ProfileRecord(PlayerInfo &theProfile, GameMode theMode) {
  return theProfile.mChallengeRecords[static_cast<int>(theMode) - static_cast<int>(GameMode::GAMEMODE_SURVIVAL_NORMAL_STAGE_1)];
}

int ChallengeCompletionTarget(GameMode theMode) {
  if (LawnApp::IsSurvivalNormal(theMode)) {
    return SURVIVAL_NORMAL_FLAGS;
  }
  if (LawnApp::IsSurvivalHard(theMode)) {
    return SURVIVAL_HARD_FLAGS;
  }
  return 1;
}

void CompleteAllChallengeTrophies(PlayerInfo &theProfile) {
  theProfile.mFinishedAdventure = std::max(1, theProfile.mFinishedAdventure);
  theProfile.mHasUnlockedMinigames = true;
  theProfile.mHasUnlockedPuzzleMode = true;
  theProfile.mHasUnlockedSurvivalMode = true;
  theProfile.mHasNewMiniGame = false;
  theProfile.mHasNewScaryPotter = false;
  theProfile.mHasNewIZombie = false;
  theProfile.mHasNewSurvival = false;
  for (const ChallengeDefinition &aChallenge : gChallengeDefs) {
    if (aChallenge.mPage != ChallengePage::CHALLENGE_PAGE_SURVIVAL &&
        aChallenge.mPage != ChallengePage::CHALLENGE_PAGE_CHALLENGE &&
        aChallenge.mPage != ChallengePage::CHALLENGE_PAGE_PUZZLE) {
      continue;
    }

    const GameMode aMode = aChallenge.mChallengeMode;
    if (!HasFlag(GetGameModeDefinition(aMode).mTraits, GameModeTraits::ENDLESS)) {
      int &aRecord = ProfileRecord(theProfile, aMode);
      aRecord = std::max(aRecord, ChallengeCompletionTarget(aMode));
    }
  }
}

void EnsurePageUnlockedForCompletion(PlayerInfo &theProfile, ChallengePage thePage) {
  theProfile.mFinishedAdventure = std::max(1, theProfile.mFinishedAdventure);
  switch (thePage) {
  case ChallengePage::CHALLENGE_PAGE_CHALLENGE:
    theProfile.mHasUnlockedMinigames = true;
    theProfile.mHasNewMiniGame = false;
    break;
  case ChallengePage::CHALLENGE_PAGE_PUZZLE:
    theProfile.mHasUnlockedPuzzleMode = true;
    theProfile.mHasNewScaryPotter = false;
    theProfile.mHasNewIZombie = false;
    break;
  case ChallengePage::CHALLENGE_PAGE_SURVIVAL:
    theProfile.mHasUnlockedSurvivalMode = true;
    theProfile.mHasNewSurvival = false;
    break;
  default:
    break;
  }
}

bool ContainsCaseInsensitive(std::string_view theText, std::string_view theNeedle) {
  if (theNeedle.empty()) {
    return true;
  }
  auto const anIt = std::ranges::search(theText, theNeedle, [](char a, char b) {
    return std::tolower(static_cast<unsigned char>(a)) == std::tolower(static_cast<unsigned char>(b));
  });
  return !anIt.empty();
}
} // namespace

bool DebuggerWindow::DrawProfileInfo(PlayerInfo &theProfile, bool &theProgressChanged) const {
  ImGui::SeparatorText("House Statistics");
  bool aChanged = DrawTotalHouseCounter("Zombies Killed", theProfile.mZombiesKilledByType,
                                        ZombieType::Of<Zombies::Normal>().GetIndex(), theProfile.GetTotalZombiesKilled());
  aChanged |= DrawTotalHouseCounter("Plants Lost", theProfile.mPlantsLostByType,
                                    SeedType::Of<Plants::Peashooter>().GetIndex(), theProfile.GetTotalPlantsLost());

  constexpr int SECONDS_PER_MINUTE = 60;
  constexpr int MAX_PLAYTIME_MINUTES = std::numeric_limits<int>::max() / SECONDS_PER_MINUTE - 1;
  int aMinutes = std::clamp(theProfile.mPlayTimeActivePlayer / SECONDS_PER_MINUTE, 0, MAX_PLAYTIME_MINUTES);
  int aSeconds = theProfile.mPlayTimeActivePlayer % SECONDS_PER_MINUTE;
  bool aPlaytimeChanged = InputProfileInt("Playtime (minutes)", aMinutes, 0, MAX_PLAYTIME_MINUTES);
  aPlaytimeChanged |= InputProfileInt("Playtime (seconds)", aSeconds, 0, SECONDS_PER_MINUTE - 1);
  if (aPlaytimeChanged) {
    theProfile.mPlayTimeActivePlayer = aMinutes * SECONDS_PER_MINUTE + aSeconds;
    aChanged = true;
  }

  aChanged |= InputProfileInt("Coins", theProfile.mCoins, 0, 99999);
  aChanged |= InputProfileInt("Survival Endless (flags)", ProfileRecord(theProfile, GameMode::GAMEMODE_SURVIVAL_ENDLESS_STAGE_3));
  aChanged |= InputProfileInt("Tree of Wisdom (feet)", ProfileRecord(theProfile, GameMode::GAMEMODE_TREE_OF_WISDOM));
  aChanged |= InputProfileInt("Tree Food (save value)", theProfile.mPurchases[StoreItem::STORE_ITEM_TREE_FOOD]);

  ImGui::Text("Zen Garden plants: %d", theProfile.mNumPottedPlants);
  ImGui::BeginDisabled(mApp->mBoard != nullptr || mApp->mZenGarden == nullptr);
  ImGui::SameLine();
  if (ImGui::SmallButton("Add Marigold") && theProfile.mNumPottedPlants < MAX_POTTED_PLANTS) {
    int const aPlantCount = theProfile.mNumPottedPlants;
    PottedPlant aPlant;
    aPlant.InitializePottedPlant(SeedType::Of<Plants::Marigold>());
    mApp->mZenGarden->AddPottedPlant(&aPlant);
    aChanged |= theProfile.mNumPottedPlants != aPlantCount;
  }
  ImGui::SameLine();
  if (ImGui::SmallButton("Remove Last Plant") && theProfile.mNumPottedPlants > 0) {
    theProfile.mPottedPlant[--theProfile.mNumPottedPlants] = {};
    aChanged = true;
  }
  ImGui::EndDisabled();

  ImGui::SeparatorText("Progression");
  bool const anAdventureBoardActive = mApp->mBoard != nullptr && mApp->IsAdventureMode();
  ImGui::BeginDisabled(anAdventureBoardActive);
  theProgressChanged |= InputProfileInt("Adventure Level", theProfile.mLevel, 1, NUM_LEVELS);
  theProgressChanged |= InputProfileInt("Finished Adventure", theProfile.mFinishedAdventure);
  ImGui::Text("Almanac: %s   Store: %s   Gold Trophy: %s",
              mApp->CanShowAlmanac() ? "open" : "locked", mApp->CanShowStore() ? "open" : "locked",
              mApp->EarnedGoldTrophy() ? "earned" : "unearned");
  if (ImGui::Button("Unlock Almanac")) {
    theProfile.mLevel = std::max(theProfile.mLevel, 15);
    theProgressChanged = true;
  }
  ImGui::SameLine();
  if (ImGui::Button("Unlock Store")) {
    theProfile.mLevel = std::max(theProfile.mLevel, 25);
    theProgressChanged = true;
  }
  ImGui::SameLine();
  if (ImGui::Button("Award Gold Trophy")) {
    CompleteAllChallengeTrophies(theProfile);
    theProgressChanged = true;
  }
  ImGui::EndDisabled();
  if (anAdventureBoardActive) {
    ImGui::TextDisabled("Adventure progression is editable between levels");
  }

  ImGui::SeparatorText("Flags");
  aChanged |= ImGui::Checkbox("Used Cheat Keys", &theProfile.mHasUsedCheatKeys);
  theProgressChanged |= ImGui::Checkbox("Minigames Unlocked", &theProfile.mHasUnlockedMinigames);
  ImGui::SameLine();
  theProgressChanged |= ImGui::Checkbox("Puzzle Unlocked", &theProfile.mHasUnlockedPuzzleMode);
  ImGui::SameLine();
  theProgressChanged |= ImGui::Checkbox("Survival Unlocked", &theProfile.mHasUnlockedSurvivalMode);
  aChanged |= ImGui::Checkbox("New MiniGame", &theProfile.mHasNewMiniGame);
  aChanged |= ImGui::Checkbox("New IZombie", &theProfile.mHasNewIZombie);
  ImGui::SameLine();
  aChanged |= ImGui::Checkbox("New Vasebreaker", &theProfile.mHasNewScaryPotter);
  ImGui::SameLine();
  aChanged |= ImGui::Checkbox("New Survival", &theProfile.mHasNewSurvival);
  aChanged |= ImGui::Checkbox("Has Seen Stinky", &theProfile.mHasSeenStinky);
  ImGui::SameLine();
  aChanged |= ImGui::Checkbox("Need Magic Taco Reward", &theProfile.mNeedsMagicTacoReward);

  ImGui::SeparatorText("Actions");
  ImGui::BeginDisabled(anAdventureBoardActive);
  if (ImGui::Button("Full Unlock")) {
    CompleteAllChallengeTrophies(theProfile);
    theProfile.AddCoins(100000);
    theProfile.mEarnedAchievements.fill(true);
    theProfile.mShownAchievements.fill(true);
    theProgressChanged = true;
  }
  ImGui::EndDisabled();
  return aChanged;
}

bool DebuggerWindow::DrawProfileAchievements(PlayerInfo &theProfile) const {
  bool aChanged = false;
  for (int i = 0; i < static_cast<int>(AchievementID::NUM_ACHIEVEMENT_TYPES); i++) {
    ImGui::PushID(i);
    ImGui::SeparatorText(TodStringTranslate(gAchievementDefs[i].mName).c_str());
    if (ImGui::Checkbox("Earned", &theProfile.mEarnedAchievements[i])) {
      if (theProfile.mEarnedAchievements[i]) {
        mApp->mAchievements->GiveAchievement(static_cast<AchievementID>(i), true);
      }
      aChanged = true;
    }
    ImGui::SameLine();
    aChanged |= ImGui::Checkbox("Shown", &theProfile.mShownAchievements[i]);
    ImGui::PopID();
  }
  return aChanged;
}

bool DebuggerWindow::DrawProfilePurchases(PlayerInfo &theProfile) {
  bool aChanged = false;
  for (int i = 0; i < static_cast<int>(StoreItem::NUM_STORE_ITEM_MAX); i++) {
    ImGui::PushID(i);
    if (i == static_cast<int>(StoreItem::STORE_ITEM_STINKY_THE_SNAIL)) {
      auto aLastWakeTime = static_cast<ImS64>(theProfile.mLastStinkyWakeTime);
      if (ImGui::InputScalar("Stinky wake time", ImGuiDataType_S64, &aLastWakeTime)) {
        theProfile.mLastStinkyWakeTime = static_cast<std::time_t>(aLastWakeTime);
        aChanged = true;
      }
    } else {
      aChanged |= InputProfileInt(std::format("Item {}", i).c_str(), theProfile.mPurchases[i]);
    }
    ImGui::PopID();
  }
  if (ImGui::Button("Buy All")) {
    aChanged = true;
    for (int i = 0; i < static_cast<int>(StoreItem::NUM_STORE_ITEM_MAX); i++) {
      if (i == static_cast<int>(StoreItem::STORE_ITEM_STINKY_THE_SNAIL)) {
        theProfile.mLastStinkyWakeTime = std::max<std::time_t>(theProfile.mLastStinkyWakeTime, 1);
      } else {
        theProfile.mPurchases[i] = std::max(theProfile.mPurchases[i], 1);
      }
    }
  }
  return aChanged;
}

namespace {
std::vector<int> GetSortedPageEntries(ChallengePage thePage) {
  std::vector<int> aEntries;
  for (int i = 0; i < NUM_CHALLENGE_MODES; i++) {
    if (gChallengeDefs[i].mPage == thePage) {
      aEntries.push_back(i);
    }
  }
  std::ranges::sort(aEntries, [](int a, int b) {
    if (gChallengeDefs[a].mRow != gChallengeDefs[b].mRow) {
      return gChallengeDefs[a].mRow < gChallengeDefs[b].mRow;
    }
    return gChallengeDefs[a].mCol < gChallengeDefs[b].mCol;
  });
  return aEntries;
}

bool DrawRecordPageUnlockCheckbox(PlayerInfo &theProfile, ChallengePage thePage) {
  bool *aFlag = nullptr;
  switch (thePage) {
  case ChallengePage::CHALLENGE_PAGE_CHALLENGE:
    aFlag = &theProfile.mHasUnlockedMinigames;
    break;
  case ChallengePage::CHALLENGE_PAGE_PUZZLE:
    aFlag = &theProfile.mHasUnlockedPuzzleMode;
    break;
  case ChallengePage::CHALLENGE_PAGE_SURVIVAL:
    aFlag = &theProfile.mHasUnlockedSurvivalMode;
    break;
  default:
    return false;
  }
  bool const aChanged = ImGui::Checkbox("Menu Unlocked", aFlag);
  ImGui::SameLine();
  return aChanged;
}

bool CompleteAllEntries(PlayerInfo &theProfile, ChallengePage thePage, const std::vector<int> &theEntries) {
  bool aChanged = false;
  if (thePage != ChallengePage::CHALLENGE_PAGE_LIMBO) {
    int const aPrevAdventure = theProfile.mFinishedAdventure;
    EnsurePageUnlockedForCompletion(theProfile, thePage);
    aChanged |= theProfile.mFinishedAdventure != aPrevAdventure;
  }
  for (int const aIdx : theEntries) {
    GameMode const aMode = gChallengeDefs[aIdx].mChallengeMode;
    if (HasFlag(GetGameModeDefinition(aMode).mTraits, GameModeTraits::ENDLESS)) {
      continue;
    }
    int const aTarget = ChallengeCompletionTarget(aMode);
    if (theProfile.mChallengeRecords[aIdx] < aTarget) {
      theProfile.mChallengeRecords[aIdx] = aTarget;
      aChanged = true;
    }
  }
  return aChanged;
}

bool CompleteNextEntry(const LawnApp &theApp, PlayerInfo &theProfile, ChallengePage thePage,
                       const std::vector<int> &theEntries) {
  for (int const aIdx : theEntries) {
    GameMode const aMode = gChallengeDefs[aIdx].mChallengeMode;
    if (!HasFlag(GetGameModeDefinition(aMode).mTraits, GameModeTraits::ENDLESS) && !theApp.HasBeatenChallenge(aMode)) {
      theProfile.mChallengeRecords[aIdx] = ChallengeCompletionTarget(aMode);
      if (thePage != ChallengePage::CHALLENGE_PAGE_LIMBO) {
        EnsurePageUnlockedForCompletion(theProfile, thePage);
      }
      return true;
    }
  }
  return false;
}

bool ResetAllEntries(PlayerInfo &theProfile, const std::vector<int> &theEntries) {
  bool aChanged = false;
  for (int const aIdx : theEntries) {
    if (theProfile.mChallengeRecords[aIdx] != 0) {
      theProfile.mChallengeRecords[aIdx] = 0;
      aChanged = true;
    }
  }
  return aChanged;
}

bool DrawRecordRow(LawnApp &theApp, PlayerInfo &theProfile, int theIdx, bool theCanFastLoad) {
  ChallengeDefinition const &aDef = gChallengeDefs[theIdx];
  GameMode const aMode = aDef.mChallengeMode;
  bool const aIsEndless = HasFlag(GetGameModeDefinition(aMode).mTraits, GameModeTraits::ENDLESS);
  int const aTarget = ChallengeCompletionTarget(aMode);
  bool aChanged = false;

  ImGui::PushID(theIdx);
  ImGui::TableNextRow();

  ImGui::TableSetColumnIndex(0);
  if (aIsEndless) {
    ImGui::TextDisabled("∞");
  } else {
    bool aBeaten = theApp.HasBeatenChallenge(aMode);
    if (ImGui::Checkbox("##done", &aBeaten)) {
      theProfile.mChallengeRecords[theIdx] = aBeaten ? aTarget : 0;
      if (aBeaten && aDef.mPage != ChallengePage::CHALLENGE_PAGE_LIMBO) {
        EnsurePageUnlockedForCompletion(theProfile, aDef.mPage);
      }
      aChanged = true;
    }
  }

  ImGui::TableSetColumnIndex(1);
  ImGui::TextUnformatted(TodStringTranslate(aDef.mChallengeName).c_str());

  ImGui::TableSetColumnIndex(2);
  ImGui::SetNextItemWidth(-1.0f);
  aChanged |= InputProfileInt("##rec", theProfile.mChallengeRecords[theIdx]);

  ImGui::TableSetColumnIndex(3);
  ImGui::BeginDisabled(!theCanFastLoad);
  if (ImGui::SmallButton("Play")) {
    theApp.FastLoad(aMode);
  }
  ImGui::EndDisabled();

  ImGui::PopID();
  return aChanged;
}

bool DrawRecordPageTable(LawnApp &theApp, PlayerInfo &theProfile, const std::vector<int> &theEntries,
                         std::string_view theFilter) {
  if (!ImGui::BeginTable("ChallengeRecordsTable", 4, SCROLL_TABLE_FLAGS)) {
    return false;
  }

  ImGui::TableSetupScrollFreeze(0, 1);
  ImGui::TableSetupColumn("Done", ImGuiTableColumnFlags_WidthFixed, 48.0f);
  ImGui::TableSetupColumn("Challenge", ImGuiTableColumnFlags_WidthStretch);
  ImGui::TableSetupColumn("Record", ImGuiTableColumnFlags_WidthFixed, 105.0f);
  ImGui::TableSetupColumn("Launch", ImGuiTableColumnFlags_WidthFixed, 54.0f);
  ImGui::TableHeadersRow();

  bool const aCanFastLoad = theApp.mPlayerInfo != nullptr && theApp.mGameScene != GameScenes::SCENE_LOADING;
  bool aChanged = false;
  for (int const aIdx : theEntries) {
    std::string const aName = TodStringTranslate(gChallengeDefs[aIdx].mChallengeName);
    if (ContainsCaseInsensitive(aName, theFilter)) {
      aChanged |= DrawRecordRow(theApp, theProfile, aIdx, aCanFastLoad);
    }
  }
  ImGui::EndTable();
  return aChanged;
}

bool DrawRecordPageTab(LawnApp &theApp, PlayerInfo &theProfile, const char *theTabName, ChallengePage thePage,
                       std::string_view theFilter) {
  int const aTrophiesGot = theApp.GetNumTrophies(thePage);
  int const aTrophiesTotal = thePage == ChallengePage::CHALLENGE_PAGE_LIMBO ? 0 : LawnApp::GetTotalTrophies(thePage);
  std::string const aTabLabel =
      aTrophiesTotal > 0 ? std::format("{} ({}/{})###rec_page_{}", theTabName, aTrophiesGot, aTrophiesTotal, static_cast<int>(thePage))
                         : std::format("{}###rec_page_{}", theTabName, static_cast<int>(thePage));

  if (!ImGui::BeginTabItem(aTabLabel.c_str())) {
    return false;
  }

  std::vector<int> const aEntries = GetSortedPageEntries(thePage);
  if (aTrophiesTotal > 0) {
    float const aRatio = static_cast<float>(aTrophiesGot) / static_cast<float>(aTrophiesTotal);
    std::string const aOverlay = std::format("Trophies: {} / {}", aTrophiesGot, aTrophiesTotal);
    ImGui::ProgressBar(aRatio, ImVec2(-1.0f, 0.0f), aOverlay.c_str());
  }

  bool aChanged = DrawRecordPageUnlockCheckbox(theProfile, thePage);
  if (ImGui::Button("Complete All")) {
    aChanged |= CompleteAllEntries(theProfile, thePage, aEntries);
  }
  ImGui::SameLine();
  if (ImGui::Button("Complete Next")) {
    aChanged |= CompleteNextEntry(theApp, theProfile, thePage, aEntries);
  }
  ImGui::SameLine();
  if (ImGui::Button("Reset All")) {
    aChanged |= ResetAllEntries(theProfile, aEntries);
  }
  if (theApp.mChallengeScreen != nullptr) {
    ImGui::SameLine();
    if (ImGui::Checkbox("Show All Cards", &theApp.mChallengeScreen->mCheatEnableChallenges)) {
      theApp.mChallengeScreen->RefreshFromProfile();
    }
  }

  aChanged |= DrawRecordPageTable(theApp, theProfile, aEntries, theFilter);
  ImGui::EndTabItem();
  return aChanged;
}
} // namespace

bool DebuggerWindow::DrawProfileRecords(PlayerInfo &theProfile) {
  static constexpr auto RECORD_PAGES = std::to_array<std::pair<const char *, ChallengePage>>({
      {"Minigames", ChallengePage::CHALLENGE_PAGE_CHALLENGE},
      {"Puzzle", ChallengePage::CHALLENGE_PAGE_PUZZLE},
      {"Survival", ChallengePage::CHALLENGE_PAGE_SURVIVAL},
      {"Limbo", ChallengePage::CHALLENGE_PAGE_LIMBO},
  });

  ImGui::SetNextItemWidth(220);
  ImGui::InputTextWithHint("##challenge_filter", "Filter by name...", mChallengeFilter.data(), mChallengeFilter.size());
  ImGui::SameLine();
  if (ImGui::SmallButton("Clear##challenge_filter_clear")) {
    mChallengeFilter[0] = '\0';
  }

  bool aChanged = false;
  if (ImGui::BeginTabBar("RecordPageTabs")) {
    std::string_view const aFilter(mChallengeFilter.data());
    for (const auto &[aTabName, aPage] : RECORD_PAGES) {
      aChanged |= DrawRecordPageTab(*mApp, theProfile, aTabName, aPage, aFilter);
    }
    ImGui::EndTabBar();
  }
  return aChanged;
}

void DebuggerWindow::DrawSaveFileTab() {
  if (!mApp->mPlayerInfo) {
    ImGui::TextDisabled("No profile loaded");
    return;
  }
  PlayerInfo *pi = mApp->mPlayerInfo;

  ImGui::SeparatorText(std::format("Profile: {}", pi->mName).c_str());
  bool aProgressChanged = false;
  bool aChanged = ImGui::Button("Save Now");

  if (ImGui::BeginTabBar("SaveTabs")) {
    if (ImGui::BeginTabItem("Info")) {
      aChanged |= DrawProfileInfo(*pi, aProgressChanged);
      ImGui::EndTabItem();
    }
    if (ImGui::BeginTabItem("Achievements")) {
      aChanged |= DrawProfileAchievements(*pi);
      ImGui::EndTabItem();
    }
    if (ImGui::BeginTabItem("Records")) {
      aProgressChanged |= DrawProfileRecords(*pi);
      ImGui::EndTabItem();
    }
    if (ImGui::BeginTabItem("Purchases")) {
      aChanged |= DrawProfilePurchases(*pi);
      ImGui::EndTabItem();
    }
    ImGui::EndTabBar();
  }

  if (aChanged || aProgressChanged) {
    pi->SaveDetails();
    if (mApp->mGameSelector) {
      if (aProgressChanged) {
        mApp->mGameSelector->SyncProfile(false);
      } else if (mApp->mGameSelector->mStatsHouseWidget) {
        mApp->mGameSelector->mStatsHouseWidget->SyncStats();
      }
    }
    if (aProgressChanged && mApp->mChallengeScreen) {
      mApp->mChallengeScreen->RefreshFromProfile();
    }
  }
}

// ─── Debug panel ─────────────────────────────────────────────
void DebuggerWindow::DrawDebugTab() {
  ImGui::SeparatorText("Debug Text Mode");
  if (mApp->mBoard) {
    BoardDebug &aDebug = mApp->mBoard->mDebug;
    int const dtm = static_cast<int>(aDebug.mDebugTextMode);
    if (ImGui::BeginCombo("Mode##dtm", DebugTextModeName(static_cast<DebugTextMode>(dtm)))) {
      for (int i = 0; i < static_cast<int>(DebugTextMode::DEBUG_TEXT_MAX); i++) {
        bool const s = (dtm == i);
        const auto aMode = static_cast<DebugTextMode>(i);
        const auto aFlags = aDebug.CanShowDebugOverlay(aMode) ? ImGuiSelectableFlags_None : ImGuiSelectableFlags_Disabled;
        if (ImGui::Selectable(DebugTextModeName(aMode), s, aFlags)) {
          aDebug.mDebugTextMode = aMode;
        }
        if (s) {
          ImGui::SetItemDefaultFocus();
        }
      }
      ImGui::EndCombo();
    }
  }

  ImGui::SeparatorText("Misc");
  ImGui::Checkbox("Slow-Mo", &gSlowMo);
  ImGui::SameLine();
  ImGui::Checkbox("Fast-Mo", &gFastMo);
  ImGui::SameLine();
}

void DebuggerWindow::DrawReanimCache() {
  if (!mApp->mReanimatorCache) {
    ImGui::TextDisabled("No reanimator cache active");
    return;
  }
  if (ImGui::Button("Clear Cache")) {
    mApp->mReanimatorCache->ReanimatorCacheClear();
    mApp->mReanimatorCache->ReanimatorCacheInitialize(mApp);
  }
  if (ImGui::BeginTabBar("SaveTabs")) {
    if (ImGui::BeginTabItem("Plants")) {
      for (SeedType const aSeedType : AllPlants()) {
        Image *anImage = mApp->mReanimatorCache->mPlantImages[aSeedType].get();
        ImGui::SeparatorText(std::format("{} - {}", aSeedType->mPlantName, anImage ? "Cached" : "Not cached").c_str());
        if (anImage) {
          ImGui::Image(static_cast<ImTextureID>(anImage->GetTexture()), ImVec2(anImage->mWidth, anImage->mHeight));
        }
      }
      ImGui::EndTabItem();
    }
    if (ImGui::BeginTabItem("Zombies")) {
      for (const auto &[aKey, anImage] : mApp->mReanimatorCache->mZombieImages) {
        ImGui::SeparatorText(std::format("{} - {}", aKey.first->mZombieName, aKey.second).c_str());
        if (anImage) {
          ImGui::Image(static_cast<ImTextureID>(anImage->GetTexture()), ImVec2(anImage->mWidth, anImage->mHeight));
        }
      }
      ImGui::EndTabItem();
    }
    if (ImGui::BeginTabItem("Lawn Mowers")) {
      for (size_t i = 0; i < mApp->mReanimatorCache->mLawnMowers.size(); i++) {
        Image *anImage = mApp->mReanimatorCache->mLawnMowers[i].get();
        ImGui::SeparatorText(std::format("ID: {} - {}", i, anImage ? "Cached" : "Not cached").c_str());
        if (anImage) {
          ImGui::Image(static_cast<ImTextureID>(anImage->GetTexture()), ImVec2(anImage->mWidth, anImage->mHeight));
        }
      }
      ImGui::EndTabItem();
    }
    if (ImGui::BeginTabItem("Variations")) {
      for (const ReanimCacheImageVariation &aImageVariation : mApp->mReanimatorCache->mImageVariationList) {
        Image *anImage = aImageVariation.mImage.get();
        ImGui::SeparatorText(std::format("ID: {} - {}", (*aImageVariation.mSeedType).mPlantName, GetVariationString(aImageVariation.mDrawVariation)).c_str());
        if (anImage) {
          ImGui::Image(static_cast<ImTextureID>(anImage->GetTexture()), ImVec2(anImage->mWidth, anImage->mHeight));
        }
      }
      ImGui::EndTabItem();
    }
    ImGui::EndTabBar();
  }
}

// ─── App panel ───────────────────────────────────────────────
void DebuggerWindow::DrawAppTab() {
  ImGui::SeparatorText("App State");
  ImGui::Text("Scene:     %s", GameSceneName(static_cast<int>(mApp->mGameScene)));
  ImGui::Text("GameMode:  %d", static_cast<int>(mApp->mGameMode));
  ImGui::Text("AppCounter:%d", mApp->mAppCounter);

  ImGui::SeparatorText("Cheats");
  ImGui::BeginDisabled(mApp->mBoard == nullptr || !mApp->mBoard->mDebug.CanUseGameplayCheats());
  ImGui::Checkbox("Easy Planting", &mApp->mEasyPlantingCheat);
  ImGui::EndDisabled();
  ImGui::SameLine();
  ImGui::Checkbox("TodCheatKeys", &mApp->mTodCheatKeys);
  ImGui::SameLine();
  ImGui::Checkbox("Debug Mode", &mApp->mDebuggerEnabled);

  ImGui::SeparatorText("Fast Load");
  {
    static auto aModes = std::to_array<const GameMode>({
        GameMode::GAMEMODE_ADVENTURE,
        GameMode::GAMEMODE_SURVIVAL_NORMAL_STAGE_1,
        GameMode::GAMEMODE_SURVIVAL_HARD_STAGE_1,
        GameMode::GAMEMODE_SURVIVAL_ENDLESS_STAGE_1,
        GameMode::GAMEMODE_CHALLENGE_WAR_AND_PEAS,
        GameMode::GAMEMODE_CHALLENGE_WALLNUT_BOWLING,
        GameMode::GAMEMODE_CHALLENGE_LAST_STAND,
        GameMode::GAMEMODE_CHALLENGE_FINAL_BOSS,
        GameMode::GAMEMODE_CHALLENGE_ZEN_GARDEN,
        GameMode::GAMEMODE_TREE_OF_WISDOM,
    });
    static auto aModeNames = std::to_array<const char *>({
        "Adventure",
        "Surv Normal",
        "Surv Hard",
        "Surv Endless",
        "War&Peas",
        "Wallnut Bowl",
        "Last Stand",
        "Final Boss",
        "Zen Garden",
        "Tree Wisdom",
    });
    constexpr int COUNT = 10;
    ImGui::SetNextItemWidth(180);
    if (ImGui::BeginCombo("##flmode", aModeNames[mFastLoadModeIdx])) {
      for (int i = 0; i < COUNT; i++) {
        bool const s = (mFastLoadModeIdx == i);
        if (ImGui::Selectable(aModeNames[i], s)) {
          mFastLoadModeIdx = i;
        }
        if (s) {
          ImGui::SetItemDefaultFocus();
        }
      }
      ImGui::EndCombo();
    }
    ImGui::SameLine();
    ImGui::BeginDisabled(mApp->mPlayerInfo == nullptr || mApp->mGameScene == GameScenes::SCENE_LOADING);
    if (ImGui::Button("Fast Load!")) {
      mApp->FastLoad(aModes[mFastLoadModeIdx]);
    }
    ImGui::EndDisabled();
  }

  if (mApp->mPlayerInfo) {
    ImGui::SeparatorText("Profile");
    ImGui::Text("Name: %s  Coins: %d  Level: %d",
                mApp->mPlayerInfo->mName.c_str(),
                mApp->mPlayerInfo->mCoins,
                mApp->mPlayerInfo->mLevel);
  }
}

#endif
