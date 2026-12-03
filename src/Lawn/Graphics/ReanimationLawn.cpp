#include "Graphics/ReanimationLawn.hpp"

#include <algorithm>
#include <array>
#include <memory>

#include "Common/ConstEnums.hpp"
#include "LawnApp.hpp"
#include "Objects/Plant.hpp"
#include "Objects/PlantDefinition.hpp"
#include "Objects/PlantType.hpp"
#include "Objects/Zombie.hpp"
#include "Objects/ZombieDefinition.hpp"
#include "Objects/ZombieType.hpp"
#include "Objects/Zombies/PlantHeads.hpp"
#include "SexyAppFramework/Color.hpp"
#include "SexyAppFramework/Image.hpp"
#include "SexyAppFramework/Renderer.hpp"
#include "SexyAppFramework/Shader.hpp"
#include "TodLib/FilterEffect.hpp"
#include "TodLib/Reanimator.hpp"
#include "TodLib/TodCommon.hpp"
#include "TodLib/TodDebug.hpp"

using namespace Sexy;

ReanimatorCache::ReanimatorCache() = default;
ReanimatorCache::~ReanimatorCache() = default;

void ReanimatorCache::UpdateReanimationForVariation(Reanimation *theReanim, DrawVariation theDrawVariation) {
  if (theDrawVariation >= DrawVariation::VARIATION_MARIGOLD_WHITE &&
      theDrawVariation <= DrawVariation::VARIATION_MARIGOLD_LIGHT_GREEN) {
    int const aVariationIndex = static_cast<int>(theDrawVariation) - static_cast<int>(DrawVariation::VARIATION_MARIGOLD_WHITE);
    static const auto MARIGOLD_VARIATIONS = std::to_array<Color>({
        Color(255, 255, 255),
        Color(230, 30, 195),
        Color(250, 125, 5),
        Color(255, 145, 215),
        Color(160, 255, 245),
        Color(230, 30, 30),
        Color(5, 130, 255),
        Color(195, 55, 235),
        Color(235, 210, 255),
        Color(255, 245, 55),
        Color(180, 255, 105),
    });

    TOD_ASSERT(aVariationIndex >= 0 && aVariationIndex < static_cast<int>(MARIGOLD_VARIATIONS.size()));
    if (aVariationIndex >= 0 && aVariationIndex < static_cast<int>(MARIGOLD_VARIATIONS.size()) &&
        theReanim->TrackExists("Marigold_petals")) {
      theReanim->GetTrackInstanceByName("Marigold_petals")->mTrackColor = MARIGOLD_VARIATIONS[aVariationIndex];
    }
  } else {
    switch (theDrawVariation) {
    case DrawVariation::VARIATION_IMITATER:
      theReanim->mFilterEffect = FilterEffect::FILTER_EFFECT_WASHED_OUT;
      break;
    case DrawVariation::VARIATION_IMITATER_LESS:
      theReanim->mFilterEffect = FilterEffect::FILTER_EFFECT_LESS_WASHED_OUT;
      break;
    case DrawVariation::VARIATION_ZEN_GARDEN:
      theReanim->SetFramesForLayer("anim_zengarden");
      break;
    case DrawVariation::VARIATION_ZEN_GARDEN_WATER:
      theReanim->SetFramesForLayer("anim_waterplants");
      break;
    case DrawVariation::VARIATION_AQUARIUM:
      theReanim->SetFramesForLayer("anim_idle_aquarium");
      break;
    case DrawVariation::VARIATION_SPROUT_NO_FLOWER:
      theReanim->SetFramesForLayer("anim_idle_noflower");
      break;
    default:
      TOD_ASSERT(false);
      break;
    }
  }
}

void ReanimatorCache::DrawReanimatorFrame(Graphics *g,
                                          float thePosX,
                                          float thePosY,
                                          ReanimationType theReanimationType,
                                          const char *theTrackName,
                                          DrawVariation theDrawVariation) {
  Reanimation aReanim;
  aReanim.ReanimationInitializeType(thePosX, thePosY, theReanimationType);

  if (theTrackName != nullptr && aReanim.TrackExists(theTrackName)) {
    aReanim.SetFramesForLayer(theTrackName);
  }
  if (theReanimationType == ReanimationType::REANIM_KERNELPULT) {
    aReanim.AssignRenderGroupToTrack("Cornpult_butter", RENDER_GROUP_HIDDEN);
  } else if (theReanimationType == ReanimationType::REANIM_SUNFLOWER) {
    aReanim.mAnimTime = 0.15f;
  }
  aReanim.AssignRenderGroupToTrack("anim_waterline", RENDER_GROUP_HIDDEN);

  if (g->GetColorizeImages()) {
    aReanim.mColorOverride = g->GetColor();
  }
  aReanim.OverrideScale(g->mScaleX, g->mScaleY);

  if (theDrawVariation != DrawVariation::VARIATION_NORMAL) {
    UpdateReanimationForVariation(&aReanim, theDrawVariation);
  }

  aReanim.Draw(g);
}

