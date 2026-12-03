#include "System/Music.hpp"

#include <algorithm>
#include <array>
#include <chrono>
#include <cstdint>
#include <cstdlib>
#include <future>
#include <optional>
#include <string>

#include "Common/ConstEnums.hpp"
#include "Gameplay/Board.hpp"
#include "LawnApp.hpp"
#include "SexyAppFramework/Common.hpp"
#include "SexyAppFramework/MusicInterface.hpp"
#include "TodLib/TodCommon.hpp"
#include "TodLib/TodDebug.hpp"

using namespace Sexy;

Music::Music(LawnApp *theApp) : mApp(theApp), mMusicInterface(theApp->mMusicInterface.get()) {
  ResetCachedAudioState();
}

void Music::ResetCachedAudioState() {
  for (int i = 0; i < static_cast<int>(MusicFile::NUM_MUSIC_FILES); i++) {
    mLastSongVolume[i] = -1.0f;
    mLastSyncedBPM[i] = -1;
  }
}

void Music::SetSongVolumeCached(MusicFile theMusicFile, float theVolume) {
  int const anIdx = static_cast<int>(theMusicFile);
  if (anIdx < 0 || anIdx >= static_cast<int>(MusicFile::NUM_MUSIC_FILES)) {
    return;
  }
  if (mLastSongVolume[anIdx] == theVolume) {
    return;
  }
  mLastSongVolume[anIdx] = theVolume;
  mMusicInterface->SetSongVolume(anIdx, theVolume);
}

bool Music::TodLoadMusic(MusicFile theMusicFile, const std::string &theFileName) const {
  if (mMusicInterface == nullptr) {
    return false;
  }
  return mMusicInterface->LoadMusic(static_cast<int>(theMusicFile), theFileName);
}

void Music::SetupMusicFileForTune(MusicFile theMusicFile, MusicTune theMusicTune) const {
  int aTrackCount = 0;
  int aTrackStart1 = -1;
  int aTrackEnd1 = -1;
  int aTrackStart2 = -1;
  int aTrackEnd2 = -1;

  switch (theMusicTune) {
  case MusicTune::MUSIC_TUNE_DAY_GRASSWALK:
    switch (theMusicFile) {
    case MusicFile::MUSIC_FILE_MAIN_MUSIC:
      aTrackCount = 29;
      aTrackStart1 = 0;
      aTrackEnd1 = 23;
      break;
    case MusicFile::MUSIC_FILE_HIHATS:
      aTrackCount = 29;
      aTrackStart1 = 27;
      aTrackEnd1 = 27;
      break;
    case MusicFile::MUSIC_FILE_DRUMS:
      aTrackCount = 29;
      aTrackStart1 = 24;
      aTrackEnd1 = 26;
      break;
    default:
      break;
    }
    break;
  case MusicTune::MUSIC_TUNE_POOL_WATERYGRAVES:
    switch (theMusicFile) {
    case MusicFile::MUSIC_FILE_MAIN_MUSIC:
      aTrackCount = 29;
      aTrackStart1 = 0;
      aTrackEnd1 = 17;
      break;
    case MusicFile::MUSIC_FILE_HIHATS:
      aTrackCount = 29;
      aTrackStart1 = 18;
      aTrackEnd1 = 24;
      aTrackStart2 = 29;
      aTrackEnd2 = 29;
      break;
    case MusicFile::MUSIC_FILE_DRUMS:
      aTrackCount = 29;
      aTrackStart1 = 18;
      aTrackEnd1 = 28;
      break;
    default:
      break;
    }
    break;
  case MusicTune::MUSIC_TUNE_FOG_RIGORMORMIST:
    switch (theMusicFile) {
    case MusicFile::MUSIC_FILE_MAIN_MUSIC:
      aTrackCount = 29;
      aTrackStart1 = 0;
      aTrackEnd1 = 15;
      break;
    case MusicFile::MUSIC_FILE_HIHATS:
      aTrackCount = 29;
      aTrackStart1 = 23;
      aTrackEnd1 = 23;
      break;
    case MusicFile::MUSIC_FILE_DRUMS:
      aTrackCount = 29;
      aTrackStart1 = 16;
      aTrackEnd1 = 22;
      break;
    default:
      break;
    }
    break;
  case MusicTune::MUSIC_TUNE_ROOF_GRAZETHEROOF:
    switch (theMusicFile) {
    case MusicFile::MUSIC_FILE_MAIN_MUSIC:
      aTrackCount = 29;
      aTrackStart1 = 0;
      aTrackEnd1 = 17;
      break;
    case MusicFile::MUSIC_FILE_HIHATS:
      aTrackCount = 29;
      aTrackStart1 = 21;
      aTrackEnd1 = 21;
      break;
    case MusicFile::MUSIC_FILE_DRUMS:
      aTrackCount = 29;
      aTrackStart1 = 18;
      aTrackEnd1 = 20;
      break;
    default:
      break;
    }
    break;
  default:
    if (theMusicFile == MusicFile::MUSIC_FILE_MAIN_MUSIC || theMusicFile == MusicFile::MUSIC_FILE_DRUMS || theMusicFile == MusicFile::MUSIC_FILE_HIHATS) {
      aTrackCount = 29;
      aTrackStart1 = 0;
      aTrackEnd1 = 29;
    }
    break;
  }

  for (int aTrack = 0; aTrack <= 29; aTrack++) {
    float aVolume = 0.0f;
    if (aTrack <= aTrackCount &&
        ((aTrack >= aTrackStart1 && aTrack <= aTrackEnd1) || (aTrack >= aTrackStart2 && aTrack <= aTrackEnd2))) {
      aVolume = 1.0f;
    }
    mMusicInterface->SetMusicChannelVolume(static_cast<int>(theMusicFile), aTrack, aVolume);
  }
}

