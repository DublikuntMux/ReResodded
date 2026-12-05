#pragma once

#include <cstddef>
#include <filesystem>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "Files.hpp"

namespace Tools {

struct XmlNode {
  std::string mName;
  std::string mText{};
  std::vector<std::pair<std::string, std::string>> mAttributes{};
  std::vector<XmlNode> mChildren{};

  std::string_view Attribute(std::string_view theName) const;
};

std::vector<XmlNode> ReadXml(const fs::path &thePath);
std::string EscapeXml(std::string_view theText);
void AppendXml(std::string &theOutput, const XmlNode &theNode, size_t theDepth = 0);

} // namespace Tools
