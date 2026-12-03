#include "Registry.hpp"

#include <filesystem>
#include <fstream>
#include <memory>
#include <string>
#include <system_error>
#include <utility>

#include <nlohmann/json.hpp>

#include "Common.hpp"

using namespace Sexy;

Registry::Registry() : mValues(std::make_unique<nlohmann::json>()) {
}

Registry::~Registry() = default;

// Loads the file, again if the data folder has changed.
void Registry::EnsureLoaded() {
  const std::string aPath = GetAppDataFolder() + "/registry.json";
  if (mPath == aPath) {
    return;
  }

  mPath = aPath;
  mDirty = false;
  *mValues = nlohmann::json::object();

  std::ifstream aFile(mPath);
  if (!aFile) {
    return;
  }

  nlohmann::json aParsed = nlohmann::json::parse(aFile, nullptr, false);
  if (aParsed.is_object()) {
    *mValues = std::move(aParsed);
  }
}

void Registry::Flush() {
  if (!mDirty) {
    return;
  }

  std::error_code anError;
  std::filesystem::create_directories(std::filesystem::path(mPath).parent_path(), anError);

  std::ofstream aFile(mPath);
  if (aFile) {
    aFile << mValues->dump(4);
    mDirty = false;
  }
}

void Registry::SetReadOnly(bool theReadOnly) {
  mReadOnly = theReadOnly;
}

bool Registry::ReadString(const std::string &theName, std::string &theValue) {
  EnsureLoaded();
  auto const anItr = mValues->find(theName);
  if (anItr == mValues->end() || !anItr->is_string()) {
    return false;
  }

  anItr->get_to(theValue);
  return true;
}

bool Registry::ReadInteger(const std::string &theName, int &theValue) {
  EnsureLoaded();
  auto const anItr = mValues->find(theName);
  if (anItr == mValues->end() || !anItr->is_number_integer()) {
    return false;
  }

  anItr->get_to(theValue);
  return true;
}

bool Registry::ReadBoolean(const std::string &theName, bool &theValue) {
  EnsureLoaded();
  auto const anItr = mValues->find(theName);
  if (anItr == mValues->end() || !anItr->is_boolean()) {
    return false;
  }

  anItr->get_to(theValue);
  return true;
}

template <typename T>
void Registry::Write(const std::string &theName, const T &theValue) {
  if (mReadOnly) {
    return;
  }

  EnsureLoaded();
  (*mValues)[theName] = theValue;
  mDirty = true;
}

void Registry::WriteString(const std::string &theName, const std::string &theValue) {
  Write(theName, theValue);
}

void Registry::WriteInteger(const std::string &theName, int theValue) {
  Write(theName, theValue);
}

void Registry::WriteBoolean(const std::string &theName, bool theValue) {
  Write(theName, theValue);
}

void Registry::Erase(const std::string &theName) {
  if (mReadOnly) {
    return;
  }

  EnsureLoaded();
  if (mValues->erase(theName) > 0) {
    mDirty = true;
    Flush();
  }
}
