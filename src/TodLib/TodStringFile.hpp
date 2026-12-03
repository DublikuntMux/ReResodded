#pragma once

#include <array>
#include <span>
#include <string>

#include "SexyAppFramework/Color.hpp"
#include "SexyAppFramework/Common.hpp"
#include "SexyAppFramework/Graphics.hpp"
#include "SexyAppFramework/Rect.hpp"

enum class DrawStringJustification : int;
enum class TodStringFormatFlag : int {
  TOD_FORMAT_IGNORE_NEWLINES,
  TOD_FORMAT_HIDE_UNTIL_MAGNETSHROOM,
};

class TodStringListFormat {
public:
  const char *mFormatName = "";
  Sexy::Font **mNewFont = nullptr;
  Sexy::Color mNewColor;
  int mLineSpacingOffset = 0;
  unsigned int mFormatFlags = 0U;
};
extern std::span<TodStringListFormat> gTodStringFormats;

extern std::array<TodStringListFormat, 14> gLawnStringFormats;

void TodStringListSetColors(std::span<TodStringListFormat> theFormats);
void TodWriteStringSetFormat(const char *theFormat, TodStringListFormat &theCurrentFormat);
bool TodStringListReadName(const char *&thePtr, std::string &theName);
bool TodStringListReadValue(const char *&thePtr, std::string &theValue);
bool TodStringListReadItems(const char *theFileText);
bool TodStringListReadFile(const char *theFileName);
void TodStringListLoad(const char *theFileName);
std::string TodStringListFind(const std::string &theName);
std::string TodStringTranslate(const std::string &theString);
bool TodStringListExists(const std::string &theString);
void TodStringRemoveReturnChars(std::string &theString);
bool CharIsSpaceInFormat(SexyChar theChar, const TodStringListFormat &theCurrentFormat);
int TodWriteString(Sexy::Graphics *g,
                   const std::string &theString,
                   int theX,
                   int theY,
                   TodStringListFormat &theCurrentFormat,
                   int theWidth,
                   DrawStringJustification theJustification,
                   bool theDrawString,
                   int theOffset,
                   int theLength);
int TodWriteWordWrappedHelper(Sexy::Graphics *g,
                              const std::string &theString,
                              int theX,
                              int theY,
                              TodStringListFormat &theCurrentFormat,
                              int theWidth,
                              DrawStringJustification theJustification,
                              bool theDrawString,
                              int theOffset,
                              int theLength,
                              int theMaxChars);
int TodDrawStringWrappedHelper(Sexy::Graphics *g,
                               const std::string &theText,
                               const Sexy::Rect &theRect,
                               Sexy::Font *theFont,
                               const Sexy::Color &theColor,
                               DrawStringJustification theJustification,
                               bool theDrawString);
void TodDrawStringWrapped(Sexy::Graphics *g,
                          const std::string &theText,
                          const Sexy::Rect &theRect,
                          Sexy::Font *theFont,
                          const Sexy::Color &theColor,
                          DrawStringJustification theJustification);
