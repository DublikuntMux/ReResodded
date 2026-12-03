#include "Gameplay/Minigames/Zombiquarium.hpp"

#include <array>
#include <format>
#include <string>

#include "Common/ConstEnums.hpp"
#include "Common/LawnCommon.hpp"
#include "Common/Resources.hpp"
#include "Gameplay/Board.hpp"
#include "Gameplay/BoardWaves.hpp"
#include "Gameplay/Challenge.hpp"
#include "Gameplay/Cutscene.hpp"
#include "Gameplay/MessageWidget.hpp"
#include "Gameplay/ZenGarden.hpp"
#include "LawnApp.hpp"
#include "Objects/GridItem.hpp"
#include "Objects/LawnMower.hpp"
#include "Objects/Plant.hpp"
#include "Objects/PlantType.hpp"
#include "Objects/Projectile.hpp"
#include "Objects/SeedPacket.hpp"
#include "Objects/Zombie.hpp"
#include "Objects/ZombieType.hpp"
#include "SexyAppFramework/EnumUtils.hpp"
#include "System/Achievements.hpp"
#include "System/Music.hpp"
#include "TodLib/TodCommon.hpp"
#include "TodLib/TodFoley.hpp"
#include "TodLib/TodStringFile.hpp"
#include "Widget/GameButton.hpp"
#include "Widget/StoreScreen.hpp"

using namespace Sexy;

Zombie *Zombiquarium::SpawnSnorkle() {
  Zombie *aZombie = mBoard->AddZombieInRow(ZombieType::Of<Zombies::Snorkel>(), 0, 0);
  if (aZombie == nullptr) {
    return nullptr;
  }

  aZombie->mPosX = RandRangeFloat(50, 650);
  aZombie->mPosY = RandRangeFloat(100, 400);
  return aZombie;
}

void Zombiquarium::PacketClicked(SeedPacket *theSeedPacket) {
  int const aCost = mBoard->mBank.GetCurrentPlantCost(theSeedPacket->mPacketType, SeedType());
  if (mBoard->mBank.CanTakeSunMoney(aCost)) {
    if (theSeedPacket->mPacketType == SeedType::Of<Packets::ZombiquariumSnorkel>()) {
      if (mBoard->CountZombiesOnScreen() > 100) {
        return;
      }

      if (mBoard->mTutorial.mTutorialState == TutorialState::TUTORIAL_ZOMBIQUARIUM_BUY_SNORKEL) {
        mBoard->mTutorial.ClearAdvice(AdviceType::ADVICE_ZOMBIQUARIUM_BUY_SNORKEL);
        mBoard->mTutorial.TutorialArrowRemove();
        mBoard->mTutorial.mTutorialState = TutorialState::TUTORIAL_ZOMBIQUARIUM_BOUGHT_SNORKEL;
      }

      Zombie const *aZombie = SpawnSnorkle();
      if (aZombie == nullptr) {
        return;
      }

      mApp->PlayFoley(FoleyType::FOLEY_ZOMBIESPLASH);
      mApp->AddTodParticle(aZombie->mPosX + 60.0f, aZombie->mPosY + 20.0f, static_cast<int>(RenderLayer::RENDER_LAYER_TOP),
                           ParticleEffect::PARTICLE_PLANTING_POOL);
    } else if (theSeedPacket->mPacketType == SeedType::Of<Packets::ZombiquariumTrophy>()) {
      mChallenge->SpawnLevelAward(2, 0);
      mBoard->mTutorial.ClearAdvice(AdviceType::ADVICE_NONE);
    }

    mBoard->mBank.TakeSunMoney(aCost);
  }
}

void Zombiquarium::DropBrain(int x, int y) {
  mBoard->mTutorial.ClearAdvice(AdviceType::ADVICE_ZOMBIQUARIUM_CLICK_TO_FEED);
  GridItem *aBrain = mBoard->mGridItems.DataArrayAlloc();
  if (aBrain == nullptr) {
    return;
  }

  aBrain->mGridItemType = GridItemType::GRIDITEM_BRAIN;
  aBrain->mRenderOrder = 400000;
  aBrain->mGridX = 0;
  aBrain->mGridY = 0;
  aBrain->mGridItemCounter = 0;
  aBrain->mPosX = x - 15.0f;
  aBrain->mPosY = y - 15.0f;
  mApp->PlaySample(Sexy::SOUND_TAP);
}

void Zombiquarium::FeedAt(int x, int y, int theClickCount) {
  if (x < 80 || x > 720 || y < 90 || y > 430) {
    return;
  }
  if (theClickCount < 0) {
    mApp->PlaySample(Sexy::SOUND_TAPGLASS);
    return;
  }
  int aBrainsCount = 0;
  for (GridItem const *aGridItem : mBoard->GridItems()) {
    if (aGridItem->mGridItemType == GridItemType::GRIDITEM_BRAIN) {
      aBrainsCount++;
    }
  }
  if (aBrainsCount < 3 && mBoard->mBank.TakeSunMoney(5)) {
    DropBrain(x, y);
  }
}

