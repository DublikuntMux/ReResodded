#pragma once

#include <memory>
#include <span>
#include <string>

#include "Common/ConstEnums.hpp"
#include "Common/ObjectType.hpp"
#include "Objects/PlantType.hpp"
#include "SexyAppFramework/Common.hpp"
#include "SexyAppFramework/Graphics.hpp"
#include "SexyAppFramework/KeyCodes.hpp"
#include "SexyAppFramework/Widget.hpp"

class Board;
class LawnApp;
class GameButton;
class ToolTipWidget;
template <typename T>
struct TodWeightedItem;
namespace Sexy {
class MTRand;
}

class ChosenSeed {
public:
  int mX = 0;
  int mY = 0;
  int mTimeStartMotion = 0;
  int mTimeEndMotion = 0;
  int mStartX = 0;
  int mStartY = 0;
  int mEndX = 0;
  int mEndY = 0;
  SeedType mSeedType;
  ChosenSeedState mSeedState{};
  int mSeedIndexInBank = 0;
  bool mRefreshing = false;
  int mRefreshCounter = 0;
  SeedType mImitaterType;
  bool mCrazyDavePicked = false;
};

class SeedChooserScreen : public Sexy::Widget {
private:
  static constexpr int SEED_CHOOSER_SCREEN_START = 100;
  static constexpr int SEED_CHOOSER_SCREEN_RANDOM = 101;
  static constexpr int SEED_CHOOSER_SCREEN_VIEW_LAWN = 102;
  static constexpr int SEED_CHOOSER_SCREEN_ALMANAC = 103;
  static constexpr int SEED_CHOOSER_SCREEN_MENU = 104;
  static constexpr int SEED_CHOOSER_SCREEN_STORE = 105;
  static constexpr int SEED_CHOOSER_SCREEN_IMITATER = 106;
  static constexpr int SEED_CHOOSER_SCREEN_LAST_PICK = 107;

public:
  std::unique_ptr<GameButton> mStartButton;
  std::unique_ptr<GameButton> mRandomButton;
  std::unique_ptr<GameButton> mViewLawnButton;
  std::unique_ptr<GameButton> mStoreButton;
  std::unique_ptr<GameButton> mAlmanacButton;
  std::unique_ptr<GameButton> mMenuButton;
  std::unique_ptr<GameButton> mImitaterButton;
  std::unique_ptr<GameButton> mLastPickButton;
  TypeArray<Plant, ChosenSeed> mChosenSeeds{};
  LawnApp *mApp;
  Board *mBoard;
  int mNumSeedsToChoose = 0;
  int mSeedChooserAge = 0;
  int mSeedsInFlight = 0;
  int mSeedsInBank = 0;
  std::unique_ptr<ToolTipWidget> mToolTip;
  SeedType mToolTipSeed;
  int mLastMouseX = -1;
  int mLastMouseY = -1;
  SeedChooserState mChooseState = SeedChooserState::CHOOSE_NORMAL;
  int mViewLawnTime = 0;

  explicit SeedChooserScreen(LawnApp *theApp);
  ~SeedChooserScreen() override;

  static SeedType PickFromWeightedArrayUsingSpecialRandSeed(std::span<const TodWeightedItem<SeedType>> theArray, Sexy::MTRand &theLevelRNG);
  void CrazyDavePickSeeds();
  bool Has7Rows() const;
  void GetSeedPositionInChooser(int theIndex, int &x, int &y) const;
  void GetSeedPositionInBank(int theIndex, int &x, int &y);
  unsigned int SeedNotRecommendedToPick(SeedType theSeedType) const;
  bool SeedNotAllowedToPick(SeedType theSeedType) const;
  void Draw(Sexy::Graphics *g) override;
  void UpdateViewLawn();
  void LandFlyingSeed(ChosenSeed &theChosenSeed);
  void UpdateCursor();
  void Update() override;
  bool DisplayRepickWarningDialog(const std::string &theMessage) const;
  bool FlyersAreComming() const;
  bool FlyProtectionCurrentlyPlanted() const;
  bool CheckSeedUpgrade(SeedType theSeedTypeTo, SeedType theSeedTypeFrom) const;
  void OnStartButton();
  void PickRandomSeeds();
  void PickLastSeeds();
  virtual void ButtonDepress(int theId);
  SeedType SeedHitTest(int x, int y);
  SeedType FindSeedInBank(int theIndexInBank);
  void EnableStartButton(bool theEnabled) const;
  void ClickedSeedInBank(ChosenSeed &theChosenSeed);
  void ClickedSeedInChooser(ChosenSeed &theChosenSeed);
  void ShowToolTip();
  void RemoveToolTip();
  void CancelLawnView();
  void MouseUp(int x, int y, int theClickCount) override;
  void UpdateImitaterButton();
  void MouseDown(int x, int y, int theClickCount) override;
  bool PickedPlantType(SeedType theSeedType) const;
  void CloseSeedChooser();
  void KeyDown(Sexy::KeyCode theKey) override;
  void KeyChar(SexyChar theChar) override;
  void UpdateAfterPurchase();

private:
  void CreateStartButton();
  void CreateMenuButton();
  void CreateRandomButton();
  void CreateImitaterButton();
  std::unique_ptr<GameButton> MakeSmallButton(int theId, const std::string &theLabel, int theX, int theY);
  void InitChosenSeeds();
  void RestoreSurvivalSeeds();
  void PlaceStarfruitInBank();
  void SaveLastPickedSeeds();
};
