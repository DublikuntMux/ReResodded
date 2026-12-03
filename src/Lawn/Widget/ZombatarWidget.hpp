#pragma once

#include <array>
#include <memory>

#include "Save/PlayerInfo.hpp"
#include "SexyAppFramework/Color.hpp"
#include "SexyAppFramework/EnumUtils.hpp"
#include "SexyAppFramework/Graphics.hpp"
#include "SexyAppFramework/Image.hpp"
#include "SexyAppFramework/Rect.hpp"
#include "SexyAppFramework/Widget.hpp"
#include "Widget/GameButton.hpp"

class LawnApp;
class Zombie;

enum class ZombatarItem : int {
  ZOMBATAR_CLOTHES_1,
  ZOMBATAR_CLOTHES_2,
  ZOMBATAR_CLOTHES_3,
  ZOMBATAR_CLOTHES_4,
  ZOMBATAR_CLOTHES_5,
  ZOMBATAR_CLOTHES_6,
  ZOMBATAR_CLOTHES_7,
  ZOMBATAR_CLOTHES_8,
  ZOMBATAR_CLOTHES_9,
  ZOMBATAR_CLOTHES_10,
  ZOMBATAR_CLOTHES_11,
  ZOMBATAR_CLOTHES_12,

  ZOMBATAR_HATS_1,
  ZOMBATAR_HATS_2,
  ZOMBATAR_HATS_3,
  ZOMBATAR_HATS_4,
  ZOMBATAR_HATS_5,
  ZOMBATAR_HATS_6,
  ZOMBATAR_HATS_7,
  ZOMBATAR_HATS_8,
  ZOMBATAR_HATS_9,
  ZOMBATAR_HATS_10,
  ZOMBATAR_HATS_11,
  ZOMBATAR_HATS_12,
  ZOMBATAR_HATS_13,
  ZOMBATAR_HATS_14,

  ZOMBATAR_HAIR_1,
  ZOMBATAR_HAIR_2,
  ZOMBATAR_HAIR_3,
  ZOMBATAR_HAIR_4,
  ZOMBATAR_HAIR_5,
  ZOMBATAR_HAIR_6,
  ZOMBATAR_HAIR_7,
  ZOMBATAR_HAIR_8,
  ZOMBATAR_HAIR_9,
  ZOMBATAR_HAIR_10,
  ZOMBATAR_HAIR_11,
  ZOMBATAR_HAIR_12,
  ZOMBATAR_HAIR_13,
  ZOMBATAR_HAIR_14,
  ZOMBATAR_HAIR_15,
  ZOMBATAR_HAIR_16,

  ZOMBATAR_EYEWEAR_1,
  ZOMBATAR_EYEWEAR_2,
  ZOMBATAR_EYEWEAR_3,
  ZOMBATAR_EYEWEAR_4,
  ZOMBATAR_EYEWEAR_5,
  ZOMBATAR_EYEWEAR_6,
  ZOMBATAR_EYEWEAR_7,
  ZOMBATAR_EYEWEAR_8,
  ZOMBATAR_EYEWEAR_9,
  ZOMBATAR_EYEWEAR_10,
  ZOMBATAR_EYEWEAR_11,
  ZOMBATAR_EYEWEAR_12,
  ZOMBATAR_EYEWEAR_13,
  ZOMBATAR_EYEWEAR_14,
  ZOMBATAR_EYEWEAR_15,
  ZOMBATAR_EYEWEAR_16,

  ZOMBATAR_FACIALHAIR_1,
  ZOMBATAR_FACIALHAIR_2,
  ZOMBATAR_FACIALHAIR_3,
  ZOMBATAR_FACIALHAIR_4,
  ZOMBATAR_FACIALHAIR_5,
  ZOMBATAR_FACIALHAIR_6,
  ZOMBATAR_FACIALHAIR_7,
  ZOMBATAR_FACIALHAIR_8,
  ZOMBATAR_FACIALHAIR_9,
  ZOMBATAR_FACIALHAIR_10,
  ZOMBATAR_FACIALHAIR_11,
  ZOMBATAR_FACIALHAIR_12,
  ZOMBATAR_FACIALHAIR_13,
  ZOMBATAR_FACIALHAIR_14,
  ZOMBATAR_FACIALHAIR_15,
  ZOMBATAR_FACIALHAIR_16,
  ZOMBATAR_FACIALHAIR_17,
  ZOMBATAR_FACIALHAIR_18,
  ZOMBATAR_FACIALHAIR_19,
  ZOMBATAR_FACIALHAIR_20,
  ZOMBATAR_FACIALHAIR_21,
  ZOMBATAR_FACIALHAIR_22,
  ZOMBATAR_FACIALHAIR_23,
  ZOMBATAR_FACIALHAIR_24,

