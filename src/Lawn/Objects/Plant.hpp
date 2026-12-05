#pragma once

#include <string>

#include "Common/ConstEnums.hpp"
#include "Objects/GameObject.hpp"
#include "Objects/PlantDefinition.hpp"
#include "Objects/PlantType.hpp"
#include "SexyAppFramework/Color.hpp"
#include "SexyAppFramework/Graphics.hpp"
#include "SexyAppFramework/Point.hpp"
#include "SexyAppFramework/Rect.hpp"

class SaveContext;

enum class PlantWeapon : int {
  WEAPON_PRIMARY,
  WEAPON_SECONDARY,
};

enum class PlantOnBungeeState : int {
  NOT_ON_BUNGEE,
  GETTING_GRABBED_BY_BUNGEE,
  RISING_WITH_BUNGEE,
};

enum class PlantState : int {
  STATE_NOTREADY,
  STATE_READY,
  STATE_DOINGSPECIAL,
  STATE_SQUASH_LOOK,
  STATE_SQUASH_PRE_LAUNCH,
  STATE_SQUASH_RISING,
  STATE_SQUASH_FALLING,
  STATE_SQUASH_DONE_FALLING,
  STATE_GRAVEBUSTER_LANDING,
  STATE_GRAVEBUSTER_EATING,
  STATE_CHOMPER_BITING,
  STATE_CHOMPER_BITING_GOT_ONE,
  STATE_CHOMPER_BITING_MISSED,
  STATE_CHOMPER_DIGESTING,
  STATE_CHOMPER_SWALLOWING,
  STATE_POTATO_RISING,
  STATE_POTATO_ARMED,
  STATE_POTATO_MASHED,
  STATE_SPIKEWEED_ATTACKING,
  STATE_SPIKEWEED_ATTACKING_2,
  STATE_SCAREDYSHROOM_LOWERING,
  STATE_SCAREDYSHROOM_SCARED,
  STATE_SCAREDYSHROOM_RAISING,
  STATE_SUNSHROOM_SMALL,
  STATE_SUNSHROOM_GROWING,
  STATE_SUNSHROOM_BIG,
  STATE_MAGNETSHROOM_SUCKING,
  STATE_MAGNETSHROOM_CHARGING,
  STATE_BOWLING_UP,
  STATE_BOWLING_DOWN,
  STATE_CACTUS_LOW,
  STATE_CACTUS_RISING,
  STATE_CACTUS_HIGH,
  STATE_CACTUS_LOWERING,
  STATE_TANGLEKELP_GRABBING,
  STATE_COBCANNON_ARMING,
  STATE_COBCANNON_LOADING,
  STATE_COBCANNON_READY,
  STATE_COBCANNON_FIRING,
  STATE_KERNELPULT_BUTTER,
  STATE_UMBRELLA_TRIGGERED,
  STATE_UMBRELLA_REFLECTING,
  STATE_IMITATER_MORPHING,
  STATE_ZEN_GARDEN_WATERED,
  STATE_ZEN_GARDEN_NEEDY,
  STATE_ZEN_GARDEN_HAPPY,
  STATE_MARIGOLD_ENDING,
  STATE_FLOWERPOT_INVULNERABLE,
  STATE_LILYPAD_INVULNERABLE,
};

enum class PlantLayer : int {
  PLANT_LAYER_BELOW = -1,
  PLANT_LAYER_MAIN,
  PLANT_LAYER_REANIM,
  PLANT_LAYER_REANIM_HEAD,
  PLANT_LAYER_REANIM_BLINK,
  PLANT_LAYER_ON_TOP,
  NUM_PLANT_LAYERS,
};

enum class PlantOrder : int {
  PLANT_ORDER_LILYPAD,
  PLANT_ORDER_NORMAL,
  PLANT_ORDER_PUMPKIN,
  PLANT_ORDER_FLYER,
  PLANT_ORDER_CHERRYBOMB,
};

class Coin;
class GridItem;
class Projectile;
class Zombie;
class Reanimation;
class TodParticleSystem;

