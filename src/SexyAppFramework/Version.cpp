#include "Version.hpp"

#include <format>
#include <string>

using namespace Sexy;

bool Version::IsOlderThan(const Version &theVersion) const {
  if (mMajor != theVersion.mMajor) {
    return mMajor < theVersion.mMajor;
  }
  if (mMinor != theVersion.mMinor) {
    return mMinor < theVersion.mMinor;
  }
  if (mPatch != theVersion.mPatch) {
    return mPatch < theVersion.mPatch;
  }

  // A build number of -1 means the build number is ignored.
  return mBuildNumber != -1 && theVersion.mBuildNumber != -1 && mBuildNumber < theVersion.mBuildNumber;
}

bool Version::IsEqual(const Version &theVersion) const {
  return mMajor == theVersion.mMajor && mMinor == theVersion.mMinor && mPatch == theVersion.mPatch &&
         mBuildNumber == theVersion.mBuildNumber;
}

bool Version::IsNewerThan(const Version &theVersion) const {
  return !IsOlderThan(theVersion) && !IsEqual(theVersion);
}

std::string Sexy::Version::ToString() const {
  if (mBuildNumber == -1) {
    return std::format("{}.{}.{}", mMajor, mMinor, mPatch);
  }
  return std::format("{}.{}.{}.{}", mMajor, mMinor, mPatch, mBuildNumber);
}
