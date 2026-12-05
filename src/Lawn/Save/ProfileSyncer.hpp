#pragma once

#include <string>

#include <rapidjson/document.h>
#include <rapidjson/rapidjson.h>

// Reads or writes the file of a profile.
class ProfileSyncer {
public:
  bool mReading = false;
  bool mCanRead = false;
  rapidjson::Document mJSON{rapidjson::kObjectType};

  ProfileSyncer() = default;
  explicit ProfileSyncer(const std::string &thePath);
  void Save(const std::string &thePath) const;
  void SyncUnsignedLong(const std::string &theName, unsigned long &theLong);
  void SyncString(const std::string &theName, std::string &theStr);
};
