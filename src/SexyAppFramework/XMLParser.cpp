#include "XMLParser.hpp"

#include <array>
#include <bit>
#include <cctype>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "Common.hpp"
#include <PakInterface.hpp>

namespace {
uint16_t FromLittleEndian(uint16_t theValue) {
  return std::endian::native == std::endian::little ? theValue : std::byteswap(theValue);
}

uint16_t FromBigEndian(uint16_t theValue) {
  return std::endian::native == std::endian::big ? theValue : std::byteswap(theValue);
}

} // namespace

using namespace Sexy;

XMLParser::XMLParser() : mGetCharFunc(&XMLParser::GetUTF8Char) {
}

bool XMLParser::ReadBytes(void *theDst, size_t theCount) {
  if (mFilePos <= mFileData.size() && theCount <= mFileData.size() - mFilePos) {
    std::memcpy(theDst, mFileData.data() + mFilePos, theCount);
    mFilePos += theCount;
    return true;
  }
  return false;
}

void XMLParser::SetEncodingType(XMLEncodingType theEncoding) {
  switch (theEncoding) {
  case XMLEncodingType::ASCII:
    mGetCharFunc = &XMLParser::GetAsciiChar;
    mForcedEncodingType = true;
    break;
  case XMLEncodingType::UTF_8:
    mGetCharFunc = &XMLParser::GetUTF8Char;
    mForcedEncodingType = true;
    break;
  case XMLEncodingType::UTF_16:
    mGetCharFunc = &XMLParser::GetUTF16Char;
    mForcedEncodingType = true;
    break;
  case XMLEncodingType::UTF_16_LE:
    mGetCharFunc = &XMLParser::GetUTF16LEChar;
    mForcedEncodingType = true;
    break;
  case XMLEncodingType::UTF_16_BE:
    mGetCharFunc = &XMLParser::GetUTF16BEChar;
    mForcedEncodingType = true;
    break;
  }
}

void XMLParser::Fail(const std::string &theErrorText) {
  mHasFailed = true;
  mErrorText = theErrorText;
}

void XMLParser::Init() {
  mSection = "";
  mLineNum = 1;
  mHasFailed = false;
  mErrorText = "";
  mFirstChar = true;
  mByteSwap = false;
  mFilePos = 0;
}

bool XMLParser::AddAttribute(XMLElement *theElement,
                             const std::string &theAttributeKey,
                             const std::string &theAttributeValue) {
  std::pair<XMLParamMap::iterator, bool> aRet;

  aRet = theElement->mAttributes.insert(XMLParamMap::value_type(theAttributeKey, theAttributeValue));
  if (!aRet.second) {
    aRet.first->second = theAttributeValue;
  }

  if (theAttributeKey != "/") {
    theElement->mAttributeIteratorList.push_back(aRet.first);
  }

  return aRet.second;
}

bool XMLParser::GetAsciiChar(char *theChar, bool *theError) {
  *theError = false;
  char aChar = 0;
  if (!ReadBytes(&aChar, 1)) {
    return false;
  }

  *theChar = aChar;
  return true;
}

