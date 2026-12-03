#pragma once

#include <SDL3_mixer/SDL_mixer.h>

#include "Handles.hpp"

namespace Sexy {

class SoundManager;

class SoundInstance {
  friend class SoundManager;

protected:
  SoundManager *mSoundManagerP;
  MIX_Audio *mSourceAudio;
  MixerTrackHandle mTrack;
  bool mAutoRelease = false;
  bool mHasPlayed = false;
  bool mReleased = false;

  float mBasePan = 0.0f;
  double mBaseVolume = 1.0;

  float mPan = 0.0f;
  double mVolume = 1.0;

  void RehupVolume();
  void RehupPan();

public:
  SoundInstance(SoundManager *theSoundManager, MIX_Audio *theSourceAudio);
  void Release();

  void SetBaseVolume(double theBaseVolume);
  void SetBasePan(float theBasePan);

  void SetVolume(double theVolume);
  void SetPan(float thePosition);
  void AdjustPitch(double theNumSteps);

  bool Play(bool theLooping, bool theAutoRelease);
  void Stop();
  bool IsPlaying();
  bool IsReleased();
  double GetVolume() const;

  bool HasTrack() const {
    return mTrack != nullptr;
  }
  int GetPlaybackPosition() const;
  void SetPlaybackPosition(int thePosition);
};

} // namespace Sexy
