#include "Gameplay/Minigames/TreeOfWisdom.hpp"

#include <algorithm>
#include <array>
#include <format>
#include <string>

#include "Common/ConstEnums.hpp"
#include "Common/LawnCommon.hpp"
#include "Common/Resources.hpp"
#include "Gameplay/Board.hpp"
#include "Gameplay/Challenge.hpp"
#include "Gameplay/CursorObject.hpp"
#include "Gameplay/Cutscene.hpp"
#include "Gameplay/MessageWidget.hpp"
#include "Gameplay/ToolTipWidget.hpp"
#include "Gameplay/ZenGarden.hpp"
#include "LawnApp.hpp"
#include "Objects/Coin.hpp"
#include "Objects/GridItem.hpp"
#include "Objects/LawnMower.hpp"
#include "Objects/Plant.hpp"
#include "Objects/Projectile.hpp"
#include "Objects/SeedPacket.hpp"
#include "Objects/Zombie.hpp"
#include "Save/PlayerInfo.hpp"
#include "SexyAppFramework/Common.hpp"
#include "SexyAppFramework/EnumUtils.hpp"
#include "SexyAppFramework/Font.hpp"
#include "SexyAppFramework/SexyMatrix.hpp"
#include "SexyAppFramework/WidgetManager.hpp"
#include "System/Achievements.hpp"
#include "System/Music.hpp"
#include "TodLib/Reanimator.hpp"
#include "TodLib/TodCommon.hpp"
#include "TodLib/TodFoley.hpp"
#include "TodLib/TodParticle.hpp"
#include "TodLib/TodStringFile.hpp"
#include "Widget/GameButton.hpp"
#include "Widget/StoreScreen.hpp"

using namespace Sexy;

bool TreeOfWisdom::MouseOn(int theX, int theY) {
  HitResult aHitResult;
  mBoard->mHitTest.MouseHitTest(theX, theY, &aHitResult);
  return (aHitResult.mObjectType == GameObjectType::OBJECT_TYPE_TREE_OF_WISDOM &&
          mBoard->mTools.mCursorObject->mCursorType == CursorType::CURSOR_TYPE_TREE_FOOD);
}

int TreeOfWisdom::GetSize() {
  int const aIdx = mApp->GetCurrentChallengeIndex();
  if (aIdx < 0 || aIdx >= static_cast<int>(GameMode::NUM_GAME_MODES)) {
    return 0;
  }
  return mApp->mPlayerInfo->mChallengeRecords[aIdx];
}

void TreeOfWisdom::DrawBackdrop(Graphics *g) {
  bool const aMouseOn = MouseOn(mApp->mWidgetManager->mLastMouseX - mBoard->mX,
                                mApp->mWidgetManager->mLastMouseY - mBoard->mY);

  Reanimation *aReanimTree = mApp->ReanimationGet(mTreeReanimID);
  aReanimTree->mEnableExtraOverlayDraw = false;
  aReanimTree->DrawRenderGroup(g, 1);
  for (int i = 0; i < 6; i++) {
    mApp->ReanimationGet(mReanimClouds[i])->DrawRenderGroup(g, 0);
  }

  int const aHeight = GetSize();
  if (aMouseOn) {
    aReanimTree->mExtraOverlayColor = Color(255, 255, 255, aHeight < 18 ? 128 : 48);
    aReanimTree->mEnableExtraOverlayDraw = true;
  } else {
    aReanimTree->mEnableExtraOverlayDraw = false;
  }
  aReanimTree->DrawRenderGroup(g, 2);

  aReanimTree->mEnableExtraOverlayDraw = false;
  aReanimTree->DrawRenderGroup(g, 3);

  if (aMouseOn) {
    aReanimTree->mExtraOverlayColor = Color(255, 255, 255, 32);
    aReanimTree->mEnableExtraOverlayDraw = true;
  } else {
    aReanimTree->mEnableExtraOverlayDraw = false;
  }
  aReanimTree->DrawRenderGroup(g, 4);

  if (mChallenge->mChallengeState == ChallengeState::STATECHALLENGE_TREE_GIVE_WISDOM || mChallenge->mChallengeState == ChallengeState::STATECHALLENGE_TREE_BABBLING) {
    int aPosX = 0;
    int aPosY = 0;
    if (aHeight < 7) {
      aPosX = 400;
      aPosY = 152;
    } else if (aHeight < 12) {
      aPosX = 395;
      aPosY = 60;
    } else {
      aPosX = 390;
      aPosY = 40;
    }

    g->DrawImage(Sexy::IMAGE_STORE_SPEECHBUBBLE2, aPosX, aPosY);
    std::string const aText = std::format("[TREE_OF_WISDOM_{}]", mTalkIndex);
    TodDrawStringWrapped(g, aText, Rect(aPosX + 25, aPosY + 6, 233, 144), Sexy::FONT_BRIANNETOD16, Color::BLACK,
                         DrawStringJustification::DS_ALIGN_CENTER_VERTICAL_MIDDLE);
  }

  int aCurSize = aHeight;
  float aScale = 1.0f;
  if (mChallenge->mChallengeState == ChallengeState::STATECHALLENGE_TREE_JUST_GREW) {
    if (mChallenge->mChallengeStateCounter > 30) {
      aCurSize--;
    }
    aScale = TodAnimateCurveFloat(55, 20, mChallenge->mChallengeStateCounter, 1.0f, 1.2f, TodCurves::CURVE_BOUNCE);
  }
  if (aCurSize >= 50) {
    std::string const aSizeStr = TodReplaceNumberString("[TREE_OF_WISDOM_HIEGHT]", "{HEIGHT}", aCurSize);
    float const aStrWidth = Sexy::FONT_HOUSEOFTERROR16->StringWidth(aSizeStr) * aScale;
    float const aStrHeight = Sexy::FONT_HOUSEOFTERROR16->mAscent * aScale;

    SexyTransform2D aMatrix;
    TodScaleTransformMatrix(aMatrix, 400.0f - aStrWidth * 0.5f + g->mTransX, 20.0f + aStrHeight * 0.5f + g->mTransY, aScale, aScale);
    TodDrawStringMatrix(g, Sexy::FONT_HOUSEOFTERROR16, aMatrix, aSizeStr, Color(255, 255, 255));
  }
}

