#include "Gameplay/BoardDebug.hpp"

#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdlib>
#include <format>
#include <ranges>
#include <span>
#include <string>

#include "Common/ConstEnums.hpp"
#include "Common/GameConstants.hpp"
#include "Common/Resources.hpp"
#include "Gameplay/Board.hpp"
#include "Gameplay/BoardWaves.hpp"
#include "Gameplay/Challenge.hpp"
#include "Gameplay/CursorObject.hpp"
#include "Gameplay/Cutscene.hpp"
#include "Gameplay/GameModes.hpp"
#include "Gameplay/LawnGridSize.hpp"
#include "Gameplay/MessageWidget.hpp"
#include "Gameplay/ZenGarden.hpp"
#include "LawnApp.hpp"
#include "Objects/LawnMower.hpp"
#include "Objects/Plant.hpp"
#include "Objects/PlantType.hpp"
#include "Objects/Projectile.hpp"
#include "Objects/Projectiles/LobbedProjectiles.hpp"
#include "Objects/SeedPacket.hpp"
#include "Objects/ZombieDefinition.hpp"
#include "Objects/ZombieType.hpp"
#include "Objects/Zombies/AllZombies.hpp"
#include "Save/PlayerInfo.hpp"
#include "Save/SaveContext.hpp"
#include "SexyAppFramework/Common.hpp"
#include "SexyAppFramework/Font.hpp"
#include "SexyAppFramework/Graphics.hpp"
#include "SexyAppFramework/KeyCodes.hpp"
#include "SexyAppFramework/MusicInterface.hpp"
#include "SexyAppFramework/Rect.hpp"
#include "SexyAppFramework/WidgetManager.hpp"
#include "System/Achievements.hpp"
#include "System/Music.hpp"
#include "System/TypingCheck.hpp"
#include "TodLib/Attachment.hpp"
#include "TodLib/EffectSystem.hpp"
#include "TodLib/Reanimator.hpp"
#include "TodLib/TodCommon.hpp"
#include "TodLib/TodDebug.hpp"
#include "TodLib/TodFoley.hpp"
#include "TodLib/TodParticle.hpp"
#include "TodLib/Trail.hpp"
#include "Widget/GameButton.hpp"
#include "Widget/LawnDialog.hpp"
#include "Widget/SeedChooserScreen.hpp"

using namespace Sexy;

namespace {
void TodCrash() {
  TOD_ASSERT(false, "Crash{}", "!!!!");
}

struct ZombieCheatKey {
  SexyChar mKey;
  ZombieType mZombieType;
};

constexpr auto ZOMBOTANY_CHEAT_KEYS = std::to_array<ZombieCheatKey>({
    {'w', ZombieType::Of<Zombies::WallnutHead>()},
    {'t', ZombieType::Of<Zombies::TallnutHead>()},
    {'j', ZombieType::Of<Zombies::JalapenoHead>()},
    {'g', ZombieType::Of<Zombies::GatlingHead>()},
    {'s', ZombieType::Of<Zombies::SquashHead>()},
});

constexpr auto ZOMBIE_CHEAT_KEYS = std::to_array<ZombieCheatKey>({
    {'b', ZombieType::Of<Zombies::Bungee>()},
    {'o', ZombieType::Of<Zombies::Football>()},
    {'s', ZombieType::Of<Zombies::ScreenDoor>()},
    {'L', ZombieType::Of<Zombies::Ladder>()},
    {'y', ZombieType::Of<Zombies::Yeti>()},
    {'a', ZombieType::Of<Zombies::Flag>()},
    {'w', ZombieType::Of<Zombies::Newspaper>()},
    {'F', ZombieType::Of<Zombies::Balloon>()},
    {'n', ZombieType::Of<Zombies::Snorkel>()},
    {'c', ZombieType::Of<Zombies::Conehead>()},
    {'m', ZombieType::Of<Zombies::Dancer>()},
    {'h', ZombieType::Of<Zombies::Buckethead>()},
    {'D', ZombieType::Of<Zombies::Digger>()},
    {'p', ZombieType::Of<Zombies::PoleVaulter>()},
    {'P', ZombieType::Of<Zombies::Pogo>()},
    {'R', ZombieType::Of<Zombies::DolphinRider>()},
    {'j', ZombieType::Of<Zombies::JackInTheBox>()},
    {'g', ZombieType::Of<Zombies::Gargantuar>()},
    {'G', ZombieType::Of<Zombies::RedeyeGargantuar>()},
    {'i', ZombieType::Of<Zombies::Zamboni>()},
    {'C', ZombieType::Of<Zombies::Catapult>()},
});

const ZombieCheatKey *FindZombieCheatKey(std::span<const ZombieCheatKey> theKeys, SexyChar theChar) {
  const auto anIt = std::ranges::find(theKeys, theChar, &ZombieCheatKey::mKey);
  return anIt == theKeys.end() ? nullptr : &*anIt;
}
} // namespace
namespace {
std::string GetMusicBurstDebugText(const Music &theMusic) {
  switch (theMusic.mMusicBurstState) {
  case MusicBurstState::MUSIC_BURST_OFF:
    return "Off";
  case MusicBurstState::MUSIC_BURST_STARTING:
    return std::format("Starting {}/{}", theMusic.mBurstStateCounter, 400);
  case MusicBurstState::MUSIC_BURST_ON:
    return std::format("On at least until {}/{}", theMusic.mBurstStateCounter, 800);
  case MusicBurstState::MUSIC_BURST_FINISHING:
    return std::format("Finishing {}/{}", theMusic.mBurstStateCounter, 400);
  default:
    return "";
  }
}

std::string GetMusicDrumsDebugText(const Music &theMusic) {
  switch (theMusic.mMusicDrumsState) {
  case MusicDrumsState::MUSIC_DRUMS_OFF:
    return ", Drums off";
  case MusicDrumsState::MUSIC_DRUMS_ON_QUEUED:
    return ", Drums queued on";
  case MusicDrumsState::MUSIC_DRUMS_ON:
    return ", Drums on";
  case MusicDrumsState::MUSIC_DRUMS_OFF_QUEUED:
    return ", Drums queued off";
  case MusicDrumsState::MUSIC_DRUMS_FADING:
    return std::format(", Drums fading off {}/{}", theMusic.mDrumsStateCounter, 50);
  default:
    return "";
  }
}

std::string GetTrackerMusicDebugText(Music const &theMusic) {
  int const aPackedOrderMain = theMusic.GetMusicOrder(theMusic.mCurMusicFileMain);
  int const aCurrentOrder = LowWord(aPackedOrderMain);
  std::string aText =
      std::format("Music order {:02} row {:02}\n", LowWord(aPackedOrderMain), HighWord(aPackedOrderMain) / 4);
  if (theMusic.mCurMusicTune == MusicTune::MUSIC_TUNE_DAY_GRASSWALK ||
      theMusic.mCurMusicTune == MusicTune::MUSIC_TUNE_POOL_WATERYGRAVES ||
      theMusic.mCurMusicTune == MusicTune::MUSIC_TUNE_FOG_RIGORMORMIST ||
      theMusic.mCurMusicTune == MusicTune::MUSIC_TUNE_ROOF_GRAZETHEROOF) {
    int const aPackedOrderHihats = theMusic.GetMusicOrder(theMusic.mCurMusicFileHihats);
    int const aPackedOrderDrums = theMusic.GetMusicOrder(theMusic.mCurMusicFileDrums);
    if (aCurrentOrder == LowWord(aPackedOrderHihats) && aCurrentOrder == LowWord(aPackedOrderDrums)) {
      int aDiffHihats = HighWord(aPackedOrderHihats) - HighWord(aPackedOrderMain);
      int aDiffDrums = HighWord(aPackedOrderDrums) - HighWord(aPackedOrderMain);
      if (abs(aDiffHihats) > 1 || abs(aDiffDrums) > 1) {
        aText += std::format("Music unsynced hihats {} drums {}\n", aDiffHihats, aDiffDrums);
      }
    }

    float aBpm1 = theMusic.mMusicInterface->GetMusicBPM(static_cast<int>(theMusic.mCurMusicFileMain));
    float aBpm2 = theMusic.mMusicInterface->GetMusicBPM(static_cast<int>(theMusic.mCurMusicFileHihats));
    float aBpm3 = theMusic.mMusicInterface->GetMusicBPM(static_cast<int>(theMusic.mCurMusicFileDrums));
    aText += std::format("bpm1 {:f} bmp2 {:f} bpm3 {:f}\n", aBpm1, aBpm2, aBpm3);
  } else if (theMusic.mCurMusicTune == MusicTune::MUSIC_TUNE_NIGHT_MOONGRAINS) {
    int const aPackedOrderDrums = theMusic.GetMusicOrder(theMusic.mCurMusicFileDrums);
    aText += std::format("Drum order {:02} row {:02}\n", LowWord(aPackedOrderDrums),
                         HighWord(aPackedOrderDrums) / 4);
    int aDiffDrums = HighWord(aPackedOrderDrums) - HighWord(aPackedOrderMain);
    if (abs(aDiffDrums) > 0 && abs(aDiffDrums) <= 128) {
      aText += std::format("Drums unsynced {}", aDiffDrums);
    }
  }
  return aText;
}

std::string GetStreamedMusicDebugText(Music const &theMusic) {
  std::string aText = std::format("Music position {}\n", theMusic.GetMusicPosition(theMusic.mCurMusicFileMain));
  if (theMusic.mCurMusicFileDrums != MusicFile::MUSIC_FILE_NONE) {
    aText += std::format("Music drums position {}\n", theMusic.GetMusicPosition(theMusic.mCurMusicFileDrums));
  }
  if (theMusic.mCurMusicFileHihats != MusicFile::MUSIC_FILE_NONE) {
    aText += std::format("Music hihats position {}\n", theMusic.GetMusicPosition(theMusic.mCurMusicFileHihats));
  }
  return aText;
}
} // namespace

