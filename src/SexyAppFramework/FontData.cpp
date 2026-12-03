#include <cmath>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "Common.hpp"
#include "Encoding.hpp"
#include "ImageFont.hpp"
#include <PakInterface.hpp>

using namespace Sexy;

DataElement *FontData::Dereference(const std::string &theString) {
  std::string const aDefineName = StringToUpper(theString);

  auto const anItr = mDefineMap.find(aDefineName);
  if (anItr != mDefineMap.end()) {
    return anItr->second.get();
  }
  return nullptr;
}

bool FontData::IsImmediate(const std::string &theString) {
  return (((theString[0] >= '0') && (theString[0] <= '9')) || (theString[0] == '-') || (theString[0] == '+') ||
          (theString[0] == '\'') || (theString[0] == '"'));
}

std::string FontData::Unquote(const std::string &theQuotedString) {
  if ((theQuotedString[0] == '\'') || (theQuotedString[0] == '"')) {
    char const aQuoteChar = theQuotedString[0];
    std::string aLiteralString;
    bool aLastWasQuote = false;

    for (uint32_t i = 0; i < theQuotedString.length(); i++) {
      if (theQuotedString[i] == aQuoteChar) {
        if (aLastWasQuote) {
          aLiteralString += aQuoteChar;
        }

        aLastWasQuote = true;
      } else {
        aLiteralString += theQuotedString[i];
        aLastWasQuote = false;
      }
    }

    return aLiteralString;
  }
  return theQuotedString;
}

bool FontData::GetValues(ListDataElement *theSource, ListDataElement *theValues) {
  theValues->mElementVector.clear();

  for (auto &aSourceNum : theSource->mElementVector) {
    if (aSourceNum->mIsList) {
      auto aChildList = std::make_unique<ListDataElement>();
      if (!GetValues(static_cast<ListDataElement *>(aSourceNum.get()), aChildList.get())) {
        return false;
      }

      theValues->mElementVector.push_back(std::move(aChildList));
    } else {
      std::string aString = static_cast<SingleDataElement *>(aSourceNum.get())->mString;

      if (!aString.empty()) {
        if ((aString[0] == '\'') || (aString[0] == '"')) {
          theValues->mElementVector.push_back(std::make_unique<SingleDataElement>(Unquote(aString)));
        } else if (IsImmediate(aString)) {
          theValues->mElementVector.push_back(std::make_unique<SingleDataElement>(aString));
        } else {
          std::string const aDefineName = StringToUpper(aString);

          auto const anItr = mDefineMap.find(aDefineName);

          if (anItr == mDefineMap.end()) {
            Error("Unable to Dereference \"" + aString + "\"");
            return false;
          }

          theValues->mElementVector.push_back(anItr->second->Duplicate());
        }
      }
    }
  }

  return true;
}

std::string FontData::DataElementToString(DataElement *theDataElement) {
  if (theDataElement->mIsList) {
    auto *aListDataElement = static_cast<ListDataElement *>(theDataElement);

    std::string aString = "(";

    for (uint32_t i = 0; i < aListDataElement->mElementVector.size(); i++) {
      if (i != 0) {
        aString += ", ";
      }

      aString += DataElementToString(aListDataElement->mElementVector[i].get());
    }

    aString += ')';

    return aString;
  }
  auto const *aSingleDataElement = static_cast<SingleDataElement *>(theDataElement);
  return aSingleDataElement->mString;
}

bool FontData::DataToString(DataElement *theSource, std::string *theString) {
  *theString = "";

  if (theSource->mIsList) {
    return false;
  }

  std::string const aDefName = (static_cast<SingleDataElement *>(theSource))->mString;

  DataElement *aDataElement = Dereference(aDefName);

  if (aDataElement != nullptr) {
    if (aDataElement->mIsList) {
      return false;
    }

    *theString = Unquote((static_cast<SingleDataElement *>(aDataElement))->mString);
  } else {
    *theString = Unquote(aDefName);
  }

  return true;
}

bool FontData::DataToInt(DataElement *theSource, int *theInt) {
  *theInt = 0;

  std::string aTempString;
  if (!DataToString(theSource, &aTempString)) {
    return false;
  }

  if (!StringToInt(aTempString, theInt)) {
    return false;
  }

  return true;
}

