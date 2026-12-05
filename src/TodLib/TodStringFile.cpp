#include "TodLib/TodStringFile.hpp"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <format>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>

#include "PakInterface.hpp"
#include "SexyAppFramework/Color.hpp"
#include "SexyAppFramework/Common.hpp"
#include "SexyAppFramework/Encoding.hpp"
#include "SexyAppFramework/Font.hpp"
#include "SexyAppFramework/Image.hpp"
#include "SexyAppFramework/Rect.hpp"
#include "SexyAppFramework/SexyAppBase.hpp"
#include "SexyAppFramework/UnicodeText.hpp"
#include "TodLib/TodCommon.hpp"
#include "TodLib/TodDebug.hpp"

using namespace Sexy;

namespace {
using StringList = std::unordered_map<std::string, std::string>;
StringList gTodStringList;
} // namespace

std::span<TodStringListFormat> gTodStringFormats;

constinit std::array<TodStringListFormat, 14> gLawnStringFormats = {
    {
        {"NORMAL", nullptr, Color(40, 50, 90, 255), 0, 0U},
        {"FLAVOR", nullptr, Color(143, 67, 27, 255), 0, 1U},
        {"KEYWORD", nullptr, Color(143, 67, 27, 255), 0, 0U},
        {"NOCTURNAL", nullptr, Color(136, 50, 170, 255), 0, 0U},
        {"AQUATIC", nullptr, Color(11, 161, 219, 255), 0, 0U},
        {"STAT", nullptr, Color(204, 36, 29, 255), 0, 0U},
        {"METAL", nullptr, Color(204, 36, 29, 255), 0, 2U},
        {"KEYMETAL", nullptr, Color(143, 67, 27, 255), 0, 2U},
        {"SHORTLINE", nullptr, Color(0, 0, 0, 0), -9, 0U},
        {"EXTRASHORTLINE", nullptr, Color(0, 0, 0, 0), -14, 0U},
        {"CREDITS1", nullptr, Color(0, 0, 0, 0), 3, 0U},
        {"CREDITS2", nullptr, Color(0, 0, 0, 0), 2, 0U},
        {"NORMAL", nullptr, Color(40, 50, 90, 255), 0, 0U},
        {"KEYWORD", nullptr, Color(143, 67, 27, 255), 0, 0U},
    },
};

void TodStringListSetColors(std::span<TodStringListFormat> theFormats) {
  gTodStringFormats = theFormats;
}

namespace {

std::string_view TrimHeader(std::string_view theLine) {
  constexpr std::string_view WHITESPACE = " \t";
  const size_t aStart = theLine.find_first_not_of(WHITESPACE);
  return aStart == std::string_view::npos ? std::string_view{} : theLine.substr(aStart, theLine.find_last_not_of(WHITESPACE) - aStart + 1);
}

bool IsKeyCharacter(char theChar) {
  return (theChar >= 'A' && theChar <= 'Z') || (theChar >= 'a' && theChar <= 'z') ||
         (theChar >= '0' && theChar <= '9') || theChar == '_';
}

bool ReadStringList(std::string_view theText, StringList &theEntries) {
  if (theText.contains('\0')) {
    return false;
  }

  std::string aName;
  std::string aValue;
  const auto aSaveEntry = [&] {
    if (!aName.empty()) {
      theEntries.insert_or_assign(aName, Sexy::Trim(aValue));
    }
  };

  while (!theText.empty()) {
    const size_t aLineEnd = theText.find_first_of("\r\n");
    const std::string_view aLine = theText.substr(0, aLineEnd);
    theText.remove_prefix(aLine.size());
    if (theText.starts_with("\r\n")) {
      theText.remove_prefix(2);
    } else if (!theText.empty()) {
      theText.remove_prefix(1);
    }

    const std::string_view aHeader = TrimHeader(aLine);
    if (aHeader.starts_with('[')) {
      const bool aClosed = aHeader.ends_with(']');
      const std::string_view aKey = TrimHeader(aHeader.substr(1, aHeader.size() - 1 - static_cast<size_t>(aClosed)));
      if (std::ranges::all_of(aKey, IsKeyCharacter)) {
        if (!aClosed || aKey.empty()) {
          return false;
        }
        aSaveEntry();
        aName = Sexy::StringToUpper(std::string(aKey));
        aValue.clear();
        continue;
      }
    }

    if (!aName.empty()) {
      aValue.append(aLine);
      aValue.push_back('\n');
    } else if (!aHeader.empty()) {
      return false;
    }
  }

  aSaveEntry();
  return !theEntries.empty();
}

bool LoadStringList(const std::vector<uint8_t> &theBytes, const char *theFileName, const char *theSource) {
  if (theBytes.empty() || theBytes.size() > INT32_MAX) {
    TodTrace("[TodLib] - Empty or invalid {} string file '{}'", theSource, theFileName);
    return false;
  }

  const std::string aBytes(theBytes.begin(), theBytes.end());
  const std::optional<std::string> aDecoded = Sexy::ConvertToUtf8IfNeeded(aBytes);
  StringList anEntries;
  if (!ReadStringList(aDecoded ? *aDecoded : aBytes, anEntries)) {
    TodTrace("[TodLib] - Failed to read {} string file '{}'", theSource, theFileName);
    return false;
  }

  for (auto &[aName, aValue] : anEntries) {
    gTodStringList.insert_or_assign(aName, std::move(aValue));
  }
  return true;
}

} // namespace

