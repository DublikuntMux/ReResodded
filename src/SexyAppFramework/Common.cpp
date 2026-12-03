#include "Common.hpp"

#include <algorithm>
#include <array>
#include <cctype>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <string>
#include <string_view>
#include <system_error>

#include "MTRand.hpp"
#include "Platform.hpp" // IWYU pragma: keep (for Windows API - do not remove)

bool Sexy::gDebug = false;
namespace {
Sexy::MTRand &RandomGenerator() {
  static Sexy::MTRand aGenerator;
  return aGenerator;
}

std::string &AppDataFolder() {
  static std::string anAppDataFolder = Sexy::Platform::GetDefaultAppDataFolder();
  return anAppDataFolder;
}
} // namespace

int Sexy::Rand() {
  return static_cast<int>(RandomGenerator().Next());
}

int Sexy::Rand(int theRange) {
  return RandomGenerator().Next(theRange);
}

float Sexy::Rand(float theRange) {
  return RandomGenerator().Next(theRange);
}

void Sexy::SRand(uint32_t theSeed) {
  RandomGenerator().SRand(theSeed);
}

std::string Sexy::GetAppDataFolder() {
  return AppDataFolder();
}

void Sexy::SetAppDataFolder(const std::string &thePath) {
  AppDataFolder() = thePath;
}

std::string Sexy::URLEncode(const std::string &theString) {
  constexpr std::string_view HEX_CHARS = "0123456789ABCDEF";

  std::string aString;

  for (const char c : theString) {
    switch (c) {
    case ' ':
      aString.insert(aString.end(), '+');
      break;
    case '?':
    case '&':
    case '%':
    case '+':
    case '\r':
    case '\n':
    case '\t': {
      const unsigned int aByte = static_cast<unsigned char>(c);
      aString.push_back('%');
      aString.push_back(HEX_CHARS[(aByte >> 4U) & 0xFU]);
      aString.push_back(HEX_CHARS[aByte & 0xFU]);
      break;
    }
    default:
      aString.push_back(c);
    }
  }

  return aString;
}

std::string Sexy::StringToUpper(const std::string &theString) {
  std::string aString;
  aString.reserve(theString.size());

  for (unsigned char const c : theString) {
    aString.push_back(c < 0x80 ? static_cast<char>(std::toupper(c)) : static_cast<char>(c));
  }

  return aString;
}

std::string Sexy::StringToLower(const std::string &theString) {
  std::string aString;
  aString.reserve(theString.size());

  for (unsigned char const c : theString) {
    aString.push_back(c < 0x80 ? static_cast<char>(std::tolower(c)) : static_cast<char>(c));
  }

  return aString;
}

std::string Sexy::Trim(const std::string &theString) {
  auto aStart = theString.begin();
  auto anEnd = theString.end();

  while (aStart != anEnd) {
    auto it = aStart;
    uint32_t const aCodepoint = utf8::next(it, anEnd);
    // treat non-ascii as not whitespace
    if (aCodepoint >= 0x80 || (std::isspace(static_cast<unsigned char>(aCodepoint)) == 0)) {
      break;
    }
    aStart = it;
  }

  while (anEnd != aStart) {
    auto it = anEnd;
    uint32_t const aCodepoint = utf8::prior(it, aStart);
    // treat non-ascii as not whitespace
    if (aCodepoint >= 0x80 || (std::isspace(static_cast<unsigned char>(aCodepoint)) == 0)) {
      break;
    }
    anEnd = it;
  }

  return {aStart, anEnd};
}

