#pragma once

#include "Common/ConstEnums.hpp"
#include "Objects/PlantType.hpp"

inline constexpr int ZEN_MAX_GRIDSIZE_X = 8;
inline constexpr int ZEN_MAX_GRIDSIZE_Y = 4;

constexpr const float STINKY_SLEEP_POS_Y = 461.0f;

class LawnApp;
class Board;
class Plant;
class GridItem;
class HitResult;
class PottedPlant;
class Reanimation;
namespace Sexy {
class Graphics;
}

class SpecialGridPlacement {
public:
  int mPixelX;
  int mPixelY;
  int mGridX;
  int mGridY;
};

class ZenGarden {
public:
  LawnApp *mApp;
  Board *mBoard = nullptr;
  GardenType mGardenType = GardenType::GARDEN_MAIN;

  ZenGarden();

  void ZenGardenInitLevel(bool theJustSwitchingGardens);
  void DrawPottedPlantIcon(Sexy::Graphics *g, float x, float y, PottedPlant *thePottedPlant) const;
  void DrawPottedPlant(Sexy::Graphics *g, float x, float y, PottedPlant *thePottedPlant, float theScale, bool theDrawPot) const;
  bool IsZenGardenFull(bool theIncludeDroppedPresents) const;
  bool FindOpenZenGardenSpot(int &theSpotX, int &theSpotY) const;
  void AddPottedPlant(PottedPlant *thePottedPlant) const;
  void MouseDownWithTool(int x, int y, CursorType theCursorType) const;
  void MovePlant(Plant *thePlant, int theGridX, int theGridY) const;
  void MouseDownWithMoneySign(Plant *thePlant) const;
  Plant *PlacePottedPlant(int thePottedPlantIndex) const;
  static float PlantPottedDrawHeightOffset(SeedType theSeedType, float theScale);
  static float ZenPlantOffsetX(PottedPlant *thePottedPlant);
  int GetPlantSellPrice(Plant *thePlant) const;
  void ZenGardenUpdate() const;
  void MouseDownWithFullWheelBarrow(int x, int y) const;
  void MouseDownWithEmptyWheelBarrow(Plant *thePlant) const;
  void GotoNextGarden();
  PottedPlant *GetPottedPlantInWheelbarrow() const;
  void RemovePottedPlant(Plant *thePlant) const;
  const SpecialGridPlacement *GetSpecialGridPlacements(int &theCount) const;
  int PixelToGridX(int theX, int theY) const;
  int PixelToGridY(int theX, int theY) const;
  int GridToPixelX(int theGridX, int theGridY) const;
  int GridToPixelY(int theGridX, int theGridY) const;
  void DrawBackdrop(Sexy::Graphics *g) const;
  bool MouseDownZenGarden(int x, int y, int theClickCount, HitResult *theHitResult) const;
  void PlantFulfillNeed(Plant *thePlant) const;
  void PlantWatered(Plant *thePlant) const;
  static PottedPlantNeed GetPlantsNeed(PottedPlant *thePottedPlant);
  void MouseDownWithFeedingTool(int x, int y, CursorType theCursorType) const;
  void DrawPlantOverlay(Sexy::Graphics *g, Plant *thePlant) const;
  PottedPlant *PottedPlantFromIndex(int thePottedPlantIndex) const;
  static bool WasPlantNeedFulfilledToday(PottedPlant *thePottedPlant);
  void PottedPlantUpdate(Plant *thePlant) const;
  void AddHappyEffect(Plant *thePlant) const;
  void RemoveHappyEffect(Plant *thePlant) const;
  void PlantUpdateProduction(Plant *thePlant) const;
  bool CanDropPottedPlantLoot() const;
  void ShowTutorialArrowOnWateringCan() const;
  bool PlantsNeedWater() const;
  void UpdatePlantEffectState(Plant *thePlant) const;
  bool CanUseGameObject(GameObjectType);
  void ZenToolUpdate(GridItem *theZenTool) const;
  void DoFeedingTool(int x, int y, GridItemState theToolType) const;
  void AddStinky() const;
  void StinkyUpdate(GridItem *theStinky) const;
  void OpenStore() const;
  GridItem *GetStinky() const;
  void StinkyPickGoal(GridItem *theStinky) const;
  static bool PlantShouldRefreshNeed(PottedPlant *thePottedPlant);
  void PlantFertilized(Plant *thePlant) const;
  static bool WasPlantFertilizedInLastHour(PottedPlant *thePottedPlant);
  void SetupForZenTutorial() const;
  bool HasPurchasedStinky() const;
  int CountPlantsNeedingFertilizer() const;
  bool AllPlantsHaveBeenFertilized() const;
  void WakeStinky() const;
  bool ShouldStinkyBeAwake() const;
  bool IsStinkySleeping() const;
  static SeedType PickRandomSeedType();
  void StinkyWakeUp(GridItem *theStinky) const;
  void StinkyStartFallingAsleep(GridItem *theStinky) const;
  void StinkyFinishFallingAsleep(GridItem *theStinky, int theBlendTime) const;
  void AdvanceCrazyDaveDialog() const;
  void LeaveGarden() const;
  bool CanDropChocolate() const;
  void FeedChocolateToPlant(Plant *thePlant) const;
  static bool PlantHighOnChocolate(PottedPlant *thePottedPlant);
  bool PlantCanHaveChocolate(Plant *thePlant) const;
  void SetPlantAnimSpeed(Plant *thePlant) const;
  void UpdateStinkyMotionTrail(GridItem *theStinky, bool theStinkyHighOnChocolate) const;
  static void ResetPlantTimers(PottedPlant *thePottedPlant);
  void ResetStinkyTimers() const;
  void UpdatePlantNeeds() const;
  static void RefreshPlantNeeds(PottedPlant *thePottedPlant);
  void PlantSetLaunchCounter(Plant *thePlant) const;
  int PlantGetMinutesSinceHappy(Plant *thePlant) const;
  bool IsStinkyHighOnChocolate() const;
  void StinkyAnimRateUpdate(GridItem *theStinky) const;
  bool PlantCanBeWatered(Plant *thePlant) const;

private:
  void StinkyUpdateSleeping(GridItem *theStinky, Reanimation *theStinkyReanim) const;
  bool StinkyGoToSleep(GridItem *theStinky, Reanimation *theStinkyReanim) const;
  void StinkyCollectCoins(GridItem *theStinky) const;
  void StinkyUpdateWalkAnim(Reanimation *theStinkyReanim) const;
  void StinkyMove(GridItem *theStinky, Reanimation *theStinkyReanim, bool theStinkyHighOnChocolate) const;
  static void StinkyFinishTurning(GridItem *theStinky, Reanimation *theStinkyReanim);
};
