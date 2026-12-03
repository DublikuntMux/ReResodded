#pragma once

#include <cstdint>
#include <string>

#include "Buffer.hpp"
#include "Point.hpp"

namespace Sexy {

enum class DemoCommand : int {
  MOUSE_POSITION = 0,
  ACTIVATE_APP = 1,
  SIZE = 2,
  KEY_DOWN = 3,
  KEY_UP = 4,
  KEY_CHAR = 5,
  CLOSE = 6,
  MOUSE_ENTER = 7,
  MOUSE_EXIT = 8,
  LOADING_COMPLETE = 9,
  FILE_EXISTS = 10,
  FILE_READ = 11,
  FILE_WRITE = 12,
  HTTP_RESULT = 13,
  MOUSE_WHEEL = 14,
  VIDEO_DATA = 15,
  IDLE = 31,
};

// The most frequent commands, which take up fewer bits.
enum class ShortDemoCommand : int {
  MOUSE_MOVE,
  MOUSE_BUTTON,
};

// A recording of everything that influences the program, to play it again.
class Demo {
public:
  // Reading or writing happens at this update. It belongs to the app.
  explicit Demo(const int &theUpdateCount);

  bool IsRecording() const {
    return mMode == Mode::RECORDING;
  }

  bool IsPlaying() const {
    return mMode == Mode::PLAYING;
  }

  void SetRecording();
  void SetPlaying();
  void Stop();

  // Stops reading values for the program from the demo, because it shuts down in a way that wasn't recorded.
  void Abandon();

  // Demos without a name are numbered.
  void SetPrefix(const std::string &thePrefix);
  void SetFileName(const std::string &theFileName);
  const std::string &GetFileName() const;
  // Moves a relative file name to the data folder.
  void ResolveFileName();
  void RecordNumbered(int theMaxToKeep);
  void PlayNumbered(int theNumFromLast);

  bool Load(const std::string &theProductVersion, uint32_t &theRandSeed, std::string &theError);
  void Save(const std::string &theProductVersion, uint32_t theRandSeed);

  // Starts a command; its data goes into the buffer.
  void WriteCommand(DemoCommand theCommand);
  void WriteShortCommand(ShortDemoCommand theCommand);

  // Reads the next command if there isn't one already. Returns whether it belongs to this update.
  bool PrepareCommand();
  // Reads a command that must come now. Returns false if the demo was abandoned.
  bool ExpectCommand(DemoCommand theCommand);
  // Marks the prepared command as handled.
  void FinishCommand();
  bool IsCommand(DemoCommand theCommand) const;
  bool IsShortCommand() const;
  // The prepared command.
  DemoCommand GetCommand() const;
  ShortDemoCommand GetShortCommand() const;
  // Whether this update has commands left.
  bool HasCommandsNow() const;
  // Whether the demo has been read up to this update.
  bool IsUpToDate() const;

  Buffer mBuffer;
  int mLength = 0; // in updates
  Point mLastMousePos;
  bool mLoadingComplete = false;

private:
  enum class Mode {
    OFF,
    RECORDING,
    PLAYING,
  };

  void WriteTiming();
  int GetMaxFileNum(int theMaxToKeep, bool theErase) const;

  const int &mUpdateCount;
  Mode mMode = Mode::OFF;
  bool mAbandoned = false;
  std::string mPrefix;
  std::string mFileName;
  int mLastUpdateCount = 0;
  bool mNeedsCommand = true;
  bool mIsShortCommand = false;
  int mCommand = 0;
};

} // namespace Sexy