bool Sexy::StringToInt(const std::string &theString, int *theIntVal) {
  *theIntVal = 0;

  if (theString.empty()) {
    return false;
  }

  int aRadix = 10;
  bool aIsNeg = false;

  unsigned i = 0;
  if (theString[i] == '-') {
    aIsNeg = true;
    i++;
  }

  for (; i < theString.length(); i++) {
    char const aChar = theString[i];

    if ((aRadix == 10) && (aChar >= '0') && (aChar <= '9')) {
      *theIntVal = (*theIntVal * 10) + (aChar - '0');
    } else if ((aRadix == 0x10) && (((aChar >= '0') && (aChar <= '9')) || ((aChar >= 'A') && (aChar <= 'F')) ||
                                    ((aChar >= 'a') && (aChar <= 'f')))) {
      if (aChar <= '9') {
        *theIntVal = (*theIntVal * 0x10) + (aChar - '0');
      } else if (aChar <= 'F') {
        *theIntVal = (*theIntVal * 0x10) + (aChar - 'A') + 0x0A;
      } else {
        *theIntVal = (*theIntVal * 0x10) + (aChar - 'a') + 0x0A;
      }
    } else if (((aChar == 'x') || (aChar == 'X')) && (i == 1) && (*theIntVal == 0)) {
      aRadix = 0x10;
    } else {
      *theIntVal = 0;
      return false;
    }
  }

  if (aIsNeg) {
    *theIntVal = -*theIntVal;
  }

  return true;
}

bool Sexy::StringToDouble(const std::string &theString, double *theDoubleVal) {
  *theDoubleVal = 0.0;

  if (theString.empty()) {
    return false;
  }

  bool aIsNeg = false;

  unsigned i = 0;
  if (theString[i] == '-') {
    aIsNeg = true;
    i++;
  }

  for (; i < theString.length(); i++) {
    char const aChar = theString[i];

    if ((aChar >= '0') && (aChar <= '9')) {
      *theDoubleVal = (*theDoubleVal * 10) + (aChar - '0');
    } else if (aChar == '.') {
      i++;
      break;
    } else {
      *theDoubleVal = 0.0;
      return false;
    }
  }

  double aMult = 0.1;
  for (; i < theString.length(); i++) {
    char const aChar = theString[i];

    if ((aChar >= '0') && (aChar <= '9')) {
      *theDoubleVal += (aChar - '0') * aMult;
      aMult /= 10.0;
    } else {
      *theDoubleVal = 0.0;
      return false;
    }
  }

  if (aIsNeg) {
    *theDoubleVal = -*theDoubleVal;
  }

  return true;
}

std::string Sexy::CommaSeperate(int theValue) {
  if (theValue == 0) {
    return "0";
  }

  std::array<char, 32> aBuf{};
  size_t aPos = aBuf.size();
  int aPlace = 0;
  int aCurValue = theValue;

  while (aCurValue > 0) {
    if ((aPlace != 0) && (aPlace % 3 == 0)) {
      aBuf[--aPos] = ',';
    }
    aBuf[--aPos] = static_cast<char>('0' + (aCurValue % 10));
    aCurValue /= 10;
    aPlace++;
  }

  return {aBuf.data() + aPos, aBuf.size() - aPos};
}

std::string Sexy::GetCurDir() {
  try {
    return std::filesystem::current_path().string();
  } catch (...) {
    return "";
  }
}

std::string Sexy::GetFullPath(const std::string &theRelPath) {
  return GetPathFrom(theRelPath, GetCurDir());
}

