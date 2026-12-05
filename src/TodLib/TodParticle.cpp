#include "TodLib/TodParticle.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <format>
#include <iterator>
#include <numbers>
#include <span>
#include <string>
#include <vector>

#include <glm/geometric.hpp>

#include "Common/ConstEnums.hpp"
#include "SexyAppFramework/Color.hpp"
#include "SexyAppFramework/Common.hpp"
#include "SexyAppFramework/EnumUtils.hpp"
#include "SexyAppFramework/Graphics.hpp"
#include "SexyAppFramework/Rect.hpp"
#include "StringCompare.hpp"
#include "TodLib/Definition.hpp"
#include "TodLib/EffectSystem.hpp"
#include "TodLib/TodCommon.hpp"
#include "TodLib/TodDebug.hpp"

using namespace Sexy;

std::vector<TodParticleDefinition> gParticleDefArray;
std::span<ParticleParams> gParticleParamArray;

Sexy::EnumArray<ParticleParams, ParticleEffect::NUM_PARTICLES> gLawnParticleArray = {
    {
        {
            {ParticleEffect::PARTICLE_MELONSPLASH, "particles/MelonImpact.xml"},
            {ParticleEffect::PARTICLE_WINTERMELON, "particles/WinterMelonImpact.xml"},
            {ParticleEffect::PARTICLE_FUMECLOUD, "particles/FumeCloud.xml"},
            {ParticleEffect::PARTICLE_POPCORNSPLASH, "particles/PopcornSplash.xml"},
            {ParticleEffect::PARTICLE_POWIE, "particles/Powie.xml"},
            {ParticleEffect::PARTICLE_JACKEXPLODE, "particles/JackExplode.xml"},
            {ParticleEffect::PARTICLE_ZOMBIE_HEAD, "particles/ZombieHead.xml"},
            {ParticleEffect::PARTICLE_ZOMBIE_ARM, "particles/ZombieArm.xml"},
            {ParticleEffect::PARTICLE_ZOMBIE_TRAFFIC_CONE, "particles/ZombieTrafficCone.xml"},
            {ParticleEffect::PARTICLE_ZOMBIE_PAIL, "particles/ZombiePail.xml"},
            {ParticleEffect::PARTICLE_ZOMBIE_HELMET, "particles/ZombieHelmet.xml"},
            {ParticleEffect::PARTICLE_ZOMBIE_FLAG, "particles/ZombieFlag.xml"},
            {ParticleEffect::PARTICLE_ZOMBIE_DOOR, "particles/ZombieDoor.xml"},
            {ParticleEffect::PARTICLE_ZOMBIE_NEWSPAPER, "particles/ZombieNewspaper.xml"},
            {ParticleEffect::PARTICLE_ZOMBIE_HEADLIGHT, "particles/ZombieHeadLight.xml"},
            {ParticleEffect::PARTICLE_POW, "particles/Pow.xml"},
            {ParticleEffect::PARTICLE_ZOMBIE_POGO, "particles/ZombiePogo.xml"},
            {ParticleEffect::PARTICLE_ZOMBIE_NEWSPAPER_HEAD, "particles/ZombieNewspaperHead.xml"},
            {ParticleEffect::PARTICLE_ZOMBIE_BALLOON_HEAD, "particles/ZombieBalloonHead.xml"},
            {ParticleEffect::PARTICLE_SOD_ROLL, "particles/SodRoll.xml"},
            {ParticleEffect::PARTICLE_GRAVE_STONE_RISE, "particles/GraveStoneRise.xml"},
            {ParticleEffect::PARTICLE_PLANTING, "particles/Planting.xml"},
            {ParticleEffect::PARTICLE_PLANTING_POOL, "particles/PlantingPool.xml"},
            {ParticleEffect::PARTICLE_ZOMBIE_RISE, "particles/ZombieRise.xml"},
            {ParticleEffect::PARTICLE_GRAVE_BUSTER, "particles/GraveBuster.xml"},
            {ParticleEffect::PARTICLE_GRAVE_BUSTER_DIE, "particles/GraveBusterDie.xml"},
            {ParticleEffect::PARTICLE_POOL_SPLASH, "particles/PoolSplash.xml"},
            {ParticleEffect::PARTICLE_ICE_SPARKLE, "particles/IceSparkle.xml"},
            {ParticleEffect::PARTICLE_SEED_PACKET, "particles/SeedPacket.xml"},
            {ParticleEffect::PARTICLE_TALL_NUT_BLOCK, "particles/TallNutBlock.xml"},
            {ParticleEffect::PARTICLE_DOOM, "particles/Doom.xml"},
            {ParticleEffect::PARTICLE_DIGGER_RISE, "particles/DiggerRise.xml"},
            {ParticleEffect::PARTICLE_DIGGER_TUNNEL, "particles/DiggerTunnel.xml"},
            {ParticleEffect::PARTICLE_DANCER_RISE, "particles/DancerRise.xml"},
            {ParticleEffect::PARTICLE_POOL_SPARKLY, "particles/PoolSparkly.xml"},
            {ParticleEffect::PARTICLE_WALLNUT_EAT_SMALL, "particles/WallnutEatSmall.xml"},
            {ParticleEffect::PARTICLE_WALLNUT_EAT_LARGE, "particles/WallnutEatLarge.xml"},
            {ParticleEffect::PARTICLE_PEA_SPLAT, "particles/PeaSplat.xml"},
            {ParticleEffect::PARTICLE_BUTTER_SPLAT, "particles/ButterSplat.xml"},
            {ParticleEffect::PARTICLE_CABBAGE_SPLAT, "particles/CabbageSplat.xml"},
            {ParticleEffect::PARTICLE_PUFF_SPLAT, "particles/PuffSplat.xml"},
            {ParticleEffect::PARTICLE_STAR_SPLAT, "particles/StarSplat.xml"},
            {ParticleEffect::PARTICLE_ICE_TRAP, "particles/IceTrap.xml"},
            {ParticleEffect::PARTICLE_SNOWPEA_SPLAT, "particles/SnowPeaSplat.xml"},
            {ParticleEffect::PARTICLE_SNOWPEA_PUFF, "particles/SnowPeaPuff.xml"},
            {ParticleEffect::PARTICLE_SNOWPEA_TRAIL, "particles/SnowPeaTrail.xml"},
            {ParticleEffect::PARTICLE_LANTERN_SHINE, "particles/LanternShine.xml"},
            {ParticleEffect::PARTICLE_SEED_PACKET_PICKUP, "particles/Award.xml"},
            {ParticleEffect::PARTICLE_POTATO_MINE, "particles/PotatoMine.xml"},
            {ParticleEffect::PARTICLE_POTATO_MINE_RISE, "particles/PotatoMineRise.xml"},
            {ParticleEffect::PARTICLE_PUFFSHROOM_TRAIL, "particles/PuffShroomTrail.xml"},
            {ParticleEffect::PARTICLE_PUFFSHROOM_MUZZLE, "particles/PuffShroomMuzzle.xml"},
            {ParticleEffect::PARTICLE_SEED_PACKET_FLASH, "particles/SeedPacketFlash.xml"},
            {ParticleEffect::PARTICLE_WHACK_A_ZOMBIE_RISE, "particles/WhackAZombieRise.xml"},
            {ParticleEffect::PARTICLE_ZOMBIE_LADDER, "particles/ZombieLadder.xml"},
            {ParticleEffect::PARTICLE_UMBRELLA_REFLECT, "particles/UmbrellaReflect.xml"},
            {ParticleEffect::PARTICLE_SEED_PACKET_PICK, "particles/SeedPacketPick.xml"},
            {ParticleEffect::PARTICLE_ICE_TRAP_ZOMBIE, "particles/IceTrapZombie.xml"},
            {ParticleEffect::PARTICLE_ICE_TRAP_RELEASE, "particles/IceTrapRelease.xml"},
            {ParticleEffect::PARTICLE_ZAMBONI_SMOKE, "particles/ZamboniSmoke.xml"},
            {ParticleEffect::PARTICLE_GLOOMCLOUD, "particles/GloomCloud.xml"},
            {ParticleEffect::PARTICLE_ZOMBIE_POGO_HEAD, "particles/ZombiePogoHead.xml"},
            {ParticleEffect::PARTICLE_ZAMBONI_TIRE, "particles/ZamboniTire.xml"},
            {ParticleEffect::PARTICLE_ZAMBONI_EXPLOSION, "particles/ZamboniExplosion.xml"},
            {ParticleEffect::PARTICLE_ZAMBONI_EXPLOSION2, "particles/ZamboniExplosion2.xml"},
            {ParticleEffect::PARTICLE_CATAPULT_EXPLOSION, "particles/CatapultExplosion.xml"},
            {ParticleEffect::PARTICLE_MOWER_CLOUD, "particles/MowerCloud.xml"},
            {ParticleEffect::PARTICLE_BOSS_ICE_BALL, "particles/BossIceBallTrail.xml"},
            {ParticleEffect::PARTICLE_BLASTMARK, "particles/BlastMark.xml"},
            {ParticleEffect::PARTICLE_COIN_PICKUP_ARROW, "particles/CoinPickupArrow.xml"},
            {ParticleEffect::PARTICLE_PRESENT_PICKUP, "particles/PresentPickup.xml"},
            {ParticleEffect::PARTICLE_IMITATER_MORPH, "particles/ImitaterMorph.xml"},
            {ParticleEffect::PARTICLE_MOWERED_ZOMBIE_HEAD, "particles/MoweredZombieHead.xml"},
            {ParticleEffect::PARTICLE_MOWERED_ZOMBIE_ARM, "particles/MoweredZombieArm.xml"},
            {ParticleEffect::PARTICLE_ZOMBIE_HEAD_POOL, "particles/ZombieHeadPool.xml"},
            {ParticleEffect::PARTICLE_ZOMBIE_BOSS_FIREBALL, "particles/Zombie_boss_fireball.xml"},
            {ParticleEffect::PARTICLE_FIREBALL_DEATH, "particles/FireballDeath.xml"},
            {ParticleEffect::PARTICLE_ICEBALL_DEATH, "particles/IceballDeath.xml"},
            {ParticleEffect::PARTICLE_ICEBALL_TRAIL, "particles/Iceball_Trail.xml"},
            {ParticleEffect::PARTICLE_FIREBALL_TRAIL, "particles/Fireball_Trail.xml"},
            {ParticleEffect::PARTICLE_BOSS_EXPLOSION, "particles/BossExplosion.xml"},
            {ParticleEffect::PARTICLE_SCREEN_FLASH, "particles/ScreenFlash.xml"},
            {ParticleEffect::PARTICLE_TROPHY_SPARKLE, "particles/TrophySparkle.xml"},
            {ParticleEffect::PARTICLE_PORTAL_CIRCLE, "particles/PortalCircle.xml"},
            {ParticleEffect::PARTICLE_PORTAL_SQUARE, "particles/PortalSquare.xml"},
            {ParticleEffect::PARTICLE_POTTED_PLANT_GLOW, "particles/PottedPlantGlow.xml"},
            {ParticleEffect::PARTICLE_POTTED_WATER_PLANT_GLOW, "particles/PottedWaterPlantGlow.xml"},
            {ParticleEffect::PARTICLE_POTTED_ZEN_GLOW, "particles/PottedZenGlow.xml"},
            {ParticleEffect::PARTICLE_MIND_CONTROL, "particles/MindControl.xml"},
            {ParticleEffect::PARTICLE_VASE_SHATTER, "particles/VaseShatter.xml"},
            {ParticleEffect::PARTICLE_VASE_SHATTER_LEAF, "particles/VaseShatterLeaf.xml"},
            {ParticleEffect::PARTICLE_VASE_SHATTER_ZOMBIE, "particles/VaseShatterZombie.xml"},
            {ParticleEffect::PARTICLE_AWARD_PICKUP_ARROW, "particles/AwardPickupArrow.xml"},
            {ParticleEffect::PARTICLE_ZOMBIE_SEAWEED, "particles/Zombie_seaweed.xml"},
            {ParticleEffect::PARTICLE_ZOMBIE_MUSTACHE, "particles/ZombieMustache.xml"},
            {ParticleEffect::PARTICLE_ZOMBIE_SUNGLASS, "particles/ZombieFutureGlasses.xml"},
            {ParticleEffect::PARTICLE_ZOMBIE_PINATA, "particles/Pinata.xml"},
            {ParticleEffect::PARTICLE_DUST_SQUASH, "particles/Dust_Squash.xml"},
            {ParticleEffect::PARTICLE_DUST_FOOT, "particles/Dust_Foot.xml"},
            {ParticleEffect::PARTICLE_ZOMBIE_DAISIES, "particles/Daisy.xml"},
            {ParticleEffect::PARTICLE_CREDIT_STROBE, "particles/Credits_Strobe.xml"},
            {ParticleEffect::PARTICLE_CREDITS_RAYSWIPE, "particles/Credits_RaysWipe.xml"},
            {ParticleEffect::PARTICLE_CREDITS_ZOMBIEHEADWIPE, "particles/Credits_ZombieHeadWipe.xml"},
            {ParticleEffect::PARTICLE_STARBURST, "particles/Starburst.xml"},
            {ParticleEffect::PARTICLE_CREDITS_FOG, "particles/Credits_fog.xml"},
        },
    },
};

