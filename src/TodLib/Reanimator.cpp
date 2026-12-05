#include "TodLib/Reanimator.hpp"

#include <algorithm>
#include <cerrno>
#include <cfloat>
#include <cmath>
#include <cstddef>
#include <cstdlib>
#include <cstring>
#include <format>
#include <memory>
#include <span>
#include <string>
#include <vector>

#include <glm/matrix.hpp>

#include "Common/ConstEnums.hpp"
#include "LawnApp.hpp"
#include "SexyAppFramework/Color.hpp"
#include "SexyAppFramework/EnumUtils.hpp"
#include "SexyAppFramework/Font.hpp"
#include "SexyAppFramework/Image.hpp"
#include "SexyAppFramework/Rect.hpp"
#include "SexyAppFramework/SexyAppBase.hpp"
#include "StringCompare.hpp"
#include "TodLib/Attachment.hpp"
#include "TodLib/Definition.hpp"
#include "TodLib/EffectSystem.hpp"
#include "TodLib/FilterEffect.hpp"
#include "TodLib/ReanimAtlas.hpp"
#include "TodLib/TodCommon.hpp"
#include "TodLib/TodDebug.hpp"
#include "TodLib/TodStringFile.hpp"

using namespace Sexy;

std::vector<ReanimatorDefinition> gReanimatorDefArray;
std::span<ReanimationParams> gReanimationParamArray;

namespace {
constexpr auto HOUSE_REANIM_FLAGS = GetBit(static_cast<int>(ReanimFlags::REANIM_NO_ATLAS)) |
                                    GetBit(static_cast<int>(ReanimFlags::REANIM_LAZY_LOAD));
} // namespace