void TreeOfWisdom::InitLevel() {
  ReanimatorEnsureDefinitionLoaded(ReanimationType::REANIM_TREEOFWISDOM, true);
  Reanimation *aReanimTree = mApp->AddReanimation(0.5f, 0.5f, 0, ReanimationType::REANIM_TREEOFWISDOM);
  aReanimTree->mIsAttachment = true;
  aReanimTree->AssignRenderGroupToPrefix("bg", 1);
  aReanimTree->AssignRenderGroupToPrefix("tree", 2);
  aReanimTree->AssignRenderGroupToPrefix("grass", 3);
  aReanimTree->AssignRenderGroupToPrefix("overlay", 4);
  aReanimTree->AssignRenderGroupToPrefix("leaf", 4);
  aReanimTree->AssignRenderGroupToPrefix("bunch", 4);
  aReanimTree->SetTruncateDisappearingFrames(nullptr, false);
  mTreeReanimID = mApp->ReanimationGetID(aReanimTree);
  int const aTreeIdx = mApp->GetCurrentChallengeIndex();
  if (GetSize() == 0 && aTreeIdx >= 0 && aTreeIdx < static_cast<int>(GameMode::NUM_GAME_MODES)) {
    mApp->mPlayerInfo->mChallengeRecords[aTreeIdx] = 1;
  }
  int aTreeSize = ClampInt(GetSize(), 1, 50);
  aReanimTree->PlayReanim(std::format("anim_grow{}", aTreeSize).c_str(), ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 0, 18.0f);
  if (aTreeSize == 1 && mApp->mPlayerInfo->mPurchases[StoreItem::STORE_ITEM_TREE_FOOD] < PURCHASE_COUNT_OFFSET) {
    aReanimTree->mFrameCount += aReanimTree->mFrameStart;
    aReanimTree->mFrameStart = 0;
  } else {
    aReanimTree->mAnimTime = 0.99f;
  }

  for (int i = 0; i < 6; i++) {
    Reanimation *aReanimCloud = mApp->AddReanimation(0, 0, 0, ReanimationType::REANIM_TREEOFWISDOM_CLOUDS);
    aReanimCloud->PlayReanim(std::format("Cloud{}", i + 1).c_str(), ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 0, 0);
    mReanimClouds[i] = mApp->ReanimationGetID(aReanimCloud);

    int const aCloudCounter = RandRangeInt(-6000, 2000);
    mCloudsCounter[i] = aCloudCounter;
    if (aCloudCounter < 0) {
      aReanimCloud->mAnimTime = -aCloudCounter / 6000.0f;
      aReanimCloud->mAnimRate = 0.2f;
      mCloudsCounter[i] = 0;
    } else {
      aReanimCloud->mAnimRate = 0;
    }
  }

  mChallenge->mChallengeState = ChallengeState::STATECHALLENGE_TREE_WAITING_TO_BABBLE;
  mChallenge->mChallengeStateCounter = RandRangeInt(700, 1500);
}