bool Music::LoadSong(MusicFile theMusicFile, const std::string &theFileName) const {
  TodHesitationBracket const aPreloadSong("Preload Song: {}", theFileName);
  if (!TodLoadMusic(theMusicFile, theFileName)) {
    TodTrace("[LawnProject] - music failed to load\n");
    return false;
  }
  mMusicInterface->SetMusicPScaler(static_cast<int>(theMusicFile), 4);
  return true;
}

// Decodes the songs while everything else is loaded. The music of the title screen starts when it is there.
void Music::MusicTitleScreenInit() {
  mTitleSongLoading.mResult = std::async(std::launch::async, [this] {
    return LoadSong(MusicFile::MUSIC_FILE_MAIN_MUSIC, "sounds/mainmusic.mo3");
  });
  mLevelSongsLoading.mResult = std::async(std::launch::async, [this] {
    return LoadSong(MusicFile::MUSIC_FILE_DRUMS, "sounds/mainmusic.mo3") &&
           LoadSong(MusicFile::MUSIC_FILE_HIHATS, "sounds/mainmusic_hihats.mo3");
  });
}

// Called on the loading thread
void Music::WaitForSongs() const {
  std::shared_future(mLevelSongsLoading.mResult).wait();
  std::shared_future(mTitleSongLoading.mResult).wait();
}

void Music::UpdateLoading() {
  const auto aFinish = [this](SongLoading &theLoading) {
    if (theLoading.mIsFinished || !theLoading.mResult.valid() || theLoading.mResult.wait_for(std::chrono::seconds(0)) != std::future_status::ready) {
      return false;
    }
    theLoading.mIsFinished = true;
    mMusicDisabled |= !theLoading.mResult.get();
    return true;
  };
  aFinish(mLevelSongsLoading);
  if (aFinish(mTitleSongLoading) && mCurMusicTune == MusicTune::MUSIC_TUNE_NONE) {
    MakeSureMusicIsPlaying(MusicTune::MUSIC_TUNE_TITLE_CRAZY_DAVE_MAIN_THEME);
  }
}

void Music::MusicLoadCreditsSong() {
  if (!mMusicInterface->IsMusicLoaded(static_cast<int>(MusicFile::MUSIC_FILE_CREDITS_ZOMBIES_ON_YOUR_LAWN))) {
    mMusicDisabled |= !LoadSong(MusicFile::MUSIC_FILE_CREDITS_ZOMBIES_ON_YOUR_LAWN, "sounds/ZombiesOnYourLawn.ogg");
  }
}