bool TodParticleLoadADef(TodParticleDefinition *theParticleDef, const char *theParticleFileName) {
  TodHesitationBracket const aHesitation("Load Particle {}", theParticleFileName);
  if (!DefinitionLoadXML(theParticleFileName, &PARTICLE_DEF_MAP, theParticleDef)) {

    std::string const aMessage = std::format("Failed to load particle '{}'", theParticleFileName);
    TodErrorMessageBox(aMessage, "[TodLib] - Particle Error");
    return false;
  }
  for (int i = 0; i < theParticleDef->mEmitterDefCount; i++) {
    TodEmitterDefinition &aDef = theParticleDef->mEmitterDefs[i];
    FloatTrackSetDefault(aDef.mSystemDuration, 0.0f);
    FloatTrackSetDefault(aDef.mSpawnRate, 0.0f);
    FloatTrackSetDefault(aDef.mSpawnMinActive, -1.0f);
    FloatTrackSetDefault(aDef.mSpawnMaxActive, -1.0f);
    FloatTrackSetDefault(aDef.mSpawnMaxLaunched, -1.0f);
    FloatTrackSetDefault(aDef.mEmitterRadius, 0.0f);
    FloatTrackSetDefault(aDef.mEmitterOffsetX, 0.0f);
    FloatTrackSetDefault(aDef.mEmitterOffsetY, 0.0f);
    FloatTrackSetDefault(aDef.mEmitterBoxX, 0.0f);
    FloatTrackSetDefault(aDef.mEmitterBoxY, 0.0f);
    FloatTrackSetDefault(aDef.mEmitterSkewX, 0.0f);
    FloatTrackSetDefault(aDef.mEmitterSkewY, 0.0f);
    FloatTrackSetDefault(aDef.mParticleDuration, 100.0f);
    FloatTrackSetDefault(aDef.mLaunchSpeed, 0.0f);
    FloatTrackSetDefault(aDef.mSystemRed, 1.0f);
    FloatTrackSetDefault(aDef.mSystemGreen, 1.0f);
    FloatTrackSetDefault(aDef.mSystemBlue, 1.0f);
    FloatTrackSetDefault(aDef.mSystemAlpha, 1.0f);
    FloatTrackSetDefault(aDef.mSystemBrightness, 1.0f);
    FloatTrackSetDefault(aDef.mLaunchAngle, 0.0f);
    FloatTrackSetDefault(aDef.mCrossFadeDuration, 0.0f);
    FloatTrackSetDefault(aDef.mParticleRed, 1.0f);
    FloatTrackSetDefault(aDef.mParticleGreen, 1.0f);
    FloatTrackSetDefault(aDef.mParticleBlue, 1.0f);
    FloatTrackSetDefault(aDef.mParticleAlpha, 1.0f);
    FloatTrackSetDefault(aDef.mParticleBrightness, 1.0f);
    FloatTrackSetDefault(aDef.mParticleSpinAngle, 0.0f);
    FloatTrackSetDefault(aDef.mParticleSpinSpeed, 0.0f);
    FloatTrackSetDefault(aDef.mParticleScale, 1.0f);
    FloatTrackSetDefault(aDef.mParticleStretch, 1.0f);
    FloatTrackSetDefault(aDef.mCollisionReflect, 0.0f);
    FloatTrackSetDefault(aDef.mCollisionSpin, 0.0f);
    FloatTrackSetDefault(aDef.mClipTop, 0.0f);
    FloatTrackSetDefault(aDef.mClipBottom, 0.0f);
    FloatTrackSetDefault(aDef.mClipLeft, 0.0f);
    FloatTrackSetDefault(aDef.mClipRight, 0.0f);
    FloatTrackSetDefault(aDef.mAnimationRate, 0.0f);
  }
  return true;
}

void TodParticleLoadDefinitions(std::span<ParticleParams> theParticleParams) {
  TodHesitationBracket const aHesitiation("TodParticleLoadDefinitions");
  TOD_ASSERT(gParticleParamArray.empty() && gParticleDefArray.empty());
  gParticleParamArray = theParticleParams;
  gParticleDefArray.resize(theParticleParams.size());

  for (size_t i = 0; i < gParticleParamArray.size(); i++) {
    const ParticleParams &aParticleParams = gParticleParamArray[i];
    TOD_ASSERT(static_cast<size_t>(aParticleParams.mParticleEffect) == i);
    if (!TodParticleLoadADef(&gParticleDefArray[i], aParticleParams.mParticleFileName)) {
      std::string aBuf;
      aBuf = std::format("Failed to load particle '{}'", aParticleParams.mParticleFileName);
      TodErrorMessageBox(aBuf, "[TodLib] - Particle Error");
    }
  }
}

void TodParticleFreeDefinitions() {
  for (TodParticleDefinition &aDef : gParticleDefArray) {
    DefinitionFreeMap(&PARTICLE_DEF_MAP, &aDef);
  }
  gParticleDefArray.clear();
  gParticleParamArray = {};
}

TodParticleSystem::~TodParticleSystem() {
  ParticleSystemDie();
}

void TodParticleSystem::TodParticleInitializeFromDef(
    float theX, float theY, int theRenderOrder, TodParticleDefinition *theDefinition, ParticleEffect theEffectType) {
  TOD_ASSERT(mParticleHolder);
  mParticleDef = theDefinition;
  mEffectType = theEffectType;
  mRenderOrder = theRenderOrder;

  for (int i = 0; i < theDefinition->mEmitterDefCount; i++) {
    TodEmitterDefinition &aDef = theDefinition->mEmitterDefs[i];
    if (!FloatTrackIsSet(aDef.mCrossFadeDuration)) {
      if (TestBit(aDef.mParticleFlags, static_cast<int>(ParticleFlags::PARTICLE_DIE_IF_OVERLOADED)) &&
          mParticleHolder->IsOverLoaded()) {
        ParticleSystemDie();
        break;
      }
      TodParticleEmitter *aEmitter = mParticleHolder->mEmitters.DataArrayAlloc();
      aEmitter->TodEmitterInitialize(theX, theY, this, &aDef);
      mEmitterList.push_back(mParticleHolder->mEmitters.DataArrayGetID(aEmitter));
    }
  }
}

void TodParticleEmitter::TodEmitterInitialize(float theX,
                                              float theY,
                                              TodParticleSystem *theSystem,
                                              TodEmitterDefinition *theEmitterDef) {
  mSystemCenter.x = theX;
  mSystemCenter.y = theY;
  mParticleSystem = theSystem;
  mEmitterDef = theEmitterDef;

  if (FloatTrackIsSet(mEmitterDef->mSystemDuration)) {
    mSystemDuration = static_cast<int>(FloatTrackEvaluate(mEmitterDef->mSystemDuration, 0.0f, Sexy::Rand(1.0f)));
  } else {
    mSystemDuration = static_cast<int>(FloatTrackEvaluate(mEmitterDef->mParticleDuration, 0.0f, 1.0f));
  }
  mSystemDuration = std::max(1, mSystemDuration);

  for (int i = 0; i < std::min(mEmitterDef->mSystemFieldCount, MAX_PARTICLE_FIELDS); i++) {
    mSystemFieldInterp[i][0] = Sexy::Rand(1.0f);
    mSystemFieldInterp[i][1] = Sexy::Rand(1.0f);
  }
  for (int j = 0; j < 10; j++) {
    mTrackInterp[j] = Sexy::Rand(1.0f);
  }

  Update();
}

void TodParticleSystem::ParticleSystemDie() {
  for (ParticleEmitterID const anId : mEmitterList) {
    TodParticleEmitter *aEmitter = mParticleHolder->mEmitters.DataArrayGet(static_cast<ParticleEmitterID>(static_cast<unsigned int>(anId)));
    aEmitter->DeleteAll();
    mParticleHolder->mEmitters.DataArrayFree(aEmitter);
  }
  mEmitterList.clear();
  mDead = true;
}

