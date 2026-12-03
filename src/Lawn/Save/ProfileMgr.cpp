#include "Save/ProfileMgr.hpp"

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <string>

#include "Save/PlayerInfo.hpp"
#include "Save/ProfileSyncer.hpp"
#include "SexyAppFramework/Common.hpp"
#include "StringCompare.hpp"
#include "TodLib/TodDebug.hpp"

using namespace Sexy;

PlayerInfo *ProfileMgr::GetAnyProfile() {
  if (mProfileMap.empty()) {
    return nullptr;
  }

  PlayerInfo *aPlayerInfo = &mProfileMap.begin()->second;
  aPlayerInfo->LoadDetails();
  aPlayerInfo->mUseSeq = mNextProfileUseSeq++;
  return aPlayerInfo;
}

void ProfileMgr::Clear() {
  mProfileMap.clear();
  mNextProfileId = 1U;
  mNextProfileUseSeq = 1U;
}

void ProfileMgr::SyncState(ProfileSyncer &theSync) {
  if (theSync.mReading) {
    mProfileMap.clear();

    unsigned long aMaxProfileId = 0;
    unsigned long aMaxUseSeq = 0;
    auto const aUsersItr = theSync.mJSON.find("users");
    if (aUsersItr != theSync.mJSON.end() && aUsersItr->is_array()) {
      for (auto const &anUser : *aUsersItr) {
        if (!anUser.is_object()) {
          continue;
        }
        ProfileSyncer aUserSyncer;
        aUserSyncer.mJSON = anUser;
        aUserSyncer.mReading = true;
        PlayerInfo aProfile;
        aProfile.SyncSummary(aUserSyncer);

        aMaxProfileId = std::max(aProfile.mId, aMaxProfileId);
        aMaxUseSeq = std::max(aProfile.mUseSeq, aMaxUseSeq);

        mProfileMap[aProfile.mName] = aProfile;
      }
    }

    mNextProfileId = aMaxProfileId + 1;
    mNextProfileUseSeq = aMaxUseSeq + 1;
  } else {
    auto &aUsers = theSync.mJSON["users"];
    aUsers = nlohmann::json::array();

    for (auto &aProfile : mProfileMap) {
      ProfileSyncer aUserSyncer;

      aProfile.second.SyncSummary(aUserSyncer);

      aUsers.push_back(aUserSyncer.mJSON);
    }
  }
}

void ProfileMgr::Load() {
  try {
    std::string aFileName = GetAppDataFolder() + "profiles/users.json";
    if (std::filesystem::exists(aFileName)) {
      ProfileSyncer aSync(aFileName);
      if (aSync.mCanRead) {
        aSync.mReading = true;
        SyncState(aSync);
      } else {
        TodTraceAndLog("[LawnProject] - Couldn't read profile file : {}\nResetting it", aFileName);
        Clear();
      }
    }
  } catch (const nlohmann::json::exception &anError) {
    TodTraceAndLog("[LawnProject] - Failed to load profiles: {}\n", anError.what());
    Clear();
  }
}

void ProfileMgr::Save() {
  MkDir(GetAppDataFolder() + "profiles");
  std::string const aFileName = GetAppDataFolder() + "profiles/users.json";
  ProfileSyncer aSync;
  SyncState(aSync);
  std::ofstream aOutFile(aFileName);
  if (aOutFile) {
    aOutFile << aSync.mJSON.dump(2);
  }
}

void ProfileMgr::DeleteProfile(ProfileMap::iterator theProfile) {
  theProfile->second.DeleteUserFiles();
  mProfileMap.erase(theProfile);
}

bool ProfileMgr::DeleteProfile(const std::string &theName) {
  auto const anItr = mProfileMap.find(theName);
  if (anItr == mProfileMap.end()) {
    return false;
  }

  DeleteProfile(anItr);
  return true;
}

bool ProfileMgr::RenameProfile(const std::string &theOldName, const std::string &theNewName) {
  auto const anOldItr = mProfileMap.find(theOldName);
  if (anOldItr == mProfileMap.end()) {
    return false;
  }
  if (CompareNoCase(theOldName, theNewName) == 0) {
    anOldItr->second.mName = theNewName;
  } else {
    auto const aRet = mProfileMap.emplace(theNewName, anOldItr->second);
    if (!aRet.second) {
      return false;
    }
    mProfileMap.erase(anOldItr);
    aRet.first->second.mName = theNewName;
  }
  return true;
}

void ProfileMgr::DeleteOldestProfile() {
  if (mProfileMap.empty()) {
    return;
  }

  auto anOldest = mProfileMap.begin();
  for (auto anItr = anOldest; anItr != mProfileMap.end(); anItr++) {
    if (anItr->second.mUseSeq < anOldest->second.mUseSeq) {
      anOldest = anItr;
    }
  }
  DeleteProfile(anOldest);
}

PlayerInfo *ProfileMgr::GetProfile(const std::string &theName) {
  auto const anItr = mProfileMap.find(theName);
  if (anItr != mProfileMap.end()) {
    PlayerInfo *aProfile = &anItr->second;
    aProfile->LoadDetails();
    aProfile->mUseSeq = mNextProfileUseSeq++;
    return aProfile;
  }
  return nullptr;
}

PlayerInfo *ProfileMgr::AddProfile(const std::string &theName) {
  auto const aRet = mProfileMap.emplace(theName, PlayerInfo());
  if (aRet.second) {
    PlayerInfo *aProfile = &aRet.first->second;
    aProfile->mName = theName;
    aProfile->mId = mNextProfileId++;
    aProfile->mUseSeq = mNextProfileUseSeq++;
    DeleteOldProfiles();
    return aProfile;
  }
  return nullptr;
}