void Music::StopAllMusic() {
  if (mMusicInterface != nullptr) {
    if (mCurMusicFileMain != MusicFile::MUSIC_FILE_NONE) {
      mMusicInterface->StopMusic(static_cast<int>(mCurMusicFileMain));
    }
    if (mCurMusicFileDrums != MusicFile::MUSIC_FILE_NONE) {
      mMusicInterface->StopMusic(static_cast<int>(mCurMusicFileDrums));
    }
    if (mCurMusicFileHihats != MusicFile::MUSIC_FILE_NONE) {
      mMusicInterface->StopMusic(static_cast<int>(mCurMusicFileHihats));
    }
  }

  mCurMusicTune = MusicTune::MUSIC_TUNE_NONE;
  mCurMusicFileMain = MusicFile::MUSIC_FILE_NONE;
  mCurMusicFileDrums = MusicFile::MUSIC_FILE_NONE;
  mCurMusicFileHihats = MusicFile::MUSIC_FILE_NONE;
  mQueuedDrumTrackPackedOrder = -1;
  mQueuedDrumTrackPosition = -1;
  mMusicDrumsState = MusicDrumsState::MUSIC_DRUMS_OFF;
  mMusicBurstState = MusicBurstState::MUSIC_BURST_OFF;
  mPauseOffset = 0;
  mPauseOffsetDrums = 0;
  mPaused = false;
  mFadeOutCounter = 0;
  ResetCachedAudioState();
}

void Music::PlayFromOffset(MusicFile theMusicFile, int theOffset, double theVolume) const {
  TOD_ASSERT(mMusicInterface->IsMusicLoaded((int)theMusicFile));

  if (mMusicInterface->IsStream(static_cast<int>(theMusicFile))) {
    bool const aNoLoop = theMusicFile == MusicFile::MUSIC_FILE_CREDITS_ZOMBIES_ON_YOUR_LAWN;
    mMusicInterface->PlayMusic(static_cast<int>(theMusicFile), theOffset, aNoLoop);
  } else {
    mMusicInterface->StopMusic(static_cast<int>(theMusicFile));
    SetupMusicFileForTune(theMusicFile, mCurMusicTune);
    mMusicInterface->PlayMusicFromOffset(static_cast<int>(theMusicFile), theOffset, theVolume, false);
  }
}

namespace {

struct TuneDefinition {
  MusicTune mTune;
  MusicFile mMainFile = MusicFile::MUSIC_FILE_MAIN_MUSIC;
  int mOffset;
  bool mHasDrums = false;
  bool mHasHihats = false;
  std::optional<int> mDrumsOffset = std::nullopt; // when the drums don't play along with the main track
};

constexpr auto TUNE_DEFINITIONS = std::to_array<TuneDefinition>({
    {.mTune = MusicTune::MUSIC_TUNE_DAY_GRASSWALK, .mOffset = 0, .mHasDrums = true, .mHasHihats = true},
    {.mTune = MusicTune::MUSIC_TUNE_NIGHT_MOONGRAINS, .mOffset = 0x30, .mHasDrums = true, .mDrumsOffset = 0x5C},
    {.mTune = MusicTune::MUSIC_TUNE_POOL_WATERYGRAVES, .mOffset = 0x5E, .mHasDrums = true, .mHasHihats = true},
    {.mTune = MusicTune::MUSIC_TUNE_FOG_RIGORMORMIST, .mOffset = 0x7D, .mHasDrums = true, .mHasHihats = true},
    {.mTune = MusicTune::MUSIC_TUNE_ROOF_GRAZETHEROOF, .mOffset = 0xB8, .mHasDrums = true, .mHasHihats = true},
    {.mTune = MusicTune::MUSIC_TUNE_CHOOSE_YOUR_SEEDS, .mOffset = 0x7A},
    {.mTune = MusicTune::MUSIC_TUNE_TITLE_CRAZY_DAVE_MAIN_THEME, .mOffset = 0x98},
    {.mTune = MusicTune::MUSIC_TUNE_ZEN_GARDEN, .mOffset = 0xDD},
    {.mTune = MusicTune::MUSIC_TUNE_PUZZLE_CEREBRAWL, .mOffset = 0xB1},
    {.mTune = MusicTune::MUSIC_TUNE_MINIGAME_LOONBOON, .mOffset = 0xA6},
    {.mTune = MusicTune::MUSIC_TUNE_CONVEYER, .mOffset = 0xD4},
    {.mTune = MusicTune::MUSIC_TUNE_FINAL_BOSS_BRAINIAC_MANIAC, .mOffset = 0x9E},
    {.mTune = MusicTune::MUSIC_TUNE_CREDITS_ZOMBIES_ON_YOUR_LAWN, .mMainFile = MusicFile::MUSIC_FILE_CREDITS_ZOMBIES_ON_YOUR_LAWN, .mOffset = 0},
});

} // namespace

