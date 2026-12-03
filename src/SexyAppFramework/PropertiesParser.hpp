#pragma once

#include <memory>
#include <string>
#include <vector>

#include "Properties.hpp"

namespace Sexy {

class Buffer;
class XMLParser;

class PropertiesParser {
public:
  Properties &mProperties;
  std::unique_ptr<XMLParser> mXMLParser;
  std::string mError;
  bool mHasFailed = false;

protected:
  void Fail(const std::string &theErrorText);

  bool ParseSingleElement(std::string *theString);
  bool ParseStringArray(std::vector<std::string> *theStringVector);
  bool ParseProperties();
  bool DoParseProperties();

public:
  explicit PropertiesParser(Properties &theProperties);
  virtual ~PropertiesParser();

  bool ParsePropertiesFile(const std::string &theFilename);
  bool ParsePropertiesBuffer(const Buffer &theBuffer);
  std::string GetErrorText() const;
};

} // namespace Sexy
