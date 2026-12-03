#pragma once

#include <array>
#include <memory>
#include <string>

#include "Common/ConstEnums.hpp"
#include "Common/ObjectType.hpp"
#include "Objects/PlantType.hpp"
#include "Objects/ZombieType.hpp"
#include "SexyAppFramework/Common.hpp"
#include "SexyAppFramework/Graphics.hpp"
#include "SexyAppFramework/SexyAppBase.hpp"
#include "Widget/LawnDialog.hpp"

constexpr const float ALMANAC_PLANT_POSITION_X = 578.0f;
constexpr const float ALMANAC_PLANT_POSITION_Y = 140.0f;
constexpr const float ALMANAC_ZOMBIE_POSITION_X = 559.0f;
constexpr const float ALMANAC_ZOMBIE_POSITION_Y = 175.0f;
constexpr const int ALMANAC_INDEXPLANT_POSITION_X = 167;
constexpr const int ALMANAC_INDEXPLANT_POSITION_Y = 225;
constexpr const float ALMANAC_INDEXZOMBIE_POSITION_X = 535.0f;
constexpr const float ALMANAC_INDEXZOMBIE_POSITION_Y = 215.0f;
constexpr const int ALMANAC_PLANT_MAX_SPACE = 230;
constexpr const int ALMANAC_ZOMBIE_MAX_SPACE = 162;

class Plant;
class Zombie;
class LawnApp;
class GameButton;
class Reanimation;
class LawnScrollbar;
class AlmanacDialog : public LawnDialog {
private:
  static constexpr int ALMANAC_BUTTON_CLOSE = 0;
  static constexpr int ALMANAC_BUTTON_PLANT = 1;
  static constexpr int ALMANAC_BUTTON_ZOMBIE = 2;
  static constexpr int ALMANAC_BUTTON_INDEX = 3;

public:
  static constexpr Sexy::DialogKey KEY{};

  std::unique_ptr<GameButton> mCloseButton;
  std::unique_ptr<GameButton> mIndexButton;
  std::unique_ptr<GameButton> mPlantButton;
  std::unique_ptr<GameButton> mZombieButton;
  AlmanacPage mOpenPage = AlmanacPage::ALMANAC_PAGE_INDEX;
  std::array<Reanimation *, 4> mReanim{};
  SeedType mSelectedSeed = SeedType::Of<Plants::Peashooter>();
  ZombieType mSelectedZombie = ZombieType::Of<Zombies::Normal>();
  std::unique_ptr<Plant> mPlant;
  std::unique_ptr<Zombie> mZombie;
  std::array<std::unique_ptr<Zombie>, 400> mZombiePerfTest;

  std::unique_ptr<LawnScrollbar> mDescriptionScrollbar;

  explicit AlmanacDialog(LawnApp *theApp);
  ~AlmanacDialog() override;

  void ClearPlantsAndZombies();
  void RemovedFromManager(Sexy::WidgetManager *theWidgetManager) override;
  void SetupPlant();
  void SetupZombie();
  void SetPage(AlmanacPage thePage);
  void Update() override;
  void DrawIndex(Sexy::Graphics *g);
  void DrawPlants(Sexy::Graphics *g);
  void DrawZombies(Sexy::Graphics *g);
  void Draw(Sexy::Graphics *g) override;
  static void GetSeedPosition(SeedType theSeedType, int &x, int &y);
  SeedType SeedHitTest(int x, int y);
  bool ZombieHasSilhouette(ZombieType theZombieType);
  bool ZombieIsShown(ZombieType theZombieType);
  bool ZombieHasDescription(ZombieType theZombieType);
  ZombieType ZombieHitTest(int x, int y);
  void MouseUp(int x, int y, int theClickCount) override;
  void MouseDown(int x, int y, int theClickCount) override;
  void KeyChar(SexyChar theChar) override {
  }

  void MouseWheel(int theDelta) override;
  void ShowPlant(SeedType theSeedType);
  void ShowZombie(ZombieType theZombieType);

private:
  // Where the description of the selected plant or zombie goes
  struct DescriptionArea {
    int mX;
    int mY;
    int mMaxSpace;
    int mBottomMargin; // room below the scrolling text
    int mScrollbarY;
  };
  static constexpr DescriptionArea PLANT_DESCRIPTION_AREA = {.mX = 485, .mY = 309, .mMaxSpace = 192, .mBottomMargin = 4, .mScrollbarY = 310}; // Cost, Recharge, Planted, Lost offset
  static constexpr DescriptionArea ZOMBIE_DESCRIPTION_AREA = {.mX = 484, .mY = 377, .mMaxSpace = ALMANAC_ZOMBIE_MAX_SPACE, .mBottomMargin = 0, .mScrollbarY = 377};

  void DrawPlantGrid(Sexy::Graphics *g);
  void DrawPlantPortrait(Sexy::Graphics *g);
  void DrawPlantCard(Sexy::Graphics *g);
  void DrawZombieGrid(Sexy::Graphics *g);
  void DrawZombieWindow(Sexy::Graphics *g, ZombieType theZombieType, int theX, int theY, bool theIsMouseOn);
  void DrawZombiePortrait(Sexy::Graphics *g);
  void DrawZombieCard(Sexy::Graphics *g);
  void DrawDescription(Sexy::Graphics *g,
                       const DescriptionArea &theArea,
                       const std::string &theHeader,
                       const std::string &theDescription,
                       DrawStringJustification theJustification) const;
};
extern TypeArray<Zombie, bool> gZombieDefeated;

void AlmanacInitForPlayer();
void AlmanacPlayerDefeatedZombie(ZombieType theZombieType);