void Music::PlayMusic(MusicTune theMusicTune, int theOffset, int theDrumsOffset) {
  if (mMusicDisabled) {
    return;
  }

  ResetCachedAudioState();
  mCurMusicTune = theMusicTune;
  mCurMusicFileMain = MusicFile::MUSIC_FILE_NONE;
  mCurMusicFileDrums = MusicFile::MUSIC_FILE_NONE;
  mCurMusicFileHihats = MusicFile::MUSIC_FILE_NONE;
  bool const aRestartingSong = theOffset != -1;

  const auto *aTune = std::ranges::find(TUNE_DEFINITIONS, theMusicTune, &TuneDefinition::mTune);
  TOD_ASSERT(aTune != TUNE_DEFINITIONS.end());
  if (aTune != TUNE_DEFINITIONS.end()) {
    mCurMusicFileMain = aTune->mMainFile;
    if (aTune->mHasDrums) {
      mCurMusicFileDrums = MusicFile::MUSIC_FILE_DRUMS;
    }
    if (aTune->mHasHihats) {
      mCurMusicFileHihats = MusicFile::MUSIC_FILE_HIHATS;
    }

    if (!aRestartingSong) {
      theOffset = aTune->mOffset;
      theDrumsOffset = aTune->mDrumsOffset.value_or(theOffset);
    } else if (!aTune->mDrumsOffset.has_value()) {
      theDrumsOffset = theOffset;
    }

    PlayFromOffset(mCurMusicFileMain, theOffset, 1.0);
    if (aTune->mHasDrums) {
      PlayFromOffset(mCurMusicFileDrums, theDrumsOffset, 0.0);
    }
    if (aTune->mHasHihats) {
      PlayFromOffset(mCurMusicFileHihats, theOffset, 0.0);
    }
  }

  if (aRestartingSong) {
    for (MusicFile const aMusicFile : {mCurMusicFileMain, mCurMusicFileDrums, mCurMusicFileHihats}) {
      if (aMusicFile != MusicFile::MUSIC_FILE_NONE) {
        mMusicInterface->SetMusicBPM(static_cast<int>(aMusicFile), mBaseBPM);
        mMusicInterface->SetMusicSpeed(static_cast<int>(aMusicFile), mBaseModSpeed);
      }
    }
  }
  mNeedsBaseTempo = !aRestartingSong;
}

// The tempo of a tune is known when it has been started.
void Music::UpdateBaseTempo() {
  if (!mNeedsBaseTempo || mMusicInterface->IsStarting(static_cast<int>(mCurMusicFileMain))) {
    return;
  }
  mNeedsBaseTempo = false;
  mBaseBPM = mMusicInterface->GetMusicBPM(static_cast<int>(mCurMusicFileMain));
  mBaseModSpeed = mMusicInterface->GetMusicSpeed(static_cast<int>(mCurMusicFileMain));
}

int Music::GetMusicOrder(MusicFile theMusicFile) const {
  TOD_ASSERT(theMusicFile != MusicFile::MUSIC_FILE_NONE);
  return mMusicInterface->GetMusicOrder(static_cast<int>(theMusicFile));
}

int Music::GetMusicPosition(MusicFile theMusicFile) const {
  TOD_ASSERT(theMusicFile != MusicFile::MUSIC_FILE_NONE);
  return mMusicInterface->GetMusicPosition(static_cast<int>(theMusicFile));
}

void Music::MusicResyncChannel(MusicFile theMusicFileToMatch, MusicFile theMusicFileToSync) {
  const int aPosToMatch = HighWord(static_cast<uint32_t>(GetMusicOrder(theMusicFileToMatch)));
  const int aPosToSync = HighWord(static_cast<uint32_t>(GetMusicOrder(theMusicFileToSync)));
  int const aDiff = aPosToSync - aPosToMatch;
  if (abs(aDiff) <= 128) {
    int aBPM = static_cast<int>(mBaseBPM);
    if (aDiff > 2) {
      aBPM -= 2;
    } else if (aDiff > 0) {
      aBPM -= 1;
    } else if (aDiff < -2) {
      aBPM += 2;
    } else if (aDiff < 0) {
      aBPM += 1;
    }

    int const anIdx = static_cast<int>(theMusicFileToSync);
    if (anIdx >= 0 && anIdx < static_cast<int>(MusicFile::NUM_MUSIC_FILES) && mLastSyncedBPM[anIdx] != aBPM) {
      mLastSyncedBPM[anIdx] = aBPM;
      mMusicInterface->SetMusicBPM(anIdx, static_cast<float>(aBPM));
    }
  }
}