class Plant : public GameObject {
public:
  int mPlantCol = 0;
  int mAnimCounter = 0;
  int mFrame = 0;
  int mFrameLength = 0;
  int mNumFrames = 5;
  PlantState mState = PlantState::STATE_NOTREADY;
  int mPlantHealth = 300;
  int mPlantMaxHealth = 0;
  int mDisappearCountdown = 200;
  int mDoSpecialCountdown = 0;
  int mStateCountdown = 0;
  int mLaunchCounter = 0;
  int mLaunchRate = 0;
  Sexy::Rect mPlantRect;
  Sexy::Rect mPlantAttackRect;
  int mTargetX = -1;
  int mTargetY = -1;
  int mStartRow = 0;
  ParticleSystemID mParticleID = ParticleSystemID::PARTICLESYSTEMID_NULL;
  int mShootingCounter = 0;
  ReanimationID mBodyReanimID = ReanimationID::REANIMATIONID_NULL;
  ReanimationID mHeadReanimID = ReanimationID::REANIMATIONID_NULL;
  ReanimationID mHeadReanimID2 = ReanimationID::REANIMATIONID_NULL;
  ReanimationID mHeadReanimID3 = ReanimationID::REANIMATIONID_NULL;
  ReanimationID mBlinkReanimID = ReanimationID::REANIMATIONID_NULL;
  ReanimationID mLightReanimID = ReanimationID::REANIMATIONID_NULL;
  ReanimationID mSleepingReanimID = ReanimationID::REANIMATIONID_NULL;
  int mBlinkCountdown = 0;
  int mRecentlyEatenCountdown = 0;
  int mEatenFlashCountdown = 0;
  int mBeghouledFlashCountdown = 0;
  float mShakeOffsetX = 0.0f;
  float mShakeOffsetY = 0.0f;
  ZombieID mTargetZombieID{};
  int mWakeUpCounter = 0;
  PlantOnBungeeState mOnBungeeState = PlantOnBungeeState::NOT_ON_BUNGEE;
  SeedType mImitaterType;
  int mPottedPlantIndex = -1;
  bool mAnimPing = true;
  bool mDead = false;
  bool mSquished = false;
  bool mIsAsleep = false;
  bool mIsOnBoard = false;
  bool mHighlighted = false;
  int mBowlingHits = 0;

  virtual SeedType GetType() const = 0;
  const PlantDefinition &GetDefinition() const;

  /// @brief Initialize the Plant
  /// @param theGridX The Grid X Coordinate
  /// @param theGridY The Grid Y Coordinate
  /// @param theImitaterType The actual SeedType if theSeedType == SeedType::Of<Plants::Imitater>()
  void PlantInitialize(int theGridX, int theGridY, SeedType theImitaterType);

  ReanimationID AddHeadReanim(Reanimation *theBodyReanim, const char *theHeadTrack, const char *theAttachTrack);

  /// @brief Update the Plant
  void Update();

  /// @brief Animate the Plant
  void Animate();

  /// @brief Draw the Plant
  /// @param g Graphics object
  void Draw(Sexy::Graphics *g);

  /// @brief Handle a mouse press on a Plant
  /// @param x The World-Space X
  /// @param y The World-Space Y
  /// @param theClickCount Button state flags
  void MouseDown(int x, int y, int theClickCount);

  /// @brief Trigger the Plant's Special
  virtual void DoSpecial();

  /// @brief Fire a shot at a Zombie
  /// @param theTargetZombie [OPTIONAL] Zombie to aim at
  /// @param theRow The row to shoot in
  /// @param thePlantWeapon [OPTIONAL] The weapon to use (see PlantWeapon enum)
  virtual void Fire(Zombie *theTargetZombie, int theRow, PlantWeapon thePlantWeapon);

  /// @brief Try to find a zombie to aim at
  /// @param theRow The row to shoot in
  /// @param thePlantWeapon [OPTIONAL] The weapon to use (see PlantWeapon enum)
  /// @return Zombie to it will aim at, can be nullptr
  Zombie *FindTargetZombie(int theRow, PlantWeapon thePlantWeapon = PlantWeapon::WEAPON_PRIMARY);

  /// @brief Kill the Plant, can't be used anymore after this
  virtual void Die();

