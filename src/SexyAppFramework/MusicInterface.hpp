#pragma once

#include <array>
#include <atomic>
#include <condition_variable>
#include <cstdint>
#include <deque>
#include <map>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <thread>
#include <vector>

#include <SDL3_mixer/SDL_mixer.h>
#include <libopenmpt/libopenmpt_ext.hpp>

#include "Handles.hpp"

namespace Sexy {

struct MusicChunkPos {
  int64_t mEndFrame = 0;
  int mOrder = 0;
  int mRow = 0;
};

inline constexpr int MAX_MODULE_CHANNELS = 64;

struct MusicSeek {
  int mOrder; // negative to stay where the song is
  int mRow;
  bool mNoLoop;
};

struct MusicInfo {
  static constexpr int STREAM_CHUNK_FRAMES = 1024;
  static constexpr int TARGET_QUEUED_CHUNKS = 4;
  static constexpr int SAMPLE_RATE = 44100;
  static constexpr int CHANNELS = 2;
  static constexpr int FRAME_BYTES = CHANNELS * static_cast<int>(sizeof(int16_t));

  bool mIsStream = false;
  bool mPlaying = false;
  bool mPaused = false;
  bool mLoop = true;

  double mVolume = 0.0;
  double mVolumeAdd = 0.0;
  double mVolumeCap = 1.0;
  double mAmplify = 1.0;
  bool mStopOnFade = false;

  // Static audio stream (OGG / MP3 / FLAC / WAV via SDL3_mixer)
  MixerAudioHandle mAudio;
  int mSampleRate = SAMPLE_RATE;
  int mChannels = CHANNELS;

  // Tracker module (MO3 / IT / XM / S3M / MOD via libopenmpt). Seeking and rendering take long, so that only the stream
  // thread uses it, without holding the lock.
  std::unique_ptr<openmpt::module_ext> mModule;
  openmpt::ext::interactive *mInteractive = nullptr;
  openmpt::ext::interactive3 *mInteractive3 = nullptr;
  AudioStreamHandle mAudioStream;
  // Declared after what it plays, so it is destroyed first.
  MixerTrackHandle mTrack;
  std::deque<MusicChunkPos> mPosQueue;
  int64_t mTotalPushedFrames = 0;
  bool mModuleEOF = false;
  int mPScaler = 1;
  int mCurrentOrder = 0;
  int mCurrentRow = 0;
  float mTempo = 0.0f;
  float mSpeed = 0.0f;
  std::array<float, MAX_MODULE_CHANNELS> mChannelVolumes{};

  // What the stream thread has to do with the module
  std::optional<MusicSeek> mSeek;
  std::optional<float> mNewTempo;
  std::optional<int> mNewSpeed;
  int mStartCount = 0; // what was rendered before the song was started again or stopped is not played
  bool mIsStarting = false;

  MusicInfo();
  ~MusicInfo() = default;

  MusicInfo(const MusicInfo &) = delete;
  MusicInfo &operator=(const MusicInfo &) = delete;
};

class MusicInterface {
private:
  MIX_Mixer *mMixer;
  std::map<int, std::shared_ptr<MusicInfo>> mMusicMap;
  double mMasterVolume = 1.0;
  std::mutex mMutex;
  std::mutex mThreadMutex;
  std::condition_variable mStreamCV;
  std::atomic<bool> mRunning;
  std::thread mStreamThread;

  void EnsureStreamThreadStarted();
  void StreamLoop();
  void ApplyVolumeLocked(MusicInfo *theInfo) const;

  // What the stream thread renders of a song at once.
  struct RenderTask {
    std::shared_ptr<MusicInfo> mInfo;
    int mStartCount;
    std::optional<MusicSeek> mSeek;
    std::optional<float> mNewTempo;
    std::optional<int> mNewSpeed;
    std::array<float, MAX_MODULE_CHANNELS> mChannelVolumes;
    int mNumChunks;

    std::vector<int16_t> mPcm;
    std::vector<MusicChunkPos> mPositions; // the frames are those of the task
    bool mModuleEOF = false;
    float mTempo = 0.0f;
    float mSpeed = 0.0f;

    RenderTask(std::shared_ptr<MusicInfo> theInfo, int theNumChunks);
    void Run();
  };
  std::vector<RenderTask> GetRenderTasksLocked();
  static void FinishRenderTaskLocked(const RenderTask &theTask);
  static void UpdateTrackerPositionLocked(MusicInfo *theInfo);
  static void ClearTrackerStreamLocked(MusicInfo *theInfo);
  bool StartTrackerPlaybackLocked(MusicInfo *theInfo, int theOrder, int theRow, bool theNoLoop);
  MusicInfo *GetTrackerInfoLocked(int theSongId);
  void StartStaticPlaybackLocked(MusicInfo *theInfo, int theByteOffset, bool theNoLoop);
  static void StopTrackLocked(MusicInfo *theInfo);

public:
  explicit MusicInterface(MIX_Mixer *theMixer);
  ~MusicInterface();
  void ShutdownThread();

  bool LoadMusic(int theSongId, const std::string &theFileName);
  void PlayMusic(int theSongId, int theOffset = 0, bool theNoLoop = false);
  void StopMusic(int theSongId);
  void StopAllMusic();
  void UnloadMusic(int theSongId);
  void UnloadAllMusic();
  void PauseAllMusic();
  void ResumeAllMusic();
  void PauseMusic(int theSongId);
  void ResumeMusic(int theSongId);
  void FadeIn(int theSongId, int theOffset = -1, double theSpeed = 0.002, bool theNoLoop = false);
  void FadeOut(int theSongId, bool theStopSong = true, double theSpeed = 0.004);
  void FadeOutAll(bool theStopSong = true, double theSpeed = 0.004);
  void SetSongVolume(int theSongId, double theVolume);
  void SetSongMaxVolume(int theSongId, double theMaxVolume);
  bool IsPlaying(int theSongId);
  void SetVolume(double theVolume);
  void SetMusicAmplify(int theSongId, double theAmp);
  void Update();

  bool IsMusicLoaded(int theSongId);
  bool IsStream(int theSongId);
  // Whether a module was told to play, but the stream thread has not got to it
  bool IsStarting(int theSongId);
  int GetMusicOrder(int theSongId);
  int GetMusicPosition(int theSongId);
  void SetMusicOrder(int theSongId, int theOrder, int theRow = 0);
  void SetMusicPosition(int theSongId, int theBytePos);
  void SetMusicChannelVolume(int theSongId, int theChannel, float theVolume);
  void SetMusicPScaler(int theSongId, int theScaler);
  float GetMusicBPM(int theSongId);
  void SetMusicBPM(int theSongId, float theBPM);
  float GetMusicSpeed(int theSongId);
  void SetMusicSpeed(int theSongId, float theSpeed);
  void PlayMusicFromOffset(int theSongId, int theOffset, double theVolume, bool theNoLoop = false);
};

} // namespace Sexy