constinit Sexy::EnumArray<ReanimationParams, ReanimationType::NUM_REANIMS> gLawnReanimationArray = {
    {
        {
            {ReanimationType::REANIM_LOADBAR_SPROUT, "reanim/LoadBar_sprout.reanim", GetBit(static_cast<int>(ReanimFlags::REANIM_NO_ATLAS))},
            {ReanimationType::REANIM_LOADBAR_ZOMBIEHEAD, "reanim/LoadBar_Zombiehead.reanim", GetBit(static_cast<int>(ReanimFlags::REANIM_NO_ATLAS))},
            {ReanimationType::REANIM_SODROLL, "reanim/SodRoll.reanim", 0},
            {ReanimationType::REANIM_FINAL_WAVE, "reanim/FinalWave.reanim", GetBit(static_cast<int>(ReanimFlags::REANIM_NO_ATLAS))},
            {ReanimationType::REANIM_PEASHOOTER, "reanim/PeaShooterSingle.reanim", 0},
            {ReanimationType::REANIM_WALLNUT, "reanim/Wallnut.reanim", 0},
            {ReanimationType::REANIM_LILYPAD, "reanim/Lilypad.reanim", 0},
            {ReanimationType::REANIM_SUNFLOWER, "reanim/SunFlower.reanim", 0},
            {ReanimationType::REANIM_LAWNMOWER, "reanim/LawnMower.reanim", 0},
            {ReanimationType::REANIM_READYSETPLANT, "reanim/StartReadySetPlant.reanim", GetBit(static_cast<int>(ReanimFlags::REANIM_NO_ATLAS))},
            {ReanimationType::REANIM_CHERRYBOMB, "reanim/CherryBomb.reanim", 0},
            {ReanimationType::REANIM_SQUASH, "reanim/Squash.reanim", 0},
            {ReanimationType::REANIM_DOOMSHROOM, "reanim/DoomShroom.reanim", 0},
            {ReanimationType::REANIM_SNOWPEA, "reanim/SnowPea.reanim", 0},
            {ReanimationType::REANIM_REPEATER, "reanim/PeaShooter.reanim", 0},
            {ReanimationType::REANIM_SUNSHROOM, "reanim/SunShroom.reanim", 0},
            {ReanimationType::REANIM_TALLNUT, "reanim/Tallnut.reanim", 0},
            {ReanimationType::REANIM_FUMESHROOM, "reanim/Fumeshroom.reanim", 0},
            {ReanimationType::REANIM_PUFFSHROOM, "reanim/Puffshroom.reanim", 0},
            {ReanimationType::REANIM_HYPNOSHROOM, "reanim/Hypnoshroom.reanim", 0},
            {ReanimationType::REANIM_CHOMPER, "reanim/Chomper.reanim", 0},
            {ReanimationType::REANIM_ZOMBIE, "reanim/Zombie.reanim", 0},
            {ReanimationType::REANIM_SUN, "reanim/Sun.reanim", 0},
            {ReanimationType::REANIM_POTATOMINE, "reanim/PotatoMine.reanim", 0},
            {ReanimationType::REANIM_SPIKEWEED, "reanim/Caltrop.reanim", 0},
            {ReanimationType::REANIM_SPIKEROCK, "reanim/SpikeRock.reanim", 0},
            {ReanimationType::REANIM_THREEPEATER, "reanim/ThreePeater.reanim", 0},
            {ReanimationType::REANIM_MARIGOLD, "reanim/Marigold.reanim", 0},
            {ReanimationType::REANIM_ICESHROOM, "reanim/IceShroom.reanim", 0},
            {ReanimationType::REANIM_ZOMBIE_FOOTBALL, "reanim/Zombie_football.reanim", 0},
            {ReanimationType::REANIM_ZOMBIE_NEWSPAPER, "reanim/Zombie_paper.reanim", 0},
            {ReanimationType::REANIM_ZOMBIE_ZAMBONI, "reanim/Zombie_zamboni.reanim", 0},
            {ReanimationType::REANIM_SPLASH, "reanim/splash.reanim", 0},
            {ReanimationType::REANIM_JALAPENO, "reanim/Jalapeno.reanim", 0},
            {ReanimationType::REANIM_JALAPENO_FIRE, "reanim/fire.reanim", 0},
            {ReanimationType::REANIM_COIN_SILVER, "reanim/Coin_silver.reanim", 0},
            {ReanimationType::REANIM_ZOMBIE_CHARRED, "reanim/Zombie_charred.reanim", 0},
            {ReanimationType::REANIM_ZOMBIE_CHARRED_IMP, "reanim/Zombie_charred_imp.reanim", 0},
            {ReanimationType::REANIM_ZOMBIE_CHARRED_DIGGER, "reanim/Zombie_charred_digger.reanim", 0},
            {ReanimationType::REANIM_ZOMBIE_CHARRED_ZAMBONI, "reanim/Zombie_charred_zamboni.reanim", 0},
            {ReanimationType::REANIM_ZOMBIE_CHARRED_CATAPULT, "reanim/Zombie_charred_catapult.reanim", 0},
            {ReanimationType::REANIM_ZOMBIE_CHARRED_GARGANTUAR, "reanim/Zombie_charred_gargantuar.reanim", 0},
            {ReanimationType::REANIM_SCRAREYSHROOM, "reanim/ScaredyShroom.reanim", 0},
            {ReanimationType::REANIM_PUMPKIN, "reanim/Pumpkin.reanim", 0},
            {ReanimationType::REANIM_PLANTERN, "reanim/Plantern.reanim", 0},
            {ReanimationType::REANIM_TORCHWOOD, "reanim/Torchwood.reanim", 0},
            {ReanimationType::REANIM_SPLITPEA, "reanim/SplitPea.reanim", 0},
            {ReanimationType::REANIM_SEASHROOM, "reanim/SeaShroom.reanim", 0},
            {ReanimationType::REANIM_BLOVER, "reanim/Blover.reanim", 0},
            {ReanimationType::REANIM_FLOWER_POT, "reanim/Pot.reanim", 0},
            {ReanimationType::REANIM_CACTUS, "reanim/Cactus.reanim", 0},
            {ReanimationType::REANIM_DANCER, "reanim/Zombie_disco.reanim", 0},
            {ReanimationType::REANIM_TANGLEKELP, "reanim/Tanglekelp.reanim", 0},
            {ReanimationType::REANIM_STARFRUIT, "reanim/Starfruit.reanim", 0},
            {ReanimationType::REANIM_POLEVAULTER, "reanim/Zombie_polevaulter.reanim", 0},
            {ReanimationType::REANIM_BALLOON, "reanim/Zombie_balloon.reanim", 0},
            {ReanimationType::REANIM_GARGANTUAR, "reanim/Zombie_gargantuar.reanim", 0},
            {ReanimationType::REANIM_IMP, "reanim/Zombie_imp.reanim", 0},
            {ReanimationType::REANIM_DIGGER, "reanim/Zombie_digger.reanim", 0},
            {ReanimationType::REANIM_DIGGER_DIRT, "reanim/Digger_rising_dirt.reanim", 0},
            {ReanimationType::REANIM_ZOMBIE_DOLPHINRIDER, "reanim/Zombie_dolphinrider.reanim", 0},
            {ReanimationType::REANIM_POGO, "reanim/Zombie_pogo.reanim", 0},
            {ReanimationType::REANIM_BACKUP_DANCER, "reanim/Zombie_backup.reanim", 0},
            {ReanimationType::REANIM_BOBSLED, "reanim/Zombie_bobsled.reanim", 0},
            {ReanimationType::REANIM_JACKINTHEBOX, "reanim/Zombie_jackbox.reanim", 0},
            {ReanimationType::REANIM_SNORKEL, "reanim/Zombie_snorkle.reanim", 0},
            {ReanimationType::REANIM_BUNGEE, "reanim/Zombie_bungi.reanim", 0},
            {ReanimationType::REANIM_CATAPULT, "reanim/Zombie_catapult.reanim", 0},
            {ReanimationType::REANIM_LADDER, "reanim/Zombie_ladder.reanim", 0},
            {ReanimationType::REANIM_PUFF, "reanim/Puff.reanim", 0},
            {ReanimationType::REANIM_SLEEPING, "reanim/Z.reanim", 0},
            {ReanimationType::REANIM_GRAVE_BUSTER, "reanim/Gravebuster.reanim", 0},
            {ReanimationType::REANIM_ZOMBIES_WON, "reanim/ZombiesWon.reanim", GetBit(static_cast<int>(ReanimFlags::REANIM_NO_ATLAS))},
            {ReanimationType::REANIM_MAGNETSHROOM, "reanim/Magnetshroom.reanim", 0},
            {ReanimationType::REANIM_BOSS, "reanim/Zombie_boss.reanim", 0},
            {ReanimationType::REANIM_CABBAGEPULT, "reanim/Cabbagepult.reanim", 0},
            {ReanimationType::REANIM_KERNELPULT, "reanim/Cornpult.reanim", 0},
            {ReanimationType::REANIM_MELONPULT, "reanim/Melonpult.reanim", 0},
            {ReanimationType::REANIM_COFFEEBEAN, "reanim/Coffeebean.reanim", GetBit(static_cast<int>(ReanimFlags::REANIM_NO_ATLAS))},
            {ReanimationType::REANIM_UMBRELLALEAF, "reanim/Umbrellaleaf.reanim", 0},
            {ReanimationType::REANIM_GATLINGPEA, "reanim/GatlingPea.reanim", 0},
            {ReanimationType::REANIM_CATTAIL, "reanim/Cattail.reanim", 0},
            {ReanimationType::REANIM_GLOOMSHROOM, "reanim/GloomShroom.reanim", 0},
            {ReanimationType::REANIM_BOSS_ICEBALL, "reanim/Zombie_boss_iceball.reanim", GetBit(static_cast<int>(ReanimFlags::REANIM_NO_ATLAS))},
            {ReanimationType::REANIM_BOSS_FIREBALL, "reanim/Zombie_boss_fireball.reanim", GetBit(static_cast<int>(ReanimFlags::REANIM_NO_ATLAS))},
            {ReanimationType::REANIM_COBCANNON, "reanim/CobCannon.reanim", 0},
            {ReanimationType::REANIM_GARLIC, "reanim/Garlic.reanim", 0},
            {ReanimationType::REANIM_GOLD_MAGNET, "reanim/GoldMagnet.reanim", 0},
            {ReanimationType::REANIM_WINTER_MELON, "reanim/WinterMelon.reanim", 0},
            {ReanimationType::REANIM_TWIN_SUNFLOWER, "reanim/TwinSunflower.reanim", 0},
            {ReanimationType::REANIM_POOL_CLEANER, "reanim/PoolCleaner.reanim", 0},
            {ReanimationType::REANIM_ROOF_CLEANER, "reanim/RoofCleaner.reanim", 0},
            {ReanimationType::REANIM_FIRE_PEA, "reanim/FirePea.reanim", 0},
            {ReanimationType::REANIM_IMITATER, "reanim/Imitater.reanim", 0},
            {ReanimationType::REANIM_YETI, "reanim/Zombie_yeti.reanim", 0},
            {ReanimationType::REANIM_BOSS_DRIVER, "reanim/Zombie_Boss_driver.reanim", 0},
            {ReanimationType::REANIM_LAWN_MOWERED_ZOMBIE, "reanim/LawnMoweredZombie.reanim", 0},
            {ReanimationType::REANIM_CRAZY_DAVE, "reanim/CrazyDave.reanim", GetBit(static_cast<int>(ReanimFlags::REANIM_NO_ATLAS))},
            {ReanimationType::REANIM_TEXT_FADE_ON, "reanim/TextFadeOn.reanim", 0},
            {ReanimationType::REANIM_HAMMER, "reanim/Hammer.reanim", 0},
            {ReanimationType::REANIM_SLOT_MACHINE_HANDLE, "reanim/SlotMachine.reanim", 0},
            {ReanimationType::REANIM_CREDITS_FOOTBALL, "reanim/Credits_Football.reanim", GetBit(static_cast<int>(ReanimFlags::REANIM_NO_ATLAS))},
            {ReanimationType::REANIM_CREDITS_JACKBOX, "reanim/Credits_Jackbox.reanim", GetBit(static_cast<int>(ReanimFlags::REANIM_NO_ATLAS))},
            {ReanimationType::REANIM_SELECTOR_SCREEN, "reanim/SelectorScreen.reanim", GetBit(static_cast<int>(ReanimFlags::REANIM_NO_ATLAS))},
            {ReanimationType::REANIM_PORTAL_CIRCLE, "reanim/Portal_Circle.reanim", 0},
            {ReanimationType::REANIM_PORTAL_SQUARE, "reanim/Portal_Square.reanim", 0},
            {ReanimationType::REANIM_ZENGARDEN_SPROUT, "reanim/ZenGarden_sprout.reanim", 0},
            {ReanimationType::REANIM_ZENGARDEN_WATERINGCAN, "reanim/ZenGarden_wateringcan.reanim", GetBit(static_cast<int>(ReanimFlags::REANIM_NO_ATLAS))},
            {ReanimationType::REANIM_ZENGARDEN_FERTILIZER, "reanim/ZenGarden_fertilizer.reanim", GetBit(static_cast<int>(ReanimFlags::REANIM_NO_ATLAS))},
            {ReanimationType::REANIM_ZENGARDEN_BUGSPRAY, "reanim/ZenGarden_bugspray.reanim", GetBit(static_cast<int>(ReanimFlags::REANIM_NO_ATLAS))},
            {ReanimationType::REANIM_ZENGARDEN_PHONOGRAPH, "reanim/ZenGarden_phonograph.reanim", GetBit(static_cast<int>(ReanimFlags::REANIM_NO_ATLAS))},
            {ReanimationType::REANIM_DIAMOND, "reanim/Diamond.reanim", 0},
            {ReanimationType::REANIM_ZOMBIE_HAND, "reanim/Zombie_hand.reanim", GetBit(static_cast<int>(ReanimFlags::REANIM_NO_ATLAS))},
            {ReanimationType::REANIM_STINKY, "reanim/Stinky.reanim", 0},
            {ReanimationType::REANIM_RAKE, "reanim/Rake.reanim", 0},
            {ReanimationType::REANIM_RAIN_CIRCLE, "reanim/Rain_circle.reanim", 0},
            {ReanimationType::REANIM_RAIN_SPLASH, "reanim/Rain_splash.reanim", 0},
            {ReanimationType::REANIM_ZOMBIE_SURPRISE, "reanim/Zombie_surprise.reanim", 0},
            {ReanimationType::REANIM_COIN_GOLD, "reanim/Coin_gold.reanim", 0},
            {ReanimationType::REANIM_TREEOFWISDOM, "reanim/TreeOfWisdom.reanim", GetBit(static_cast<int>(ReanimFlags::REANIM_NO_ATLAS))},
            {ReanimationType::REANIM_TREEOFWISDOM_CLOUDS, "reanim/TreeOfWisdomClouds.reanim", GetBit(static_cast<int>(ReanimFlags::REANIM_NO_ATLAS))},
            {ReanimationType::REANIM_TREEOFWISDOM_TREEFOOD, "reanim/TreeFood.reanim", GetBit(static_cast<int>(ReanimFlags::REANIM_NO_ATLAS))},
            {ReanimationType::REANIM_CREDITS_MAIN, "reanim/Credits_Main.reanim", GetBit(static_cast<int>(ReanimFlags::REANIM_NO_ATLAS))},
            {ReanimationType::REANIM_CREDITS_MAIN2, "reanim/Credits_Main2.reanim", GetBit(static_cast<int>(ReanimFlags::REANIM_NO_ATLAS))},
            {ReanimationType::REANIM_CREDITS_MAIN3, "reanim/Credits_Main3.reanim", GetBit(static_cast<int>(ReanimFlags::REANIM_NO_ATLAS))},
            {ReanimationType::REANIM_ZOMBIE_CREDITS_DANCE, "reanim/Zombie_credits_dance.reanim", 0},
            {ReanimationType::REANIM_CREDITS_STAGE, "reanim/Credits_stage.reanim", GetBit(static_cast<int>(ReanimFlags::REANIM_NO_ATLAS))},
            {ReanimationType::REANIM_CREDITS_BIGBRAIN, "reanim/Credits_BigBrain.reanim", GetBit(static_cast<int>(ReanimFlags::REANIM_NO_ATLAS))},
            {ReanimationType::REANIM_CREDITS_FLOWER_PETALS, "reanim/Credits_Flower_petals.reanim", GetBit(static_cast<int>(ReanimFlags::REANIM_NO_ATLAS))},
            {ReanimationType::REANIM_CREDITS_INFANTRY, "reanim/Credits_Infantry.reanim", GetBit(static_cast<int>(ReanimFlags::REANIM_NO_ATLAS))},
            {ReanimationType::REANIM_CREDITS_THROAT, "reanim/Credits_Throat.reanim", GetBit(static_cast<int>(ReanimFlags::REANIM_NO_ATLAS))},
            {ReanimationType::REANIM_CREDITS_CRAZYDAVE, "reanim/Credits_CrazyDave.reanim", GetBit(static_cast<int>(ReanimFlags::REANIM_NO_ATLAS))},
            {ReanimationType::REANIM_CREDITS_BOSSDANCE, "reanim/Credits_Bossdance.reanim", GetBit(static_cast<int>(ReanimFlags::REANIM_NO_ATLAS))},
            {ReanimationType::REANIM_ZOMBIE_CREDITS_SCREEN_DOOR, "reanim/Zombie_Credits_Screendoor.reanim", GetBit(static_cast<int>(ReanimFlags::REANIM_NO_ATLAS))},
            {ReanimationType::REANIM_ZOMBIE_CREDITS_CONEHEAD, "reanim/Zombie_Credits_Conehead.reanim", GetBit(static_cast<int>(ReanimFlags::REANIM_NO_ATLAS))},
            {ReanimationType::REANIM_CREDITS_ZOMBIEARMY1, "reanim/Credits_ZombieArmy1.reanim", GetBit(static_cast<int>(ReanimFlags::REANIM_NO_ATLAS))},
            {ReanimationType::REANIM_CREDITS_ZOMBIEARMY2, "reanim/Credits_ZombieArmy2.reanim", GetBit(static_cast<int>(ReanimFlags::REANIM_NO_ATLAS))},
            {ReanimationType::REANIM_CREDITS_TOMBSTONES, "reanim/Credits_Tombstones.reanim", GetBit(static_cast<int>(ReanimFlags::REANIM_NO_ATLAS))},
            {ReanimationType::REANIM_CREDITS_SOLARPOWER, "reanim/Credits_SolarPower.reanim", GetBit(static_cast<int>(ReanimFlags::REANIM_NO_ATLAS))},
            {ReanimationType::REANIM_CREDITS_ANYHOUR, "reanim/Credits_Anyhour.reanim", GetBit(static_cast<int>(ReanimFlags::REANIM_NO_ATLAS))},
            {ReanimationType::REANIM_CREDITS_WEARETHEUNDEAD, "reanim/Credits_WeAreTheUndead.reanim", GetBit(static_cast<int>(ReanimFlags::REANIM_NO_ATLAS))},
            {ReanimationType::REANIM_CREDITS_DISCOLIGHTS, "reanim/Credits_DiscoLights.reanim", GetBit(static_cast<int>(ReanimFlags::REANIM_NO_ATLAS))},
            {ReanimationType::REANIM_FLAG, "reanim/Zombie_FlagPole.reanim", 0},
            {ReanimationType::REANIM_ZOMBATAR_HEAD, "reanim/zombatar_zombie_head.reanim", GetBit(static_cast<int>(ReanimFlags::REANIM_NO_ATLAS))},
            {ReanimationType::REANIM_LEADERBOARDS_HOUSE, "reanim/house.reanim", HOUSE_REANIM_FLAGS},
            {ReanimationType::REANIM_LEADERBOARDS_HOUSE_SCENE, "reanim/house_scene.reanim", HOUSE_REANIM_FLAGS},
            {ReanimationType::REANIM_LEADERBOARDS_HOUSE_BG_TREES, "reanim/house_bg_trees.reanim", HOUSE_REANIM_FLAGS},
            {ReanimationType::REANIM_LEADERBOARDS_HOUSE_BG_HOUSES, "reanim/house_bg_houses.reanim", HOUSE_REANIM_FLAGS},
            {ReanimationType::REANIM_LEADERBOARDS_HOUSE_CLOUDS, "reanim/house_clouds.reanim", HOUSE_REANIM_FLAGS},
        },
    },
};

