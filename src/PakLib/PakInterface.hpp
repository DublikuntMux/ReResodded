#pragma once

#include <cstddef>
#include <cstdint>
#include <functional>
#include <list>
#include <optional>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

class PakCollection;

class PakRecord {
public:
  PakCollection *mCollection = nullptr;
  std::string mFileName;
  uint64_t mFileTime = 0;
  int mStartPos = 0;
  int mSize = 0;
};

struct PakStringHash {
  using is_transparent = void;
  size_t operator()(std::string_view sv) const noexcept {
    return std::hash<std::string_view>{}(sv);
  }
  size_t operator()(const std::string &s) const noexcept {
    return std::hash<std::string_view>{}(s);
  }
  size_t operator()(const char *s) const noexcept {
    return std::hash<std::string_view>{}(s);
  }
};

using PakRecordMap = std::unordered_map<std::string, PakRecord, PakStringHash, std::equal_to<>>;

class PakCollection {
public:
  std::vector<uint8_t> mData;

  const uint8_t *data() const {
    return mData.data();
  }
  uint8_t *data() {
    return mData.data();
  }

  size_t size() const {
    return mData.size();
  }
};

using PakCollectionList = std::list<PakCollection>;

class PakInterface {
public:
  PakCollectionList mPakCollectionList;
  PakRecordMap mPakRecordMap;

  // The archive default is used when no password is set. An empty password disables decryption.
  std::optional<std::string> mDecryptPassword;

  bool AddPakFile(const std::string &theFileName);

  bool FileExists(const std::string &theFileName) const;
  std::optional<std::vector<uint8_t>> ReadFile(const std::string &theFileName) const;
  std::optional<std::vector<uint8_t>> ReadLooseFile(const std::string &theFileName) const;
  std::optional<std::vector<uint8_t>> ReadPackedFile(const std::string &theFileName) const;

private:
  static std::string FindLooseFile(const std::string &theFileName);
  const PakRecord *FindRecord(const std::string &theFileName) const;
};

extern PakInterface gPakInterface;
