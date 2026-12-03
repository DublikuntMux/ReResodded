#include "TodLib/TodFoley.hpp"

#include <algorithm>
#include <array>
#include <cstddef>
#include <span>

#include "Common/Resources.hpp"
#include "SexyAppFramework/Common.hpp"
#include "SexyAppFramework/EnumUtils.hpp"
#include "SexyAppFramework/SexyAppBase.hpp"
#include "SexyAppFramework/SoundManager.hpp"
#include "TodLib/TodCommon.hpp"
#include "TodLib/TodDebug.hpp"

using namespace Sexy;

std::span<FoleyParams> gFoleyParamArray;

constinit Sexy::EnumArray<FoleyParams, FoleyType::NUM_FOLEY> gLawnFoleyParamArray = {
    {
        {
            {FoleyType::FOLEY_SUN, 10.0f, {&Sexy::SOUND_POINTS}, 0U},
            {FoleyType::FOLEY_SPLAT, 10.0f, {&Sexy::SOUND_SPLAT, &Sexy::SOUND_SPLAT2, &Sexy::SOUND_SPLAT3}, 0U},
            {FoleyType::FOLEY_LAWNMOWER, 10.0f, {&Sexy::SOUND_LAWNMOWER}, 0U},
            {
                FoleyType::FOLEY_THROW,
                10.0f,
                {&Sexy::SOUND_THROW, &Sexy::SOUND_THROW, &Sexy::SOUND_THROW, &Sexy::SOUND_THROW2},
                0U,
            },
            {FoleyType::FOLEY_SPAWN_SUN, 10.0f, {&Sexy::SOUND_THROW}, 0U},
            {FoleyType::FOLEY_CHOMP, 0.0f, {&Sexy::SOUND_CHOMP, &Sexy::SOUND_CHOMP2}, 0U},
            {FoleyType::FOLEY_CHOMP_SOFT, 4.0f, {&Sexy::SOUND_CHOMPSOFT}, 0U},
            {FoleyType::FOLEY_PLANT, 0.0f, {&Sexy::SOUND_PLANT, &Sexy::SOUND_PLANT2}, 0U},
            {FoleyType::FOLEY_USE_SHOVEL, 0.0f, {&Sexy::SOUND_PLANT2}, 0U},
            {FoleyType::FOLEY_DROP, 0.0f, {&Sexy::SOUND_TAP2}, 0U},
            {FoleyType::FOLEY_BLEEP, 0.0f, {&Sexy::SOUND_BLEEP}, 0U},
            {
                FoleyType::FOLEY_GROAN,
                0.0f,
                {
                    &Sexy::SOUND_GROAN,
                    &Sexy::SOUND_GROAN2,
                    &Sexy::SOUND_GROAN3,
                    &Sexy::SOUND_GROAN4,
                    &Sexy::SOUND_GROAN5,
                    &Sexy::SOUND_GROAN6,
                },
                0U,
            },
            {
                FoleyType::FOLEY_BRAINS,
                0.0f,
                {
                    &Sexy::SOUND_GROAN,
                    &Sexy::SOUND_GROAN2,
                    &Sexy::SOUND_GROAN3,
                    &Sexy::SOUND_GROAN4,
                    &Sexy::SOUND_GROAN5,
                    &Sexy::SOUND_GROAN6,
                    &Sexy::SOUND_SUKHBIR4,
                    &Sexy::SOUND_SUKHBIR5,
                    &Sexy::SOUND_SUKHBIR6,
                },
                0U,
            },
            {
                FoleyType::FOLEY_SUKHBIR,
                0.0f,
                {
                    &Sexy::SOUND_GROAN,
                    &Sexy::SOUND_GROAN2,
                    &Sexy::SOUND_GROAN3,
                    &Sexy::SOUND_GROAN4,
                    &Sexy::SOUND_GROAN5,
                    &Sexy::SOUND_GROAN6,
                    &Sexy::SOUND_SUKHBIR,
                    &Sexy::SOUND_SUKHBIR2,
                    &Sexy::SOUND_SUKHBIR3,
                },
                0U,
            },
            {FoleyType::FOLEY_JACKINTHEBOX, 0.0f, {&Sexy::SOUND_JACKINTHEBOX}, GetBit(FoleyFlags::FOLEYFLAGS_LOOP) | GetBit(FoleyFlags::FOLEYFLAGS_ONE_AT_A_TIME) | GetBit(FoleyFlags::FOLEYFLAGS_MUTE_ON_PAUSE)},
            {FoleyType::FOLEY_ART_CHALLENGE, 0.0f, {&Sexy::SOUND_DIAMOND}, 0U},
            {FoleyType::FOLEY_ZAMBONI, 5.0f, {&Sexy::SOUND_ZAMBONI}, 0U},
            {FoleyType::FOLEY_THUNDER, 10.0f, {&Sexy::SOUND_THUNDER}, 0U},
            {FoleyType::FOLEY_FROZEN, 0.0f, {&Sexy::SOUND_FROZEN}, 0U},
            {FoleyType::FOLEY_ZOMBIESPLASH, 10.0f, {&Sexy::SOUND_PLANT_WATER, &Sexy::SOUND_ZOMBIE_ENTERING_WATER}, 0U},
            {FoleyType::FOLEY_BOWLINGIMPACT, -3.0f, {&Sexy::SOUND_BOWLINGIMPACT}, 0U},
            {FoleyType::FOLEY_SQUISH, 0.0f, {&Sexy::SOUND_CHOMP, &Sexy::SOUND_CHOMP2}, 0U},
            {FoleyType::FOLEY_TIRE_POP, 0.0f, {&Sexy::SOUND_BALLOON_POP}, 0U},
            {FoleyType::FOLEY_EXPLOSION, 0.0f, {&Sexy::SOUND_EXPLOSION}, 0U},
            {FoleyType::FOLEY_SLURP, 2.0f, {&Sexy::SOUND_SLURP}, 0U},
            {FoleyType::FOLEY_LIMBS_POP, 10.0f, {&Sexy::SOUND_LIMBS_POP}, 0U},
            {FoleyType::FOLEY_POGO_ZOMBIE, 4.0f, {&Sexy::SOUND_POGO_ZOMBIE}, 0U},
            {FoleyType::FOLEY_SNOW_PEA_SPARKLES, 10.0f, {&Sexy::SOUND_SNOW_PEA_SPARKLES}, 0U},
            {FoleyType::FOLEY_ZOMBIE_FALLING, 10.0f, {&Sexy::SOUND_ZOMBIE_FALLING_1, &Sexy::SOUND_ZOMBIE_FALLING_2}, 0U},
            {FoleyType::FOLEY_PUFF, 10.0f, {&Sexy::SOUND_PUFF}, 0U},
            {FoleyType::FOLEY_FUME, 10.0f, {&Sexy::SOUND_FUME}, 0U},
            {FoleyType::FOLEY_COIN, 10.0f, {&Sexy::SOUND_COIN}, 0U},
            {FoleyType::FOLEY_KERNEL_SPLAT, 10.0f, {&Sexy::SOUND_KERNELPULT, &Sexy::SOUND_KERNELPULT2}, 0U},
            {FoleyType::FOLEY_DIGGER, 0.0f, {&Sexy::SOUND_DIGGER_ZOMBIE}, GetBit(FoleyFlags::FOLEYFLAGS_LOOP) | GetBit(FoleyFlags::FOLEYFLAGS_ONE_AT_A_TIME) | GetBit(FoleyFlags::FOLEYFLAGS_MUTE_ON_PAUSE)},
            {
                FoleyType::FOLEY_JACK_SURPRISE,
                1.0f,
                {&Sexy::SOUND_JACK_SURPRISE, &Sexy::SOUND_JACK_SURPRISE, &Sexy::SOUND_JACK_SURPRISE2},
                0U,
            },
            {FoleyType::FOLEY_VASE_BREAKING, -5.0f, {&Sexy::SOUND_VASE_BREAKING}, 0U},
            {FoleyType::FOLEY_POOL_CLEANER, 2.0f, {&Sexy::SOUND_POOL_CLEANER}, 0U},
            {FoleyType::FOLEY_BASKETBALL, 10.0f, {&Sexy::SOUND_BASKETBALL}, 0U},
            {
                FoleyType::FOLEY_IGNITE,
                5.0f,
                {&Sexy::SOUND_IGNITE, &Sexy::SOUND_IGNITE, &Sexy::SOUND_IGNITE, &Sexy::SOUND_IGNITE2},
                0U,
            },
            {FoleyType::FOLEY_FIREPEA, 10.0f, {&Sexy::SOUND_FIREPEA}, 0U},
            {FoleyType::FOLEY_THUMP, 2.0f, {&Sexy::SOUND_GARGANTUAR_THUMP}, 0U},
            {
                FoleyType::FOLEY_SQUASH_HMM,
                2.0f,
                {&Sexy::SOUND_SQUASH_HMM, &Sexy::SOUND_SQUASH_HMM, &Sexy::SOUND_SQUASH_HMM2},
                0U,
            },
            {FoleyType::FOLEY_MAGNETSHROOM, 2.0f, {&Sexy::SOUND_MAGNETSHROOM}, 0U},
            {FoleyType::FOLEY_BUTTER, 2.0f, {&Sexy::SOUND_BUTTER}, 0U},
            {
                FoleyType::FOLEY_BUNGEE_SCREAM,
                2.0f,
                {&Sexy::SOUND_BUNGEE_SCREAM, &Sexy::SOUND_BUNGEE_SCREAM2, &Sexy::SOUND_BUNGEE_SCREAM3},
                0U,
            },
            {FoleyType::FOLEY_BOSS_EXPLOSION_SMALL, 2.0f, {&Sexy::SOUND_EXPLOSION}, 0U},
            {FoleyType::FOLEY_SHIELD_HIT, 10.0f, {&Sexy::SOUND_SHIELDHIT, &Sexy::SOUND_SHIELDHIT2}, 0U},
            {FoleyType::FOLEY_SWING, 2.0f, {&Sexy::SOUND_SWING}, 0U},
            {FoleyType::FOLEY_BONK, 2.0f, {&Sexy::SOUND_BONK}, 0U},
            {FoleyType::FOLEY_RAIN, 0.0f, {&Sexy::SOUND_RAIN}, GetBit(FoleyFlags::FOLEYFLAGS_LOOP) | GetBit(FoleyFlags::FOLEYFLAGS_MUTE_ON_PAUSE)},
            {FoleyType::FOLEY_DOLPHIN_BEFORE_JUMPING, 0.0f, {&Sexy::SOUND_DOLPHIN_BEFORE_JUMPING}, 0U},
            {FoleyType::FOLEY_DOLPHIN_APPEARS, 0.0f, {&Sexy::SOUND_DOLPHIN_APPEARS}, 0U},
            {FoleyType::FOLEY_PLANT_WATER, 0.0f, {&Sexy::SOUND_PLANT_WATER}, 0U},
            {FoleyType::FOLEY_ZOMBIE_ENTERING_WATER, 0.0f, {&Sexy::SOUND_ZOMBIE_ENTERING_WATER}, 0U},
            {FoleyType::FOLEY_GRAVEBUSTERCHOMP, 0.0f, {&Sexy::SOUND_GRAVEBUSTERCHOMP}, GetBit(FoleyFlags::FOLEYFLAGS_MUTE_ON_PAUSE)},
            {FoleyType::FOLEY_CHERRYBOMB, 0.0f, {&Sexy::SOUND_CHERRYBOMB}, 0U},
            {FoleyType::FOLEY_JALAPENO_IGNITE, 0.0f, {&Sexy::SOUND_JALAPENO}, 0U},
            {FoleyType::FOLEY_REVERSE_EXPLOSION, 0.0f, {&Sexy::SOUND_REVERSE_EXPLOSION}, 0U},
            {FoleyType::FOLEY_PLASTIC_HIT, 5.0f, {&Sexy::SOUND_PLASTICHIT, &Sexy::SOUND_PLASTICHIT2}, 0U},
            {FoleyType::FOLEY_WINMUSIC, 0.0f, {&Sexy::SOUND_WINMUSIC}, GetBit(FoleyFlags::FOLEYFLAGS_USES_MUSIC_VOLUME)},
            {FoleyType::FOLEY_BALLOONINFLATE, 10.0f, {&Sexy::SOUND_BALLOONINFLATE}, 0U},
            {FoleyType::FOLEY_BIGCHOMP, -2.0f, {&Sexy::SOUND_BIGCHOMP}, 0U},
            {FoleyType::FOLEY_MELONIMPACT, -5.0f, {&Sexy::SOUND_MELONIMPACT, &Sexy::SOUND_MELONIMPACT2}, 0U},
            {FoleyType::FOLEY_PLANTGROW, -2.0f, {&Sexy::SOUND_PLANTGROW}, 0U},
            {FoleyType::FOLEY_SHOOP, -5.0f, {&Sexy::SOUND_SHOOP}, 0U},
            {FoleyType::FOLEY_JUICY, 2.0f, {&Sexy::SOUND_JUICY}, 0U},
            {
                FoleyType::FOLEY_NEWSPAPER_RARRGH,
                -2.0f,
                {&Sexy::SOUND_NEWSPAPER_RARRGH, &Sexy::SOUND_NEWSPAPER_RARRGH2, &Sexy::SOUND_NEWSPAPER_RARRGH2},
                0U,
            },
            {FoleyType::FOLEY_NEWSPAPER_RIP, -2.0f, {&Sexy::SOUND_NEWSPAPER_RIP}, 0U},
            {FoleyType::FOLEY_FLOOP, 0.0f, {&Sexy::SOUND_FLOOP}, 0U},
            {FoleyType::FOLEY_COFFEE, 0.0f, {&Sexy::SOUND_COFFEE}, 0U},
            {FoleyType::FOLEY_LOW_GROAN, 2.0f, {&Sexy::SOUND_LOWGROAN, &Sexy::SOUND_LOWGROAN2}, 0U},
            {FoleyType::FOLEY_PRIZE, 0.0f, {&Sexy::SOUND_PRIZE}, 0U},
            {FoleyType::FOLEY_YUCK, 1.0f, {&Sexy::SOUND_YUCK, &Sexy::SOUND_YUCK, &Sexy::SOUND_YUCK2}, 0U},
            {FoleyType::FOLEY_UMBRELLA, 2.0f, {&Sexy::SOUND_THROW2}, 0U},
            {FoleyType::FOLEY_GRASSSTEP, 2.0f, {&Sexy::SOUND_GRASSSTEP}, 0U},
            {FoleyType::FOLEY_SHOVEL, 5.0f, {&Sexy::SOUND_SHOVEL}, 0U},
            {FoleyType::FOLEY_COB_LAUNCH, 10.0f, {&Sexy::SOUND_COBLAUNCH}, 0U},
            {FoleyType::FOLEY_WATERING, 10.0f, {&Sexy::SOUND_WATERING}, 0U},
            {FoleyType::FOLEY_POLEVAULT, 5.0f, {&Sexy::SOUND_POLEVAULT}, 0U},
            {FoleyType::FOLEY_GRAVESTONE_RUMBLE, 10.0f, {&Sexy::SOUND_GRAVESTONE_RUMBLE}, 0U},
            {FoleyType::FOLEY_DIRT_RISE, 5.0f, {&Sexy::SOUND_DIRT_RISE}, 0U},
            {FoleyType::FOLEY_FERTILIZER, 0.0f, {&Sexy::SOUND_FERTILIZER}, 0U},
            {FoleyType::FOLEY_PORTAL, 0.0f, {&Sexy::SOUND_PORTAL}, 0U},
            {FoleyType::FOLEY_WAKEUP, 0.0f, {&Sexy::SOUND_WAKEUP}, 0U},
            {FoleyType::FOLEY_BUGSPRAY, 0.0f, {&Sexy::SOUND_BUGSPRAY}, 0U},
            {FoleyType::FOLEY_SCREAM, 0.0f, {&Sexy::SOUND_SCREAM}, 0U},
            {FoleyType::FOLEY_PAPER, 0.0f, {&Sexy::SOUND_PAPER}, 0U},
            {FoleyType::FOLEY_MONEYFALLS, 0.0f, {&Sexy::SOUND_MONEYFALLS}, 0U},
            {FoleyType::FOLEY_IMP, 5.0f, {&Sexy::SOUND_IMP, &Sexy::SOUND_IMP2}, 0U},
            {FoleyType::FOLEY_HYDRAULIC_SHORT, 3.0f, {&Sexy::SOUND_HYDRAULIC_SHORT}, 0U},
            {FoleyType::FOLEY_HYDRAULIC, 0.0f, {&Sexy::SOUND_HYDRAULIC}, 0U},
            {FoleyType::FOLEY_GARGANTUDEATH, 3.0f, {&Sexy::SOUND_GARGANTUDEATH}, 0U},
            {FoleyType::FOLEY_CERAMIC, 0.0f, {&Sexy::SOUND_CERAMIC}, 0U},
            {FoleyType::FOLEY_BOSS_BOULDER_ATTACK, 0.0f, {&Sexy::SOUND_BOSSBOULDERATTACK}, 0U},
            {FoleyType::FOLEY_CHIME, 0.0f, {&Sexy::SOUND_CHIME}, 0U},
            {
                FoleyType::FOLEY_CRAZY_DAVE_SHORT,
                0.0f,
                {&Sexy::SOUND_CRAZYDAVESHORT1, &Sexy::SOUND_CRAZYDAVESHORT2, &Sexy::SOUND_CRAZYDAVESHORT3},
                GetBit(FoleyFlags::FOLEYFLAGS_DONT_REPEAT),
            },
            {
                FoleyType::FOLEY_CRAZY_DAVE_LONG,
                0.0f,
                {&Sexy::SOUND_CRAZYDAVELONG1, &Sexy::SOUND_CRAZYDAVELONG2, &Sexy::SOUND_CRAZYDAVELONG3},
                GetBit(FoleyFlags::FOLEYFLAGS_DONT_REPEAT),
            },
            {
                FoleyType::FOLEY_CRAZY_DAVE_EXTRA_LONG,
                0.0f,
                {&Sexy::SOUND_CRAZYDAVEEXTRALONG1, &Sexy::SOUND_CRAZYDAVEEXTRALONG2, &Sexy::SOUND_CRAZYDAVEEXTRALONG3},
                GetBit(FoleyFlags::FOLEYFLAGS_DONT_REPEAT),
            },
            {FoleyType::FOLEY_CRAZY_DAVE_CRAZY, 0.0f, {&Sexy::SOUND_CRAZYDAVECRAZY}, 0U},
            {FoleyType::FOLEY_PHONOGRAPH, 0.0f, {&Sexy::SOUND_PHONOGRAPH}, 0U},
            {FoleyType::FOLEY_DANCER, 0.0f, {&Sexy::SOUND_DANCER}, GetBit(FoleyFlags::FOLEYFLAGS_ONE_AT_A_TIME) | GetBit(FoleyFlags::FOLEYFLAGS_MUTE_ON_PAUSE)},
            {FoleyType::FOLEY_FINAL_FANFARE, 0.0f, {&Sexy::SOUND_FINALFANFARE}, 0U},
            {FoleyType::FOLEY_CRAZY_DAVE_SCREAM, 0.0f, {&Sexy::SOUND_CRAZYDAVESCREAM}, 0U},
            {FoleyType::FOLEY_CRAZY_DAVE_SCREAM_2, 0.0f, {&Sexy::SOUND_CRAZYDAVESCREAM2}, 0U},
        },
    },
};