TodParticle *TodParticleEmitter::SpawnParticle(int theIndex, int theSpawnCount) {
  auto &aDataArray = mParticleSystem->mParticleHolder->mParticles;
  if (aDataArray.mSize == aDataArray.mMaxSize) {
    TodTraceWithoutSpamming("[TodLib] - Too many particles '{}'\n", mEmitterDef->mName);
    return nullptr;
  }

  TodParticle *aParticle = aDataArray.DataArrayAlloc();
  TOD_ASSERT(mEmitterDef->mParticleFieldCount <= MAX_PARTICLE_FIELDS);
  for (int i = 0; i < std::min(mEmitterDef->mParticleFieldCount, MAX_PARTICLE_FIELDS); i++) {
    aParticle->mParticleFieldInterp[i][0] = Sexy::Rand(1.0f);
    aParticle->mParticleFieldInterp[i][1] = Sexy::Rand(1.0f);
  }
  for (int i = 0; i < static_cast<int>(ParticleTracks::NUM_PARTICLE_TRACKS); i++) {
    aParticle->mParticleInterp[i] = Sexy::Rand(1.0f);
  }

  float const aParticleDurationInterp = Sexy::Rand(1.0f);
  float const aLaunchSpeedInterp = Sexy::Rand(1.0f);
  float const aEmitterOffsetXInterp = Sexy::Rand(1.0f);
  float const aEmitterOffsetYInterp = Sexy::Rand(1.0f);
  aParticle->mParticleDuration =
      static_cast<int>(FloatTrackEvaluate(mEmitterDef->mParticleDuration, mSystemTimeValue, aParticleDurationInterp));
  aParticle->mParticleDuration = std::max(1, aParticle->mParticleDuration);
  aParticle->mParticleAge = 0;
  aParticle->mParticleEmitter = this;
  aParticle->mParticleTimeValue = -1.0f;
  aParticle->mParticleLastTimeValue = -1.0f;
  if (TestBit(mEmitterDef->mParticleFlags, static_cast<int>(ParticleFlags::PARTICLE_RANDOM_START_TIME))) {
    aParticle->mParticleAge = Sexy::Rand(aParticle->mParticleDuration);
  }
  float const aLaunchSpeed = FloatTrackEvaluate(mEmitterDef->mLaunchSpeed, mSystemTimeValue, aLaunchSpeedInterp) * 0.01f;
  float const aLaunchAngleInterp = Sexy::Rand(1.0f);

  float aLaunchAngle = 0.0f;
  if (mEmitterDef->mEmitterType == EmitterType::EMITTER_CIRCLE_PATH) {
    aLaunchAngle = FloatTrackEvaluate(mEmitterDef->mEmitterPath,
                                      mSystemTimeValue,
                                      mTrackInterp[ParticleSystemTracks::TRACK_EMITTER_PATH]) *
                   2.0f * std::numbers::pi_v<float>;
    aLaunchAngle += DegreesToRadians(FloatTrackEvaluate(mEmitterDef->mLaunchAngle, mSystemTimeValue, aLaunchAngleInterp));
  } else if (mEmitterDef->mEmitterType == EmitterType::EMITTER_CIRCLE_EVEN_SPACING) {
    aLaunchAngle = 2.0f * std::numbers::pi_v<float> * theIndex / theSpawnCount +
                   DegreesToRadians(FloatTrackEvaluate(mEmitterDef->mLaunchAngle, mSystemTimeValue, aLaunchAngleInterp));
  } else if (FloatTrackIsConstantZero(mEmitterDef->mLaunchAngle)) {
    aLaunchAngle = Sexy::Rand(2.0f * std::numbers::pi_v<float>);
  } else {
    aLaunchAngle = DegreesToRadians(FloatTrackEvaluate(mEmitterDef->mLaunchAngle, mSystemTimeValue, aLaunchAngleInterp));
  }

  float const aSinLaunch = sinf(aLaunchAngle);
  float const aCosLaunch = cosf(aLaunchAngle);
  float aPosX = 0.0f;
  float aPosY = 0.0f;
  switch (mEmitterDef->mEmitterType) {
  case EmitterType::EMITTER_CIRCLE:
  case EmitterType::EMITTER_CIRCLE_PATH:
  case EmitterType::EMITTER_CIRCLE_EVEN_SPACING: {
    float const aEmitterRadiusInterp = Sexy::Rand(1.0f);
    float const aRadius = FloatTrackEvaluate(mEmitterDef->mEmitterRadius, mSystemTimeValue, aEmitterRadiusInterp);
    aPosX = aSinLaunch * aRadius;
    aPosY = aCosLaunch * aRadius;
    break;
  }
  case EmitterType::EMITTER_BOX: {
    float const aEmitterBoxXInterp = Sexy::Rand(1.0f);
    float const aEmitterBoxYInterp = Sexy::Rand(1.0f);
    aPosX = FloatTrackEvaluate(mEmitterDef->mEmitterBoxX, mSystemTimeValue, aEmitterBoxXInterp);
    aPosY = FloatTrackEvaluate(mEmitterDef->mEmitterBoxY, mSystemTimeValue, aEmitterBoxYInterp);
    break;
  }
  case EmitterType::EMITTER_BOX_PATH: {
    float const aEmitterPathPosition = FloatTrackEvaluate(
        mEmitterDef->mEmitterPath, mSystemTimeValue, mTrackInterp[ParticleSystemTracks::TRACK_EMITTER_PATH]);
    float const aMinX = FloatTrackEvaluate(mEmitterDef->mEmitterBoxX, mSystemTimeValue, 0.0f);
    float const aMaxX = FloatTrackEvaluate(mEmitterDef->mEmitterBoxX, mSystemTimeValue, 1.0f);
    float const aMinY = FloatTrackEvaluate(mEmitterDef->mEmitterBoxY, mSystemTimeValue, 0.0f);
    float const aMaxY = FloatTrackEvaluate(mEmitterDef->mEmitterBoxY, mSystemTimeValue, 1.0f);
    float const aDistanceX = aMaxX - aMinX;
    float const aDistanceY = aMaxY - aMinY;
    float const aPathPos =
        aEmitterPathPosition * (aDistanceY + aDistanceX + aDistanceY + aDistanceX);
    if (aPathPos < aDistanceY) {
      aPosX = aMinX;
      aPosY = aMinY + aPathPos;
    } else if (aPathPos < aDistanceY + aDistanceX) {
      aPosX = aMinX + (aPathPos - aDistanceY);
      aPosY = aMaxY;
    } else if (aPathPos < aDistanceY + aDistanceX + aDistanceY) {
      aPosX = aMaxX;
      aPosY = aMaxY - (aPathPos - aDistanceY - aDistanceX);
    } else {
      aPosX = aMaxX - (aPathPos - aDistanceY - aDistanceX - aDistanceY);
      aPosY = aMinY;
    }
    break;
  }
  default:
    TOD_ASSERT(false);
    break;
  }
  float const aEmitterSkewXInterp = Sexy::Rand(1.0f);
  float const aEmitterSkewYInterp = Sexy::Rand(1.0f);
  float const aSkewX = FloatTrackEvaluate(mEmitterDef->mEmitterSkewX, mSystemTimeValue, aEmitterSkewXInterp);
  float const aSkewY = FloatTrackEvaluate(mEmitterDef->mEmitterSkewY, mSystemTimeValue, aEmitterSkewYInterp);
  aParticle->mPosition.x = mSystemCenter.x + aPosX + aPosY * aSkewX;
  aParticle->mPosition.y = mSystemCenter.y + aPosY + aPosX * aSkewY;
  aParticle->mVelocity.x = aSinLaunch * aLaunchSpeed;
  aParticle->mVelocity.y = aCosLaunch * aLaunchSpeed;
  aParticle->mPosition.x += FloatTrackEvaluate(
      mEmitterDef->mEmitterOffsetX, mSystemTimeValue, aEmitterOffsetXInterp);
  aParticle->mPosition.y += FloatTrackEvaluate(
      mEmitterDef->mEmitterOffsetY, mSystemTimeValue, aEmitterOffsetYInterp);

  aParticle->mAnimationTimeValue = 0.0f;
  if ((mEmitterDef->mAnimated != 0) || FloatTrackIsSet(mEmitterDef->mAnimationRate)) {
    aParticle->mImageFrame = 0;
  } else {
    aParticle->mImageFrame =
        Sexy::Rand(mEmitterDef->mImageFrames);
  }

  if (TestBit(mEmitterDef->mParticleFlags, static_cast<int>(ParticleFlags::PARTICLE_RANDOM_LAUNCH_SPIN))) {
    aParticle->mSpinPosition = Sexy::Rand(2.0f * std::numbers::pi_v<float>);
  } else if (TestBit(mEmitterDef->mParticleFlags, static_cast<int>(ParticleFlags::PARTICLE_ALIGN_LAUNCH_SPIN))) {
    aParticle->mSpinPosition = aLaunchAngle;
  } else {
    aParticle->mSpinPosition = 0.0f;
  }
  aParticle->mSpinVelocity = 0.0f;
  aParticle->mCrossFadeDuration = 0;
  aParticle->mCrossFadeParticleID = ParticleID::PARTICLEID_NULL;

  ParticleID const aParticleID = aDataArray.DataArrayGetID(aParticle);
  mParticleList.push_front(aParticleID);
  mParticlesSpawned++;
  UpdateParticle(aParticle);
  return aParticle;
}

float TodParticleEmitter::ParticleTrackEvaluate(FloatParameterTrack &theTrack,
                                                TodParticle *theParticle,
                                                ParticleTracks theParticleTrack) {
  int const aTrackIdx = static_cast<int>(theParticleTrack);
  if (theParticle == nullptr || aTrackIdx < 0 || aTrackIdx >= static_cast<int>(std::size(theParticle->mParticleInterp))) {
    return 0.0f;
  }
  return FloatTrackEvaluate(
      theTrack, theParticle->mParticleTimeValue, theParticle->mParticleInterp[aTrackIdx]);
}

