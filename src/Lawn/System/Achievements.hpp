#pragma once

#include "Common/ConstEnums.hpp"
#include "SexyAppFramework/Common.hpp"
#include "SexyAppFramework/EnumUtils.hpp"
#include "SexyAppFramework/Rect.hpp"

class LawnApp;

class AchievementDefinition {
public:
  const SexyCharByte *mName;
  const SexyCharByte *mDescription;
};

extern Sexy::EnumArray<AchievementDefinition, AchievementID::NUM_ACHIEVEMENT_TYPES> gAchievementDefs;

class Achievements {
public:
  LawnApp *mApp;

  explicit Achievements(LawnApp *theApp);

  static AchievementDefinition GetAchievementDefinition(AchievementID theAchievement);
  /// @return Where the icon of an achievement is in the image of all icons, which has them in the order of their ids
  static Sexy::Rect GetIconRect(AchievementID theAchievement);
  void GiveAchievement(AchievementID theAchievement, bool theForceGive = false) const;
  void SyncAchievements();
  bool HasUnshownAchievements() const;
};