BoardDebug::BoardDebug(Board &theBoard) : mBoard(theBoard) {
}

BoardDebug::~BoardDebug() = default;

void BoardDebug::ResetFPSStats() {
  uint64_t const aTickCount = GetTicks();
  mStartDrawTime = aTickCount;
  mIntervalDrawTime = aTickCount;
  mBoard.mDrawCount = 1;
  mIntervalDrawCountStart = 1;
}

std::string BoardDebug::GetZombieSpawnDebugText() {
  int aTime = mBoard.mWaves.mZombieCountDownStart - mBoard.mWaves.mZombieCountDown;
  int const aCountDownStart = mBoard.mWaves.mZombieCountDownStart;
  float const aCountDownPercent = aCountDownStart > 0 ? 100.0f * aTime / aCountDownStart : 0.0f;

  std::string aText = "ZOMBIE SPAWNING DEBUG\n";
  aText += std::format("CurrentWave: {} of {}\n", mBoard.mWaves.mCurrentWave, mBoard.mWaves.mNumWaves);
  aText += std::format("TimeSinseLastSpawn: {} {}\n", aTime, aTime > 400 ? "" : "(too soon)");
  aText +=
      std::format("ZombieCountDown: {}/{} ({:.0f}%)\n", mBoard.mWaves.mZombieCountDown, aCountDownStart, aCountDownPercent);

  if (mBoard.mWaves.mCurrentWave > 0 && mBoard.mWaves.mZombieHealthToNextWave != -1) {
    int aTotalHealth = mBoard.mWaves.TotalZombiesHealthInWave(mBoard.mWaves.mCurrentWave - 1);
    int const aHealthRange = std::max(mBoard.mWaves.mZombieHealthWaveStart - mBoard.mWaves.mZombieHealthToNextWave, 1);
    float const aHealthFraction =
        static_cast<float>(mBoard.mWaves.mZombieHealthToNextWave - aTotalHealth + aHealthRange) / static_cast<float>(aHealthRange);
    aText += std::format("ZombieHealth: CurZombieHealth {} trigger {} ({:.0f}%)\n", aTotalHealth,
                         mBoard.mWaves.mZombieHealthToNextWave, aHealthFraction * 100);
  } else {
    aText += "ZombieHealth: before first wave\n";
  }

  if (mBoard.mWaves.mHugeWaveCountDown > 0) {
    aText += std::format("HugeWaveCountDown: {}\n", mBoard.mWaves.mHugeWaveCountDown);
  }

  Zombies::Boss *aBossZombie = mBoard.GetBossZombie();
  if (aBossZombie) {
    aText += std::format("\nSpawn: {}\n", aBossZombie->mSummonCounter);
    aText += std::format("Stomp: {}\n", aBossZombie->mStompCounter);
    aText += std::format("Bungee: {}\n", aBossZombie->mBungeeCounter);
    aText += std::format("Head: {}\n", aBossZombie->mHeadCounter);
    aText += std::format("Health: {} of {}\n", aBossZombie->mBodyHealth, aBossZombie->mBodyMaxHealth);
  }
  return aText;
}

std::string BoardDebug::GetMusicDebugText() {
  const Music &aMusic = *mBoard.mApp->mMusic;
  std::string aText = "MUSIC DEBUG\n";
  if (CanUseWaveCheats()) {
    aText += std::format("CurrentWave: {} of {}\n", mBoard.mWaves.mCurrentWave, mBoard.mWaves.mNumWaves);
  }
  if (aMusic.mCurMusicFileMain == MusicFile::MUSIC_FILE_NONE) {
    return aText + "No music";
  }

  aText += "Music Burst: " + GetMusicBurstDebugText(aMusic) + GetMusicDrumsDebugText(aMusic) + "\n";
  aText += Music::IsTrackerMusic(aMusic.mCurMusicTune) ? GetTrackerMusicDebugText(aMusic)
                                                       : GetStreamedMusicDebugText(aMusic);
  return aText;
}