void TodParticleEmitter::UpdateParticleField(TodParticle *theParticle,
                                             ParticleField *theParticleField,
                                             float theParticleTimeValue,
                                             int theFieldIndex) const {
  TOD_ASSERT(theFieldIndex >= 0 && theFieldIndex < MAX_PARTICLE_FIELDS);
  if (theParticle == nullptr || theParticleField == nullptr || theFieldIndex < 0 || theFieldIndex >= MAX_PARTICLE_FIELDS) {
    return;
  }
  float const aInterpX = theParticle->mParticleFieldInterp[theFieldIndex][0];
  float const aInterpY = theParticle->mParticleFieldInterp[theFieldIndex][1];
  float const x = FloatTrackEvaluate(theParticleField->mX, theParticleTimeValue, aInterpX);
  float const y = FloatTrackEvaluate(theParticleField->mY, theParticleTimeValue, aInterpY);

  switch (theParticleField->mFieldType) {
  case ParticleFieldType::FIELD_INVALID:
    break;
  case ParticleFieldType::FIELD_FRICTION:
    theParticle->mVelocity.x *= 1 - x;
    theParticle->mVelocity.y *= 1 - y;
    break;
  case ParticleFieldType::FIELD_ACCELERATION:
    theParticle->mVelocity.x += 0.01f * x;
    theParticle->mVelocity.y += 0.01f * y;
    break;
  case ParticleFieldType::FIELD_ATTRACTOR: {
    float const aDiffX = x - (theParticle->mPosition.x - mSystemCenter.x);
    float const aDiffY = y - (theParticle->mPosition.y - mSystemCenter.y);

    theParticle->mVelocity.x += 0.01f * aDiffX;
    theParticle->mVelocity.y += 0.01f * aDiffY;
    break;
  }
  case ParticleFieldType::FIELD_MAX_VELOCITY:
    theParticle->mVelocity.x = ClampFloat(theParticle->mVelocity.x, -x, x);
    theParticle->mVelocity.y = ClampFloat(theParticle->mVelocity.y, -y, y);
    break;
  case ParticleFieldType::FIELD_VELOCITY:
    theParticle->mPosition.x += 0.01 * x;
    theParticle->mPosition.y += 0.01 * y;
    break;
  case ParticleFieldType::FIELD_POSITION: {
    float const aLastX =
        FloatTrackEvaluateFromLastTime(theParticleField->mX, theParticle->mParticleLastTimeValue, aInterpX);
    float const aLastY =
        FloatTrackEvaluateFromLastTime(theParticleField->mY, theParticle->mParticleLastTimeValue, aInterpY);
    theParticle->mPosition.x += x - aLastX;
    theParticle->mPosition.y += y - aLastY;
    break;
  }
  case ParticleFieldType::FIELD_GROUND_CONSTRAINT:
    if (theParticle->mPosition.y > mSystemCenter.y + y) {
      theParticle->mPosition.y = mSystemCenter.y + y;
      float const aCollisionReflect =
          FloatTrackEvaluate(mEmitterDef->mCollisionReflect,
                             theParticleTimeValue,
                             theParticle->mParticleInterp[ParticleTracks::TRACK_PARTICLE_COLLISION_REFLECT]);
      float const aCollisionSpin =
          FloatTrackEvaluate(mEmitterDef->mCollisionSpin,
                             theParticleTimeValue,
                             theParticle->mParticleInterp[ParticleTracks::TRACK_PARTICLE_COLLISION_SPIN]) /
          1000.0f;
      theParticle->mSpinVelocity = theParticle->mVelocity.y * aCollisionSpin;
      theParticle->mVelocity.x *= aCollisionReflect;
      theParticle->mVelocity.y *= -aCollisionReflect;
    }
    break;
  case ParticleFieldType::FIELD_SHAKE: {
    auto const aShakeRand = [](uint32_t &theState) -> float {
      theState = theState * 214013u + 2531011u;
      return static_cast<float>((theState >> 16U) & 0x7FFFu) * (2.0f / 32767.0f) - 1.0f;
    };
    float const aLastX =
        FloatTrackEvaluateFromLastTime(theParticleField->mX, theParticle->mParticleLastTimeValue, aInterpX);
    float const aLastY =
        FloatTrackEvaluateFromLastTime(theParticleField->mY, theParticle->mParticleLastTimeValue, aInterpY);
    int aLastRandSeed = theParticle->mParticleAge - 1;
    if (aLastRandSeed == -1) {
      aLastRandSeed = theParticle->mParticleDuration - 1;
    }
    uint32_t aStatePrev = static_cast<uint32_t>(aLastRandSeed) * theParticle->mPoolId;
    theParticle->mPosition.x -= aLastX * aShakeRand(aStatePrev);
    theParticle->mPosition.y -= aLastY * aShakeRand(aStatePrev);
    uint32_t aStateCur = static_cast<uint32_t>(theParticle->mParticleAge) * theParticle->mPoolId;
    theParticle->mPosition.x += x * aShakeRand(aStateCur);
    theParticle->mPosition.y += y * aShakeRand(aStateCur);
    break;
  }
  case ParticleFieldType::FIELD_CIRCLE: {
    glm::vec2 const aToCenter = theParticle->mPosition - mSystemCenter;
    float const aRadius = glm::length(aToCenter);
    if (aRadius > 0.0f) {
      float const aScale = 0.01f * (x + aRadius * y) / aRadius;
      theParticle->mPosition.x += -aToCenter.y * aScale;
      theParticle->mPosition.y += aToCenter.x * aScale;
    }
    break;
  }
  case ParticleFieldType::FIELD_AWAY: {
    glm::vec2 const aToCenter = theParticle->mPosition - mSystemCenter;
    float const aRadius = glm::length(aToCenter);
    if (aRadius > 0.0f) {
      float const aScale = 0.01f * (x + aRadius * y) / aRadius;
      theParticle->mPosition.x += aToCenter.x * aScale;
      theParticle->mPosition.y += aToCenter.y * aScale;
    }
    break;
  }
  default:
    TOD_ASSERT(0);
    break;
  }
}

float TodParticleEmitter::SystemTrackEvaluate(FloatParameterTrack &theTrack, ParticleSystemTracks theSystemTrack) {
  int const aTrackIdx = static_cast<int>(theSystemTrack);
  if (aTrackIdx < 0 || aTrackIdx >= static_cast<int>(std::size(mTrackInterp))) {
    return 0.0f;
  }
  return FloatTrackEvaluate(theTrack, mSystemTimeValue, mTrackInterp[aTrackIdx]);
}

void TodParticleEmitter::UpdateSystemField(ParticleField *theParticleField,
                                           float theParticleTimeValue,
                                           int theFieldIndex) {
  TOD_ASSERT(theFieldIndex >= 0 && theFieldIndex < MAX_PARTICLE_FIELDS);
  if (theParticleField == nullptr || theFieldIndex < 0 || theFieldIndex >= MAX_PARTICLE_FIELDS) {
    return;
  }
  float const aInterpX = mSystemFieldInterp[theFieldIndex][0];
  float const aInterpY = mSystemFieldInterp[theFieldIndex][1];
  float const x = FloatTrackEvaluate(theParticleField->mX, theParticleTimeValue, aInterpX);
  float const y = FloatTrackEvaluate(theParticleField->mY, theParticleTimeValue, aInterpY);

  if (theParticleField->mFieldType == ParticleFieldType::FIELD_SYSTEM_POSITION) {
    float const aLastX = FloatTrackEvaluateFromLastTime(theParticleField->mX, mSystemLastTimeValue, aInterpX);
    float const aLastY = FloatTrackEvaluateFromLastTime(theParticleField->mY, mSystemLastTimeValue, aInterpY);
    mSystemCenter.x += x - aLastX;
    mSystemCenter.y += y - aLastY;
  } else {
    TOD_ASSERT(false);
  }
}

bool TodParticleEmitter::CrossFadeParticleToName(TodParticle *theParticle, const char *theEmitterName) {
  TodEmitterDefinition *aDef = mParticleSystem->FindEmitterDefByName(theEmitterName);
  if (aDef == nullptr) {
    TodTrace("[TodLib] - Can't find emitter to cross fade: {}\n", theEmitterName);
    return false;
  }
  if (mParticleSystem->mParticleHolder->mEmitters.mSize == mParticleSystem->mParticleHolder->mEmitters.mMaxSize) {
    TodTrace("[TodLib] - Too many emitters to cross fade\n");
    return false;
  }

  TodParticleEmitter *aEmitter = mParticleSystem->mParticleHolder->mEmitters.DataArrayAlloc();
  aEmitter->TodEmitterInitialize(mSystemCenter.x, mSystemCenter.y, mParticleSystem, aDef);
  ParticleEmitterID const aEmitterID =
      mParticleSystem->mParticleHolder->mEmitters.DataArrayGetID(aEmitter);
  mParticleSystem->mEmitterList.push_back(aEmitterID);
  return CrossFadeParticle(theParticle, aEmitter);
}

bool TodParticleEmitter::UpdateParticle(TodParticle *theParticle) {
  if (theParticle->mParticleAge >= theParticle->mParticleDuration) {
    if (TestBit(mEmitterDef->mParticleFlags, static_cast<int>(ParticleFlags::PARTICLE_PARTICLE_LOOPS))) {
      theParticle->mParticleAge = 0;
    } else if (theParticle->mCrossFadeDuration > 0) {
      theParticle->mParticleAge = theParticle->mParticleDuration - 1;
    } else if (*mEmitterDef->mOnDuration == '\0' ||
               !CrossFadeParticleToName(theParticle, mEmitterDef->mOnDuration)) {
      return false;
    }
  }
  if (theParticle->mCrossFadeParticleID != ParticleID::PARTICLEID_NULL &&
      mParticleSystem->mParticleHolder->mParticles.DataArrayTryToGet(theParticle->mCrossFadeParticleID) == nullptr) {
    return false;
  }

  theParticle->mParticleTimeValue =
      (theParticle->mParticleDuration > 1) ? (theParticle->mParticleAge / static_cast<float>(theParticle->mParticleDuration - 1)) : 0.0f;
  for (int i = 0; i < std::min(mEmitterDef->mParticleFieldCount, MAX_PARTICLE_FIELDS); i++) {
    UpdateParticleField(theParticle, &mEmitterDef->mParticleFields[i], theParticle->mParticleTimeValue, i);
  }
  theParticle->mPosition += theParticle->mVelocity;
  float const aSpinSpeed =
      ParticleTrackEvaluate(mEmitterDef->mParticleSpinSpeed, theParticle, ParticleTracks::TRACK_PARTICLE_SPIN_SPEED) *
      0.01;
  float const aSpinAngle =
      ParticleTrackEvaluate(mEmitterDef->mParticleSpinAngle, theParticle, ParticleTracks::TRACK_PARTICLE_SPIN_ANGLE);
  float const aLastSpinAngle =
      FloatTrackEvaluateFromLastTime(mEmitterDef->mParticleSpinAngle,
                                     theParticle->mParticleLastTimeValue,
                                     theParticle->mParticleInterp[ParticleTracks::TRACK_PARTICLE_SPIN_ANGLE]);
  theParticle->mSpinPosition +=
      DegreesToRadians(aSpinSpeed + aSpinAngle - aLastSpinAngle) + theParticle->mSpinVelocity;

  if (FloatTrackIsSet(mEmitterDef->mAnimationRate)) {
    float const aAnimTime = ParticleTrackEvaluate(
                                mEmitterDef->mAnimationRate, theParticle, ParticleTracks::TRACK_PARTICLE_ANIMATION_RATE) *
                            0.01;
    theParticle->mAnimationTimeValue += aAnimTime;
    while (theParticle->mAnimationTimeValue >= 1.0f) {
      theParticle->mAnimationTimeValue -= 1.0f;
    }
    while (theParticle->mAnimationTimeValue < 0.0f) {
      theParticle->mAnimationTimeValue += 1.0f;
    }
  }

  theParticle->mParticleAge++;
  theParticle->mParticleLastTimeValue = theParticle->mParticleTimeValue;
  return true;
}

