#include "MusicInterface.hpp"

#include <algorithm>
#include <array>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <thread>
#include <utility>
#include <vector>

#include <libopenmpt/libopenmpt.hpp>
#include <libopenmpt/libopenmpt_ext.hpp>

#include "Common.hpp"
#include <PakInterface.hpp>

using namespace Sexy;

MusicInfo::MusicInfo() {
  mChannelVolumes.fill(1.0f);
}

namespace {
struct ActiveMusicRegistry {
  std::mutex mMutex;
  std::vector<MusicInterface *> mInstances;

  ~ActiveMusicRegistry() {
    std::vector<MusicInterface *> aCopy;
    {
      std::scoped_lock const aLock(mMutex);
      aCopy = mInstances;
    }
    for (auto *aInst : aCopy) {
      aInst->StopAllMusic();
      aInst->ShutdownThread();
    }
  }
};

ActiveMusicRegistry &GetActiveMusicRegistry() {
  static ActiveMusicRegistry aRegistry;
  return aRegistry;
}
} // namespace

MusicInterface::MusicInterface(MIX_Mixer *theMixer) : mMixer(theMixer), mRunning(false) {
  std::scoped_lock const aLock(GetActiveMusicRegistry().mMutex);
  GetActiveMusicRegistry().mInstances.push_back(this);
}

void MusicInterface::EnsureStreamThreadStarted() {
  std::scoped_lock const aThreadLock(mThreadMutex);
  if (!mRunning.load()) {
    if (mStreamThread.joinable()) {
      mStreamThread.join();
    }
    mRunning.store(true);
    mStreamThread = std::thread(&MusicInterface::StreamLoop, this);
  }
  mStreamCV.notify_one();
}

void MusicInterface::ShutdownThread() {
  std::scoped_lock const aThreadLock(mThreadMutex);
  {
    std::scoped_lock const aLock(mMutex);
    mRunning.store(false);
  }
  mStreamCV.notify_all();
  if (mStreamThread.joinable()) {
    mStreamThread.join();
  }
}

MusicInterface::~MusicInterface() {
  {
    auto &reg = GetActiveMusicRegistry();
    std::scoped_lock const aLock(reg.mMutex);
    reg.mInstances.erase(std::ranges::remove(reg.mInstances, this).begin(), reg.mInstances.end());
  }

  ShutdownThread();
}

void MusicInterface::ApplyVolumeLocked(MusicInfo *theInfo) const {
  if (!theInfo || !theInfo->mTrack) {
    return;
  }
  float const aGain = static_cast<float>(std::clamp(mMasterVolume * theInfo->mVolume * theInfo->mAmplify, 0.0, 1.0));
  MIX_SetTrackGain(theInfo->mTrack.get(), aGain);
}

void MusicInterface::ClearTrackerStreamLocked(MusicInfo *theInfo) {
  if (!theInfo) {
    return;
  }
  if (theInfo->mTrack) {
    MIX_StopTrack(theInfo->mTrack.get(), 0);
  }
  if (theInfo->mAudioStream) {
    SDL_ClearAudioStream(theInfo->mAudioStream.get());
  }
  theInfo->mPosQueue.clear();
  theInfo->mTotalPushedFrames = 0;
  theInfo->mModuleEOF = false;
  theInfo->mStartCount++;
  theInfo->mIsStarting = false;
  theInfo->mSeek.reset();
  theInfo->mNewTempo.reset();
  theInfo->mNewSpeed.reset();
}

MusicInterface::RenderTask::RenderTask(std::shared_ptr<MusicInfo> theInfo, int theNumChunks)
    : mInfo(std::move(theInfo)),
      mStartCount(mInfo->mStartCount),
      mSeek(std::exchange(mInfo->mSeek, std::nullopt)),
      mNewTempo(std::exchange(mInfo->mNewTempo, std::nullopt)),
      mNewSpeed(std::exchange(mInfo->mNewSpeed, std::nullopt)),
      mChannelVolumes(mInfo->mChannelVolumes),
      mNumChunks(theNumChunks) {
}

