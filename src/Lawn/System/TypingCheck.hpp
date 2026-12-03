#pragma once

#include <string>

#include "SexyAppFramework/KeyCodes.hpp"

class TypingCheck {
protected:
  std::string mPhrase;
  std::string mRecentTyping;

public:
  TypingCheck() = default;
  explicit TypingCheck(const std::string &thePhrase);

  void SetPhrase(const std::string &thePhrase);
  void AddKeyCode(Sexy::KeyCode theKeyCode);
  void AddChar(char theChar);
  bool Check();
  bool Check(Sexy::KeyCode theKeyCode);
};
