#pragma once

#include <string>

namespace Sexy {
class Version {
public:
  constexpr Version() = default;
  constexpr Version(int theMajor, int theMinor, int thePatch, int theBuildNumber = -1) noexcept
      : mMajor(theMajor), mMinor(theMinor), mPatch(thePatch), mBuildNumber(theBuildNumber) {
  }

  bool IsOlderThan(const Version &theVersion) const;
  bool IsEqual(const Version &theVersion) const;
  bool IsNewerThan(const Version &theVersion) const;
  std::string ToString() const;
  int mMajor = -1;
  int mMinor = -1;
  int mPatch = -1;
  int mBuildNumber = -1;
};
} // namespace Sexy