#pragma once

#include <optional>

#include "Common/ConstEnums.hpp"
#include "Objects/CoinType.hpp"
#include "Objects/GameObject.hpp"
#include "Objects/ZombieArmor.hpp"
#include "Objects/ZombieDefinition.hpp"
#include "Objects/ZombieRenderer.hpp"
#include "Objects/ZombieStatus.hpp"
#include "Objects/ZombieType.hpp"
#include "Objects/ZombieZombatar.hpp"
#include "SexyAppFramework/Color.hpp"
#include "SexyAppFramework/Rect.hpp"
#include "TodLib/TodFoley.hpp"

class SaveContext;

constexpr const int ZOMBIE_START_RANDOM_OFFSET = 40;
constexpr const int BUNGEE_ZOMBIE_HEIGHT = 3000;
constexpr const int ZOMBIE_LIMP_SPEED_FACTOR = 2;
constexpr const int POGO_BOUNCE_TIME = 80;
constexpr const int DOLPHIN_JUMP_TIME = 120;
constexpr const int JACK_IN_THE_BOX_ZOMBIE_RADIUS = 115;
constexpr const int JACK_IN_THE_BOX_PLANT_RADIUS = 90;
constexpr const int BOBSLED_CRASH_TIME = 150;
constexpr const int ZOMBIE_BACKUP_DANCER_RISE_HEIGHT = -200;
constexpr const int TICKS_BETWEEN_EATS = 4;
constexpr const int DAMAGE_PER_EAT = TICKS_BETWEEN_EATS;
constexpr const float THOWN_ZOMBIE_GRAVITY = 0.05f;
constexpr const float CHILLED_SPEED_FACTOR = 0.4f;
const Sexy::Color ZOMBIE_MINDCONTROLLED_COLOR = Sexy::Color(128, 64, 192, 255);

enum class ZombieAttackType : int {
  ATTACKTYPE_CHEW,
  ATTACKTYPE_DRIVE_OVER,
  ATTACKTYPE_VAULT,
  ATTACKTYPE_LADDER,
};

enum class ZombieParts : int {
  PART_BODY,
  PART_HEAD,
  PART_HEAD_EATING,
  PART_TONGUE,
  PART_ARM,
  PART_HAIR,
  PART_HEAD_YUCKY,
  PART_ARM_PICKAXE,
  PART_ARM_POLEVAULT,
  PART_ARM_LEASH,
  PART_ARM_FLAG,
  PART_POGO,
  PART_DIGGER,
};

class Plant;
class Reanimation;
class TodParticleSystem;
struct ZombieSetup;

class Zombie : public GameObject {
public:
  static constexpr int ZOMBIE_WAVE_DEBUG = -1;
  static constexpr int ZOMBIE_WAVE_CUTSCENE = -2;
  static constexpr int ZOMBIE_WAVE_UI = -3;
  static constexpr int ZOMBIE_WAVE_WINNER = -4;

  ZombieArmor mArmor;
  ZombieStatus mStatus;
  ZombieZombatar mCosmetics;
  ZombieRenderer mRenderer;
  ZombiePhase mZombiePhase = ZombiePhase::PHASE_ZOMBIE_NORMAL;
  float mPosX = 0.0f;
  float mPosY = 0.0f;
  float mVelX = 0.0f;
  int mAnimCounter = 0;
  int mGroanCounter = 0;
  int mAnimTicksPerFrame = 12;
  int mAnimFrames = 12;
  int mFrame = 0;
  int mPrevFrame = 0;
  bool mVariant = false;
  bool mIsEating = false;
  int mJustGotShotCounter = 0;
  int mZombieAge = 0;
  ZombieHeight mZombieHeight = ZombieHeight::HEIGHT_ZOMBIE_NORMAL;
  int mPhaseCounter = 0;
  int mFromWave = 0;
  bool mDroppedLoot = false;
  int mUseLadderCol = -1;
  float mAltitude = 0.0f;
  Sexy::Rect mZombieRect{36, 0, 42, 115};
  Sexy::Rect mZombieAttackRect{50, 0, 20, 115};
  bool mBlowingAway = false;
  bool mHasHead = true;
  bool mHasArm = true;
  bool mHasObject = false;
  bool mInPool = false;
  bool mOnHighGround = false;
  bool mYuckyFace = false;
  int mYuckyFaceCounter = 0;
  int mBodyHealth = 270;
  int mBodyMaxHealth = 0;
  bool mDead = false;
  ZombieID mRelatedZombieID = ZombieID::ZOMBIEID_NULL;
  bool mPlayingSong = false;
  int mParticleOffsetX = 0;
  int mParticleOffsetY = 0;
  AttachmentID mAttachmentID = AttachmentID::ATTACHMENTID_NULL;
  int mSummonCounter = 0;
  ReanimationID mBodyReanimID = ReanimationID::REANIMATIONID_NULL;
  float mScaleZombie = 1.0f;
  float mVelZ = 0.0f;
  float mOriginalAnimRate = 0.0f;
  ReanimationID mSpecialHeadReanimID = ReanimationID::REANIMATIONID_NULL;
  int mLastPortalX = -1;