void TodFoleyInitialize(std::span<FoleyParams> theFoleyParams) {
  TOD_ASSERT(gFoleyParamArray.empty());
  TOD_ASSERT(theFoleyParams.size() <= MAX_FOLEY_TYPES);
  gFoleyParamArray = theFoleyParams.first(std::min<size_t>(theFoleyParams.size(), MAX_FOLEY_TYPES));
}

namespace {
bool IsValidFoleyType(FoleyType theFoleyType) {
  return static_cast<int>(theFoleyType) >= 0 && static_cast<int>(theFoleyType) < static_cast<int>(gFoleyParamArray.size());
}
} // namespace

void TodFoleyDispose() {
  gFoleyParamArray = {};
}

namespace {
void ReleaseFinishedInstancesForType(FoleyTypeData *theFoleyData) {
  for (int i = 0; i < MAX_FOLEY_INSTANCES; i++) {
    FoleyInstance *aFoleyInstance = &theFoleyData->mFoleyInstances[i];
    if (aFoleyInstance->mRefCount == 0) {
      TOD_ASSERT(aFoleyInstance->mInstance == nullptr);
    } else if (!aFoleyInstance->mPaused) {
      TOD_ASSERT(aFoleyInstance->mInstance);
      if (!aFoleyInstance->mInstance->IsPlaying()) {
        aFoleyInstance->mInstance->Release();
        aFoleyInstance->mInstance = nullptr;
        aFoleyInstance->mRefCount = 0;
      }
    }
  }
}
} // namespace