void MusicInterface::RenderTask::Run() try {
  openmpt::module_ext &aModule = *mInfo->mModule;
  if (mSeek) {
    aModule.set_repeat_count(mSeek->mNoLoop ? 0 : -1);
    if (mSeek->mOrder >= 0) {
      aModule.set_position_order_row(mSeek->mOrder, std::max(mSeek->mRow, 0));
    }
  }
  if (mInfo->mInteractive) {
    const int aNumChannels = std::min(MAX_MODULE_CHANNELS, static_cast<int>(aModule.get_num_channels()));
    for (int aChannel = 0; aChannel < aNumChannels; aChannel++) {
      const bool aIsMuted = mChannelVolumes[aChannel] <= 0.0f;
      if (aIsMuted != mInfo->mInteractive->get_channel_mute_status(aChannel)) {
        mInfo->mInteractive->set_channel_mute_status(aChannel, aIsMuted);
      }
    }
    if (mNewSpeed) {
      mInfo->mInteractive->set_current_speed(*mNewSpeed);
    }
  }
  if (mNewTempo && mInfo->mInteractive3) {
    mInfo->mInteractive3->set_current_tempo2(*mNewTempo);
  }

  int64_t aNumFrames = 0;
  for (int i = 0; i < mNumChunks; i++) {
    const int anOrder = aModule.get_current_order();
    const int aRow = aModule.get_current_row();
    mPcm.resize(static_cast<size_t>(aNumFrames + MusicInfo::STREAM_CHUNK_FRAMES) * MusicInfo::CHANNELS);
    const size_t aFrames = aModule.read_interleaved_stereo(MusicInfo::SAMPLE_RATE, MusicInfo::STREAM_CHUNK_FRAMES, mPcm.data() + aNumFrames * MusicInfo::CHANNELS);
    if (aFrames == 0) {
      mModuleEOF = true;
      break;
    }
    aNumFrames += static_cast<int64_t>(aFrames);
    mPositions.push_back({aNumFrames, anOrder, aRow});
  }
  mPcm.resize(static_cast<size_t>(aNumFrames) * MusicInfo::CHANNELS);
  mTempo = static_cast<float>(aModule.get_current_tempo2());
  mSpeed = static_cast<float>(aModule.get_current_speed());
} catch (const openmpt::exception &) {
  mModuleEOF = true;
}

// What the modules that play need to have rendered, so that enough of them is queued.
std::vector<MusicInterface::RenderTask> MusicInterface::GetRenderTasksLocked() {
  std::vector<RenderTask> aTasks;
  for (const auto &[aSongId, anInfo] : mMusicMap) {
    if (anInfo->mIsStream || !anInfo->mPlaying || anInfo->mPaused || anInfo->mModuleEOF) {
      continue;
    }

    constexpr int CHUNK_BYTES = MusicInfo::STREAM_CHUNK_FRAMES * MusicInfo::FRAME_BYTES;
    const int aQueuedChunks = SDL_GetAudioStreamQueued(anInfo->mAudioStream.get()) / CHUNK_BYTES;
    if (aQueuedChunks < MusicInfo::TARGET_QUEUED_CHUNKS) {
      aTasks.emplace_back(anInfo, MusicInfo::TARGET_QUEUED_CHUNKS - aQueuedChunks);
    }
  }
  return aTasks;
}

void MusicInterface::FinishRenderTaskLocked(const RenderTask &theTask) {
  MusicInfo &anInfo = *theTask.mInfo;
  if (theTask.mStartCount != anInfo.mStartCount) {
    return;
  }

  SDL_PutAudioStreamData(anInfo.mAudioStream.get(), theTask.mPcm.data(), static_cast<int>(theTask.mPcm.size() * sizeof(int16_t)));
  for (const MusicChunkPos &aPosition : theTask.mPositions) {
    anInfo.mPosQueue.push_back({anInfo.mTotalPushedFrames + aPosition.mEndFrame, aPosition.mOrder, aPosition.mRow});
  }
  anInfo.mTotalPushedFrames += static_cast<int64_t>(theTask.mPcm.size() / MusicInfo::CHANNELS);
  anInfo.mModuleEOF = theTask.mModuleEOF;
  anInfo.mTempo = theTask.mTempo;
  anInfo.mSpeed = theTask.mSpeed;
  anInfo.mIsStarting = false;
}