namespace {
void ReanimationFillInMissingData(float &thePrev, float &theValue) {
  if (theValue == DEFAULT_FIELD_PLACEHOLDER) {
    theValue = thePrev;
  } else {
    thePrev = theValue;
  }
}

template <typename T>
void ReanimationFillInMissingData(T *&thePrev, T *&theValue) {
  if (theValue == nullptr) {
    theValue = thePrev;
  } else {
    thePrev = theValue;
  }
}

// Guarantees at least one track and the same (non-zero) transform count on every track, since playback indexes all
// tracks with frame numbers derived from the first one. Padded transforms repeat the last one, or stay hidden on
// tracks that had no transforms at all.
void ReanimationNormalizeTracks(ReanimatorDefinition *theDefinition) {
  if (theDefinition->mTrackCount <= 0 || theDefinition->mTracks == nullptr) {
    if (theDefinition->mTracks != nullptr) {
      void *aTracks = theDefinition->mTracks;
      DefinitionFree(aTracks);
    }
    theDefinition->mTracks = static_cast<ReanimatorTrack *>(DefinitionAlloc(sizeof(ReanimatorTrack)));
    ReanimatorTrackConstructor(theDefinition->mTracks);
    theDefinition->mTrackCount = 1;
  }

  int aFrameCount = 1;
  for (int aTrackIndex = 0; aTrackIndex < theDefinition->mTrackCount; aTrackIndex++) {
    aFrameCount = std::max(aFrameCount, theDefinition->mTracks[aTrackIndex].mTransformCount);
  }

  for (int aTrackIndex = 0; aTrackIndex < theDefinition->mTrackCount; aTrackIndex++) {
    ReanimatorTrack *aTrack = &theDefinition->mTracks[aTrackIndex];
    if (aTrack->mName == nullptr) {
      aTrack->mName = "";
    }
    if (aTrack->mTransformCount == aFrameCount && aTrack->mTransforms != nullptr) {
      continue;
    }

    const int anOldCount = aTrack->mTransforms != nullptr ? std::max(aTrack->mTransformCount, 0) : 0;
    auto *aTransforms =
        static_cast<ReanimatorTransform *>(DefinitionAlloc(static_cast<size_t>(aFrameCount) * sizeof(ReanimatorTransform)));
    if (anOldCount > 0) {
      memcpy(static_cast<void *>(aTransforms), aTrack->mTransforms, static_cast<size_t>(anOldCount) * sizeof(ReanimatorTransform));
    }
    for (int i = anOldCount; i < aFrameCount; i++) {
      ReanimatorTransformConstructor(&aTransforms[i]);
      if (anOldCount == 0) {
        aTransforms[i].mFrame = -1.0f;
      }
    }

    if (aTrack->mTransforms != nullptr) {
      void *anOldTransforms = aTrack->mTransforms;
      DefinitionFree(anOldTransforms);
    }
    aTrack->mTransforms = aTransforms;
    aTrack->mTransformCount = aFrameCount;
  }
}

} // namespace

bool ReanimationLoadDefinition(const std::string &theFileName, ReanimatorDefinition *theDefinition) {
  if (!DefinitionLoadXML(theFileName, &REANIMATOR_DEF_MAP, theDefinition)) {
    return false;
  }

  ReanimationNormalizeTracks(theDefinition);

  for (int aTrackIndex = 0; aTrackIndex < theDefinition->mTrackCount; aTrackIndex++) {
    ReanimatorTrack const *aTrack = &theDefinition->mTracks[aTrackIndex];
    float aPrevTransX = 0.0f;
    float aPrevTransY = 0.0f;
    float aPrevSkewX = 0.0f;
    float aPrevSkewY = 0.0f;
    float aPrevScaleX = 1.0f;
    float aPrevScaleY = 1.0f;
    float aPrevFrame = 0.0f;
    float aPrevAlpha = 1.0f;
    Image *aPrevImage = nullptr;
    Font *aPrevFont = nullptr;
    const char *aPrevText = "";

    for (int i = 0; i < aTrack->mTransformCount; i++) {
      ReanimatorTransform &aTransform = aTrack->mTransforms[i];
      ReanimationFillInMissingData(aPrevTransX, aTransform.mTransX);
      ReanimationFillInMissingData(aPrevTransY, aTransform.mTransY);
      ReanimationFillInMissingData(aPrevSkewX, aTransform.mSkewX);
      ReanimationFillInMissingData(aPrevSkewY, aTransform.mSkewY);
      ReanimationFillInMissingData(aPrevScaleX, aTransform.mScaleX);
      ReanimationFillInMissingData(aPrevScaleY, aTransform.mScaleY);
      ReanimationFillInMissingData(aPrevFrame, aTransform.mFrame);
      ReanimationFillInMissingData(aPrevAlpha, aTransform.mAlpha);
      ReanimationFillInMissingData(aPrevImage, aTransform.mImage);
      ReanimationFillInMissingData(aPrevFont, aTransform.mFont);
      if (*aTransform.mText == '\0') {
        aTransform.mText = aPrevText;
      } else {
        aPrevText = aTransform.mText;
      }
    }
  }
  return true;
}

namespace {
// Definitions are loaded as plain memory, so they only point at their atlas.
std::vector<std::unique_ptr<ReanimAtlas>> gReanimAtlases;
} // namespace

void ReanimationFreeDefinition(ReanimatorDefinition *theDefinition) {
  std::erase_if(gReanimAtlases, [&](const auto &theAtlas) { return theAtlas.get() == theDefinition->mReanimAtlas; });
  theDefinition->mReanimAtlas = nullptr;

  for (int aTrackIndex = 0; aTrackIndex < theDefinition->mTrackCount; aTrackIndex++) {
    ReanimatorTrack const *aTrack = &theDefinition->mTracks[aTrackIndex];
    const char *aPrevText = nullptr;
    for (int i = 0; i < aTrack->mTransformCount; i++) {
      ReanimatorTransform &aTransform = aTrack->mTransforms[i];
      if (*aTransform.mText != '\0' && aTransform.mText == aPrevText) {
        aTransform.mText = "";
      } else {
        aPrevText = aTransform.mText;
      }
    }
  }

  DefinitionFreeMap(&REANIMATOR_DEF_MAP, theDefinition);
}

Reanimation::Reanimation() = default;

Reanimation::~Reanimation() {
  ReanimationDie();
}

void Reanimation::ReanimationInitializeType(float theX, float theY, ReanimationType theReanimType) {
  TOD_ASSERT(static_cast<int>(theReanimType) >= 0 && static_cast<int>(theReanimType) < static_cast<int>(gReanimatorDefArray.size()));
  ReanimatorEnsureDefinitionLoaded(theReanimType, false);
  mReanimationType = theReanimType;
  ReanimationInitialize(theX, theY, &gReanimatorDefArray[static_cast<int>(theReanimType)]);
}

void ReanimationCreateAtlas(ReanimatorDefinition *theDefinition, ReanimationType theReanimationType) {
  ReanimationParams &aParam = gReanimationParamArray[static_cast<int>(theReanimationType)];
  if (theDefinition->mReanimAtlas != nullptr || TestBit(aParam.mReanimParamFlags, ReanimFlags::REANIM_NO_ATLAS)) {
    return;
  }

  TodHesitationBracket aAtlasCreation("Reanimation Atlas Creation {} at {}", aParam.mReanimFileName, gGetCurrentLevelName());
  aAtlasCreation.mTraceDuration = 20;
  ReanimAtlas *aAtlas = gReanimAtlases.emplace_back(std::make_unique<ReanimAtlas>()).get();
  theDefinition->mReanimAtlas = aAtlas;
  aAtlas->ReanimAtlasCreate(theDefinition);
}

void ReanimationPreload(ReanimationType theReanimationType) {
  TOD_ASSERT(static_cast<int>(theReanimationType) >= 0 && static_cast<int>(theReanimationType) < static_cast<int>(gReanimatorDefArray.size()));

  ReanimatorDefinition *aReanimDef = &gReanimatorDefArray[static_cast<int>(theReanimationType)];
  ReanimationCreateAtlas(aReanimDef, theReanimationType);
  if (aReanimDef->mReanimAtlas) {
    TodSandImageIfNeeded(aReanimDef->mReanimAtlas->mImage.get());
  }
}

void Reanimation::ReanimationInitialize(float theX, float theY, ReanimatorDefinition *theDefinition) {
  TOD_ASSERT(mTrackInstances.empty());
  ReanimationCreateAtlas(theDefinition, mReanimationType);
  SetPosition(theX, theY);
  SetDefinition(theDefinition);
  mAnimRate = theDefinition->mFPS;
  TOD_ASSERT(mDefinition != nullptr);
  if (theDefinition->mTrackCount != 0) {
    mFrameCount = mDefinition->mTracks[0].mTransformCount;
    mTrackInstances = std::vector<ReanimatorTrackInstance>(mDefinition->mTrackCount);
  } else {
    mFrameCount = 0;
  }
}

void Reanimation::SetDefinition(ReanimatorDefinition *theDefinition) {
  mDefinition = theDefinition;
  mGroundTrackIndex = -1;
  for (int aTrackIndex = 0; theDefinition != nullptr && aTrackIndex < theDefinition->mTrackCount; aTrackIndex++) {
    if (CompareNoCase(theDefinition->mTracks[aTrackIndex].mName, "_ground") == 0) {
      mGroundTrackIndex = aTrackIndex;
      break;
    }
  }
}

