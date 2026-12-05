#pragma once

#include <array>
#include <ctime>
#include <memory>
#include <span>
#include <string>
#include <vector>

#include "Common/ConstEnums.hpp"
#include "Gameplay/BoardBank.hpp"
#include "Gameplay/BoardCompletion.hpp"
#include "Gameplay/BoardDebug.hpp"
#include "Gameplay/BoardFog.hpp"
#include "Gameplay/BoardGrid.hpp"
#include "Gameplay/BoardHitTest.hpp"
#include "Gameplay/BoardIce.hpp"
#include "Gameplay/BoardScenery.hpp"
#include "Gameplay/BoardStats.hpp"
#include "Gameplay/BoardTools.hpp"
#include "Gameplay/BoardTutorial.hpp"
#include "Gameplay/BoardWaves.hpp"
#include "Gameplay/LawnGridSize.hpp"
#include "Objects/Coin.hpp"
#include "Objects/CoinType.hpp"
#include "Objects/GridItem.hpp"
#include "Objects/LawnMower.hpp"
#include "Objects/Plant.hpp"
#include "Objects/PlantType.hpp"
#include "Objects/Projectile.hpp"
#include "Objects/ProjectileType.hpp"
#include "Objects/Zombie.hpp"
#include "Objects/ZombieType.hpp"
#include "SexyAppFramework/Common.hpp"
#include "SexyAppFramework/KeyCodes.hpp"
#include "SexyAppFramework/Rect.hpp"
#include "SexyAppFramework/Widget.hpp"
#include "TodLib/DataArray.hpp"
#include "TodLib/ObjectPool.hpp"

class SaveContext;

inline constexpr unsigned int MAX_PLANTS_SIZE = 1024U;
inline constexpr unsigned int MAX_ZOMBIES_SIZE = 1024U;
inline constexpr unsigned int MAX_PROJECTILE_SIZE = 1024U;
inline constexpr unsigned int MAX_COIN_SIZE = 1024U;
inline constexpr unsigned int MAX_LAWN_MOWER_SIZE = 32U;
inline constexpr unsigned int MAX_GRID_ITEM_SIZE = 128U;
inline constexpr int SPEED_BUTTON_SIZE = 46;

class LawnApp;
class GameButton;
class SeedBank;
class CutScene;
class Challenge;
class Reanimation;
class RenderItem;
class RenderList;
class TodParticleSystem;
namespace Sexy {
class Graphics;
class WidgetManager;
} // namespace Sexy

class Board : public Sexy::Widget {
public:
  LawnApp *mApp;
  ObjectPool<Zombie, ZombieID> mZombies{MAX_ZOMBIES_SIZE, "zombies"};
  // False only when no zombie is mind controlled, so most zombies can skip looking for zombies to eat.
  bool mMayHaveMindControlledZombies = true;
  // False only when no tangle kelp holds a zombie, so zombies can skip looking for one holding them.
  bool mMayHaveTangleKelpTargets = true;
  ObjectPool<Plant, PlantID> mPlants{MAX_PLANTS_SIZE, "plants"};
  ObjectPool<Projectile> mProjectiles{MAX_PROJECTILE_SIZE, "projectiles"};
  ObjectPool<Coin, CoinID> mCoins{MAX_COIN_SIZE, "coins"};
  DataArray<LawnMower> mLawnMowers;
  DataArray<GridItem> mGridItems;

  BoardScenery mScenery{*this};
  BoardGrid mGrid{*this};
  BoardWaves mWaves{*this};
  BoardFog mFog{*this};
  BoardIce mIce{*this};
  BoardTutorial mTutorial{*this};
  BoardTools mTools{*this};
  BoardHitTest mHitTest{*this};
  BoardBank mBank{*this};
  BoardCompletion mCompletion{*this};
  BoardStats mStats{*this};
  BoardDebug mDebug{*this};

  std::unique_ptr<SeedBank> mSeedBank;
  std::unique_ptr<GameButton> mMenuButton;
  std::unique_ptr<GameButton> mStoreButton;
  std::unique_ptr<GameButton> mSpeedButton;
  bool mIgnoreMouseUp = false;
  std::unique_ptr<CutScene> mCutScene;
  std::unique_ptr<Challenge> mChallenge;

  bool mPaused = false;
  int mShakeCounter = 0;
  int mShakeAmountX = 0;
  int mShakeAmountY = 0;
  int mLevel = 0;
  int mMainCounter = 0;
  int mEffectCounter = 0;
  int mDrawCount = 0;
  unsigned int mBoardRandSeed;
  std::array<std::array<ReanimationID, 12>, MAX_GRID_SIZE_Y> mFwooshID{};
  int mFwooshCountDown = 0;
  int mTimeStopCounter = 0;
  std::time_t mGameID;