void TodParticleEmitter::UpdateSpawning() {
  TodParticleEmitter *aCrossFadeEmitter =
      mParticleSystem->mParticleHolder->mEmitters.DataArrayTryToGet(static_cast<ParticleEmitterID>(static_cast<unsigned int>(mCrossFadeEmitterID)));
  TodParticleEmitter *aSpawningEmitter =
      !aCrossFadeEmitter ? this : aCrossFadeEmitter;
  mSpawnAccum += aSpawningEmitter->SystemTrackEvaluate(aSpawningEmitter->mEmitterDef->mSpawnRate, ParticleSystemTracks::TRACK_SPAWN_RATE) * 0.01;
  int aSpawnCount = static_cast<int>(mSpawnAccum);
  mSpawnAccum -= aSpawnCount;

  int const aSpawnMinActive = static_cast<int>(aSpawningEmitter->SystemTrackEvaluate(aSpawningEmitter->mEmitterDef->mSpawnMinActive,
                                                                                     ParticleSystemTracks::TRACK_SPAWN_MIN_ACTIVE));
  if (aSpawnMinActive >= 0 && aSpawnCount < aSpawnMinActive - static_cast<int>(mParticleList.size())) {
    aSpawnCount = aSpawnMinActive - static_cast<int>(mParticleList.size());
  }
  int const aSpawnMaxActive = static_cast<int>(aSpawningEmitter->SystemTrackEvaluate(aSpawningEmitter->mEmitterDef->mSpawnMaxActive,
                                                                                     ParticleSystemTracks::TRACK_SPAWN_MAX_ACTIVE));
  if (aSpawnMaxActive >= 0 && aSpawnCount > aSpawnMaxActive - static_cast<int>(mParticleList.size())) {
    aSpawnCount = aSpawnMaxActive - static_cast<int>(mParticleList.size());
  }
  if (FloatTrackIsSet(aSpawningEmitter->mEmitterDef->mSpawnMaxLaunched)) {
    int const aSpawnMaxLaunched = static_cast<int>(aSpawningEmitter->SystemTrackEvaluate(aSpawningEmitter->mEmitterDef->mSpawnMaxLaunched,
                                                                                         ParticleSystemTracks::TRACK_SPAWN_MAX_LAUNCHED));
    aSpawnCount = std::min(aSpawnCount, aSpawnMaxLaunched - mParticlesSpawned);
  }

  for (int i = 0; i < aSpawnCount; i++) {
    TodParticle *aParticle = SpawnParticle(i, aSpawnCount);
    if (aParticle != nullptr && aCrossFadeEmitter != nullptr) {
      CrossFadeParticle(aParticle, aCrossFadeEmitter);
    }
  }
}

void TodParticleEmitter::DeleteNonCrossFading() {
  for (auto aNode = mParticleList.begin(); aNode != mParticleList.end();) {
    auto const aNextNode = std::next(aNode);
    TodParticle *aParticle = mParticleSystem->mParticleHolder->mParticles.DataArrayGet(static_cast<ParticleID>(static_cast<unsigned int>(*aNode)));
    if (aParticle->mCrossFadeDuration <= 0) {
      TodParticle *aCrossFadeParticle =
          mParticleSystem->mParticleHolder->mParticles.DataArrayTryToGet(static_cast<ParticleID>(static_cast<unsigned int>(aParticle->mCrossFadeParticleID)));
      if (aCrossFadeParticle != nullptr) {
        aCrossFadeParticle->mParticleEmitter->DeleteParticle(aCrossFadeParticle);
        aParticle->mCrossFadeParticleID = ParticleID::PARTICLEID_NULL;
      }
      mParticleList.erase(aNode);
      mParticleSystem->mParticleHolder->mParticles.DataArrayFree(aParticle);
    }
    aNode = aNextNode;
  }
}

void TodParticleEmitter::DeleteAll() {
  while (!mParticleList.empty()) {
    ParticleID const anId = mParticleList.front();
    mParticleList.pop_front();
    auto &aDataArray = mParticleSystem->mParticleHolder->mParticles;
    aDataArray.DataArrayFree(aDataArray.DataArrayGet(anId));
  }
}

void TodParticleSystem::Update() {
  if (!mDontUpdate) {
    bool aEmitterAlive = false;
    for (ParticleEmitterID const anId : mEmitterList) {
      TodParticleEmitter *aEmitter = mParticleHolder->mEmitters.DataArrayGet(static_cast<ParticleEmitterID>(static_cast<unsigned int>(anId)));
      aEmitter->Update();
      if ((FloatTrackIsSet(aEmitter->mEmitterDef->mCrossFadeDuration) && !aEmitter->mParticleList.empty()) ||
          !aEmitter->mDead) {
        aEmitterAlive = true;
      }
    }
    if (!aEmitterAlive) {
      mDead = true;
    }
  }
}

bool TodParticleEmitter::CrossFadeParticle(TodParticle *theParticle, TodParticleEmitter *theToEmitter) {
  if (theParticle->mCrossFadeDuration > 0) {
    TodTrace("[TodLib] - We don't support cross fading more than one at a time\n");
    return false;
  }
  if (!FloatTrackIsSet(theToEmitter->mEmitterDef->mCrossFadeDuration)) {
    TodTrace("[TodLib] - Can't cross fade to emitter that doesn't have CrossFadeDuration");
    return false;
  }
  TOD_ASSERT(theToEmitter != this);

  TodParticle *aToParticle = theToEmitter->SpawnParticle(0, 1);
  if (aToParticle == nullptr) {
    return false;
  }
  if (mEmitterCrossFadeCountDown > 0) {
    theParticle->mCrossFadeDuration =
        mEmitterCrossFadeCountDown;
  } else {
    float const aCrossFadeDurationInterp = Sexy::Rand(1.0f);
    int const aCrossFadeDuration = static_cast<int>(FloatTrackEvaluate(
        theToEmitter->mEmitterDef->mCrossFadeDuration, mSystemTimeValue, aCrossFadeDurationInterp));
    theParticle->mCrossFadeDuration = std::max(1, aCrossFadeDuration);
  }
  if (!FloatTrackIsSet(theToEmitter->mEmitterDef->mParticleDuration)) {
    aToParticle->mParticleDuration = theParticle->mCrossFadeDuration;
  }
  aToParticle->mCrossFadeParticleID = mParticleSystem->mParticleHolder->mParticles.DataArrayGetID(theParticle);
  return true;
}

void TodParticleEmitter::DeleteParticle(TodParticle *theParticle) {
  TodParticle *aCrossFadeParticle =
      mParticleSystem->mParticleHolder->mParticles.DataArrayTryToGet(static_cast<ParticleID>(static_cast<unsigned int>(theParticle->mCrossFadeParticleID)));
  if (aCrossFadeParticle != nullptr) {
    aCrossFadeParticle->mParticleEmitter->DeleteParticle(aCrossFadeParticle);
    theParticle->mCrossFadeParticleID = ParticleID::PARTICLEID_NULL;
  }

  ParticleID const aParticleID = mParticleSystem->mParticleHolder->mParticles.DataArrayGetID(theParticle);
  mParticleList.erase(std::ranges::find(mParticleList, aParticleID));
  mParticleSystem->mParticleHolder->mParticles.DataArrayFree(theParticle);
}

void TodParticleEmitter::Update() {
  if (mDead) {
    return;
  }

  mSystemAge++;
  bool aDie = false;
  if (mSystemAge >= mSystemDuration) {
    if (TestBit(mEmitterDef->mParticleFlags, static_cast<unsigned int>(ParticleFlags::PARTICLE_SYSTEM_LOOPS))) {
      mSystemAge = 0;
    } else {
      mSystemAge = mSystemDuration - 1;
      aDie = true;
    }
  }

  if (mEmitterCrossFadeCountDown > 0) {
    mEmitterCrossFadeCountDown--;
    if (mEmitterCrossFadeCountDown == 0) {
      aDie = true;
    }
  }
  if (mCrossFadeEmitterID != ParticleEmitterID::PARTICLEEMITTERID_NULL) {
    TodParticleEmitter const *aCrossFadeEmitter =
        mParticleSystem->mParticleHolder->mEmitters.DataArrayTryToGet(mCrossFadeEmitterID);
    if (aCrossFadeEmitter == nullptr || aCrossFadeEmitter->mDead) {
      aDie = true;
    }
  }

  mSystemTimeValue = (mSystemDuration > 1) ? (mSystemAge / static_cast<float>(mSystemDuration - 1)) : 0.0f;
  for (int i = 0; i < std::min(mEmitterDef->mSystemFieldCount, MAX_PARTICLE_FIELDS); i++) {
    UpdateSystemField(&mEmitterDef->mSystemFields[i], mSystemTimeValue, i);
  }
  for (auto aNode = mParticleList.begin(); aNode != mParticleList.end();) {
    auto const aNextNode = std::next(aNode);
    TodParticle *aParticle = mParticleSystem->mParticleHolder->mParticles.DataArrayGet(static_cast<ParticleID>(static_cast<unsigned int>(*aNode)));
    if (!UpdateParticle(aParticle)) {
      TodParticle *aCrossFadeParticle =
          mParticleSystem->mParticleHolder->mParticles.DataArrayTryToGet(static_cast<ParticleID>(static_cast<unsigned int>(aParticle->mCrossFadeParticleID)));
      if (aCrossFadeParticle != nullptr) {
        aCrossFadeParticle->mParticleEmitter->DeleteParticle(aCrossFadeParticle);
        aParticle->mCrossFadeParticleID = ParticleID::PARTICLEID_NULL;
      }
      mParticleList.erase(aNode);
      mParticleSystem->mParticleHolder->mParticles.DataArrayFree(aParticle);
    }
    aNode = aNextNode;
  }
  UpdateSpawning();

  if (aDie) {
    DeleteNonCrossFading();
    if (mParticleList.empty()) {
      mDead = true;
      return;
    }
  }
  mSystemLastTimeValue = mSystemTimeValue;
}

float CrossFadeLerp(float theFrom, float theTo, bool theFromIsSet, bool theToIsSet, float theFraction) {
  if (!theFromIsSet) {
    return theTo;
  }
  if (!theToIsSet) {
    return theFrom;
  }
  return theFrom + (theTo - theFrom) * theFraction;
}