void Reanimation::Update() {
  if (mFrameCount == 0 || mDead) {
    return;
  }

  TOD_ASSERT(std::isfinite(mAnimRate));
  mLastFrameTime = mAnimTime;
  mAnimTime += SECONDS_PER_UPDATE * mAnimRate / mFrameCount;

  if (mAnimRate > 0) {
    switch (mLoopType) {
    case ReanimLoopType::REANIM_LOOP:
    case ReanimLoopType::REANIM_LOOP_FULL_LAST_FRAME:
      while (mAnimTime >= 1.0f) {
        mLoopCount++;
        mAnimTime -= 1.0f;
      }
      break;
    case ReanimLoopType::REANIM_PLAY_ONCE:
    case ReanimLoopType::REANIM_PLAY_ONCE_FULL_LAST_FRAME:
      if (mAnimTime >= 1.0f) {
        mLoopCount = 1;
        mAnimTime = 1.0f;
        mDead = true;
      }
      break;
    case ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD:
    case ReanimLoopType::REANIM_PLAY_ONCE_FULL_LAST_FRAME_AND_HOLD:
      if (mAnimTime >= 1.0f) {
        mLoopCount = 1;
        mAnimTime = 1.0f;
      }
      break;
    default:
      TOD_ASSERT(false);
      break;
    }
  } else {
    switch (mLoopType) {
    case ReanimLoopType::REANIM_LOOP:
    case ReanimLoopType::REANIM_LOOP_FULL_LAST_FRAME:
      while (mAnimTime < 0.0f) {
        mLoopCount++;
        mAnimTime += 1.0f;
      }
      break;
    case ReanimLoopType::REANIM_PLAY_ONCE:
    case ReanimLoopType::REANIM_PLAY_ONCE_FULL_LAST_FRAME:
      if (mAnimTime < 0.0f) {
        mLoopCount = 1;
        mAnimTime = 0.0f;
        mDead = true;
      }
      break;
    case ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD:
    case ReanimLoopType::REANIM_PLAY_ONCE_FULL_LAST_FRAME_AND_HOLD:
      if (mAnimTime < 0.0f) {
        mLoopCount = 1;
        mAnimTime = 0.0f;
      }
      break;
    default:
      TOD_ASSERT(false);
      break;
    }
  }

  for (int aTrackIndex = 0; aTrackIndex < mDefinition->mTrackCount; aTrackIndex++) {
    ReanimatorTrackInstance *aTrack = &mTrackInstances[aTrackIndex];
    if (aTrack->mBlendCounter > 0) {
      aTrack->mBlendCounter--;
    }

    if (aTrack->mShakeOverride != 0.0f) {
      aTrack->mShakeX = RandRangeFloat(-aTrack->mShakeOverride, aTrack->mShakeOverride);
      aTrack->mShakeY = RandRangeFloat(-aTrack->mShakeOverride, aTrack->mShakeOverride);
    }

    const char *aTrackName = mDefinition->mTracks[aTrackIndex].mName;
    if ((aTrackName[0] == 'a' || aTrackName[0] == 'A') && (aTrackName[1] == 't' || aTrackName[1] == 'T') &&
        CompareNoCase(aTrackName, "attacher__", 10) == 0) { // IsAttacher
      UpdateAttacherTrack(aTrackIndex);
    }

    if (aTrack->mAttachmentID != AttachmentID::ATTACHMENTID_NULL) {
      glm::mat3 aOverlayMatrix;
      GetAttachmentOverlayMatrix(aTrackIndex, aOverlayMatrix);
      AttachmentUpdateAndSetMatrix(aTrack->mAttachmentID, aOverlayMatrix);
    }
  }
}

void BlendTransform(ReanimatorTransform *theResult,
                    const ReanimatorTransform &theTransform1,
                    const ReanimatorTransform &theTransform2,
                    float theBlendFactor) {
  theResult->mTransX = FloatLerp(theTransform1.mTransX, theTransform2.mTransX, theBlendFactor);
  theResult->mTransY = FloatLerp(theTransform1.mTransY, theTransform2.mTransY, theBlendFactor);
  theResult->mScaleX = FloatLerp(theTransform1.mScaleX, theTransform2.mScaleX, theBlendFactor);
  theResult->mScaleY = FloatLerp(theTransform1.mScaleY, theTransform2.mScaleY, theBlendFactor);
  theResult->mAlpha = FloatLerp(theTransform1.mAlpha, theTransform2.mAlpha, theBlendFactor);

  float aSkewX2 = theTransform2.mSkewX;
  float aSkewY2 = theTransform2.mSkewY;

  while (aSkewX2 > theTransform1.mSkewX + 180.0f) {
    aSkewX2 = theTransform1.mSkewX; // （aSkewX2 -= 360.0f）
  }
  while (aSkewX2 < theTransform1.mSkewX - 180.0f) {
    aSkewX2 = theTransform1.mSkewX; // （aSkewX2 += 360.0f）
  }
  while (aSkewY2 > theTransform1.mSkewY + 180.0f) {
    aSkewY2 = theTransform1.mSkewY; // （aSkewY2 -= 360.0f）
  }
  while (aSkewY2 < theTransform1.mSkewY - 180.0f) {
    aSkewY2 = theTransform1.mSkewY; // （aSkewY2 += 360.0f）
  }

  theResult->mSkewX = FloatLerp(theTransform1.mSkewX, aSkewX2, theBlendFactor);
  theResult->mSkewY = FloatLerp(theTransform1.mSkewY, aSkewY2, theBlendFactor);
  theResult->mFrame = theTransform1.mFrame;
  theResult->mFont = theTransform1.mFont;
  theResult->mText = theTransform1.mText;
  theResult->mImage = theTransform1.mImage;
}

void Reanimation::GetCurrentTransform(int theTrackIndex, ReanimatorTransform *theTransformCurrent) {
  if (mDefinition == nullptr || mTrackInstances.empty() ||
      theTrackIndex < 0 || theTrackIndex >= mDefinition->mTrackCount || theTransformCurrent == nullptr) {
    return;
  }
  ReanimatorFrameTime aFrameTime;
  GetFrameTime(&aFrameTime);
  GetTransformAtTime(theTrackIndex, theTransformCurrent, &aFrameTime);

  ReanimatorTrackInstance const *aTrack = &mTrackInstances[theTrackIndex];
  if (FloatRoundToInt(theTransformCurrent->mFrame) >= 0 && aTrack->mBlendCounter > 0 && aTrack->mBlendTime > 0) {
    float const aBlendFactor = aTrack->mBlendCounter / static_cast<float>(aTrack->mBlendTime);
    BlendTransform(theTransformCurrent,
                   *theTransformCurrent,
                   aTrack->mBlendTransform,
                   aBlendFactor);
  }
}

void Reanimation::GetTransformAtTime(int theTrackIndex,
                                     ReanimatorTransform *theTransform,
                                     ReanimatorFrameTime *theFrameTime) const {
  TOD_ASSERT(mDefinition != nullptr && theTrackIndex >= 0 && theTrackIndex < mDefinition->mTrackCount);
  if (mDefinition == nullptr || mTrackInstances.empty() || mDefinition->mTracks == nullptr ||
      theTrackIndex < 0 || theTrackIndex >= mDefinition->mTrackCount || theTransform == nullptr || theFrameTime == nullptr) {
    return;
  }
  ReanimatorTrack const *aTrack = &mDefinition->mTracks[theTrackIndex];
  if (aTrack->mTransformCount <= 0 || aTrack->mTransforms == nullptr) {
    return;
  }
  TOD_ASSERT(aTrack->mTransformCount == mDefinition->mTracks[0].mTransformCount);
  const int aBeforeIdx = ClampInt(theFrameTime->mAnimFrameBeforeInt, 0, aTrack->mTransformCount - 1);
  const int aAfterIdx = ClampInt(theFrameTime->mAnimFrameAfterInt, 0, aTrack->mTransformCount - 1);
  ReanimatorTransform const &aTransBefore = aTrack->mTransforms[aBeforeIdx];
  ReanimatorTransform const &aTransAfter = aTrack->mTransforms[aAfterIdx];

  theTransform->mTransX = FloatLerp(aTransBefore.mTransX, aTransAfter.mTransX, theFrameTime->mFraction);
  theTransform->mTransY = FloatLerp(aTransBefore.mTransY, aTransAfter.mTransY, theFrameTime->mFraction);
  theTransform->mSkewX = FloatLerp(aTransBefore.mSkewX, aTransAfter.mSkewX, theFrameTime->mFraction);
  theTransform->mSkewY = FloatLerp(aTransBefore.mSkewY, aTransAfter.mSkewY, theFrameTime->mFraction);
  theTransform->mScaleX = FloatLerp(aTransBefore.mScaleX, aTransAfter.mScaleX, theFrameTime->mFraction);
  theTransform->mScaleY = FloatLerp(aTransBefore.mScaleY, aTransAfter.mScaleY, theFrameTime->mFraction);
  theTransform->mAlpha = FloatLerp(aTransBefore.mAlpha, aTransAfter.mAlpha, theFrameTime->mFraction);
  theTransform->mImage = aTransBefore.mImage;
  theTransform->mFont = aTransBefore.mFont;
  theTransform->mText = aTransBefore.mText;

  if (aTransBefore.mFrame != -1.0f && aTransAfter.mFrame == -1.0f && theFrameTime->mFraction > 0.0f &&
      mTrackInstances[theTrackIndex].mTruncateDisappearingFrames) {
    theTransform->mFrame = -1.0f;
  } else {
    theTransform->mFrame = aTransBefore.mFrame;
  }
}

glm::mat3 Reanimation::MatrixFromTransform(const ReanimatorTransform &theTransform) {
  if (theTransform.mSkewX == 0.0f && theTransform.mSkewY == 0.0f) {
    return TodScaleTransformMatrix(theTransform.mTransX, theTransform.mTransY, theTransform.mScaleX, theTransform.mScaleY);
  }

  const float aSkewX = -DegreesToRadians(theTransform.mSkewX);
  if (theTransform.mSkewX == theTransform.mSkewY) {
    return TodScaleRotateTransformMatrix(theTransform.mTransX, theTransform.mTransY, aSkewX,
                                         theTransform.mScaleX, theTransform.mScaleY);
  }

  const float aSkewY = -DegreesToRadians(theTransform.mSkewY);
  return {{std::cos(aSkewX) * theTransform.mScaleX, -std::sin(aSkewX) * theTransform.mScaleX, 0.0f},
          {std::sin(aSkewY) * theTransform.mScaleY, std::cos(aSkewY) * theTransform.mScaleY, 0.0f},
          {theTransform.mTransX, theTransform.mTransY, 1.0f}};
}

namespace {

// Returns theOverlay * (the matrix of theTransform * a translation by (theX, theY)), then moved by theShift. The
// products are written out because general 3x3 products are slow in debug builds, with the same operations in the
// same order, so the result is exactly the same.
glm::mat3 TrackMatrix(const glm::mat3 &theOverlay,
                      const ReanimatorTransform &theTransform,
                      float theX,
                      float theY,
                      float theShiftX,
                      float theShiftY) {
  // The columns of the transform: (a, b) and (c, d)
  float a = theTransform.mScaleX;
  float b = 0.0f;
  float c = 0.0f;
  float d = theTransform.mScaleY;
  if (theTransform.mSkewX != 0.0f || theTransform.mSkewY != 0.0f) {
    const float aSkewX = -DegreesToRadians(theTransform.mSkewX);
    if (theTransform.mSkewX == theTransform.mSkewY) {
      const float aCos = std::cos(aSkewX);
      const float aSin = std::sin(aSkewX);
      a = aCos * theTransform.mScaleX;
      b = -aSin * theTransform.mScaleX;
      c = aSin * theTransform.mScaleY;
      d = aCos * theTransform.mScaleY;
    } else {
      const float aSkewY = -DegreesToRadians(theTransform.mSkewY);
      a = std::cos(aSkewX) * theTransform.mScaleX;
      b = -std::sin(aSkewX) * theTransform.mScaleX;
      c = std::sin(aSkewY) * theTransform.mScaleY;
      d = std::cos(aSkewY) * theTransform.mScaleY;
    }
  }
  const float tx = a * theX + c * theY + theTransform.mTransX;
  const float ty = b * theX + d * theY + theTransform.mTransY;

  const float o00 = theOverlay[0][0];
  const float o01 = theOverlay[0][1];
  const float o10 = theOverlay[1][0];
  const float o11 = theOverlay[1][1];
  const float o20 = theOverlay[2][0];
  const float o21 = theOverlay[2][1];
  return {{o00 * a + o10 * b, o01 * a + o11 * b, 0.0f},
          {o00 * c + o10 * d, o01 * c + o11 * d, 0.0f},
          {o00 * tx + o10 * ty + o20 + theShiftX, o01 * tx + o11 * ty + o21 + theShiftY, 1.0f}};
}

} // namespace