  explicit Board(LawnApp *theApp);
  ~Board() override;

  /// @brief Dispose of the Board objects manually
  void DisposeBoard() const;

  /// @brief Draw all GameObjects to the Board
  /// @param g Graphics object
  void DrawGameObjects(Sexy::Graphics *g);

  /// @brief Does the Board have any Zombies (That aren't MindControlled)
  /// @return True if there are any non-MindControlled Zombies, false otherwise
  bool AreEnemyZombiesOnScreen();

  /// @brief Get the lower in the row
  /// @param theRow The row to check
  /// @return LawnMower or nullptr if it doesn't exist
  LawnMower *FindLawnMowerInRow(int theRow);

  /// @brief Save the game
  /// @param theFileName The name of the save file
  void SaveGame(const std::string &theFileName);

  /// @brief Load the game state from the save file
  /// @return True if it loaded successfully, false otherwise
  bool LoadGame(const std::string &theFileName);

  void InitLevel();

  /// @brief Start the level
  void StartLevel();
  Plant *AddPlant(int theGridX, int theGridY, SeedType theSeedType, SeedType theImitaterType = SeedType());

  /// @brief Add a Projectile to the Board
  /// @param theX The X coordinate
  /// @param theY The Y coordinate
  /// @param theRenderOrder The render order to draw the Projectile on
  /// @param theRow The row to spawn the Projectile on
  /// @param theProjectileType The type of Projectile to setup
  Projectile *AddProjectile(int theX, int theY, int theRenderOrder, int theRow, ProjectileType theProjectileType);
  template <typename T>
  T *AddProjectile(int theX, int theY, int theRenderOrder, int theRow) {
    return static_cast<T *>(AddProjectile(theX, theY, theRenderOrder, theRow, ProjectileType::Of<T>()));
  }

  /// @brief Add a Coin to the Board
  /// @param theX The Coin X coordinate
  /// @param theY The Coin Y coordinate
  /// @param theCoinType The CoinType to use
  /// @param theCoinMotion The Motion to spawn with (see CoinMotion enum)
  Coin *AddCoin(int theX, int theY, CoinType theCoinType, CoinMotion theCoinMotion);
  template <typename T>
  T *AddCoin(int theX, int theY, CoinMotion theCoinMotion) {
    return static_cast<T *>(AddCoin(theX, theY, CoinType::Of<T>(), theCoinMotion));
  }

  /// @brief Remove all zombies from the Board
  void RemoveAllZombies();

  /// @brief Remove all zombies that are bound to cutscenes
  void RemoveCutsceneZombies();

  /// @return False in the side areas of the screen while the level is played: they are not part of the lawn
  bool IsPointVisible(int x, int y) override;
  /// @brief On Mouse Movement
  void MouseMove(int x, int y) override;

  /// @brief On Mouse Drag
  void MouseDrag(int x, int y) override;

  /// @brief Handle a mouse down press
  void MouseDown(int x, int y, int theClickCount) override;

  /// @brief Handle a mouse up de-press
  void MouseUp(int x, int y, int theClickCount) override;

  /// @brief Process a keyboard character press
  /// @param theChar SexyChar that was pressed (UTF-8 friendly)
  void KeyChar(SexyChar theChar) override;

  /// @brief Process a KeyCode press
  /// @param theKey KeyCode that has been pressed
  void KeyDown(Sexy::KeyCode theKey) override;

  /// @brief Update the widget
  void Update() override;

  /// @brief Update the Widgets currently active (MarkDirty + BringToFront)
  /// @return The position of the board when the camera shows the house
  int GetHouseCameraX() const;
  /// @return The position of the board when the camera shows the street
  int GetStreetCameraX() const;
  void UpdateLayers();

  /// @brief Draw the Widget
  /// @param g Graphics object
  void Draw(Sexy::Graphics *g) override;

  /// @brief Pause the gameplay
  /// @param the pause state
  void Pause(bool thePause);

  /// @brief Try to save the current state to the profile's save folder
  void TryToSaveGame();

  /// @brief Can we save the game
  /// @return True if the game can be saved, false otherwise
  bool NeedSaveGame() const;

  /// @brief Delete all arrays that the board has
  void ProcessDeleteQueue();

  /// @return True if the player chooses the SeedPackets, false otherwise
  bool ChooseSeedsOnCurrentLevel() const;

  /// @return The max number of plants in the SeedBank
  int GetNumSeedsInBank() const;

  /// @brief Update every GameObject on the Board
  void UpdateGameObjects();

  /// @brief Can we interact with the Board buttons
  /// @return	True if we can interact
  bool CanInteractWithBoardButtons() const;

  /// @brief Count all Sunflowers on the Board
  /// @return The Sunflower count
  int CountSunFlowers();