void MusicInterface::UpdateTrackerPositionLocked(MusicInfo *theInfo) {
  if (!theInfo || !theInfo->mAudioStream) {
    return;
  }

  int const aQueuedBytes = SDL_GetAudioStreamQueued(theInfo->mAudioStream.get());
  int64_t const aQueuedFrames = (aQueuedBytes > 0) ? (aQueuedBytes / MusicInfo::FRAME_BYTES) : 0;
  int64_t const aPlayedFrames = std::max<int64_t>(0, theInfo->mTotalPushedFrames - aQueuedFrames);

  while (theInfo->mPosQueue.size() > 1 && theInfo->mPosQueue.front().mEndFrame <= aPlayedFrames) {
    theInfo->mPosQueue.pop_front();
  }

  if (!theInfo->mPosQueue.empty()) {
    theInfo->mCurrentOrder = theInfo->mPosQueue.front().mOrder;
    theInfo->mCurrentRow = theInfo->mPosQueue.front().mRow;
  }
}

// The track plays silence until the stream thread has rendered the song.
bool MusicInterface::StartTrackerPlaybackLocked(MusicInfo *theInfo, int theOrder, int theRow, bool theNoLoop) {
  if (!theInfo || !theInfo->mModule || !theInfo->mTrack || !theInfo->mAudioStream) {
    return false;
  }

  ClearTrackerStreamLocked(theInfo);

  theInfo->mLoop = !theNoLoop;
  theInfo->mSeek = {theOrder, theRow, theNoLoop};
  theInfo->mIsStarting = true;
  if (theOrder >= 0) {
    theInfo->mCurrentOrder = theOrder;
    theInfo->mCurrentRow = std::max(theRow, 0);
  }

  ApplyVolumeLocked(theInfo);

  SDL_PropertiesID const aProps = SDL_CreateProperties();
  SDL_SetBooleanProperty(aProps, MIX_PROP_PLAY_HALT_WHEN_EXHAUSTED_BOOLEAN, false);
  MIX_PlayTrack(theInfo->mTrack.get(), aProps);
  SDL_DestroyProperties(aProps);

  theInfo->mPlaying = true;
  theInfo->mPaused = false;
  return true;
}

void MusicInterface::StartStaticPlaybackLocked(MusicInfo *theInfo, int theByteOffset, bool theNoLoop) {
  if (!theInfo || !theInfo->mTrack || !theInfo->mAudio) {
    return;
  }

  MIX_StopTrack(theInfo->mTrack.get(), 0);
  ApplyVolumeLocked(theInfo);

  SDL_PropertiesID const aProps = SDL_CreateProperties();
  SDL_SetNumberProperty(aProps, MIX_PROP_PLAY_LOOPS_NUMBER, theNoLoop ? 0 : -1);
  if (theByteOffset > 0) {
    int const aFrameBytes = std::max(1, theInfo->mChannels) * static_cast<int>(sizeof(int16_t));
    auto const aStartFrame = static_cast<Sint64>(theByteOffset / aFrameBytes);
    SDL_SetNumberProperty(aProps, MIX_PROP_PLAY_START_FRAME_NUMBER, aStartFrame);
  }
  MIX_PlayTrack(theInfo->mTrack.get(), aProps);
  SDL_DestroyProperties(aProps);

  theInfo->mLoop = !theNoLoop;
  theInfo->mPlaying = true;
  theInfo->mPaused = false;
}

void MusicInterface::StopTrackLocked(MusicInfo *theInfo) {
  if (!theInfo) {
    return;
  }
  theInfo->mPlaying = false;
  theInfo->mPaused = false;
  theInfo->mVolume = 0.0;
  theInfo->mVolumeAdd = 0.0;
  if (theInfo->mIsStream) {
    if (theInfo->mTrack) {
      MIX_StopTrack(theInfo->mTrack.get(), 0);
    }
  } else {
    ClearTrackerStreamLocked(theInfo);
  }
}