void Reanimation::ReanimBltMatrix(Graphics *g,
                                  Image *theImage,
                                  glm::mat3 &theTransform,
                                  const Rect &theClipRect,
                                  const Color &theColor,
                                  int theDrawMode,
                                  const Rect &theSrcRect) {
  TodBltMatrix(g, theImage, theTransform, theClipRect, theColor, theDrawMode, theSrcRect);
}

bool Reanimation::DrawTrack(Graphics *g, int theTrackIndex) {
  ReanimatorFrameTime aFrameTime;
  GetFrameTime(&aFrameTime);
  Image *aAtlasImage = nullptr;
  Image *aAtlasWhiteImage = nullptr;
  if (mDefinition->mReanimAtlas != nullptr) {
    aAtlasImage = mDefinition->mReanimAtlas->mImage.get();
    if (mFilterEffect != FilterEffect::FILTER_EFFECT_NONE && aAtlasImage != nullptr) {
      aAtlasImage = FilterEffectGetImage(aAtlasImage, mFilterEffect);
    }
    if (mEnableExtraOverlayDraw && aAtlasImage != nullptr) {
      aAtlasWhiteImage = FilterEffectGetImage(aAtlasImage, FilterEffect::FILTER_EFFECT_WHITE);
    }
  }
  return DrawTrackWithFrameTime(g, theTrackIndex, &aFrameTime, aAtlasImage, aAtlasWhiteImage);
}

bool Reanimation::DrawTrackWithFrameTime(Graphics *g,
                                         int theTrackIndex,
                                         ReanimatorFrameTime *theFrameTime,
                                         Image *theAtlasImage,
                                         Image *theAtlasWhiteImage) {
  if (mDefinition == nullptr || mTrackInstances.empty() ||
      theTrackIndex < 0 || theTrackIndex >= mDefinition->mTrackCount) {
    return false;
  }
  ReanimatorTransform aTransform;
  ReanimatorTrackInstance const *aTrackInstance = &mTrackInstances[theTrackIndex];
  GetTransformAtTime(theTrackIndex, &aTransform, theFrameTime);
  int const aImageFrame = FloatRoundToInt(aTransform.mFrame);
  if (aImageFrame < 0) {
    return false;
  }

  if (aTrackInstance->mBlendCounter > 0) {
    float const aBlendFactor = aTrackInstance->mBlendCounter / static_cast<float>(aTrackInstance->mBlendTime);
    BlendTransform(&aTransform, aTransform, aTrackInstance->mBlendTransform, aBlendFactor);
  }

  TrackDraw aDraw;
  aDraw.mColor = aTrackInstance->mTrackColor;
  if (!aTrackInstance->mIgnoreColorOverride) {
    aDraw.mColor = ColorsMultiply(aDraw.mColor, mColorOverride);
  }
  if (g->GetColorizeImages()) {
    aDraw.mColor = ColorsMultiply(aDraw.mColor, g->GetColor());
  }
  aDraw.mColor.mAlpha = ClampInt(FloatRoundToInt(aTransform.mAlpha * aDraw.mColor.mAlpha), 0, 255);
  if (aDraw.mColor.mAlpha <= 0) {
    return false;
  }

  if (mEnableExtraAdditiveDraw && !aTrackInstance->mIgnoreExtraAdditiveColor) {
    aDraw.mAdditiveColor = mExtraAdditiveColor;
    aDraw.mAdditiveColor->mAlpha = ColorComponentMultiply(mExtraAdditiveColor.mAlpha, aDraw.mColor.mAlpha);
  }
  if (mEnableExtraOverlayDraw) {
    aDraw.mOverlayColor = mExtraOverlayColor;
    aDraw.mOverlayColor->mAlpha = ColorComponentMultiply(mExtraOverlayColor.mAlpha, aDraw.mColor.mAlpha);
  }
  aDraw.mClipRect = aTrackInstance->mIgnoreClipRect ? Rect(0, 0, g->mDestImage->mWidth, g->mDestImage->mHeight) : g->mClipRect;

  Image *aImage = aTransform.mImage;
  const ReanimAtlasImage *aAtlasImage = nullptr;
  const int aTransformCount = mDefinition->mTracks[theTrackIndex].mTransformCount;
  if (mDefinition->mReanimAtlas != nullptr && aTrackInstance->mImageOverride == nullptr && aTransformCount > 0) {
    // The image is the one of the frame before
    const int aFrame = ClampInt(theFrameTime->mAnimFrameBeforeInt, 0, aTransformCount - 1);
    aAtlasImage = mDefinition->mReanimAtlas->GetAtlasImage(theTrackIndex, aFrame);
  }

  const bool aHasText = aTransform.mFont != nullptr && *aTransform.mText != '\0';
  float aCenterX = 0.0f;
  float aCenterY = 0.0f;
  if (aImage != nullptr) {
    aCenterX = aImage->GetCelWidth() * 0.5f;
    aCenterY = aImage->GetCelHeight() * 0.5f;
  } else if (aHasText) {
    const std::string aText = TodStringTranslate(aTransform.mText);
    aCenterX = -aTransform.mFont->StringWidth(aText) * 0.5f;
    aCenterY = static_cast<float>(aTransform.mFont->mAscent);
  } else if (CompareNoCase(mDefinition->mTracks[theTrackIndex].mName, "fullscreen") != 0) {
    return false;
  }

  aDraw.mMatrix = TrackMatrix(mOverlayMatrix, aTransform, aCenterX, aCenterY,
                              aTrackInstance->mShakeX + g->mTransX - 0.5f, aTrackInstance->mShakeY + g->mTransY - 0.5f);

  if (aAtlasImage != nullptr) {
    DrawAtlasTrack(g, aDraw, *aAtlasImage, theAtlasImage, theAtlasWhiteImage);
  } else if (aImage != nullptr) {
    DrawImageTrack(g, aDraw, aTrackInstance->mImageOverride != nullptr ? aTrackInstance->mImageOverride : aImage, aImageFrame);
  } else if (aHasText) {
    DrawTextTrack(g, aDraw, aTransform);
  } else {
    Color const aOldColor = g->GetColor();
    g->SetColor(aDraw.mColor);
    g->FillRect(static_cast<int>(-g->mTransX), static_cast<int>(-g->mTransY), g->mDestImage->mWidth, g->mDestImage->mHeight);
    g->SetColor(aOldColor);
  }
  return true;
}

void Reanimation::DrawAtlasTrack(Graphics *g,
                                 TrackDraw &theDraw,
                                 const ReanimAtlasImage &theImage,
                                 Image *theAtlasImage,
                                 Image *theAtlasWhiteImage) {
  Rect const aSrcRect(theImage.mX, theImage.mY, theImage.mWidth, theImage.mHeight);
  TodDrawQuad(g, theAtlasImage, theDraw.mMatrix, theDraw.mClipRect, theDraw.mColor, g->mDrawMode, aSrcRect);
  if (theDraw.mAdditiveColor) {
    TodDrawQuad(g, theAtlasImage, theDraw.mMatrix, theDraw.mClipRect, *theDraw.mAdditiveColor, Graphics::DRAWMODE_ADDITIVE, aSrcRect);
  }
  if (theDraw.mOverlayColor && theAtlasWhiteImage != nullptr) {
    TodDrawQuad(g, theAtlasWhiteImage, theDraw.mMatrix, theDraw.mClipRect, *theDraw.mOverlayColor, Graphics::DRAWMODE_NORMAL, aSrcRect);
  }
}

void Reanimation::DrawImageTrack(Graphics *g, TrackDraw &theDraw, Image *theImage, int theImageFrame) const {
  if (mFilterEffect != FilterEffect::FILTER_EFFECT_NONE) {
    theImage = FilterEffectGetImage(theImage, mFilterEffect);
  }

  const int aCelCol = theImage->mNumCols > 0 ? theImageFrame % theImage->mNumCols : 0;
  const int aCelWidth = theImage->GetCelWidth();
  Rect const aSrcRect(aCelCol * aCelWidth, 0, aCelWidth, theImage->GetCelHeight());
  ReanimBltMatrix(g, theImage, theDraw.mMatrix, theDraw.mClipRect, theDraw.mColor, g->mDrawMode, aSrcRect);
  if (theDraw.mAdditiveColor) {
    ReanimBltMatrix(g, theImage, theDraw.mMatrix, theDraw.mClipRect, *theDraw.mAdditiveColor, Graphics::DRAWMODE_ADDITIVE, aSrcRect);
  }
  if (theDraw.mOverlayColor) {
    Image *aOverlayImage = FilterEffectGetImage(theImage, FilterEffect::FILTER_EFFECT_WHITE);
    ReanimBltMatrix(g, aOverlayImage, theDraw.mMatrix, theDraw.mClipRect, *theDraw.mOverlayColor, Graphics::DRAWMODE_NORMAL, aSrcRect);
  }
}

void Reanimation::DrawTextTrack(Graphics *g, TrackDraw &theDraw, const ReanimatorTransform &theTransform) {
  TodDrawStringMatrix(g, theTransform.mFont, theDraw.mMatrix, theTransform.mText, theDraw.mColor);
  if (theDraw.mAdditiveColor) {
    int const aOldMode = g->GetDrawMode();
    g->SetDrawMode(Graphics::DRAWMODE_ADDITIVE);
    TodDrawStringMatrix(g, theTransform.mFont, theDraw.mMatrix, theTransform.mText, *theDraw.mAdditiveColor);
    g->SetDrawMode(aOldMode);
  }
}

Image *Reanimation::GetCurrentTrackImage(const char *theTrackName) {
  int const aTrackIndex = FindTrackIndex(theTrackName);
  ReanimatorTransform aTransform;
  GetCurrentTransform(aTrackIndex, &aTransform);

  return aTransform.mImage;
}

void Reanimation::GetTrackMatrix(int theTrackIndex, glm::mat3 &theMatrix) {
  if (mDefinition == nullptr || mTrackInstances.empty() ||
      theTrackIndex < 0 || theTrackIndex >= mDefinition->mTrackCount) {
    theMatrix = glm::mat3(1.0f);
    return;
  }
  ReanimatorTrackInstance const *aTrackInstance = &mTrackInstances[theTrackIndex];
  ReanimatorTransform aTransform;
  GetCurrentTransform(theTrackIndex, &aTransform);
  int const aImageFrame = FloatRoundToInt(aTransform.mFrame);
  const Image *aImage = aTransform.mImage;

  theMatrix = glm::mat3(1.0f);
  if (aImage != nullptr && aImageFrame >= 0) {
    int const aCelWidth = aImage->GetCelWidth();
    int const aCelHeight = aImage->GetCelHeight();
    theMatrix[2] = {aCelWidth * 0.5f, aCelHeight * 0.5f, 1.0f};
  } else if (aTransform.mFont != nullptr && *aTransform.mText != '\0') {
    theMatrix[2] = {0.0f, static_cast<float>(aTransform.mFont->mAscent), 1.0f};
  }

  theMatrix = mOverlayMatrix * (MatrixFromTransform(aTransform) * theMatrix);
  theMatrix[2] += glm::vec3(aTrackInstance->mShakeX - 0.5f, aTrackInstance->mShakeY - 0.5f, 0.0f);
}