  Zombie() = default;
  Zombie(const Zombie &) = delete;
  Zombie &operator=(const Zombie &) = delete;
  ~Zombie() override;

  virtual ZombieType GetType() const = 0;
  const ZombieDefinition &GetDefinition() const;

  /// @brief Initialize the Zombie
  /// @param theRow The Zombie Row
  /// @param theVariant Is a variant Zombie (Toggle visual alt)
  /// @param theParentZombie [OPTIONAL] Parent Zombie (Disco, Bobsled Leader)
  /// @param theFromWave Wave from where the Zombie was spawned
  void ZombieInitialize(int theRow, bool theVariant, Zombie *theParentZombie, int theFromWave);

  /// @brief Update the Zombie's animation
  void Animate();

  /// @brief Check if prey (Plant or Hypno Zombie) was caught
  void CheckIfPreyCaught();

  /// @brief Deal eating damage to a Zombie
  /// @param theZombie The Zombie to deal eating damage
  void EatZombie(Zombie *theZombie);

  /// @brief Deal eating damage to a Plant
  /// @param thePlant The Plant to deal eating damage
  void EatPlant(Plant *thePlant);

  /// @brief Update the Zombie
  void Update();

  /// @brief Destroy the Zombie without dropping loot, can't be used after this
  void DieNoLoot();

  /// @brief Destroy the Zombie and leave loot, can't be used after this
  void DieWithLoot();

  /// @brief Deal damage to the Zombie
  /// @param theDamage Damage to deal
  /// @param theDamageFlags Bitmask of damage types
  void TakeDamage(int theDamage, unsigned int theDamageFlags);

  /// @brief Change the row of the Zombie
  /// @param theRow The row to switch to
  void SetRow(int theRow);

  /// @brief Calculate the Y position of the Zombie based on the row
  /// @param theRow The row for reference
  /// @return The resulted Y position
  float GetPosYBasedOnRow(int theRow);

  /// @brief Is the Zombie affected by these damage flags
  /// @param theDamageFlags Bitmask of damage types
  bool EffectedByDamage(unsigned int theDamageRangeFlags);

  /// @brief Pick a random speed for the Zombie
  void PickRandomSpeed();

  /// @brief Get a Plant that gets affected by an attack
  /// @param theAttackType The attack to be checked against the Plant
  /// @return The Plant that can get affected by the attack type or nullptr if it doesn't exist
  Plant *FindPlantTarget(ZombieAttackType theAttackType);

  /// @brief Squish Plants that are affected by the attack
  /// @param theAttackType The attack to be checked against the Plant
  void CheckSquish(ZombieAttackType theAttackType);

  /// @brief Make the Zombie rise from a Grave
  /// @param theCol The column from where to rise
  /// @param theRow The row from where to rise
  void RiseFromGrave(int theCol, int theRow);

  /// @brief Update the grave rising
  void UpdateZombieRiseFromGrave();

  /// @brief Update the state based on the bitmask of damage types
  void UpdateDamageStates(unsigned int theDamageFlags);

  /// @brief Update the Pool state
  void UpdateZombiePool();

  /// @brief Check if the Zombie has entered or exited the Pool
  void CheckForPool();

  /// @brief Update the HighGround state
  virtual void UpdateZombieHighGround();

  /// @brief Check if the Zombie has entered or exited the HighGround
  virtual void CheckForHighGround();

  /// @brief Is the Zombie positioned on the HighGround
  /// @return True if it's on HighGround, false otherwise
  bool IsOnHighGround();

  /// @brief Drop the Zombie's loot
  virtual void DropLoot();

  /// @brief Attempt to spawn the Level Award
  bool TrySpawnLevelAward();

  /// @brief Start making Zombie sounds
  void StartZombieSound();

  /// @brief Stop making Zombie sounds
  virtual void StopZombieSound();