void MusicInterface::StreamLoop() {
  std::unique_lock<std::mutex> aLock(mMutex);
  const auto anIsPlayingModule = [](const auto &thePair) {
    const MusicInfo &anInfo = *thePair.second;
    return !anInfo.mIsStream && anInfo.mPlaying && !anInfo.mPaused;
  };
  while (mRunning.load()) {
    mStreamCV.wait(aLock, [&] { return !mRunning.load() || std::ranges::any_of(mMusicMap, anIsPlayingModule); });
    if (!mRunning.load()) {
      break;
    }

    // All songs are rendered before any of them gets to the mixer, so that those that start together are in time.
    std::vector<RenderTask> aTasks = GetRenderTasksLocked();
    aLock.unlock();
    for (RenderTask &aTask : aTasks) {
      aTask.Run();
    }
    aLock.lock();
    for (const RenderTask &aTask : aTasks) {
      FinishRenderTaskLocked(aTask);
    }

    for (const auto &[aSongId, anInfo] : mMusicMap) {
      if (!anIsPlayingModule(std::pair(aSongId, anInfo))) {
        continue;
      }

      UpdateTrackerPositionLocked(anInfo.get());
      if (anInfo->mModuleEOF && SDL_GetAudioStreamQueued(anInfo->mAudioStream.get()) == 0) {
        MIX_StopTrack(anInfo->mTrack.get(), 0);
        anInfo->mPlaying = false;
      }
    }

    mStreamCV.wait_for(aLock, std::chrono::milliseconds(10), [this] { return !mRunning.load(); });
  }
}

bool MusicInterface::LoadMusic(int theSongId, const std::string &theFileName) {
  if (!mMixer) {
    return false;
  }

  std::optional<std::vector<uint8_t>> aFile = gPakInterface.ReadFile(theFileName);
  if (!aFile || aFile->empty() || aFile->size() > INT32_MAX) {
    return false;
  }

  std::vector<uint8_t> &aData = *aFile;
  size_t const aRead = aData.size();
  aData.resize(aRead);

  std::string anExt;
  size_t const aDotPos = theFileName.find_last_of('.');
  if (aDotPos != std::string::npos) {
    anExt = StringToLower(theFileName.substr(aDotPos + 1));
  }

  auto aInfo = std::make_shared<MusicInfo>();
  aInfo->mTrack.reset(MIX_CreateTrack(mMixer));
  if (!aInfo->mTrack) {
    return false;
  }

  if (anExt == "wav" || anExt == "ogg" || anExt == "mp3" || anExt == "flac") {
    SDL_IOStream *aIO = SDL_IOFromConstMem(aData.data(), aData.size());
    if (!aIO) {
      return false;
    }

    aInfo->mAudio.reset(MIX_LoadAudio_IO(mMixer, aIO, true, true));
    if (!aInfo->mAudio) {
      return false;
    }

    SDL_AudioSpec aSpec{};
    if (MIX_GetAudioFormat(aInfo->mAudio.get(), &aSpec)) {
      aInfo->mSampleRate = aSpec.freq > 0 ? aSpec.freq : MusicInfo::SAMPLE_RATE;
      aInfo->mChannels = aSpec.channels > 0 ? aSpec.channels : MusicInfo::CHANNELS;
    }
    MIX_SetTrackAudio(aInfo->mTrack.get(), aInfo->mAudio.get());
    aInfo->mIsStream = true;
  } else {
    try {
      aInfo->mModule = std::make_unique<openmpt::module_ext>(aData);
      aInfo->mInteractive = static_cast<openmpt::ext::interactive *>(
          aInfo->mModule->get_interface(openmpt::ext::interactive_id));
      aInfo->mInteractive3 = static_cast<openmpt::ext::interactive3 *>(
          aInfo->mModule->get_interface(openmpt::ext::interactive3_id));
      aInfo->mModule->set_repeat_count(-1);
      aInfo->mTempo = static_cast<float>(aInfo->mModule->get_current_tempo2());
      aInfo->mSpeed = static_cast<float>(aInfo->mModule->get_current_speed());

      SDL_AudioSpec aSpec{};
      aSpec.format = SDL_AUDIO_S16;
      aSpec.channels = MusicInfo::CHANNELS;
      aSpec.freq = MusicInfo::SAMPLE_RATE;

      aInfo->mAudioStream.reset(SDL_CreateAudioStream(&aSpec, &aSpec));
      if (!aInfo->mAudioStream) {
        return false;
      }

      if (!MIX_SetTrackAudioStream(aInfo->mTrack.get(), aInfo->mAudioStream.get())) {
        return false;
      }

      aInfo->mIsStream = false;
    } catch (...) {
      return false;
    }
  }

  std::scoped_lock const aLock(mMutex);
  mMusicMap[theSongId] = std::move(aInfo);
  return true;
}