std::string Sexy::GetPathFrom(const std::string &theRelPath, const std::string &theDir) {
  std::string aDriveString;
  std::string aNewPath = theDir;

  if ((theRelPath.length() >= 2) && (theRelPath[1] == ':')) {
    return theRelPath;
  }

  char aSlashChar = '/';

  if (theRelPath.contains('\\') || theDir.contains('\\')) {
    aSlashChar = '\\';
  }

  if ((aNewPath.length() >= 2) && (aNewPath[1] == ':')) {
    aDriveString = aNewPath.substr(0, 2);
    aNewPath.erase(aNewPath.begin(), aNewPath.begin() + 2);
  }

  // Append a trailing slash if necessary
  if ((!aNewPath.empty()) && (aNewPath[aNewPath.length() - 1] != '\\') &&
      (aNewPath[aNewPath.length() - 1] != '/')) {
    aNewPath += aSlashChar;
  }

  std::string aTempRelPath = theRelPath;

  for (;;) {
    if (aNewPath.empty()) {
      break;
    }

    const size_t aFirstSlash = aTempRelPath.find_first_of("/\\");
    if (aFirstSlash == std::string::npos) {
      break;
    }

    const std::string aChDir = aTempRelPath.substr(0, aFirstSlash);
    aTempRelPath.erase(0, aFirstSlash + 1);

    if (aChDir == "..") {
      size_t aLastDirStart = aNewPath.length() - 1;
      while ((aLastDirStart > 0) && (aNewPath[aLastDirStart - 1] != '\\') && (aNewPath[aLastDirStart - 1] != '/')) {
        aLastDirStart--;
      }

      std::string const aLastDir = aNewPath.substr(aLastDirStart, aNewPath.length() - aLastDirStart - 1);
      if (aLastDir == "..") {
        aNewPath += "..";
        aNewPath += aSlashChar;
      } else {
        aNewPath.erase(aLastDirStart);
      }
    } else if (aChDir.empty()) {
      aNewPath = aSlashChar;
      break;
    } else if (aChDir != ".") {
      aNewPath += aChDir + aSlashChar;
      break;
    }
  }

  aNewPath = aDriveString + aNewPath + aTempRelPath;

  std::ranges::replace(aNewPath, aSlashChar == '/' ? '\\' : '/', aSlashChar);

  return aNewPath;
}

bool Sexy::AllowAllAccess(const std::string &theFileName) {
  return Sexy::Platform::AllowAllAccess(theFileName);
}

std::string Sexy::ANSIToUTF8(const std::string &theString) {
  std::string aFixedText;
  for (unsigned char const c : theString) {
    if (c < 0x80) {
      aFixedText += static_cast<char>(c);
    } else {
      uint32_t aCodepoint = 0;
      switch (c) {
      case 0x80:
        aCodepoint = 0x20AC;
        break;
      case 0x82:
        aCodepoint = 0x201A;
        break;
      case 0x83:
        aCodepoint = 0x0192;
        break;
      case 0x84:
        aCodepoint = 0x201E;
        break;
      case 0x85:
        aCodepoint = 0x2026;
        break;
      case 0x86:
        aCodepoint = 0x2020;
        break;
      case 0x87:
        aCodepoint = 0x2021;
        break;
      case 0x88:
        aCodepoint = 0x02C6;
        break;
      case 0x89:
        aCodepoint = 0x2030;
        break;
      case 0x8A:
        aCodepoint = 0x0160;
        break;
      case 0x8B:
        aCodepoint = 0x2039;
        break;
      case 0x8C:
        aCodepoint = 0x0152;
        break;
      case 0x91:
        aCodepoint = 0x2018;
        break;
      case 0x92:
        aCodepoint = 0x2019;
        break;
      case 0x93:
        aCodepoint = 0x201C;
        break;
      case 0x94:
        aCodepoint = 0x201D;
        break;
      case 0x95:
        aCodepoint = 0x2022;
        break;
      case 0x96:
        aCodepoint = 0x2013;
        break;
      case 0x97:
        aCodepoint = 0x2014;
        break;
      case 0x98:
        aCodepoint = 0x02DC;
        break;
      case 0x99:
        aCodepoint = 0x2122;
        break;
      case 0x9A:
        aCodepoint = 0x0161;
        break;
      case 0x9B:
        aCodepoint = 0x203A;
        break;
      case 0x9C:
        aCodepoint = 0x0153;
        break;
      case 0x9F:
        aCodepoint = 0x0178;
        break;
      default:
        aCodepoint = c;
        break;
      }
      utf8::append(aCodepoint, aFixedText);
    }
  }

  return aFixedText;
}