void SoundSystemReleaseFinishedInstances(TodFoley *theSoundSystem) {
  for (int aFoleyType = 0; aFoleyType < static_cast<int>(gFoleyParamArray.size()); aFoleyType++) {
    ReleaseFinishedInstancesForType(&theSoundSystem->mFoleyTypeData[aFoleyType]);
  }
}

bool SoundSystemHasFoleyPlayedTooRecently(TodFoley *theSoundSystem, FoleyType theFoleyType) {
  if (theSoundSystem == nullptr || !IsValidFoleyType(theFoleyType)) {
    return false;
  }
  FoleyTypeData *aFoleyData = &theSoundSystem->mFoleyTypeData[static_cast<int>(theFoleyType)];
  for (int i = 0; i < MAX_FOLEY_INSTANCES; i++) {
    FoleyInstance const *aFoleyInstance = &aFoleyData->mFoleyInstances[i];
    if (aFoleyInstance->mRefCount != 0 &&
        gSexyAppBase->mUpdateCount - aFoleyInstance->mStartTime < 10) {
      return true;
    }
  }
  return false;
}

FoleyParams *LookupFoley(FoleyType theFoleyType) {
  TOD_ASSERT(static_cast<int>(theFoleyType) >= 0 && static_cast<int>(theFoleyType) < static_cast<int>(gFoleyParamArray.size()));
  TOD_ASSERT(static_cast<int>(gFoleyParamArray.size()) < MAX_FOLEY_TYPES);
  FoleyParams *aFoleyParams = &gFoleyParamArray[static_cast<int>(theFoleyType)];
  TOD_ASSERT(aFoleyParams->mFoleyType == theFoleyType);
  return aFoleyParams;
}

