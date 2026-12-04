#include "PakInterface.hpp"

#include <algorithm>
#include <array>
#include <cctype>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <ios>
#include <iosfwd>
#include <optional>
#include <print>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>
#include <vector>

#ifndef _WIN32
#include <mutex>
#include <unordered_map>
#endif

#include <StringCompare.hpp>

PakInterface gPakInterface;

namespace {
constexpr unsigned int FILEFLAGS_END = 0x80u;
constexpr std::string_view DEFAULT_DECRYPT_PASSWORD = "\xF7";

bool ReadBytes(std::istream &theFile, void *theBuffer, size_t theSize) {
  if (theSize == 0U) {
    return true;
  }
  return std::in_range<std::streamsize>(theSize) &&
         static_cast<bool>(theFile.read(static_cast<char *>(theBuffer), static_cast<std::streamsize>(theSize)));
}

size_t FixFileName(const char *theFileName, char *theUpperName, size_t theMaxSize) {
  if (theMaxSize == 0) {
    return 0;
  }

  if ((theFileName[0] != 0) && (theFileName[1] == ':')) {
    std::error_code ec;
    std::filesystem::path const aWorkingDir = std::filesystem::current_path(ec);
    if (!ec) {
      std::string aDir = aWorkingDir.string();
      if (!aDir.empty() && aDir.back() != '/' && aDir.back() != '\\') {
        aDir.push_back('/');
      }
      if (CompareNoCase(aDir, theFileName, aDir.size()) == 0) {
        theFileName += aDir.size();
      }
    }
  }

  bool aLastSlash = false;
  const char *aSrc = theFileName;
  char *aDest = theUpperName;
  char const *const aEnd = theUpperName + theMaxSize - 1;

  for (;;) {
    const char c = *(aSrc++);

    if ((c == '\\') || (c == '/')) {
      if (!aLastSlash && aDest < aEnd) {
        *(aDest++) = '/';
      }
      aLastSlash = true;
    } else if ((c == '.') && aLastSlash && (*aSrc == '.')) {
      // Collapse '/..'
      if (aDest > theUpperName) {
        --aDest;
      }
      while ((aDest > theUpperName) && (*(aDest - 1) != '/')) {
        --aDest;
      }
      aSrc++;
    } else {
      if (c == 0) {
        break;
      }
      if (aDest < aEnd) {
        *(aDest++) = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
      }
      aLastSlash = false;
    }
  }

  *aDest = '\0';
  return static_cast<size_t>(aDest - theUpperName);
}

void DecryptBufferInPlace(std::vector<uint8_t> &theBuffer, std::string_view thePassword) {
  if (thePassword.empty() || theBuffer.empty()) {
    return;
  }

  const size_t n = theBuffer.size();
  uint8_t *aData = theBuffer.data();

  if (thePassword.size() == 1) {
    const auto key = static_cast<uint8_t>(thePassword[0]);
    const uint64_t aKey64 = static_cast<uint64_t>(key) * 0x0101010101010101ULL;
    size_t i = 0;
    for (; i + 8 <= n; i += 8) {
      uint64_t v = 0;
      std::memcpy(&v, aData + i, 8);
      v ^= aKey64;
      std::memcpy(aData + i, &v, 8);
    }
    for (; i < n; ++i) {
      aData[i] ^= key;
    }
  } else {
    const size_t aPwLen = thePassword.size();
    for (size_t i = 0; i < n; ++i) {
      aData[i] ^= static_cast<uint8_t>(thePassword[i % aPwLen]);
    }
  }
}

} // namespace

