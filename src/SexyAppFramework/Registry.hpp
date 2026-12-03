#pragma once

#include <memory>
#include <string>

#include <nlohmann/json_fwd.hpp>

namespace Sexy {

// The settings file of the app. It is read when it is first needed and kept in memory.
class Registry {
public:
  Registry();
  ~Registry();

  // Return whether the value exists; it is only changed if it does.
  bool ReadString(const std::string &theName, std::string &theValue);
  bool ReadInteger(const std::string &theName, int &theValue);
  bool ReadBoolean(const std::string &theName, bool &theValue);

  void WriteString(const std::string &theName, const std::string &theValue);
  void WriteInteger(const std::string &theName, int theValue);
  void WriteBoolean(const std::string &theName, bool theValue);

  void Erase(const std::string &theName);

  // Saves the changes.
  void Flush();

  // While a demo is played, the settings of the player must not change.
  void SetReadOnly(bool theReadOnly);

private:
  void EnsureLoaded();
  template <typename T>
  void Write(const std::string &theName, const T &theValue);

  std::unique_ptr<nlohmann::json> mValues;
  std::string mPath;
  bool mDirty = false;
  bool mReadOnly = false;
};

} // namespace Sexy