uint64_t Sexy::GetTicks() {
  return SDL_GetTicks();
}

bool Sexy::Deltree(const std::string &thePath) {
  return thePath.size() >= 2 && std::filesystem::remove_all(thePath) != 0U;
}

bool Sexy::FileExists(const std::string &theFileName) {
  return std::filesystem::exists(theFileName);
}

void Sexy::MkDir(const std::string &theDir) {
  std::error_code ec;
  std::filesystem::create_directories(theDir, ec);
}

std::string Sexy::GetFileName(const std::string &thePath, bool theNoExtension) {
  const size_t aLastSlash = thePath.find_last_of("/\\");
  const size_t aStart = aLastSlash == std::string::npos ? 0 : aLastSlash + 1;
  if (theNoExtension) {
    const size_t aLastDot = thePath.rfind('.');
    if (aLastDot != std::string::npos && aLastDot >= aStart) {
      return thePath.substr(aStart, aLastDot - aStart);
    }
  }
  return thePath.substr(aStart);
}

std::string Sexy::GetFileDir(const std::string &thePath, bool theWithSlash) {
  const size_t aLastSlash = thePath.find_last_of("/\\");
  return aLastSlash == std::string::npos ? std::string() : thePath.substr(0, aLastSlash + (theWithSlash ? 1 : 0));
}

std::string Sexy::RemoveTrailingSlash(const std::string &theDirectory) {
  if (theDirectory.ends_with('\\') || theDirectory.ends_with('/')) {
    return theDirectory.substr(0, theDirectory.size() - 1);
  }
  return theDirectory;
}

std::string Sexy::AddTrailingSlash(const std::string &theDirectory, bool theBackSlash) {
  if (theDirectory.empty() || theDirectory.ends_with('\\') || theDirectory.ends_with('/')) {
    return theDirectory;
  }
  return theDirectory + (theBackSlash ? '\\' : '/');
}

uint64_t Sexy::GetLastWriteFileDate(const std::string &theFileName) {
  std::error_code ec;
  auto const aFtime = std::filesystem::last_write_time(theFileName, ec);
  if (ec) {
    return 0;
  }
  auto const aSctp = std::chrono::time_point_cast<std::chrono::system_clock::duration>(
      aFtime - std::filesystem::file_time_type::clock::now() + std::chrono::system_clock::now());
  return static_cast<uint64_t>(std::chrono::system_clock::to_time_t(aSctp));
}

std::string Sexy::Evaluate(const std::string &theString, const DefinesMap &theDefinesMap) {
  std::string anEvaluatedString = theString;

  for (;;) {
    size_t const aPercentPos = anEvaluatedString.find('%');

    if (aPercentPos == std::string::npos) {
      break;
    }

    size_t const aSecondPercentPos = anEvaluatedString.find('%', aPercentPos + 1);
    if (aSecondPercentPos == std::string::npos) {
      break;
    }

    std::string const aName = anEvaluatedString.substr(aPercentPos + 1, aSecondPercentPos - aPercentPos - 1);

    std::string aValue;
    auto const anItr = theDefinesMap.find(aName);
    if (anItr != theDefinesMap.end()) {
      aValue = anItr->second;
    } else {
      aValue = "";
    }

    anEvaluatedString.replace(aPercentPos, aSecondPercentPos + 1 - aPercentPos, aValue);
  }

  return anEvaluatedString;
}

std::string Sexy::XMLDecodeString(const std::string &theString) {
  std::string aNewString;
  aNewString.reserve(theString.size());

  for (size_t i = 0; i < theString.length(); i++) {
    char c = theString[i];

    if (c == '&') {
      const size_t aSemiPos = theString.find(';', i);

      if (aSemiPos != std::string::npos) {
        std::string const anEntName = theString.substr(i + 1, aSemiPos - i - 1);
        i = aSemiPos;

        if (anEntName == "lt") {
          c = '<';
        } else if (anEntName == "amp") {
          c = '&';
        } else if (anEntName == "gt") {
          c = '>';
        } else if (anEntName == "quot") {
          c = '"';
        } else if (anEntName == "apos") {
          c = '\'';
        } else if (anEntName == "nbsp") {
          c = ' ';
        } else if (anEntName == "cr") {
          c = '\n';
        }
      }
    }

    aNewString += c;
  }

  return aNewString;
}

