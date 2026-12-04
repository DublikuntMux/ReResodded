#include "Pak.hpp"

#include <algorithm>
#include <array>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <format>
#include <fstream>
#include <ios>
#include <istream>
#include <limits>
#include <ostream>
#include <print>
#include <set>
#include <span>
#include <stdexcept>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>
#include <vector>

#include "Tools/Files.hpp"

namespace Tools {
namespace {

constexpr uint32_t PAK_MAGIC = 0xBAC04AC0;
constexpr uint8_t END_FLAG = 0x80;
constexpr uint64_t WINDOWS_EPOCH = 116444736000000000ULL;
constexpr uint64_t TICKS_PER_SECOND = 10000000;

struct Entry {
  fs::path mPath;
  uint32_t mSize{};
  uint64_t mTime{};
};

class PakCipher {
public:
  explicit PakCipher(std::string_view thePassword) : mPassword(thePassword) {
    if (thePassword.empty()) {
      throw std::invalid_argument("The PAK password must contain at least one byte");
    }
  }

  void Read(std::istream &theInput, std::span<char> theBytes) {
    if (!theInput.read(theBytes.data(), static_cast<std::streamsize>(theBytes.size()))) {
      throw std::runtime_error("Truncated PAK archive");
    }
    Transform(theBytes);
  }

  void Write(std::ostream &theOutput, std::span<char> theBytes) {
    Transform(theBytes);
    if (!theOutput.write(theBytes.data(), static_cast<std::streamsize>(theBytes.size()))) {
      throw std::runtime_error("Could not write PAK archive");
    }
  }

  template <typename T>
  T ReadInt(std::istream &theInput) {
    std::array<char, sizeof(T)> aBytes{};
    Read(theInput, aBytes);
    uint64_t aValue = 0;
    for (size_t i = 0; i < aBytes.size(); ++i) {
      aValue |= static_cast<uint64_t>(static_cast<unsigned char>(aBytes[i])) << (8 * i);
    }
    return static_cast<T>(aValue);
  }

  template <typename T>
  void WriteInt(std::ostream &theOutput, T theValue) {
    std::array<char, sizeof(T)> aBytes{};
    for (size_t i = 0; i < aBytes.size(); ++i) {
      aBytes[i] = static_cast<char>((static_cast<uint64_t>(theValue) >> (8 * i)) & 0xffU);
    }
    Write(theOutput, aBytes);
  }