  ZOMBATAR_TIDBITS_1,
  ZOMBATAR_TIDBITS_2,
  ZOMBATAR_TIDBITS_3,
  ZOMBATAR_TIDBITS_4,
  ZOMBATAR_TIDBITS_5,
  ZOMBATAR_TIDBITS_6,
  ZOMBATAR_TIDBITS_7,
  ZOMBATAR_TIDBITS_8,
  ZOMBATAR_TIDBITS_9,
  ZOMBATAR_TIDBITS_10,
  ZOMBATAR_TIDBITS_11,
  ZOMBATAR_TIDBITS_12,
  ZOMBATAR_TIDBITS_13,
  ZOMBATAR_TIDBITS_14,

  ZOMBATAR_ACCESSORY_1,
  ZOMBATAR_ACCESSORY_2,
  ZOMBATAR_ACCESSORY_3,
  ZOMBATAR_ACCESSORY_4,
  ZOMBATAR_ACCESSORY_5,
  ZOMBATAR_ACCESSORY_6,
  ZOMBATAR_ACCESSORY_7,
  ZOMBATAR_ACCESSORY_8,
  ZOMBATAR_ACCESSORY_9,
  ZOMBATAR_ACCESSORY_10,
  ZOMBATAR_ACCESSORY_11,
  ZOMBATAR_ACCESSORY_12,
  ZOMBATAR_ACCESSORY_13,
  ZOMBATAR_ACCESSORY_14,
  ZOMBATAR_ACCESSORY_15,

  ZOMBATAR_BACKGROUND_CRAZYDAVE,
  ZOMBATAR_BACKGROUND_MENU,
  ZOMBATAR_BACKGROUND_MENU_DOS,
  ZOMBATAR_BACKGROUND_ROOF,
  ZOMBATAR_BACKGROUND_BLANK,

  NUM_ZOMBATAR_ITEMS,
};

enum class ZombatarPage : int {
  PAGE_SKIN,
  PAGE_HAIR,
  PAGE_FACIAL_HAIR,
  PAGE_TIDBITS,
  PAGE_EYEWEAR,
  PAGE_CLOTHES,
  PAGE_ACCESSORIES,
  PAGE_HATS,
  PAGE_BACKDROPS,

  NUM_ZOMBATAR_PAGES,
};

enum class ZombatarState : int {
  STATE_AVATAR_LIST,
  STATE_AVATAR_TRANSITION,
  STATE_AVATAR_CREATION,
  STATE_CONFIRM_TRANSITION,
  STATE_CONFIRM,
};

class ZombatarWidget : public Sexy::Widget {
  static constexpr int ZOMBATAR_BACK = 300;
  static constexpr int ZOMBATAR_VIEW = 301;
  static constexpr int ZOMBATAR_FINISHED = 302;
  static constexpr int ZOMBATAR_BACK_AVATAR = 303;
  static constexpr int ZOMBATAR_NEW = 304;
  static constexpr int ZOMBATAR_NEXT_PORTRAIT = 305;
  static constexpr int ZOMBATAR_PREV_BUTTON = 306;
  static constexpr int ZOMBATAR_NEXT_PAGE = 307;
  static constexpr int ZOMBATAR_PREV_PAGE = 308;
  static constexpr int ZOMBATAR_DELETE = 309;
  static constexpr int ZOMBATAR_PAGE = 310; // plus the ZombatarPage

public:
  LawnApp *mApp;
  std::unique_ptr<GameButton> mBackButton;
  std::unique_ptr<GameButton> mViewButton;
  std::unique_ptr<GameButton> mFinishedButton;
  std::unique_ptr<GameButton> mAvatarBackButton;
  std::unique_ptr<GameButton> mDeleteZombatarButton;
  std::unique_ptr<GameButton> mNewZombatarButton;
  std::unique_ptr<GameButton> mNextButton;
  std::unique_ptr<GameButton> mPrevButton;

