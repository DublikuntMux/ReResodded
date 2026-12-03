#pragma once

#include <memory>

#include <SDL3/SDL.h>
#include <SDL3_mixer/SDL_mixer.h>

namespace Sexy {
// Deletes a library object with the library's own function.
template <auto Destroy>
struct HandleDeleter {
  template <typename T>
  void operator()(T *theHandle) const {
    Destroy(theHandle);
  }
};

template <typename T, auto Destroy>
using Handle = std::unique_ptr<T, HandleDeleter<Destroy>>;

using WindowHandle = Handle<SDL_Window, SDL_DestroyWindow>;
using CursorHandle = Handle<SDL_Cursor, SDL_DestroyCursor>;
using GamepadHandle = Handle<SDL_Gamepad, SDL_CloseGamepad>;
using AudioStreamHandle = Handle<SDL_AudioStream, SDL_DestroyAudioStream>;
using MixerHandle = Handle<MIX_Mixer, MIX_DestroyMixer>;
using MixerTrackHandle = Handle<MIX_Track, MIX_DestroyTrack>;
using MixerAudioHandle = Handle<MIX_Audio, MIX_DestroyAudio>;
} // namespace Sexy