  /// @brief Update shooter Plants
  void UpdateShooter();

  /// @brief Try to find a zombie to aim at and shoot him
  /// @param theRow The row to shoot in
  /// @param thePlantWeapon [OPTIONAL] The weapon to use (see PlantWeapon enum)
  /// @return True if target was found, false otherwise
  bool FindTargetAndFire(int theRow, PlantWeapon thePlantWeapon = PlantWeapon::WEAPON_PRIMARY);

  /// @brief Get the Plant's Sun Cost
  /// @param theSeedType The Plant's SeedType
  /// @param theImitaterType [OPTIONAL] The actual SeedType if theSeedType == SeedType::Of<Plants::Imitater>()
  /// @return The sun cost
  static int GetCost(SeedType theSeedType, SeedType theImitaterType = SeedType());

  /// @brief Get the Plant's Name
  /// @param theSeedType The Plant's SeedType
  /// @param theImitaterType [OPTIONAL] The actual SeedType if theSeedType == SeedType::Of<Plants::Imitater>()
  /// @return The pre-translated name
  static std::string GetNameString(SeedType theSeedType, SeedType theImitaterType = SeedType());

  /// @brief Get the Plant's Tooltip Label
  /// @param theSeedType The Plant's SeedType
  /// @param theImitaterType [OPTIONAL] The actual SeedType if theSeedType == SeedType::Of<Plants::Imitater>()
  /// @return The pre-translated tooltip label
  static std::string GetToolTip(SeedType theSeedType);

  /// @brief Check whether an Imitater can copy the SeedType (in range of the plant definitions and not Imitater)
  /// @param theImitaterType The SeedType the Imitater copies
  /// @return true if the SeedType is a valid Imitater copy target
  static bool IsValidImitaterType(SeedType theImitaterType);

  /// @brief Get the Plant's Refresh Timer
  /// @param theSeedType The Plant's SeedType
  /// @param theImitaterType [OPTIONAL] The actual SeedType if theSeedType == SeedType::Of<Plants::Imitater>()
  /// @return The pre-translated tooltip label
  static int GetRefreshTime(SeedType theSeedType, SeedType theImitaterType = SeedType());

  /// @brief Does the plant's definition have the given trait (false for seeds that are not plants)
  static bool HasTrait(SeedType theSeedType, PlantTraits theTrait);
  bool HasTrait(PlantTraits theTrait) const;
  Sexy::TPoint<float> GetSleepReanimPosition(float theX, float theY) const;
  int GetPlantingEffectOffsetY() const;
  int GetFogClearRadius() const;
  int GetIZombieSunHealthStep() const;
  /// @brief Is the Plant Nocturnal
  /// @param theSeedType The Plant's SeedType
  /// @return Is the Plant Noctural
  static bool IsNocturnal(SeedType theSeedType);

  /// @brief Is the Plant Aquatic
  /// @param theSeedType The Plant's SeedType
  /// @return Is the Plant Aquatic
  static bool IsAquatic(SeedType theSeedType);

  /// @brief Is the Plant Flying
  /// @param theSeedType The Plant's SeedType
  /// @return Is the Plant Flying
  static bool IsFlying(SeedType theSeedType);

  /// @brief Is the Plant Upgrade
  /// @param theSeedType The Plant's SeedType
  /// @return Is the Plant Upgrade
  static bool IsUpgrade(SeedType theSeedType);

  /// @brief Update a Plant's abilities
  void UpdateAbilities();

  /// @brief Squish a Plant
  void Squish();

  /// @brief Do area damage in the Plant's Attack Rect
  /// @param theDamage The damage amount
  /// @param theDamageFlags The damagee flags to filter Zombies
  void DoRowAreaDamage(int theDamage, unsigned int theDamageFlags);

  /// @brief Get the Plant's Damage Ranges
  /// /// @param thePlantWeapon [OPTIONAL] The weapon to use (see PlantWeapon enum)
  /// @return Damage Range Flags (see DamageRangeFlags enum)
  virtual unsigned int GetDamageRangeFlags(PlantWeapon thePlantWeapon);

  /// @brief Get the Plant's Collision Rect
  /// @return Attack Rect in World Space
  Sexy::Rect GetPlantRect();