FoleyInstance *SoundSystemFindInstance(TodFoley *theSoundSystem, FoleyType theFoleyType) {
  if (theSoundSystem == nullptr || !IsValidFoleyType(theFoleyType)) {
    return nullptr;
  }
  FoleyTypeData *aFoleyData = &theSoundSystem->mFoleyTypeData[static_cast<int>(theFoleyType)];
  for (int i = 0; i < MAX_FOLEY_INSTANCES; i++) {
    FoleyInstance *aFoleyInstance = &aFoleyData->mFoleyInstances[i];
    if (aFoleyInstance->mRefCount > 0) {
      TOD_ASSERT(aFoleyInstance->mInstance);
      return aFoleyInstance;
    }
  }
  return nullptr;
}

FoleyInstance *SoundSystemGetFreeInstanceIndex(TodFoley *theSoundSystem, FoleyType theFoleyType) {
  if (theSoundSystem == nullptr || !IsValidFoleyType(theFoleyType)) {
    return nullptr;
  }
  FoleyTypeData *aFoleyData = &theSoundSystem->mFoleyTypeData[static_cast<int>(theFoleyType)];
  for (int i = 0; i < MAX_FOLEY_INSTANCES; i++) {
    FoleyInstance *aFoleyInstance = &aFoleyData->mFoleyInstances[i];
    if (aFoleyInstance->mRefCount == 0) {
      TOD_ASSERT(aFoleyInstance->mInstance == nullptr);
      return aFoleyInstance;
    }
  }
  return nullptr;
}

