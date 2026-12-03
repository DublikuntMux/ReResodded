#pragma once

#include <cstddef>
#include <cstdint>
#include <list>
#include <map>
#include <optional>
#include <string>
#include <vector>

namespace Sexy {

class XMLParam {
public:
  std::string mKey;
  std::string mValue;
};

using XMLParamMap = std::map<std::string, std::string>;
using XMLParamMapIteratorList = std::list<XMLParamMap::iterator>;

using XMLParserBuffer = std::vector<char>;

class XMLElement {
public:
  static constexpr int TYPE_NONE = 0;
  static constexpr int TYPE_START = 1;
  static constexpr int TYPE_END = 2;
  static constexpr int TYPE_ELEMENT = 3;
  static constexpr int TYPE_INSTRUCTION = 4;
  static constexpr int TYPE_COMMENT = 5;

  int mType = 0;
  std::string mSection;
  std::string mValue;
  std::string mInstruction;
  XMLParamMap mAttributes;
  XMLParamMapIteratorList mAttributeIteratorList; // stores attribute iterators in their original order
};

class XMLParser {
protected:
  std::string mFileName;
  std::string mErrorText;
  int mLineNum = 0;
  std::vector<uint8_t> mFileData;
  size_t mFilePos = 0;
  bool mHasFailed = false;
  bool mAllowComments = false;
  XMLParserBuffer mBufferedText;
  std::string mSection;
  bool (XMLParser::*mGetCharFunc)(char *theChar, bool *theError);
  bool mForcedEncodingType = false;
  bool mFirstChar = true;
  bool mByteSwap = false;

  bool ReadBytes(void *theDst, size_t theCount);
  void Fail(const std::string &theErrorText);
  void Init();

  static bool AddAttribute(XMLElement *theElement, const std::string &theAttributeKey, const std::string &theAttributeValue);

  // The element that is being read.
  struct ElementState {
    XMLElement *mElement = nullptr;
    bool mHasSpace = false;
    bool mInQuote = false;
    bool mGotEndQuote = false;
    bool mDoingAttribute = false;
    bool mInAttributeValue = false;
    std::string mAttributeKey;
    std::string mAttributeValue;
    std::string mLastAttributeKey;
  };

  enum class CharResult {
    CONTINUE,
    ELEMENT_DONE,
    FAILED,
  };

  std::optional<char> ReadChar();
  bool ReadElement(XMLElement *theElement);
  CharResult ReadElementChar(ElementState &theState, char theChar);
  static CharResult ReadCommentChar(ElementState &theState, char theChar);
  static CharResult ReadInstructionChar(ElementState &theState, char theChar);
  CharResult ReadMarkupChar(ElementState &theState, char theChar);
  CharResult FinishStartTag(ElementState &theState);
  CharResult FinishEndTag(ElementState &theState);
  static bool RemoveEmptyElementSlash(ElementState &theState);
  static void AddContentChar(ElementState &theState, char theChar);
  static void AddTagChar(ElementState &theState, char theChar);
  static void CommitAttribute(ElementState &theState);

  bool GetAsciiChar(char *theChar, bool *theError);
  bool GetUTF8Char(char *theChar, bool *theError);
  bool GetUTF16Char(char *theChar, bool *theError);
  bool GetUTF16LEChar(char *theChar, bool *theError);
  bool GetUTF16BEChar(char *theChar, bool *theError);

public:
  enum class XMLEncodingType : int {
    ASCII,
    UTF_8,
    UTF_16,
    UTF_16_LE,
    UTF_16_BE,
  };

  XMLParser();
  virtual ~XMLParser() = default;

  void SetEncodingType(XMLEncodingType theEncoding);
  bool OpenFile(const std::string &theFileName);
  void SetStringSource(const std::string &theString);
  bool NextElement(XMLElement *theElement);
  std::string GetErrorText();
  int GetCurrentLineNum() const;
  std::string GetFileName();

  void AllowComments(bool theDoAllow) {
    mAllowComments = theDoAllow;
  }

  bool HasFailed() const;
  bool EndOfFile() {
    return mBufferedText.empty() && mFilePos >= mFileData.size();
  }
};
}; // namespace Sexy
