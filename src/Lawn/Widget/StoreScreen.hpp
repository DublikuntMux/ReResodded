#pragma once

#include <memory>
#include <string>

#include "Common/ConstEnums.hpp"
#include "Save/PlayerInfo.hpp"
#include "SexyAppFramework/Common.hpp"
#include "SexyAppFramework/Dialog.hpp"
#include "SexyAppFramework/Graphics.hpp"
#include "SexyAppFramework/SexyAppBase.hpp"
#include "SexyAppFramework/Widget.hpp"
#include "TodLib/ObjectPool.hpp"

inline constexpr int MAX_PAGE_SPOTS = 8;
inline constexpr int MAX_PURCHASES = 80;

class Coin;
class LawnApp;
class PlayerInfo;
class NewLawnButton;

class StoreScreen : public Sexy::Dialog {
private:
  static constexpr int STORE_SCREEN_BACK = 100;
  static constexpr int STORE_SCREEN_PREV = 101;
  static constexpr int STORE_SCREEN_NEXT = 102;

public:
  static constexpr Sexy::DialogKey KEY{};

  LawnApp *mApp;
  std::unique_ptr<NewLawnButton> mBackButton;
  std::unique_ptr<NewLawnButton> mPrevButton;
  std::unique_ptr<NewLawnButton> mNextButton;
  std::unique_ptr<Sexy::Widget> mOverlayWidget;
  int mStoreTime = 0;
  std::string mBubbleText;
  int mBubbleCountDown = 0;
  bool mBubbleClickToContinue = false;
  int mAmbientSpeechCountDown = 200;
  int mPreviousAmbientSpeechIndex = -1;
  StorePages mPage = StorePages::STORE_PAGE_SLOT_UPGRADES;
  StoreItem mMouseOverItem = StoreItem::STORE_ITEM_INVALID;
  int mHatchTimer = 0;
  bool mHatchOpen = true;
  int mShakeX = 0;
  int mShakeY = 0;
  int mStartDialog = -1;
  bool mEasyBuyingCheat = false;
  bool mWaitForDialog = false;
  PottedPlant mPottedPlantSpecs{};
  ObjectPool<Coin, CoinID> mCoins{1024U, "coins"};
  bool mDrawnOnce = false;
  bool mGoToTreeNow = false;
  bool mPurchasedFullVersion = false;
  bool mTrialLockedWhenStoreOpened;
  bool mInCutscene = false;

  explicit StoreScreen(LawnApp *theApp);
  ~StoreScreen() override;

  StoreItem GetStoreItemType(int theSpotIndex) const;
  bool IsFullVersionOnly(StoreItem theStoreItem) const;
  static bool IsPottedPlant(StoreItem theStoreItem);
  bool IsComingSoon(StoreItem theStoreItem) const;
  bool IsItemSoldOut(StoreItem theStoreItem) const;
  bool IsItemUnavailable(StoreItem theStoreItem) const;
  static void GetStorePosition(int theSpotIndex, int &thePosX, int &thePosY);
  void DrawItemIcon(Sexy::Graphics *g, int theItemPosition, StoreItem theItemType, bool theIsForHighlight);
  void DrawItem(Sexy::Graphics *g, int theItemPosition, StoreItem theItemType);
  void Draw(Sexy::Graphics *g) override;
  void DrawOverlay(Sexy::Graphics *g) override;
  void SetBubbleText(int theCrazyDaveMessage, int theTime, bool theClickToContinue);
  void UpdateMouse();
  void StorePreload() const;
  bool CanInteractWithButtons() const;
  void Update() override;
  void AddedToManager(Sexy::WidgetManager *theWidgetManager) override;
  void RemovedFromManager(Sexy::WidgetManager *theWidgetManager) override;
  void ButtonPress(int theId) override;
  bool IsPageShown(StorePages thePage) const;
  void ButtonDepress(int theId) override;
  void KeyChar(SexyChar theChar) override;
  static int GetItemCost(const PlayerInfo &thePlayer, StoreItem theStoreItem);
  bool CanAffordItem(StoreItem theStoreItem) const;
  void PurchaseItem(StoreItem theStoreItem);
  void AdvanceCrazyDaveDialog();
  void MouseDown(int x, int y, int theClickCount) override;
  void EnableButtons(bool theEnable) const;
  void SetupForIntro(int theDialogIndex);

private:
  StoreItem FindItemAt(int x, int y) const;
  int GetItemMessage(StoreItem theStoreItem) const;
  bool ShowItemMessage(StoreItem theStoreItem);
  void UpdateCutscene();
  void UpdateHatch();
  void ShakeButtons(int theDeltaX, int theDeltaY) const;
  void UpdateBubble();
  void UpdateAmbientSpeech();

  int WaitForDialog(Sexy::Dialog &theDialog);
  bool AskYesNo(const std::string &theHeader, const std::string &theBody);
  void ShowDialog(const std::string &theHeader, const std::string &theBody);
  void ApplyPurchase(StoreItem theStoreItem);
  void AddConsumables(StoreItem theStoreItem, int theCount) const;
  void PurchasePacketUpgrade();
  void PurchaseTreeOfWisdom();
  void PurchasePottedPlant(StoreItem theStoreItem);
  void StartCutsceneIfAllPlantsOwned();
};

class StoreScreenOverlay : public Sexy::Widget {
public:
  StoreScreen *mParent;

  explicit StoreScreenOverlay(StoreScreen *theParent);
  void Draw(Sexy::Graphics *g) override;
};