bool TodStringListReadFile(const char *theFileName) {
  TodTrace("[TodLib] - Loading String File '{}'", theFileName);
  const auto aPackedFile = gPakInterface.ReadPackedFile(theFileName);
  const bool aLoadedPacked = aPackedFile && LoadStringList(*aPackedFile, theFileName, "packed");
  if (const auto aLooseFile = gPakInterface.ReadLooseFile(theFileName)) {
    return LoadStringList(*aLooseFile, theFileName, "loose") || aLoadedPacked;
  }
  return aLoadedPacked;
}

void TodStringListLoad(const char *theFileName) {
  if (!TodStringListReadFile(theFileName)) {
    TodErrorMessageBox(std::format("Failed to load string list file '{}'", theFileName), "[TodLib] - StringList Error");
  }
}

std::string TodStringListFind(const std::string &theName) {
  auto const anItr = gTodStringList.find(theName);
  return anItr != gTodStringList.end() ? anItr->second : std::format("<Missing {}>", theName);
}

std::string TodStringTranslate(const std::string &theString) {
  if (theString.size() >= 3 && theString[0] == '[' && theString.back() == ']') {
    std::string const aName = theString.substr(1, theString.size() - 2);
    return TodStringListFind(aName);
  }
  return theString;
}

bool TodStringListExists(const std::string &theString) {
  if (theString.size() >= 3 && theString[0] == '[' && theString.back() == ']') {
    std::string const aName = theString.substr(1, theString.size() - 2);
    return gTodStringList.contains(aName);
  }
  return false;
}

void TodWriteStringSetFormat(const char *theFormat, TodStringListFormat &theCurrentFormat) {
  for (const TodStringListFormat &aFormat : gTodStringFormats) {
    if (strncmp(theFormat, aFormat.mFormatName, strlen(aFormat.mFormatName)) == 0) {
      if (aFormat.mNewFont != nullptr) {
        theCurrentFormat.mNewFont = aFormat.mNewFont;
      }
      if (aFormat.mNewColor != Color(0, 0, 0, 0)) {
        theCurrentFormat.mNewColor = aFormat.mNewColor;
      }
      theCurrentFormat.mLineSpacingOffset = aFormat.mLineSpacingOffset;
      theCurrentFormat.mFormatFlags = aFormat.mFormatFlags;
      theCurrentFormat.mFormatName = aFormat.mFormatName;
      return;
    }
  }
}

bool CharIsSpaceInFormat(SexyChar theChar, const TodStringListFormat &theCurrentFormat) {
  return theChar == ' ' ||
         (TestBit(theCurrentFormat.mFormatFlags, TodStringFormatFlag::TOD_FORMAT_IGNORE_NEWLINES) && theChar == '\n');
}