std::string BoardDebug::GetMemoryDebugText() {
  std::string aText = "MEMORY DEBUG\n";
  aText += std::format("attachments {}\n", mBoard.mApp->mEffectSystem->mAttachmentHolder->mAttachments.mSize);
  aText += std::format("emitters {}\n", mBoard.mApp->mEffectSystem->mParticleHolder->mEmitters.mSize);
  aText += std::format("particles {}\n", mBoard.mApp->mEffectSystem->mParticleHolder->mParticles.mSize);
  aText += std::format("particle systems {}\n", mBoard.mApp->mEffectSystem->mParticleHolder->mParticleSystems.mSize);
  aText += std::format("trails {}\n", mBoard.mApp->mEffectSystem->mTrailHolder->mTrails.mSize);
  aText += std::format("reanimation {}\n", mBoard.mApp->mEffectSystem->mReanimationHolder->mReanimations.mSize);
  aText += std::format("zombies {}\n", mBoard.mZombies.GetSize());
  aText += std::format("plants {}\n", mBoard.mPlants.GetSize());
  aText += std::format("projectiles {}\n", mBoard.mProjectiles.GetSize());
  aText += std::format("coins {}\n", mBoard.mCoins.GetSize());
  if (HasLawnGrid()) {
    aText += std::format("lawn mowers {}\n", mBoard.mLawnMowers.mSize);
  }
  aText += std::format("grid items {}\n", mBoard.mGridItems.mSize);
  return aText;
}

void BoardDebug::DrawDebugText(Graphics *g) {
  if (!CanShowDebugOverlay(mDebugTextMode)) {
    return;
  }

  std::string aText;

  switch (mDebugTextMode) {
  case DebugTextMode::DEBUG_TEXT_NONE:
    break;

  case DebugTextMode::DEBUG_TEXT_ZOMBIE_SPAWN:
    aText = GetZombieSpawnDebugText();
    break;

  case DebugTextMode::DEBUG_TEXT_MUSIC:
    aText = GetMusicDebugText();
    break;

  case DebugTextMode::DEBUG_TEXT_MEMORY:
    aText = GetMemoryDebugText();
    break;

  case DebugTextMode::DEBUG_TEXT_COLLISION:
    aText = "COLLISION DEBUG\n";
    break;

  case DebugTextMode::DEBUG_TEXT_GRID:
    aText = "GRID DEBUG\n";
    break;

  default:
    TOD_ASSERT(false);
    break;
  }

  if (aText.empty()) {
    return;
  }

  g->SetFont(mDebugFont.get());
  g->SetColor(Color::BLACK);
  g->DrawStringWordWrapped(aText, 10, 89);
  g->DrawStringWordWrapped(aText, 11, 91);
  g->DrawStringWordWrapped(aText, 9, 90);
  g->DrawStringWordWrapped(aText, 11, 90);
  g->SetColor(Color(255, 255, 255));
  g->DrawStringWordWrapped(aText, 10, 90);
}

void BoardDebug::DrawDebugObjectRects(Graphics *g) {
  if (!CanShowDebugOverlay(mDebugTextMode)) {
    return;
  }

  if (mDebugTextMode == DebugTextMode::DEBUG_TEXT_COLLISION) {
    {
      for (Plant *aPlant : mBoard.Plants()) {
        Rect const aRect = aPlant->GetPlantRect();
        g->SetColor(Color(0, 255, 0));
        g->DrawRect(aRect);

        Rect const aAttackRect = aPlant->GetPlantAttackRect(PlantWeapon::WEAPON_PRIMARY);
        if (aAttackRect.mWidth < BOARD_WIDTH) {
          g->SetColor(Color(255, 0, 0));
          g->DrawRect(aAttackRect);
        }

        Rect const aSecondaryRect = aPlant->GetPlantAttackRect(PlantWeapon::WEAPON_SECONDARY);
        if (aSecondaryRect.mWidth < BOARD_WIDTH) {
          g->SetColor(Color(255, 0, 128));
          g->DrawRect(aSecondaryRect);
        }
      }
    }
    {
      for (Zombie *aZombie : mBoard.Zombies()) {
        if (!aZombie->IsDeadOrDying()) {
          Rect const aRect = aZombie->GetZombieRect();
          g->SetColor(Color(0, 255, 0));
          g->DrawRect(aRect);

          Rect const aAttackRect = aZombie->GetZombieAttackRect();
          g->SetColor(Color(255, 0, 0));
          g->DrawRect(aAttackRect);
        }
      }
    }
    {
      for (LawnMower const *aLawnMower : mBoard.LawnMowers()) {
        Rect const aAttackRect = aLawnMower->GetLawnMowerAttackRect();
        g->SetColor(Color(255, 0, 0));
        g->DrawRect(aAttackRect);
      }
    }
    {
      for (Projectile const *aProjectile : mBoard.Projectiles()) {
        if (aProjectile->Is<Projectiles::Cob>()) {
          g->SetColor(Color(255, 0, 0));
          Rect const aDamageRect = aProjectile->GetProjectileRect();
          g->DrawRect(aDamageRect);
        }
      }
    }
    return;
  }
  if (mDebugTextMode != DebugTextMode::DEBUG_TEXT_GRID) {
    return;
  }

  auto const aGetX = [&](int gx) { return (gx < MAX_GRID_SIZE_X) ? mBoard.mGrid.GridToPixelX(gx, 0) : (gx * 80 + LAWN_XMIN); };

  auto const aGetY = [&](int gx, int gy) {
    if (gx < MAX_GRID_SIZE_X && gy < MAX_GRID_SIZE_Y) {
      return mBoard.mGrid.GridToPixelY(gx, gy);
    }

    int aSlopeOffset = 0;
    if (mBoard.mScenery.StageHasRoof()) {
      int const aCheckX = std::min(gx, MAX_GRID_SIZE_X - 1);
      if (aCheckX < 5) {
        aSlopeOffset = (5 - aCheckX) * 20;
      }
    }

    int const aYStep = (mBoard.mScenery.StageHasPool() || mBoard.mScenery.StageHasRoof()) ? 85 : 100;
    int const aYBase = mBoard.mScenery.StageHasRoof() ? (LAWN_YMIN - 10) : LAWN_YMIN;
    return gy * aYStep + aSlopeOffset + aYBase;
  };

  int const aNumRows = mBoard.mScenery.StageHas6Rows() ? 6 : 5;

  g->SetColor(Color(255, 0, 0));
  for (int j = 0; j <= aNumRows; j++) {
    for (int i = 0; i < MAX_GRID_SIZE_X; i++) {
      g->DrawLine(aGetX(i), aGetY(i, j), aGetX(i + 1), aGetY(i + 1, j));
    }
  }

  g->SetColor(Color(0, 255, 0));
  for (int i = 0; i <= MAX_GRID_SIZE_X; i++) {
    g->DrawLine(aGetX(i), aGetY(i, 0), aGetX(i), aGetY(i, aNumRows));
  }
}

