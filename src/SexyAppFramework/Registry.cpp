#include "Registry.hpp"

#include <filesystem>
#include <fstream>
#include <ios>
#include <iterator>
#include <memory>
#include <string>
#include <system_error>
#include <type_traits>
#include <utility>

#include <rapidjson/document.h>
#include <rapidjson/ostreamwrapper.h>
#include <rapidjson/prettywriter.h>
#include <rapidjson/rapidjson.h>
#include <rapidjson/reader.h>

#include "Common.hpp"

using namespace Sexy;

namespace {

rapidjson::Value RegistryKey(const std::string &theName) {
  return rapidjson::Value(rapidjson::StringRef(theName.data(), theName.size()));
}

} // namespace

Registry::Registry() : mValues(std::make_unique<rapidjson::Document>(rapidjson::kObjectType)) {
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
  *mValues = rapidjson::Document(rapidjson::kObjectType);

  std::ifstream aFile(mPath, std::ios::binary);
  if (!aFile) {
    return;
  }

  const std::string aText{std::istreambuf_iterator<char>(aFile), std::istreambuf_iterator<char>()};
  if (aText.find('\0') != std::string::npos) {
    return;
  }

  rapidjson::Document aParsed;
  aParsed.Parse<rapidjson::kParseValidateEncodingFlag | rapidjson::kParseIterativeFlag>(aText.data(), aText.size());
  if (aParsed.IsObject()) {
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
    rapidjson::OStreamWrapper aStream(aFile);
    rapidjson::PrettyWriter aWriter(aStream);
    if (mValues->Accept(aWriter)) {
      aFile.close();
      mDirty = !aFile;
    }
  }
}

void Registry::SetReadOnly(bool theReadOnly) {
  mReadOnly = theReadOnly;
}

bool Registry::ReadString(const std::string &theName, std::string &theValue) {
  EnsureLoaded();
  const auto anItr = mValues->FindMember(RegistryKey(theName));
  if (anItr == mValues->MemberEnd() || !anItr->value.IsString()) {
    return false;
  }

  theValue.assign(anItr->value.GetString(), anItr->value.GetStringLength());
  return true;
}

bool Registry::ReadInteger(const std::string &theName, int &theValue) {
  EnsureLoaded();
  const auto anItr = mValues->FindMember(RegistryKey(theName));
  if (anItr == mValues->MemberEnd() || !anItr->value.IsInt()) {
    return false;
  }

  theValue = anItr->value.GetInt();
  return true;
}

bool Registry::ReadBoolean(const std::string &theName, bool &theValue) {
  EnsureLoaded();
  const auto anItr = mValues->FindMember(RegistryKey(theName));
  if (anItr == mValues->MemberEnd() || !anItr->value.IsBool()) {
    return false;
  }

  theValue = anItr->value.GetBool();
  return true;
}

template <typename T>
void Registry::Write(const std::string &theName, const T &theValue) {
  if (mReadOnly) {
    return;
  }

  EnsureLoaded();
  auto &anAllocator = mValues->GetAllocator();
  rapidjson::Value aValue;
  if constexpr (std::is_same_v<T, std::string>) {
    aValue.SetString(theValue.data(), static_cast<rapidjson::SizeType>(theValue.size()), anAllocator);
  } else {
    aValue = theValue;
  }

  const auto aKey = RegistryKey(theName);
  const auto anItr = mValues->FindMember(aKey);
  if (anItr == mValues->MemberEnd()) {
    auto aName = rapidjson::Value(aKey.GetString(), aKey.GetStringLength(), anAllocator);
    mValues->AddMember(aName, aValue, anAllocator);
  } else {
    anItr->value = std::move(aValue);
  }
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
  if (mValues->EraseMember(RegistryKey(theName))) {
    mDirty = true;
    Flush();
  }
}
