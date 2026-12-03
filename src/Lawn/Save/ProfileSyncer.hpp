#pragma once

#include <array>
#include <cstddef>
#include <ctime>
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
  void SyncBool(const std::string &theName, bool &theBool);
  void SyncFloat(const std::string &theName, float &theFloat);
  void SyncInt(const std::string &theName, int &theInt);
  void SyncUnsignedInt(const std::string &theName, unsigned int &theInt);
  void SyncTime(const std::string &theName, std::time_t &theTime);
  void SyncUnsignedLong(const std::string &theName, unsigned long &theLong);
  void SyncString(const std::string &theName, std::string &theStr);
  template <typename T, size_t N>
  void SyncArray(const std::string &theName, std::array<T, N> &theArray, int &theRealSize,
                 void (*theRead)(const nlohmann::json &, T &), void (*theWrite)(nlohmann::json &, const T &));
  template <typename T, size_t N>
  void SyncFixedArray(const std::string &theName, std::array<T, N> &theArray);

private:
  template <typename T>
  void SyncInteger(const std::string &theName, T &theValue);
};
