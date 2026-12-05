#include "Xml.hpp"

#include <cstddef>
#include <filesystem>
#include <format>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

#include "SexyAppFramework/XMLParser.hpp"

namespace Tools {

std::string_view XmlNode::Attribute(std::string_view theName) const {
  for (const auto &[aName, aValue] : mAttributes) {
    if (aName == theName) {
      return aValue;
    }
  }
  return {};
}

std::vector<XmlNode> ReadXml(const fs::path &thePath) {
  Sexy::XMLParser aParser;
  aParser.AllowComments(true);
  if (!aParser.OpenFile(thePath.string())) {
    throw std::runtime_error(std::format("{}: {}", thePath.string(), aParser.GetErrorText()));
  }

  std::vector<XmlNode> aRoots;
  std::vector<XmlNode *> aStack;
  Sexy::XMLElement anElement;
  while (aParser.NextElement(&anElement)) {
    switch (anElement.mType) {
    case Sexy::XMLElement::TYPE_START: {
      auto &aChildren = aStack.empty() ? aRoots : aStack.back()->mChildren;
      auto &aNode = aChildren.emplace_back();
      aNode.mName = anElement.mValue;
      for (const auto &anAttribute : anElement.mAttributeIteratorList) {
        aNode.mAttributes.emplace_back(anAttribute->first, anAttribute->second);
      }
      aStack.push_back(&aNode);
      if (aStack.size() > 128) {
        throw std::runtime_error("XML nesting exceeds 128 levels");
      }
      break;
    }
    case Sexy::XMLElement::TYPE_COMMENT: {
      auto &aChildren = aStack.empty() ? aRoots : aStack.back()->mChildren;
      auto &aNode = aChildren.emplace_back();
      aNode.mName = "#comment";
      aNode.mText = anElement.mValue;
      break;
    }
    case Sexy::XMLElement::TYPE_END:
      aStack.pop_back();
      break;
    case Sexy::XMLElement::TYPE_ELEMENT:
      if (aStack.empty()) {
        throw std::runtime_error("Unexpected XML text outside an element");
      }
      aStack.back()->mText += anElement.mValue;
      break;
    default:
      break;
    }
  }
  if (aParser.HasFailed() || !aStack.empty()) {
    const auto aReason = aParser.HasFailed() ? aParser.GetErrorText() : "Missing closing tag";
    throw std::runtime_error(std::format("{}:{}: {}", thePath.string(), aParser.GetCurrentLineNum(), aReason));
  }
  return aRoots;
}

std::string EscapeXml(std::string_view theText) {
  std::string aResult;
  for (const char aChar : theText) {
    switch (aChar) {
    case '&':
      aResult += "&amp;";
      break;
    case '<':
      aResult += "&lt;";
      break;
    case '>':
      aResult += "&gt;";
      break;
    case '"':
      aResult += "&quot;";
      break;
    default:
      aResult += aChar;
      break;
    }
  }
  return aResult;
}

void AppendXml(std::string &theOutput, const XmlNode &theNode, size_t theDepth) {
  const std::string anIndent(theDepth * 2, ' ');
  if (theNode.mName == "#comment") {
    theOutput += std::format("{}<!--{}-->\n", anIndent, theNode.mText);
    return;
  }
  theOutput += std::format("{}<{}", anIndent, theNode.mName);
  for (const auto &[aName, aValue] : theNode.mAttributes) {
    theOutput += std::format(" {}=\"{}\"", aName, EscapeXml(aValue));
  }
  if (theNode.mText.empty() && theNode.mChildren.empty()) {
    // The framework parser accepts the spaced empty-element form.
    theOutput += " />\n";
    return;
  }
  theOutput += '>';
  theOutput += EscapeXml(theNode.mText);
  if (!theNode.mChildren.empty()) {
    theOutput += '\n';
    for (const auto &aChild : theNode.mChildren) {
      AppendXml(theOutput, aChild, theDepth + 1);
    }
    theOutput += anIndent;
  }
  theOutput += std::format("</{}>\n", theNode.mName);
}

} // namespace Tools