void Reanimation::GetFrameTime(ReanimatorFrameTime *theFrameTime) const {
  if (theFrameTime == nullptr) {
    return;
  }
  if (mDefinition == nullptr || mDefinition->mTrackCount <= 0 || mDefinition->mTracks == nullptr ||
      mDefinition->mTracks[0].mTransformCount <= 0) {
    theFrameTime->mFraction = 0.0f;
    theFrameTime->mAnimFrameBeforeInt = 0;
    theFrameTime->mAnimFrameAfterInt = 0;
    return;
  }
  TOD_ASSERT(mFrameStart + mFrameCount <= mDefinition->mTracks[0].mTransformCount);
  int aFrameCount = 0;
  if (mLoopType == ReanimLoopType::REANIM_PLAY_ONCE_FULL_LAST_FRAME ||
      mLoopType == ReanimLoopType::REANIM_LOOP_FULL_LAST_FRAME ||
      mLoopType == ReanimLoopType::REANIM_PLAY_ONCE_FULL_LAST_FRAME_AND_HOLD) {
    aFrameCount = mFrameCount;
  } else {
    aFrameCount = mFrameCount - 1;
  }
  float const aAnimPosition = mFrameStart + mAnimTime * aFrameCount;
  float const aAnimFrameBefore = floorf(aAnimPosition);
  theFrameTime->mFraction = aAnimPosition - aAnimFrameBefore;
  theFrameTime->mAnimFrameBeforeInt = FloatRoundToInt(aAnimFrameBefore);
  if (theFrameTime->mAnimFrameBeforeInt >= mFrameStart + mFrameCount - 1) {
    theFrameTime->mAnimFrameBeforeInt = mFrameStart + mFrameCount - 1;
    theFrameTime->mAnimFrameAfterInt = theFrameTime->mAnimFrameBeforeInt;
  } else {
    theFrameTime->mAnimFrameAfterInt = theFrameTime->mAnimFrameBeforeInt + 1;
  }

  // Keep frame indices inside the track data even if the frame range or animation time is invalid
  const int aMaxFrame = std::max(0, mDefinition->mTracks[0].mTransformCount - 1);
  theFrameTime->mAnimFrameBeforeInt = ClampInt(theFrameTime->mAnimFrameBeforeInt, 0, aMaxFrame);
  theFrameTime->mAnimFrameAfterInt = ClampInt(theFrameTime->mAnimFrameAfterInt, 0, aMaxFrame);
  TOD_ASSERT(theFrameTime->mAnimFrameBeforeInt >= 0 &&
             theFrameTime->mAnimFrameAfterInt < mDefinition->mTracks[0].mTransformCount);
}

void Reanimation::DrawRenderGroup(Graphics *g, int theRenderGroup) {
  if (mDead) {
    return;
  }

  ReanimatorFrameTime aFrameTime;
  GetFrameTime(&aFrameTime);

  Image *aAtlasImage = nullptr;
  Image *aAtlasWhiteImage = nullptr;
  if (mDefinition->mReanimAtlas != nullptr) {
    aAtlasImage = mDefinition->mReanimAtlas->mImage.get();
    if (mFilterEffect != FilterEffect::FILTER_EFFECT_NONE && aAtlasImage != nullptr) {
      aAtlasImage = FilterEffectGetImage(aAtlasImage, mFilterEffect);
    }
    if (mEnableExtraOverlayDraw && aAtlasImage != nullptr) {
      aAtlasWhiteImage = FilterEffectGetImage(aAtlasImage, FilterEffect::FILTER_EFFECT_WHITE);
    }
  }

  for (int aTrackIndex = 0; aTrackIndex < mDefinition->mTrackCount; aTrackIndex++) {
    const ReanimatorTrackInstance *aTrackInstance = &mTrackInstances[aTrackIndex];
    if (aTrackInstance->mRenderGroup == theRenderGroup) {
      bool const aTrackDrawn = DrawTrackWithFrameTime(g, aTrackIndex, &aFrameTime, aAtlasImage, aAtlasWhiteImage);
      if (aTrackInstance->mAttachmentID != AttachmentID::ATTACHMENTID_NULL) {
        AttachmentDraw(aTrackInstance->mAttachmentID, g, !aTrackDrawn);
      }
    }
  }
}

void Reanimation::Draw(Graphics *g) {
  DrawRenderGroup(g, RENDER_GROUP_NORMAL);
}

int Reanimation::FindTrackIndex(const char *theTrackName) const {
  if (mDefinition == nullptr || mDefinition->mTracks == nullptr || theTrackName == nullptr || mDefinition->mTrackCount <= 0) {
    return -1;
  }
  for (int aTrackIndex = 0; aTrackIndex < mDefinition->mTrackCount; aTrackIndex++) {
    if (CompareNoCase(mDefinition->mTracks[aTrackIndex].mName, theTrackName) == 0) {
      return aTrackIndex;
    }
  }

  TodTrace("[TodLib] - Can't find track '{}'", theTrackName);
  return 0;
}

ReanimatorTrackInstance *Reanimation::GetTrackInstanceByName(const char *theTrackName) {
  if (mDefinition == nullptr || mTrackInstances.empty()) {
    return nullptr;
  }
  int const aTrackIndex = FindTrackIndex(theTrackName);
  if (aTrackIndex < 0 || aTrackIndex >= mDefinition->mTrackCount) {
    return nullptr;
  }
  return &mTrackInstances[aTrackIndex];
}

void Reanimation::AttachToAnotherReanimation(Reanimation *theAttachReanim, const char *theTrackName) {
  if (theAttachReanim->mDefinition->mTrackCount <= 0) {
    return;
  }

  if (theAttachReanim->mFrameBasePose == -1) {
    theAttachReanim->mFrameBasePose = theAttachReanim->mFrameStart;
  }
  AttachReanim(theAttachReanim->GetTrackInstanceByName(theTrackName)->mAttachmentID, this, 0.0f, 0.0f);
}

void Reanimation::SetBasePoseFromAnim(const char *theTrackName) {
  int aFrameStart = 0;
  int aFrameCount = 0;
  GetFramesForLayer(theTrackName, aFrameStart, aFrameCount);
  mFrameBasePose = aFrameStart;
}

void Reanimation::GetTrackBasePoseMatrix(int theTrackIndex, glm::mat3 &theBasePosMatrix) {
  if (mFrameBasePose == NO_BASE_POSE) {
    theBasePosMatrix = glm::mat3(1.0f);
    return;
  }

  int aBasePos = mFrameBasePose == -1 ? mFrameStart : mFrameBasePose;
  int const aMaxFrame = std::max(0, mDefinition->mTracks[0].mTransformCount - 1);
  aBasePos = ClampInt(aBasePos, 0, aMaxFrame);
  int const aNextPos = std::min(aBasePos + 1, aMaxFrame);
  ReanimatorFrameTime aStartTime = {0.0f, aBasePos, aNextPos};
  ReanimatorTransform aTransformStart;
  GetTransformAtTime(theTrackIndex, &aTransformStart, &aStartTime);
  theBasePosMatrix = MatrixFromTransform(aTransformStart);
}

AttachEffect *Reanimation::AttachParticleToTrack(const char *theTrackName,
                                                 TodParticleSystem *theParticleSystem,
                                                 float thePosX,
                                                 float thePosY) {
  int const aTrackIndex = FindTrackIndex(theTrackName);
  ReanimatorTrackInstance *aTrackInstance = &mTrackInstances[aTrackIndex];
  glm::mat3 aBasePoseMatrix;
  GetTrackBasePoseMatrix(aTrackIndex, aBasePoseMatrix);
  glm::vec2 const aPosition(aBasePoseMatrix * glm::vec3(thePosX, thePosY, 1.0f));
  return AttachParticle(aTrackInstance->mAttachmentID, theParticleSystem, aPosition.x, aPosition.y);
}

void Reanimation::GetAttachmentOverlayMatrix(int theTrackIndex, glm::mat3 &theOverlayMatrix) {
  ReanimatorTransform aTransform;
  GetCurrentTransform(theTrackIndex, &aTransform);
  const glm::mat3 aTransformMatrix = mOverlayMatrix * MatrixFromTransform(aTransform);

  glm::mat3 aBasePoseMatrix;
  GetTrackBasePoseMatrix(theTrackIndex, aBasePoseMatrix);
  theOverlayMatrix = aTransformMatrix * glm::inverse(aBasePoseMatrix);
}

void Reanimation::GetFramesForLayer(const char *theTrackName, int &theFrameStart, int &theFrameCount) const {
  if (mDefinition->mTrackCount == 0) {
    theFrameStart = 0;
    theFrameCount = 0;
    return;
  }

  int const aTrackIndex = FindTrackIndex(theTrackName);
  TOD_ASSERT(aTrackIndex >= 0 && aTrackIndex < mDefinition->mTrackCount);
  ReanimatorTrack const *aTrack = &mDefinition->mTracks[aTrackIndex];
  theFrameStart = 0;
  theFrameCount = 1;
  for (int i = 0; i < aTrack->mTransformCount; i++) {
    if (aTrack->mTransforms[i].mFrame >= 0.0f) {
      theFrameStart = i;
      break;
    }
  }
  for (int j = theFrameStart; j < aTrack->mTransformCount; j++) {
    if (aTrack->mTransforms[j].mFrame >= 0.0f) {
      theFrameCount = j - theFrameStart + 1;
    }
  }
}

void Reanimation::SetFramesForLayer(const char *theTrackName) {
  if (mAnimRate >= 0) {
    mAnimTime = 0.0f;
  } else {
    mAnimTime = 0.9999999f;
  }
  mLastFrameTime = -1.0f;
  GetFramesForLayer(theTrackName, mFrameStart, mFrameCount);
}

bool Reanimation::TrackExists(const char *theTrackName) const {
  for (int aTrackIndex = 0; aTrackIndex < mDefinition->mTrackCount; aTrackIndex++) {
    if (CompareNoCase(mDefinition->mTracks[aTrackIndex].mName, theTrackName) == 0) {
      return true;
    }
  }
  return false;
}