bool TodParticleEmitter::GetRenderParams(TodParticle *theParticle, ParticleRenderParams *theParams) {
  TodParticleEmitter *aEmitter = theParticle->mParticleEmitter;
  TodEmitterDefinition *aDef = aEmitter->mEmitterDef;

  theParams->mRedIsSet = false;
  theParams->mRedIsSet |= FloatTrackIsSet(aDef->mSystemRed);
  theParams->mRedIsSet |= FloatTrackIsSet(aDef->mParticleRed);
  theParams->mRedIsSet |= aEmitter->mColorOverride.mRed != 255;
  theParams->mGreenIsSet = false;
  theParams->mGreenIsSet |= FloatTrackIsSet(aDef->mSystemGreen);
  theParams->mGreenIsSet |= FloatTrackIsSet(aDef->mParticleGreen);
  theParams->mGreenIsSet |= aEmitter->mColorOverride.mGreen != 255;
  theParams->mBlueIsSet = false;
  theParams->mBlueIsSet |= FloatTrackIsSet(aDef->mSystemBlue);
  theParams->mBlueIsSet |= FloatTrackIsSet(aDef->mParticleBlue);
  theParams->mBlueIsSet |= aEmitter->mColorOverride.mBlue != 255;
  theParams->mAlphaIsSet = false;
  theParams->mAlphaIsSet |= FloatTrackIsSet(aDef->mSystemAlpha);
  theParams->mAlphaIsSet |= FloatTrackIsSet(aDef->mParticleAlpha);
  theParams->mAlphaIsSet |= aEmitter->mColorOverride.mAlpha != 255;
  theParams->mParticleScaleIsSet = false;
  theParams->mParticleScaleIsSet |= FloatTrackIsSet(aDef->mParticleScale);
  theParams->mParticleScaleIsSet |= (aEmitter->mScaleOverride != 1.0f);
  theParams->mParticleStretchIsSet = FloatTrackIsSet(aDef->mParticleStretch);
  theParams->mSpinPositionIsSet = false;
  theParams->mSpinPositionIsSet |= FloatTrackIsSet(aDef->mParticleSpinSpeed);
  theParams->mSpinPositionIsSet |= FloatTrackIsSet(aDef->mParticleSpinAngle);
  theParams->mSpinPositionIsSet |= TestBit(aDef->mParticleFlags, static_cast<int>(ParticleFlags::PARTICLE_RANDOM_LAUNCH_SPIN));
  theParams->mSpinPositionIsSet |= TestBit(aDef->mParticleFlags, static_cast<int>(ParticleFlags::PARTICLE_ALIGN_LAUNCH_SPIN));
  theParams->mPositionIsSet = false;
  theParams->mPositionIsSet |= (aDef->mParticleFieldCount > 0.0f);
  theParams->mPositionIsSet |= FloatTrackIsSet(aDef->mEmitterRadius);
  theParams->mPositionIsSet |= FloatTrackIsSet(aDef->mEmitterOffsetX);
  theParams->mPositionIsSet |= FloatTrackIsSet(aDef->mEmitterOffsetY);
  theParams->mPositionIsSet |= FloatTrackIsSet(aDef->mEmitterBoxX);
  theParams->mPositionIsSet |= FloatTrackIsSet(aDef->mEmitterBoxY);

  float const aSystemRed = aEmitter->SystemTrackEvaluate(aDef->mSystemRed, ParticleSystemTracks::TRACK_SYSTEM_RED);
  float const aSystemGreen = aEmitter->SystemTrackEvaluate(aDef->mSystemGreen, ParticleSystemTracks::TRACK_SYSTEM_GREEN);
  float const aSystemBlue = aEmitter->SystemTrackEvaluate(aDef->mSystemBlue, ParticleSystemTracks::TRACK_SYSTEM_BLUE);
  float const aSystemAlpha = aEmitter->SystemTrackEvaluate(aDef->mSystemAlpha, ParticleSystemTracks::TRACK_SYSTEM_ALPHA);
  float const aSystemBrightness =
      aEmitter->SystemTrackEvaluate(aDef->mSystemBrightness, ParticleSystemTracks::TRACK_SYSTEM_BRIGHTNESS);
  float const aParticleRed =
      TodParticleEmitter::ParticleTrackEvaluate(aDef->mParticleRed, theParticle, ParticleTracks::TRACK_PARTICLE_RED);
  float const aParticleGreen =
      TodParticleEmitter::ParticleTrackEvaluate(aDef->mParticleGreen, theParticle, ParticleTracks::TRACK_PARTICLE_GREEN);
  float const aParticleBlue =
      TodParticleEmitter::ParticleTrackEvaluate(aDef->mParticleBlue, theParticle, ParticleTracks::TRACK_PARTICLE_BLUE);
  float const aParticleAlpha =
      TodParticleEmitter::ParticleTrackEvaluate(aDef->mParticleAlpha, theParticle, ParticleTracks::TRACK_PARTICLE_ALPHA);
  float const aParticleBrightness = TodParticleEmitter::ParticleTrackEvaluate(
      aDef->mParticleBrightness, theParticle, ParticleTracks::TRACK_PARTICLE_BRIGHTNESS);
  float const aBrightness = aParticleBrightness * aSystemBrightness;
  theParams->mRed = aParticleRed * aSystemRed * aEmitter->mColorOverride.mRed * aBrightness;
  theParams->mGreen = aParticleGreen * aSystemGreen * aEmitter->mColorOverride.mGreen * aBrightness;
  theParams->mBlue = aParticleBlue * aSystemBlue * aEmitter->mColorOverride.mBlue * aBrightness;
  theParams->mAlpha = aParticleAlpha * aSystemAlpha * aEmitter->mColorOverride.mAlpha;
  theParams->mPosX = theParticle->mPosition.x;
  theParams->mPosY = theParticle->mPosition.y;
  float const aParticleScale =
      TodParticleEmitter::ParticleTrackEvaluate(aDef->mParticleScale, theParticle, ParticleTracks::TRACK_PARTICLE_SCALE);
  theParams->mParticleStretch =
      TodParticleEmitter::ParticleTrackEvaluate(aDef->mParticleStretch, theParticle, ParticleTracks::TRACK_PARTICLE_STRETCH);
  theParams->mParticleScale = aParticleScale * aEmitter->mScaleOverride;
  theParams->mSpinPosition = theParticle->mSpinPosition;

  TodParticle *aCrossFadeParticle = aEmitter->mParticleSystem->mParticleHolder->mParticles.DataArrayTryToGet(
      static_cast<ParticleID>(static_cast<unsigned int>(theParticle->mCrossFadeParticleID)));
  if (aCrossFadeParticle != nullptr) {
    ParticleRenderParams aCrossFadeParams{};
    if (TodParticleEmitter::GetRenderParams(aCrossFadeParticle, &aCrossFadeParams)) {
      float const aFraction = (aCrossFadeParticle->mCrossFadeDuration > 1)
                                  ? (theParticle->mParticleAge / static_cast<float>(aCrossFadeParticle->mCrossFadeDuration - 1))
                                  : 1.0f;
      theParams->mRed = CrossFadeLerp(
          aCrossFadeParams.mRed, theParams->mRed, aCrossFadeParams.mRedIsSet, theParams->mRedIsSet, aFraction);
      theParams->mGreen = CrossFadeLerp(aCrossFadeParams.mGreen,
                                        theParams->mGreen,
                                        aCrossFadeParams.mGreenIsSet,
                                        theParams->mGreenIsSet,
                                        aFraction);
      theParams->mBlue = CrossFadeLerp(aCrossFadeParams.mBlue,
                                       theParams->mBlue,
                                       aCrossFadeParams.mBlueIsSet,
                                       theParams->mBlueIsSet,
                                       aFraction);
      theParams->mAlpha = CrossFadeLerp(aCrossFadeParams.mAlpha,
                                        theParams->mAlpha,
                                        aCrossFadeParams.mAlphaIsSet,
                                        theParams->mAlphaIsSet,
                                        aFraction);
      theParams->mParticleScale = CrossFadeLerp(aCrossFadeParams.mParticleScale,
                                                theParams->mParticleScale,
                                                aCrossFadeParams.mParticleScaleIsSet,
                                                theParams->mParticleScaleIsSet,
                                                aFraction);
      theParams->mParticleStretch = CrossFadeLerp(aCrossFadeParams.mParticleStretch,
                                                  theParams->mParticleStretch,
                                                  aCrossFadeParams.mParticleStretchIsSet,
                                                  theParams->mParticleStretchIsSet,
                                                  aFraction);
      theParams->mSpinPosition = CrossFadeLerp(aCrossFadeParams.mSpinPosition,
                                               theParams->mSpinPosition,
                                               aCrossFadeParams.mSpinPositionIsSet,
                                               theParams->mSpinPositionIsSet,
                                               aFraction);
      theParams->mPosX = CrossFadeLerp(aCrossFadeParams.mPosX,
                                       theParams->mPosX,
                                       aCrossFadeParams.mPositionIsSet,
                                       theParams->mPositionIsSet,
                                       aFraction);
      theParams->mPosY = CrossFadeLerp(aCrossFadeParams.mPosY,
                                       theParams->mPosY,
                                       aCrossFadeParams.mPositionIsSet,
                                       theParams->mPositionIsSet,
                                       aFraction);
      theParams->mRedIsSet |= aCrossFadeParams.mRedIsSet;
      theParams->mGreenIsSet |= aCrossFadeParams.mGreenIsSet;
      theParams->mBlueIsSet |= aCrossFadeParams.mBlueIsSet;
      theParams->mAlphaIsSet |= aCrossFadeParams.mAlphaIsSet;
      theParams->mParticleScaleIsSet |= aCrossFadeParams.mParticleScaleIsSet;
      theParams->mParticleStretchIsSet |= aCrossFadeParams.mParticleStretchIsSet;
      theParams->mSpinPositionIsSet |= aCrossFadeParams.mSpinPositionIsSet;
      theParams->mPositionIsSet |= aCrossFadeParams.mPositionIsSet;
    }
  }
  return true;
}