bool XMLParser::GetUTF8Char(char *theChar, bool *theError) {
  static constexpr auto MASKS = std::to_array<unsigned int>({
      0xC0, // 1 extra byte
      0xE0, // 2 extra bytes
      0xF0, // 3 extra bytes
      0xF8, // 4 extra bytes
      0xFC, // 5 extra bytes
  });
  *theError = true;

  uint8_t aByte = 0;
  if (ReadBytes(&aByte, 1)) {
    unsigned int aTempChar = aByte;
    if ((aTempChar & 0x80u) != 0) {
      if ((aTempChar & 0xC0u) != 0xC0) {
        return false;
      }

      std::array<unsigned int, 6> aBytesRead{};
      aBytesRead.front() = aTempChar;
      size_t aByteIndex = 1;

      int aLen = 1;
      for (; aLen < static_cast<int>(MASKS.size()); ++aLen) {
        if ((aTempChar & MASKS[aLen]) == ((MASKS[aLen] << 1u) & MASKS[aLen])) {
          break;
        }
      }
      if (aLen >= static_cast<int>(MASKS.size())) {
        return false;
      }

      aTempChar &= ~MASKS[aLen];
      int const aTotalLen = aLen + 1;

      uint8_t anExtraByte = 0;
      while (aLen > 0) {
        if (!ReadBytes(&anExtraByte, 1)) {
          return false;
        }
        const unsigned int anExtraChar = anExtraByte;
        if ((anExtraChar & 0xC0u) != 0x80) {
          return false;
        }

        aBytesRead[aByteIndex++] = anExtraChar;

        aTempChar = (aTempChar << 6u) | (anExtraChar & 0x3Fu);
        --aLen;
      }

      bool aValid = true;
      switch (aTotalLen) {
      case 2:
        aValid = (aBytesRead[0] & 0x3Eu) != 0;
        break;
      case 3:
        aValid = (aBytesRead[0] & 0x1Fu) != 0 || (aBytesRead[1] & 0x20u) != 0;
        break;
      case 4:
        aValid = (aBytesRead[0] & 0x0Fu) != 0 || (aBytesRead[1] & 0x30u) != 0;
        break;
      case 5:
        aValid = (aBytesRead[0] & 0x07u) != 0 || (aBytesRead[1] & 0x38u) != 0;
        break;
      case 6:
        aValid = (aBytesRead[0] & 0x03u) != 0 || (aBytesRead[1] & 0x3Cu) != 0;
        break;
      default:
        return false;
      }
      if (!aValid) {
        return false;
      }
    }

    if ((aTempChar >= 0xD800 && aTempChar <= 0xDFFF) || (aTempChar >= 0xFFFE && aTempChar <= 0xFFFF)) {
      return false;
    }

    if (aTempChar == 0xFEFF && mFirstChar) {
      mFirstChar = false;
      return GetUTF8Char(theChar, theError);
    }

    *theChar = static_cast<char>(aTempChar);
    *theError = false;
    return true;
  }

  *theError = false;
  return false;
}

bool XMLParser::GetUTF16Char(char *theChar, bool *theError) {
  *theError = false;
  uint16_t aTempChar = 0;
  if (!ReadBytes(&aTempChar, 2)) {
    return false;
  }

  if (mFirstChar) {
    mFirstChar = false;
    if (aTempChar == 0xFEFF) {
      mByteSwap = false;
      return GetUTF16Char(theChar, theError);
    }
    if (aTempChar == 0xFFFE) {
      mByteSwap = true;
      return GetUTF16Char(theChar, theError);
    }
  }
  if (mByteSwap) {
    aTempChar = std::byteswap(aTempChar);
  }

  if ((aTempChar & 0xFC00u) == 0xD800) {
    uint16_t aNextChar = 0;
    if (!ReadBytes(&aNextChar, 2)) {
      *theError = true;
      return false;
    }

    if (mByteSwap) {
      aNextChar = std::byteswap(aNextChar);
    }
    if ((aNextChar & 0xFC00u) == 0xDC00) {
      *theChar = static_cast<char>((((aTempChar & 0x03FFu) << 10u) | (aNextChar & 0x03FFu)) + 0x10000);
    } else {
      *theError = true;
      return false;
    }
  } else {
    *theChar = static_cast<char>(aTempChar);
  }

  return true;
}

bool XMLParser::GetUTF16LEChar(char *theChar, bool *theError) {
  *theError = false;
  uint16_t aTempChar = 0;
  if (!ReadBytes(&aTempChar, 2)) {
    return false;
  }

  aTempChar = FromLittleEndian(aTempChar);

  if ((aTempChar & 0xFC00u) == 0xD800) {
    uint16_t aNextChar = 0;
    if (!ReadBytes(&aNextChar, 2)) {
      *theError = true;
      return false;
    }

    aNextChar = FromLittleEndian(aNextChar);
    if ((aNextChar & 0xFC00u) == 0xDC00) {
      *theChar = static_cast<char>((((aTempChar & 0x03FFu) << 10u) | (aNextChar & 0x03FFu)) + 0x10000);
    } else {
      *theError = true;
      return false;
    }
  } else {
    *theChar = static_cast<char>(aTempChar);
  }

  return true;
}