void Reanimation::StartBlend(int theBlendTime) {
  ReanimatorFrameTime aFrameTime;
  GetFrameTime(&aFrameTime);
  for (int aTrackIndex = 0; aTrackIndex < mDefinition->mTrackCount; aTrackIndex++) {
    ReanimatorTransform aTransform;
    GetTransformAtTime(aTrackIndex, &aTransform, &aFrameTime);
    ReanimatorTrackInstance *aTrackInstance = &mTrackInstances[aTrackIndex];
    if (FloatRoundToInt(aTransform.mFrame) >= 0) {
      if (aTrackInstance->mBlendCounter > 0) {
        float const aBlendFactor = aTrackInstance->mBlendCounter / static_cast<float>(aTrackInstance->mBlendTime);
        BlendTransform(&aTransform, aTransform, aTrackInstance->mBlendTransform, aBlendFactor);
      }
      aTrackInstance->mBlendTransform = aTransform;
      aTrackInstance->mBlendTime = theBlendTime;
      aTrackInstance->mBlendCounter = theBlendTime;
      aTrackInstance->mBlendTransform.mFont = nullptr;
      aTrackInstance->mBlendTransform.mText = "";
      aTrackInstance->mBlendTransform.mImage = nullptr;
    }
  }
}

void Reanimation::ReanimationDie() {
  if (!mDead) {
    mDead = true;
    if (mDefinition != nullptr && !mTrackInstances.empty()) {
      for (int aTrackIndex = 0; aTrackIndex < mDefinition->mTrackCount; aTrackIndex++) {
        AttachmentDie(mTrackInstances[aTrackIndex].mAttachmentID);
      }
    }
  }
}

void Reanimation::SetShakeOverride(const char *theTrackName, float theShakeAmount) {
  GetTrackInstanceByName(theTrackName)->mShakeOverride = theShakeAmount;
}

void Reanimation::SetPosition(float theX, float theY) {
  mOverlayMatrix[2][0] = theX;
  mOverlayMatrix[2][1] = theY;
}

void Reanimation::OverrideScale(float theScaleX, float theScaleY) {
  mOverlayMatrix[0][0] = theScaleX;
  mOverlayMatrix[1][1] = theScaleY;
}

Image *Reanimation::GetImageOverride(const char *theTrackName) {
  return GetTrackInstanceByName(theTrackName)->mImageOverride;
}

void Reanimation::SetImageOverride(const char *theTrackName, Image *theImage) {
  GetTrackInstanceByName(theTrackName)->mImageOverride = theImage;
}

void Reanimation::SetTruncateDisappearingFrames(const char *theTrackName, bool theTruncateDisappearingFrames) {
  if (theTrackName == nullptr) {
    for (int aTrackIndex = 0; aTrackIndex < mDefinition->mTrackCount; aTrackIndex++) {
      mTrackInstances[aTrackIndex].mTruncateDisappearingFrames = theTruncateDisappearingFrames;
    }
  } else {
    GetTrackInstanceByName(theTrackName)->mTruncateDisappearingFrames = theTruncateDisappearingFrames;
  }
}

void ReanimationHolder::InitializeHolder() {
  mReanimations.DataArrayInitialize(MAX_REANIMATIONS_SIZE, "reanims");
}

Reanimation *ReanimationHolder::AllocReanimation(float theX,
                                                 float theY,
                                                 int theRenderOrder,
                                                 ReanimationType theReanimationType) {
  TOD_ASSERT(mReanimations.mSize != mReanimations.mMaxSize);
  if (static_cast<int>(theReanimationType) < 0 || static_cast<int>(theReanimationType) >= static_cast<int>(gReanimatorDefArray.size())) {
    return nullptr;
  }

  Reanimation *aReanim = mReanimations.DataArrayAlloc();
  if (aReanim == nullptr) {
    return nullptr;
  }
  aReanim->mRenderOrder = theRenderOrder;
  aReanim->mReanimationHolder = this;
  aReanim->ReanimationInitializeType(theX, theY, theReanimationType);
  return aReanim;
}

void ReanimatorEnsureDefinitionLoaded(ReanimationType theReanimType, bool theIsPreloading) {
  TOD_ASSERT((int)theReanimType >= 0 && (int)theReanimType < static_cast<int>(gReanimatorDefArray.size()));
  if (static_cast<int>(theReanimType) < 0 || static_cast<int>(theReanimType) >= static_cast<int>(gReanimatorDefArray.size()) ||
      gReanimatorDefArray.empty() || gReanimationParamArray.empty()) {
    return;
  }
  ReanimatorDefinition *aReanimDef = &gReanimatorDefArray[static_cast<int>(theReanimType)];
  if (aReanimDef->mTracks != nullptr) {
    return;
  }
  ReanimationParams *aReanimParams = &gReanimationParamArray[static_cast<int>(theReanimType)];
  if (theIsPreloading) {
    if (gSexyAppBase->mShutdown || gAppCloseRequest()) {
      return;
    }
  }

  TodHesitationBracket const aHesitation("Load Reanim '{}'", aReanimParams->mReanimFileName);
  if (!ReanimationLoadDefinition(aReanimParams->mReanimFileName, aReanimDef)) {
    TodErrorMessageBox(std::format("Failed to load reanim '{}'", aReanimParams->mReanimFileName), "[TodLib] - Reanimation Error");
  }
}

void ReanimatorLoadDefinitions(std::span<ReanimationParams> theReanimationParams) {
  TodHesitationBracket const aHesitation("ReanimatorLoadDefinitions");
  TOD_ASSERT(gReanimationParamArray.empty() && gReanimatorDefArray.empty());
  gReanimationParamArray = theReanimationParams;
  gReanimatorDefArray.resize(theReanimationParams.size());

  for (size_t i = 0; i < gReanimationParamArray.size(); i++) {
    const ReanimationParams &aReanimationParams = gReanimationParamArray[i];
    TOD_ASSERT(static_cast<size_t>(aReanimationParams.mReanimationType) == i);
    if (!TestBit(aReanimationParams.mReanimParamFlags, ReanimFlags::REANIM_LAZY_LOAD) &&
        !DefinitionIsCompiled(aReanimationParams.mReanimFileName)) {
      ReanimatorEnsureDefinitionLoaded(aReanimationParams.mReanimationType, true);
    }
  }
}

void ReanimatorFreeDefinitions() {
  for (ReanimatorDefinition &aDef : gReanimatorDefArray) {
    ReanimationFreeDefinition(&aDef);
  }
  gReanimatorDefArray.clear();
  gReanimationParamArray = {};
}

float Reanimation::GetGroundVelocity() const {
  if (mDefinition == nullptr || mDefinition->mTracks == nullptr || mGroundTrackIndex < 0) {
    return 0.0f;
  }
  ReanimatorFrameTime aFrameTime;
  GetFrameTime(&aFrameTime);

  ReanimatorTrack const *aTrack = &mDefinition->mTracks[mGroundTrackIndex];
  if (aTrack->mTransformCount <= 0 || aTrack->mTransforms == nullptr) {
    return 0.0f;
  }
  int const aAfterIdx = ClampInt(aFrameTime.mAnimFrameAfterInt, 0, aTrack->mTransformCount - 1);
  int const aBeforeIdx = ClampInt(aFrameTime.mAnimFrameBeforeInt, 0, aTrack->mTransformCount - 1);
  float const aDis = aTrack->mTransforms[aAfterIdx].mTransX -
                     aTrack->mTransforms[aBeforeIdx].mTransX;
  return aDis * SECONDS_PER_UPDATE * mAnimRate;
}

bool Reanimation::IsTrackShowing(const char *theTrackName) const {
  if (mDefinition == nullptr || mDefinition->mTracks == nullptr) {
    return false;
  }
  ReanimatorFrameTime aFrameTime;
  GetFrameTime(&aFrameTime);
  int const aTrackIndex = FindTrackIndex(theTrackName);
  TOD_ASSERT(aTrackIndex >= 0 && aTrackIndex < mDefinition->mTrackCount);
  if (aTrackIndex < 0 || aTrackIndex >= mDefinition->mTrackCount) {
    return false;
  }

  ReanimatorTrack const *aTrack = &mDefinition->mTracks[aTrackIndex];
  if (aTrack->mTransformCount <= 0 || aTrack->mTransforms == nullptr) {
    return false;
  }
  int const aAfterIdx = ClampInt(aFrameTime.mAnimFrameAfterInt, 0, aTrack->mTransformCount - 1);
  return aTrack->mTransforms[aAfterIdx].mFrame >= 0.0f;
}

void Reanimation::ShowOnlyTrack(const char *theTrackName) {
  for (int i = 0; i < mDefinition->mTrackCount; i++) {
    mTrackInstances[i].mRenderGroup =
        CompareNoCase(mDefinition->mTracks[i].mName, theTrackName) == 0 ? RENDER_GROUP_NORMAL : RENDER_GROUP_HIDDEN;
  }
}

void Reanimation::AssignRenderGroupToTrack(const char *theTrackName, int theRenderGroup) {
  for (int i = 0; i < mDefinition->mTrackCount; i++) {
    if (CompareNoCase(mDefinition->mTracks[i].mName, theTrackName) == 0) {
      mTrackInstances[i].mRenderGroup = theRenderGroup;
      return;
    }
  }
}

void Reanimation::AssignRenderGroupToPrefix(const char *theTrackName, int theRenderGroup) {
  size_t const aPrifixLength = strlen(theTrackName);
  for (int i = 0; i < mDefinition->mTrackCount; i++) {
    const char *const aTrackName = mDefinition->mTracks[i].mName;
    if (strlen(aTrackName) >= aPrifixLength &&
        (CompareNoCase(aTrackName, theTrackName, aPrifixLength) == 0)) {
      mTrackInstances[i].mRenderGroup = theRenderGroup;
    }
  }
}

void Reanimation::PropogateColorToAttachments() const {
  for (int i = 0; i < mDefinition->mTrackCount; i++) {
    AttachmentPropogateColor(mTrackInstances[i].mAttachmentID,
                             mColorOverride,
                             mEnableExtraAdditiveDraw,
                             mExtraAdditiveColor,
                             mEnableExtraOverlayDraw,
                             mExtraOverlayColor);
  }
}

bool Reanimation::ShouldTriggerTimedEvent(float theEventTime) const {
  TOD_ASSERT(theEventTime >= 0.0f && theEventTime <= 1.0f);
  if (mFrameCount == 0 || mLastFrameTime <= 0.0f || mAnimRate <= 0.0f) {
    return false;
  }

  if (mAnimTime >= mLastFrameTime) {
    return theEventTime >= mLastFrameTime && theEventTime < mAnimTime;
  }
  return theEventTime >= mLastFrameTime || theEventTime < mAnimTime;
}

void Reanimation::PlayReanim(const char *theTrackName, ReanimLoopType theLoopType, int theBlendTime, float theAnimRate) {
  if (theBlendTime > 0) {
    StartBlend(theBlendTime);
  }
  if (theAnimRate != 0.0f) {
    mAnimRate = theAnimRate;
  }

  mLoopType = theLoopType;
  mLoopCount = 0;
  SetFramesForLayer(theTrackName);
}

