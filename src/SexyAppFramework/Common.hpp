#pragma once

#ifdef _MSC_VER
#pragma warning(disable : 4786)
#pragma warning(disable : 4503)
#endif

#include <algorithm>
#include <array>
#include <cctype>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <string>

#include <SDL3/SDL_timer.h>
#include <utf8cpp/utf8.h>

#include <StringCompare.hpp>

// Low/high 16-bit halves of a packed 32-bit value, and packing them back.
constexpr uint16_t LowWord(uint32_t theValue) {
  return static_cast<uint16_t>(theValue & 0xFFFFu);
}

constexpr uint16_t HighWord(uint32_t theValue) {
  return static_cast<uint16_t>((theValue >> 16u) & 0xFFFFu);
}

constexpr uint32_t MakeLong(uint32_t theLow, uint32_t theHigh) {
  return (theLow & 0xFFFFu) | ((theHigh & 0xFFFFu) << 16u);
}

using DefinesMap = std::map<std::string, std::string>;
using SexyChar = uint32_t;
using SexyCharByte = std::string::value_type;

inline std::string operator+(SexyChar c, const std::string &s) {
  std::string aStringOfChar;

  utf8::append(c, aStringOfChar);

  return aStringOfChar + s;
}

inline std::string operator+(const std::string &s, SexyChar c) {
  std::string aString = s;

  utf8::append(c, aString);

  return aString;
}

// std::string End

namespace Sexy {

const uint32_t SEXY_RAND_MAX = 0x7FFFFFFF;

extern bool gDebug;

int Rand();
int Rand(int theRange);
float Rand(float theRange);
void SRand(uint32_t theSeed);
// The format specifiers come from the localized game strings.
template <typename... Args>
std::string StrFormat(const char *theFormat, Args... theArgs) {
  std::array<char, 256> aBuffer{};
  const int aLength = std::snprintf(aBuffer.data(), aBuffer.size(), theFormat, theArgs...);
  if (aLength < 0) {
    return {};
  }
  if (static_cast<std::size_t>(aLength) < aBuffer.size()) {
    return {aBuffer.data(), static_cast<std::size_t>(aLength)};
  }

  constexpr std::size_t MAX_LENGTH = 1000000;
  std::string aResult(std::min(static_cast<std::size_t>(aLength), MAX_LENGTH), '\0');
  std::snprintf(aResult.data(), aResult.size() + 1, theFormat, theArgs...);
  return aResult;
}
std::string GetAppDataFolder();
void SetAppDataFolder(const std::string &thePath);
std::string URLEncode(const std::string &theString);
std::string StringToUpper(const std::string &theString);
std::string StringToLower(const std::string &theString);
std::string Upper(const std::string &theData);
std::string Lower(const std::string &theData);
std::string Trim(const std::string &theString);
bool StringToInt(const std::string &theString, int *theIntVal);
bool StringToDouble(const std::string &theString, double *theDoubleVal);
int StrFindNoCase(const char *theStr, const char *theFind);
bool StrPrefixNoCase(const char *theStr, const char *thePrefix, int theMaxLength = 10000000);
std::string CommaSeperate(int theValue);
std::string Evaluate(const std::string &theString, const DefinesMap &theDefinesMap);
std::string XMLDecodeString(const std::string &theString);
std::string XMLEncodeString(const std::string &theString);

bool Deltree(const std::string &thePath);
bool FileExists(const std::string &theFileName);
void MkDir(const std::string &theDir);
std::string GetFileName(const std::string &thePath, bool theNoExtension = false);
std::string GetFileDir(const std::string &thePath, bool theWithSlash = false);
std::string RemoveTrailingSlash(const std::string &theDirectory);
std::string AddTrailingSlash(const std::string &theDirectory, bool theBackSlash = false);
uint64_t GetLastWriteFileDate(const std::string &theFileName);
std::string GetCurDir();
std::string GetFullPath(const std::string &theRelPath);
std::string GetPathFrom(const std::string &theRelPath, const std::string &theDir);
bool AllowAllAccess(const std::string &theFileName);

std::string ANSIToUTF8(const std::string &theString);
size_t StringLength(const SexyChar *theString);

uint64_t GetTicks();

// Read memory and then move the pointer
void SMemR(void *&theSrc, void *theDst, size_t theSize);
void SMemRStr(void *&theSrc, std::string &theString);

// Write memory and then move the pointer
void SMemW(void *&theDst, const void *theSrc, size_t theSize);
void SMemWStr(void *&theDst, const std::string &theString);

inline void InlineUpper(std::string &theData) {
  for (char &c : theData) {
    c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
  }
}

inline void InlineLower(std::string &theData) {
  for (char &c : theData) {
    c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
  }
}

inline void InlineLTrim(std::string &theData, const std::string &theChars = " \t\r\n") {
  theData.erase(0, theData.find_first_not_of(theChars));
}

inline void InlineRTrim(std::string &theData, const std::string &theChars = " \t\r\n") {
  theData.resize(theData.find_last_not_of(theChars) + 1);
}

inline void InlineTrim(std::string &theData, const std::string &theChars = " \t\r\n") {
  InlineRTrim(theData, theChars);
  InlineLTrim(theData, theChars);
}

struct StringLessNoCase {
  bool operator()(const std::string &s1, const std::string &s2) const {
    return CompareNoCase(s1, s2) < 0;
  }
};

} // namespace Sexy