void Music::MusicResync() {
  if (mCurMusicFileMain != MusicFile::MUSIC_FILE_NONE && !mNeedsBaseTempo) {
    if (mCurMusicFileDrums != MusicFile::MUSIC_FILE_NONE) {
      MusicResyncChannel(mCurMusicFileMain, mCurMusicFileDrums);
    }
    if (mCurMusicFileHihats != MusicFile::MUSIC_FILE_NONE) {
      MusicResyncChannel(mCurMusicFileMain, mCurMusicFileHihats);
    }
  }
}

void Music::StartBurst() {
  if (mApp->mGameMode == GameMode::GAMEMODE_INTRO) { // Intro doesn't have burst
    return;
  }
  if (mMusicBurstState == MusicBurstState::MUSIC_BURST_OFF) {
    mMusicBurstState = MusicBurstState::MUSIC_BURST_STARTING;
    mBurstStateCounter = 400;
  }
}

void Music::FadeOut(int theFadeOutDuration) {
  if (mCurMusicTune != MusicTune::MUSIC_TUNE_NONE) {
    mFadeOutCounter = theFadeOutDuration;
    mFadeOutDuration = theFadeOutDuration;
  }
}

void Music::UpdateMusicBurst() {
  if (mApp->mBoard == nullptr || mApp->mGameMode == GameMode::GAMEMODE_INTRO) {
    return;
  }
  if (IsTrackerMusic(mCurMusicTune)) {
    UpdateBurstTracker();
  } else {
    UpdateBurstAudio();
  }
}

void Music::UpdateBurstTracker() {
  MusicBurstType const aBurstScheme = GetMusicBurstType(mCurMusicTune);
  if (aBurstScheme == MusicBurstType::MUSIC_BURST_INVALID) {
    return;
  }

  int const aPackedOrderMain = GetMusicOrder(mCurMusicFileMain);
  BurstVolumes aVolumes = UpdateBurstState(aBurstScheme, aPackedOrderMain, mQueuedDrumTrackPackedOrder);

  int aDrumsJumpOrder = -1;
  int aOrderMain = 0;
  int aOrderDrum = 0;
  if (aBurstScheme == MusicBurstType::MUSIC_BURST_ADDON) {
    aOrderMain = HighWord(aPackedOrderMain) / 128;
    aOrderDrum = HighWord(mQueuedDrumTrackPackedOrder) / 128;
  } else if (aBurstScheme == MusicBurstType::MUSIC_BURST_REPLACE) {
    aOrderMain = LowWord(aPackedOrderMain);
    aOrderDrum = LowWord(mQueuedDrumTrackPackedOrder);
    if (HighWord(aPackedOrderMain) > 252) {
      aOrderMain++;
    }
    if (HighWord(mQueuedDrumTrackPackedOrder) > 252) {
      aOrderDrum++;
    }
  }

  switch (mMusicDrumsState) {
  case MusicDrumsState::MUSIC_DRUMS_ON_QUEUED:
    if (aOrderMain != aOrderDrum) {
      aVolumes.mDrums = 1.0f;
      mMusicDrumsState = MusicDrumsState::MUSIC_DRUMS_ON;
      if (aBurstScheme == MusicBurstType::MUSIC_BURST_REPLACE) {
        aDrumsJumpOrder = (aOrderMain % 2 == 0) ? 76 : 77;
      }
    }
    break;
  case MusicDrumsState::MUSIC_DRUMS_ON:
    aVolumes.mDrums = 1.0f;
    break;
  case MusicDrumsState::MUSIC_DRUMS_OFF_QUEUED:
    aVolumes.mDrums = 1.0f;
    if (aOrderMain != aOrderDrum && aBurstScheme == MusicBurstType::MUSIC_BURST_ADDON) {
      mMusicDrumsState = MusicDrumsState::MUSIC_DRUMS_FADING;
      mDrumsStateCounter = 50;
    }
    break;
  case MusicDrumsState::MUSIC_DRUMS_FADING:
    aVolumes.mDrums = UpdateFadingDrums(aBurstScheme);
    break;
  default:
    break;
  }

  SetBurstVolumes(aBurstScheme, aVolumes);
  if (aDrumsJumpOrder != -1) {
    mMusicInterface->SetMusicOrder(static_cast<int>(mCurMusicFileDrums), LowWord(aDrumsJumpOrder), 0);
  }
}

