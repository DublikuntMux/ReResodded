#include "System/TypingCheck.hpp"

#include <cctype>
#include <cstddef>
#include <string>

#include "SexyAppFramework/KeyCodes.hpp"
using namespace Sexy;

TypingCheck::TypingCheck(const std::string &thePhrase) {
  SetPhrase(thePhrase);
}

void TypingCheck::SetPhrase(const std::string &thePhrase) {
  mPhrase.clear();
  for (char const aChar : thePhrase) {
    AddChar(aChar);
  }
}

void TypingCheck::AddKeyCode(Sexy::KeyCode theKeyCode) {
  mPhrase.append(1, static_cast<char>(theKeyCode));
}

void TypingCheck::AddChar(char theChar) {
  theChar = static_cast<char>(std::tolower(static_cast<unsigned char>(theChar)));
  std::string const aCharString(1, theChar);
  AddKeyCode(GetKeyCodeFromName(aCharString));
}

bool TypingCheck::Check() {
  if (mRecentTyping == mPhrase) {
    mRecentTyping.clear();
    return true;
  }
  return false;
}

bool TypingCheck::Check(Sexy::KeyCode theKeyCode) {
  mRecentTyping.append(1, static_cast<char>(std::tolower(static_cast<unsigned char>(theKeyCode))));
  size_t const aLength = mPhrase.size();
  if (aLength == 0) {
    return false;
  }

  if (mRecentTyping.size() > aLength) {
    mRecentTyping = mRecentTyping.substr(1, aLength);
  }

  return Check();
}
