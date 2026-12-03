#include "Demo.hpp"

#include <array>
#include <bit>
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <format>
#include <fstream>
#include <ios>
#include <iterator>
#include <set>
#include <string>
#include <system_error>
#include <type_traits>
#include <vector>

#include "Common.hpp"
#include "Debug.hpp"

using namespace Sexy;

static constexpr uint32_t DEMO_FILE_ID = 0x42BEEF78;
static constexpr uint32_t DEMO_VERSION = 3;

static constexpr unsigned int TIMING_BITS = 4;
static constexpr int MAX_TIMING = static_cast<int>((1u << TIMING_BITS) - 1u);
static constexpr int COMMAND_BITS = 5;

Demo::Demo(const int &theUpdateCount) : mUpdateCount(theUpdateCount) {
}

void Demo::SetRecording() {
  mMode = Mode::RECORDING;
}

void Demo::SetPlaying() {
  mMode = Mode::PLAYING;
}

void Demo::Stop() {
  mMode = Mode::OFF;
}

void Demo::Abandon() {
  mAbandoned = true;
}

void Demo::SetPrefix(const std::string &thePrefix) {
  mPrefix = thePrefix;
  mFileName = mPrefix + ".dmo";
}

void Demo::SetFileName(const std::string &theFileName) {
  mFileName = theFileName;
  ResolveFileName();
}

const std::string &Demo::GetFileName() const {
  return mFileName;
}

void Demo::ResolveFileName() {
  if (std::filesystem::path(mFileName).is_relative()) {
    mFileName = GetAppDataFolder() + mFileName;
  }
}

// Returns the highest number of the demos in the working directory, and removes the first one if there are too many.
int Demo::GetMaxFileNum(int theMaxToKeep, bool theErase) const {
  std::set<int> aNums;
  std::error_code anError;
  for (const auto &anEntry : std::filesystem::directory_iterator(".", anError)) {
    int aNum = 0;
    const std::string aName = anEntry.path().filename().string();
    if (anEntry.is_regular_file() && sscanf(aName.c_str(), (mPrefix + "%d.dmo").c_str(), &aNum) == 1) {
      aNums.insert(aNum);
    }
  }
  if (aNums.empty()) {
    return 0;
  }

  if (theErase && static_cast<int>(aNums.size()) > theMaxToKeep - 1) {
    std::filesystem::remove(std::format("{}{}.dmo", mPrefix, *aNums.begin()), anError);
  }

  return *aNums.rbegin();
}

void Demo::RecordNumbered(int theMaxToKeep) {
  SetFileName(std::format("{}{}.dmo", mPrefix, GetMaxFileNum(theMaxToKeep, true) + 1));
  SetRecording();
}

void Demo::PlayNumbered(int theNumFromLast) {
  mFileName = std::format("{}{}.dmo", mPrefix, GetMaxFileNum(theNumFromLast, false) - theNumFromLast);
  SetPlaying();
}

bool Demo::Load(const std::string &theProductVersion, uint32_t &theRandSeed, std::string &theError) {
  std::ifstream aFile(mFileName, std::ios::binary);
  if (!aFile) {
    theError = "Demo file not found: " + mFileName;
    return false;
  }

  const auto aRead = [&aFile](auto &theValue) {
    std::array<char, sizeof(theValue)> aBytes{};
    if (!aFile.read(aBytes.data(), static_cast<std::streamsize>(aBytes.size()))) {
      return false;
    }
    theValue = std::bit_cast<std::remove_reference_t<decltype(theValue)>>(aBytes);
    return true;
  };
  theError = "Invalid demo file.";

  uint32_t aFileID = 0;
  uint32_t aVersion = 0;
  uint8_t aVersionLength = 0;
  if (!aRead(aFileID) || aFileID != DEMO_FILE_ID || !aRead(aVersion) || aVersion != DEMO_VERSION ||
      !aRead(theRandSeed) || !aRead(aVersionLength)) {
    return false;
  }

  std::string aProductVersion(aVersionLength, '\0');
  if (!aFile.read(aProductVersion.data(), aVersionLength)) {
    return false;
  }
  if (aProductVersion != theProductVersion) {
    theError = "This demo file appears to be for '" + aProductVersion + "'";
    return false;
  }

  if (!aRead(mLength)) {
    return false;
  }

  std::vector<uint8_t> aCommands(std::istreambuf_iterator<char>(aFile), {});
  if (aCommands.empty() || aCommands.size() > INT32_MAX / 8) {
    return false;
  }

  mBuffer.WriteBytes(aCommands.data(), static_cast<int>(aCommands.size()));
  mBuffer.SeekFront();
  theError.clear();
  return true;
}