  std::unique_ptr<GameButton> mNextPageButton;
  std::unique_ptr<GameButton> mPrevPageButton;

  Sexy::EnumArray<std::unique_ptr<GameButton>, ZombatarPage::NUM_ZOMBATAR_PAGES> mPageButtons;

  std::array<Sexy::Rect, 18> mColorRects;
  std::array<Sexy::Rect, 18> mItemRects;

  int mMaxSubPages = 0;
  int mSubPage = 0;
  ZombatarPage mPage = ZombatarPage::PAGE_SKIN;
  ZombatarState mState;
  int mTransitionTimer = 0;
  Zombatar mZombatar{};
  std::unique_ptr<Zombie> mZombie;

  explicit ZombatarWidget(LawnApp *theApp);
  ~ZombatarWidget() override;

  void ChangePage(ZombatarPage thePage);
  void ChangeState(ZombatarState theState);
  int GetPageColorIndex(ZombatarPage thePage);
  int GetPageItemIndex(ZombatarPage thePage);
  int GetItemCount(ZombatarPage thePage) const;

  void DrawCurrentPortrait(Sexy::Graphics *g, int theX, int theY) const;
  void DrawIndexedPortrait(int theIndex, Sexy::Graphics *g, int theX, int theY) const;
  static void DrawPortraitItem(int theItem, Sexy::Graphics *g, const Zombatar &theZombatarInstance);
  void Draw(Sexy::Graphics *g) override;
  void Update() override;
  void ResetPortrait();
  void DeleteCurrentZombatar();

  void MouseDown(int x, int y, int theClickCount) override;
  void MouseUp(int x, int y, int theClickCount) override;

private:
  void CreateNavigationButtons();
  void CreateDeleteButton();
  void CreatePageButtons();
  void CreateZombie();
  void LayOutPickerRects();

  void UpdatePortraitButtons() const;
  void UpdateSubPageButtons() const;
  bool IsAnyPageButtonHovered();
  bool IsAnyButtonHovered();
  bool IsSlotUsed(int theSlot) const;
  bool CanColorSelectedItem();
  int GetColorCount() const;
  int FindHoveredSlot(int theIgnoredSlot = -1);
  int FindHoveredColor(int theIgnoredColor = -1);
  bool IsAnyPickerHovered();

  void DrawAvatarList(Sexy::Graphics *g) const;
  void DrawItemSlot(Sexy::Graphics *g, int theSlot);
  void DrawItemThumbnail(Sexy::Graphics *g, int theItem, const Sexy::Rect &theRect) const;
  static void DrawBareZombieThumbnail(Sexy::Graphics *g, const Sexy::Rect &theRect);
  void DrawColorPicker(Sexy::Graphics *g);
  void DrawSubPageButtons(Sexy::Graphics *g) const;
  void DrawPageButtons(Sexy::Graphics *g);
  void DrawConfirmation(Sexy::Graphics *g) const;

  void ClickButtons();
  void ClickPageButtons();
  void LeaveForMainMenu();
  void ShowPortrait(int theIndexDelta);
  void ShowSubPage(int theSubPageDelta);
  void AskToDeleteZombatar() const;
  void ClickFinished();
  void SaveNewZombatar() const;
  void ExportPortrait();
  void ClickItemSlots();
  void ClickColors();
};

/// @brief Get a Zombatar skin color
/// @param theColorIndex Skin color index
/// @return The skin color, or the default skin color if theColorIndex is out of range
const Sexy::Color &GetZombatarSkinColor(int theColorIndex);
/// @brief Get a Zombatar item color
/// @param theColorIndex Accessory color index
/// @return The item color, or the last (white) color if theColorIndex is out of range
const Sexy::Color &GetZombatarMoreColor(int theColorIndex);
/// @brief Check whether a Zombatar item can be colored
/// @param theItem Portrait item index
/// @return false if theItem is out of range or the item can't be colored
bool ZombatarItemAllowsColor(int theItem);