void TodFoley::PlayFoleyPitch(FoleyType theFoleyType, float thePitch) {
  if (!IsValidFoleyType(theFoleyType)) {
    return;
  }

  FoleyParams *aFoleyParams = LookupFoley(theFoleyType);
  static int aLastSweepUpdateCount = -1;
  if (gSexyAppBase->mUpdateCount != aLastSweepUpdateCount) {
    aLastSweepUpdateCount = gSexyAppBase->mUpdateCount;
    SoundSystemReleaseFinishedInstances(this);
  } else {
    ReleaseFinishedInstancesForType(&mFoleyTypeData[static_cast<int>(theFoleyType)]);
  }
  if (SoundSystemHasFoleyPlayedTooRecently(this, theFoleyType) && !TestBit(aFoleyParams->mFoleyFlags, FoleyFlags::FOLEYFLAGS_LOOP)) {
    return;
  }

  if (TestBit(aFoleyParams->mFoleyFlags, FoleyFlags::FOLEYFLAGS_ONE_AT_A_TIME)) {
    FoleyInstance *aFoleyInstance = SoundSystemFindInstance(this, theFoleyType);
    if (aFoleyInstance != nullptr) {
      aFoleyInstance->mRefCount++;
      aFoleyInstance->mStartTime = gSexyAppBase->mUpdateCount;
      return;
    }
  }
  FoleyInstance *aFoleyInstance = SoundSystemGetFreeInstanceIndex(this, theFoleyType);
  if (aFoleyInstance == nullptr) {
    return;
  }

  int aVariations = 0;
  std::array<int, 10> aVariationsArray{};
  FoleyTypeData *aFoleyData = &mFoleyTypeData[static_cast<int>(theFoleyType)];
  for (int i = 0; i < 10; i++) {
    if (aFoleyParams->mSfxID[i] == nullptr) {
      break;
    }
    if (!TestBit(aFoleyParams->mFoleyFlags, FoleyFlags::FOLEYFLAGS_DONT_REPEAT) ||
        aFoleyData->mLastVariationPlayed != i) {
      aVariationsArray[aVariations] = i;
      aVariations++;
    }
  }
  int const aVariation = (aVariations > 0) ? TodPickFromArray(std::span(aVariationsArray).first(aVariations)) : 0;
  if (aFoleyParams->mSfxID[aVariation] == nullptr) {
    return;
  }
  aFoleyData->mLastVariationPlayed = aVariation;
  SoundInstance *aSoundInstance = gSexyAppBase->mSoundManager->GetSoundInstance(*aFoleyParams->mSfxID[aVariation]);
  if (aSoundInstance == nullptr) {
    return;
  }

  aFoleyInstance->mInstance = aSoundInstance;
  aFoleyInstance->mRefCount = 1;
  aFoleyInstance->mPaused = false;
  aFoleyInstance->mStartTime = gSexyAppBase->mUpdateCount;
  if (thePitch != 0.0f) {
    aSoundInstance->AdjustPitch(thePitch);
  }
  if (TestBit(aFoleyParams->mFoleyFlags, FoleyFlags::FOLEYFLAGS_USES_MUSIC_VOLUME)) {
    ApplyMusicVolume(aFoleyInstance);
  }
  bool const aIsLooping = TestBit(aFoleyParams->mFoleyFlags, FoleyFlags::FOLEYFLAGS_LOOP);
  aSoundInstance->Play(aIsLooping, false);
}