std::unique_ptr<Image> ReanimatorCache::MakeBlankImage(int theWidth, int theHeight) {
  std::unique_ptr<Image> aImage = std::make_unique<Image>(mApp);

  aImage->Create(theWidth, theHeight);
  return aImage;
}

void ReanimatorCache::GetPlantImageSize(
    SeedType theSeedType, int &theOffsetX, int &theOffsetY, int &theWidth, int &theHeight) {
  theOffsetX = -20;
  theOffsetY = -20;
  theWidth = 120;
  theHeight = 120;

  if (theSeedType == SeedType::Of<Plants::TallNut>()) {
    theOffsetY = -40;
    theHeight += 40;
  } else if (theSeedType == SeedType::Of<Plants::MelonPult>() || theSeedType == SeedType::Of<Plants::WinterMelon>()) {
    theOffsetX = -40;
    theWidth += 40;
  } else if (theSeedType == SeedType::Of<Plants::CobCannon>()) {
    theWidth += 80;
  }
}

std::unique_ptr<Image> ReanimatorCache::MakeCachedMowerFrame(LawnMowerType theMowerType) {
  Shader *aOldShader = mApp->mRenderer->mCurrentShader;
  mApp->mRenderer->mCurrentShader = nullptr;
  std::unique_ptr<Image> aImage;

  switch (theMowerType) {
  case LawnMowerType::LAWNMOWER_LAWN: {
    aImage = MakeBlankImage(90, 100);
    Graphics aMemoryGraphics(aImage.get());
    aMemoryGraphics.mScaleX = 0.85f;
    aMemoryGraphics.mScaleY = 0.85f;
    DrawReanimatorFrame(&aMemoryGraphics,
                        10.0f,
                        0.0f,
                        ReanimationType::REANIM_LAWNMOWER,
                        "anim_normal",
                        DrawVariation::VARIATION_NORMAL);
    break;
  }
  case LawnMowerType::LAWNMOWER_POOL: {
    aImage = MakeBlankImage(90, 100);
    Graphics aMemoryGraphics(aImage.get());
    aMemoryGraphics.mScaleX = 0.8f;
    aMemoryGraphics.mScaleY = 0.8f;
    DrawReanimatorFrame(&aMemoryGraphics,
                        10.0f,
                        25.0f,
                        ReanimationType::REANIM_POOL_CLEANER,
                        nullptr,
                        DrawVariation::VARIATION_NORMAL);
    break;
  }
  case LawnMowerType::LAWNMOWER_ROOF: {
    aImage = MakeBlankImage(90, 100);
    Graphics aMemoryGraphics(aImage.get());
    aMemoryGraphics.mScaleX = 0.85f;
    aMemoryGraphics.mScaleY = 0.85f;
    DrawReanimatorFrame(&aMemoryGraphics,
                        10.0f,
                        0.0f,
                        ReanimationType::REANIM_ROOF_CLEANER,
                        nullptr,
                        DrawVariation::VARIATION_NORMAL);
    break;
  }
  case LawnMowerType::LAWNMOWER_SUPER_MOWER: {
    aImage = MakeBlankImage(90, 100);
    Graphics aMemoryGraphics(aImage.get());
    aMemoryGraphics.mScaleX = 0.85f;
    aMemoryGraphics.mScaleY = 0.85f;
    DrawReanimatorFrame(&aMemoryGraphics,
                        10.0f,
                        0.0f,
                        ReanimationType::REANIM_LAWNMOWER,
                        "anim_tricked",
                        DrawVariation::VARIATION_NORMAL);
    break;
  }
  default:
    TOD_ASSERT(false);
    break;
  }
  mApp->mRenderer->mCurrentShader = aOldShader;

  return aImage;
}