void BoardDebug::DrawSelectedObjectRects(Graphics *g) const {
#if LAWN_DEBUG_TOOLS
  if (!HasLawnGrid() || !mBoard.mApp->mDebuggerEnabled || mBoard.mApp->mGameScene != GameScenes::SCENE_PLAYING) {
    return;
  }
  if (mDebugSelectedZombie && !mDebugSelectedZombie->IsDeadOrDying()) {
    Rect const aRect = mDebugSelectedZombie->GetZombieRect();
    g->SetColor(Color(0, 255, 0));
    g->DrawRect(aRect);

    Rect const aAttackRect = mDebugSelectedZombie->GetZombieAttackRect();
    g->SetColor(Color(255, 0, 0));
    g->DrawRect(aAttackRect);
  }
  if (mDebugSelectedPlant && !mDebugSelectedPlant->mDead) {
    Rect const aPlantRect = mDebugSelectedPlant->GetPlantRect();
    g->SetColor(Color(0, 255, 255));
    g->DrawRect(aPlantRect);

    Rect const aAttackRect = mDebugSelectedPlant->GetPlantAttackRect(PlantWeapon::WEAPON_PRIMARY);
    g->SetColor(Color(255, 128, 0));
    g->DrawRect(aAttackRect);
  }
#endif
}

void BoardDebug::UpdateFPSStats() {
  if ((mBoard.mDrawCount != 0) && mBoard.mCutScene->mPreloaded) {
    uint64_t const aTickCount = GetTicks();
    if (aTickCount < mIntervalDrawTime) {
      ResetFPSStats();
      return;
    }
    int const aIntervalDraws = mBoard.mDrawCount - mIntervalDrawCountStart;
    uint64_t const aInterval = aTickCount - mIntervalDrawTime;
    if (aInterval > 10000) {
      float const aIntervalFPS = aIntervalDraws * 1000.0f / static_cast<float>(aInterval);
      mMinFPS = std::min(mMinFPS, aIntervalFPS);
      mIntervalDrawCountStart = mBoard.mDrawCount;
      mIntervalDrawTime = aTickCount;
    }
  } else {
    ResetFPSStats();
  }
}

#if LAWN_DEBUG_TOOLS
void BoardDebug::SelectDebugZombie(int x, int y) {
  if (!CanUseGameplayCheats()) {
    return;
  }

  uint32_t aBestScore = 0;
  for (Zombie *aZombie : mBoard.Zombies()) {
    if (aZombie->IsDeadOrDying() || !GetCircleRectOverlap(x, y - 20, 45, aZombie->GetZombieRect())) {
      continue;
    }

    float const dx = aZombie->mX - x;
    float const dy = aZombie->mY - y;
    float const aDistSq = dx * dx + dy * dy;

    uint32_t const aCurrentScore = aZombie->mRenderOrder * 100000 - static_cast<int>(aDistSq);
    if (mDebugSelectedZombie == nullptr || aCurrentScore >= aBestScore) {
      aBestScore = aCurrentScore;
      mDebugSelectedZombie = aZombie;
    }
  }
}
#endif

void BoardDebug::HurryNextSurvivalStage() {
  mBoard.mCompletion.mNextSurvivalStageCounter = 2;
  for (int &anIceTimer : mBoard.mIce.mIceTimer) {
    anIceTimer = std::min(anIceTimer, 2);
  }
}

void BoardDebug::SetMustacheMode(bool theEnableMustache) {
  mBoard.mApp->PlayFoley(FoleyType::FOLEY_POLEVAULT);
  mMustacheMode = theEnableMustache;
  mBoard.mApp->mMustacheMode = theEnableMustache;
  if (theEnableMustache) {
    mBoard.mApp->mAchievements->GiveAchievement(AchievementID::ACHIEVEMENT_MUSTACHE_MODE);
  }
  for (Zombie *aZombie : mBoard.Zombies()) {
    aZombie->EnableMustache(theEnableMustache);
  }
}

void BoardDebug::SetFutureMode(bool theEnableFuture) {
  mBoard.mApp->PlaySample(Sexy::SOUND_BOING);
  mFutureMode = theEnableFuture;
  mBoard.mApp->mFutureMode = theEnableFuture;

  for (Zombie *aZombie : mBoard.Zombies()) {
    aZombie->EnableFuture(theEnableFuture);
  }
}

void BoardDebug::SetPinataMode(bool theEnablePinata) {
  mBoard.mApp->PlayFoley(FoleyType::FOLEY_JUICY);
  mPinataMode = theEnablePinata;
  mBoard.mApp->mPinataMode = theEnablePinata;
}

void BoardDebug::SetDanceMode(bool theEnableDance) {
  mBoard.mApp->PlayFoley(FoleyType::FOLEY_DANCER);
  mDanceMode = theEnableDance;
  mBoard.mApp->mDanceMode = theEnableDance;

  for (Zombie *aZombie : mBoard.Zombies()) {
    if (!aZombie->mDead) {
      aZombie->EnableDance(theEnableDance);
    }
  }
}

void BoardDebug::SetSuperMowerMode(bool theEnableSuperMower) {
  mBoard.mApp->PlayFoley(FoleyType::FOLEY_ZAMBONI);
  mSuperMowerMode = theEnableSuperMower;
  mBoard.mApp->mSuperMowerMode = theEnableSuperMower;

  for (LawnMower const *aLawnMower : mBoard.LawnMowers()) {
    aLawnMower->EnableSuperMower(theEnableSuperMower);
  }
}

void BoardDebug::SetDaisyMode(bool theEnableDaisy) {
  mBoard.mApp->PlaySample(SOUND_LOADINGBAR_FLOWER);
  mDaisyMode = theEnableDaisy;
  mBoard.mApp->mDaisyMode = theEnableDaisy;
}

void BoardDebug::SetSukhbirMode(bool theEnableSukhbir) {
  mBoard.mApp->PlaySample(Sexy::SOUND_SUKHBIR);
  mSukhbirMode = theEnableSukhbir;
  mBoard.mApp->mSukhbirMode = theEnableSukhbir;
}

