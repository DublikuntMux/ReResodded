#include "SoundManager.hpp"

#include <cstddef>
#include <cstdint>
#include <format>
#include <memory>
#include <optional>
#include <print>
#include <string>
#include <vector>

#include <SDL3/SDL.h>

#include "SoundInstance.hpp"
#include "au_reader.hpp"
#include <PakInterface.hpp>

using namespace Sexy;

SoundManager::SoundManager() {
  mBaseVolumes.fill(1.0);

  if (!MIX_Init()) {
    std::print("[SexyAppFramework] - MIX_Init failed: {}\n", SDL_GetError());
    return;
  }
  mMixInitialized = true;

  SDL_AudioSpec aSpec{};
  aSpec.format = SDL_AUDIO_S16;
  aSpec.channels = 2;
  aSpec.freq = 44100;

  mMixer = MIX_CreateMixerDevice(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &aSpec);
  if (!mMixer) {
    mMixer = MIX_CreateMixerDevice(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, nullptr);
  }

  if (!mMixer) {
    std::print("[SexyAppFramework] - MIX_CreateMixerDevice failed: {}\n", SDL_GetError());
    return;
  }
}

bool SoundManager::Initialized() {
  return mMixer != nullptr;
}

SoundManager::~SoundManager() {
  ReleaseChannels();
  ReleaseSounds();

  if (mMixer) {
    MIX_DestroyMixer(mMixer);
  }
  if (mMixInitialized) {
    MIX_Quit();
  }
}

int SoundManager::FindFreeChannel() {
  uint64_t const aTick = SDL_GetTicks();
  if (aTick - mLastReleaseTick > 1000) {
    ReleaseFreeChannels();
    mLastReleaseTick = aTick;
  }

  for (int i = 0; i < MAX_CHANNELS; i++) {
    if (mPlayingSounds[i] == nullptr) {
      return i;
    }

    if (mPlayingSounds[i]->IsReleased()) {
      mPlayingSounds[i].reset();
      return i;
    }
  }

  return -1;
}

SoundInstance *SoundManager::GetSoundInstance(unsigned int theSfxID) {
  if (theSfxID >= MAX_SOURCE_SOUNDS || mMixer == nullptr) {
    return nullptr;
  }

  int const aFreeChannel = FindFreeChannel();
  if (aFreeChannel < 0) {
    return nullptr;
  }

  if (mSourceSounds[theSfxID] == nullptr) {
    return nullptr;
  }

  mPlayingSounds[aFreeChannel] = std::make_unique<SoundInstance>(this, mSourceSounds[theSfxID].get());
  mPlayingSounds[aFreeChannel]->SetBasePan(mBasePans[theSfxID]);
  mPlayingSounds[aFreeChannel]->SetBaseVolume(mBaseVolumes[theSfxID]);

  return mPlayingSounds[aFreeChannel].get();
}

bool SoundManager::LoadAudioFile(unsigned int theSfxID, const std::string &theFilename, bool theIsAU) {
  std::optional<std::vector<uint8_t>> aFile = gPakInterface.ReadFile(theFilename);
  if (!aFile || aFile->empty() || aFile->size() > INT32_MAX) {
    return false;
  }

  const std::vector<uint8_t> &aData = *aFile;

  // Longer sounds are decoded while they play
  constexpr size_t MAX_DECODED_FILE_SIZE = 24 * 1024;
  MIX_Audio *aAudio = nullptr;
  SDL_IOStream *aIO = SDL_IOFromConstMem(aData.data(), aData.size());
  if (aIO) {
    aAudio = MIX_LoadAudio_IO(mMixer, aIO, aData.size() <= MAX_DECODED_FILE_SIZE, true);
  }

  if (!aAudio && theIsAU) {
    AuFile anAUFile;
    if (LoadAU(aData.data(), aData.size(), anAUFile) && !anAUFile.mSamples.empty()) {
      SDL_AudioSpec aSpec{};
      aSpec.format = SDL_AUDIO_S16;
      aSpec.channels = static_cast<int>(anAUFile.mChannels);
      aSpec.freq = static_cast<int>(anAUFile.mSampleRate);
      aAudio = MIX_LoadRawAudio(
          mMixer, anAUFile.mSamples.data(), anAUFile.mSamples.size() * sizeof(int16_t), &aSpec);
    }
  }

  if (!aAudio) {
    return false;
  }

  mSourceSounds[theSfxID].reset(aAudio);
  mSourceDataSizes[theSfxID] = static_cast<uint32_t>(aData.size());
  return true;
}