std::unique_ptr<Image> ReanimatorCache::MakeCachedPlantFrame(SeedType theSeedType, DrawVariation theDrawVariation) {
  Shader *aOldShader = mApp->mRenderer->mCurrentShader;
  mApp->mRenderer->mCurrentShader = nullptr;

  int aOffsetX = 0;
  int aOffsetY = 0;
  int aWidth = 0;
  int aHeight = 0;
  GetPlantImageSize(theSeedType, aOffsetX, aOffsetY, aWidth, aHeight);
  std::unique_ptr<Image> aImage = MakeBlankImage(aWidth, aHeight);
  Graphics aMemoryGraphics(aImage.get());

  const PlantDefinition &aPlantDef = (*theSeedType);

  if (theSeedType == SeedType::Of<Plants::PotatoMine>()) {
    aMemoryGraphics.mScaleX = 0.85f;
    aMemoryGraphics.mScaleY = 0.85f;
    DrawReanimatorFrame(&aMemoryGraphics,
                        -static_cast<int>(aOffsetX - 12.0f),
                        -static_cast<int>(aOffsetY - 12.0f),
                        aPlantDef.mReanimationType,
                        "anim_armed",
                        theDrawVariation);
  } else if (theSeedType == SeedType::Of<Plants::CoffeeBean>()) {
    aMemoryGraphics.mScaleX = 0.8f;
    aMemoryGraphics.mScaleY = 0.8f;
    DrawReanimatorFrame(&aMemoryGraphics,
                        -static_cast<int>(aOffsetX - 12.0f),
                        -static_cast<int>(aOffsetY - 12.0f),
                        aPlantDef.mReanimationType,
                        "anim_idle",
                        theDrawVariation);
  } else if (theSeedType == SeedType::Of<Plants::ExplodeONut>()) {
    aMemoryGraphics.SetColorizeImages(true);
    aMemoryGraphics.SetColor(Color(255, 64, 64));
    DrawReanimatorFrame(
        &aMemoryGraphics, -aOffsetX, -aOffsetY, aPlantDef.mReanimationType, "anim_idle", theDrawVariation);
  } else {
    DrawReanimatorFrame(
        &aMemoryGraphics, -aOffsetX, -aOffsetY, aPlantDef.mReanimationType, "anim_idle", theDrawVariation);

    if (theSeedType == SeedType::Of<Plants::Peashooter>() || theSeedType == SeedType::Of<Plants::SnowPea>() ||
        theSeedType == SeedType::Of<Plants::Repeater>() || theSeedType == SeedType::Of<Plants::LeftPeater>() ||
        theSeedType == SeedType::Of<Plants::GatlingPea>()) {
      DrawReanimatorFrame(
          &aMemoryGraphics, -aOffsetX, -aOffsetY, aPlantDef.mReanimationType, "anim_head_idle", theDrawVariation);
    } else if (theSeedType == SeedType::Of<Plants::SplitPea>()) {
      DrawReanimatorFrame(
          &aMemoryGraphics, -aOffsetX, -aOffsetY, aPlantDef.mReanimationType, "anim_head_idle", theDrawVariation);
      DrawReanimatorFrame(&aMemoryGraphics,
                          -aOffsetX,
                          -aOffsetY,
                          aPlantDef.mReanimationType,
                          "anim_splitpea_idle",
                          theDrawVariation);
    } else if (theSeedType == SeedType::Of<Plants::Threepeater>()) {
      DrawReanimatorFrame(&aMemoryGraphics,
                          -aOffsetX,
                          -aOffsetY,
                          aPlantDef.mReanimationType,
                          "anim_head_idle1",
                          theDrawVariation);
      DrawReanimatorFrame(&aMemoryGraphics,
                          -aOffsetX,
                          -aOffsetY,
                          aPlantDef.mReanimationType,
                          "anim_head_idle3",
                          theDrawVariation);
      DrawReanimatorFrame(&aMemoryGraphics,
                          -aOffsetX,
                          -aOffsetY,
                          aPlantDef.mReanimationType,
                          "anim_head_idle2",
                          theDrawVariation);
    }
  }
  mApp->mRenderer->mCurrentShader = aOldShader;

  return aImage;
}