void Zombiquarium::Update() {
  if (mBoard->mZombies.GetSize() == 0 && !mBoard->mCompletion.HasLevelAwardDropped()) {
    mBoard->mCompletion.ZombiesWon(nullptr);
    return;
  }
  if (!mBoard->mTutorial.mAdvice->IsBeingDisplayed() && !mBoard->mTutorial.mHelpDisplayed[AdviceType::ADVICE_ZOMBIQUARIUM_COLLECT_SUN]) {
    std::string const aMsg =
        TodReplaceNumberString("[ADVICE_ZOMBIQUARIUM_COLLECT_SUN]", "{SCORE}", ZOMBIQUARIUM_WINNING_SCORE);
    mBoard->mTutorial.DisplayAdvice(aMsg, MessageStyle::MESSAGE_STYLE_HINT_TALL_FAST, AdviceType::ADVICE_ZOMBIQUARIUM_COLLECT_SUN);
  }

  int const aScore = ClampInt(mBoard->mBank.mSunMoney, 0, ZOMBIQUARIUM_WINNING_SCORE);
  mBoard->mWaves.mProgressMeterWidth =
      TodAnimateCurve(0, ZOMBIQUARIUM_WINNING_SCORE, aScore, 0, PROGRESS_METER_COUNTER, TodCurves::CURVE_LINEAR);
  if (aScore >= ZOMBIQUARIUM_WINNING_SCORE - 100) {
    mBoard->mTutorial.DisplayAdvice("[ADVICE_ALMOST_THERE]", MessageStyle::MESSAGE_STYLE_HINT_TALL_FAST, AdviceType::ADVICE_ALMOST_THERE);
  }
  if (aScore >= 110 && mBoard->mTutorial.mTutorialState == TutorialState::TUTORIAL_OFF) {
    mBoard->mTutorial.mTutorialState = TutorialState::TUTORIAL_ZOMBIQUARIUM_BUY_SNORKEL;
    float const aPosX = mBoard->mSeedBank->mX + mBoard->mSeedBank->mSeedPackets[0].mX;
    float const aPosY = mBoard->mSeedBank->mY + mBoard->mSeedBank->mSeedPackets[0].mY;
    mBoard->mTutorial.TutorialArrowShow(aPosX, aPosY);
    mBoard->mTutorial.DisplayAdvice("[ADVICE_ZOMBIQUARIUM_BUY_SNORKEL]", MessageStyle::MESSAGE_STYLE_HINT_TALL_FAST,
                                    AdviceType::ADVICE_ZOMBIQUARIUM_BUY_SNORKEL);
  } else if (aScore < 100 && mBoard->mTutorial.mTutorialState == TutorialState::TUTORIAL_ZOMBIQUARIUM_BUY_SNORKEL) {
    mBoard->mTutorial.TutorialArrowRemove();
    mBoard->mTutorial.ClearAdvice(AdviceType::ADVICE_ZOMBIQUARIUM_BUY_SNORKEL);
    mBoard->mTutorial.mTutorialState = TutorialState::TUTORIAL_OFF;
  }
  if (aScore >= ZOMBIQUARIUM_WINNING_SCORE && mBoard->mTutorial.mTutorialState == TutorialState::TUTORIAL_ZOMBIQUARIUM_BOUGHT_SNORKEL) {
    mBoard->mTutorial.mTutorialState = TutorialState::TUTORIAL_ZOMBIQUARIUM_CLICK_TROPHY;
    float const aPosX = mBoard->mSeedBank->mX + mBoard->mSeedBank->mSeedPackets[1].mX;
    float const aPosY = mBoard->mSeedBank->mY + mBoard->mSeedBank->mSeedPackets[1].mY;
    mBoard->mTutorial.TutorialArrowShow(aPosX, aPosY);
    mBoard->mTutorial.DisplayAdvice("[ADVICE_ZOMBIQUARIUM_CLICK_TROPHY]", MessageStyle::MESSAGE_STYLE_HINT_TALL_FAST,
                                    AdviceType::ADVICE_ZOMBIQUARIUM_CLICK_TROPHY);
  } else if (aScore < ZOMBIQUARIUM_WINNING_SCORE && mBoard->mTutorial.mTutorialState == TutorialState::TUTORIAL_ZOMBIQUARIUM_CLICK_TROPHY) {
    mBoard->mTutorial.TutorialArrowRemove();
    mBoard->mTutorial.ClearAdvice(AdviceType::ADVICE_ZOMBIQUARIUM_CLICK_TROPHY);
    mBoard->mTutorial.mTutorialState = TutorialState::TUTORIAL_ZOMBIQUARIUM_BOUGHT_SNORKEL;
  }

  for (GridItem *aGridItem : mBoard->GridItems()) {
    if (aGridItem->mGridItemType == GridItemType::GRIDITEM_BRAIN) {
      aGridItem->mGridItemCounter++;
      aGridItem->mPosY += 0.15f;
      if (aGridItem->mPosY >= 500.0f) {
        aGridItem->GridItemDie();
      }
    }
  }
}

void Zombiquarium::StartLevel() {
  mBoard->mTutorial.DisplayAdvice("[ADVICE_ZOMBIQUARIUM_CLICK_TO_FEED]", MessageStyle::MESSAGE_STYLE_HINT_TALL_FAST,
                                  AdviceType::ADVICE_ZOMBIQUARIUM_CLICK_TO_FEED);
  SpawnSnorkle();
  SpawnSnorkle();
}

bool Zombiquarium::MouseDown(int x, int y, int theClickCount, HitResult *theHitResult) {
  if (theHitResult->mObjectType != GameObjectType::OBJECT_TYPE_NONE) {
    return false;
  }

  FeedAt(x, y, theClickCount);
  return true;
}

void Zombiquarium::LevelAwardSpawned(Coin *theAward) {
  if (theAward) {
    theAward->Collect();
  }
}

std::string Zombiquarium::GetProgressText() {
  return std::format("{} / {} {}", ClampInt(mBoard->mBank.mSunMoney, 0, ZOMBIQUARIUM_WINNING_SCORE), ZOMBIQUARIUM_WINNING_SCORE, TodStringTranslate("[SUN]"));
}

std::string Zombiquarium::GetGameOverMessage() {
  return "[ZOMBIQUARIUM_DEATH_MESSAGE]";
}