void TreeOfWisdom::Grow() {
  int const aTreeIdx = mApp->GetCurrentChallengeIndex();
  if (aTreeIdx >= 0 && aTreeIdx < static_cast<int>(GameMode::NUM_GAME_MODES)) {
    mApp->mPlayerInfo->mChallengeRecords[aTreeIdx]++;
  }
  int const aTreeSize = GetSize();
  if (aTreeSize >= 100) {
    mApp->mAchievements->GiveAchievement(AchievementID::ACHIEVEMENT_TOWERING_WISDOM);
  }

  Reanimation *aReanim = mApp->ReanimationGet(mTreeReanimID);
  if (aReanim) {
    aReanim->PlayReanim(std::format("anim_grow{}", ClampInt(aTreeSize, 1, 51)).c_str(), ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 0, 8.0f);
  }
  mApp->PlayFoley(FoleyType::FOLEY_PLANTGROW);

  if (aTreeSize > 1) {
    mChallenge->mChallengeState = ChallengeState::STATECHALLENGE_TREE_JUST_GREW;
    mChallenge->mChallengeStateCounter = 120;
  } else {
    mChallenge->mChallengeState = ChallengeState::STATECHALLENGE_NORMAL;
  }
}

void TreeOfWisdom::Fertilize() {
  GridItem *aTreeFood = mBoard->mGridItems.DataArrayAlloc();
  if (aTreeFood == nullptr) {
    return;
  }

  aTreeFood->mPosX = 340.0f;
  aTreeFood->mPosY = 300.0f;
  aTreeFood->mGridItemType = GridItemType::GRIDITEM_ZEN_TOOL;
  aTreeFood->mGridX = 0;
  aTreeFood->mGridY = 0;
  aTreeFood->mRenderOrder = Board::MakeRenderOrder(RenderLayer::RENDER_LAYER_ABOVE_UI, 0, 0);
  Reanimation *aReanim = mApp->AddReanimation(340.0f, 300.0f, 0, ReanimationType::REANIM_TREEOFWISDOM_TREEFOOD);
  aReanim->mLoopType = ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD;
  aTreeFood->mGridItemReanimID = mApp->ReanimationGetID(aReanim);
  aTreeFood->mGridItemState = GridItemState::GRIDITEM_STATE_ZEN_TOOL_FERTILIZER;

  mApp->PlayFoley(FoleyType::FOLEY_FERTILIZER);
  mApp->mPlayerInfo->mPurchases[StoreItem::STORE_ITEM_TREE_FOOD]--;
  mChallenge->mChallengeState = ChallengeState::STATECHALLENGE_NORMAL;
  mBoard->mTools.ClearCursor();
}

void TreeOfWisdom::Babble() {
  mChallenge->mChallengeState = ChallengeState::STATECHALLENGE_TREE_BABBLING;
  mChallenge->mChallengeStateCounter = 400;

  int const aTreeSize = GetSize();
  int const aBabbleHit = RandRangeInt(0, 2);
  if (aTreeSize <= 1) {
    mTalkIndex = 600;
  } else if (aBabbleHit == 0 && aTreeSize >= 5) {
    mTalkIndex = 500;
  } else if (aBabbleHit == 1) {
    mTalkIndex = RandRangeInt(101, 110);
  } else {
    int aFirstTalkIndex = 401;
    if (aTreeSize < 12) {
      aFirstTalkIndex = 201;
    } else if (aTreeSize < 50) {
      aFirstTalkIndex = 301;
    }
    mTalkIndex = aFirstTalkIndex + Rand(4);
  }
}

void TreeOfWisdom::GiveWisdom() {
  mChallenge->mChallengeState = ChallengeState::STATECHALLENGE_TREE_GIVE_WISDOM;
  mChallenge->mChallengeStateCounter = 1000;

  int const aTreeSize = GetSize();
  if (aTreeSize == 100) {
    mTalkIndex = 800;
  } else if (aTreeSize == 500) {
    mTalkIndex = 900;
  } else if (aTreeSize == 1000) {
    mTalkIndex = 1000;
  } else if (aTreeSize > 1000) {
    mTalkIndex = 1100;
  } else {
    mTalkIndex = ClampInt(aTreeSize - 1, 1, 49);
  }
}

void TreeOfWisdom::SayRepeat() {
  int const aTreeSize = GetSize();
  if (aTreeSize >= 100 && Rand(47) == 0) {
    mTalkIndex = 800;
  } else if (aTreeSize >= 500 && Rand(47) == 0) {
    mTalkIndex = 900;
  } else if (aTreeSize >= 1000 && Rand(47) == 0) {
    mTalkIndex = 1000;
  } else {
    mTalkIndex = RandRangeInt(2, ClampInt(aTreeSize, 3, 49));
  }

  mChallenge->mChallengeStateCounter = 600;
}