  /// @brief Get the Plant's Attack Rect
  /// /// @param thePlantWeapon [OPTIONAL] The weapon to use (see PlantWeapon enum)
  /// @return Attack Rect in World Space
  virtual Sexy::Rect GetPlantAttackRect(PlantWeapon thePlantWeapon);

  /// @brief Is the Plant's state not on the Ground?
  /// @return True if it's not on the ground, false otherwise
  virtual bool NotOnGround();

  /// @brief Attach a particle system to a plant
  /// @param thePosX The X position of the particle system
  /// @param thePosY The Y position of the particle system
  /// @param theRenderPosition The render order of the particle system
  /// @param theEffect The particle effect type (see ParticleEffect)
  /// @return Particle System
  TodParticleSystem *AddAttachedParticle(int thePosX, int thePosY, int theRenderPosition, ParticleEffect theEffect);

  /// @brief Offset the coordinates by the positions of the Peashooter's (and others) Head
  /// @param theOffsetX Reference to the X position
  /// @param theOffsetY Reference to the Y position
  void GetPeaHeadOffset(int &theOffsetX, int &theOffsetY);

  /// @brief Can the Plant make sun
  /// @return True if the Plant is a sun producer, false otherwise
  bool MakesSun() const;

  /// @brief Draw the SeedPacket preview
  /// @param g Graphics object
  /// @param theSeedType The SeedType to draw
  /// @param theDrawVariation The DrawVariation (see DrawVariation enum)
  /// @param thePosX The X position
  /// @param thePosY The Y position
  static void DrawSeedType(Sexy::Graphics *g,
                           SeedType theSeedType,
                           SeedType theImitaterType,
                           DrawVariation theDrawVariation,
                           float thePosX,
                           float thePosY);

  /// @brief Is the Plant on the stage's high-ground?
  /// @return True if it's on the high-ground, false otherwise
  bool IsOnHighGround();

  /// @brief Make the Plant Blink
  void DoBlink();

  /// @brief Update blinking animation
  void UpdateBlink();

  /// @brief Make the Plant play a specific animation
  /// @param theTrackName The animation to play
  /// @param theLoopType The loop type (see ReanimLoopType enum)
  /// @param theBlendTime The blending time between the new animation and the previous one
  /// @param theAnimRate The rate the animation plays at
  void PlayBodyReanim(const char *theTrackName, ReanimLoopType theLoopType, int theBlendTime, float theAnimRate);

  /// @brief Calculate the render order of the Plant
  /// @return The Render Order
  int CalcRenderOrder();

  /// @brief Set the Plant's sleep status
  /// @param theIsAsleep The state
  void SetSleeping(bool theIsAsleep);

  /// @brief Update the Shooting State
  void UpdateShooting();

  /// @brief Draw the Plant's shadow
  /// @param g Graphics object
  /// @param theOffsetX The X offset
  /// @param theOffsetY The Y offset
  void DrawShadow(Sexy::Graphics *g, float theOffsetX, float theOffsetY);

  /// @brief Update the Bowling Wallnuts
  void UpdateBowling();

  /// @brief Attach a blinking reanimation to the Plant's body reanimation
  /// @param theReanimBody The Plant's body
  /// @return The bliking reanimation
  Reanimation *AttachBlinkAnim(Reanimation *theReanimBody);

  /// @brief Update the color of the reanimation
  void UpdateReanimColor();

  /// @brief Can the plant be upgraded to another one
  /// @return True if it can be upgraded, false otherwise
  bool IsUpgradableTo(SeedType theUpgradedType);

  /// @brief Can the Plant form an upgrade
  /// @return True if it can form an upgrade, false otherwise
  bool IsPartOfUpgradableTo(SeedType theUpgradedType);

  /// @brief Is the Plant currently on the Board
  /// @return True if it belongs to the Board, false otherwise
  bool IsOnBoard();

  /// @brief Remove all visual effects applied to the Plant
  void RemoveEffects();

  /// @brief End the Plant's blinking animation
  void EndBlink();

  /// @brief Update the reanimation
  void UpdateReanim();