void Demo::Save(const std::string &theProductVersion, uint32_t theRandSeed) {
  if (!IsRecording()) {
    return;
  }

  std::ofstream aFile(mFileName, std::ios::binary);
  const auto aWrite = [&aFile](const auto &theValue) {
    const auto aBytes = std::bit_cast<std::array<char, sizeof(theValue)>>(theValue);
    aFile.write(aBytes.data(), static_cast<std::streamsize>(aBytes.size()));
  };

  const std::string aProductVersion = theProductVersion.substr(0, UINT8_MAX);
  aWrite(DEMO_FILE_ID);
  aWrite(DEMO_VERSION);
  aWrite(theRandSeed);
  aWrite(static_cast<uint8_t>(aProductVersion.length()));
  aFile << aProductVersion;
  aWrite(mUpdateCount);
  const uint8_t *aData = mBuffer.GetDataPtr();
  const int aLength = mBuffer.GetDataLen();
  if (aData != nullptr && aLength > 0) {
    const std::string aCommands(aData, aData + aLength);
    aFile.write(aCommands.data(), aLength);
  }
}

// Writes how many updates passed since the last command.
void Demo::WriteTiming() {
  while (mUpdateCount - mLastUpdateCount > MAX_TIMING) {
    mBuffer.WriteNumBits(MAX_TIMING, TIMING_BITS);
    mLastUpdateCount += MAX_TIMING;

    mBuffer.WriteNumBits(0, 1);
    mBuffer.WriteNumBits(static_cast<int>(DemoCommand::IDLE), COMMAND_BITS);
  }

  mBuffer.WriteNumBits(mUpdateCount - mLastUpdateCount, TIMING_BITS);
  mLastUpdateCount = mUpdateCount;
}

void Demo::WriteCommand(DemoCommand theCommand) {
  WriteTiming();
  mBuffer.WriteNumBits(0, 1);
  mBuffer.WriteNumBits(static_cast<int>(theCommand), COMMAND_BITS);
}

void Demo::WriteShortCommand(ShortDemoCommand theCommand) {
  WriteTiming();
  mBuffer.WriteNumBits(1, 1);
  mBuffer.WriteNumBits(static_cast<int>(theCommand), 1);
}

bool Demo::PrepareCommand() {
  if (mNeedsCommand) {
    mLastUpdateCount += mBuffer.ReadNumBits(TIMING_BITS, false);
    mIsShortCommand = mBuffer.ReadNumBits(1, false) == 1;
    mCommand = mBuffer.ReadNumBits(mIsShortCommand ? 1 : COMMAND_BITS, false);
    mNeedsCommand = false;
  }
  return IsUpToDate();
}

bool Demo::ExpectCommand(DemoCommand theCommand) {
  if (mAbandoned) {
    return false;
  }

  [[maybe_unused]] const bool aIsNow = PrepareCommand();
  DebugAssert([&] { return aIsNow; });
  DebugAssert([&] { return IsCommand(theCommand); });
  FinishCommand();
  return true;
}

void Demo::FinishCommand() {
  mNeedsCommand = true;
}

bool Demo::IsCommand(DemoCommand theCommand) const {
  return !mIsShortCommand && mCommand == static_cast<int>(theCommand);
}

bool Demo::IsShortCommand() const {
  return mIsShortCommand;
}

DemoCommand Demo::GetCommand() const {
  return static_cast<DemoCommand>(mCommand);
}

ShortDemoCommand Demo::GetShortCommand() const {
  return static_cast<ShortDemoCommand>(mCommand);
}

bool Demo::HasCommandsNow() const {
  return IsUpToDate() && !mBuffer.AtEnd();
}

bool Demo::IsUpToDate() const {
  return mUpdateCount == mLastUpdateCount;
}