bool SoundManager::LoadSound(unsigned int theSfxID, const std::string &theFilename) {
  if (theSfxID >= MAX_SOURCE_SOUNDS) {
    return false;
  }

  ReleaseSound(theSfxID);

  if (!mMixer) {
    return true; // sounds won't play, but not treated as a load failure
  }

  bool const aLoaded = LoadAudioFile(theSfxID, theFilename + ".ogg", false) ||
                       LoadAudioFile(theSfxID, theFilename + ".wav", false) ||
                       LoadAudioFile(theSfxID, theFilename + ".au", true) ||
                       LoadAudioFile(theSfxID, theFilename + ".mp3", false) ||
                       LoadAudioFile(theSfxID, theFilename + ".flac", false);
  if (aLoaded) {
    mSourceFileNames[theSfxID] = theFilename;
  }
  return aLoaded;
}

int SoundManager::LoadSound(const std::string &theFilename) {
  for (int i = 0; i < MAX_SOURCE_SOUNDS; i++) {
    if (mSourceFileNames[i] == theFilename) {
      return i;
    }
  }

  for (int i = MAX_SOURCE_SOUNDS - 1; i >= 0; i--) {
    if (mSourceSounds[i] == nullptr) {
      if (!LoadSound(i, theFilename)) {
        return -1;
      }
      return i;
    }
  }

  return -1;
}

int SoundManager::GetFreeSoundId(int theFirstId) {
  for (int i = theFirstId; i < MAX_SOURCE_SOUNDS; i++) {
    if (mSourceSounds[i] == nullptr) {
      return i;
    }
  }

  return -1;
}

int SoundManager::GetNumSounds() {
  int aCount = 0;
  for (int i = 0; i < MAX_SOURCE_SOUNDS; i++) {
    if (mSourceSounds[i] != nullptr) {
      aCount++;
    }
  }

  return aCount;
}

bool SoundManager::SetBaseVolume(unsigned int theSfxID, double theBaseVolume) {
  if (theSfxID >= MAX_SOURCE_SOUNDS) {
    return false;
  }

  mBaseVolumes[theSfxID] = theBaseVolume;
  return true;
}

bool SoundManager::SetBasePan(unsigned int theSfxID, float theBasePan) {
  if (theSfxID >= MAX_SOURCE_SOUNDS) {
    return false;
  }

  mBasePans[theSfxID] = theBasePan;
  return true;
}

void SoundManager::ReleaseSounds() {
  ReleaseChannels();
  for (int i = 0; i < MAX_SOURCE_SOUNDS; i++) {
    if (mSourceSounds[i] != nullptr) {
      mSourceSounds[i].reset();
      mSourceFileNames[i].clear();
    }
  }
}

void SoundManager::ReleaseSound(unsigned int theSfxID) {
  if (theSfxID >= MAX_SOURCE_SOUNDS) {
    return;
  }

  if (mSourceSounds[theSfxID] != nullptr) {
    for (int i = 0; i < MAX_CHANNELS; i++) {
      if (mPlayingSounds[i] != nullptr && mPlayingSounds[i]->mSourceAudio == mSourceSounds[theSfxID].get()) {
        mPlayingSounds[i].reset();
      }
    }
    mSourceSounds[theSfxID].reset();
    mSourceFileNames[theSfxID].clear();
  }
}

void SoundManager::ReleaseChannels() {
  for (int i = 0; i < MAX_CHANNELS; i++) {
    if (mPlayingSounds[i] != nullptr) {
      mPlayingSounds[i].reset();
    }
  }
}

void SoundManager::ReleaseFreeChannels() {
  for (int i = 0; i < MAX_CHANNELS; i++) {
    if (mPlayingSounds[i] != nullptr && mPlayingSounds[i]->IsReleased()) {
      mPlayingSounds[i].reset();
    }
  }
}

void SoundManager::StopAllSounds() {
  for (int i = 0; i < MAX_CHANNELS; i++) {
    if (mPlayingSounds[i] != nullptr) {
      bool const aIsAutoRelease = mPlayingSounds[i]->mAutoRelease;
      mPlayingSounds[i]->Stop();
      mPlayingSounds[i]->mAutoRelease = aIsAutoRelease;
    }
  }
}

void SoundManager::SetVolume(double theVolume) {
  mMasterVolume = theVolume;

  for (int i = 0; i < MAX_CHANNELS; i++) {
    if (mPlayingSounds[i] != nullptr) {
      mPlayingSounds[i]->RehupVolume();
    }
  }
}

void SoundManager::SetMasterVolume(double theVolume) {
  SetVolume(theVolume);
}

double SoundManager::GetMasterVolume() const {
  return mMasterVolume;
}
