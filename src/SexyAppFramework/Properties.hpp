#pragma once

#include <map>
#include <string>
#include <vector>

namespace Sexy {

// Named values that are read from property files and string tables.
class Properties {
public:
  const std::string *FindString(const std::string &theId) const;
  std::string GetString(const std::string &theId, const std::string &theDefault = "") const;
  bool GetBoolean(const std::string &theId, bool theDefault = false) const;
  int GetInteger(const std::string &theId, int theDefault = 0) const;
  double GetDouble(const std::string &theId, double theDefault = 0.0) const;
  std::vector<std::string> GetStringVector(const std::string &theId) const;

  void SetString(const std::string &theId, const std::string &theValue);
  void SetBoolean(const std::string &theId, bool theValue);
  void SetInteger(const std::string &theId, int theValue);
  void SetDouble(const std::string &theId, double theValue);
  void SetStringVector(const std::string &theId, const std::vector<std::string> &theValue);

private:
  std::map<std::string, std::string> mStrings;
  std::map<std::string, bool> mBooleans;
  std::map<std::string, int> mIntegers;
  std::map<std::string, double> mDoubles;
  std::map<std::string, std::vector<std::string>> mStringVectors;
};

} // namespace Sexy