std::string Sexy::XMLEncodeString(const std::string &theString) {
  std::string aNewString;

  bool aHasSpace = false;

  for (uint32_t i = 0; i < theString.length(); i++) {
    char const c = theString[i];

    if (c == ' ') {
      if (aHasSpace) {
        aNewString += "&nbsp;";
        continue;
      }

      aHasSpace = true;
    } else {
      aHasSpace = false;
    }

    {
      switch (c) {
      case '<':
        aNewString += "&lt;";
        break;
      case '&':
        aNewString += "&amp;";
        break;
      case '>':
        aNewString += "&gt;";
        break;
      case '"':
        aNewString += "&quot;";
        break;
      case '\'':
        aNewString += "&apos;";
        break;
      case '\n':
        aNewString += "&cr;";
        break;
      default:
        aNewString += c;
        break;
      }
    }
  }

  return aNewString;
}

std::string Sexy::Upper(const std::string &theData) {
  return StringToUpper(theData);
}

std::string Sexy::Lower(const std::string &theData) {
  return StringToLower(theData);
}

///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
int Sexy::StrFindNoCase(const char *theStr, const char *theFind) {
  int cp = 0;
  const int aLen1 = static_cast<int>(strlen(theStr));
  const int aLen2 = static_cast<int>(strlen(theFind));
  while (cp < aLen1) {
    int p1 = cp;
    int p2 = 0;
    while (p1 < aLen1 && p2 < aLen2) {
      if (std::tolower(static_cast<unsigned char>(theStr[p1])) !=
          std::tolower(static_cast<unsigned char>(theFind[p2]))) {
        break;
      }

      p1++;
      p2++;
    }
    if (p2 == aLen2) {
      return p1 - aLen2;
    }

    cp++;
  }

  return -1;
}

///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
bool Sexy::StrPrefixNoCase(const char *theStr, const char *thePrefix, int theMaxLength) {
  int i = 0;
  int c1 = 0;
  int c2 = 0;
  for (; i < theMaxLength; i++) {
    c1 = std::tolower(static_cast<unsigned char>(*theStr++));
    c2 = std::tolower(static_cast<unsigned char>(*thePrefix++));

    if (c1 == 0 || c2 == 0) {
      break;
    }

    if (c1 != c2) {
      return false;
    }
  }

  return c2 == 0 || i == theMaxLength;
}

void Sexy::SMemR(void *&theSrc, void *theDst, size_t theSize) {
  memcpy(theDst, theSrc, theSize);
  theSrc = (static_cast<char *>(theSrc) + theSize);
}

void Sexy::SMemRStr(void *&theSrc, std::string &theString) {
  size_t aStrLen = 0;
  SMemR(theSrc, &aStrLen, sizeof(aStrLen));
  theString.resize(aStrLen);
  SMemR(theSrc, theString.data(), aStrLen);
}

void Sexy::SMemW(void *&theDst, const void *theSrc, size_t theSize) {
  memcpy(theDst, theSrc, theSize);
  theDst = (static_cast<char *>(theDst) + theSize);
}

void Sexy::SMemWStr(void *&theDst, const std::string &theString) {
  size_t aStrLen = theString.size();
  SMemW(theDst, &aStrLen, sizeof(aStrLen));
  SMemW(theDst, theString.c_str(), aStrLen);
}

size_t Sexy::StringLength(const SexyChar *theString) {
  size_t aLen = 0;
  while (theString[aLen] != 0) {
    aLen++;
  }
  return aLen;
}