void Music::UpdateBurstAudio() {
  MusicBurstType const aBurstScheme = GetMusicBurstType(mCurMusicTune);
  if (aBurstScheme == MusicBurstType::MUSIC_BURST_INVALID) {
    return;
  }

  int const aPosition = GetMusicPosition(mCurMusicFileMain);
  BurstVolumes aVolumes = UpdateBurstState(aBurstScheme, aPosition, mQueuedDrumTrackPosition);

  bool aSeekDrums = false;
  switch (mMusicDrumsState) {
  case MusicDrumsState::MUSIC_DRUMS_ON_QUEUED:
    aVolumes.mDrums = 1.0f;
    mMusicDrumsState = MusicDrumsState::MUSIC_DRUMS_ON;
    aSeekDrums = (aBurstScheme == MusicBurstType::MUSIC_BURST_REPLACE && mQueuedDrumTrackPosition >= 0);
    break;
  case MusicDrumsState::MUSIC_DRUMS_ON:
    aVolumes.mDrums = 1.0f;
    break;
  case MusicDrumsState::MUSIC_DRUMS_OFF_QUEUED:
    aVolumes.mDrums = 1.0f;
    if (aBurstScheme == MusicBurstType::MUSIC_BURST_ADDON) {
      mMusicDrumsState = MusicDrumsState::MUSIC_DRUMS_FADING;
      mDrumsStateCounter = 50;
    }
    break;
  case MusicDrumsState::MUSIC_DRUMS_FADING:
    aVolumes.mDrums = UpdateFadingDrums(aBurstScheme);
    break;
  default:
    break;
  }

  SetBurstVolumes(aBurstScheme, aVolumes);
  if (aSeekDrums) {
    mMusicInterface->SetMusicPosition(static_cast<int>(mCurMusicFileDrums), mQueuedDrumTrackPosition);
  }
}

Music::BurstVolumes Music::UpdateBurstState(MusicBurstType theBurstScheme, int theMainTrackPosition, int &theQueuedDrumTrackPosition) {
  if (mBurstStateCounter > 0) {
    mBurstStateCounter--;
  }
  if (mDrumsStateCounter > 0) {
    mDrumsStateCounter--;
  }

  BurstVolumes aVolumes;
  switch (mMusicBurstState) {
  case MusicBurstState::MUSIC_BURST_OFF:
    if (mApp->mBoard->CountZombiesOnScreen() >= 10 || mBurstOverride == MusicBurstType::MUSIC_BURST_ADDON) {
      StartBurst();
    }
    break;
  case MusicBurstState::MUSIC_BURST_STARTING:
    UpdateBurstStarting(theBurstScheme, theMainTrackPosition, theQueuedDrumTrackPosition, aVolumes);
    break;
  case MusicBurstState::MUSIC_BURST_ON:
    aVolumes.mHihats = 1.0f;
    if (theBurstScheme == MusicBurstType::MUSIC_BURST_REPLACE) {
      aVolumes.mMain = 0.0f;
    }
    if (mBurstStateCounter == 0 &&
        ((mApp->mBoard->CountZombiesOnScreen() < 4 && mBurstOverride == MusicBurstType::MUSIC_BURST_INVALID) || mBurstOverride == MusicBurstType::MUSIC_BURST_REPLACE)) {
      FinishBurst(theBurstScheme, theMainTrackPosition, theQueuedDrumTrackPosition);
    }
    break;
  case MusicBurstState::MUSIC_BURST_FINISHING:
    if (theBurstScheme == MusicBurstType::MUSIC_BURST_ADDON) {
      aVolumes.mHihats = TodAnimateCurveFloat(800, 0, mBurstStateCounter, 1.0f, 0.0f, TodCurves::CURVE_LINEAR);
    } else {
      aVolumes.mMain = TodAnimateCurveFloat(400, 0, mBurstStateCounter, 0.0f, 1.0f, TodCurves::CURVE_LINEAR);
    }
    if (mBurstStateCounter == 0 && mMusicDrumsState == MusicDrumsState::MUSIC_DRUMS_OFF) {
      mMusicBurstState = MusicBurstState::MUSIC_BURST_OFF;
    }
    break;
  }
  return aVolumes;
}

