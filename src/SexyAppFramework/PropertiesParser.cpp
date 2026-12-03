#include "PropertiesParser.hpp"

#include <format>
#include <memory>
#include <string>
#include <vector>

#include "Buffer.hpp"
#include "Common.hpp"
#include "Properties.hpp"
#include "XMLParser.hpp"

using namespace Sexy;

PropertiesParser::PropertiesParser(Properties &theProperties) : mProperties(theProperties) {
}

void PropertiesParser::Fail(const std::string &theErrorText) {
  if (!mHasFailed) {
    mHasFailed = true;
    mError = theErrorText;
    if (mXMLParser != nullptr) {
      int aLineNum = mXMLParser->GetCurrentLineNum();
      if (aLineNum > 0) {
        mError += std::format(" on Line {}", aLineNum);
      }
      if (!mXMLParser->GetFileName().empty()) {
        mError += std::format(" in File '{}'", mXMLParser->GetFileName());
      }
    }
  }
}

PropertiesParser::~PropertiesParser() = default;

bool PropertiesParser::ParseSingleElement(std::string *theString) {
  *theString = "";

  for (;;) {
    XMLElement aXMLElement;
    if (!mXMLParser->NextElement(&aXMLElement)) {
      return false;
    }

    if (aXMLElement.mType == XMLElement::TYPE_START) {
      Fail("Unexpected Section: '" + aXMLElement.mValue + "'");
      return false;
    }
    if (aXMLElement.mType == XMLElement::TYPE_ELEMENT) {
      *theString = aXMLElement.mValue;
    } else if (aXMLElement.mType == XMLElement::TYPE_END) {
      return true;
    }
  }
}

bool PropertiesParser::ParseStringArray(std::vector<std::string> *theStringVector) {
  theStringVector->clear();

  for (;;) {
    XMLElement aXMLElement;
    if (!mXMLParser->NextElement(&aXMLElement)) {
      return false;
    }

    if (aXMLElement.mType == XMLElement::TYPE_START) {
      if (aXMLElement.mValue == "String") {
        std::string aString;

        if (!ParseSingleElement(&aString)) {
          return false;
        }

        theStringVector->push_back(aString);
      } else {
        Fail("Invalid Section '" + aXMLElement.mValue + "'");
        return false;
      }
    } else if (aXMLElement.mType == XMLElement::TYPE_ELEMENT) {
      Fail("Element Not Expected '" + aXMLElement.mValue + "'");
      return false;
    } else if (aXMLElement.mType == XMLElement::TYPE_END) {
      return true;
    }
  }
}

bool PropertiesParser::ParseProperties() {
  for (;;) {
    XMLElement aXMLElement;
    if (!mXMLParser->NextElement(&aXMLElement)) {
      return false;
    }

    if (aXMLElement.mType == XMLElement::TYPE_END) {
      return true;
    }
    if (aXMLElement.mType == XMLElement::TYPE_ELEMENT) {
      Fail("Element Not Expected '" + aXMLElement.mValue + "'");
      return false;
    }
    if (aXMLElement.mType != XMLElement::TYPE_START) {
      continue;
    }

    if (aXMLElement.mValue == "String") {
      std::string aDef;
      if (!ParseSingleElement(&aDef)) {
        return false;
      }

      std::string const anId = aXMLElement.mAttributes["id"];
      mProperties.SetString(anId, aDef);
    } else if (aXMLElement.mValue == "StringArray") {
      std::vector<std::string> aDef;

      if (!ParseStringArray(&aDef)) {
        return false;
      }

      std::string const anId = aXMLElement.mAttributes["id"];

      mProperties.SetStringVector(anId, aDef);
    } else if (aXMLElement.mValue == "Boolean") {
      std::string aVal;

      if (!ParseSingleElement(&aVal)) {
        return false;
      }

      aVal = Upper(aVal);

      bool aBoolVal = false;
      if ((aVal == "1") || (aVal == "YES") || (aVal == "ON") || (aVal == "TRUE")) {
        aBoolVal = true;
      } else if ((aVal == "0") || (aVal == "NO") || (aVal == "OFF") || (aVal == "FALSE")) {
        aBoolVal = false;
      } else {
        Fail("Invalid Boolean Value: '" + aVal + "'");
        return false;
      }

      std::string const anId = aXMLElement.mAttributes["id"];

      mProperties.SetBoolean(anId, aBoolVal);
    } else if (aXMLElement.mValue == "Integer") {
      std::string aVal;

      if (!ParseSingleElement(&aVal)) {
        return false;
      }

      int anInt = 0;
      if (!StringToInt(aVal, &anInt)) {
        Fail("Invalid Integer Value: '" + aVal + "'");
        return false;
      }

      std::string const anId = aXMLElement.mAttributes["id"];

      mProperties.SetInteger(anId, anInt);
    } else if (aXMLElement.mValue == "Double") {
      std::string aVal;

      if (!ParseSingleElement(&aVal)) {
        return false;
      }

      double aDouble = 0.0;
      if (!StringToDouble(aVal, &aDouble)) {
        Fail("Invalid Double Value: '" + aVal + "'");
        return false;
      }

      std::string const anId = aXMLElement.mAttributes["id"];

      mProperties.SetDouble(anId, aDouble);
    } else {
      Fail("Invalid Section '" + aXMLElement.mValue + "'");
      return false;
    }
  }
}

bool PropertiesParser::DoParseProperties() {
  if (!mXMLParser->HasFailed()) {
    for (;;) {
      XMLElement aXMLElement;
      if (!mXMLParser->NextElement(&aXMLElement)) {
        break;
      }

      if (aXMLElement.mType == XMLElement::TYPE_START) {
        if (aXMLElement.mValue == "Properties") {
          if (!ParseProperties()) {
            break;
          }
        } else {
          Fail("Invalid Section '" + aXMLElement.mValue + "'");
          break;
        }
      } else if (aXMLElement.mType == XMLElement::TYPE_ELEMENT) {
        Fail("Element Not Expected '" + aXMLElement.mValue + "'");
        break;
      }
    }
  }

  if (mXMLParser->HasFailed()) {
    Fail(mXMLParser->GetErrorText());
  }

  mXMLParser.reset();

  return !mHasFailed;
}

bool PropertiesParser::ParsePropertiesBuffer(const Buffer &theBuffer) {
  mXMLParser = std::make_unique<XMLParser>();
  std::string aString;
  if (!theBuffer.ToUTF8String(&aString)) {
    Fail("Failed to convert properties buffer to UTF-8 string");
    mXMLParser.reset();
    return false;
  }

  mXMLParser->SetStringSource(aString);
  return DoParseProperties();
}

bool PropertiesParser::ParsePropertiesFile(const std::string &theFilename) {
  mXMLParser = std::make_unique<XMLParser>();
  mXMLParser->OpenFile(theFilename);
  return DoParseProperties();
}

std::string PropertiesParser::GetErrorText() const {
  return mError;
}