bool PakInterface::AddPakFile(const std::string &theFileName) {
  std::ifstream aFile(theFileName, std::ios::binary | std::ios::ate);
  if (!aFile) {
    return false;
  }

  const std::streampos aRawSize = aFile.tellg();
  if (aRawSize < 8 || aRawSize > static_cast<std::streampos>(INT32_MAX)) {
    return false;
  }
  const int aFileSize = static_cast<int>(aRawSize);
  aFile.seekg(0, std::ios::beg);

  std::vector<uint8_t> aBuffer(static_cast<size_t>(aFileSize));
  if (!ReadBytes(aFile, aBuffer.data(), aBuffer.size())) {
    return false;
  }

  // Decrypt once at load time so all subsequent reads are plain memcpy
  DecryptBufferInPlace(aBuffer, mDecryptPassword ? std::string_view(*mDecryptPassword) : DEFAULT_DECRYPT_PASSWORD);

  uint32_t aMagic = 0;
  uint32_t aVersion = 0;
  std::memcpy(&aMagic, aBuffer.data(), sizeof(uint32_t));
  std::memcpy(&aVersion, aBuffer.data() + sizeof(uint32_t), sizeof(uint32_t));

  if (aMagic != 0xBAC04AC0u) {
#if DEBUG
    std::print("[PakLib] - Invalid Magic Number received in Pak File: {}\n", theFileName);
#endif
    return false;
  }

  if (aVersion > 0) {
    std::print("[PakLib] - Invalid version received in Pak File: {}\n", theFileName);
    return false;
  }

  mPakCollectionList.emplace_back();
  PakCollection *aPakCollection = &mPakCollectionList.back();
  aPakCollection->mData = std::move(aBuffer);

  const uint8_t *p = aPakCollection->mData.data();
  const size_t aTotalSize = aPakCollection->mData.size();
  size_t aHeaderPos = 8;
  size_t aPos = 0;

  struct PendingRecord {
    std::string mFileName;
    uint64_t mFileTime;
    size_t mStartPos;
    int mSize;
  };
  std::vector<PendingRecord> aAddedRecords;
  aAddedRecords.reserve(2048);

  while (aHeaderPos < aTotalSize) {
    const uint8_t aFlags = p[aHeaderPos++];
    if ((aFlags & FILEFLAGS_END) != 0) {
      break;
    }

    if (aHeaderPos >= aTotalSize) {
      break;
    }
    const uint8_t aNameWidth = p[aHeaderPos++];
    if (aHeaderPos + aNameWidth + sizeof(int) + sizeof(uint64_t) > aTotalSize) {
      break;
    }

    std::array<char, 256> aName{};
    std::memcpy(aName.data(), p + aHeaderPos, aNameWidth);
    aName[aNameWidth] = '\0';
    aHeaderPos += aNameWidth;

    int aSrcSize = 0;
    uint64_t aFileTime = 0;
    std::memcpy(&aSrcSize, p + aHeaderPos, sizeof(int));
    aHeaderPos += sizeof(int);
    std::memcpy(&aFileTime, p + aHeaderPos, sizeof(uint64_t));
    aHeaderPos += sizeof(uint64_t);

    // Reject negative sizes and data that cannot fit in the archive
    if (aSrcSize < 0 || static_cast<size_t>(aSrcSize) > aTotalSize - aPos) {
      break;
    }

    std::array<char, 512> anUpperName{};
    const size_t anUpperLen = FixFileName(aName.data(), anUpperName.data(), anUpperName.size());

    aAddedRecords.push_back({std::string(anUpperName.data(), anUpperLen), aFileTime, aPos, aSrcSize});
    aPos += static_cast<size_t>(aSrcSize);
  }

  // Only register records whose data lies fully inside the archive
  for (const PendingRecord &aPending : aAddedRecords) {
    const size_t aStartPos = aPending.mStartPos + aHeaderPos;
    if (aStartPos > aTotalSize || static_cast<size_t>(aPending.mSize) > aTotalSize - aStartPos) {
      continue;
    }

    PakRecord &aPakRecord = mPakRecordMap[aPending.mFileName];
    aPakRecord.mCollection = aPakCollection;
    aPakRecord.mFileName = aPending.mFileName;
    aPakRecord.mStartPos = static_cast<int>(aStartPos);
    aPakRecord.mSize = aPending.mSize;
    aPakRecord.mFileTime = aPending.mFileTime;
  }

  return true;
}

#ifndef _WIN32
namespace {
std::string ToLower(std::string theString) {
  std::ranges::transform(theString, theString.begin(), [](unsigned char theChar) { return static_cast<char>(std::tolower(theChar)); });
  return theString;
}

// The name of a file or folder, which may differ in case. Listings are remembered, as the game looks for many files that don't exist.
std::string FindNameInDirectory(const std::filesystem::path &theDirectory, const std::string &theName) {
  using Listing = std::unordered_map<std::string, std::string>; // lower case name -> name
  static std::mutex aGMutex;
  static std::unordered_map<std::string, Listing> aGListings;

  auto const aLock = std::scoped_lock(aGMutex);
  const auto [aListing, aIsNew] = aGListings.try_emplace(theDirectory.string());
  if (aIsNew) {
    std::error_code ec;
    for (const auto &anEntry : std::filesystem::directory_iterator(theDirectory, ec)) {
      const std::string aName = anEntry.path().filename().string();
      aListing->second.emplace(ToLower(aName), aName);
    }
  }

  const auto anItr = aListing->second.find(ToLower(theName));
  return anItr != aListing->second.end() ? anItr->second : std::string();
}

std::string ResolveCaseInsensitivePath(std::string thePath) {
  std::ranges::replace(thePath, '\\', '/');
  std::error_code ec;
  if (std::filesystem::exists(thePath, ec)) {
    return thePath;
  }

  std::filesystem::path const aInput(thePath);
  std::filesystem::path aCur = aInput.is_absolute() ? std::filesystem::path("/") : std::filesystem::path(".");
  for (const auto &aPart : aInput) {
    std::string const aPartStr = aPart.string();
    if (aPartStr.empty() || aPartStr == "/" || aPartStr == ".") {
      continue;
    }
    if (aPartStr == "..") {
      aCur /= aPart;
      continue;
    }
    std::filesystem::path const aDirect = aCur / aPart;
    if (std::filesystem::exists(aDirect, ec)) {
      aCur = aDirect;
      continue;
    }
    const std::filesystem::path aName = FindNameInDirectory(aCur, aPartStr);
    if (aName.empty()) {
      return {};
    }
    aCur /= aName;
  }
  return aCur.string();
}
} // namespace
#endif