  /// @brief Update the Zombie's position
  void UpdateZombiePosition();

  /// @brief Get the Zombie's Collision Hitbox
  /// @return World-Space Rect
  Sexy::Rect GetZombieRect();

  /// @brief Get the Zombie's Attack Hitbox
  /// @return World-Space Rect
  Sexy::Rect GetZombieAttackRect();

  /// @brief Update the Zombie's walking
  void UpdateZombieWalking();

  /// @brief Check if it's standing on a Spikeweed
  /// @return Spikeweed or nullptr if there is none
  Plant *IsStandingOnSpikeweed();

  /// @brief Check the step the Zombie took
  void CheckForZombieStep();

  /// @brief Override the colors of the particles to match the Zombie's color
  /// @param aParticle The particle system to update
  void OverrideParticleColor(TodParticleSystem *theParticle) const;

  /// @brief Override the scale of the particles to match the Zombie's scale
  /// @param aParticle The particle system to update
  void OverrideParticleScale(TodParticleSystem *theParticle) const;

  /// @brief Override the scale of the particles to match the Zombie's scale
  /// @param aParticle The particle system to update
  void PoolSplash(bool theInToPoolSound);

  /// @brief Is the Zombie walking backwards
  /// @return True if the Zombie is walking backwards, false otherwise
  bool IsWalkingBackwards();

  /// @brief Attach a particle system to the Zombie
  /// @param thePosX The X position relative to the Zombie
  /// @param thePosY The Y positon relative to the Zombie
  /// @param theEffect The particle effect to use
  /// @return Particle System
  TodParticleSystem *AddAttachedParticle(int thePosX, int thePosY, ParticleEffect theEffect);

  /// @brief Update the Zombie's Falling State
  void UpdateZombieFalling();

  /// @brief Update the Zombie's Garlic re-route state
  void UpdateYuckyFace();

  /// @brief Updates the Zombie's logic while it is in its playing/active state
  void UpdatePlaying();

  /// @brief Initiates the Zombie's eating animation and attack behavior
  void StartEating();

  /// @brief Stops the Zombie's eating animation and attack behavior
  void StopEating();

  /// @brief Updates the animation speed of the Zombie based on its current state
  void UpdateAnimSpeed();

  /// @brief Shows all Reanimation tracks that match the given prefix on the specified render group
  /// @param theTrackPrefix Prefix string used to match animation track names
  /// @param theRenderGroup Render group to assign to the matched tracks
  void ReanimShowPrefix(const char *theTrackPrefix, int theRenderGroup);

  /// @brief Plays the appropriate death animation based on the damage flags received
  /// @param theDamageFlags Bitmask of damage types that caused the Zombie's death
  void PlayDeathAnim(unsigned int theDamageFlags);

  /// @brief Updates the Zombie's death sequence each tick
  void UpdateDeath();

  /// @brief Loads and returns the Reanimation resource for the given Reanimation type
  /// @param theReanimationType The type of Reanimation to load
  /// @return Pointer to the loaded Reanimation object
  Reanimation *LoadReanim(ReanimationType theReanimationType);

  /// @brief Applies damage directly to the Zombie's body
  /// @param theDamage Amount of damage to apply
  /// @param theDamageFlags Bitmask of damage type flags
  void TakeBodyDamage(int theDamage, unsigned int theDamageFlags);

  /// @brief Updates the Zombie's Reanimation state each tick
  void UpdateReanim();

  /// @brief Retrieves the world position of a named Reanimation track
  /// @param theTrackName Name of the track to look up
  /// @param thePosX Output parameter receiving the track's X position
  /// @param thePosY Output parameter receiving the track's Y position
  void GetTrackPosition(const char *theTrackName, float &thePosX, float &thePosY);

  /// @brief Loads the default plain Zombie Reanimation data
  /// @param theWithDuckyTube True to show the ducky tube out of the pool too
  void LoadPlainZombieReanim(bool theWithDuckyTube = false);

  /// @brief Shows a specific Reanimation track on the given render group
  /// @param theTrackName Name of the track to show
  /// @param theRenderGroup Render group to assign to the track
  void ReanimShowTrack(const char *theTrackName, int theRenderGroup);

  /// @brief Plays the appropriate sound effect for this Zombie appearing on the board
  void PlayZombieAppearSound();

  /// @brief Checks whether this Zombie is currently airborne
  /// @return True if the Zombie is flying, false otherwise
  bool IsFlying() const;

