#include "SoundInstance.hpp"

#include <algorithm>
#include <cmath>

#include "SoundManager.hpp"

using namespace Sexy;

SoundInstance::SoundInstance(SoundManager *theSoundManager, MIX_Audio *theSourceAudio) : mSoundManagerP(theSoundManager), mSourceAudio(theSourceAudio) {
  if (mSoundManagerP && mSoundManagerP->GetMixer() && mSourceAudio) {
    mTrack.reset(MIX_CreateTrack(mSoundManagerP->GetMixer()));
    if (mTrack) {
      MIX_SetTrackAudio(mTrack.get(), mSourceAudio);
    }
  }

  RehupVolume();
}

void SoundInstance::RehupVolume() {
  if (mTrack && mSoundManagerP) {
    float const aGain = static_cast<float>(std::max(0.0, mBaseVolume * mVolume * mSoundManagerP->mMasterVolume));
    MIX_SetTrackGain(mTrack.get(), aGain);
  }
}

void SoundInstance::RehupPan() {
  if (!mTrack) {
    return;
  }

  float aPan = mBasePan + mPan;
  if (aPan == 0.0f) {
    MIX_SetTrackStereo(mTrack.get(), nullptr);
    return;
  }

  if (std::abs(aPan) > 100.0f) {
    aPan /= 10000.0f;
  } else if (std::abs(aPan) > 1.0f) {
    aPan /= 100.0f;
  }

  aPan = std::clamp(aPan, -1.0f, 1.0f);
  MIX_StereoGains aGains{};
  aGains.left = std::min(1.0f, 1.0f - aPan);
  aGains.right = std::min(1.0f, 1.0f + aPan);
  MIX_SetTrackStereo(mTrack.get(), &aGains);
}

void SoundInstance::Release() {
  Stop();
  mReleased = true;
}

void SoundInstance::SetVolume(double theVolume) {
  mVolume = theVolume;
  RehupVolume();
}

void SoundInstance::SetPan(float thePosition) {
  mPan = thePosition;
  RehupPan();
}

void SoundInstance::SetBaseVolume(double theBaseVolume) {
  mBaseVolume = theBaseVolume;
  RehupVolume();
}

void SoundInstance::SetBasePan(float theBasePan) {
  mBasePan = theBasePan;
  RehupPan();
}

bool SoundInstance::Play(bool theLooping, bool theAutoRelease) {
  Stop();

  mHasPlayed = true;
  mAutoRelease = theAutoRelease;

  if (!mTrack) {
    return false;
  }

  SDL_PropertiesID const aProps = SDL_CreateProperties();
  SDL_SetNumberProperty(aProps, MIX_PROP_PLAY_LOOPS_NUMBER, theLooping ? -1 : 0);
  bool const aOk = MIX_PlayTrack(mTrack.get(), aProps);
  SDL_DestroyProperties(aProps);

  return aOk;
}

void SoundInstance::Stop() {
  if (mTrack) {
    MIX_StopTrack(mTrack.get(), 0);
    mAutoRelease = false;
  }
}

void SoundInstance::AdjustPitch(double theNumSteps) {
  if (mTrack) {
    float const aFrequencyMult =
        static_cast<float>(std::clamp(std::pow(1.0594630943592952645618252949463, theNumSteps), 0.01, 100.0));
    MIX_SetTrackFrequencyRatio(mTrack.get(), aFrequencyMult);
  }
}

bool SoundInstance::IsPlaying() {
  if (!mHasPlayed || !mTrack) {
    return false;
  }

  return MIX_TrackPlaying(mTrack.get());
}

bool SoundInstance::IsReleased() {
  if ((!mReleased) && mAutoRelease && mHasPlayed && (!IsPlaying())) {
    Release();
  }

  return mReleased;
}

double SoundInstance::GetVolume() const {
  return mVolume;
}

int SoundInstance::GetPlaybackPosition() const {
  if (!mTrack) {
    return 0;
  }
  Sint64 const aPos = MIX_GetTrackPlaybackPosition(mTrack.get());
  return aPos > 0 ? static_cast<int>(aPos) : 0;
}

void SoundInstance::SetPlaybackPosition(int thePosition) {
  if (mTrack && thePosition >= 0) {
    MIX_SetTrackPlaybackPosition(mTrack.get(), static_cast<Sint64>(thePosition));
  }
}