void RenderParticle(Graphics *g,
                    TodParticle *theParticle,
                    const Color &theColor,
                    ParticleRenderParams *theParams,
                    TodTriangleGroup *theTriangleGroup) {
  TodParticleEmitter const *aEmitter = theParticle->mParticleEmitter;
  TodEmitterDefinition *aEmitterDef = aEmitter->mEmitterDef;
  Image *aImage = aEmitter->mImageOverride != nullptr
                      ? aEmitter->mImageOverride
                      : aEmitterDef->mImage;
  if (aImage == nullptr) {
    return;
  }

  int const aCelWidth = aImage->GetCelWidth();
  int const aCelHeight = aImage->GetCelHeight();
  int aFrame = aEmitter->mFrameOverride;
  if (aFrame == -1) {
    if (FloatTrackIsSet(aEmitterDef->mAnimationRate)) {
      aFrame = ClampInt(static_cast<int>(theParticle->mAnimationTimeValue * aEmitterDef->mImageFrames),
                        0,
                        aEmitterDef->mImageFrames - 1);
    } else if (aEmitterDef->mAnimated != 0) {
      aFrame = ClampInt(static_cast<int>(theParticle->mParticleTimeValue * aEmitterDef->mImageFrames),
                        0,
                        aEmitterDef->mImageFrames - 1);
    } else {
      aFrame = theParticle->mImageFrame;
    }
  }
  aFrame += aEmitterDef->mImageCol;
  aFrame = ClampInt(aFrame, 0, std::max(aImage->mNumCols, 1) - 1);
  int const aRow = ClampInt(aEmitterDef->mImageRow, 0, std::max(aImage->mNumRows, 1) - 1);

  Rect aSrcRect(aFrame * aCelWidth, aRow * aCelHeight, aCelWidth, aCelHeight);
  if (FloatTrackIsSet(aEmitterDef->mClipTop) || FloatTrackIsSet(aEmitterDef->mClipBottom) ||
      FloatTrackIsSet(aEmitterDef->mClipLeft) || FloatTrackIsSet(aEmitterDef->mClipRight)) {
    float const aClipTop = std::clamp(TodParticleEmitter::ParticleTrackEvaluate(
                                          aEmitterDef->mClipTop, theParticle, ParticleTracks::TRACK_PARTICLE_CLIP_TOP),
                                      0.0f, 1.0f);
    float const aClipBottom = std::clamp(TodParticleEmitter::ParticleTrackEvaluate(
                                             aEmitterDef->mClipBottom, theParticle, ParticleTracks::TRACK_PARTICLE_CLIP_BOTTOM),
                                         0.0f, 1.0f);
    float const aClipLeft = std::clamp(TodParticleEmitter::ParticleTrackEvaluate(
                                           aEmitterDef->mClipLeft, theParticle, ParticleTracks::TRACK_PARTICLE_CLIP_LEFT),
                                       0.0f, 1.0f);
    float const aClipRight = std::clamp(TodParticleEmitter::ParticleTrackEvaluate(
                                            aEmitterDef->mClipRight, theParticle, ParticleTracks::TRACK_PARTICLE_CLIP_RIGHT),
                                        0.0f, 1.0f);
    theParams->mPosX += aClipLeft * aCelWidth;
    theParams->mPosY += aClipTop * aCelHeight;
    aSrcRect.mX += FloatRoundToInt(aClipLeft * aCelWidth);
    aSrcRect.mY += FloatRoundToInt(aClipTop * aCelHeight);
    aSrcRect.mWidth -= FloatRoundToInt(aCelWidth * (aClipLeft + aClipRight));
    aSrcRect.mHeight -= FloatRoundToInt(aCelHeight * (aClipBottom + aClipTop));
    if (aSrcRect.mWidth <= 0 || aSrcRect.mHeight <= 0 ||
        aSrcRect.mX < 0 || aSrcRect.mY < 0 ||
        aSrcRect.mX + aSrcRect.mWidth > aImage->mWidth ||
        aSrcRect.mY + aSrcRect.mHeight > aImage->mHeight) {
      return;
    }
  }

  if (TestBit(aEmitterDef->mParticleFlags, static_cast<int>(ParticleFlags::PARTICLE_ALIGN_TO_PIXELS))) {
    theParams->mPosX = FloatRoundToInt(theParams->mPosX);
    theParams->mPosY = FloatRoundToInt(theParams->mPosY);
  }
  int aDrawMode = g->mDrawMode;
  if (TestBit(aEmitterDef->mParticleFlags, static_cast<int>(ParticleFlags::PARTICLE_ADDITIVE))) {
    aDrawMode = Graphics::DRAWMODE_ADDITIVE;
  }
  if (TestBit(aEmitterDef->mParticleFlags, static_cast<int>(ParticleFlags::PARTICLE_FULLSCREEN))) {
    theTriangleGroup->DrawGroup(g);
    Color const anOldColor = g->GetColor();
    int const anOldDrawMode = g->GetDrawMode();
    g->SetColor(theColor);
    g->FillRect(static_cast<int>(-g->mTransX), static_cast<int>(-g->mTransY), g->mDestImage->mWidth, g->mDestImage->mHeight);
    g->SetColor(anOldColor);
    g->SetDrawMode(anOldDrawMode);
  } else {
    const auto aTransform = TodScaleRotateTransformMatrix(theParams->mPosX,
                                                          theParams->mPosY,
                                                          theParams->mSpinPosition,
                                                          theParams->mParticleScale,
                                                          theParams->mParticleStretch * theParams->mParticleScale);
    theTriangleGroup->AddTriangle(g, aImage, aTransform, g->mClipRect, theColor, aDrawMode, aSrcRect);
    if (aEmitter->mExtraAdditiveDrawOverride) {
      theTriangleGroup->AddTriangle(
          g, aImage, aTransform, g->mClipRect, theColor, Graphics::DRAWMODE_ADDITIVE, aSrcRect);
    }
  }
}

void TodParticleEmitter::DrawParticle(Graphics *g, TodParticle *theParticle, TodTriangleGroup *theTriangleGroup) const {
  if (theParticle->mCrossFadeDuration > 0) {
    return;
  }

  ParticleRenderParams aParams{};
  if (GetRenderParams(theParticle, &aParams)) {
    Color const aColor(ClampInt(FloatRoundToInt(aParams.mRed), 0, 255),
                       ClampInt(FloatRoundToInt(aParams.mGreen), 0, 255),
                       ClampInt(FloatRoundToInt(aParams.mBlue), 0, 255),
                       ClampInt(FloatRoundToInt(aParams.mAlpha), 0, 255));
    if (aColor.mAlpha > 0) {
      aParams.mPosX += g->mTransX;
      aParams.mPosY += g->mTransY;

      TodParticle *aParticle = nullptr;
      if (mImageOverride || mEmitterDef->mImage) {
        aParticle = theParticle;
      } else {
        aParticle = mParticleSystem->mParticleHolder->mParticles.DataArrayTryToGet(
            static_cast<ParticleID>(static_cast<unsigned int>(theParticle->mCrossFadeParticleID)));
      }
      if (aParticle != nullptr) {
        RenderParticle(g, aParticle, aColor, &aParams, theTriangleGroup);
      }
    }
  }
}

void TodParticleSystem::Draw(Graphics *g) {
  for (ParticleEmitterID const anId : mEmitterList) {
    mParticleHolder->mEmitters.DataArrayGet(static_cast<ParticleEmitterID>(static_cast<unsigned int>(anId)))->Draw(g);
  }
}

void TodParticleEmitter::Draw(Graphics *g) {
  if (mParticleList.empty()) {
    return;
  }

  if (TestBit(mEmitterDef->mParticleFlags, static_cast<int>(ParticleFlags::PARTICLE_SOFTWARE_ONLY))) {
    return;
  }

  TodEmitterDefinition *aDef = mEmitterDef;
  float const aSystemBrightness = SystemTrackEvaluate(aDef->mSystemBrightness, ParticleSystemTracks::TRACK_SYSTEM_BRIGHTNESS);
  float const aSysR = SystemTrackEvaluate(aDef->mSystemRed, ParticleSystemTracks::TRACK_SYSTEM_RED) * mColorOverride.mRed * aSystemBrightness;
  float const aSysG = SystemTrackEvaluate(aDef->mSystemGreen, ParticleSystemTracks::TRACK_SYSTEM_GREEN) * mColorOverride.mGreen * aSystemBrightness;
  float const aSysB = SystemTrackEvaluate(aDef->mSystemBlue, ParticleSystemTracks::TRACK_SYSTEM_BLUE) * mColorOverride.mBlue * aSystemBrightness;
  float const aSysA = SystemTrackEvaluate(aDef->mSystemAlpha, ParticleSystemTracks::TRACK_SYSTEM_ALPHA) * mColorOverride.mAlpha;
  bool const aHasOwnImage = (mImageOverride != nullptr || aDef->mImage != nullptr);
  auto const &aParticles = mParticleSystem->mParticleHolder->mParticles;

  TodTriangleGroup aTriangleGroup;
  for (ParticleID const anId : mParticleList) {
    TodParticle *aParticle = aParticles.DataArrayGet(anId);
    if (aParticle->mCrossFadeDuration > 0) {
      continue;
    }

    if (aParticle->mCrossFadeParticleID != ParticleID::PARTICLEID_NULL) {
      DrawParticle(g, aParticle, &aTriangleGroup);
      continue;
    }

    if (!aHasOwnImage) {
      continue;
    }

    float const aParticleAlpha = ParticleTrackEvaluate(aDef->mParticleAlpha, aParticle, ParticleTracks::TRACK_PARTICLE_ALPHA);
    int const aAlpha = ClampInt(FloatRoundToInt(aParticleAlpha * aSysA), 0, 255);
    if (aAlpha <= 0) {
      continue;
    }

    float const aParticleBrightness =
        ParticleTrackEvaluate(aDef->mParticleBrightness, aParticle, ParticleTracks::TRACK_PARTICLE_BRIGHTNESS);
    float const aParticleRed = ParticleTrackEvaluate(aDef->mParticleRed, aParticle, ParticleTracks::TRACK_PARTICLE_RED);
    float const aParticleGreen = ParticleTrackEvaluate(aDef->mParticleGreen, aParticle, ParticleTracks::TRACK_PARTICLE_GREEN);
    float const aParticleBlue = ParticleTrackEvaluate(aDef->mParticleBlue, aParticle, ParticleTracks::TRACK_PARTICLE_BLUE);

    Color const aColor(ClampInt(FloatRoundToInt(aParticleRed * aSysR * aParticleBrightness), 0, 255),
                       ClampInt(FloatRoundToInt(aParticleGreen * aSysG * aParticleBrightness), 0, 255),
                       ClampInt(FloatRoundToInt(aParticleBlue * aSysB * aParticleBrightness), 0, 255),
                       aAlpha);

    ParticleRenderParams aParams{};
    aParams.mPosX = aParticle->mPosition.x + g->mTransX;
    aParams.mPosY = aParticle->mPosition.y + g->mTransY;
    aParams.mParticleScale =
        ParticleTrackEvaluate(aDef->mParticleScale, aParticle, ParticleTracks::TRACK_PARTICLE_SCALE) * mScaleOverride;
    aParams.mParticleStretch =
        ParticleTrackEvaluate(aDef->mParticleStretch, aParticle, ParticleTracks::TRACK_PARTICLE_STRETCH);
    aParams.mSpinPosition = aParticle->mSpinPosition;

    RenderParticle(g, aParticle, aColor, &aParams, &aTriangleGroup);
  }
  aTriangleGroup.DrawGroup(g);
}