void MusicInterface::PlayMusic(int theSongId, int theOffset, bool theNoLoop) {
  bool aStartThread = false;
  {
    std::scoped_lock const aLock(mMutex);
    auto const anItr = mMusicMap.find(theSongId);
    if (anItr == mMusicMap.end()) {
      return;
    }

    MusicInfo *aInfo = anItr->second.get();
    aInfo->mVolume = aInfo->mVolumeCap;
    aInfo->mVolumeAdd = 0.0;
    aInfo->mStopOnFade = theNoLoop;

    if (aInfo->mIsStream) {
      StartStaticPlaybackLocked(aInfo, theOffset > 0 ? theOffset : 0, theNoLoop);
    } else {
      int const aOrder = (theOffset >= 0) ? static_cast<int>(LowWord(theOffset)) : 0;
      int const aRow = (theOffset >= 0) ? static_cast<int>(HighWord(theOffset)) : 0;
      aStartThread = StartTrackerPlaybackLocked(aInfo, aOrder, aRow, theNoLoop);
    }
  }
  if (aStartThread) {
    EnsureStreamThreadStarted();
  }
}

void MusicInterface::PlayMusicFromOffset(int theSongId, int theOffset, double theVolume, bool theNoLoop) {
  bool aStartThread = false;
  {
    std::scoped_lock const aLock(mMutex);
    auto const anItr = mMusicMap.find(theSongId);
    if (anItr == mMusicMap.end()) {
      return;
    }

    MusicInfo *aInfo = anItr->second.get();
    aInfo->mVolume = aInfo->mVolumeCap * theVolume;
    aInfo->mVolumeAdd = 0.0;
    aInfo->mStopOnFade = false;

    if (aInfo->mIsStream) {
      StartStaticPlaybackLocked(aInfo, theOffset > 0 ? theOffset : 0, theNoLoop);
    } else {
      int const aOrder = (theOffset >= 0) ? static_cast<int>(LowWord(theOffset)) : 0;
      int const aRow = (theOffset >= 0) ? static_cast<int>(HighWord(theOffset)) : 0;
      aStartThread = StartTrackerPlaybackLocked(aInfo, aOrder, aRow, theNoLoop);
    }
  }
  if (aStartThread) {
    EnsureStreamThreadStarted();
  }
}

void MusicInterface::StopMusic(int theSongId) {
  std::scoped_lock const aLock(mMutex);
  auto const anItr = mMusicMap.find(theSongId);
  if (anItr != mMusicMap.end()) {
    StopTrackLocked(anItr->second.get());
  }
}

void MusicInterface::StopAllMusic() {
  std::scoped_lock const aLock(mMutex);
  for (auto const &aPair : mMusicMap) {
    StopTrackLocked(aPair.second.get());
  }
}

void MusicInterface::UnloadMusic(int theSongId) {
  std::scoped_lock const aLock(mMutex);
  auto const anItr = mMusicMap.find(theSongId);
  if (anItr != mMusicMap.end()) {
    StopTrackLocked(anItr->second.get());
    mMusicMap.erase(anItr);
  }
}