  void Transform(std::span<char> theBytes) {
    for (char &aByte : theBytes) {
      aByte = static_cast<char>(static_cast<unsigned int>(static_cast<unsigned char>(aByte)) ^
                                static_cast<unsigned int>(static_cast<unsigned char>(mPassword[mOffset])));
      if (++mOffset == mPassword.size()) {
        mOffset = 0;
      }
    }
  }

private:
  std::string_view mPassword;
  size_t mOffset = 0;
};

uint64_t FileTime(const fs::path &thePath) {
  const auto aTime = std::chrono::clock_cast<std::chrono::system_clock>(fs::last_write_time(thePath));
  const auto aSeconds = std::chrono::floor<std::chrono::seconds>(aTime).time_since_epoch().count();
  return static_cast<uint64_t>(aSeconds) * TICKS_PER_SECOND + WINDOWS_EPOCH;
}

void RestoreTime(const fs::path &thePath, uint64_t theTime) {
  // Preserve ordinary timestamps while avoiding values outside file_clock's range.
  if (theTime >= WINDOWS_EPOCH && theTime / TICKS_PER_SECOND < 18000000000ULL) {
    const auto aSeconds = std::chrono::seconds((theTime - WINDOWS_EPOCH) / TICKS_PER_SECOND);
    std::error_code anError;
    fs::last_write_time(thePath, std::chrono::clock_cast<std::chrono::file_clock>(std::chrono::sys_seconds(aSeconds)), anError);
  }
}

fs::path ArchivePath(std::string theName) {
  std::ranges::replace(theName, '\\', '/');
  const fs::path aPath(theName);
  if (theName.empty() || theName.find_first_of(std::string_view("\0:", 2)) != std::string::npos ||
      aPath.has_root_path() || !aPath.has_filename()) {
    throw std::runtime_error("Invalid PAK entry path");
  }
  for (const auto &aPart : aPath) {
    if (aPart.empty() || aPart == "." || aPart == "..") {
      throw std::runtime_error("Invalid PAK entry path");
    }
  }
  return aPath;
}

void ValidateDestination(const fs::path &theRoot, const fs::path &theRelativePath) {
  fs::path aPath = theRoot;
  for (const auto &aPart : theRelativePath) {
    aPath /= aPart;
    const auto aStatus = fs::symlink_status(aPath);
    if (fs::is_symlink(aStatus) || (fs::exists(aStatus) && !fs::is_directory(aStatus) &&
                                    (aPath != theRoot / theRelativePath || !fs::is_regular_file(aStatus)))) {
      throw std::runtime_error(std::format("Unsafe extraction path '{}'", aPath.string()));
    }
  }
}

void MakeParent(const fs::path &thePath) {
  if (thePath.has_parent_path()) {
    fs::create_directories(thePath.parent_path());
  }
}

void Transfer(std::istream &theInput, std::ostream &theOutput, uint32_t theSize, PakCipher &theCipher) {
  std::array<char, 64 * 1024> aBuffer{};
  while (theSize != 0) {
    const auto aCount = std::min<size_t>(theSize, aBuffer.size());
    const auto aBytes = std::span(aBuffer).first(aCount);
    if (!theInput.read(aBytes.data(), static_cast<std::streamsize>(aCount))) {
      throw std::runtime_error("Unexpected end of input");
    }
    theCipher.Transform(aBytes);
    if (!theOutput.write(aBytes.data(), static_cast<std::streamsize>(aCount))) {
      throw std::runtime_error("Could not write output");
    }
    theSize -= static_cast<uint32_t>(aCount);
  }
}

} // namespace

size_t Pack(const fs::path &theInput, const fs::path &theArchive, std::string_view thePassword) {
  PakCipher aCipher(thePassword);
  const auto anArchive = fs::weakly_canonical(theArchive);
  const bool aDirectory = fs::is_directory(theInput);
  std::vector<Entry> anEntries;
  const auto anAddFile = [&](const fs::path &theFile) {
    if (fs::weakly_canonical(theFile) == anArchive || (fs::exists(anArchive) && fs::equivalent(theFile, anArchive))) {
      return;
    }
    const auto aName = aDirectory ? theFile.lexically_relative(theInput) : theFile.filename();
    const auto aSize = fs::file_size(theFile);
    if (aName.generic_string().size() > std::numeric_limits<uint8_t>::max() || aSize > INT32_MAX) {
      throw std::runtime_error(std::format("File exceeds the PAK format's path or size limit: {}", theFile.string()));
    }
    ArchivePath(aName.generic_string());
    anEntries.push_back({aName, static_cast<uint32_t>(aSize), FileTime(theFile)});
  };
  if (aDirectory) {
    for (const auto &anEntry : fs::recursive_directory_iterator(theInput)) {
      if (anEntry.is_regular_file() && !anEntry.is_symlink()) {
        anAddFile(anEntry.path());
      }
    }
  } else if (fs::is_regular_file(theInput)) {
    anAddFile(theInput);
  }
  if (anEntries.empty()) {
    throw std::runtime_error("No input files to pack");
  }
  std::ranges::sort(anEntries, {}, &Entry::mPath);

  MakeParent(theArchive);
  std::ofstream anOutput(theArchive, std::ios::binary);
  aCipher.WriteInt(anOutput, PAK_MAGIC);
  aCipher.WriteInt(anOutput, uint32_t{0});
  for (const auto &anEntry : anEntries) {
    auto aName = anEntry.mPath.generic_string();
    aCipher.WriteInt(anOutput, uint8_t{0});
    aCipher.WriteInt(anOutput, static_cast<uint8_t>(aName.size()));
    aCipher.Write(anOutput, aName);
    aCipher.WriteInt(anOutput, anEntry.mSize);
    aCipher.WriteInt(anOutput, anEntry.mTime);
  }
  aCipher.WriteInt(anOutput, END_FLAG);
  for (const auto &anEntry : anEntries) {
    std::ifstream anInput(aDirectory ? theInput / anEntry.mPath : theInput, std::ios::binary);
    if (!anInput) {
      throw std::runtime_error(std::format("Could not read '{}'", anEntry.mPath.string()));
    }
    Transfer(anInput, anOutput, anEntry.mSize, aCipher);
  }
  if (!anOutput.flush()) {
    throw std::runtime_error("Could not finish PAK archive");
  }
  return anEntries.size();
}

size_t Extract(const fs::path &theArchive, const fs::path &theOutput, std::string_view thePassword) {
  PakCipher aCipher(thePassword);
  std::ifstream anInput(theArchive, std::ios::binary);
  if (!anInput) {
    throw std::runtime_error(std::format("Could not open '{}'", theArchive.string()));
  }
  if (aCipher.ReadInt<uint32_t>(anInput) != PAK_MAGIC) {
    throw std::runtime_error("Invalid PAK archive or password");
  }
  if (aCipher.ReadInt<uint32_t>(anInput) != 0) {
    throw std::runtime_error("Unsupported PAK version");
  }
  const auto aRoot = fs::weakly_canonical(theOutput);
  const auto anArchive = fs::canonical(theArchive);
  std::vector<Entry> anEntries;
  std::set<fs::path> aPaths;
  uint64_t aTotal = 0;
  while ((static_cast<unsigned int>(aCipher.ReadInt<uint8_t>(anInput)) & END_FLAG) == 0) {
    std::string aName(aCipher.ReadInt<uint8_t>(anInput), '\0');
    aCipher.Read(anInput, aName);
    auto aPath = ArchivePath(std::move(aName));
    const auto aSize = aCipher.ReadInt<uint32_t>(anInput);
    const auto aTime = aCipher.ReadInt<uint64_t>(anInput);
    if (aSize > INT32_MAX || !aPaths.insert(aPath).second) {
      throw std::runtime_error("Invalid or duplicate PAK entry");
    }
    ValidateDestination(aRoot, aPath);
    const auto aDestination = aRoot / aPath;
    if (aDestination == anArchive || (fs::exists(aDestination) && fs::equivalent(aDestination, anArchive)) ||
        fs::is_directory(aDestination)) {
      throw std::runtime_error(std::format("Cannot extract to '{}'", aDestination.string()));
    }
    aTotal += aSize;
    anEntries.push_back({std::move(aPath), aSize, aTime});
  }
  const auto anOffset = static_cast<uint64_t>(anInput.tellg());
  const auto aLength = fs::file_size(theArchive);
  if (anOffset > aLength || aTotal != aLength - anOffset) {
    throw std::runtime_error("PAK data size does not match the directory");
  }
  for (const auto &anEntry : anEntries) {
    for (auto aParent = anEntry.mPath.parent_path(); !aParent.empty(); aParent = aParent.parent_path()) {
      if (aPaths.contains(aParent)) {
        throw std::runtime_error("Conflicting file and directory paths in PAK archive");
      }
    }
  }
  for (const auto &anEntry : anEntries) {
    const auto aPath = aRoot / anEntry.mPath;
    MakeParent(aPath);
    std::ofstream anOutput(aPath, std::ios::binary);
    Transfer(anInput, anOutput, anEntry.mSize, aCipher);
    if (!anOutput.flush()) {
      throw std::runtime_error(std::format("Could not write '{}'", aPath.string()));
    }
    anOutput.close();
    RestoreTime(aPath, anEntry.mTime);
  }
  return anEntries.size();
}

int RunPak(Arguments theArgs) {
  if (WantsHelp(theArgs)) {
    std::print("Usage: ResoddedTools pak pack <folder> <pak> [-p/--password <text>]\n"
               "       ResoddedTools pak extract <pak> <folder> [-p/--password <text>]\n");
    return 0;
  }
  std::vector<std::string_view> aPaths;
  auto aPassword = DEFAULT_PASSWORD;
  for (size_t i = 0; i < theArgs.size(); ++i) {
    const auto anArg = theArgs[i];
    if (anArg == "-p" || anArg == "--password") {
      aPassword = OptionValue(theArgs, i);
    } else if (anArg.starts_with('-')) {
      throw std::invalid_argument(std::format("Unknown PAK option '{}'", anArg));
    } else {
      aPaths.push_back(anArg);
    }
  }
  if (aPaths.size() != 3 || (aPaths[0] != "pack" && aPaths[0] != "extract")) {
    throw std::invalid_argument("Expected pak pack <folder> <pak> or pak extract <pak> <folder>");
  }
  const auto aCount = aPaths[0] == "pack" ? Pack(aPaths[1], aPaths[2], aPassword) : Extract(aPaths[1], aPaths[2], aPassword);
  std::println("{} file(s)", aCount);
  return 0;
}

} // namespace Tools
