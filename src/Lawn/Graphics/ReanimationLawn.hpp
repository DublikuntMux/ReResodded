#pragma once

#include <map>
#include <memory>
#include <string_view>
#include <utility>
#include <vector>

#include "Common/ConstEnums.hpp"
#include "Common/ObjectType.hpp"
#include "Objects/PlantType.hpp"
#include "Objects/ZombieType.hpp"
#include "SexyAppFramework/EnumUtils.hpp"
namespace Sexy {
class Graphics;
class Image;
}; // namespace Sexy

class LawnApp;
class ReanimCacheImageVariation {
public:
  SeedType mSeedType;
  DrawVariation mDrawVariation;
  std::unique_ptr<Sexy::Image> mImage;
};

class Reanimation;
class ReanimatorCache {
public:
  TypeArray<Plant, std::unique_ptr<Sexy::Image>> mPlantImages;
  std::vector<ReanimCacheImageVariation> mImageVariationList;
  Sexy::EnumArray<std::unique_ptr<Sexy::Image>, LawnMowerType::NUM_MOWER_TYPES> mLawnMowers;
  // By the animations they show
  std::map<std::pair<ZombieType, std::string_view>, std::unique_ptr<Sexy::Image>> mZombieImages;
  LawnApp *mApp = nullptr;

  // Defined where Image is complete.
  ReanimatorCache();
  ~ReanimatorCache();

  void ReanimatorCacheInitialize(LawnApp *theApp);
  void ReanimatorCacheClear();
  void DrawCachedPlant(
      Sexy::Graphics *g, float thePosX, float thePosY, SeedType theSeedType, DrawVariation theDrawVariation);
  void DrawCachedMower(Sexy::Graphics *g, float thePosX, float thePosY, LawnMowerType theMowerType);
  void DrawCachedZombie(Sexy::Graphics *g, float thePosX, float thePosY, ZombieType theZombieType);
  void DrawCachedZombie(Sexy::Graphics *g, float thePosX, float thePosY, ZombieType theZombieType, const char *theTrackName);
  std::unique_ptr<Sexy::Image> MakeBlankImage(int theWidth, int theHeight);
  std::unique_ptr<Sexy::Image> MakeCachedPlantFrame(SeedType theSeedType, DrawVariation theDrawVariation);
  std::unique_ptr<Sexy::Image> MakeCachedMowerFrame(LawnMowerType theMowerType);
  std::unique_ptr<Sexy::Image> MakeCachedZombieFrame(ZombieType theZombieType, const char *theTrackName);
  static void GetPlantImageSize(
      SeedType theSeedType, int &theOffsetX, int &theOffsetY, int &theWidth, int &theHeight);
  static void DrawReanimatorFrame(Sexy::Graphics *g,
                                  float thePosX,
                                  float thePosY,
                                  ReanimationType theReanimationType,
                                  const char *theTrackName,
                                  DrawVariation theDrawVariation);
  static void UpdateReanimationForVariation(Reanimation *theReanim, DrawVariation theDrawVariation);
};