  /// @brief Is the Plant spiky?
  /// @return True if the Plant is spiky, false otherwise
  bool IsSpiky() const;

  /// @brief Preload a Plant's assets
  static void PreloadPlantResources(SeedType theSeedType);

  /// @brief Is the Plant part of the Gameplay
  bool IsInPlay();

  /// @brief Play the idle animation
  /// @param theRate The animation rate
  void PlayIdleAnim(float theRate);

  virtual void Sync(SaveContext &theContext);

  /// @brief What happens to the Plant as it destroys the Zombie that drives over it
  virtual void OnVehicleHit();

protected:
  // The animation picked for a blink, and the track it is attached to
  struct BlinkAnim {
    const char *mTrackToPlay;
    const char *mTrackToAttach;
    Reanimation *mReanimToAttach;
  };

  // What the classes of plants have on their own
  virtual void Setup(Reanimation *theBodyReanim);
  virtual void UpdateBehavior();
  virtual void AnimateDamage();
  virtual bool CanBlink();
  virtual BlinkAnim PickBlinkAnim(Reanimation *theReanimBody);
  virtual Sexy::Color GetBodyColor() const;
  virtual PlantShadow GetShadow();
  virtual void DrawOverlay(Sexy::Graphics *g);
  /// @brief Does the Plant use its special instead of being squished
  virtual bool SpecialWhenSquished() const;
  virtual bool CanBeSquished() const;
  /// @brief Change where the Plant reaches for the Zombie
  /// @return False if it can't reach the Zombie at all
  virtual bool AdjustReach(Zombie *theZombie, Sexy::Rect &theAttackRect, int &theExtraRange);
  /// @brief FindTargetZombie picks the Zombie with the highest weight
  virtual int GetTargetWeight(Zombie *theZombie);

  // Steps of UpdateShooter and UpdateShooting
  virtual void Launch();
  /// @return False if there is no animation, and the shot has to be fired at once
  virtual bool StartShooting(PlantWeapon thePlantWeapon);
  virtual void FireAtEndOfAnimation();
  /// @return False while the shooting animation is still playing
  virtual bool ReturnToIdleAfterShooting();
  virtual void LaunchProjectile(Projectile &theProjectile, Sexy::Point theOrigin, Zombie *theTargetZombie, int theRow, PlantWeapon thePlantWeapon);

  /// @brief Make a head idle in sync with the body
  static void PlayHeadIdle(Reanimation *theHeadReanim, const Reanimation *theBodyReanim, const char *theTrackName);

private:
  // Steps of UpdateShooting.
  void AddShootingParticles();
  void FireMidAnimation();
  // Steps of Fire.
  void AddMuzzleParticle(Sexy::Point theOrigin);
  // Conditions of FindTargetZombie.
  bool ShootsThroughPortals() const;
  bool IsInTargetRow(Zombie *theZombie, int theRow);
  bool IsZombieInReach(Zombie *theZombie, Sexy::Rect theAttackRect);

  // Steps of Draw.
  void DrawSquished(Sexy::Graphics *g, float theOffsetX, float theOffsetY) const;
  Plant *FindPumpkinToDrawBehind();
  void DrawBodyReanim(Sexy::Graphics *g, float theOffsetX, float theOffsetY);
  // Steps of UpdateBowling.
  void ExplodeBowlingNut();
  void BowlOverZombie(Zombie *theZombie);
  void AwardBowlingCoins();
  PlantState PickBowlingBounce();
};
/// @brief Get the Plant's height offset on a grid
/// @param theBoard [OPTIONAL] The Board for specific position cases
/// @param thePlant [OPTIONAL] The Plant for specific state cases
/// @param theCol The theSeedType to check
/// @param theCol The column to check
/// @param theRow The row to check
/// @return The final Y offset
float PlantDrawHeightOffset(Board *theBoard, Plant const *thePlant, SeedType theSeedType, int theCol, int theRow);
/// @brief Get the Plant's height offset on a grid
/// @param theCol The theSeedType to check
/// @param theFlowerPotScale The scale of the flowerpot
/// @return The final Y offset
float PlantFlowerPotHeightOffset(SeedType theSeedType, float theFlowerPotScale);