  /// @brief Detaches and drops the Zombie's head based on the damage type received
  /// @param theDamageFlags Bitmask of damage type flags that caused the head loss
  void DropHead(unsigned int theDamageFlags);

  /// @brief Determines whether this Zombie can target a specific plant with a given attack type
  /// @param thePlant Pointer to the plant being evaluated as a target
  /// @param theAttackType The type of attack being considered
  /// @return True if the Zombie can target the plant, false otherwise
  bool CanTargetPlant(Plant *thePlant, ZombieAttackType theAttackType);

  /// @brief Updates the ladder-climbing Zombie's logic each tick
  void UpdateClimbingLadder();

  /// @brief Returns the damage index for the Zombie's body
  /// @return Integer index representing the current body damage state
  int GetBodyDamageIndex() const;

  /// @brief Applies a burn effect to this Zombie
  void ApplyBurn();

  /// @brief Updates the burn effect on the Zombie each tick
  void UpdateBurn();

  /// @brief Checks whether the Zombie is currently not in a walking state
  /// @return True if the Zombie is not walking, false otherwise
  virtual bool ZombieNotWalking();

  /// @brief Searches for and returns a valid Zombie to target
  /// @return Pointer to the targeted Zombie, or nullptr if none found
  Zombie *FindZombieTarget();

  /// @brief Plays a named Reanimation track on this Zombie with the specified parameters
  /// @param theTrackName Name of the animation track to play
  /// @param theLoopType Whether the animation should loop or play once
  /// @param theBlendTime Duration in ticks to blend from the current animation
  /// @param theAnimRate Playback rate multiplier for the animation
  void PlayZombieReanim(const char *theTrackName, ReanimLoopType theLoopType, int theBlendTime, float theAnimRate);

  /// @brief Transitions the Zombie into its walk animation
  /// @param theBlendTime Duration in ticks to blend from the current animation
  void StartWalkAnim(int theBlendTime);

  /// @brief Creates and attaches a secondary Reanimation to this Zombie at the given offset
  /// @param thePosX X offset for the attached Reanimation
  /// @param thePosY Y offset for the attached Reanimation
  /// @param theReanimType Type of Reanimation to attach
  /// @return Pointer to the newly created attached Reanimation
  Reanimation *AddAttachedReanim(int thePosX, int thePosY, ReanimationType theReanimType);

  /// @brief Pulls the Zombie under the water (used by Tangle Kelp and similar)
  void DragUnder();

  /// @brief Configures the door arm track visibility on a Reanimation object
  /// @param aReanim Pointer to the Reanimation to configure
  /// @param theShow True to show door arms, false to hide them
  static void SetupDoorArms(Reanimation *theReanim, bool theShow);

  /// @brief Sets up render layer ordering for a Reanimation based on the ZombieType
  /// @param aReanim Pointer to the Reanimation to configure
  /// @param theZombieType The ZombieType used to determine layer setup
  static void SetupReanimLayers(Reanimation *theReanim, ZombieType theZombieType);

  /// @brief Checks whether the Zombie is currently on the game board
  /// @return True if the Zombie is on the board, false otherwise
  bool IsOnBoard();

  /// @brief Calculates the predicted X position of a Zombie target after a given travel time
  /// @param theTime Time in seconds to project the Zombie's position forward
  /// @return Predicted X world coordinate of the Zombie target
  float ZombieTargetLeadX(float theTime);

  /// @brief Applies a squish kill to all zombies and plants within the specified grid square
  /// @param theX Grid X coordinate of the square to squish
  /// @param theY Grid Y coordinate of the square to squish
  /// @param theAttackType The attack type to attribute to the squish damage
  void SquishAllInSquare(int theX, int theY, ZombieAttackType theAttackType);

  /// @brief Sets whether a specific Reanimation track should ignore the clip rectangle
  /// @param theTrackName Name of the track to configure
  /// @param theIgnoreClipRect True to disable clipping on the track, false to re-enable it
  void ReanimIgnoreClipRect(const char *theTrackName, bool theIgnoreClipRect);

  /// @brief Sets the playback rate for this Zombie's Reanimation
  /// @param theAnimRate Multiplier for the animation speed
  void SetAnimRate(float theAnimRate);

  /// @brief Applies a given animation rate to the Zombie's active Reanimation
  /// @param theAnimRate Multiplier to apply to the current animation speed
  void ApplyAnimRate(float theAnimRate);

  /// @brief Checks whether the Zombie is dead or currently in its dying sequence
  /// @return True if dead or dying, false otherwise
  bool IsDeadOrDying() const;