void TreeOfWisdom::ToolUpdate(GridItem *theZenTool) {
  Reanimation const *aReanim = mApp->ReanimationTryToGet(theZenTool->mGridItemReanimID);
  if (aReanim && aReanim->mLoopCount > 0) {
    Grow();
    theZenTool->GridItemDie();
  }
}

void TreeOfWisdom::Update() {
  for (GridItem *aGridItem : mBoard->GridItems()) {
    ToolUpdate(aGridItem);
  }

  if (mApp->mGameScene == GameScenes::SCENE_PLAYING && mChallenge->mChallengeStateCounter > 0) {
    mChallenge->mChallengeStateCounter--;
  }
  if (mChallenge->mChallengeStateCounter == 0) {
    if (mChallenge->mChallengeState == ChallengeState::STATECHALLENGE_TREE_JUST_GREW) {
      GiveWisdom();
    } else if (mChallenge->mChallengeState == ChallengeState::STATECHALLENGE_TREE_WAITING_TO_BABBLE) {
      Babble();
    } else if (mChallenge->mChallengeState == ChallengeState::STATECHALLENGE_TREE_BABBLING || mChallenge->mChallengeState == ChallengeState::STATECHALLENGE_TREE_GIVE_WISDOM) {
      if (mTalkIndex == 500) {
        SayRepeat();
      } else {
        mChallenge->mChallengeState = ChallengeState::STATECHALLENGE_TREE_WAITING_TO_BABBLE;
        mChallenge->mChallengeStateCounter = RandRangeInt(700, 1000);
      }
    }
  }

  for (int i = 5; i >= 0; i--) {
    Reanimation *aReanimCloud = mApp->ReanimationGet(mReanimClouds[i]);
    if (mCloudsCounter[i] > 0) {
      mCloudsCounter[i]--;
      if (mCloudsCounter[i] == 0) {
        aReanimCloud->mLoopCount = 0;
        aReanimCloud->mAnimTime = 0.0f;
        aReanimCloud->mAnimRate = 0.2f;
      }
    } else if (aReanimCloud->mLoopCount > 0) {
      mCloudsCounter[i] = RandRangeInt(2000, 4000);
    }

    aReanimCloud->Update();
  }

  mApp->ReanimationGet(mTreeReanimID)->Update();
}

void TreeOfWisdom::Leave() {
  for (GridItem *aGridItem : mBoard->GridItems()) {
    if (aGridItem->mGridItemType == GridItemType::GRIDITEM_ZEN_TOOL) {
      Grow();
      aGridItem->GridItemDie();
    }
  }
}

void TreeOfWisdom::GotoNextGarden() {
  Leave();
  mApp->KillBoard();
  mApp->PreNewGame(GameMode::GAMEMODE_CHALLENGE_ZEN_GARDEN, false);
}

void TreeOfWisdom::StoreButtonClicked() {
  Leave();
  StoreScreen *aStore = mApp->ShowStoreScreen();
  aStore->mBackButton->SetLabel("[STORE_BACK_TO_GAME]");
  aStore->mPage = StorePages::STORE_PAGE_ZEN2;
  aStore->WaitForResult(true);
  mApp->mMusic->MakeSureMusicIsPlaying(MusicTune::MUSIC_TUNE_ZEN_GARDEN);
}

void TreeOfWisdom::UseTool(int x, int y, CursorType /*theCursorType*/) {
  if (MouseOn(x, y)) {
    Fertilize();
  }

  mBoard->mTools.ClearCursor();
}

bool TreeOfWisdom::HitTest(int theX, int theY, HitResult *theHitResult) {
  Rect aTreeRect;
  int const aTreeSize = GetSize();
  if (aTreeSize <= 1) {
    aTreeRect = Rect(310, 275, 175, 175);
  } else if (aTreeSize < 7) {
    aTreeRect = Rect(290, 255, 205, 195);
  } else if (aTreeSize < 12) {
    aTreeRect = Rect(290, 215, 205, 225);
  } else {
    aTreeRect = Rect(280, 155, 225, 305);
  }

  if (aTreeRect.Contains(theX, theY)) {
    theHitResult->mObject = nullptr;
    theHitResult->mObjectType = GameObjectType::OBJECT_TYPE_TREE_OF_WISDOM;
    return true;
  }
  theHitResult->mObject = nullptr;
  theHitResult->mObjectType = GameObjectType::OBJECT_TYPE_NONE;
  return false;
}

bool TreeOfWisdom::CanFeed() {
  return mChallenge->mChallengeState != ChallengeState::STATECHALLENGE_TREE_JUST_GREW &&
         std::ranges::none_of(mBoard->GridItems(), [](const GridItem *theGridItem) {
           return theGridItem->mGridItemType == GridItemType::GRIDITEM_ZEN_TOOL;
         });
}