  /// @return The SeedPacket's X coordinate in the SeedBank
  /// @param theIndex Index in SeedBank
  int GetSeedPacketPositionX(int theIndex) const;

  /// @brief Get the ID of a Zombie
  /// @param theZombie The Zombie
  /// @return ZombieID
  ZombieID ZombieGetID(const Zombie *theZombie) const;

  /// @brief Get a Zombie from it's ID
  /// @param theZombieID The ID of an Zombie
  /// @return Zombie or assert if it doesn't exist
  Zombie *ZombieGet(ZombieID theZombieID) const;

  /// @brief Draw the ice
  /// @param theZombieID The ID of an Zombie
  /// @return Zombie or nullptr if it doesn't exist
  Zombie *ZombieTryToGet(ZombieID theZombieID) const;

  /// @brief Shake the board on the X and Y axis
  /// @param theShakeAmountX The X Factor
  /// @param theShakeAmountY The Y Factor
  void ShakeBoard(int theShakeAmountX, int theShakeAmountY);

  /// @brief Count every non-triggered lawnmower
  int CountUntriggerLawnMowers();

  /// @return Live (not dead) Zombie objects on the board
  auto Zombies() {
    return LivePoolObjects(mZombies);
  }

  /// @return Live (not dead) Plant objects on the board
  auto Plants() {
    return LivePoolObjects(mPlants);
  }

  /// @return Live (not dead) Projectile objects on the board
  auto Projectiles() {
    return LivePoolObjects(mProjectiles);
  }

  /// @return Live (not dead) Coin objects on the board
  auto Coins() {
    return LivePoolObjects(mCoins);
  }

  /// @return Live (not dead) LawnMower objects on the board
  auto LawnMowers() {
    return DataArrayLiveObjects(mLawnMowers);
  }

  /// @return Live (not dead) TodParticleSystem objects in the effect system
  DataArrayPointerRange<DataArray<TodParticleSystem, ParticleSystemID>, true> Particles() const;

  /// @return Live (not dead) Reanimation objects in the effect system
  DataArrayPointerRange<DataArray<Reanimation, ReanimationID>, true> Reanimations() const;

  /// @return Live (not dead) GridItem objects on the board
  auto GridItems() {
    return DataArrayLiveObjects(mGridItems);
  }

  /// @brief Initiates the level's zombie waves
  /// @param theZombieType The ZombieType to add
  /// @param theRow The row to spawn the Zombie on
  /// @param theFromWave The wave the Zombie was spawned from
  /// @return The new Zombie or nullptr if failed
  Zombie *AddZombieInRow(ZombieType theZombieType, int theRow, int theFromWave);
  /// @brief Add a Zombie of the same class that belongs to a Zombie
  /// @return The new Zombie or nullptr if failed
  Zombie *AddFollower(Zombie &theLeader);
  bool HasRoomForZombie() const;

  /// @brief Stop all Zombie Sounds on the Board
  void StopAllZombieSounds();

  /// @brief Draw the Bottom UI
  /// @param g Graphics object
  void DrawUIBottom(Sexy::Graphics *g) const;

  /// @brief Draw the Top UI
  /// @param g Graphics object
  void DrawUITop(Sexy::Graphics *g);

  /// @brief Kill all Plants in a radius
  /// @param theX The Circle's X Coordinate
  /// @param theY	The Circle's Y Coordinate
  /// @param theRadius The Circle's Radius
  void KillAllPlantsInRadius(int theX, int theY, int theRadius);

  /// @brief Setup the Survival stage
  void InitSurvivalStage();

  /// @brief Get UmbrellaLeaf at the grid coordinate
  /// @param theRenderLayer The layer to calculate from (see RenderLayer enum)
  /// @param theRow The row for reference
  /// @param theLayerOffset Additional offset for the layer
  /// @return UmbrellaLeaf or nullptr if it doesn't exist
  static int MakeRenderOrder(RenderLayer theRenderLayer, int theRow, int theLayerOffset);

  /// @brief Update the gameplay (Objects, events, etc)
  void UpdateGame();

  /// @return Flags that determine the recommendation of the seed (see NotRecommend)
  /// @param theSeedType The SeedType to check
  unsigned int SeedNotRecommendedForLevel(SeedType theSeedType) const;

  /// @brief Draw the Top-Right UI
  /// @param g Graphics object
  void DrawTopRightUI(Sexy::Graphics *g) const;

  /// @brief Get the bottom-most LawnMower
  /// @return The LawnMower or nullptr if it doesn't exist
  LawnMower *GetBottomLawnMower();

  /// @brief Do the Jalapeno Fwoosh on a row
  /// @param theRow The row to create the effect on
  void DoFwoosh(int theRow);

  /// @brief Update the Jalapeno Fwoosh instances
  void UpdateFwoosh();