void Music::UpdateBurstStarting(MusicBurstType theBurstScheme, int theMainTrackPosition, int &theQueuedDrumTrackPosition, BurstVolumes &theVolumes) {
  if (theBurstScheme == MusicBurstType::MUSIC_BURST_ADDON) {
    theVolumes.mHihats = TodAnimateCurveFloat(400, 0, mBurstStateCounter, 0.0f, 1.0f, TodCurves::CURVE_LINEAR);
    if (mBurstStateCounter == 100) {
      mMusicDrumsState = MusicDrumsState::MUSIC_DRUMS_ON_QUEUED;
      theQueuedDrumTrackPosition = theMainTrackPosition;
    } else if (mBurstStateCounter == 0) {
      mMusicBurstState = MusicBurstState::MUSIC_BURST_ON;
      mBurstStateCounter = 800;
    }
  } else if (theBurstScheme == MusicBurstType::MUSIC_BURST_REPLACE) {
    if (mMusicDrumsState == MusicDrumsState::MUSIC_DRUMS_OFF) {
      mMusicDrumsState = MusicDrumsState::MUSIC_DRUMS_ON_QUEUED;
      theQueuedDrumTrackPosition = theMainTrackPosition;
      mBurstStateCounter = 400;
    } else if (mMusicDrumsState == MusicDrumsState::MUSIC_DRUMS_ON_QUEUED) {
      mBurstStateCounter = 400;
    } else {
      theVolumes.mMain =
          TodAnimateCurveFloat(400, 0, mBurstStateCounter, 1.0f, 0.0f, TodCurves::CURVE_LINEAR);
      if (mBurstStateCounter == 0) {
        mMusicBurstState = MusicBurstState::MUSIC_BURST_ON;
        mBurstStateCounter = 800;
      }
    }
  }
}

void Music::FinishBurst(MusicBurstType theBurstScheme, int theMainTrackPosition, int &theQueuedDrumTrackPosition) {
  if (theBurstScheme == MusicBurstType::MUSIC_BURST_ADDON) {
    mMusicBurstState = MusicBurstState::MUSIC_BURST_FINISHING;
    mBurstStateCounter = 800;
    mMusicDrumsState = MusicDrumsState::MUSIC_DRUMS_OFF_QUEUED;
    theQueuedDrumTrackPosition = theMainTrackPosition;
  } else if (theBurstScheme == MusicBurstType::MUSIC_BURST_REPLACE) {
    mMusicBurstState = MusicBurstState::MUSIC_BURST_FINISHING;
    mBurstStateCounter = 1100;
    mMusicDrumsState = MusicDrumsState::MUSIC_DRUMS_FADING;
    mDrumsStateCounter = 800;
  }
}

float Music::UpdateFadingDrums(MusicBurstType theBurstScheme) {
  int const aDuration = theBurstScheme == MusicBurstType::MUSIC_BURST_REPLACE ? 800 : 50;
  float const aVolume = TodAnimateCurveFloat(aDuration, 0, mDrumsStateCounter, 1.0f, 0.0f, TodCurves::CURVE_LINEAR);
  if (mDrumsStateCounter == 0) {
    mMusicDrumsState = MusicDrumsState::MUSIC_DRUMS_OFF;
  }
  return aVolume;
}

void Music::SetBurstVolumes(MusicBurstType theBurstScheme, const BurstVolumes &theVolumes) {
  if (theBurstScheme == MusicBurstType::MUSIC_BURST_ADDON) {
    SetSongVolumeCached(mCurMusicFileHihats, theVolumes.mHihats);
  } else {
    SetSongVolumeCached(mCurMusicFileMain, theVolumes.mMain);
  }
  SetSongVolumeCached(mCurMusicFileDrums, theVolumes.mDrums);
}

void Music::MusicUpdate() {
  UpdateLoading();
  UpdateBaseTempo();

  if (mFadeOutCounter > 0) {
    mFadeOutCounter--;
    if (mFadeOutCounter == 0) {
      StopAllMusic();
    } else {
      float const aFadeLevel =
          TodAnimateCurveFloat(mFadeOutDuration, 0, mFadeOutCounter, 1.0f, 0.0f, TodCurves::CURVE_LINEAR);
      mMusicInterface->SetSongVolume(static_cast<int>(mCurMusicFileMain), aFadeLevel);
    }
  }

  if (mApp->mBoard == nullptr || !mApp->mBoard->mPaused) {
    UpdateMusicBurst();
    MusicResync();
  }
}

void Music::MakeSureMusicIsPlaying(MusicTune theMusicTune) {
  if (mCurMusicTune != theMusicTune) {
    StopAllMusic();
    PlayMusic(theMusicTune, -1, -1);
  }
}