int TodWriteString(Graphics *g,
                   const std::string &theString,
                   int theX,
                   int theY,
                   TodStringListFormat &theCurrentFormat,
                   int theWidth,
                   DrawStringJustification theJustification,
                   bool theDrawString,
                   int theOffset,
                   int theLength) {
  Font *aFont = *theCurrentFormat.mNewFont;
  if (theDrawString && theJustification != DrawStringJustification::DS_ALIGN_LEFT &&
      theJustification != DrawStringJustification::DS_ALIGN_LEFT_VERTICAL_MIDDLE) {
    TodStringListFormat aMeasureFormat = theCurrentFormat;
    int const aSpareX = theWidth - TodWriteString(g,
                                                  theString,
                                                  theX,
                                                  theY,
                                                  aMeasureFormat,
                                                  theWidth,
                                                  DrawStringJustification::DS_ALIGN_LEFT,
                                                  false,
                                                  theOffset,
                                                  theLength);
    switch (theJustification) {
    case DrawStringJustification::DS_ALIGN_RIGHT:
    case DrawStringJustification::DS_ALIGN_RIGHT_VERTICAL_MIDDLE:
      theX += aSpareX;
      break;
    case DrawStringJustification::DS_ALIGN_CENTER:
    case DrawStringJustification::DS_ALIGN_CENTER_VERTICAL_MIDDLE:
      theX += aSpareX / 2;
      break;
    default:
      break;
    }
  }

  const size_t aStart = theOffset < 0 ? theString.size() : std::min(static_cast<size_t>(theOffset), theString.size());
  const size_t aLength = theLength < 0 ? theString.size() - aStart
                                       : std::min(static_cast<size_t>(theLength), theString.size() - aStart);

  std::string aString;
  int aXOffset = 0;
  bool aPrevCharWasSpace = false;

  auto it = theString.begin() + static_cast<std::string::difference_type>(aStart);
  const auto end = it + static_cast<std::string::difference_type>(aLength);

  while (it != end) {
    auto const aCurCharPos = it;
    SexyChar const aCodePoint = utf8::next(it, end);
    if (aCodePoint == '{') {
      const char *aFormatStart = theString.c_str() + (aCurCharPos - theString.begin());
      const char *aFormatEnd = strchr(aFormatStart + 1, '}');
      if (aFormatEnd != nullptr) {
        // The closing brace may lie past the requested range; never step beyond its end
        const auto aFormatNext = theString.begin() + (aFormatEnd - theString.c_str()) + 1;
        it = aFormatNext < end ? aFormatNext : end;
        if (theDrawString) {
          aFont->DrawString(g,
                            theX + aXOffset,
                            theY,
                            aString,
                            theCurrentFormat.mNewColor,
                            g->mClipRect);
        }

        aXOffset += aFont->StringWidth(aString);
        aString.clear();
        TodWriteStringSetFormat(aFormatStart + 1, theCurrentFormat);
        aFont = *theCurrentFormat.mNewFont;
      }
    } else {
      if (TestBit(theCurrentFormat.mFormatFlags,
                  TodStringFormatFlag::TOD_FORMAT_IGNORE_NEWLINES)) {
        if (CharIsSpaceInFormat(aCodePoint, theCurrentFormat)) {
          if (!aPrevCharWasSpace) {
            aString.append(1, ' ');
          }
          aPrevCharWasSpace = true;
          continue;
        }
        aPrevCharWasSpace = false;
      }

      aString.append(aCurCharPos, it);
    }
  }

  if (theDrawString) {
    aFont->DrawString(
        g, theX + aXOffset, theY, aString, theCurrentFormat.mNewColor, g->mClipRect);
  }
  return aXOffset + aFont->StringWidth(aString);
}