std::unique_ptr<Image> ReanimatorCache::MakeCachedZombieFrame(ZombieType theZombieType, const char *theTrackName) {
  Shader *aOldShader = mApp->mRenderer->mCurrentShader;
  mApp->mRenderer->mCurrentShader = nullptr;

  std::unique_ptr<Image> aImage = MakeBlankImage(200, 210);
  Graphics aMemoryGraphics(aImage.get());

  const ZombieDefinition &aZombieDef = *theZombieType;
  TOD_ASSERT(aZombieDef.mReanimationType != ReanimationType::REANIM_NONE);

  float aPosX = 40.0f;
  float aPosY = 40.0f;
  if (aZombieDef.mHeadImage) {
    Reanimation aReanim;
    aReanim.ReanimationInitializeType(aPosX, aZombieDef.mIconY, aZombieDef.mReanimationType);
    if (theTrackName && aReanim.TrackExists(theTrackName)) {
      aReanim.SetFramesForLayer(theTrackName);
    }
    aReanim.SetImageOverride("anim_head1", *aZombieDef.mHeadImage);
    aReanim.Draw(&aMemoryGraphics);
  } else if (aZombieDef.mReanimationType == ReanimationType::REANIM_ZOMBIE) {
    Reanimation aReanim;
    aReanim.ReanimationInitializeType(aPosX, aPosY, aZombieDef.mReanimationType);
    aReanim.SetFramesForLayer("anim_idle");
    Zombie::SetupReanimLayers(&aReanim, theZombieType);

    if (theZombieType == ZombieType::Of<Zombies::ScreenDoor>()) {
      aReanim.AssignRenderGroupToTrack("anim_screendoor", RENDER_GROUP_NORMAL);
    } else if (aZombieDef.mPlantHead) {
      Zombies::PlantHead::AttachPlant(aReanim, *mApp, *aZombieDef.mPlantHead);
      aReanim.mAnimRate = 0.0f;
      aReanim.Update();
    } else if (theZombieType == ZombieType::Of<Zombies::Flag>()) {
      Reanimation aReanimFlag;
      aReanimFlag.ReanimationInitializeType(aPosX, aPosY, ReanimationType::REANIM_FLAG);
      aReanimFlag.SetFramesForLayer("Zombie_flag");
      aReanimFlag.Draw(&aMemoryGraphics);
    }
    aReanim.Draw(&aMemoryGraphics);
  } else if (theZombieType == ZombieType::Of<Zombies::Dancer>()) {
    Reanimation aReanim;
    aPosX += 8;
    aPosY += 32;

    aReanim.ReanimationInitializeType(aPosX, aPosY, aZombieDef.mReanimationType);
    aReanim.OverrideScale(0.8f, 0.8f);
    aReanim.PlayReanim("anim_moonwalk", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 0, 24.0f);
    aReanim.Draw(&aMemoryGraphics);
  } else if (theZombieType == ZombieType::Of<Zombies::BackupDancer>()) {
    Reanimation aReanim;
    aPosX += 8;
    aPosY += 32;

    aReanim.ReanimationInitializeType(aPosX, aPosY, aZombieDef.mReanimationType);
    aReanim.PlayReanim("anim_armraise", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 0, 24.0f);
    aReanim.mAnimTime = 0.5f;
    aReanim.Draw(&aMemoryGraphics);
  } else if (theZombieType == ZombieType::Of<Zombies::Balloon>()) {

    Reanimation aReanim;
    aReanim.ReanimationInitializeType(aPosX, aPosY, aZombieDef.mReanimationType);
    aReanim.PlayReanim("anim_idle", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 0, 24.0f);
    Reanimation aPropellerReanim;
    aPropellerReanim.ReanimationInitializeType(aPosX, aPosY, aZombieDef.mReanimationType);
    aPropellerReanim.SetFramesForLayer("Propeller");
    aReanim.Draw(&aMemoryGraphics);
    aPropellerReanim.Draw(&aMemoryGraphics);
  } else if (aZombieDef.mReanimationType == ReanimationType::REANIM_BOSS) {
    Reanimation aReanim;
    aReanim.ReanimationInitializeType(-524.0f, -88.0f, aZombieDef.mReanimationType);
    aReanim.SetFramesForLayer("anim_head_idle");
    Reanimation aReanimDriver;
    aReanimDriver.ReanimationInitializeType(46.0f, 22.0f, ReanimationType::REANIM_BOSS_DRIVER);
    aReanimDriver.SetFramesForLayer("anim_idle");

    aReanim.Draw(&aMemoryGraphics);
    aReanimDriver.Draw(&aMemoryGraphics);
    aReanim.AssignRenderGroupToTrack("boss_body1", RENDER_GROUP_HIDDEN);
    aReanim.AssignRenderGroupToTrack("boss_neck", RENDER_GROUP_HIDDEN);
    aReanim.AssignRenderGroupToTrack("boss_head2", RENDER_GROUP_HIDDEN);
    aReanim.Draw(&aMemoryGraphics);
  } else {
    DrawReanimatorFrame(
        &aMemoryGraphics, aPosX, aZombieDef.mIconY, aZombieDef.mReanimationType, theTrackName, DrawVariation::VARIATION_NORMAL);
  }
  mApp->mRenderer->mCurrentShader = aOldShader;

  return aImage;
}