bool FontData::DataToStringVector(DataElement *theSource, std::vector<std::string> *theStringVector) {
  theStringVector->clear();

  ListDataElement aStaticValues;
  ListDataElement *aValues = nullptr;

  if (theSource->mIsList) {
    if (!GetValues(static_cast<ListDataElement *>(theSource), &aStaticValues)) {
      return false;
    }

    aValues = &aStaticValues;
  } else {
    std::string const aDefName = (static_cast<SingleDataElement *>(theSource))->mString;

    DataElement *aDataElement = Dereference(aDefName);

    if (aDataElement == nullptr) {
      Error("Unable to Dereference \"" + aDefName + "\"");
      return false;
    }

    if (!aDataElement->mIsList) {
      return false;
    }

    aValues = static_cast<ListDataElement *>(aDataElement);
  }

  for (auto &anElement : aValues->mElementVector) {
    if (anElement->mIsList) {
      theStringVector->clear();
      return false;
    }

    auto const *aSingleDataElement = static_cast<SingleDataElement *>(anElement.get());

    theStringVector->push_back(aSingleDataElement->mString);
  }

  return true;
}

bool FontData::DataToList(DataElement *theSource, ListDataElement *theValues) {
  if (theSource->mIsList) {
    return GetValues(static_cast<ListDataElement *>(theSource), theValues);
  }

  DataElement *aDataElement = Dereference((static_cast<SingleDataElement *>(theSource))->mString);

  if ((aDataElement == nullptr) || (!aDataElement->mIsList)) {
    return false;
  }

  auto const *aListElement = static_cast<ListDataElement *>(aDataElement);

  *theValues = *aListElement;

  return true;
}

bool FontData::DataToIntVector(DataElement *theSource, std::vector<int> *theIntVector) {
  theIntVector->clear();

  std::vector<std::string> aStringVector;
  if (!DataToStringVector(theSource, &aStringVector)) {
    return false;
  }

  for (const auto &aString : aStringVector) {
    int aIntVal = 0;
    if (!StringToInt(aString, &aIntVal)) {
      return false;
    }

    theIntVector->push_back(aIntVal);
  }

  return true;
}

bool FontData::DataToDoubleVector(DataElement *theSource, std::vector<double> *theDoubleVector) {
  theDoubleVector->clear();

  std::vector<std::string> aStringVector;
  if (!DataToStringVector(theSource, &aStringVector)) {
    return false;
  }

  for (const auto &aString : aStringVector) {
    double aDoubleVal = NAN;
    if (!StringToDouble(aString, &aDoubleVal)) {
      return false;
    }

    theDoubleVector->push_back(aDoubleVal);
  }

  return true;
}

bool FontData::ParseToList(std::string::const_iterator &it, const std::string::const_iterator &theEnd,
                           ListDataElement *theList, bool theExpectListEnd) {
  bool aInSingleQuotes = false;
  bool aInDoubleQuotes = false;
  bool aEscaped = false;

  SingleDataElement *aCurSingleDataElement = nullptr;

  while (it != theEnd) {
    const uint32_t aChar = utf8::next(it, theEnd);
    if (!std::exchange(aEscaped, false)) {
      if (aChar == '\'' && !aInDoubleQuotes) {
        aInSingleQuotes = !aInSingleQuotes;
      } else if (aChar == '"' && !aInSingleQuotes) {
        aInDoubleQuotes = !aInDoubleQuotes;
      }

      if (aChar == '\\') {
        aEscaped = true;
        continue;
      }
      if (!aInSingleQuotes && !aInDoubleQuotes) {
        switch (aChar) {
        case ')':
          if (!theExpectListEnd) {
            Error("Unexpected List End");
          }
          return theExpectListEnd;
        case '(': {
          if (aCurSingleDataElement != nullptr) {
            Error("Unexpected List Start");
            return false;
          }
          auto aChildList = std::make_unique<ListDataElement>();
          if (!ParseToList(it, theEnd, aChildList.get(), true)) {
            return false;
          }
          theList->mElementVector.push_back(std::move(aChildList));
          continue;
        }
        case ' ':
        case '\t':
        case '\n':
        case ',':
          aCurSingleDataElement = nullptr;
          continue;
        default:
          break;
        }
      }
    }

    if (aCurSingleDataElement == nullptr) {
      auto aElement = std::make_unique<SingleDataElement>();
      aCurSingleDataElement = aElement.get();
      theList->mElementVector.push_back(std::move(aElement));
    }
    utf8::append(aChar, aCurSingleDataElement->mString);
  }

  if (aInSingleQuotes) {
    Error("Unterminated Single Quotes");
    return false;
  }

  if (aInDoubleQuotes) {
    Error("Unterminated Double Quotes");
    return false;
  }

  if (theExpectListEnd) {
    Error("Unterminated List");
    return false;
  }

  return true;
}

