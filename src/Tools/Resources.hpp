#pragma once

#include <filesystem>
#include <string>
#include <vector>

#include "Files.hpp"
#include "Xml.hpp"

namespace Tools {

struct ResourceEntry {
  std::string mId;
  std::string mType;
  fs::path mPath;
  int mRows = 1;
  int mCols = 1;
};

struct ResourceGroup {
  std::string mId;
  std::vector<ResourceEntry> mEntries;
};

struct ResourceOptions {
  std::string mPrefix{};
  std::string mHeader{};
  std::string mManager{};
  std::string mExtension{};
  bool mResodded = false;
};

XmlNode LoadManifest(const fs::path &thePath);
void SaveManifest(const fs::path &thePath, const XmlNode &theManifest);
std::vector<ResourceGroup> ListResources(const XmlNode &theManifest);
void GenerateResources(const XmlNode &theManifest, const fs::path &theOutput, const ResourceOptions &theOptions);
int RunResource(Arguments theArgs);

} // namespace Tools