void BoardDebug::DoTypingCheck(KeyCode theKey) {
  if (!CanUseGameplayCheats() && !(CanUseBoardCheats() && mBoard.mApp->IsFinalBossLevel())) {
    return;
  }

  if (mBoard.mApp->mKonamiCheck->Check(theKey)) {
    mBoard.mApp->PlayFoley(FoleyType::FOLEY_DROP);
    return;
  }
  if (mBoard.mApp->mMustacheCheck->Check(theKey) || mBoard.mApp->mMoustacheCheck->Check(theKey)) {
    SetMustacheMode(!mMustacheMode);
    return;
  }
  if (mBoard.mApp->mSuperMowerCheck->Check(theKey) || mBoard.mApp->mSuperMowerCheck2->Check(theKey)) {
    SetSuperMowerMode(!mSuperMowerMode);
    return;
  }
  if (mBoard.mApp->mFutureCheck->Check(theKey)) {
    SetFutureMode(!mFutureMode);
    return;
  }
  if (mBoard.mApp->mPinataCheck->Check(theKey)) {
    if (mBoard.mApp->CanDoPinataMode()) {
      SetPinataMode(!mPinataMode);
      return;
    }
    if (mBoard.mApp->mGameScene == GameScenes::SCENE_PLAYING) {
      mBoard.mTutorial.DisplayAdvice("[CANT_USE_CODE]", MessageStyle::MESSAGE_STYLE_BIG_MIDDLE_FAST, AdviceType::ADVICE_NONE);
    }
    mBoard.mApp->PlaySample(Sexy::SOUND_BUZZER);
    return;
  }
  if (mBoard.mApp->mDanceCheck->Check(theKey)) {
    if (mBoard.mApp->CanDoDanceMode()) {
      SetDanceMode(!mDanceMode);
      return;
    }
    if (mBoard.mApp->mGameScene == GameScenes::SCENE_PLAYING) {
      mBoard.mTutorial.DisplayAdvice("[CANT_USE_CODE]", MessageStyle::MESSAGE_STYLE_BIG_MIDDLE_FAST, AdviceType::ADVICE_NONE);
    }
    mBoard.mApp->PlaySample(Sexy::SOUND_BUZZER);
    return;
  }
  if (mBoard.mApp->mDaisyCheck->Check(theKey)) {
    if (mBoard.mApp->CanDoDaisyMode()) {
      SetDaisyMode(!mDaisyMode);
      return;
    }
    if (mBoard.mApp->mGameScene == GameScenes::SCENE_PLAYING) {
      mBoard.mTutorial.DisplayAdvice("[CANT_USE_CODE]", MessageStyle::MESSAGE_STYLE_BIG_MIDDLE_FAST, AdviceType::ADVICE_NONE);
    }
    mBoard.mApp->PlaySample(Sexy::SOUND_BUZZER);
    return;
  }
  if (mBoard.mApp->mSukhbirCheck->Check(theKey)) {
    SetSukhbirMode(!mSukhbirMode);
    return;
  }
}

bool BoardDebug::HasLawnGrid() const {
  if (mBoard.mApp->HasTrait(GameModeTraits::GARDEN | GameModeTraits::SCRIPTED_CUTSCENE) ||
      mBoard.mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_ZOMBIQUARIUM) {
    return false;
  }

  switch (mBoard.mScenery.mBackground) {
  case BackgroundType::BACKGROUND_1_DAY:
  case BackgroundType::BACKGROUND_2_NIGHT:
  case BackgroundType::BACKGROUND_3_POOL:
  case BackgroundType::BACKGROUND_4_FOG:
  case BackgroundType::BACKGROUND_5_ROOF:
  case BackgroundType::BACKGROUND_6_BOSS:
    return true;
  default:
    return false;
  }
}

bool BoardDebug::CanShowDebugOverlay(DebugTextMode theMode) const {
  switch (theMode) {
  case DebugTextMode::DEBUG_TEXT_GRID:
  case DebugTextMode::DEBUG_TEXT_COLLISION:
    return HasLawnGrid() && mBoard.mApp->mGameScene == GameScenes::SCENE_PLAYING;
  case DebugTextMode::DEBUG_TEXT_ZOMBIE_SPAWN:
    return CanUseWaveCheats() || (HasLawnGrid() && mBoard.mApp->IsFinalBossLevel() &&
                                  mBoard.mApp->mGameScene == GameScenes::SCENE_PLAYING);
  default:
    return true;
  }
}

bool BoardDebug::CanUseBoardCheats() const {
  return mBoard.mApp->mBoard == &mBoard && mBoard.mApp->mGameScene == GameScenes::SCENE_PLAYING &&
         !mBoard.mApp->HasTrait(GameModeTraits::SCRIPTED_CUTSCENE) && !mBoard.mCompletion.HasLevelAwardDropped() &&
         mBoard.mApp->mCrazyDaveState == CrazyDaveState::CRAZY_DAVE_OFF;
}

bool BoardDebug::CanUseGameplayCheats() const {
  if (!CanUseBoardCheats() || !HasLawnGrid()) {
    return false;
  }

  switch (mBoard.mApp->GetLevelDefinition().mMinigame) {
  case MinigameType::BEGHOULED:
  case MinigameType::I_ZOMBIE:
  case MinigameType::SCARY_POTTER:
  case MinigameType::WHACK_A_ZOMBIE:
  case MinigameType::SLOT_MACHINE:
  case MinigameType::SQUIRREL:
  case MinigameType::WALLNUT_BOWLING:
  case MinigameType::ART_CHALLENGE:
  case MinigameType::FINAL_BOSS:
    return false;
  default:
    return true;
  }
}

bool BoardDebug::CanUseWaveCheats() const {
  return CanUseGameplayCheats() && mBoard.mScenery.StageHasZombieWalkInFromRight() &&
         mBoard.mWaves.mNumWaves > 0 &&
         (mBoard.mApp->mGameMode != GameMode::GAMEMODE_CHALLENGE_LAST_STAND ||
          mBoard.mChallenge->mChallengeState == ChallengeState::STATECHALLENGE_LAST_STAND_ONSLAUGHT);
}

bool BoardDebug::CanSpawnZombieForCheat(ZombieType theType) const {
  if (!theType || !CanUseGameplayCheats() || !mBoard.mScenery.StageHasZombieWalkInFromRight() ||
      theType == ZombieType::Of<Zombies::Boss>() || theType == ZombieType::Of<Zombies::BackupDancer>()) {
    return false;
  }

  if (BoardWaves::IsZombieTypePoolOnly(theType) && !mBoard.mScenery.StageHasPool()) {
    return false;
  }

  return !Zombie::HasTrait(theType, ZombieTraits::ZOMBOTANY) || mBoard.mApp->HasTrait(GameModeTraits::ZOMBOTANY);
}

void BoardDebug::SpawnZombieForCheat(ZombieType theType) {
  if (!CanSpawnZombieForCheat(theType)) {
    return;
  }

  if (std::ranges::any_of(std::views::iota(0, MAX_GRID_SIZE_Y), [&](int theRow) {
        return mBoard.mWaves.RowCanHaveZombieType(theRow, theType);
      })) {
    mBoard.mWaves.AddZombie(theType, Zombie::ZOMBIE_WAVE_DEBUG);
  }
}