bool FontData::ParseDescriptorLine(const std::string &theDescriptorLine) {
  ListDataElement aParams;
  auto it = theDescriptorLine.begin();
  if (!ParseToList(it, theDescriptorLine.end(), &aParams, false)) {
    return false;
  }

  if (!aParams.mElementVector.empty()) {
    if (aParams.mElementVector[0]->mIsList) {
      Error("Missing Command");
      return false;
    }

    if (!HandleCommand(aParams)) {
      return false;
    }
  }

  return true;
}

namespace {

void ReadDescriptorCommand(FontData &theData,
                           std::string::const_iterator &theNext,
                           std::string::const_iterator theEnd,
                           uint32_t &theBufferedChar,
                           int &theLineCount) {
  bool aSkipLine = false;
  bool aAtLineStart = true;
  bool aInSingleQuotes = false;
  bool aInDoubleQuotes = false;
  bool aEscaped = false;
  bool aIsIndented = false;

  while (theBufferedChar != 0 || theNext != theEnd) {
    const uint32_t aChar = theBufferedChar != 0 ? std::exchange(theBufferedChar, 0) : utf8::next(theNext, theEnd);
    if (aChar == '\r') {
      continue;
    }

    const bool aNewLine = aChar == '\n';
    if (aNewLine) {
      ++theLineCount;
    }

    if (aAtLineStart) {
      if (aChar == ' ' || aChar == '\t') {
        aIsIndented = true;
        continue;
      }
      if (aNewLine) {
        continue;
      }
      if ((theData.mCmdSep & FontData::CMDSEP_NO_INDENT) != 0 && !aIsIndented && !theData.mCurrentLine.empty()) {
        theBufferedChar = aChar;
        return;
      }
      aSkipLine = aChar == '#';
      aAtLineStart = false;
    }

    if (aNewLine) {
      aIsIndented = false;
      aAtLineStart = true;
    }
    if (aSkipLine) {
      aSkipLine = !aNewLine;
      continue;
    }

    if (aChar == '\\' && (aInSingleQuotes || aInDoubleQuotes) && !aEscaped) {
      aEscaped = true;
      continue;
    }
    if (aChar == '\'' && !aInDoubleQuotes && !aEscaped) {
      aInSingleQuotes = !aInSingleQuotes;
    }
    if (aChar == '"' && !aInSingleQuotes && !aEscaped) {
      aInDoubleQuotes = !aInDoubleQuotes;
    }
    if (aChar == ';' && (theData.mCmdSep & FontData::CMDSEP_SEMICOLON) != 0 &&
        !aInSingleQuotes && !aInDoubleQuotes) {
      return;
    }

    if (aEscaped) {
      theData.mCurrentLine += '\\';
      aEscaped = false;
    }
    if (theData.mCurrentLine.empty()) {
      theData.mCurrentLineNum = theLineCount + 1;
    }
    utf8::append(aChar, theData.mCurrentLine);
  }
}

} // namespace

bool FontData::LoadDescriptor(const std::string &theFileName) {
  mCurrentLineNum = 0;
  int aLineCount = 0;
  bool aHasErrors = false;

  mError.clear();

  std::optional<std::vector<uint8_t>> aFile = gPakInterface.ReadFile(theFileName);
  if (!aFile || aFile->empty()) {
    return false;
  }

  std::string const aBytes(aFile->begin(), aFile->end());

  auto aDecoded = Sexy::ConvertToUtf8IfNeeded(aBytes);
  const auto &aStream = aDecoded ? *aDecoded : aBytes;
  auto it = aStream.begin();
  auto const end = aStream.end();

  uint32_t aBuffChar = 0; // really a Codepoint

  while (it != end) {
    ReadDescriptorCommand(*this, it, end, aBuffChar, aLineCount);
    if (!mCurrentLine.empty()) {
      if (!ParseDescriptorLine(mCurrentLine)) {
        aHasErrors = true;
        break;
      }

      // Apparently VC6 doesn't have a clear() function for basic_strings
      mCurrentLine.erase();
    }
  }

  // Apparently VC6 doesn't have a clear() function for basic_strings
  mCurrentLine.erase();
  mCurrentLineNum = 0;

  return !aHasErrors;
}