void MusicInterface::UnloadAllMusic() {
  std::scoped_lock const aLock(mMutex);
  for (auto const &aPair : mMusicMap) {
    StopTrackLocked(aPair.second.get());
  }
  mMusicMap.clear();
}

void MusicInterface::PauseMusic(int theSongId) {
  std::scoped_lock const aLock(mMutex);
  auto const anItr = mMusicMap.find(theSongId);
  if (anItr != mMusicMap.end() && anItr->second->mPlaying && anItr->second->mTrack) {
    MIX_PauseTrack(anItr->second->mTrack.get());
    anItr->second->mPaused = true;
  }
}

void MusicInterface::PauseAllMusic() {
  std::scoped_lock const aLock(mMutex);
  for (auto const &aPair : mMusicMap) {
    if (aPair.second->mPlaying && !aPair.second->mPaused && aPair.second->mTrack) {
      MIX_PauseTrack(aPair.second->mTrack.get());
      aPair.second->mPaused = true;
    }
  }
}

void MusicInterface::ResumeMusic(int theSongId) {
  bool aNotify = false;
  {
    std::scoped_lock const aLock(mMutex);
    auto const anItr = mMusicMap.find(theSongId);
    if (anItr != mMusicMap.end() && anItr->second->mPaused && anItr->second->mTrack) {
      MIX_ResumeTrack(anItr->second->mTrack.get());
      anItr->second->mPaused = false;
      if (!anItr->second->mIsStream && anItr->second->mPlaying) {
        aNotify = true;
      }
    }
  }
  if (aNotify) {
    mStreamCV.notify_one();
  }
}

void MusicInterface::ResumeAllMusic() {
  bool aNotify = false;
  {
    std::scoped_lock const aLock(mMutex);
    for (auto const &aPair : mMusicMap) {
      if (aPair.second->mPaused && aPair.second->mTrack) {
        MIX_ResumeTrack(aPair.second->mTrack.get());
        aPair.second->mPaused = false;
        if (!aPair.second->mIsStream && aPair.second->mPlaying) {
          aNotify = true;
        }
      }
    }
  }
  if (aNotify) {
    mStreamCV.notify_one();
  }
}

void MusicInterface::FadeIn(int theSongId, int theOffset, double theSpeed, bool theNoLoop) {
  bool aStartThread = false;
  {
    std::scoped_lock const aLock(mMutex);
    auto const anItr = mMusicMap.find(theSongId);
    if (anItr == mMusicMap.end()) {
      return;
    }

    MusicInfo *aInfo = anItr->second.get();
    aInfo->mVolumeAdd = theSpeed;
    aInfo->mStopOnFade = theNoLoop;

    if (aInfo->mIsStream) {
      StartStaticPlaybackLocked(aInfo, theOffset > 0 ? theOffset : 0, theNoLoop);
    } else {
      int const aOrder = (theOffset >= 0) ? static_cast<int>(LowWord(theOffset)) : -1;
      int const aRow = (theOffset >= 0) ? static_cast<int>(HighWord(theOffset)) : 0;
      aStartThread = StartTrackerPlaybackLocked(aInfo, aOrder, aRow, theNoLoop);
    }
  }
  if (aStartThread) {
    EnsureStreamThreadStarted();
  }
}

void MusicInterface::FadeOut(int theSongId, bool theStopSong, double theSpeed) {
  std::scoped_lock const aLock(mMutex);
  auto const anItr = mMusicMap.find(theSongId);
  if (anItr != mMusicMap.end()) {
    MusicInfo *aInfo = anItr->second.get();
    if (aInfo->mVolume != 0.0) {
      aInfo->mVolumeAdd = -theSpeed;
    }
    aInfo->mStopOnFade = theStopSong;
  }
}

void MusicInterface::FadeOutAll(bool theStopSong, double theSpeed) {
  std::scoped_lock const aLock(mMutex);
  for (auto const &aPair : mMusicMap) {
    MusicInfo *aInfo = aPair.second.get();
    if (aInfo->mPlaying && aInfo->mVolume != 0.0) {
      aInfo->mVolumeAdd = -theSpeed;
      aInfo->mStopOnFade = theStopSong;
    }
  }
}