bool BoardDebug::IsEasyPlantingEnabled() const {
  return mBoard.mApp->mEasyPlantingCheat && CanUseGameplayCheats();
}

void BoardDebug::HandleCheatKey(SexyChar theChar) {
  if (!mBoard.mApp->mDebugKeysEnabled || !CanUseBoardCheats() || mBoard.mPaused || mBoard.mApp->GetDialogCount() != 0 ||
      mBoard.mApp->mPlayerInfo == nullptr) {
    return;
  }

  TodTraceAndLog("[LawnProject] - Board cheat key '{:c}'", theChar);

  if (GeneralCheatKey(theChar)) {
    return;
  }

  switch (mBoard.mApp->mGameMode) {
  case GameMode::GAMEMODE_CHALLENGE_ZEN_GARDEN:
    if (mBoard.mChallenge->mChallengeState != ChallengeState::STATECHALLENGE_ZEN_FADING) {
      ZenGardenCheatKey(theChar);
    }
    return;
  case GameMode::GAMEMODE_TREE_OF_WISDOM:
    TreeOfWisdomCheatKey(theChar);
    return;
  default:
    break;
  }

  if ((theChar == '!' || theChar == '+') && (mBoard.mApp->IsScaryPotterLevel() || mBoard.mApp->IsIZombieLevel())) {
    CheatCompleteStage(theChar == '+');
    return;
  }

  if (mBoard.mApp->IsFinalBossLevel()) {
    BossCheatKey(theChar);
  } else if (CanUseGameplayCheats() && !AddZombieCheatKey(theChar)) {
    PlayingCheatKey(theChar);
  }
}

void BoardDebug::ZenGardenCheatKey(SexyChar theChar) {
  const ZenGarden *aZenGarden = mBoard.mApp->mZenGarden.get();
  switch (theChar) {
  case 'm':
    if (!aZenGarden->IsZenGardenFull(true)) {
      PottedPlant aPottedPlant;
      aPottedPlant.InitializePottedPlant(SeedType::Of<Plants::Marigold>());
      aPottedPlant.mDrawVariation = static_cast<DrawVariation>(RandRangeInt(
          static_cast<int>(DrawVariation::VARIATION_MARIGOLD_WHITE), static_cast<int>(DrawVariation::VARIATION_MARIGOLD_LIGHT_GREEN)));
      aZenGarden->AddPottedPlant(&aPottedPlant);
    }
    return;

  case '+':
    if (!aZenGarden->IsZenGardenFull(true)) {
      PottedPlant aPottedPlant;
      aPottedPlant.InitializePottedPlant(ZenGarden::PickRandomSeedType());
      aZenGarden->AddPottedPlant(&aPottedPlant);
    }
    return;

  case 'a':
    if (!aZenGarden->IsZenGardenFull(true)) {
      PottedPlant aPottedPlant;
      aPottedPlant.InitializePottedPlant(ZenGarden::PickRandomSeedType());
      aPottedPlant.mPlantAge = PottedPlantAge::PLANTAGE_FULL;
      aZenGarden->AddPottedPlant(&aPottedPlant);
    }
    return;

  case 'f':
    CheatFeedNextPottedPlant();
    return;

  case 'r':
    for (Plant const *aPlant : mBoard.Plants()) {
      if (aPlant->mPottedPlantIndex < 0) {
        continue;
      }

      if (PottedPlant *aPottedPlant = aZenGarden->PottedPlantFromIndex(aPlant->mPottedPlantIndex)) {
        ZenGarden::ResetPlantTimers(aPottedPlant);
      }
    }
    return;

  case 's':
    if (aZenGarden->GetStinky() == nullptr) {
      return;
    }
    if (aZenGarden->IsStinkySleeping()) {
      aZenGarden->WakeStinky();
    } else {
      aZenGarden->ResetStinkyTimers();
    }
    return;

  case 'c': {
    int &aChocolate = mBoard.mApp->mPlayerInfo->mPurchases[static_cast<int>(StoreItem::STORE_ITEM_CHOCOLATE)];
    aChocolate = aChocolate < PURCHASE_COUNT_OFFSET ? PURCHASE_COUNT_OFFSET + 1 : aChocolate + 1;
    return;
  }

  case ']':
    if (PottedPlant *aPottedPlant = aZenGarden->GetPottedPlantInWheelbarrow()) {
      aPottedPlant->mSeedType = SeedType::FromIndex(aPottedPlant->mSeedType.GetIndex() + 1);
      if (aPottedPlant->mSeedType == SeedType::Of<Plants::GatlingPea>()) {
        aPottedPlant->mSeedType = SeedType::Of<Plants::Peashooter>();
      }
      if (aPottedPlant->mSeedType == SeedType::Of<Plants::FlowerPot>()) {
        aPottedPlant->mSeedType = SeedType::Of<Plants::KernelPult>();
      }
    }
    return;

  default:
    break;
  }
}

// Gives the player at least one of the item.
void BoardDebug::CheatEnsureOwned(StoreItem theStoreItem) const {
  int &aPurchases = mBoard.mApp->mPlayerInfo->mPurchases[static_cast<int>(theStoreItem)];
  if (aPurchases <= PURCHASE_COUNT_OFFSET) {
    aPurchases = PURCHASE_COUNT_OFFSET + 1;
  }
}

// Gives the first potted plant that needs something what it needs.
void BoardDebug::CheatFeedNextPottedPlant() {
  const ZenGarden *aZenGarden = mBoard.mApp->mZenGarden.get();
  for (Plant *aPlant : mBoard.Plants()) {
    if (mBoard.mGrid.GetZenToolAt(aPlant->mPlantCol, aPlant->mRow) != nullptr || aPlant->mPottedPlantIndex < 0) {
      continue;
    }

    PottedPlant *aPottedPlant = aZenGarden->PottedPlantFromIndex(aPlant->mPottedPlantIndex);
    if (aPottedPlant == nullptr) {
      continue;
    }

    CursorType aTool = CursorType::CURSOR_TYPE_NORMAL;
    switch (ZenGarden::GetPlantsNeed(aPottedPlant)) {
    case PottedPlantNeed::PLANTNEED_WATER:
      aTool = CursorType::CURSOR_TYPE_WATERING_CAN;
      break;
    case PottedPlantNeed::PLANTNEED_FERTILIZER:
      aTool = CursorType::CURSOR_TYPE_FERTILIZER;
      CheatEnsureOwned(StoreItem::STORE_ITEM_FERTILIZER);
      break;
    case PottedPlantNeed::PLANTNEED_BUGSPRAY:
      aTool = CursorType::CURSOR_TYPE_BUG_SPRAY;
      CheatEnsureOwned(StoreItem::STORE_ITEM_BUG_SPRAY);
      break;
    case PottedPlantNeed::PLANTNEED_PHONOGRAPH:
      aTool = CursorType::CURSOR_TYPE_PHONOGRAPH;
      break;
    default:
      continue;
    }

    aPlant->mHighlighted = true;
    aZenGarden->MouseDownWithFeedingTool(aPlant->mX, aPlant->mY, aTool);
    return;
  }
}

