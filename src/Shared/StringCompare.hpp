#pragma once

#include <algorithm>
#include <cctype>
#include <cstddef>
#include <string_view>

// ASCII case-insensitive comparison with strcmp-style results (portable replacement for stricmp/strcasecmp).
inline int CompareNoCase(std::string_view theLeft, std::string_view theRight) {
  const std::size_t aCount = std::min(theLeft.size(), theRight.size());
  for (std::size_t i = 0; i < aCount; i++) {
    const int aLeft = std::tolower(static_cast<unsigned char>(theLeft[i]));
    const int aRight = std::tolower(static_cast<unsigned char>(theRight[i]));
    if (aLeft != aRight) {
      return aLeft - aRight;
    }
  }
  if (theLeft.size() < theRight.size()) {
    return -1;
  }
  return theLeft.size() > theRight.size() ? 1 : 0;
}

// Compares at most theMaxCount characters (portable replacement for strnicmp/strncasecmp).
inline int CompareNoCase(std::string_view theLeft, std::string_view theRight, std::size_t theMaxCount) {
  return CompareNoCase(theLeft.substr(0, std::min(theMaxCount, theLeft.size())),
                       theRight.substr(0, std::min(theMaxCount, theRight.size())));
}
