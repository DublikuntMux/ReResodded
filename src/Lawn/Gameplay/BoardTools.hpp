#pragma once

#include <memory>
#include <string>

#include "Common/ConstEnums.hpp"
#include "Objects/PlantType.hpp"
#include "SexyAppFramework/KeyCodes.hpp"
#include "SexyAppFramework/Rect.hpp"

class Board;
class SaveContext;
class CursorObject;
class CursorPreview;
class Plant;
class SeedPacket;
class ToolTipWidget;
class HitResult;
namespace Sexy {
class Graphics;
}

class BoardTools {
public:
  explicit BoardTools(Board &theBoard);
  ~BoardTools();

  std::unique_ptr<CursorObject> mCursorObject;
  std::unique_ptr<CursorPreview> mCursorPreview;
  std::unique_ptr<ToolTipWidget> mToolTip;
  int mPrevMouseX = -1;
  int mPrevMouseY = -1;
  bool mShowShovel = false;
  int mCobCannonCursorDelayCounter = 0;
  int mCobCannonMouseX = 0;
  int mCobCannonMouseY = 0;

  /// @brief Clear the cursor of any object
  void ClearCursor();
  /// @brief Remove the SeedPacket from the Cursor
  void RefreshSeedPacketFromCursor();
  /// @brief Handle a mouse down press with a Plant in Cursor
  void MouseDownWithPlant(int x, int y, int theClickCount);
  /// @brief Handle a mouse down press with a tool
  void HandleCursorClick(int x, int y, int theClickCount, const HitResult &theHitResult);
  /// @brief Handle quick slot and tool selection key binds
  void HandleKeyDown(Sexy::KeyCode theKey);
  void MouseDownWithTool(int x, int y, int theClickCount, CursorType theCursorType);
  /// @brief Draw the Shovel
  /// @param g Graphics object
  void DrawShovel(Sexy::Graphics *g) const;
  /// @brief Update the mouse objects positions
  void UpdateMousePosition();
  void UpdateToolTip();
  /// @brief Update the Board's Cursor
  void UpdateCursor();
  void UpdateCobCannonCursorDelay();
  /// @return SeedType the Cursor holds currently
  SeedType GetSeedTypeInCursor() const;
  /// @brief Shoot the CobCannon if it fits the requirements
  void MouseDownCobcannonFire(int x, int y, int theClickCount);
  /// @brief Pick-Up a specific GameObjectType tool
  void PickUpTool(GameObjectType theObjectType);
  /// @brief Get the rect of the wanted Shovel Button
  /// @return The Shovel button Rect
  Sexy::Rect GetShovelButtonRect() const;
  /// @brief Get the rect of the wanted Zen Garden Button
  /// @param theObjectType The button to get
  /// @param theRect The rect to fill
  void GetZenButtonRect(GameObjectType theObjectType, Sexy::Rect &theRect) const;
  /// @brief Is a Plant currently in the Cursor
  /// @return True if we have a Plant, false otherwise
  bool IsPlantInCursor() const;
  /// @brief Is the Plant in the Gold Wantering Can's Range
  /// @param theMouseX The X coordinate
  /// @param theMouseY The Y coordinate
  /// @param thePlant The Plant to check
  /// @return True if the Plant is in the Gold Watering Can's range, false otherwise
  bool IsPlantInGoldWateringCanRange(int theMouseX, int theMouseY, Plant *thePlant);
  /// @brief Can we use this GameObject (see GameObjectType enum)
  /// @param theGameObject The Type of GameObject to check
  bool CanUseGameObject(GameObjectType theGameObject) const;
  /// @brief Draw the ZenGarden WheelBarrow button
  /// @param g Graphics object
  /// @param theOffsetY Y offset
  void DrawZenWheelBarrowButton(Sexy::Graphics *g, int theOffsetY) const;
  /// @brief Draw the ZenGarden buttons
  /// @param g Graphics object
  void DrawZenButtons(Sexy::Graphics *g) const;
  void Sync(SaveContext &theContext);

private:
  // What a planted upgrade takes over from the plant it replaces
  struct ReplacedPlantSleep {
    bool mIsAwake = false;
    int mWakeUpCounter = 0;
  };

  Board &mBoard;
  /// @brief Update the Board Tooltip
  /// @brief Highlight the Plants at mouse coordinates if they fit the requirements
  void HighlightPlantsForMouse(int theMouseX, int theMouseY);
  void ShowButtonToolTip(const std::string &theLabel, int theX, int theY) const;
  void UpdateIntroZombieToolTip(int theMouseX, int theMouseY);
  void ShowSeedPacketToolTip(const SeedPacket &theSeedPacket);
  const char *GetSeedPacketWarning(const SeedPacket &theSeedPacket, SeedType theUseSeedType);
  void DropPlantFromCursor();
  void DisplayPlantingAdvice(PlantingReason theReason, int theGridX, int theGridY, SeedType theSeedType);
  ReplacedPlantSleep RemovePlantsReplacedBy(int theGridX, int theGridY, SeedType theSeedType);
  void PlacePlantFromCursor(int x, int y, int theGridX, int theGridY, const ReplacedPlantSleep &theReplacedSleep);
  void PlantRestOfColumn(int theGridX, int thePlantedGridY, SeedType theSeedType);
  void MouseDownOnObject(int x, int y, int theClickCount, const HitResult &theHitResult);
  int GetZenToolCharges(StoreItem theStoreItem) const;
  void DrawZenTool(Sexy::Graphics *g, GameObjectType theTool, int theX, int theY, int theOffsetY) const;
  bool CanUseQuickKeyBinds() const;
  GameObjectType GetZenToolAtSlot(int theSlotIndex) const;
  void ToggleShovel();
  void SelectSeedSlot(int theSlotIndex);
  void SelectZenToolSlot(int theSlotIndex);
};
