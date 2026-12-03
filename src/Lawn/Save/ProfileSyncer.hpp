#pragma once

#include <string>

#include <nlohmann/json.hpp>

// Reads or writes the file of a profile.
class ProfileSyncer {
public:
  bool mReading = false;
  bool mCanRead = false;
  nlohmann::json mJSON;

  ProfileSyncer();
  explicit ProfileSyncer(const std::string &thePath);
  void SyncUnsignedLong(const std::string &theName, unsigned long &theLong);
  void SyncString(const std::string &theName, std::string &theStr);

private:
  template <typename T>
  void SyncInteger(const std::string &theName, T &theValue);
};