int TodWriteWordWrappedHelper(Graphics *g,
                              const std::string &theString,
                              int theX,
                              int theY,
                              TodStringListFormat &theCurrentFormat,
                              int theWidth,
                              DrawStringJustification theJustification,
                              bool theDrawString,
                              int theOffset,
                              int theLength,
                              int theMaxChars) {
  if (theOffset + theLength > theMaxChars) {
    theLength = theMaxChars - theOffset;
    if (theLength <= 0) {
      return -1;
    }
  }
  return TodWriteString(
      g, theString, theX, theY, theCurrentFormat, theWidth, theJustification, theDrawString, theOffset, theLength);
}

namespace {

int DrawUnicodeParagraphs(UnicodeText &theLayoutEngine,
                          Graphics *g,
                          std::string_view theText,
                          const Rect &theRect,
                          Font *theFont,
                          const Color &theColor,
                          DrawStringJustification theJustification,
                          bool theDrawString) {
  auto anOptions = theFont->GetUnicodeOptions();
  anOptions.mWrapWidth = std::max(1, theRect.mWidth);
  if (theJustification == DrawStringJustification::DS_ALIGN_CENTER ||
      theJustification == DrawStringJustification::DS_ALIGN_CENTER_VERTICAL_MIDDLE) {
    anOptions.mAlignment = TextAlignment::Center;
  } else if (theJustification == DrawStringJustification::DS_ALIGN_RIGHT ||
             theJustification == DrawStringJustification::DS_ALIGN_RIGHT_VERTICAL_MIDDLE) {
    anOptions.mAlignment = TextAlignment::Right;
  }

  TodStringListFormat aFormat;
  aFormat.mNewFont = &theFont;
  aFormat.mNewColor = theColor;
  std::string aParagraph;
  unsigned int aSpanStart = 0;
  int aHeight = 0;
  const bool aDraw = theDrawString && g && g->mDestImage;
  const auto anAddSpan = [&] {
    const auto anEnd = static_cast<unsigned int>(aParagraph.size());
    if (aSpanStart < anEnd) {
      anOptions.mSpans.push_back({aSpanStart, anEnd, (*aFormat.mNewFont)->GetUnicodeOptions().mPixelSize, aFormat.mNewColor});
      aSpanStart = anEnd;
    }
  };
  const auto aFinishParagraph = [&](bool theHardBreak) {
    anAddSpan();
    if (anOptions.mSpans.size() == 1 && anOptions.mSpans.front().mColor == theColor &&
        anOptions.mSpans.front().mPixelSize == anOptions.mPixelSize) {
      anOptions.mSpans.clear();
    }
    anOptions.mLineSpacing = (*aFormat.mNewFont)->GetLineSpacingOffset() + aFormat.mLineSpacingOffset;
    const auto aLayout = theLayoutEngine.Layout(aParagraph.empty() ? std::string_view(" ") : aParagraph, anOptions, aDraw);
    if (aDraw && aLayout.mImage) {
      g->mDestImage->BltF(aLayout.mImage,
                          theRect.mX + g->mTransX + aLayout.mInk.mX,
                          theRect.mY + g->mTransY + aHeight + aLayout.mInk.mY,
                          Rect(0, 0, aLayout.mInk.mWidth, aLayout.mInk.mHeight),
                          g->mClipRect,
                          anOptions.mSpans.empty() ? theColor : Color::WHITE,
                          g->GetDrawMode());
    }
    aHeight += std::max(0, aLayout.mHeight + (theHardBreak ? anOptions.mLineSpacing : 0));
    aParagraph.clear();
    anOptions.mSpans.clear();
    aSpanStart = 0;
  };

  bool aPrevSpace = false;
  while (!theText.empty()) {
    const char aByte = theText.front();
    theText.remove_prefix(1);
    if (aByte == '{') {
      const size_t aFormatEnd = theText.find('}');
      if (aFormatEnd != std::string_view::npos) {
        anAddSpan();
        TodWriteStringSetFormat(theText.data(), aFormat);
        theText.remove_prefix(aFormatEnd + 1);
        continue;
      }
    }
    const bool anIgnoreNewlines = TestBit(aFormat.mFormatFlags, TodStringFormatFlag::TOD_FORMAT_IGNORE_NEWLINES);
    if (aByte == '\n' && !anIgnoreNewlines) {
      aFinishParagraph(true);
      aPrevSpace = false;
      continue;
    }
    if (aFormat.mNewColor.mAlpha == 0 && TestBit(aFormat.mFormatFlags, TodStringFormatFlag::TOD_FORMAT_HIDE_UNTIL_MAGNETSHROOM)) {
      continue;
    }
    if (anIgnoreNewlines && (aByte == ' ' || aByte == '\n')) {
      if (!aPrevSpace) {
        aParagraph.push_back(' ');
      }
      aPrevSpace = true;
    } else {
      aParagraph.push_back(aByte);
      aPrevSpace = false;
    }
  }
  aFinishParagraph(false);
  return aHeight;
}

} // namespace