void TodFoley::PlayFoley(FoleyType theFoleyType) {
  if (!IsValidFoleyType(theFoleyType)) {
    return;
  }

  FoleyParams const *aFoleyParams = LookupFoley(theFoleyType);
  float aPitch = 0.0f;
  if (aFoleyParams->mPitchRange != 0.0f) {
    aPitch = Sexy::Rand(aFoleyParams->mPitchRange);
  }
  PlayFoleyPitch(theFoleyType, aPitch);
}

void TodFoley::StopFoley(FoleyType theFoleyType) {
  if (!IsValidFoleyType(theFoleyType)) {
    return;
  }

  ReleaseFinishedInstancesForType(&mFoleyTypeData[static_cast<int>(theFoleyType)]);
  FoleyInstance *aFoleyInstance = SoundSystemFindInstance(this, theFoleyType);
  if (aFoleyInstance == nullptr) {
    return;
  }

  TOD_ASSERT(aFoleyInstance->mRefCount > 0);
  TOD_ASSERT(aFoleyInstance->mInstance);
  aFoleyInstance->mRefCount--;
  if (aFoleyInstance->mRefCount == 0) {
    aFoleyInstance->mPaused = false;
    aFoleyInstance->mInstance->Release();
    aFoleyInstance->mInstance = nullptr;
  }
}