void ReanimatorCache::ReanimatorCacheInitialize(LawnApp *theApp) {
  mApp = theApp;
}

void ReanimatorCache::ReanimatorCacheClear() {
  mPlantImages = {};
  mImageVariationList.clear();
  mLawnMowers = {};
  mZombieImages.clear();
}

void ReanimatorCache::DrawCachedPlant(
    Graphics *g, float thePosX, float thePosY, SeedType theSeedType, DrawVariation theDrawVariation) {
  TOD_ASSERT(IsPlantType(theSeedType));
  if (!IsPlantType(theSeedType)) {
    return;
  }

  Image *aImage = nullptr;
  if (theDrawVariation != DrawVariation::VARIATION_NORMAL) {
    auto aVariation = std::ranges::find_if(mImageVariationList,
                                           [&](const ReanimCacheImageVariation &theVariation) {
                                             return theVariation.mSeedType == theSeedType &&
                                                    theVariation.mDrawVariation == theDrawVariation;
                                           });
    if (aVariation == mImageVariationList.end()) {
      // Newest variations go first, matching the original head insertion order.
      mImageVariationList.insert(mImageVariationList.begin(),
                                 {theSeedType, theDrawVariation, MakeCachedPlantFrame(theSeedType, theDrawVariation)});
      aVariation = mImageVariationList.begin();
    }
    aImage = aVariation->mImage.get();
  } else {
    std::unique_ptr<Image> &aCached = mPlantImages[theSeedType];
    if (aCached == nullptr) {
      aCached = MakeCachedPlantFrame(theSeedType, DrawVariation::VARIATION_NORMAL);
    }
    aImage = aCached.get();
  }

  int aOffsetX = 0;
  int aOffsetY = 0;
  int aWidth = 0;
  int aHeight = 0;
  GetPlantImageSize(theSeedType, aOffsetX, aOffsetY, aWidth, aHeight);
  TodDrawImageScaledF(
      g, aImage, thePosX + (aOffsetX * g->mScaleX), thePosY + (aOffsetY * g->mScaleY), g->mScaleX, g->mScaleY);
}

void ReanimatorCache::DrawCachedMower(Graphics *g, float thePosX, float thePosY, LawnMowerType theMowerType) {
  TOD_ASSERT(static_cast<int>(theMowerType) >= 0 && theMowerType < LawnMowerType::NUM_MOWER_TYPES);
  if (static_cast<int>(theMowerType) < 0 || theMowerType >= LawnMowerType::NUM_MOWER_TYPES) {
    return;
  }

  if (mLawnMowers[static_cast<int>(theMowerType)] == nullptr) {
    mLawnMowers[theMowerType] = MakeCachedMowerFrame(theMowerType);
  }
  TodDrawImageScaledF(g, mLawnMowers[theMowerType].get(), thePosX - 20.0f, thePosY, g->mScaleX, g->mScaleY);
}

void ReanimatorCache::DrawCachedZombie(Graphics *g, float thePosX, float thePosY, ZombieType theZombieType) {
  if (theZombieType) {
    DrawCachedZombie(g, thePosX, thePosY, theZombieType, theZombieType->mIconTrack);
  }
}

void ReanimatorCache::DrawCachedZombie(Graphics *g, float thePosX, float thePosY, ZombieType theZombieType, const char *theTrackName) {
  std::unique_ptr<Image> &anImage = mZombieImages[{theZombieType, theTrackName}];
  if (anImage == nullptr) {
    anImage = MakeCachedZombieFrame(theZombieType, theTrackName);
  }
  TodDrawImageScaledF(g, anImage.get(), thePosX, thePosY, g->mScaleX, g->mScaleY);
}