void Music::StartGameMusic() {
  TOD_ASSERT(mApp->mBoard);

  const std::optional<MusicTune> aLevelTune = mApp->GetLevelDefinition().mMusic;
  if (aLevelTune == MusicTune::MUSIC_TUNE_NONE) {
    StopAllMusic();
  } else if (aLevelTune) {
    MakeSureMusicIsPlaying(*aLevelTune);
  } else if (mApp->mBoard->mScenery.StageHasFog()) {
    MakeSureMusicIsPlaying(MusicTune::MUSIC_TUNE_FOG_RIGORMORMIST);
  } else if (mApp->mBoard->mScenery.StageIsNight()) {
    MakeSureMusicIsPlaying(MusicTune::MUSIC_TUNE_NIGHT_MOONGRAINS);
  } else if (mApp->mBoard->mScenery.StageHas6Rows()) {
    MakeSureMusicIsPlaying(MusicTune::MUSIC_TUNE_POOL_WATERYGRAVES);
  } else if (mApp->mBoard->mScenery.StageHasRoof()) {
    MakeSureMusicIsPlaying(MusicTune::MUSIC_TUNE_ROOF_GRAZETHEROOF);
  } else {
    MakeSureMusicIsPlaying(MusicTune::MUSIC_TUNE_DAY_GRASSWALK);
  }
}

void Music::GameMusicPause(bool thePause) {
  if (thePause) {
    if (!mPaused && mCurMusicTune != MusicTune::MUSIC_TUNE_NONE) {
      TOD_ASSERT(mMusicInterface->IsMusicLoaded((int)mCurMusicFileMain));

      if (mMusicInterface->IsStream(static_cast<int>(mCurMusicFileMain))) {
        mPauseOffset = mMusicInterface->GetMusicPosition(static_cast<int>(mCurMusicFileMain));

        mMusicInterface->StopMusic(static_cast<int>(mCurMusicFileMain));
        if (mCurMusicFileDrums != MusicFile::MUSIC_FILE_NONE) {
          mPauseOffsetDrums = GetMusicPosition(mCurMusicFileDrums);
          mMusicInterface->StopMusic(static_cast<int>(mCurMusicFileDrums));
        }
        if (mCurMusicFileHihats != MusicFile::MUSIC_FILE_NONE) {
          mMusicInterface->StopMusic(static_cast<int>(mCurMusicFileHihats));
        }
      } else {
        int const aOrderMain = GetMusicOrder(mCurMusicFileMain);
        mPauseOffset = static_cast<int>(MakeLong(LowWord(aOrderMain), HighWord(aOrderMain) / 4));
        mMusicInterface->StopMusic(static_cast<int>(mCurMusicFileMain));

        if (mCurMusicTune == MusicTune::MUSIC_TUNE_DAY_GRASSWALK ||
            mCurMusicTune == MusicTune::MUSIC_TUNE_POOL_WATERYGRAVES ||
            mCurMusicTune == MusicTune::MUSIC_TUNE_FOG_RIGORMORMIST ||
            mCurMusicTune == MusicTune::MUSIC_TUNE_ROOF_GRAZETHEROOF) {
          mMusicInterface->StopMusic(static_cast<int>(mCurMusicFileDrums));
          mMusicInterface->StopMusic(static_cast<int>(mCurMusicFileHihats));
        } else if (mCurMusicTune == MusicTune::MUSIC_TUNE_NIGHT_MOONGRAINS) {
          int const aOrderDrum = GetMusicOrder(mCurMusicFileDrums);
          mPauseOffsetDrums = static_cast<int>(MakeLong(LowWord(aOrderDrum), HighWord(aOrderDrum) / 4));
          mMusicInterface->StopMusic(static_cast<int>(mCurMusicFileDrums));
        }
      }
      mPaused = true;
    }
  } else if (mPaused) {
    if (mCurMusicTune != MusicTune::MUSIC_TUNE_NONE) {
      PlayMusic(mCurMusicTune, mPauseOffset, mPauseOffsetDrums);
    }
    mPaused = false;
  }
}

bool Music::IsTrackerMusic(MusicTune theMusicTune) {
  return theMusicTune != MusicTune::MUSIC_TUNE_CREDITS_ZOMBIES_ON_YOUR_LAWN;
}

MusicBurstType Music::GetMusicBurstType(MusicTune theMusicTune) {
  switch (theMusicTune) {
  case MusicTune::MUSIC_TUNE_DAY_GRASSWALK:
  case MusicTune::MUSIC_TUNE_POOL_WATERYGRAVES:
  case MusicTune::MUSIC_TUNE_FOG_RIGORMORMIST:
  case MusicTune::MUSIC_TUNE_ROOF_GRAZETHEROOF:
    return MusicBurstType::MUSIC_BURST_ADDON;
  case MusicTune::MUSIC_TUNE_NIGHT_MOONGRAINS:
    return MusicBurstType::MUSIC_BURST_REPLACE;
  default:
    return MusicBurstType::MUSIC_BURST_INVALID;
  }
}