void TodParticleSystem::SystemMove(float theX, float theY) {
  for (ParticleEmitterID const anId : mEmitterList) {
    mParticleHolder->mEmitters.DataArrayGet(static_cast<ParticleEmitterID>(static_cast<unsigned int>(anId)))->SystemMove(theX, theY);
  }
}

void TodParticleEmitter::SystemMove(float theX, float theY) {
  float const aDeltaX = theX - mSystemCenter.x;
  float const aDeltaY = theY - mSystemCenter.y;
  if (FloatApproxEqual(aDeltaX, 0.0f) && FloatApproxEqual(aDeltaY, 0.0f)) {
    return;
  }

  mSystemCenter.x = theX;
  mSystemCenter.y = theY;
  if (!TestBit(mEmitterDef->mParticleFlags, static_cast<int>(ParticleFlags::PARTICLE_PARTICLES_DONT_FOLLOW))) {
    for (ParticleID const anId : mParticleList) {
      TodParticle *aParticle =
          mParticleSystem->mParticleHolder->mParticles.DataArrayGet(static_cast<ParticleID>(static_cast<unsigned int>(anId)));
      aParticle->mPosition.x += aDeltaX;
      aParticle->mPosition.y += aDeltaY;
    }
  }
}

void TodParticleSystem::OverrideColor(const char *theEmitterName, const Color &theColor) {
  for (ParticleEmitterID const anId : mEmitterList) {
    TodParticleEmitter *aEmitter = mParticleHolder->mEmitters.DataArrayGet(static_cast<ParticleEmitterID>(static_cast<unsigned int>(anId)));
    if (theEmitterName == nullptr || CompareNoCase(theEmitterName, aEmitter->mEmitterDef->mName) == 0) {
      aEmitter->mColorOverride = theColor;
    }
  }
}

void TodParticleSystem::OverrideExtraAdditiveDraw(const char *theEmitterName, bool theEnableExtraAdditiveDraw) {
  for (ParticleEmitterID const anId : mEmitterList) {
    TodParticleEmitter *aEmitter = mParticleHolder->mEmitters.DataArrayGet(static_cast<ParticleEmitterID>(static_cast<unsigned int>(anId)));
    if (theEmitterName == nullptr || CompareNoCase(theEmitterName, aEmitter->mEmitterDef->mName) == 0) {
      aEmitter->mExtraAdditiveDrawOverride = theEnableExtraAdditiveDraw;
    }
  }
}

void TodParticleSystem::OverrideImage(const char *theEmitterName, Image *theImage) {
  for (ParticleEmitterID const anId : mEmitterList) {
    TodParticleEmitter *aEmitter = mParticleHolder->mEmitters.DataArrayGet(static_cast<ParticleEmitterID>(static_cast<unsigned int>(anId)));
    if (theEmitterName == nullptr || CompareNoCase(theEmitterName, aEmitter->mEmitterDef->mName) == 0) {
      aEmitter->mImageOverride = theImage;
    }
  }
}

void TodParticleSystem::OverrideFrame(const char *theEmitterName, int theFrame) {
  for (ParticleEmitterID const anId : mEmitterList) {
    TodParticleEmitter *aEmitter = mParticleHolder->mEmitters.DataArrayGet(static_cast<ParticleEmitterID>(static_cast<unsigned int>(anId)));
    if (theEmitterName == nullptr || CompareNoCase(theEmitterName, aEmitter->mEmitterDef->mName) == 0) {
      aEmitter->mFrameOverride = theFrame;
    }
  }
}

void TodParticleSystem::OverrideScale(const char *theEmitterName, float theScale) {
  for (ParticleEmitterID const anId : mEmitterList) {
    TodParticleEmitter *aEmitter = mParticleHolder->mEmitters.DataArrayGet(static_cast<ParticleEmitterID>(static_cast<unsigned int>(anId)));
    if (theEmitterName == nullptr || CompareNoCase(theEmitterName, aEmitter->mEmitterDef->mName) == 0) {
      aEmitter->mScaleOverride = theScale;
    }
  }
}

TodParticleEmitter *TodParticleSystem::FindEmitterByName(const char *theEmitterName) {
  for (ParticleEmitterID const anId : mEmitterList) {
    TodParticleEmitter *aEmitter = mParticleHolder->mEmitters.DataArrayGet(static_cast<ParticleEmitterID>(static_cast<unsigned int>(anId)));
    if (CompareNoCase(theEmitterName, aEmitter->mEmitterDef->mName) == 0) {
      return aEmitter;
    }
  }
  return nullptr;
}

TodEmitterDefinition *TodParticleSystem::FindEmitterDefByName(const char *theEmitterName) const {
  for (int i = 0; i < mParticleDef->mEmitterDefCount; i++) {
    TodEmitterDefinition *aEmitterDef = &mParticleDef->mEmitterDefs[i];
    if (CompareNoCase(theEmitterName, aEmitterDef->mName) == 0) {
      return aEmitterDef;
    }
  }
  return nullptr;
}

void TodParticleEmitter::CrossFadeEmitter(TodParticleEmitter *theToEmitter) {
  if (mEmitterCrossFadeCountDown > 0) {
    TodTrace("[TodLib] - We don't support cross fading emitters more than one at a time\n");
    return;
  }
  if (!FloatTrackIsSet(theToEmitter->mEmitterDef->mCrossFadeDuration)) {
    TodTrace("[TodLib] - Can't cross fade to emitter that doesn't have CrossFadeDuration");
    return;
  }
  TOD_ASSERT(theToEmitter != this);

  float const aCrossFadeDurationInterp = Sexy::Rand(1.0f);
  mEmitterCrossFadeCountDown =
      static_cast<int>(FloatTrackEvaluate(theToEmitter->mEmitterDef->mCrossFadeDuration, mSystemTimeValue, aCrossFadeDurationInterp));
  mEmitterCrossFadeCountDown = std::max(1, mEmitterCrossFadeCountDown);
  mCrossFadeEmitterID = mParticleSystem->mParticleHolder->mEmitters.DataArrayGetID(theToEmitter);
  if (!FloatTrackIsSet(theToEmitter->mEmitterDef->mSystemDuration)) {
    theToEmitter->mSystemDuration = mEmitterCrossFadeCountDown;
  }

  for (ParticleID const anId : mParticleList) {
    CrossFadeParticle(mParticleSystem->mParticleHolder->mParticles.DataArrayGet(static_cast<ParticleID>(static_cast<unsigned int>(anId))),
                      theToEmitter);
  }
}

void TodParticleSystem::CrossFade(const char *theEmitterName) {
  TodEmitterDefinition *aEmitterDef = FindEmitterDefByName(theEmitterName);
  if (aEmitterDef == nullptr) {
    TodTrace("[TodLib] - Can't find cross fade emitter: {}\n", theEmitterName);
    return;
  }
  if (!FloatTrackIsSet(aEmitterDef->mCrossFadeDuration)) {
    TodTrace("[TodLib] - Can't cross fade without duration set: {}\n", theEmitterName);
    return;
  }
  if (mParticleHolder->mEmitters.mSize + static_cast<int>(mEmitterList.size()) > mParticleHolder->mEmitters.mMaxSize) {
    TodTrace("[TodLib] - Too many emitters to cross fade\n");
    ParticleSystemDie();
    return;
  }

  for (ParticleEmitterID const anId : mEmitterList) {
    TodParticleEmitter *aEmitter = mParticleHolder->mEmitters.DataArrayGet(static_cast<ParticleEmitterID>(static_cast<unsigned int>(anId)));
    if (aEmitter->mEmitterDef != aEmitterDef) {
      TodParticleEmitter *aCrossFadeEmitter = mParticleHolder->mEmitters.DataArrayAlloc();
      aCrossFadeEmitter->TodEmitterInitialize(
          aEmitter->mSystemCenter.x, aEmitter->mSystemCenter.y, this, aEmitterDef);
      ParticleEmitterID const aCrossFadeEmitterID =
          mParticleHolder->mEmitters.DataArrayGetID(aCrossFadeEmitter);
      mEmitterList.push_back(aCrossFadeEmitterID);
      aEmitter->CrossFadeEmitter(aCrossFadeEmitter);
    }
  }
}

void TodParticleHolder::InitializeHolder() {
  mParticleSystems.DataArrayInitialize(MAX_PARTICLE_SYSTEM_SIZE, "particle systems");
  mEmitters.DataArrayInitialize(MAX_EMITTER_SIZE, "emitters");
  mParticles.DataArrayInitialize(MAX_PARTICLE_INSTANCE_SIZE, "particles");
}

bool TodParticleHolder::IsOverLoaded() const {
  return mParticleSystems.mSize > MAX_PARTICLES_SIZE || mEmitters.mSize > MAX_PARTICLES_SIZE ||
         mParticles.mSize > MAX_PARTICLES_SIZE;
}

TodParticleSystem *TodParticleHolder::AllocParticleSystemFromDef(
    float theX, float theY, int theRenderOrder, TodParticleDefinition *theDefinition, ParticleEffect theParticleEffect) {
  if (mParticleSystems.mSize == mParticleSystems.mMaxSize) {
    TodTrace("[TodLib] - Too many particle systems\n");
    return nullptr;
  }
  if (theDefinition->mEmitterDefCount + mEmitters.mSize > mEmitters.mMaxSize) {
    TodTrace("[TodLib] - Too many particle emitters\n");
    return nullptr;
  }

  TodParticleSystem *aTodParticle = mParticleSystems.DataArrayAlloc();
  aTodParticle->mParticleHolder = this;
  aTodParticle->TodParticleInitializeFromDef(theX, theY, theRenderOrder, theDefinition, theParticleEffect);
  return aTodParticle;
}

TodParticleSystem *TodParticleHolder::AllocParticleSystem(float theX,
                                                          float theY,
                                                          int theRenderOrder,
                                                          ParticleEffect theParticleEffect) {
  TOD_ASSERT((int)theParticleEffect >= 0 && (int)theParticleEffect < static_cast<int>(gParticleDefArray.size()));
  if (static_cast<int>(theParticleEffect) < 0 || static_cast<int>(theParticleEffect) >= static_cast<int>(gParticleDefArray.size())) {
    return nullptr;
  }
  return AllocParticleSystemFromDef(
      theX, theY, theRenderOrder, &gParticleDefArray[static_cast<int>(theParticleEffect)], theParticleEffect);
}