void BoardDebug::TreeOfWisdomCheatKey(SexyChar theChar) {
  // The tree's height before it grows, for each of the keys 0 to 8
  static constexpr std::array<int, 9> TREE_HEIGHTS = {0, 9, 19, 29, 39, 49, 98, 498, 998};

  if (theChar == 'f') {
    CheatEnsureOwned(StoreItem::STORE_ITEM_TREE_FOOD);
    mBoard.mChallenge->mTreeOfWisdom.Fertilize();
  } else if (theChar == 'g') {
    mBoard.mChallenge->mTreeOfWisdom.Grow();
  } else if (theChar == 'b') {
    mBoard.mChallenge->mChallengeStateCounter = 1;
  } else if (theChar >= '0' && theChar <= '8') {
    int const aTreeIdx = mBoard.mApp->GetCurrentChallengeIndex();
    if (aTreeIdx >= 0 && aTreeIdx < static_cast<int>(GameMode::NUM_GAME_MODES)) {
      mBoard.mApp->mPlayerInfo->mChallengeRecords[aTreeIdx] = TREE_HEIGHTS[theChar - '0'];
      mBoard.mChallenge->mTreeOfWisdom.Grow();
    }
  }
}

bool BoardDebug::GeneralCheatKey(SexyChar theChar) {
  switch (theChar) {
  case '<':
    if (mBoard.CanInteractWithBoardButtons()) {
      mBoard.mApp->DoNewOptions(false);
    }
    return true;

  case 'l':
    if (HasLawnGrid()) {
      mBoard.mApp->DoCheatDialog();
    }
    return true;

  case '7':
    if (mBoard.mApp->mGameMode != GameMode::GAMEMODE_TREE_OF_WISDOM) {
      LawnApp::ToggleSlowMo();
      return true;
    }
    return false;

  case '6':
    if (mBoard.mApp->mGameMode != GameMode::GAMEMODE_TREE_OF_WISDOM) {
      LawnApp::ToggleFastMo();
      return true;
    }
    return false;

  case '$':
    mBoard.mApp->mPlayerInfo->AddCoins(100);
    mBoard.mApp->PlaySample(SOUND_BUTTONCLICK);
    mBoard.mBank.ShowCoinBank();
    return true;

  case 'z':
    do {
      mDebugTextMode = static_cast<DebugTextMode>((static_cast<int>(mDebugTextMode) + 1) %
                                                  static_cast<int>(DebugTextMode::DEBUG_TEXT_MAX));
    } while (!CanShowDebugOverlay(mDebugTextMode));
    return true;

  default:
    return false;
  }
}

// Wins the current stage, or the whole level when it has no more stages or theSkipSurvivalStages is set.
void BoardDebug::CheatCompleteStage(bool theSkipSurvivalStages) {
  mBoard.mApp->mBoardResult = BoardResult::BOARDRESULT_CHEAT;
  if (mBoard.mCompletion.IsLastStandStageWithRepick() ||
      (mBoard.mApp->IsScaryPotterLevel() && !mBoard.mCompletion.IsFinalScaryPotterStage()) ||
      LawnApp::IsEndlessIZombie(mBoard.mApp->mGameMode)) {
    if (mBoard.mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_LAST_STAND) {
      mBoard.mWaves.mCurrentWave = mBoard.mWaves.mNumWaves;
    }
    mBoard.RemoveAllZombies();
    mBoard.mCompletion.FadeOutLevel();
    return;
  }

  if (mBoard.mApp->IsSurvivalMode()) {
    if (!theSkipSurvivalStages || LawnApp::IsSurvivalEndless(mBoard.mApp->mGameMode)) {
      mBoard.mWaves.mCurrentWave = mBoard.mWaves.mNumWaves;
      mBoard.RemoveAllZombies();
      mBoard.mCompletion.FadeOutLevel();
      return;
    }

    mBoard.mChallenge->mSurvivalStage = 5;
  }

  mBoard.RemoveAllZombies();
  mBoard.mCompletion.FadeOutLevel();
  mBoard.mCompletion.mBoardFadeOutCounter = 200;
}

void BoardDebug::BossCheatKey(SexyChar theChar) {
  Zombies::Boss *aBossZombie = mBoard.GetBossZombie();
  if (aBossZombie == nullptr || aBossZombie->IsDeadOrDying()) {
    return;
  }

  switch (theChar) {
  case 'b':
    aBossZombie->mBungeeCounter = 0;
    return;
  case 'u':
    aBossZombie->mSummonCounter = 0;
    return;
  case 's':
    aBossZombie->mStompCounter = 0;
    return;
  case 'r':
    aBossZombie->StartRVAttack();
    return;
  case 'h':
    aBossZombie->mHeadCounter = 0;
    return;
  case 'd':
    aBossZombie->TakeDamage(10000, 0U);
    return;
  default:
    return;
  }
}

// @return True if the key is one that adds a zombie
bool BoardDebug::AddZombieCheatKey(SexyChar theChar) {
  const ZombieCheatKey *aCheat = nullptr;
  if (mBoard.mApp->HasTrait(GameModeTraits::ZOMBOTANY)) {
    aCheat = FindZombieCheatKey(ZOMBOTANY_CHEAT_KEYS, theChar);
  }
  if (aCheat == nullptr) {
    aCheat = FindZombieCheatKey(ZOMBIE_CHEAT_KEYS, theChar);
  }
  if (aCheat == nullptr) {
    return false;
  }

  SpawnZombieForCheat(aCheat->mZombieType);
  return true;
}

