#pragma once

#include <array>
#include <cstdint>
#include <memory>
#include <string>

#include <SDL3_mixer/SDL_mixer.h>

#include "Handles.hpp"

namespace Sexy {

inline constexpr int MAX_SOURCE_SOUNDS = 256;
inline constexpr int MAX_CHANNELS = 32;

class SoundInstance;

class SoundManager {
  friend class SoundInstance;

protected:
  std::array<MixerAudioHandle, MAX_SOURCE_SOUNDS> mSourceSounds;
  std::array<std::string, MAX_SOURCE_SOUNDS> mSourceFileNames;

  std::array<uint32_t, MAX_SOURCE_SOUNDS> mSourceDataSizes{};
  std::array<double, MAX_SOURCE_SOUNDS> mBaseVolumes{};
  std::array<float, MAX_SOURCE_SOUNDS> mBasePans{};
  std::array<std::unique_ptr<SoundInstance>, MAX_CHANNELS> mPlayingSounds;
  double mMasterVolume = 1.0;
  uint64_t mLastReleaseTick = 0;

  MIX_Mixer *mMixer = nullptr;
  bool mMixInitialized = false;

  int FindFreeChannel();
  bool LoadAudioFile(unsigned int theSfxID, const std::string &theFilename, bool theIsAU);
  void ReleaseFreeChannels();

public:
  SoundManager();
  ~SoundManager();

  MIX_Mixer *GetMixer() const {
    return mMixer;
  }

  bool Initialized();

  bool LoadSound(unsigned int theSfxID, const std::string &theFilename);
  int LoadSound(const std::string &theFilename);
  void ReleaseSound(unsigned int theSfxID);

  void SetVolume(double theVolume);
  bool SetBaseVolume(unsigned int theSfxID, double theBaseVolume);
  bool SetBasePan(unsigned int theSfxID, float theBasePan);

  SoundInstance *GetSoundInstance(unsigned int theSfxID);

  void ReleaseSounds();
  void ReleaseChannels();

  double GetMasterVolume() const;
  void SetMasterVolume(double theVolume);

  void StopAllSounds();
  // Returns the first one that is not before another, or -1
  int GetFreeSoundId(int theFirstId = 0);
  int GetNumSounds();
};

} // namespace Sexy