  int CountPlantByType(SeedType theSeedType);

  /// @return std::vector of Zombies that are in the radius
  /// @param theX The Circle's X Coordinate
  /// @param theY	The Circle's Y Coordinate
  /// @param theRadius The Circle's Radius
  /// @param theRowRange Max row distance it can check
  /// @param theDamageRangeFlags Damage Flags to filter the Zombies
  std::vector<Zombie *> GetZombiesInRadius(int theRow, int theX, int theY, int theRadius, int theRowRange, unsigned int theDamageRangeFlags);

  /// @brief Kill all Zombies found in the radius
  /// @param theX The Circle's X Coordinate
  /// @param theY	The Circle's Y Coordinate
  /// @param theRadius The Circle's Radius
  /// @param theRowRange Max row distance it can check
  /// @param theDamageRangeFlags Damage Flags to filter the Zombies
  void KillAllZombiesInRadius(int theRow, int theX, int theY, int theRadius, int theRowRange, bool theBurn, unsigned int theDamageRangeFlags);

  /// @brief Get the extra width of the SeedBank
  /// @return The width in pixels
  int GetSeedBankExtraWidth() const;

  /// @brief Get the BossZombie
  /// @return BossZombie or nullptr if it doesn't exist
  Zombies::Boss *GetBossZombie();

  /// @brief Get the amount of Gargantuars on the Board
  /// @return Amount of alive Gargantuars
  int GetLiveGargantuarCount();

  /// @brief Is the SeedBank a ConveyorBelt
  /// @return True if the level has a ConveyorBelt, false otherwise
  bool HasConveyorBeltSeedBank() const;

  /// @brief Add a Plant to the Board
  /// @param theGridX The Grid X Coordinate
  /// @param theGridY The Grid Y Coordinate
  /// @param theSeedType The SeedType of the Plant
  /// @param theImitaterType The actual SeedType if theSeedType == SeedType::Of<Plants::Imitater>()
  Plant *NewPlant(int theGridX, int theGridY, SeedType theSeedType, SeedType theImitaterType = SeedType());

  /// @brief Summon Planting Effects at set coordinates, optionally for a specific plant
  /// @param theGridX The grid X coordinate
  /// @param theGridY The grid Y coordinate
  /// @param thePlant [OPTIONAL] Plant pointer for additional offsets
  void DoPlantingEffects(int theGridX, int theGridY, Plant *thePlant);

  /// @brief Count every non-dying, non-mind-controlled zombie on the Board
  int CountZombiesOnScreen();

  /// @return The level (or Survival/LastStand stage) random number generation seed
  unsigned int GetLevelRandSeed() const;

  /// @brief Initiate the LawnMowers for the current level
  void InitLawnMowers();

  void RemoveParticleByType(ParticleEffect theEffectType) const;

  /// @brief Did Crazy Dave finish talking in Vasebreaker
  /// @return True if CrazyDave is talking during a Vasebreaker level, false otherwise
  bool IsScaryPotterDaveTalking() const;

  /// @brief Freeze the effects and animation on the Board for animations
  /// @param theFreeze The freeze state
  void FreezeEffectsForCutscene(bool theFreeze) const;

  /// @brief Remove all zombies that can't persist a repick
  void RemoveZombiesForRepick();

  /// @return Number of zombies of a type
  /// @param theZombieType The type to count
  int CountZombieByType(ZombieType theZombieType);

  void Sync(SaveContext &theContext);

private:
  void PlayBoardButtonSound(int theClickCount) const;
  void AddBossRenderItems(RenderList &theList, Zombies::Boss *theBossZombie) const;
  void AddPlantRenderItems(RenderList &theList);
  void AddZombieRenderItems(RenderList &theList);
  void AddObjectRenderItems(RenderList &theList);
  int GetBottomUIZPos() const;
  void AddUIRenderItems(RenderList &theList);
  void DrawRenderItem(Sexy::Graphics *g, const RenderItem &theItem, Zombies::Boss *theBossZombie);
  void InitSeedBank();
  void FillSeedBank(std::span<const SeedType> theSeeds) const;
};

/// @brief Get how much do 2 Rectangles overlap
/// @param rect1 The first Rectangle
/// @param rect2 The second Rectangle
/// @return The maximum overlap between the 2 Rectangles
int GetRectOverlap(const Sexy::Rect &theRect1, const Sexy::Rect &theRect2);

/// @brief Does the Circle overlap the Rectangle
/// @param theCircleX The circle's X coordinate
/// @param theCircleY The circle's Y coordinate
/// @param theRadius The circle's radius
/// @param theRect The Rectangle
/// @return True if the Rectangle and The Circle overlap, false otherwise
bool GetCircleRectOverlap(int theCircleX, int theCircleY, int theRadius, const Sexy::Rect &theRect);