void BoardDebug::PlayingCheatKey(SexyChar theChar) {
  switch (theChar) {
  case '#':
    if (mBoard.mApp->IsSurvivalMode()) {
      mBoard.mWaves.mCurrentWave = mBoard.mWaves.mNumWaves;
      mBoard.mChallenge->mSurvivalStage += 5;
      mBoard.RemoveAllZombies();
      mBoard.mCompletion.FadeOutLevel();
    }
    break;

  case '!':
    CheatCompleteStage(false);
    break;

  case '+':
    CheatCompleteStage(true);
    break;

  case '8':
    mBoard.mApp->mEasyPlantingCheat = !mBoard.mApp->mEasyPlantingCheat;
    break;

  case 'q':
    CheatPrepareLevel();
    break;

  case 'O':
    mBoard.mApp->mEasyPlantingCheat = true;
    for (int y = 0; y < MAX_GRID_SIZE_Y; y++) {
      for (int x = 0; x < 3; x++) {
        CheatPlantIfPossible(x, y, SeedType::Of<Plants::FlowerPot>());
      }
    }
    break;

  case '?':
  case '/':
    if (CanUseWaveCheats()) {
      HurryNextWave();
    }
    break;

  case '1':
    if (Plant *aPlant = mBoard.mGrid.GetTopPlantAt(0, 0, PlantPriority::TOPPLANT_ANY)) {
      aPlant->Die();
      mBoard.mChallenge->GetMinigame().ZombieAtePlant(nullptr, aPlant);
    }
    break;

  case 'B':
    if (mBoard.mScenery.StageHasFog()) {
      mBoard.mFog.mFogBlownCountDown = 2200;
    }
    break;

  case 't':
    if (CanSpawnZombieForCheat(ZombieType::Of<Zombies::Bobsled>())) {
      CheatAddBobsled();
    }
    break;

  case 'r':
    if (mBoard.mScenery.StageHasGraveStones() && mBoard.mGrid.GetGraveStoneCount() > 0) {
      mBoard.mWaves.SpawnZombiesFromGraves();
    }
    break;

  case '0':
    mBoard.mBank.AddSunMoney(100);
    mBoard.mApp->PlaySample(SOUND_BUTTONCLICK);
    break;

  case '9':
    mBoard.mBank.AddSunMoney(999999);
    mBoard.mApp->PlaySample(SOUND_BUTTONCLICK);
    break;

  case '-':
    mBoard.mBank.mSunMoney = std::max(mBoard.mBank.mSunMoney - 100, 0);
    break;

  case 'M':
    mBoard.mApp->mMusic->mBurstOverride =
        static_cast<MusicBurstType>(static_cast<int>(MusicBurstType::MUSIC_BURST_REPLACE) -
                                    static_cast<int>(mBoard.mApp->mMusic->mBurstOverride != MusicBurstType::MUSIC_BURST_ADDON));
    break;

  case '\3':
    if (mBoard.mApp->mCtrlDown && mBoard.mApp->mTodCheatKeys) {
      TodCrash();
    }
    break;

  default:
    break;
  }
}

void BoardDebug::HurryNextWave() {
  if (mBoard.mWaves.mHugeWaveCountDown > 0) {
    mBoard.mWaves.mHugeWaveCountDown = 1;
  } else {
    mBoard.mWaves.mZombieCountDown = 6;
  }
}

void BoardDebug::CheatPlantIfPossible(int theGridX, int theGridY, SeedType theSeedType) {
  if (mBoard.mGrid.CanPlantAt(theGridX, theGridY, theSeedType) == PlantingReason::PLANTING_OK) {
    mBoard.AddPlant(theGridX, theGridY, theSeedType, SeedType());
  }
}

// Sets up a strong lawn and starts the action.
void BoardDebug::CheatPrepareLevel() {
  mBoard.mApp->mEasyPlantingCheat = true;
  if (LawnApp::IsSurvivalEndless(mBoard.mApp->mGameMode)) {
    CheatPlantEndlessDefense();
    return;
  }

  for (int y = 0; y < MAX_GRID_SIZE_Y; ++y) {
    for (int x = 0; x < MAX_GRID_SIZE_X; ++x) {
      if (mBoard.mScenery.StageHasRoof()) {
        CheatPlantIfPossible(x, y, SeedType::Of<Plants::FlowerPot>());
      }
      CheatPlantIfPossible(x, y, SeedType::Of<Plants::LilyPad>());
      CheatPlantIfPossible(x, y, SeedType::Of<Plants::WinterMelon>());
    }
  }

  if (CanUseWaveCheats()) {
    int aWavesRemaining = std::min(mBoard.mWaves.mNumWaves - mBoard.mWaves.mCurrentWave, 20);
    while (aWavesRemaining > 0) {
      mBoard.mWaves.SpawnZombieWave();
      aWavesRemaining--;
    }
  }
}

void BoardDebug::CheatPlantEndlessDefense() {
  for (int y = 0; y < MAX_GRID_SIZE_Y; y++) {
    for (int x = 0; x < MAX_GRID_SIZE_X; x++) {
      CheatPlantIfPossible(x, y, SeedType::Of<Plants::LilyPad>());
      if ((mBoard.mGrid.CanPlantAt(x, y, SeedType::Of<Plants::Pumpkin>()) == PlantingReason::PLANTING_OK) && (x <= 6 || mBoard.mGrid.IsPoolSquare(x, y))) {
        mBoard.AddPlant(x, y, SeedType::Of<Plants::Pumpkin>(), SeedType());
      }

      if (mBoard.mGrid.CanPlantAt(x, y, SeedType::Of<Plants::GatlingPea>()) != PlantingReason::PLANTING_OK) {
        continue;
      }

      if (x < 5) {
        mBoard.AddPlant(x, y, SeedType::Of<Plants::GatlingPea>(), SeedType());
      } else if (x == 5) {
        mBoard.AddPlant(x, y, SeedType::Of<Plants::Torchwood>(), SeedType());
      } else if (x == 6) {
        mBoard.AddPlant(x, y, SeedType::Of<Plants::SplitPea>(), SeedType());
      } else if (y == 2 || y == 3) {
        mBoard.AddPlant(x, y, SeedType::Of<Plants::GloomShroom>(), SeedType());
        CheatPlantIfPossible(x, y, SeedType::Of<Plants::CoffeeBean>());
      }
    }
  }
}

// Adds a bobsled team, icing a row for it if none is.
void BoardDebug::CheatAddBobsled() {
  const auto aBobsled = ZombieType::Of<Zombies::Bobsled>();
  if (mBoard.mWaves.CanAddBobSled()) {
    SpawnZombieForCheat(aBobsled);
    return;
  }

  // Icing a row only makes sense where a sled can actually spawn.
  const auto aRows = std::views::iota(0, MAX_GRID_SIZE_Y);
  const auto aRow = std::ranges::find_if(aRows, [&](int theRow) {
    return mBoard.mWaves.RowCanHaveZombieType(theRow, ZombieType::Of<Zombies::Zamboni>());
  });
  if (aRow != aRows.end()) {
    mBoard.mIce.mIceTimer[*aRow] = 3000;
    mBoard.mIce.mIceMinX[*aRow] = mBoard.mScenery.StageHasRoof() ? 500 : 400;
    SpawnZombieForCheat(aBobsled);
  }
}

void BoardDebug::Sync(SaveContext &theContext) {
  SYNC(mDebugTextMode);
  SYNC(mMustacheMode);
  SYNC(mSuperMowerMode);
  SYNC(mFutureMode);
  SYNC(mPinataMode);
  SYNC(mDanceMode);
  SYNC(mDaisyMode);
  SYNC(mSukhbirMode);
  SYNC(mStartDrawTime);
  SYNC(mIntervalDrawTime);
  SYNC(mIntervalDrawCountStart);
  SYNC(mMinFPS);
}