  /// @brief Triggers the Zombie to walk into the house, ending the game
  void WalkIntoHouse();

  /// @brief Updates the chimney Zombie's logic each tick
  void UpdateZombieChimney();

  /// @brief Detaches and drops the Zombie's arm based on the damage received
  /// @param theDamageFlags Bitmask of damage type flags that caused the arm loss
  void DropArm(unsigned int theDamageFlags);

  /// @brief Checks whether this ZombieType is able to lose body parts
  /// @return True if body parts can be dropped, false otherwise
  bool CanLoseBodyParts() const;

  /// @brief Re-enables clipping on all Reanimation tracks that had it disabled
  void ReanimReenableClipping();

  /// @brief Shows or hides the yucky face reaction on the Zombie
  /// @param theShow True to show the yucky face, false to hide it
  void ShowYuckyFace(bool theShow);

  /// @brief Plays the chewing sound effect synced to the Zombie's eat animation
  void AnimateChewSound();

  /// @brief Triggers the chewing particle/visual effect synced to the Zombie's eat animation
  void AnimateChewEffect();

  /// @brief Processes any queued actions for the Zombie this tick
  void UpdateActions();

  /// @brief Checks whether the Zombie has reached the edge of the board and handles the event
  void CheckForBoardEdge();

  /// @brief Runs over and kills plants/zombies in the Zombie's path (used by lawnmower-type zombies)
  void MowDown();

  /// @brief Updates the logic for a Zombie that has been run over by a lawnmower
  void UpdateMowered();

  /// @brief Preloads all graphical and audio resources for the specified ZombieType
  /// @param theZombieType The ZombieType whose resources should be preloaded
  static void PreloadZombieResources(ZombieType theZombieType);

  /// @brief Updates the Zombiquarium Zombie's logic each tick
  void UpdateZombiquarium();

  /// @brief Searches for and locks onto the closest brain target for the Zombiquarium Zombie
  /// @return True if a valid brain target was found, false otherwise
  bool ZombiquariumFindClosestBrain();

  /// @brief Checks whether this Zombie has a custom yucky face image defined
  /// @return True if a yucky face image exists for this Zombie, false otherwise
  bool HasYuckyFaceImage();

  /// @brief Checks whether this Zombie is a valid target for Tangle Kelp
  /// @return True if the Zombie can be targeted by Tangle Kelp, false otherwise
  bool IsTangleKelpTarget();
  bool IsGrabbedByTangleKelp();

  /// @brief Checks whether this Zombie is immune to fire-based attacks
  /// @return True if the Zombie resists fire damage, false otherwise
  bool IsFireResistant() const;

  /// @brief Enables or disables the mustache accessory on this Zombie
  /// @param theEnableMustache True to show the mustache, false to hide it
  void EnableMustache(bool theEnableMustache);

  /// @brief Enables or disables the future-themed visual variant for this Zombie
  /// @param theEnableFuture True to enable future styling, false to disable it
  void EnableFuture(bool theEnableFuture);

  /// @brief Enables or disables the dancing animation mode for this Zombie
  /// @param theEnableDance True to enable dancing, false to disable it
  void EnableDance(bool theEnableDance);

  /// @brief Spawns daisy flowers at the Zombie's position upon death
  void DoDaisies();

  /// @brief Checks whether the given ZombieType is capable of traversing high ground
  /// @param theZombieType The ZombieType to check
  /// @return True if the type can go on high ground, false otherwise
  static bool ZombieTypeCanGoOnHighGround(ZombieType theZombieType);

  /// @brief Checks whether the given ZombieType can enter pool lanes
  /// @param theZombieType The ZombieType to check
  /// @return True if the type can go in the pool, false otherwise
  static bool ZombieTypeCanGoInPool(ZombieType theZombieType);

  /// @brief Configures the water surface animation track for this Zombie
  /// @param theTrackName Name of the track to set up as a water track
  void SetupWaterTrack(const char *theTrackName);

  /// @brief Reconfigures the Zombie's Reanimation to reflect a lost head state
  void SetupReanimForLostHead();

  /// @brief Reconfigures the Zombie's Reanimation to reflect a lost arm state
  /// @param theDamageFlags Bitmask of damage type flags that caused the arm loss
  void SetupReanimForLostArm(unsigned int theDamageFlags);

  /// @brief Checks whether the Zombie is a valid squash target, optionally ignoring a specific plant
  /// @param theExcept Plant pointer to exclude from the targeting check, or nullptr
  /// @return True if the Zombie is a valid squash target, false otherwise
  bool IsSquashTarget(Plant *theExcept);