bool XMLParser::GetUTF16BEChar(char *theChar, bool *theError) {
  *theError = false;
  uint16_t aTempChar = 0;
  if (!ReadBytes(&aTempChar, 2)) {
    return false;
  }

  aTempChar = FromBigEndian(aTempChar);

  if ((aTempChar & 0xFC00u) == 0xD800) {
    uint16_t aNextChar = 0;
    if (!ReadBytes(&aNextChar, 2)) {
      *theError = true;
      return false;
    }

    aNextChar = FromBigEndian(aNextChar);
    if ((aNextChar & 0xFC00u) == 0xDC00) {
      *theChar = static_cast<char>((((aTempChar & 0x03FFu) << 10u) | (aNextChar & 0x03FFu)) + 0x10000);
    } else {
      *theError = true;
      return false;
    }
  } else {
    *theChar = static_cast<char>(aTempChar);
  }

  return true;
}

bool XMLParser::OpenFile(const std::string &theFileName) {
  mFileData.clear();
  mFilePos = 0;

  std::optional<std::vector<uint8_t>> aFile = gPakInterface.ReadFile(theFileName);
  if (!aFile) {
    mLineNum = 0;
    Fail("Unable to open file " + theFileName);
    return false;
  }

  if (aFile->size() <= INT32_MAX) {
    mFileData.assign(aFile->begin(), aFile->end());
  }

  if (!mForcedEncodingType) {
    mGetCharFunc = &XMLParser::GetAsciiChar;
    if (mFileData.size() >= 2 &&
        ((mFileData[0] == 0xFF && mFileData[1] == 0xFE) || (mFileData[0] == 0xFE && mFileData[1] == 0xFF))) {
      mGetCharFunc = &XMLParser::GetUTF16Char;
    } else if (mFileData.size() >= 3 && mFileData[0] == 0xEF && mFileData[1] == 0xBB && mFileData[2] == 0xBF) {
      mGetCharFunc = &XMLParser::GetUTF8Char;
    }
  }

  mFileName = theFileName;
  Init();
  return true;
}

void XMLParser::SetStringSource(const std::string &theString) {
  Init();
  mFileData.clear();

  size_t const aSize = theString.size();

  mBufferedText.resize(aSize);
  for (size_t i = 0; i < aSize; i++) {
    mBufferedText[i] = theString[aSize - i - 1];
  }
}

std::optional<char> XMLParser::ReadChar() {
  char aChar = 0;
  if (!mBufferedText.empty()) {
    aChar = mBufferedText.back();
    mBufferedText.pop_back();
  } else {
    if (mFilePos >= mFileData.size()) {
      return std::nullopt;
    }

    bool aError = false;
    if (!(this->*mGetCharFunc)(&aChar, &aError)) {
      if (aError) {
        Fail("Illegal Character");
      }
      return std::nullopt;
    }
  }

  if (aChar == '\n') {
    mLineNum++;
  }
  return aChar;
}

// Moves the attribute that was being read into the element.
void XMLParser::CommitAttribute(ElementState &theState) {
  theState.mLastAttributeKey = XMLDecodeString(theState.mAttributeKey);
  AddAttribute(theState.mElement, theState.mLastAttributeKey, XMLDecodeString(theState.mAttributeValue));
  theState.mAttributeKey.clear();
  theState.mAttributeValue.clear();
}

// Adds text to the instruction until we find -->
XMLParser::CharResult XMLParser::ReadCommentChar(ElementState &theState, char theChar) {
  std::string &aText = theState.mElement->mInstruction;
  aText += theChar;
  if (!aText.ends_with("-->")) {
    return CharResult::CONTINUE;
  }

  aText.resize(aText.length() - 3);
  return CharResult::ELEMENT_DONE;
}

// Adds text to the instruction until we find ?>
XMLParser::CharResult XMLParser::ReadInstructionChar(ElementState &theState, char theChar) {
  XMLElement *anElement = theState.mElement;
  bool const aNameDone = !anElement->mInstruction.empty() || (std::isspace(static_cast<unsigned char>(theChar)) != 0);
  std::string &aText = aNameDone ? anElement->mInstruction : anElement->mValue;
  aText += theChar;
  if (!aText.ends_with("?>")) {
    return CharResult::CONTINUE;
  }

  aText.resize(aText.length() - 2);
  return CharResult::ELEMENT_DONE;
}

