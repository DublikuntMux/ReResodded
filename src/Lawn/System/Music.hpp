#pragma once

#include <future>
#include <string>

#include "SexyAppFramework/EnumUtils.hpp"

class SaveContext;
class LawnApp;
namespace Sexy {
class MusicInterface;
};

enum class MusicTune : int {
  MUSIC_TUNE_NONE = -1,
  MUSIC_TUNE_DAY_GRASSWALK = 1,
  MUSIC_TUNE_NIGHT_MOONGRAINS = 2,
  MUSIC_TUNE_POOL_WATERYGRAVES = 3,
  MUSIC_TUNE_FOG_RIGORMORMIST = 4,
  MUSIC_TUNE_ROOF_GRAZETHEROOF = 5,
  MUSIC_TUNE_CHOOSE_YOUR_SEEDS = 6,
  MUSIC_TUNE_TITLE_CRAZY_DAVE_MAIN_THEME = 7,
  MUSIC_TUNE_ZEN_GARDEN = 8,
  MUSIC_TUNE_PUZZLE_CEREBRAWL = 9,
  MUSIC_TUNE_MINIGAME_LOONBOON = 10,
  MUSIC_TUNE_CONVEYER = 11,
  MUSIC_TUNE_FINAL_BOSS_BRAINIAC_MANIAC = 12,
  MUSIC_TUNE_CREDITS_ZOMBIES_ON_YOUR_LAWN = 13,
  NUM_MUSIC_TUNES = 14,
};

enum class MusicFile : int {
  MUSIC_FILE_NONE = -1,
  MUSIC_FILE_MAIN_MUSIC = 1,
  MUSIC_FILE_DRUMS = 2,
  MUSIC_FILE_HIHATS = 3,
  MUSIC_FILE_CREDITS_ZOMBIES_ON_YOUR_LAWN = 4,
  NUM_MUSIC_FILES = 5,
};

enum class MusicBurstState : int {
  MUSIC_BURST_OFF,
  MUSIC_BURST_STARTING,
  MUSIC_BURST_ON,
  MUSIC_BURST_FINISHING,
};

enum class MusicDrumsState : int {
  MUSIC_DRUMS_OFF,
  MUSIC_DRUMS_ON_QUEUED,
  MUSIC_DRUMS_ON,
  MUSIC_DRUMS_OFF_QUEUED,
  MUSIC_DRUMS_FADING,
};

// MUSIC_BURST_ADDON = Simple addon onto the main theme
// MUSIC_BURST_REPLACE = Mute the main track. Play the drums instead
enum class MusicBurstType : int {
  MUSIC_BURST_INVALID = -1,
  MUSIC_BURST_ADDON = 1,
  MUSIC_BURST_REPLACE = 2,
};

class Music {
public:
  LawnApp *mApp;
  Sexy::MusicInterface *mMusicInterface;
  MusicTune mCurMusicTune = MusicTune::MUSIC_TUNE_NONE;
  MusicFile mCurMusicFileMain = MusicFile::MUSIC_FILE_NONE;
  MusicFile mCurMusicFileDrums = MusicFile::MUSIC_FILE_NONE;
  MusicFile mCurMusicFileHihats = MusicFile::MUSIC_FILE_NONE;
  MusicBurstType mBurstOverride = MusicBurstType::MUSIC_BURST_INVALID;
  float mBaseBPM = 155;
  float mBaseModSpeed = 3;
  MusicBurstState mMusicBurstState = MusicBurstState::MUSIC_BURST_OFF;
  int mBurstStateCounter = 0;
  MusicDrumsState mMusicDrumsState = MusicDrumsState::MUSIC_DRUMS_OFF;
  int mQueuedDrumTrackPackedOrder = -1;
  int mDrumsStateCounter = 0;
  int mPauseOffset = 0;
  int mPauseOffsetDrums = 0;
  bool mPaused = false;
  bool mMusicDisabled = false;
  int mFadeOutCounter = 0;
  int mFadeOutDuration = 0;
  int mQueuedDrumTrackPosition = -1;
  Sexy::EnumArray<float, MusicFile::NUM_MUSIC_FILES> mLastSongVolume{};
  Sexy::EnumArray<int, MusicFile::NUM_MUSIC_FILES> mLastSyncedBPM{};

  explicit Music(LawnApp *theApp);

  void ResetCachedAudioState();
  void SetSongVolumeCached(MusicFile theMusicFile, float theVolume);

  void WaitForSongs() const;
  void MusicUpdate();
  void StopAllMusic();
  void PlayMusic(MusicTune theMusicTune, int theOffset = -1, int theDrumsOffset = -1);
  void StartGameMusic();
  bool LoadSong(MusicFile theMusicFile, const std::string &theFileName) const;
  void MusicResync();
  void UpdateMusicBurst();
  void UpdateBurstTracker();
  void UpdateBurstAudio();
  void StartBurst();
  void GameMusicPause(bool thePause);
  void PlayFromOffset(MusicFile theMusicFile, int theOffset, double theVolume) const;
  void MusicResyncChannel(MusicFile theMusicFileToMatch, MusicFile theMusicFileToSync);
  bool TodLoadMusic(MusicFile theMusicFile, const std::string &theFileName) const;
  void MusicTitleScreenInit();
  void MakeSureMusicIsPlaying(MusicTune theMusicTune);
  void FadeOut(int theFadeOutDuration);
  void SetupMusicFileForTune(MusicFile theMusicFile, MusicTune theMusicTune) const;
  int GetMusicOrder(MusicFile theMusicFile) const;
  int GetMusicPosition(MusicFile theMusicFile) const;
  void MusicLoadCreditsSong();
  static bool IsTrackerMusic(MusicTune theMusicTune);
  static MusicBurstType GetMusicBurstType(MusicTune theMusicTune);

  void Sync(SaveContext &theContext);

private:
  struct SongLoading {
    std::shared_future<bool> mResult;
    bool mIsFinished = false;
  };
  SongLoading mTitleSongLoading;
  SongLoading mLevelSongsLoading;
  bool mNeedsBaseTempo = false;

  void UpdateLoading();
  void UpdateBaseTempo();

  struct BurstVolumes {
    float mMain = 1.0f;
    float mHihats = 0.0f;
    float mDrums = 0.0f;
  };

  BurstVolumes UpdateBurstState(MusicBurstType theBurstScheme, int theMainTrackPosition, int &theQueuedDrumTrackPosition);
  void UpdateBurstStarting(MusicBurstType theBurstScheme, int theMainTrackPosition, int &theQueuedDrumTrackPosition, BurstVolumes &theVolumes);
  void FinishBurst(MusicBurstType theBurstScheme, int theMainTrackPosition, int &theQueuedDrumTrackPosition);
  float UpdateFadingDrums(MusicBurstType theBurstScheme);
  void SetBurstVolumes(MusicBurstType theBurstScheme, const BurstVolumes &theVolumes);
};