void MusicInterface::SetVolume(double theVolume) {
  std::scoped_lock const aLock(mMutex);
  mMasterVolume = std::clamp(theVolume, 0.0, 1.0);
  for (auto const &aPair : mMusicMap) {
    ApplyVolumeLocked(aPair.second.get());
  }
}

void MusicInterface::SetSongVolume(int theSongId, double theVolume) {
  std::scoped_lock const aLock(mMutex);
  auto const anItr = mMusicMap.find(theSongId);
  if (anItr != mMusicMap.end()) {
    anItr->second->mVolume = theVolume;
    ApplyVolumeLocked(anItr->second.get());
  }
}

void MusicInterface::SetSongMaxVolume(int theSongId, double theMaxVolume) {
  std::scoped_lock const aLock(mMutex);
  auto const anItr = mMusicMap.find(theSongId);
  if (anItr != mMusicMap.end()) {
    anItr->second->mVolumeCap = theMaxVolume;
    anItr->second->mVolume = std::min(anItr->second->mVolume, theMaxVolume);
    ApplyVolumeLocked(anItr->second.get());
  }
}

bool MusicInterface::IsPlaying(int theSongId) {
  std::scoped_lock const aLock(mMutex);
  auto const anItr = mMusicMap.find(theSongId);
  if (anItr == mMusicMap.end() || !anItr->second->mTrack) {
    return false;
  }

  if (anItr->second->mIsStream) {
    return MIX_TrackPlaying(anItr->second->mTrack.get());
  }

  return anItr->second->mPlaying && !anItr->second->mPaused;
}

void MusicInterface::SetMusicAmplify(int theSongId, double theAmp) {
  std::scoped_lock const aLock(mMutex);
  auto const anItr = mMusicMap.find(theSongId);
  if (anItr != mMusicMap.end()) {
    anItr->second->mAmplify = std::max(0.0, theAmp * 2.0);
    ApplyVolumeLocked(anItr->second.get());
  }
}

void MusicInterface::Update() {
  std::scoped_lock const aLock(mMutex);
  for (auto const &aPair : mMusicMap) {
    MusicInfo *aInfo = aPair.second.get();
    if (aInfo->mVolumeAdd != 0.0) {
      aInfo->mVolume += aInfo->mVolumeAdd;
      if (aInfo->mVolume > aInfo->mVolumeCap) {
        aInfo->mVolume = aInfo->mVolumeCap;
        aInfo->mVolumeAdd = 0.0;
      } else if (aInfo->mVolume < 0.0) {
        aInfo->mVolume = 0.0;
        aInfo->mVolumeAdd = 0.0;
        if (aInfo->mStopOnFade) {
          StopTrackLocked(aInfo);
        }
      }
      ApplyVolumeLocked(aInfo);
    }
  }
}

bool MusicInterface::IsMusicLoaded(int theSongId) {
  std::scoped_lock const aLock(mMutex);
  return mMusicMap.contains(theSongId);
}

bool MusicInterface::IsStream(int theSongId) {
  std::scoped_lock const aLock(mMutex);
  auto const anItr = mMusicMap.find(theSongId);
  if (anItr != mMusicMap.end()) {
    return anItr->second->mIsStream;
  }
  return false;
}

MusicInfo *MusicInterface::GetTrackerInfoLocked(int theSongId) {
  auto const anItr = mMusicMap.find(theSongId);
  return anItr != mMusicMap.end() && anItr->second->mModule ? anItr->second.get() : nullptr;
}

bool MusicInterface::IsStarting(int theSongId) {
  std::scoped_lock const aLock(mMutex);
  const MusicInfo *aInfo = GetTrackerInfoLocked(theSongId);
  return aInfo != nullptr && aInfo->mIsStarting;
}