// Removes the slash of an empty element like <a/>. Returns whether there was one.
bool XMLParser::RemoveEmptyElementSlash(ElementState &theState) {
  XMLElement *anElement = theState.mElement;

  if (theState.mAttributeKey == "/") {
    // We will get this if we have a space before the />, so we can ignore it
    //  and go about our business now
    theState.mAttributeKey.clear();
    return true;
  }

  // Probably isn't committed yet
  if (!theState.mAttributeKey.empty()) {
    CommitAttribute(theState);
  }

  if (!theState.mLastAttributeKey.empty()) {
    std::string aValue = anElement->mAttributes[theState.mLastAttributeKey];
    if (!aValue.ends_with('/')) {
      return false;
    }

    aValue.pop_back();
    AddAttribute(anElement, theState.mLastAttributeKey, XMLDecodeString(aValue));
    return true;
  }

  if (!anElement->mValue.ends_with('/')) {
    return false;
  }

  anElement->mValue.pop_back();
  return true;
}

XMLParser::CharResult XMLParser::FinishStartTag(ElementState &theState) {
  // An empty element gets a fake ending section. Buffered text is read from its end.
  if (RemoveEmptyElementSlash(theState)) {
    std::string anEndTag = "</" + theState.mElement->mValue + ">";
    mBufferedText.insert(mBufferedText.end(), anEndTag.rbegin(), anEndTag.rend());
  }

  if (!mSection.empty()) {
    mSection += '/';
  }
  mSection += theState.mElement->mValue;
  return CharResult::ELEMENT_DONE;
}

XMLParser::CharResult XMLParser::FinishEndTag(ElementState &theState) {
  if (mSection.empty()) {
    Fail("Unexpected End");
    return CharResult::FAILED;
  }

  size_t const aLastSlash = mSection.rfind('/');
  std::string const aLastSectionName = aLastSlash == std::string::npos ? mSection : mSection.substr(aLastSlash + 1);
  if (aLastSectionName != theState.mElement->mValue) {
    Fail("End '" + theState.mElement->mValue + "' Doesn't Match Start '" + aLastSectionName + "'");
    return CharResult::FAILED;
  }

  mSection.resize(aLastSlash == std::string::npos ? 0 : aLastSlash);
  return CharResult::ELEMENT_DONE;
}

XMLParser::CharResult XMLParser::ReadMarkupChar(ElementState &theState, char theChar) {
  int &aType = theState.mElement->mType;
  const bool aAtTagStart = aType == XMLElement::TYPE_START && theState.mElement->mValue.empty();

  if (theChar == '"') {
    theState.mInQuote = !theState.mInQuote;
    if (!theState.mInQuote) {
      theState.mGotEndQuote = true;
    }

    if (aType == XMLElement::TYPE_NONE || aType == XMLElement::TYPE_ELEMENT) {
      AddContentChar(theState, theChar);
    }
    return CharResult::CONTINUE;
  }

  if (theState.mInQuote) {
    AddContentChar(theState, theChar);
    return CharResult::CONTINUE;
  }

  if (theChar == '<') {
    if (aType == XMLElement::TYPE_ELEMENT) {
      // The text ends here; the tag belongs to the next element.
      mBufferedText.push_back(theChar);
      return CharResult::ELEMENT_DONE;
    }
    if (aType != XMLElement::TYPE_NONE) {
      Fail("Unexpected '<'");
      return CharResult::FAILED;
    }
    aType = XMLElement::TYPE_START;
    return CharResult::CONTINUE;
  }

  if (theChar == '>') {
    if (aType == XMLElement::TYPE_START) {
      return FinishStartTag(theState);
    }
    if (aType == XMLElement::TYPE_END) {
      return FinishEndTag(theState);
    }

    Fail("Unexpected '>'");
    return CharResult::FAILED;
  }

  if (theChar == '/' && aAtTagStart) {
    aType = XMLElement::TYPE_END;
  } else if (theChar == '?' && aAtTagStart) {
    aType = XMLElement::TYPE_INSTRUCTION;
  } else if (std::isspace(static_cast<unsigned char>(theChar)) != 0) {
    if (!theState.mElement->mValue.empty()) {
      theState.mHasSpace = true;
    }

    if (aType == XMLElement::TYPE_START && theState.mElement->mValue == "!--") {
      aType = XMLElement::TYPE_COMMENT;
    }
  } else if (static_cast<unsigned char>(theChar) > 32) {
    AddContentChar(theState, theChar);
  } else {
    Fail("Illegal Character");
    return CharResult::FAILED;
  }
  return CharResult::CONTINUE;
}