void Reanimation::ParseAttacherTrack(const ReanimatorTransform &theTransform, AttacherInfo &theAttacherInfo) {
  theAttacherInfo.mReanimName = "";
  theAttacherInfo.mTrackName = "";
  theAttacherInfo.mAnimRate = 12.0f;
  theAttacherInfo.mLoopType = ReanimLoopType::REANIM_LOOP;
  if (theTransform.mFrame == -1.0f) {
    return;
  }

  /* Reanimation Attachment Layer Naming Scheme：attacher__REANIMNAME__TRACKNAME[TAG1][TAG2]…… */

  const char *aReanimName = strstr(theTransform.mText, "__");
  if (aReanimName == nullptr) {
    return;
  }
  const char *aTags = strstr(aReanimName + 2, "[");
  const char *aTrackName = strstr(aReanimName + 2, "__");
  if (aTags && aTrackName && aTags < aTrackName) {
    return;
  }

  if (aTrackName) {
    theAttacherInfo.mReanimName.assign(aReanimName + 2,
                                       aTrackName - aReanimName - 2);
    if (aTags) {
      theAttacherInfo.mTrackName.assign(aTrackName + 2, aTags - aTrackName - 2);
    } else {
      theAttacherInfo.mTrackName.assign(aTrackName + 2);
    }
  } else if (aTags) {
    theAttacherInfo.mReanimName.assign(aReanimName + 2, aTags - aReanimName - 2);
  } else {
    theAttacherInfo.mReanimName.assign(aReanimName + 2);
  }

  while (aTags) {
    const char *aTagEnds = strstr(aTags + 1, "]");
    if (aTagEnds == nullptr) {
      break;
    }

    std::string const aCode(aTags + 1, aTagEnds - aTags - 1);
    char *anEnd = nullptr;
    errno = 0;
    const float aRate = std::strtof(aCode.c_str(), &anEnd);
    if (anEnd != aCode.c_str() && errno != ERANGE && std::isfinite(aRate)) {
      theAttacherInfo.mAnimRate = aRate;
    } else if (aCode == "hold") {
      theAttacherInfo.mLoopType = ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD;
    } else if (aCode == "once") {
      theAttacherInfo.mLoopType = ReanimLoopType::REANIM_PLAY_ONCE;
    }

    aTags = strstr(aTagEnds + 1, "[");
  }
}

void Reanimation::AttacherSynchWalkSpeed(int theTrackIndex, Reanimation *theAttachReanim) {
  if (mDefinition == nullptr || mDefinition->mTracks == nullptr || mTrackInstances.empty() ||
      theTrackIndex < 0 || theTrackIndex >= mDefinition->mTrackCount ||
      theAttachReanim == nullptr || theAttachReanim->mDefinition == nullptr || theAttachReanim->mDefinition->mTracks == nullptr) {
    return;
  }
  ReanimatorTrack const *aTrack = &mDefinition->mTracks[theTrackIndex];
  if (aTrack->mTransformCount <= 0 || aTrack->mTransforms == nullptr) {
    theAttachReanim->mAnimRate = 0.0f;
    return;
  }
  ReanimatorFrameTime aFrameTime;
  GetFrameTime(&aFrameTime);

  const int aLastFrame = aTrack->mTransformCount - 1;
  int aPlaceHolderFrameStart = ClampInt(aFrameTime.mAnimFrameBeforeInt, 0, aLastFrame);
  while (aPlaceHolderFrameStart > mFrameStart && aPlaceHolderFrameStart > 0 &&
         aTrack->mTransforms[aPlaceHolderFrameStart - 1].mText == aTrack->mTransforms[aPlaceHolderFrameStart].mText) {
    aPlaceHolderFrameStart--;
  }
  int aPlaceHolderFrameEnd = ClampInt(aFrameTime.mAnimFrameBeforeInt, 0, aLastFrame);
  while (aPlaceHolderFrameEnd < mFrameStart + mFrameCount - 1 && aPlaceHolderFrameEnd < aLastFrame &&
         aTrack->mTransforms[aPlaceHolderFrameEnd + 1].mText == aTrack->mTransforms[aPlaceHolderFrameEnd].mText) {
    aPlaceHolderFrameEnd++;
  }
  int const aPlaceHolderFrameCount = aPlaceHolderFrameEnd - aPlaceHolderFrameStart;
  ReanimatorTransform const &aPlaceHolderStartTrans = aTrack->mTransforms[aPlaceHolderFrameStart];
  ReanimatorTransform const &aPlaceHolderEndTrans = aTrack->mTransforms[aPlaceHolderFrameEnd];
  if (FloatApproxEqual(mAnimRate, 0.0f)) {
    theAttachReanim->mAnimRate = 0.0f;
    return;
  }
  float const aPlaceHolderDistance =
      -(aPlaceHolderEndTrans.mTransX - aPlaceHolderStartTrans.mTransX);
  float const aPlaceHolderSeconds = aPlaceHolderFrameCount / mAnimRate;
  if (FloatApproxEqual(aPlaceHolderSeconds, 0.0f)) {
    theAttachReanim->mAnimRate = 0.0f;
    return;
  }

  if (!theAttachReanim->HasGroundTrack()) {
    theAttachReanim->mAnimRate = 0.0f;
    return;
  }
  ReanimatorTrack const *aGroundTrack = &theAttachReanim->mDefinition->mTracks[theAttachReanim->mGroundTrackIndex];
  if (aGroundTrack->mTransformCount <= 0 || aGroundTrack->mTransforms == nullptr) {
    theAttachReanim->mAnimRate = 0.0f;
    return;
  }
  const int aGroundLastFrame = aGroundTrack->mTransformCount - 1;
  ReanimatorTransform const &aTransformGuyStart =
      aGroundTrack->mTransforms[ClampInt(theAttachReanim->mFrameStart, 0, aGroundLastFrame)];
  ReanimatorTransform const &aTransformGuyEnd = aGroundTrack->mTransforms[ClampInt(
      theAttachReanim->mFrameStart + theAttachReanim->mFrameCount - 1, 0, aGroundLastFrame)];
  float const aGuyDistance = aTransformGuyEnd.mTransX - aTransformGuyStart.mTransX;
  if (aGuyDistance < FLT_EPSILON ||
      aPlaceHolderDistance < FLT_EPSILON) {
    theAttachReanim->mAnimRate = 0.0f;
    return;
  }

  float const aLoops = aPlaceHolderDistance / aGuyDistance;
  ReanimatorTransform aTransformGuyCurrent;
  theAttachReanim->GetCurrentTransform(theAttachReanim->mGroundTrackIndex, &aTransformGuyCurrent);
  AttachEffect *aAttachEffect = FindFirstAttachment(mTrackInstances[theTrackIndex].mAttachmentID);
  if (aAttachEffect != nullptr) {
    float const aGuyCurrentDistance =
        aTransformGuyCurrent.mTransX - aTransformGuyStart.mTransX;
    float const aGuyExpectedDistance =
        aGuyDistance * theAttachReanim->mAnimTime;
    aAttachEffect->mOffset[2][0] =
        aGuyExpectedDistance - aGuyCurrentDistance;
  }
  theAttachReanim->mAnimRate =
      aLoops * theAttachReanim->mFrameCount / aPlaceHolderSeconds;
}

void Reanimation::UpdateAttacherTrack(int theTrackIndex) {
  if (mDefinition == nullptr || mTrackInstances.empty() ||
      theTrackIndex < 0 || theTrackIndex >= mDefinition->mTrackCount) {
    return;
  }
  ReanimatorTrackInstance *aTrackInstance = &mTrackInstances[theTrackIndex];
  ReanimatorTransform aTransform;
  GetCurrentTransform(theTrackIndex, &aTransform);
  AttacherInfo aAttacherInfo;
  ParseAttacherTrack(aTransform, aAttacherInfo);

  ReanimationType aReanimationType = ReanimationType::REANIM_NONE;
  if (!aAttacherInfo.mReanimName.empty()) {
    std::string const aReanimFileName = std::format("reanim/{}.reanim", aAttacherInfo.mReanimName);
    for (const ReanimationParams &aParams : gReanimationParamArray) {
      if (CompareNoCase(aReanimFileName, aParams.mReanimFileName) == 0) {
        aReanimationType = aParams.mReanimationType;
        break;
      }
    }
  }
  if (aReanimationType == ReanimationType::REANIM_NONE) {
    AttachmentDie(aTrackInstance->mAttachmentID);
    return;
  }

  Reanimation *aAttachReanim = FindReanimAttachment(aTrackInstance->mAttachmentID);
  if (aAttachReanim == nullptr ||
      aAttachReanim->mReanimationType != aReanimationType) {
    AttachmentDie(aTrackInstance->mAttachmentID);
    aAttachReanim = gEffectSystem->mReanimationHolder->AllocReanimation(
        0.0f, 0.0f, 0, aReanimationType);
    aAttachReanim->mLoopType = aAttacherInfo.mLoopType;
    aAttachReanim->mAnimRate = aAttacherInfo.mAnimRate;
    AttachReanim(aTrackInstance->mAttachmentID, aAttachReanim, 0.0f, 0.0f);
    mFrameBasePose = NO_BASE_POSE;
  }

  if (!aAttacherInfo.mTrackName.empty()) {
    int aAnimFrameStart = 0;
    int aAnimFrameCount = 0;
    aAttachReanim->GetFramesForLayer(aAttacherInfo.mTrackName.c_str(), aAnimFrameStart, aAnimFrameCount);
    if (aAttachReanim->mFrameStart != aAnimFrameStart ||
        aAttachReanim->mFrameCount != aAnimFrameCount) // if (!aAttachReanim->IsAnimPlaying(……))
    {
      aAttachReanim->StartBlend(20);
      aAttachReanim->SetFramesForLayer(aAttacherInfo.mTrackName.c_str());
    }

    if (aAttachReanim->mAnimRate == 12.0f && aAttacherInfo.mTrackName == "anim_walk" &&
        aAttachReanim->HasGroundTrack()) {
      AttacherSynchWalkSpeed(theTrackIndex, aAttachReanim);
    } else {
      aAttachReanim->mAnimRate = aAttacherInfo.mAnimRate;
    }
    aAttachReanim->mLoopType = aAttacherInfo.mLoopType;
  }

  Color aColor = ColorsMultiply(mColorOverride, aTrackInstance->mTrackColor);
  aColor.mAlpha = ClampInt(FloatRoundToInt(aTransform.mAlpha * aColor.mAlpha), 0, 255);
  AttachmentPropogateColor(aTrackInstance->mAttachmentID,
                           aColor,
                           mEnableExtraAdditiveDraw,
                           mExtraAdditiveColor,
                           mEnableExtraOverlayDraw,
                           mExtraOverlayColor);
}

bool Reanimation::IsAnimPlaying(const char *theTrackName) const {
  int aFrameStart = 0;
  int aFrameCount = 0;
  GetFramesForLayer(theTrackName, aFrameStart, aFrameCount);
  return mFrameStart == aFrameStart && mFrameCount == aFrameCount;
}

Reanimation *Reanimation::FindSubReanim(ReanimationType theReanimType) {
  if (mReanimationType == theReanimType) {
    return this;
  }

  for (int i = 0; i < mDefinition->mTrackCount; i++) {
    Reanimation *aReanimation = FindReanimAttachment(mTrackInstances[i].mAttachmentID);
    if (aReanimation != nullptr) {
      Reanimation *aSubReanim = aReanimation->FindSubReanim(theReanimType);
      if (aSubReanim != nullptr) {
        return aSubReanim;
      }
    }
  }

  return nullptr;
}