int TodDrawStringWrappedHelper(Graphics *g,
                               const std::string &theText,
                               const Rect &theRect,
                               Font *theFont,
                               const Color &theColor,
                               DrawStringJustification theJustification,
                               bool theDrawString) {
  if (!std::in_range<int>(theText.size())) {
    return 0;
  }
  if (gSexyAppBase && gSexyAppBase->mUnicodeText &&
      (std::ranges::any_of(theText, [](unsigned char c) { return c >= 0x80; }) || theFont->NeedsUnicodeLayout(theText))) {
    return DrawUnicodeParagraphs(*gSexyAppBase->mUnicodeText, g, theText, theRect, theFont, theColor, theJustification, theDrawString);
  }
  const auto aMaxChars = static_cast<int>(theText.size());
  TodStringListFormat aCurrentFormat;
  aCurrentFormat.mNewFont = &theFont;
  aCurrentFormat.mNewColor = theColor;
  aCurrentFormat.mFormatName = "";
  aCurrentFormat.mLineSpacingOffset = 0;
  aCurrentFormat.mFormatFlags = 0U;

  int aYOffset = theFont->GetAscent() - theFont->GetAscentPadding();
  int aLineSpacing = theFont->GetLineSpacing() + aCurrentFormat.mLineSpacingOffset;
  int aLineFeedPos = 0;
  int aCurPos = 0;
  int aCurWidth = 0;
  SexyChar aCurChar = '\0';
  SexyChar aPrevChar = '\0';
  int aSpacePos = -1;
  int aMaxWidth = 0;
  auto it = theText.begin();
  auto const end = theText.end();
  while (it != end) {
    auto const aCharStart = it;
    aCurPos = static_cast<int>(aCharStart - theText.begin());
    aCurChar = utf8::next(it, end);
    if (aCurChar == '{') {
      const char *aFmtStart = theText.c_str() + aCurPos;
      const char *aFormat = aFmtStart + 1;
      const char *aFmtEnd = strchr(aFormat, '}');
      if (aFmtEnd != nullptr) {
        it = theText.cbegin() + (aFmtEnd - theText.c_str()) + 1;
        int const aOldAscentOffset = theFont->GetAscent() - theFont->GetAscentPadding();
        Color const aExistingColor = aCurrentFormat.mNewColor;
        TodWriteStringSetFormat(aFormat, aCurrentFormat);
        aCurrentFormat.mNewColor = aExistingColor;
        int const aNewAscentOffset = (*aCurrentFormat.mNewFont)->GetAscent() - (*aCurrentFormat.mNewFont)->GetAscentPadding();
        aLineSpacing = (*aCurrentFormat.mNewFont)->GetLineSpacing() + aCurrentFormat.mLineSpacingOffset;
        aYOffset += aNewAscentOffset - aOldAscentOffset;
        continue;
      }
    } else if (CharIsSpaceInFormat(aCurChar, aCurrentFormat)) {
      aSpacePos = aCurPos;
      aCurChar = ' ';
    } else if (aCurChar == '\n') {
      aSpacePos = aCurPos;
      aCurWidth = theRect.mWidth + 1;
    }

    aCurWidth += (*aCurrentFormat.mNewFont)->CharWidthKern(aCurChar, aPrevChar);
    aPrevChar = aCurChar;
    if (aCurWidth > theRect.mWidth) {
      int aLineWidth = 0;
      if (aSpacePos != -1) {
        int const aCurY = static_cast<int>(g->mTransY) + theRect.mY + aYOffset;
        bool const aAllowDrawText = theDrawString && aCurY >= g->mClipRect.mY && aCurY <= g->mClipRect.mY + g->mClipRect.mHeight + aLineSpacing; // we do all that anyways cause the formatting
        TodWriteWordWrappedHelper(g,
                                  theText,
                                  theRect.mX,
                                  theRect.mY + aYOffset,
                                  aCurrentFormat,
                                  theRect.mWidth,
                                  theJustification,
                                  aAllowDrawText,
                                  aLineFeedPos,
                                  aSpacePos - aLineFeedPos,
                                  aMaxChars);

        aLineWidth = aCurWidth;
        if (aLineWidth < 0) {
          break;
        }

        it = theText.begin() + aSpacePos + 1;
        bool const aWrappedOnNewLine = theText[aSpacePos] == '\n';
        aCurPos = aSpacePos + 1;
        if (!aWrappedOnNewLine) {
          while (it != end) {
            auto const aSpaceCheck = it;
            uint32_t const aCodePoint = utf8::next(it, end);
            if (!CharIsSpaceInFormat(aCodePoint, aCurrentFormat)) {
              it = aSpaceCheck;
              break;
            }
          }
          aCurPos = static_cast<int>(it - theText.begin());
        }
      } else {

        aLineWidth =
            TodWriteWordWrappedHelper(g,
                                      theText,
                                      theRect.mX,
                                      theRect.mY + aYOffset,
                                      aCurrentFormat,
                                      theRect.mWidth,
                                      theJustification,
                                      theDrawString,
                                      aLineFeedPos,
                                      aCurPos - aLineFeedPos,
                                      aMaxChars);
        if (aLineWidth < 0) {
          break;
        }
      }

      aMaxWidth = std::max(aMaxWidth, aLineWidth);
      aYOffset += aLineSpacing;
      aLineFeedPos = aCurPos;
      aSpacePos = -1;
      aCurWidth = 0;
      aPrevChar = '\0';
    }
  }

  if (aLineFeedPos < static_cast<int>(theText.size())) {
    int const aLastLineLength =
        TodWriteWordWrappedHelper(g,
                                  theText,
                                  theRect.mX,
                                  theRect.mY + aYOffset,
                                  aCurrentFormat,
                                  theRect.mWidth,
                                  theJustification,
                                  theDrawString,
                                  aLineFeedPos,
                                  aMaxChars - aLineFeedPos,
                                  aMaxChars);
    if (aLastLineLength >= 0) {
      aYOffset += aLineSpacing;
    }
  } else {
    aYOffset += aLineSpacing;
  }

  return (*aCurrentFormat.mNewFont)->GetDescent() + aYOffset - aLineSpacing;
}

void TodDrawStringWrapped(Graphics *g,
                          const std::string &theText,
                          const Rect &theRect,
                          Font *theFont,
                          const Color &theColor,
                          DrawStringJustification theJustification) {
  std::string const aTextFinal = TodStringTranslate(theText);
  Rect aRectTodUse = theRect;
  if (theJustification == DrawStringJustification::DS_ALIGN_LEFT_VERTICAL_MIDDLE ||
      theJustification == DrawStringJustification::DS_ALIGN_RIGHT_VERTICAL_MIDDLE ||
      theJustification == DrawStringJustification::DS_ALIGN_CENTER_VERTICAL_MIDDLE) {
    aRectTodUse.mY +=
        (aRectTodUse.mHeight -
         TodDrawStringWrappedHelper(g, aTextFinal, aRectTodUse, theFont, theColor, theJustification, false)) /
        2;
  }
  TodDrawStringWrappedHelper(g, aTextFinal, aRectTodUse, theFont, theColor, theJustification, true);
}