void XMLParser::AddContentChar(ElementState &theState, char theChar) {
  XMLElement *anElement = theState.mElement;
  if (anElement->mType == XMLElement::TYPE_NONE) {
    anElement->mType = XMLElement::TYPE_ELEMENT;
  }

  if (anElement->mType == XMLElement::TYPE_START) {
    AddTagChar(theState, theChar);
    return;
  }

  if (theState.mHasSpace) {
    anElement->mValue += ' ';
    theState.mHasSpace = false;
  }
  anElement->mValue += theChar;
}

// Adds to the name or the attributes of a start tag.
void XMLParser::AddTagChar(ElementState &theState, char theChar) {
  if (theState.mHasSpace) {
    bool const aStartsAttribute =
        !theState.mDoingAttribute || (!theState.mInAttributeValue && theChar != '=') ||
        (theState.mInAttributeValue && (!theState.mAttributeValue.empty() || theState.mGotEndQuote));
    if (aStartsAttribute) {
      if (theState.mDoingAttribute) {
        CommitAttribute(theState);
      }
      theState.mDoingAttribute = true;
      theState.mInAttributeValue = false;
    }
    theState.mHasSpace = false;
  }

  if (!theState.mDoingAttribute) {
    theState.mElement->mValue += theChar;
  } else if (theChar == '=') {
    theState.mInAttributeValue = true;
    theState.mGotEndQuote = false;
  } else if (theState.mInAttributeValue) {
    theState.mAttributeValue += theChar;
  } else {
    theState.mAttributeKey += theChar;
  }
}

XMLParser::CharResult XMLParser::ReadElementChar(ElementState &theState, char theChar) {
  switch (theState.mElement->mType) {
  case XMLElement::TYPE_COMMENT:
    return ReadCommentChar(theState, theChar);
  case XMLElement::TYPE_INSTRUCTION:
    return ReadInstructionChar(theState, theChar);
  default:
    return ReadMarkupChar(theState, theChar);
  }
}

// Reads one element or comment.
bool XMLParser::ReadElement(XMLElement *theElement) {
  theElement->mType = XMLElement::TYPE_NONE;
  theElement->mSection = mSection;
  theElement->mValue.clear();
  theElement->mAttributes.clear();
  theElement->mAttributeIteratorList.clear();
  theElement->mInstruction.clear();

  ElementState aState;
  aState.mElement = theElement;

  CharResult aResult = CharResult::CONTINUE;
  while (aResult == CharResult::CONTINUE) {
    std::optional<char> aChar = ReadChar();
    if (!aChar) {
      if (theElement->mType != XMLElement::TYPE_NONE) {
        Fail("Unexpected End of File");
      }
      return false;
    }
    aResult = ReadElementChar(aState, *aChar);
  }
  if (aResult == CharResult::FAILED) {
    return false;
  }

  if (!aState.mAttributeKey.empty()) {
    CommitAttribute(aState);
  }

  theElement->mValue = XMLDecodeString(theElement->mValue);
  return true;
}

bool XMLParser::NextElement(XMLElement *theElement) {
  while (ReadElement(theElement)) {
    if (theElement->mType != XMLElement::TYPE_COMMENT || mAllowComments) {
      return true;
    }
  }
  return false;
}

bool XMLParser::HasFailed() const {
  return mHasFailed;
}

std::string XMLParser::GetErrorText() {
  return mErrorText;
}

int XMLParser::GetCurrentLineNum() const {
  return mLineNum;
}

std::string XMLParser::GetFileName() {
  return mFileName;
}