  /// @brief Checks whether the given ZombieType is a Zombotany (plant-Zombie hybrid) type
  /// @param theZombieType The ZombieType to check
  /// @return True if the type is a Zombotany variant, false otherwise
  static bool HasTrait(ZombieType theZombieType, ZombieTraits theTrait);
  bool HasTrait(ZombieTraits theTrait) const;
  bool IsGargantuar() const;
  bool IsVehicle() const;
  bool IsZombotany() const;
  static bool IsZombotany(ZombieType theZombieType);

  virtual void Sync(SaveContext &theContext);

  /// @brief Is the Zombie on a pogo stick
  virtual bool IsBouncing() const;
  /// @brief Is the Zombie under water
  virtual bool IsSubmerged() const;
  virtual bool IsBobsledTeamWithSled() const;
  /// @brief Does the Zombie crush Plants as it moves
  virtual bool SquishesPlants() const;
  virtual bool CanBeChilled() const;
  virtual bool CanBeFrozen() const;
  /// @brief Is the Zombie slowed down by the others of its group
  virtual bool IsChilledByGroup();
  virtual void LandFlyer(unsigned int theDamageFlags);

  // What happens to the zombie
  virtual void OnAddedToBoard();
  virtual void OnMindControlled();
  virtual void OnFrozen();
  virtual void OnThawed();
  virtual void OnButtered();
  virtual void OnButterRemoved();
  virtual void OnHelmLost();

  virtual bool CastsShadow();
  /// @brief Is the Zombie in the air, with its shadow on the ground
  virtual bool IsAboveGround();
  virtual ZombieShadow GetShadow();
  virtual float GetShadowScale(const ZombieShadow &theShadow);
  virtual void DrawBody(Sexy::Graphics *theGraphics, const ZombieDrawPosition &theDrawPos, Reanimation *theBodyReanim, int theRenderGroup);
  /// @return False if the Zombie is where any Zombie would be
  virtual bool AdjustDrawPos(ZombieDrawPosition &theDrawPos);

protected:
  // Steps of ZombieInitialize, Update and others that the classes of zombies have on their own.
  virtual void Setup(ZombieSetup &theSetup);
  virtual void UpdateBehavior();
  // Also when it is immobilized or not on the board
  virtual void UpdateEveryFrame();
  // Also when it is immobilized
  virtual void UpdateOnBoard();
  virtual void UpdateBodyReanim(Reanimation *theBodyReanim);
  virtual bool WalksBackwards() const;
  virtual bool IsOutOfReach();
  virtual bool CanBeHitOffScreen() const;
  virtual bool LeavesBody() const;
  virtual void DropCoins(int theX, int theY);

  virtual void OnWalk(Reanimation *theBodyReanim);
  virtual void OnBodyDamage(unsigned int theDamageFlags, std::optional<int> theNewDamageIndex, int theHealthBeforeDamage);
  virtual void OnArmDamage(Reanimation *theBodyReanim);
  virtual void OnArmDropped();
  virtual void OnDropHead(unsigned int theDamageFlags);
  virtual void OnMowered();
  virtual void OnBurning();
  virtual void OnBurnInPlace();
  virtual void OnBurned();
  virtual void OnDying();
  virtual void OnStartDying(float theAnimRate);
  // Returns true when the dying is taken care of, including fading.
  virtual bool UpdateDying(Reanimation *theBodyReanim);
  virtual void OnDeath();

private:
  std::optional<FoleyType> mActiveLoopSound;
  void StopLoopSound();

  ParticleEffect GetHeadParticleEffect() const;
  void HideFaceDecorations();
  void DropMustache(Reanimation *theBodyReanim, float thePosX, float thePosY, int theRenderOrder);
  void DropSunglasses(Reanimation *theBodyReanim, float thePosX, float thePosY, int theRenderOrder);

  // Steps of TrySpawnLevelAward.
  bool CanSpawnLevelAward();
  CoinType GetAdventureAward();
  CoinType GetChallengeAward();

  // Steps of ApplyBurn.
  bool BurnsWithoutRemains() const;
  void BurnInPlace();
  void AddCharredReanim();

  // Steps of PlayDeathAnim and UpdateDeath.
  void RemoveEffectsOnDeath();
  void StartDeathAnim(Reanimation *theBodyReanim);
  void UpdateDeathFall(Reanimation *theBodyReanim);

  void UpdateZombiquariumHunger();
};