int MusicInterface::GetMusicOrder(int theSongId) {
  std::scoped_lock const aLock(mMutex);
  const MusicInfo *aInfo = GetTrackerInfoLocked(theSongId);
  return aInfo ? static_cast<int>(MakeLong(aInfo->mCurrentOrder, aInfo->mCurrentRow * aInfo->mPScaler)) : -1;
}

int MusicInterface::GetMusicPosition(int theSongId) {
  std::scoped_lock const aLock(mMutex);
  auto const anItr = mMusicMap.find(theSongId);
  if (anItr == mMusicMap.end() || !anItr->second->mTrack) {
    return -1;
  }

  Sint64 const aFrames = MIX_GetTrackPlaybackPosition(anItr->second->mTrack.get());
  if (aFrames < 0) {
    return -1;
  }
  int const aFrameBytes = std::max(1, anItr->second->mChannels) * static_cast<int>(sizeof(int16_t));
  return static_cast<int>(aFrames * aFrameBytes);
}

void MusicInterface::SetMusicOrder(int theSongId, int theOrder, int theRow) {
  {
    std::scoped_lock const aLock(mMutex);
    MusicInfo *aInfo = GetTrackerInfoLocked(theSongId);
    if (aInfo == nullptr || !aInfo->mPlaying) {
      return;
    }
    StartTrackerPlaybackLocked(aInfo, theOrder, theRow, !aInfo->mLoop);
  }
  EnsureStreamThreadStarted();
}

void MusicInterface::SetMusicPosition(int theSongId, int theBytePos) {
  std::scoped_lock const aLock(mMutex);
  auto const anItr = mMusicMap.find(theSongId);
  if (anItr != mMusicMap.end() && anItr->second->mIsStream && anItr->second->mTrack) {
    int const aFrameBytes = std::max(1, anItr->second->mChannels) * static_cast<int>(sizeof(int16_t));
    Sint64 const aFrames = static_cast<Sint64>(std::max(0, theBytePos) / aFrameBytes);
    MIX_SetTrackPlaybackPosition(anItr->second->mTrack.get(), aFrames);
  }
}

void MusicInterface::SetMusicChannelVolume(int theSongId, int theChannel, float theVolume) {
  std::scoped_lock const aLock(mMutex);
  MusicInfo *aInfo = GetTrackerInfoLocked(theSongId);
  if (aInfo != nullptr && theChannel >= 0 && theChannel < MAX_MODULE_CHANNELS) {
    aInfo->mChannelVolumes[theChannel] = theVolume;
  }
}

void MusicInterface::SetMusicPScaler(int theSongId, int theScaler) {
  std::scoped_lock const aLock(mMutex);
  auto const anItr = mMusicMap.find(theSongId);
  if (anItr != mMusicMap.end()) {
    anItr->second->mPScaler = std::max(1, theScaler);
  }
}

float MusicInterface::GetMusicBPM(int theSongId) {
  std::scoped_lock const aLock(mMutex);
  const MusicInfo *aInfo = GetTrackerInfoLocked(theSongId);
  return aInfo ? aInfo->mTempo : 0.0f;
}

void MusicInterface::SetMusicBPM(int theSongId, float theBPM) {
  std::scoped_lock const aLock(mMutex);
  MusicInfo *aInfo = GetTrackerInfoLocked(theSongId);
  if (aInfo != nullptr && theBPM >= 32.0f && theBPM <= 512.0f) {
    aInfo->mNewTempo = theBPM;
  }
}

float MusicInterface::GetMusicSpeed(int theSongId) {
  std::scoped_lock const aLock(mMutex);
  const MusicInfo *aInfo = GetTrackerInfoLocked(theSongId);
  return aInfo ? aInfo->mSpeed : 0.0f;
}

void MusicInterface::SetMusicSpeed(int theSongId, float theSpeed) {
  std::scoped_lock const aLock(mMutex);
  MusicInfo *aInfo = GetTrackerInfoLocked(theSongId);
  const int aSpeed = static_cast<int>(theSpeed);
  if (aInfo != nullptr && aSpeed >= 1 && aSpeed <= 65535) {
    aInfo->mNewSpeed = aSpeed;
  }
}