void TodFoley::GamePause(bool theEnteringPause) {
  SoundSystemReleaseFinishedInstances(this);
  for (int aFoleyType = 0; aFoleyType < static_cast<int>(gFoleyParamArray.size()); aFoleyType++) {
    FoleyParams const *aFoleyParams = LookupFoley(static_cast<FoleyType>(aFoleyType));
    if (TestBit(aFoleyParams->mFoleyFlags, FoleyFlags::FOLEYFLAGS_MUTE_ON_PAUSE)) {
      FoleyTypeData *aFoleyData = &mFoleyTypeData[aFoleyType];
      for (int i = 0; i < MAX_FOLEY_INSTANCES; i++) {
        FoleyInstance *aFoleyInstance = &aFoleyData->mFoleyInstances[i];
        if (aFoleyInstance->mRefCount != 0) {
          SoundInstance *aSoundInstance = aFoleyInstance->mInstance;
          if (theEnteringPause) {
            aFoleyInstance->mPaused = true;
            if (!aSoundInstance->HasTrack()) {
              aFoleyInstance->mPauseOffset = 0;
              aSoundInstance->Stop();
            } else {
              aFoleyInstance->mPauseOffset = aSoundInstance->GetPlaybackPosition();
              aSoundInstance->Stop();
            }
          } else if (aFoleyInstance->mPaused) {
            aFoleyInstance->mPaused = false;
            bool const aIsLooping = TestBit(aFoleyParams->mFoleyFlags, FoleyFlags::FOLEYFLAGS_LOOP);
            aSoundInstance->Play(aIsLooping, false);
            if (aSoundInstance->HasTrack()) {
              aSoundInstance->SetPlaybackPosition(aFoleyInstance->mPauseOffset);
            }
          }
        }
      }
    }
  }
}

