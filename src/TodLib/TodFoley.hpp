#pragma once

#include <array>
#include <span>

#include "SexyAppFramework/EnumUtils.hpp"
#include "SexyAppFramework/SoundInstance.hpp"

inline constexpr int MAX_FOLEY_TYPES = 110;
inline constexpr int MAX_FOLEY_INSTANCES = 8;

enum class FoleyFlags : int {
  FOLEYFLAGS_LOOP,
  FOLEYFLAGS_ONE_AT_A_TIME,
  FOLEYFLAGS_MUTE_ON_PAUSE,
  FOLEYFLAGS_USES_MUSIC_VOLUME,
  FOLEYFLAGS_DONT_REPEAT,
};

enum class FoleyType : int {
  FOLEY_SUN,
  FOLEY_SPLAT,
  FOLEY_LAWNMOWER,
  FOLEY_THROW,
  FOLEY_SPAWN_SUN,
  FOLEY_CHOMP,
  FOLEY_CHOMP_SOFT,
  FOLEY_PLANT,
  FOLEY_USE_SHOVEL,
  FOLEY_DROP,
  FOLEY_BLEEP,
  FOLEY_GROAN,
  FOLEY_BRAINS,
  FOLEY_SUKHBIR,
  FOLEY_JACKINTHEBOX,
  FOLEY_ART_CHALLENGE,
  FOLEY_ZAMBONI,
  FOLEY_THUNDER,
  FOLEY_FROZEN,
  FOLEY_ZOMBIESPLASH,
  FOLEY_BOWLINGIMPACT,
  FOLEY_SQUISH,
  FOLEY_TIRE_POP,
  FOLEY_EXPLOSION,
  FOLEY_SLURP,
  FOLEY_LIMBS_POP,
  FOLEY_POGO_ZOMBIE,
  FOLEY_SNOW_PEA_SPARKLES,
  FOLEY_ZOMBIE_FALLING,
  FOLEY_PUFF,
  FOLEY_FUME,
  FOLEY_COIN,
  FOLEY_KERNEL_SPLAT,
  FOLEY_DIGGER,
  FOLEY_JACK_SURPRISE,
  FOLEY_VASE_BREAKING,
  FOLEY_POOL_CLEANER,
  FOLEY_BASKETBALL,
  FOLEY_IGNITE,
  FOLEY_FIREPEA,
  FOLEY_THUMP,
  FOLEY_SQUASH_HMM,
  FOLEY_MAGNETSHROOM,
  FOLEY_BUTTER,
  FOLEY_BUNGEE_SCREAM,
  FOLEY_BOSS_EXPLOSION_SMALL,
  FOLEY_SHIELD_HIT,
  FOLEY_SWING,
  FOLEY_BONK,
  FOLEY_RAIN,
  FOLEY_DOLPHIN_BEFORE_JUMPING,
  FOLEY_DOLPHIN_APPEARS,
  FOLEY_PLANT_WATER,
  FOLEY_ZOMBIE_ENTERING_WATER,
  FOLEY_GRAVEBUSTERCHOMP,
  FOLEY_CHERRYBOMB,
  FOLEY_JALAPENO_IGNITE,
  FOLEY_REVERSE_EXPLOSION,
  FOLEY_PLASTIC_HIT,
  FOLEY_WINMUSIC,
  FOLEY_BALLOONINFLATE,
  FOLEY_BIGCHOMP,
  FOLEY_MELONIMPACT,
  FOLEY_PLANTGROW,
  FOLEY_SHOOP,
  FOLEY_JUICY,
  FOLEY_NEWSPAPER_RARRGH,
  FOLEY_NEWSPAPER_RIP,
  FOLEY_FLOOP,
  FOLEY_COFFEE,
  FOLEY_LOW_GROAN,
  FOLEY_PRIZE,
  FOLEY_YUCK,
  FOLEY_UMBRELLA,
  FOLEY_GRASSSTEP,
  FOLEY_SHOVEL,
  FOLEY_COB_LAUNCH,
  FOLEY_WATERING,
  FOLEY_POLEVAULT,
  FOLEY_GRAVESTONE_RUMBLE,
  FOLEY_DIRT_RISE,
  FOLEY_FERTILIZER,
  FOLEY_PORTAL,
  FOLEY_WAKEUP,
  FOLEY_BUGSPRAY,
  FOLEY_SCREAM,
  FOLEY_PAPER,
  FOLEY_MONEYFALLS,
  FOLEY_IMP,
  FOLEY_HYDRAULIC_SHORT,
  FOLEY_HYDRAULIC,
  FOLEY_GARGANTUDEATH,
  FOLEY_CERAMIC,
  FOLEY_BOSS_BOULDER_ATTACK,
  FOLEY_CHIME,
  FOLEY_CRAZY_DAVE_SHORT,
  FOLEY_CRAZY_DAVE_LONG,
  FOLEY_CRAZY_DAVE_EXTRA_LONG,
  FOLEY_CRAZY_DAVE_CRAZY,
  FOLEY_PHONOGRAPH,
  FOLEY_DANCER,
  FOLEY_FINAL_FANFARE,
  FOLEY_CRAZY_DAVE_SCREAM,
  FOLEY_CRAZY_DAVE_SCREAM_2,
  NUM_FOLEY,
};

class FoleyParams {
public:
  FoleyType mFoleyType;
  float mPitchRange;
  std::array<int *, 10> mSfxID;
  unsigned int mFoleyFlags;
};

void TodFoleyInitialize(std::span<FoleyParams> theFoleyParams);
void TodFoleyDispose();
FoleyParams *LookupFoley(FoleyType theFoleyType);

extern std::span<FoleyParams> gFoleyParamArray;

extern Sexy::EnumArray<FoleyParams, FoleyType::NUM_FOLEY> gLawnFoleyParamArray;

class FoleyInstance {
public:
  Sexy::SoundInstance *mInstance = nullptr;
  int mRefCount = 0;
  bool mPaused = false;
  int mStartTime = 0;
  int mPauseOffset = 0;
};

class FoleyTypeData {
public:
  std::array<FoleyInstance, MAX_FOLEY_INSTANCES> mFoleyInstances;
  int mLastVariationPlayed = -1;
};

class TodFoley {
public:
  std::array<FoleyTypeData, MAX_FOLEY_TYPES> mFoleyTypeData;

  void PlayFoley(FoleyType theFoleyType);
  void StopFoley(FoleyType theFoleyType);
  bool IsFoleyPlaying(FoleyType theFoleyType);
  void GamePause(bool theEnteringPause);
  void PlayFoleyPitch(FoleyType theFoleyType, float thePitch);
  void CancelPausedFoley();
  static void ApplyMusicVolume(FoleyInstance *theFoleyInstance);
  void RehookupSoundWithMusicVolume();
};

void SoundSystemReleaseFinishedInstances(TodFoley *theSoundSystem);
bool SoundSystemHasFoleyPlayedTooRecently(TodFoley *theSoundSystem, FoleyType theFoleyType);
FoleyInstance *SoundSystemFindInstance(TodFoley *theSoundSystem, FoleyType theFoleyType);
FoleyInstance *SoundSystemGetFreeInstanceIndex(TodFoley *theSoundSystem, FoleyType theFoleyType);