std::string PakInterface::FindLooseFile(const std::string &theFileName) {
  std::error_code ec;
#ifdef _WIN32
  const std::string &aPath = theFileName;
#else
  std::string aPath = theFileName;
  std::ranges::replace(aPath, '\\', '/');
#endif
  return std::filesystem::is_regular_file(aPath, ec) ? aPath : std::string();
}

const PakRecord *PakInterface::FindRecord(const std::string &theFileName) const {
  std::array<char, 512> anUpperName{};
  const size_t anUpperLen = FixFileName(theFileName.c_str(), anUpperName.data(), anUpperName.size());
  auto const anItr = mPakRecordMap.find(std::string_view(anUpperName.data(), anUpperLen));
  return anItr != mPakRecordMap.end() ? &anItr->second : nullptr;
}

namespace {
std::optional<std::vector<uint8_t>> ReadFileOnDisk(const std::string &thePath) {
  std::error_code ec;
  const std::uintmax_t aSize = std::filesystem::file_size(thePath, ec); // fails for folders
  std::ifstream aFile(thePath, std::ios::binary);
  if (ec || !aFile || !std::in_range<size_t>(aSize) || !std::in_range<std::streamsize>(aSize)) {
    return std::nullopt;
  }
  std::vector<uint8_t> aData(static_cast<size_t>(aSize));
  if (!ReadBytes(aFile, aData.data(), aData.size())) {
    return std::nullopt;
  }
  return aData;
}
} // namespace

bool PakInterface::FileExists(const std::string &theFileName) const {
  if (theFileName.empty()) {
    return false;
  }
  if (!FindLooseFile(theFileName).empty() || FindRecord(theFileName) != nullptr) {
    return true;
  }
#ifndef _WIN32
  return !ResolveCaseInsensitivePath(theFileName).empty();
#else
  return false;
#endif
}

std::optional<std::vector<uint8_t>> PakInterface::ReadFile(const std::string &theFileName) const {
  if (theFileName.empty()) {
    return std::nullopt;
  }

  // 1. Loose file with this exact name
  if (std::string const aPath = FindLooseFile(theFileName); !aPath.empty()) {
    return ReadFileOnDisk(aPath);
  }

  // 2. Loaded archives
  if (auto aData = ReadPackedFile(theFileName)) {
    return aData;
  }

#ifndef _WIN32
  // 3. Loose file whose name differs only in case
  if (std::string const aPath = ResolveCaseInsensitivePath(theFileName); !aPath.empty()) {
    return ReadFileOnDisk(aPath);
  }
#endif
  return std::nullopt;
}

std::optional<std::vector<uint8_t>> PakInterface::ReadLooseFile(const std::string &theFileName) const {
  if (theFileName.empty()) {
    return std::nullopt;
  }

#ifdef _WIN32
  const std::string aPath = FindLooseFile(theFileName);
#else
  const std::string aPath = ResolveCaseInsensitivePath(theFileName);
#endif
  return aPath.empty() ? std::nullopt : ReadFileOnDisk(aPath);
}

std::optional<std::vector<uint8_t>> PakInterface::ReadPackedFile(const std::string &theFileName) const {
  const PakRecord *aRecord = theFileName.empty() ? nullptr : FindRecord(theFileName);
  if (aRecord == nullptr || aRecord->mStartPos < 0 || aRecord->mSize < 0) {
    return std::nullopt;
  }

  const std::vector<uint8_t> &aData = aRecord->mCollection->mData;
  const size_t aStart = std::min(static_cast<size_t>(aRecord->mStartPos), aData.size());
  const size_t aSize = std::min(static_cast<size_t>(aRecord->mSize), aData.size() - aStart);
  return std::vector<uint8_t>(aData.begin() + static_cast<std::ptrdiff_t>(aStart), aData.begin() + static_cast<std::ptrdiff_t>(aStart + aSize));
}