void TodFoley::CancelPausedFoley() {
  SoundSystemReleaseFinishedInstances(this);
  for (int aFoleyType = 0; aFoleyType < static_cast<int>(gFoleyParamArray.size()); aFoleyType++) {
    FoleyTypeData *aFoleyData = &mFoleyTypeData[aFoleyType];
    for (int i = 0; i < MAX_FOLEY_INSTANCES; i++) {
      FoleyInstance *aFoleyInstance = &aFoleyData->mFoleyInstances[i];
      if (aFoleyInstance->mRefCount != 0 && aFoleyInstance->mPaused) {
        aFoleyInstance->mRefCount = 0;
        aFoleyInstance->mPaused = false;
        aFoleyInstance->mInstance->Release();
        aFoleyInstance->mInstance = nullptr;
      }
    }
  }
}

void TodFoley::ApplyMusicVolume(FoleyInstance *theFoleyInstance) {
  if (gSexyAppBase->mSfxVolume < 1e-6) {
    theFoleyInstance->mInstance->SetVolume(0.0);
  } else {
    theFoleyInstance->mInstance->SetVolume(
        gSexyAppBase->mMusicVolume / gSexyAppBase->mSfxVolume);
  }
}

void TodFoley::RehookupSoundWithMusicVolume() {
  SoundSystemReleaseFinishedInstances(this);
  for (int aFoleyType = 0; aFoleyType < static_cast<int>(gFoleyParamArray.size()); aFoleyType++) {
    FoleyParams const *aFoleyParams = LookupFoley(static_cast<FoleyType>(aFoleyType));
    if (TestBit(aFoleyParams->mFoleyFlags, FoleyFlags::FOLEYFLAGS_USES_MUSIC_VOLUME)) {
      FoleyTypeData *aFoleyData = &mFoleyTypeData[aFoleyType];
      for (int i = 0; i < MAX_FOLEY_INSTANCES; i++) {
        FoleyInstance *aFoleyInstance = &aFoleyData->mFoleyInstances[i];
        if (aFoleyInstance->mRefCount != 0) {
          ApplyMusicVolume(aFoleyInstance);
        }
      }
    }
  }
}

bool TodFoley::IsFoleyPlaying(FoleyType theFoleyType) {
  if (!IsValidFoleyType(theFoleyType)) {
    return false;
  }

  ReleaseFinishedInstancesForType(&mFoleyTypeData[static_cast<int>(theFoleyType)]);
  return SoundSystemFindInstance(this, theFoleyType) != nullptr;
}
