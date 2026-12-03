#include "Resources.hpp"

#include <algorithm>
#include <cctype>
#include <cstddef>
#include <filesystem>
#include <format>
#include <print>
#include <set>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "Common/Resources.hpp"
#include "Tools/Files.hpp"
#include "Tools/Xml.hpp"

namespace Tools {
namespace {

const std::string *Attribute(const XmlNode &theNode, std::string_view theName) {
  for (const auto &[aName, aValue] : theNode.mAttributes) {
    if (aName == theName) {
      return &aValue;
    }
  }
  return nullptr;
}

int GridSize(const XmlNode &theNode, std::string_view theName) {
  const auto aValue = theNode.Attribute(theName);
  return aValue.empty() ? 1 : std::max(1, ParseInt(aValue));
}

std::string Include(std::string_view thePath) {
  if (thePath.find_first_of("\r\n") != std::string_view::npos) {
    throw std::invalid_argument("Invalid include path");
  }
  if (thePath.starts_with('<') && thePath.ends_with('>')) {
    return std::string(thePath);
  }
  if (thePath.starts_with('"') && thePath.ends_with('"')) {
    thePath.remove_prefix(1);
    thePath.remove_suffix(1);
  }
  if (thePath.empty() || thePath.contains('"')) {
    throw std::invalid_argument("Invalid include path");
  }
  return std::format("\"{}\"", thePath);
}

void ValidateIdentifier(std::string_view theName) {
  if (theName.empty() || std::isdigit(static_cast<unsigned char>(theName.front())) != 0 ||
      !std::ranges::all_of(theName, [](unsigned char theChar) { return std::isalnum(theChar) != 0 || theChar == '_'; })) {
    throw std::runtime_error(std::format("'{}' is not a C++ identifier", theName));
  }
}

std::string TypeName(std::string_view theType) {
  return theType == "Sound" ? "int" : std::format("{} *", theType);
}

struct Generation {
  std::string mHeader;
  std::string mSource;
  std::string mPrefix;
  std::string mId;
  std::string mParameter;
  std::string mMax;
  bool mScoped{};
};

void GenerateGroups(Generation &theFiles, const std::vector<ResourceGroup> &theGroups) {
  for (const auto &aGroup : theGroups) {
    const auto aFunction = std::format("{}Extract{}Resources", theFiles.mPrefix, aGroup.mId);
    theFiles.mHeader += std::format("\n// {}\nbool {}(ResourceManager *theManager);\n", aGroup.mId, aFunction);
    for (const auto &anEntry : aGroup.mEntries) {
      const auto aType = TypeName(anEntry.mType);
      theFiles.mHeader += std::format("extern {} {};\n", aType, anEntry.mId);
      theFiles.mSource += std::format("{} {}{{}};\n", aType, anEntry.mId);
    }
    theFiles.mSource += std::format("\nbool {}(ResourceManager *theManager) {{\n", aFunction);
    if (!aGroup.mEntries.empty()) {
      theFiles.mSource += "  try {\n";
      for (const auto &anEntry : aGroup.mEntries) {
        theFiles.mSource += std::format("    {0} = theManager->Get{1}Throw(\"{0}\");\n", anEntry.mId, anEntry.mType);
      }
      theFiles.mSource += "  } catch (const ResourceManagerException &) {\n    return false;\n  }\n";
    } else {
      theFiles.mSource += "  (void)theManager;\n";
    }
    theFiles.mSource += "  return true;\n}\n\n";
  }
  theFiles.mHeader += std::format("\nbool {}ExtractResourcesByName(ResourceManager *theManager, const char *theName);\n", theFiles.mPrefix);
  theFiles.mSource += std::format("bool {}ExtractResourcesByName(ResourceManager *theManager, const char *theName) {{\n"
                                  "  const std::string_view aName(theName);\n",
                                  theFiles.mPrefix);
  for (const auto &aGroup : theGroups) {
    theFiles.mSource += std::format("  if (aName == \"{}\") {{\n    return {}Extract{}Resources(theManager);\n  }}\n",
                                    aGroup.mId, theFiles.mPrefix, aGroup.mId);
  }
  theFiles.mSource += "  (void)theManager;\n  return false;\n}\n\n";
}

void GenerateLookupTable(Generation &theFiles, const std::vector<ResourceGroup> &theGroups) {
  std::vector<const ResourceEntry *> anEntries;
  for (const auto &aGroup : theGroups) {
    for (const auto &anEntry : aGroup.mEntries) {
      anEntries.push_back(&anEntry);
    }
  }
  if (theFiles.mScoped) {
    // The game stores these numeric IDs in saves. Keep the existing IDs in their original order.
    std::ranges::stable_sort(anEntries, {}, [](const ResourceEntry *theEntry) {
      return Sexy::GetIdByStringId(theEntry->mId.c_str());
    });
  }
  theFiles.mHeader += std::format("\nenum {}{}{} {{\n", theFiles.mScoped ? "class " : "", theFiles.mId, theFiles.mScoped ? " : int" : "");
  theFiles.mSource +=
      "namespace {\n"
      "struct ResourceEntry {\n"
      "  const char *mName;\n"
      "  std::variant<Image **, Font **, int *> mVariable;\n"
      "};\n"
      "constexpr std::array<ResourceEntry, static_cast<int>(" +
      theFiles.mMax + ")> RESOURCES{{\n";
  for (const auto *anEntry : anEntries) {
    theFiles.mHeader += std::format("  {}_ID,\n", anEntry->mId);
    theFiles.mSource += std::format("  {{\"{0}\", &{0}}},\n", anEntry->mId);
  }
  const auto aMaxName = theFiles.mScoped ? "RESOURCE_ID_MAX" : theFiles.mMax;
  theFiles.mHeader += std::format("  {}\n}};\n\n", aMaxName);
  theFiles.mSource += "}};\n\n";
  theFiles.mSource += std::format("const ResourceEntry *FindResource({} theId) {{\n", theFiles.mParameter);
  theFiles.mSource +=
      "  const int anIndex = static_cast<int>(theId);\n"
      "  return anIndex >= 0 && static_cast<size_t>(anIndex) < RESOURCES.size() ? &RESOURCES[anIndex] : nullptr;\n"
      "}\n\n";
  theFiles.mSource += std::format("template <typename T>\nT *FindVariable({} theId) {{\n", theFiles.mParameter);
  theFiles.mSource +=
      "  const auto *anEntry = FindResource(theId);\n"
      "  const auto *aVariable = anEntry ? std::get_if<T *>(&anEntry->mVariable) : nullptr;\n"
      "  return aVariable ? *aVariable : nullptr;\n"
      "}\n"
      "} // namespace\n\n";
}

void GenerateAccessors(Generation &theFiles) {
  const auto &aPrefix = theFiles.mPrefix;
  const auto &aParameter = theFiles.mParameter;
  theFiles.mHeader += std::format(
      "Image *{0}LoadImageById(ResourceManager *theManager, {1} theId);\n"
      "void {0}ReplaceImageById(ResourceManager *theManager, {1} theId, Image *theImage);\n"
      "const char *{0}GetStringIdById({1} theId);\n"
      "{2} {0}GetIdByStringId(const char *theName);\n",
      aPrefix, aParameter, theFiles.mId);
  theFiles.mSource += std::format(
      "Image *{0}LoadImageById(ResourceManager *theManager, {1} theId) {{\n"
      "  if (auto **aVariable = FindVariable<Image *>(theId); aVariable && theManager) {{\n"
      "    *aVariable = theManager->LoadImage({0}GetStringIdById(theId)){3};\n"
      "    return *aVariable;\n"
      "  }}\n"
      "  return nullptr;\n"
      "}}\n\n"
      "void {0}ReplaceImageById(ResourceManager *theManager, {1} theId, Image *theImage) {{\n"
      "  if (auto **aVariable = FindVariable<Image *>(theId); aVariable && theManager) {{\n"
      "    theManager->ReplaceImage({0}GetStringIdById(theId), theImage);\n"
      "    *aVariable = theImage;\n"
      "  }}\n"
      "}}\n\n"
      "const char *{0}GetStringIdById({1} theId) {{\n"
      "  const auto *anEntry = FindResource(theId);\n"
      "  return anEntry ? anEntry->mName : \"\";\n"
      "}}\n\n"
      "{2} {0}GetIdByStringId(const char *theName) {{\n"
      "  static const auto aLookup = [] {{\n"
      "    std::unordered_map<std::string_view, {2}> aMap;\n"
      "    for (size_t i = 0; i < RESOURCES.size(); ++i) {{\n"
      "      aMap.emplace(RESOURCES[i].mName, static_cast<{2}>(i));\n"
      "    }}\n"
      "    return aMap;\n"
      "  }}();\n"
      "  const auto anEntry = aLookup.find(theName);\n"
      "  return anEntry == aLookup.end() ? {4} : anEntry->second;\n"
      "}}\n\n",
      aPrefix, aParameter, theFiles.mId, theFiles.mScoped ? ".Get()" : "", theFiles.mMax);
}

void GenerateTypeAccessors(Generation &theFiles, std::string_view theType) {
  const bool aSound = theType == "Sound";
  const auto aType = TypeName(theType);
  const auto aValueType = aSound || !theFiles.mScoped ? aType : "const " + aType;
  const std::string_view aFallback = aSound ? "-1" : "nullptr";
  theFiles.mHeader += std::format(
      "{0} {1}Get{2}ById({3} theId);\n"
      "{0}& {1}Get{2}RefById({3} theId);\n"
      "{4} {1}GetIdBy{2}({5} theValue);\n",
      aType, theFiles.mPrefix, theType, theFiles.mParameter, theFiles.mId, aValueType);
  theFiles.mSource += std::format(
      "{0} {1}Get{2}ById({3} theId) {{\n"
      "  const auto *aVariable = FindVariable<{0}>(theId);\n"
      "  return aVariable ? *aVariable : {4};\n"
      "}}\n\n"
      "{0}& {1}Get{2}RefById({3} theId) {{\n"
      "  if (auto *aVariable = FindVariable<{0}>(theId)) {{\n"
      "    return *aVariable;\n"
      "  }}\n"
      "  static thread_local {0} aFallback;\n"
      "  aFallback = {4};\n"
      "  return aFallback;\n"
      "}}\n\n"
      "{5} {1}GetIdBy{2}({6} theValue) {{\n"
      "  for (size_t i = RESOURCES.size(); i > 0; --i) {{\n"
      "    const auto aVariable = std::get_if<{0} *>(&RESOURCES[i - 1].mVariable);\n"
      "    if (aVariable && **aVariable == theValue) {{\n"
      "      return static_cast<{5}>(i - 1);\n"
      "    }}\n"
      "  }}\n"
      "  return {7};\n"
      "}}\n\n",
      aType, theFiles.mPrefix, theType, theFiles.mParameter, aFallback, theFiles.mId, aValueType, theFiles.mMax);
}

} // namespace

XmlNode LoadManifest(const fs::path &thePath) {
  auto aRoots = ReadXml(thePath);
  std::erase_if(aRoots, [](const XmlNode &theNode) { return theNode.mName == "#comment"; });
  if (aRoots.size() != 1 || aRoots.front().mName != "ResourceManifest") {
    throw std::runtime_error("Expected a ResourceManifest XML root");
  }
  return std::move(aRoots.front());
}

void SaveManifest(const fs::path &thePath, const XmlNode &theManifest) {
  std::string anXml = "<?xml version=\"1.0\"?>\n";
  AppendXml(anXml, theManifest);
  WriteFile(thePath, anXml);
}

std::vector<ResourceGroup> ListResources(const XmlNode &theManifest) {
  std::vector<ResourceGroup> aGroups;
  std::string aPathPrefix;
  std::string anIdPrefix;
  for (const auto &aNode : theManifest.mChildren) {
    if (aNode.mName == "#comment") {
      continue;
    }
    const auto anId = aNode.Attribute("id");
    if (aNode.mName != "Resources" || anId.empty()) {
      throw std::runtime_error("Expected a Resources group with an id");
    }
    auto &aGroup = aGroups.emplace_back();
    aGroup.mId = anId;
    for (const auto &anItem : aNode.mChildren) {
      if (anItem.mName == "SetDefaults") {
        if (const auto *aPath = Attribute(anItem, "path")) {
          aPathPrefix = *aPath;
          std::ranges::replace(aPathPrefix, '\\', '/');
          if (!aPathPrefix.empty() && !aPathPrefix.ends_with('/')) {
            aPathPrefix += '/';
          }
        }
        if (const auto *aPrefix = Attribute(anItem, "idprefix")) {
          anIdPrefix = *aPrefix;
        }
        continue;
      }
      if (anItem.mName == "#comment" || anItem.mName == "Particle" || anItem.mName == "Reanim") {
        // Particle and Reanim manifest entries are previewed in ResourceGen and skipped during C++ Image/Font/Sound codegen.
        continue;
      }
      if (anItem.mName != "Image" && anItem.mName != "Sound" && anItem.mName != "Font") {
        throw std::runtime_error(std::format("Unknown resource type '{}'", anItem.mName));
      }
      std::string aPath(anItem.Attribute("path"));
      if (aPath.empty()) {
        throw std::runtime_error(std::format("Missing path in resource group '{}'", anId));
      }
      std::ranges::replace(aPath, '\\', '/');
      auto &anEntry = aGroup.mEntries.emplace_back();
      anEntry.mPath = aPath.starts_with('!') ? aPath : aPathPrefix + aPath;
      const auto *anItemId = Attribute(anItem, "id");
      anEntry.mId = anIdPrefix + (anItemId ? *anItemId : anEntry.mPath.stem().string());
      anEntry.mType = anItem.mName;
      anEntry.mRows = GridSize(anItem, "rows");
      anEntry.mCols = GridSize(anItem, "cols");
    }
  }
  return aGroups;
}

void GenerateResources(const XmlNode &theManifest, const fs::path &theOutput, const ResourceOptions &theOptions) {
  auto aGroups = ListResources(theManifest);
  std::ranges::sort(aGroups, {}, &ResourceGroup::mId);
  std::set<std::string_view> aNames;
  std::set<std::string_view> aGroupNames;
  if (!theOptions.mPrefix.empty()) {
    ValidateIdentifier(theOptions.mPrefix);
  }
  for (const auto &aGroup : aGroups) {
    ValidateIdentifier(aGroup.mId);
    if (!aGroupNames.insert(aGroup.mId).second) {
      throw std::runtime_error(std::format("Duplicate resource group '{}'", aGroup.mId));
    }
    for (const auto &anEntry : aGroup.mEntries) {
      ValidateIdentifier(anEntry.mId);
      if (!aNames.insert(anEntry.mId).second) {
        throw std::runtime_error(std::format("Duplicate resource id '{}'", anEntry.mId));
      }
    }
  }

  auto aBase = theOutput;
  const auto anInputExt = aBase.extension().string();
  if (anInputExt == ".hpp" || anInputExt == ".h" || anInputExt == ".cpp") {
    aBase.replace_extension();
  }
  const bool aScoped = theOptions.mResodded || theOptions.mExtension == "hpp" ||
                       (theOptions.mExtension.empty() && anInputExt == ".hpp");
  const auto *aDefaultExt = aScoped ? "hpp" : "h";
  const auto anExt = theOptions.mExtension.empty() ? aDefaultExt : theOptions.mExtension;
  if (anExt != "h" && anExt != "hpp") {
    throw std::invalid_argument("--ext must be h or hpp");
  }
  const auto aHeaderName = std::format("{}.{}", aBase.filename().string(), anExt);
  const auto *const aManager = aScoped ? "SexyAppFramework/ResourceManager.hpp" : "SexyAppFramework/ResourceManager.h";
  Generation aFiles;
  aFiles.mHeader = "#pragma once\n\nnamespace Sexy {\nclass ResourceManager;\nclass Image;\nclass Font;\n";
  aFiles.mSource = std::format("#include {}\n#include {}\n\n",
                               Include(theOptions.mHeader.empty() ? aHeaderName : theOptions.mHeader),
                               Include(theOptions.mManager.empty() ? aManager : theOptions.mManager));
  aFiles.mSource += "#include <array>\n#include <cstddef>\n#include <string_view>\n#include <unordered_map>\n#include <variant>\n\nnamespace Sexy {\n\n";
  aFiles.mPrefix = theOptions.mPrefix;
  aFiles.mId = theOptions.mPrefix + "ResourceId";
  aFiles.mParameter = aScoped ? aFiles.mId : "int";
  aFiles.mMax = aScoped ? aFiles.mId + "::RESOURCE_ID_MAX" : theOptions.mPrefix + "RESOURCE_ID_MAX";
  aFiles.mScoped = aScoped;
  GenerateGroups(aFiles, aGroups);
  GenerateLookupTable(aFiles, aGroups);
  GenerateAccessors(aFiles);
  for (const std::string_view aType : {"Image", "Font", "Sound"}) {
    GenerateTypeAccessors(aFiles, aType);
  }
  aFiles.mHeader += "} // namespace Sexy\n";
  aFiles.mSource += "} // namespace Sexy\n";
  WriteFile(aBase.string() + '.' + anExt, aFiles.mHeader);
  WriteFile(aBase.string() + ".cpp", aFiles.mSource);
}

int RunResource(Arguments theArgs) {
  if (WantsHelp(theArgs)) {
    std::print("Usage: ResoddedTools resource generate <manifest> <output>\n"
               "  [--prefix <name>] [--header <path>] [--manager <path>] [--ext <h|hpp>] [--format <standard|resodded>]\n");
    return 0;
  }
  ResourceOptions anOptions;
  std::vector<std::string_view> aPaths;
  for (size_t i = 0; i < theArgs.size(); ++i) {
    const auto anArg = theArgs[i];
    if (anArg == "--prefix") {
      anOptions.mPrefix = OptionValue(theArgs, i);
    } else if (anArg == "--header") {
      anOptions.mHeader = OptionValue(theArgs, i);
    } else if (anArg == "--manager") {
      anOptions.mManager = OptionValue(theArgs, i);
    } else if (anArg == "--ext") {
      anOptions.mExtension = OptionValue(theArgs, i);
    } else if (anArg == "--format") {
      const auto aFormat = OptionValue(theArgs, i);
      if (aFormat != "standard" && aFormat != "resodded") {
        throw std::invalid_argument("Resource format must be standard or resodded");
      }
      anOptions.mResodded = aFormat == "resodded";
    } else if (anArg.starts_with('-')) {
      throw std::invalid_argument(std::format("Unknown resource option '{}'", anArg));
    } else {
      aPaths.push_back(anArg);
    }
  }
  if (aPaths.size() != 3 || aPaths[0] != "generate") {
    throw std::invalid_argument("Expected resource generate <manifest> <output> [options]");
  }
  GenerateResources(LoadManifest(aPaths[1]), aPaths[2], anOptions);
  std::println("Generated C++ resource accessors at {}", aPaths[2]);
  return 0;
}

} // namespace Tools
