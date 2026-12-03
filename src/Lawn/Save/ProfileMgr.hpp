#pragma once

#include <cstddef>
#include <map>
#include <string>
#include <utility>

#include "Save/PlayerInfo.hpp"
#include "SexyAppFramework/Common.hpp"

class ProfileSyncer;
using ProfilePair = std::pair<std::string, PlayerInfo>;
using ProfileMap = std::map<std::string, PlayerInfo, Sexy::StringLessNoCase>;

class ProfileMgr {
protected:
  ProfileMap mProfileMap;
  unsigned long mNextProfileId = 0;
  unsigned long mNextProfileUseSeq = 0;

  void SyncState(ProfileSyncer &theSync);
  void DeleteOldestProfile();
  void DeleteOldProfiles() {
    while (mProfileMap.size() > 200) {
      DeleteOldestProfile();
    }
  }

public:
  bool DeleteProfile(const std::string &theName);

protected:
  void DeleteProfile(ProfileMap::iterator theProfile);

public:
  ProfileMgr() {
    Clear();
  }
  virtual ~ProfileMgr() = default;

  void Clear();
  void Load();
  void Save();
  std::size_t GetNumProfiles() const {
    return mProfileMap.size();
  }
  PlayerInfo *GetProfile(const std::string &theName);
  PlayerInfo *AddProfile(const std::string &theName);
  PlayerInfo *GetAnyProfile();
  bool RenameProfile(const std::string &theOldName, const std::string &theNewName);
  ProfileMap &GetProfileMap() {
    return mProfileMap;
  }
};
