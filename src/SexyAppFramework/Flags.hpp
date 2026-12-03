#pragma once

namespace Sexy {

class FlagsMod {
public:
  unsigned int mAddFlags = 0;
  unsigned int mRemoveFlags = 0;
};

inline void ModFlags(unsigned int &theFlags, const FlagsMod &theFlagMod) {
  theFlags = (theFlags | theFlagMod.mAddFlags) & ~theFlagMod.mRemoveFlags;
}

inline unsigned int GetModFlags(unsigned int theFlags, const FlagsMod &theFlagMod) {
  return (theFlags | theFlagMod.mAddFlags) & ~theFlagMod.mRemoveFlags;
}

class ModalFlags {
public:
  unsigned int mOverFlags;
  unsigned int mUnderFlags;
  bool mIsOver;

  void ModFlags(const FlagsMod &theFlagsMod) {
    Sexy::ModFlags(mOverFlags, theFlagsMod);
    Sexy::ModFlags(mUnderFlags, theFlagsMod);
  }

  unsigned int GetFlags() const {
    return mIsOver ? mOverFlags : mUnderFlags;
  }
};

class AutoModalFlags {
public:
  ModalFlags *mModalFlags;
  unsigned int mOldOverFlags;
  unsigned int mOldUnderFlags;

  AutoModalFlags(ModalFlags *theModalFlags, const FlagsMod &theFlagMod)
      : mModalFlags(theModalFlags), mOldOverFlags(theModalFlags->mOverFlags), mOldUnderFlags(theModalFlags->mUnderFlags) {
    theModalFlags->ModFlags(theFlagMod);
  }

  AutoModalFlags(const AutoModalFlags &) = delete;
  AutoModalFlags &operator=(const AutoModalFlags &) = delete;

  ~AutoModalFlags() {
    mModalFlags->mOverFlags = mOldOverFlags;
    mModalFlags->mUnderFlags = mOldUnderFlags;
  }
};

} // namespace Sexy
