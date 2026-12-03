#include "Gameplay/Minigames/Beghouled.hpp"

#include <algorithm>
#include <array>
#include <cstdlib>
#include <format>
#include <numbers>
#include <span>

#include "Common/ConstEnums.hpp"
#include "Common/GameConstants.hpp"
#include "Common/LawnCommon.hpp"
#include "Common/Resources.hpp"
#include "Gameplay/Board.hpp"
#include "Gameplay/BoardWaves.hpp"
#include "Gameplay/Challenge.hpp"
#include "Gameplay/Cutscene.hpp"
#include "Gameplay/LawnGridSize.hpp"
#include "Gameplay/MessageWidget.hpp"
#include "Gameplay/ToolTipWidget.hpp"
#include "Gameplay/ZenGarden.hpp"
#include "LawnApp.hpp"
#include "Objects/Coin.hpp"
#include "Objects/CoinType.hpp"
#include "Objects/GridItem.hpp"
#include "Objects/LawnMower.hpp"
#include "Objects/Plant.hpp"
#include "Objects/Plants/AllPlants.hpp"
#include "Objects/Projectile.hpp"
#include "Objects/SeedPacket.hpp"
#include "Objects/Zombie.hpp"
#include "SexyAppFramework/EnumUtils.hpp"
#include "SexyAppFramework/Font.hpp"
#include "SexyAppFramework/Rect.hpp"
#include "SexyAppFramework/SexyMatrix.hpp"
#include "SexyAppFramework/WidgetManager.hpp"
#include "System/Achievements.hpp"
#include "System/Music.hpp"
#include "TodLib/Reanimator.hpp"
#include "TodLib/TodCommon.hpp"
#include "TodLib/TodDebug.hpp"
#include "TodLib/TodFoley.hpp"
#include "TodLib/TodParticle.hpp"
#include "TodLib/TodStringFile.hpp"
#include "Widget/GameButton.hpp"
#include "Widget/StoreScreen.hpp"

using namespace Sexy;

void Beghouled::LoadBoardState(BeghouledBoardState *theBoardState) {
  for (int i = 0; i < MAX_GRID_SIZE_X; i++) {
    for (int j = 0; j < MAX_GRID_SIZE_Y; j++) {
      theBoardState->mSeedType[i][j] = SeedType();
    }
  }

  for (Plant const *aPlant : mBoard->Plants()) {
    if (aPlant->mPlantCol < 0 || aPlant->mPlantCol >= MAX_GRID_SIZE_X || aPlant->mRow < 0 ||
        aPlant->mRow >= MAX_GRID_SIZE_Y) {
      continue;
    }

    theBoardState->mSeedType[aPlant->mPlantCol][aPlant->mRow] = aPlant->GetType();
  }
}

bool Beghouled::TwistValidMove(int theGridX, int theGridY, BeghouledBoardState *theBoardState) {
  if (theGridX < 0 || theGridY < 0 || theGridX > 6 || theGridY > 3) {
    return false;
  }

  return theBoardState->mSeedType[theGridX][theGridY] != SeedType() &&
         theBoardState->mSeedType[theGridX + 1][theGridY] != SeedType() &&
         theBoardState->mSeedType[theGridX][theGridY + 1] != SeedType() &&
         theBoardState->mSeedType[theGridX + 1][theGridY + 1] != SeedType();
}

bool Beghouled::TwistMoveCausesMatch(int theGridX, int theGridY, BeghouledBoardState *theBoardState) {
  if (!TwistValidMove(theGridX, theGridY, theBoardState)) {
    return false;
  }

  SeedType const aSeed1 = theBoardState->mSeedType[theGridX][theGridY];
  SeedType const aSeed2 = theBoardState->mSeedType[theGridX + 1][theGridY];
  SeedType const aSeed3 = theBoardState->mSeedType[theGridX][theGridY + 1];
  SeedType const aSeed4 = theBoardState->mSeedType[theGridX + 1][theGridY + 1];

  theBoardState->mSeedType[theGridX][theGridY] = aSeed3;
  theBoardState->mSeedType[theGridX + 1][theGridY] = aSeed1;
  theBoardState->mSeedType[theGridX][theGridY + 1] = aSeed4;
  theBoardState->mSeedType[theGridX + 1][theGridY + 1] = aSeed2;

  bool const aHasMatch = BoardHasMatch(theBoardState);

  theBoardState->mSeedType[theGridX][theGridY] = aSeed1;
  theBoardState->mSeedType[theGridX + 1][theGridY] = aSeed2;
  theBoardState->mSeedType[theGridX][theGridY + 1] = aSeed3;
  theBoardState->mSeedType[theGridX + 1][theGridY + 1] = aSeed4;

  return aHasMatch;
}

bool Beghouled::TwistSquareFromMouse(int theX, int theY, int &theGridX, int &theGridY) {
  theGridX = mBoard->mGrid.PixelToGridX(theX - 40, theY - 40);
  theGridY = mBoard->mGrid.PixelToGridY(theX - 40, theY - 40);
  if (theGridX == -1 || theGridY == -1 || theGridX > 6 || theGridY > 3) {
    theGridX = -1;
    theGridY = -1;
    return false;
  }
  return true;
}

void Beghouled::TwistMouseDown(int x, int y) {
  if (mBoard->mCompletion.HasLevelAwardDropped()) {
    return;
  }

  BeghouledBoardState aBoardState;
  LoadBoardState(&aBoardState);

  int aGridX = 0;
  int aGridY = 0;
  if (TwistSquareFromMouse(x, y, aGridX, aGridY) && TwistValidMove(aGridX, aGridY, &aBoardState)) {
    Plant *aPlant1 = mBoard->mGrid.GetTopPlantAt(aGridX, aGridY, PlantPriority::TOPPLANT_ANY);
    Plant *aPlant2 = mBoard->mGrid.GetTopPlantAt(aGridX + 1, aGridY, PlantPriority::TOPPLANT_ANY);
    Plant *aPlant3 = mBoard->mGrid.GetTopPlantAt(aGridX, aGridY + 1, PlantPriority::TOPPLANT_ANY);
    Plant *aPlant4 = mBoard->mGrid.GetTopPlantAt(aGridX + 1, aGridY + 1, PlantPriority::TOPPLANT_ANY);
    if (aPlant1 == nullptr || aPlant2 == nullptr || aPlant3 == nullptr || aPlant4 == nullptr) {
      return;
    }

    if (!TwistMoveCausesMatch(aGridX, aGridY, &aBoardState)) {
      aPlant1->mX = mBoard->mGrid.GridToPixelX(aPlant1->mPlantCol, aPlant1->mRow) + 20;
      aPlant2->mY = mBoard->mGrid.GridToPixelY(aPlant2->mPlantCol, aPlant2->mRow) + 20;
      aPlant3->mY = mBoard->mGrid.GridToPixelY(aPlant3->mPlantCol, aPlant3->mRow) - 20;
      aPlant4->mX = mBoard->mGrid.GridToPixelX(aPlant4->mPlantCol, aPlant4->mRow) - 20;
      mApp->PlayFoley(FoleyType::FOLEY_FLOOP);
    } else {
      aPlant1->mPlantCol++;
      aPlant1->mRenderOrder = aPlant1->CalcRenderOrder();
      aPlant2->mRow++;
      aPlant2->mRenderOrder = aPlant2->CalcRenderOrder();
      aPlant3->mRow--;
      aPlant3->mRenderOrder = aPlant3->CalcRenderOrder();
      aPlant4->mPlantCol--;
      aPlant4->mRenderOrder = aPlant4->CalcRenderOrder();
      mBoard->mGrid.InvalidatePlantGrid();
      StartFalling(ChallengeState::STATECHALLENGE_BEGHOULED_MOVING);
    }
  }
}

void Beghouled::StartFalling(ChallengeState theState) {
  mChallenge->mChallengeState = theState;
  mChallenge->mChallengeStateCounter = 100;
  mBoard->mTutorial.ClearAdvice(AdviceType::ADVICE_BEGHOULED_NO_MOVES);
}

bool Beghouled::IsValidMove(int theFromX, int theFromY, int theToX, int theToY,
                            BeghouledBoardState *theBoardState) const {
  if (theBoardState == nullptr ||
      theFromX < 0 || theFromX >= 9 || theToX < 0 || theToX >= 9 ||
      theFromY < 0 || theFromY >= 6 || theToY < 0 || theToY >= 6 ||
      mEated[theFromX][theFromY] || mEated[theToX][theToY]) {
    return false;
  }

  SeedType const aSeedFrom = theBoardState->mSeedType[theFromX][theFromY];
  SeedType const aSeedTo = theBoardState->mSeedType[theToX][theToY];
  if (aSeedFrom == SeedType()) {
    return false;
  }

  theBoardState->mSeedType[theFromX][theFromY] = aSeedTo;
  theBoardState->mSeedType[theToX][theToY] = aSeedFrom;

  bool const aValid = BoardHasMatch(theBoardState);

  theBoardState->mSeedType[theFromX][theFromY] = aSeedFrom;
  theBoardState->mSeedType[theToX][theToY] = aSeedTo;

  return aValid;
}

void Beghouled::DragUpdate(int x, int y) {
  int const aDeltaX = x - mMouseDownX;
  int const aDeltaY = y - mMouseDownY;
  if (abs(aDeltaX) >= 10 || abs(aDeltaY) >= 10) {
    mBoard->mTutorial.ClearAdvice(AdviceType::ADVICE_BEGHOULED_DRAG_TO_MATCH_3);
    mMouseCapture = false;

    int const aGridXFrom = mBoard->mGrid.PixelToGridX(mMouseDownX, mMouseDownY);
    int const aGridYFrom = mBoard->mGrid.PixelToGridY(mMouseDownX, mMouseDownY);
    int aGridXTo = 0;
    int aGridYTo = 0;
    if (abs(aDeltaX) > abs(aDeltaY)) {
      aGridXTo = aGridXFrom + (aDeltaX > 0 ? 1 : -1);
      aGridYTo = aGridYFrom;
    } else {
      aGridXTo = aGridXFrom;
      aGridYTo = aGridYFrom + (aDeltaY > 0 ? 1 : -1);
    }

    BeghouledBoardState aBoardState;
    LoadBoardState(&aBoardState);
    Plant *aPlantFrom = mBoard->mGrid.GetTopPlantAt(aGridXFrom, aGridYFrom, PlantPriority::TOPPLANT_ANY);
    if (!IsValidMove(aGridXFrom, aGridYFrom, aGridXTo, aGridYTo, &aBoardState)) {
      if (aPlantFrom) {
        if (aGridXTo > aGridXFrom) {
          aPlantFrom->mX += 30;
        } else if (aGridXTo < aGridXFrom) {
          aPlantFrom->mX -= 30;
        } else if (aGridYTo > aGridYFrom) {
          aPlantFrom->mY += 30;
        } else if (aGridYTo < aGridYFrom) {
          aPlantFrom->mY -= 30;
        }

        mApp->PlayFoley(FoleyType::FOLEY_FLOOP);
      }
    } else {
      Plant *aPlantTo = mBoard->mGrid.GetTopPlantAt(aGridXTo, aGridYTo, PlantPriority::TOPPLANT_ANY);

      if (aPlantFrom) {
        aPlantFrom->mPlantCol = aGridXTo;
        aPlantFrom->mRow = aGridYTo;
        aPlantFrom->mRenderOrder = aPlantFrom->CalcRenderOrder();
      }

      if (aPlantTo) {
        aPlantTo->mPlantCol = aGridXFrom;
        aPlantTo->mRow = aGridYFrom;
        aPlantTo->mRenderOrder = aPlantTo->CalcRenderOrder();
      }

      mBoard->mGrid.InvalidatePlantGrid();
      StartFalling(ChallengeState::STATECHALLENGE_BEGHOULED_MOVING);
    }
  }
}

SeedType Beghouled::GetPlantAt(int theGridX, int theGridY, BeghouledBoardState *theBoardState) {
  if (theBoardState == nullptr || theGridX < 0 || theGridX >= 9 || theGridY < 0 || theGridY >= 6) {
    return {};
  }

  return theBoardState->mSeedType[theGridX][theGridY];
}

void Beghouled::RemoveHorizontalMatch(int theGridX, int theGridY, BeghouledBoardState *theBoardState) {
  SeedType const aSeedType = GetPlantAt(theGridX, theGridY, theBoardState);
  do {
    Plant *aPlant = mBoard->mGrid.GetTopPlantAt(theGridX, theGridY, PlantPriority::TOPPLANT_ANY);
    if (aPlant) {
      aPlant->Die();
    }
    theGridX++;
  } while (GetPlantAt(theGridX, theGridY, theBoardState) == aSeedType);
}

void Beghouled::RemoveVerticalMatch(int theGridX, int theGridY, BeghouledBoardState *theBoardState) {
  SeedType const aSeedType = GetPlantAt(theGridX, theGridY, theBoardState);
  do {
    Plant *aPlant = mBoard->mGrid.GetTopPlantAt(theGridX, theGridY, PlantPriority::TOPPLANT_ANY);
    if (aPlant) {
      aPlant->Die();
    }
    theGridY++;
  } while (GetPlantAt(theGridX, theGridY, theBoardState) == aSeedType);
}

void Beghouled::FallIntoSquare(int theGridX, int theGridY, BeghouledBoardState *theBoardState) {
  if (mEated[theGridX][theGridY]) {
    return;
  }

  for (int aGridY = theGridY - 1; aGridY >= 0; aGridY--) {
    Plant *aPlant = mBoard->mGrid.GetTopPlantAt(theGridX, aGridY, PlantPriority::TOPPLANT_ANY);
    if (aPlant) {
      aPlant->mRow = theGridY;
      aPlant->mRenderOrder = aPlant->CalcRenderOrder();
      mBoard->mGrid.InvalidatePlantGrid();
      theBoardState->mSeedType[theGridX][theGridY] = aPlant->GetType();
      theBoardState->mSeedType[theGridX][aGridY] = SeedType();
      StartFalling(ChallengeState::STATECHALLENGE_BEGHOULED_FALLING);
      break;
    }
  }
}

void Beghouled::MakePlantsFall(BeghouledBoardState *theBoardState) {
  for (int aGridY = BEGHOULED_MAX_GRIDSIZEY - 1; aGridY >= 0; aGridY--) {
    for (int aGridX = 0; aGridX < BEGHOULED_MAX_GRIDSIZEX; aGridX++) {
      if (GetPlantAt(aGridX, aGridY, theBoardState) == SeedType()) {
        FallIntoSquare(aGridX, aGridY, theBoardState);
      }
    }
  }
}

void Beghouled::UpdateCraters() {
  if (mBoard->mSeedBank->mNumPackets != 5) {
    return;
  }

  SeedPacket *aSeedPacket = &mBoard->mSeedBank->mSeedPackets[4];
  TOD_ASSERT(aSeedPacket->mPacketType == SeedType::Of<Packets::BeghouledCrater>());
  aSeedPacket->SetActivate(CanClearCrater());
}

void Beghouled::ClearCrater(int theCount) {
  mBoard->mTutorial.ClearAdvice(AdviceType::ADVICE_BEGHOULED_USE_CRATER_1);
  mBoard->mTutorial.ClearAdvice(AdviceType::ADVICE_BEGHOULED_USE_CRATER_2);

  for (int aGridX = 0; aGridX < MAX_GRID_SIZE_X; aGridX++) {
    for (int aGridY = 0; aGridY < BEGHOULED_MAX_GRIDSIZEY; aGridY++) {
      if (mEated[aGridX][aGridY]) {
        mEated[aGridX][aGridY] = false;
        if (--theCount == 0) {
          UpdateCraters();
          return;
        }
      }
    }
  }
}

void Beghouled::Score(int theGridX, int theGridY, int theNumPlants, bool theIsHorizontal) {
  mApp->PlayFoley(FoleyType::FOLEY_ART_CHALLENGE);

  float aPosX = mBoard->mGrid.GridToPixelX(theGridX, theGridY);
  float aPosY = mBoard->mGrid.GridToPixelY(theGridX, theGridY);
  float aOffset = 160.0f;
  if (theNumPlants == 3) {
    aOffset = 80.0f;
  } else if (theNumPlants == 4) {
    aOffset = 120.0f;
  }
  if (theIsHorizontal) {
    aPosX += aOffset;
  } else {
    aPosY += aOffset;
  }

  mChallenge->mChallengeScore++;
  if (mBoard->mSeedBank->mNumPackets == 0) {
    mBoard->mSeedBank->mSeedPackets[0].SetPacketType(SeedType::Of<Plants::Repeater>(), SeedType());
    mBoard->mSeedBank->mSeedPackets[1].SetPacketType(SeedType::Of<Plants::FumeShroom>(), SeedType());
    mBoard->mSeedBank->mSeedPackets[2].SetPacketType(SeedType::Of<Plants::TallNut>(), SeedType());
    mBoard->mSeedBank->mSeedPackets[3].SetPacketType(SeedType::Of<Packets::BeghouledShuffle>(), SeedType());
    mBoard->mSeedBank->mNumPackets = 4;

    mBoard->mTutorial.DisplayAdvice("[ADVICE_BEGHOULED_SAVE_SUN]", MessageStyle::MESSAGE_STYLE_HINT_FAST, AdviceType::ADVICE_BEGHOULED_SAVE_SUN);

    if (CanClearCrater()) {
      mBoard->mSeedBank->mSeedPackets[4].SetPacketType(SeedType::Of<Packets::BeghouledCrater>(), SeedType());
      mBoard->mSeedBank->mNumPackets = 5;
    }
  } else {
    if (!mBoard->mTutorial.mAdvice->IsBeingDisplayed()) {
      std::string const aMsg = TodReplaceNumberString("[ADVICE_BEGHOULED_MATCH_3]", "{SCORE}", BEGHOULED_WINNING_SCORE);
      mBoard->mTutorial.DisplayAdvice(aMsg, MessageStyle::MESSAGE_STYLE_HINT_FAST, AdviceType::ADVICE_BEGHOULED_MATCH_3);
    }
    if (mChallenge->mChallengeScore >= BEGHOULED_WINNING_SCORE - 5) {
      mBoard->mTutorial.DisplayAdvice("[ADVICE_BEGHOULED_ALMOST_THERE]", MessageStyle::MESSAGE_STYLE_HINT_FAST, AdviceType::ADVICE_ALMOST_THERE);
    }
  }

  if (mChallenge->mChallengeScore >= BEGHOULED_WINNING_SCORE) {
    mChallenge->mChallengeScore = BEGHOULED_WINNING_SCORE;
    mChallenge->SpawnLevelAward(theGridX, theGridY);
    mBoard->mTutorial.ClearAdvice(AdviceType::ADVICE_NONE);
  } else {
    int aNumSuns = theNumPlants - 2 + mMatchesThisMove;
    if (theNumPlants >= 5) {
      aNumSuns += 2;
    }
    aNumSuns = ClampInt(aNumSuns, 1, 5);

    for (int i = 0; i < aNumSuns; i++) {
      mBoard->AddCoin(static_cast<int>(aPosX + 20 * i - 10), static_cast<int>(aPosY), CoinType::Of<Coins::Sun>(), CoinMotion::COIN_MOTION_COIN);
    }
  }

  mMatchesThisMove++;
}

void Beghouled::RemoveMatches(BeghouledBoardState *theBoardState) {
  for (int aGridY = 0; aGridY < BEGHOULED_MAX_GRIDSIZEY; aGridY++) {
    for (int aGridX = 0; aGridX < BEGHOULED_MAX_GRIDSIZEX; aGridX++) {
      int const aHorMatchLength = HorizontalMatchLength(aGridX, aGridY, theBoardState);
      if (aHorMatchLength >= 3) {
        RemoveHorizontalMatch(aGridX, aGridY, theBoardState);
        Score(aGridX, aGridY, aHorMatchLength, true);
      }

      int const aVerMatchLength = VerticalMatchLength(aGridX, aGridY, theBoardState);
      if (aVerMatchLength >= 3) {
        RemoveVerticalMatch(aGridX, aGridY, theBoardState);
        Score(aGridX, aGridY, aVerMatchLength, false);
      }
    }
  }
}

int Beghouled::HorizontalMatchLength(int theGridX, int theGridY, BeghouledBoardState *theBoardState) {
  SeedType const aSeedType = GetPlantAt(theGridX, theGridY, theBoardState);
  if (aSeedType == SeedType() || GetPlantAt(theGridX - 1, theGridY, theBoardState) == aSeedType) {
    return 0;
  }

  int aLength = 1;
  while (GetPlantAt(theGridX + aLength, theGridY, theBoardState) == aSeedType) {
    aLength++;
  }
  return aLength;
}

int Beghouled::VerticalMatchLength(int theGridX, int theGridY, BeghouledBoardState *theBoardState) {
  SeedType const aSeedType = GetPlantAt(theGridX, theGridY, theBoardState);
  if (aSeedType == SeedType() || GetPlantAt(theGridX, theGridY - 1, theBoardState) == aSeedType) {
    return 0;
  }

  int aLength = 1;
  while (GetPlantAt(theGridX, theGridY + aLength, theBoardState) == aSeedType) {
    aLength++;
  }
  return aLength;
}

bool Beghouled::BoardHasMatch(BeghouledBoardState *theBoardState) {
  for (int aCol = 0; aCol < 8; aCol++) {
    for (int aRow = 0; aRow < 5; aRow++) {
      if (HorizontalMatchLength(aCol, aRow, theBoardState) >= 3 ||
          VerticalMatchLength(aCol, aRow, theBoardState) >= 3) {
        return true;
      }
    }
  }
  return false;
}

SeedType Beghouled::PickSeed(int theGridX, int theGridY, BeghouledBoardState *theBoardState,
                             bool theAllowMatches) const {
  TOD_ASSERT(theBoardState->mSeedType[theGridX][theGridY] == SeedType());
  int aCount = 0;
  std::array<SeedType, 6> aPickArray;

  for (int i = 0; i < 6; i++) {
    SeedType aSeedType;
    switch (i) {
    case 0:
      aSeedType = SeedType::Of<Plants::PuffShroom>();
      break;
    case 1:
      aSeedType = SeedType::Of<Plants::Starfruit>();
      break;
    case 2:
      aSeedType = SeedType::Of<Plants::MagnetShroom>();
      break;
    case 3:
      aSeedType = SeedType::Of<Plants::SnowPea>();
      break;
    case 4:
      aSeedType = SeedType::Of<Plants::Wallnut>();
      break;
    case 5:
      aSeedType = SeedType::Of<Plants::Peashooter>();
      break;
    default:
      TOD_ASSERT(false);
      break;
    }

    if (mPurcasedUpgrade[static_cast<int>(BeghouledUpgrade::BEGHOULED_UPGRADE_REPEATER)] &&
        aSeedType == SeedType::Of<Plants::Peashooter>()) {
      aSeedType = SeedType::Of<Plants::Repeater>();
    }
    if (mPurcasedUpgrade[static_cast<int>(BeghouledUpgrade::BEGHOULED_UPGRADE_FUMESHROOM)] &&
        aSeedType == SeedType::Of<Plants::PuffShroom>()) {
      aSeedType = SeedType::Of<Plants::FumeShroom>();
    }
    if (mPurcasedUpgrade[static_cast<int>(BeghouledUpgrade::BEGHOULED_UPGRADE_TALLNUT)] &&
        aSeedType == SeedType::Of<Plants::Wallnut>()) {
      aSeedType = SeedType::Of<Plants::TallNut>();
    }

    theBoardState->mSeedType[theGridX][theGridY] = aSeedType;

    if (theAllowMatches || !BoardHasMatch(theBoardState)) {
      aPickArray[aCount] = aSeedType;
      aCount++;
    }
  }

  theBoardState->mSeedType[theGridX][theGridY] = SeedType();
  return TodPickFromArray(std::span(aPickArray).first(aCount));
}

void Beghouled::FillHoles(BeghouledBoardState *theBoardState, bool theAllowMatches) const {
  for (int aCol = 0; aCol < BEGHOULED_MAX_GRIDSIZEX; aCol++) {
    for (int aRow = 0; aRow < BEGHOULED_MAX_GRIDSIZEY; aRow++) {
      if (theBoardState->mSeedType[aCol][aRow] == SeedType() && !mEated[aCol][aRow]) {
        theBoardState->mSeedType[aCol][aRow] = PickSeed(aCol, aRow, theBoardState, theAllowMatches);
      }
    }
  }
}

void Beghouled::CreatePlants(BeghouledBoardState *theOldBoardState, BeghouledBoardState *theNewBoardState) {
  for (int aCol = 0; aCol < BEGHOULED_MAX_GRIDSIZEX; aCol++) {
    int aFallY = 80;
    for (int aRow = BEGHOULED_MAX_GRIDSIZEY - 1; aRow >= 0; aRow--) {
      SeedType const aSeedType = theNewBoardState->mSeedType[aCol][aRow];
      if (theOldBoardState->mSeedType[aCol][aRow] == SeedType() && aSeedType != SeedType()) {
        aFallY -= 100;
        Plant *aPlant = mBoard->NewPlant(aCol, aRow, aSeedType, SeedType());
        if (aPlant) {
          aPlant->mY = aFallY;
        }
        StartFalling(ChallengeState::STATECHALLENGE_BEGHOULED_FALLING);
      }
    }
  }
}

void Beghouled::MakeStartBoard() {
  BeghouledBoardState aEmptyBoardState;
  LoadBoardState(&aEmptyBoardState);
  BeghouledBoardState aBoardState;
  LoadBoardState(&aBoardState);

  FillHoles(&aBoardState, false);
  TOD_ASSERT(!BoardHasMatch(&aBoardState));

  if (!BoardHasMatch(&aBoardState)) {
    CreatePlants(&aEmptyBoardState, &aBoardState);
  }
}

void Beghouled::PopulateBoard() {
  BeghouledBoardState aEmptyBoardState;
  BeghouledBoardState aBoardState;
  LoadBoardState(&aEmptyBoardState);
  bool const aAllowGeneratedCascades = BoardHasMatch(&aEmptyBoardState);

  for (int i = 0; i < 2; i++) {
    LoadBoardState(&aBoardState);
    FillHoles(&aBoardState, aAllowGeneratedCascades);
    if (CheckForPossibleMoves(&aBoardState)) {
      break;
    }
  }

  CreatePlants(&aEmptyBoardState, &aBoardState);
}

bool Beghouled::CheckForPossibleMoves(BeghouledBoardState *theBoardState) const {
  GameMode const aGameMode = mApp->mGameMode;

  for (int aRow = 0; aRow < BEGHOULED_MAX_GRIDSIZEY; aRow++) {
    for (int aCol = 0; aCol < BEGHOULED_MAX_GRIDSIZEX; aCol++) {
      if (aGameMode == GameMode::GAMEMODE_CHALLENGE_BEGHOULED) {
        if (IsValidMove(aCol, aRow, aCol + 1, aRow, theBoardState) ||
            IsValidMove(aCol, aRow, aCol, aRow + 1, theBoardState)) {
          return true;
        }
      } else if (aGameMode == GameMode::GAMEMODE_CHALLENGE_BEGHOULED_TWIST && TwistMoveCausesMatch(aCol, aRow, theBoardState)) {
        return true;
      }
    }
  }
  return false;
}

void Beghouled::DragStart(int x, int y) {
  if (!mBoard->mCompletion.HasLevelAwardDropped()) {
    mMouseCapture = true;
    mMouseDownX = x;
    mMouseDownY = y;
  }
}

bool Beghouled::UpdatePlant(Plant *thePlant) {
  bool aMoving = false;
  int const aDiffX = mBoard->mGrid.GridToPixelX(thePlant->mPlantCol, thePlant->mRow) - thePlant->mX;
  int const aDiffY = mBoard->mGrid.GridToPixelY(thePlant->mPlantCol, thePlant->mRow) - thePlant->mY;
  int const aDelta = mChallenge->mChallengeState == ChallengeState::STATECHALLENGE_BEGHOULED_MOVING
                         ? 3
                         : TodAnimateCurve(90, 30, mChallenge->mChallengeStateCounter, 1, 20, TodCurves::CURVE_EASE_IN);
  int aDeltaX = 0;
  int aDeltaY = 0;

  if (aDiffX > 0) {
    aDeltaX = std::min(aDelta, aDiffX);
    thePlant->mX += aDeltaX;
    aMoving = true;
  } else if (aDiffX < 0) {
    aDeltaX = -std::min(aDelta, -aDiffX);
    thePlant->mX += aDeltaX;
    aMoving = true;
  }
  if (aDiffY > 0) {
    aDeltaY = std::min(aDelta, aDiffY);
    thePlant->mY += aDeltaY;
    aMoving = true;
  } else if (aDiffY < 0) {
    aDeltaY = -std::min(aDelta, -aDiffY);
    thePlant->mY += aDeltaY;
    aMoving = true;
  }

  auto *aMagnet = thePlant->As<Plants::Magnet>();
  if (aMagnet && (aMagnet->mState == PlantState::STATE_MAGNETSHROOM_CHARGING || aMagnet->mState == PlantState::STATE_MAGNETSHROOM_SUCKING)) {
    aMagnet->OffsetFirstItem(aDeltaX, aDeltaY);
  }

  return aMoving;
}

void Beghouled::FlashPlant(int theFlashX, int theFlashY, int theFromX, int theFromY, int theToX, int theToY) {
  if (theFlashX == theFromX && theFlashY == theFromY) {
    theFlashX = theToX;
    theFlashY = theToY;
  } else if (theFlashX == theToX && theFlashY == theToY) {
    theFlashX = theFromX;
    theFlashY = theFromY;
  }

  Plant *aFlashPlant = mBoard->mGrid.GetTopPlantAt(theFlashX, theFlashY, PlantPriority::TOPPLANT_ONLY_NORMAL_POSITION);
  if (aFlashPlant && aFlashPlant->mBeghouledFlashCountdown <= 300) {
    aFlashPlant->mBeghouledFlashCountdown = 300;
  }
}

bool Beghouled::TwistFlashMatch(BeghouledBoardState *theBoardState, int theGridX, int theGridY) {
  if (!TwistMoveCausesMatch(theGridX, theGridY, theBoardState)) {
    return false;
  }

  for (int i = 0; i < 4; i++) {
    Plant *aPlant = mBoard->mGrid.GetTopPlantAt(theGridX + (i % 2), theGridY + (i / 2), PlantPriority::TOPPLANT_ANY);
    if (aPlant && aPlant->mBeghouledFlashCountdown <= 300) {
      aPlant->mBeghouledFlashCountdown = 300;
    }
  }
  return true;
}

bool Beghouled::FlashFromBoardState(BeghouledBoardState *theBoardState, int theFromX, int theFromY, int theToX,
                                    int theToY) {
  TOD_ASSERT(theFromX >= 0 && theFromX < BEGHOULED_MAX_GRIDSIZEX && theFromY >= 0 &&
             theFromY < BEGHOULED_MAX_GRIDSIZEY);
  TOD_ASSERT(theToX >= 0 && theToX < BEGHOULED_MAX_GRIDSIZEX && theToY >= 0 && theToY < BEGHOULED_MAX_GRIDSIZEY);

  if (mEated[theFromX][theFromY] || mEated[theToX][theToY]) {
    return false;
  }

  SeedType const aFromSeedType = theBoardState->mSeedType[theFromX][theFromY];
  SeedType const aToSeedType = theBoardState->mSeedType[theToX][theToY];
  theBoardState->mSeedType[theFromX][theFromY] = aToSeedType;
  theBoardState->mSeedType[theToX][theToY] = aFromSeedType;

  bool aHasMatch = false;
  for (int aRow = 0; aRow < BEGHOULED_MAX_GRIDSIZEY; aRow++) {
    for (int aCol = 0; aCol < BEGHOULED_MAX_GRIDSIZEX; aCol++) {
      if (HorizontalMatchLength(aCol, aRow, theBoardState) >= 3) {
        for (int i = 0; i < 3; i++) {
          FlashPlant(aCol + i, aRow, theFromX, theFromY, theToX, theToY);
        }
      }

      else if (VerticalMatchLength(aCol, aRow, theBoardState) >= 3) {
        for (int i = 0; i < 3; i++) {
          FlashPlant(aCol, aRow + i, theFromX, theFromY, theToX, theToY);
        }
      } else {
        continue;
      }

      aHasMatch = true;
      break;
    }
  }

  theBoardState->mSeedType[theFromX][theFromY] = aFromSeedType;
  theBoardState->mSeedType[theToX][theToY] = aToSeedType;
  return aHasMatch;
}

void Beghouled::CancelMatchFlashing() {
  for (Plant *aPlant : mBoard->Plants()) {
    aPlant->mBeghouledFlashCountdown = std::min(aPlant->mBeghouledFlashCountdown, 25);
  }
}

void Beghouled::FlashAMatch() {
  BeghouledBoardState aBoardState;
  LoadBoardState(&aBoardState);

  GameMode const aGameMode = mApp->mGameMode;
  if (aGameMode == GameMode::GAMEMODE_CHALLENGE_BEGHOULED) {
    for (int aRow = 0; aRow <= BEGHOULED_MAX_GRIDSIZEY - 1; aRow++) {
      for (int aCol = 0; aCol <= BEGHOULED_MAX_GRIDSIZEX - 1; aCol++) {
        if ((aCol < BEGHOULED_MAX_GRIDSIZEX - 1 &&
             FlashFromBoardState(&aBoardState, aCol, aRow, aCol + 1, aRow)) ||
            (aRow < BEGHOULED_MAX_GRIDSIZEY - 1 &&
             FlashFromBoardState(&aBoardState, aCol, aRow, aCol, aRow + 1))) {
          return;
        }
      }
    }
  } else if (aGameMode == GameMode::GAMEMODE_CHALLENGE_BEGHOULED_TWIST) {
    for (int aRow = 0; aRow <= BEGHOULED_MAX_GRIDSIZEY - 1; aRow++) {
      for (int aCol = 0; aCol <= BEGHOULED_MAX_GRIDSIZEX - 1; aCol++) {
        if (TwistFlashMatch(&aBoardState, aCol, aRow)) {
          return;
        }
      }
    }
  }
}

void Beghouled::Update() {
  mBoard->mWaves.mProgressMeterWidth =
      TodAnimateCurve(0, BEGHOULED_WINNING_SCORE, mChallenge->mChallengeScore, 0, PROGRESS_METER_COUNTER, TodCurves::CURVE_LINEAR);

  bool aMovingPlant = false;
  for (Plant *aPlant : mBoard->Plants()) {
    if (UpdatePlant(aPlant)) {
      aMovingPlant = true;
    }
  }

  if (mBoard->mSeedBank->mNumPackets > 4 && !mBoard->mTutorial.mAdvice->IsBeingDisplayed() &&
      !mBoard->mTutorial.mHelpDisplayed[AdviceType::ADVICE_BEGHOULED_USE_CRATER_2]) {
    int const aCost = mBoard->mBank.GetCurrentPlantCost(SeedType::Of<Packets::BeghouledCrater>(), SeedType());
    if (mBoard->mBank.CanTakeSunMoney(aCost) && CanClearCrater() && !mBoard->mCompletion.HasLevelAwardDropped()) {
      mBoard->mTutorial.DisplayAdvice("[ADVICE_BEGHOULED_USE_CRATER_2]", MessageStyle::MESSAGE_STYLE_HINT_FAST,
                                      AdviceType::ADVICE_BEGHOULED_USE_CRATER_2);
    }
  }

  if (IsTwist() && mChallenge->mChallengeState == ChallengeState::STATECHALLENGE_NORMAL) {
    if (TwistSquareFromMouse(mApp->mWidgetManager->mLastMouseX, mApp->mWidgetManager->mLastMouseY,
                             mSelectedGridX, mSelectedGridY)) {
      BeghouledBoardState aBoardState;
      LoadBoardState(&aBoardState);
      if (!TwistValidMove(mSelectedGridX, mSelectedGridY, &aBoardState)) {
        mSelectedGridX = -1;
        mSelectedGridY = -1;
      }
    }
  } else {
    mSelectedGridX = -1;
    mSelectedGridY = -1;
  }

  if (!aMovingPlant &&
      (mChallenge->mChallengeState == ChallengeState::STATECHALLENGE_BEGHOULED_FALLING || mChallenge->mChallengeState == ChallengeState::STATECHALLENGE_BEGHOULED_MOVING)) {
    mChallenge->mChallengeState = ChallengeState::STATECHALLENGE_NORMAL;
    mChallenge->mChallengeStateCounter = 1500;

    BeghouledBoardState aBoardState;
    LoadBoardState(&aBoardState);
    RemoveMatches(&aBoardState);
    LoadBoardState(&aBoardState);
    MakePlantsFall(&aBoardState);
    PopulateBoard();

    if (mChallenge->mChallengeState == ChallengeState::STATECHALLENGE_BEGHOULED_FALLING) {
      return;
    }

    mChallenge->mChallengeStateCounter = 1500;
    mMatchesThisMove = 0;
    CheckStuckState();
  }

  if (mChallenge->mChallengeStateCounter != 0) {
    mChallenge->mChallengeStateCounter--;
    if (mChallenge->mChallengeStateCounter <= 0 && !mBoard->mCompletion.HasLevelAwardDropped()) {
      if (mChallenge->mChallengeState == ChallengeState::STATECHALLENGE_NORMAL) {
        FlashAMatch();
        mChallenge->mChallengeStateCounter = 1500;
      } else if (mChallenge->mChallengeState == ChallengeState::STATECHALLENGE_BEGHOULED_NO_MATCHES) {
        mApp->AddTodParticle(BOARD_WIDTH / 2.0f, BOARD_HEIGHT / 2.0f, static_cast<int>(RenderLayer::RENDER_LAYER_TOP), ParticleEffect::PARTICLE_SCREEN_FLASH);
        Shuffle();
      }
    }
  }
}

void Beghouled::CheckStuckState() {
  if (mChallenge->mChallengeState != ChallengeState::STATECHALLENGE_NORMAL || mBoard->mCompletion.HasLevelAwardDropped()) {
    return;
  }

  BeghouledBoardState aBoardState;
  LoadBoardState(&aBoardState);
  if (!CheckForPossibleMoves(&aBoardState)) {
    mChallenge->mChallengeState = ChallengeState::STATECHALLENGE_BEGHOULED_NO_MATCHES;
    mChallenge->mChallengeStateCounter = 500;
    mBoard->mTutorial.DisplayAdviceAgain("[ADVICE_BEGHOULED_NO_MOVES]", MessageStyle::MESSAGE_STYLE_HINT_FAST, AdviceType::ADVICE_BEGHOULED_NO_MOVES);
  }
}

void Beghouled::DrawBackdrop(Graphics *g) {
  for (int aGridY = 0; aGridY < MAX_GRID_SIZE_Y; aGridY++) {
    for (int aGridX = 0; aGridX < MAX_GRID_SIZE_X; aGridX++) {
      if (mEated[aGridX][aGridY]) {
        g->DrawImageCel(Sexy::IMAGE_CRATER, mBoard->mGrid.GridToPixelX(aGridX, aGridY) - 8,
                        mBoard->mGrid.GridToPixelY(aGridX, aGridY) + 40, 1, 0);
      }
    }
  }

  if (IsTwist()) {
    HitResult aHitResult;
    mBoard->mHitTest.MouseHitTest(mApp->mWidgetManager->mLastMouseX, mApp->mWidgetManager->mLastMouseY, &aHitResult);
    if (mSelectedGridX != -1 && mSelectedGridY != -1 && aHitResult.mObjectType != GameObjectType::OBJECT_TYPE_COIN) {
      float const aPixelX = mBoard->mGrid.GridToPixelX(mSelectedGridX, mSelectedGridY) + 80;
      float const aPixelY = mBoard->mGrid.GridToPixelY(mSelectedGridX, mSelectedGridY) + 100;

      SexyTransform2D aTransform;
      TodScaleRotateTransformMatrix(aTransform, aPixelX + g->mTransX, aPixelY + g->mTransY, -mBoard->mMainCounter * 2 * std::numbers::pi_v<float> * 0.001f, 1, 1);

      Image *aImageOverlay = Sexy::IMAGE_BEGHOULED_TWIST_OVERLAY;
      Rect const aSrcRect = Rect(0, 0, aImageOverlay->mWidth, aImageOverlay->mHeight);
      TodBltMatrix(g, aImageOverlay, aTransform, g->mClipRect, Color(255, 255, 255, 128), g->mDrawMode, aSrcRect);
    }
  }
}

void Beghouled::PacketClicked(SeedPacket *theSeedPacket) {

  int const aPacketCost = mBoard->mBank.GetCurrentPlantCost(theSeedPacket->mPacketType, SeedType());
  if (!mBoard->mBank.CanTakeSunMoney(aPacketCost)) {
    return;
  }

  if (theSeedPacket->mPacketType == SeedType::Of<Plants::Repeater>() &&
      !mPurcasedUpgrade[static_cast<int>(BeghouledUpgrade::BEGHOULED_UPGRADE_REPEATER)]) {
    mPurcasedUpgrade[static_cast<int>(BeghouledUpgrade::BEGHOULED_UPGRADE_REPEATER)] = true;

    for (Plant *aPlant : mBoard->Plants()) {
      if (aPlant->Is<Plants::Peashooter>()) {
        aPlant->Die();
        mBoard->AddPlant(aPlant->mPlantCol, aPlant->mRow, SeedType::Of<Plants::Repeater>(), SeedType());
      }
    }
    theSeedPacket->Deactivate();
  } else if (theSeedPacket->mPacketType == SeedType::Of<Plants::FumeShroom>() &&
             !mPurcasedUpgrade[static_cast<int>(BeghouledUpgrade::BEGHOULED_UPGRADE_FUMESHROOM)]) {
    mPurcasedUpgrade[static_cast<int>(BeghouledUpgrade::BEGHOULED_UPGRADE_FUMESHROOM)] = true;

    for (Plant *aPlant : mBoard->Plants()) {
      if (aPlant->Is<Plants::PuffShroom>()) {
        aPlant->Die();
        mBoard->AddPlant(aPlant->mPlantCol, aPlant->mRow, SeedType::Of<Plants::FumeShroom>(), SeedType());
      }
    }
    theSeedPacket->Deactivate();
  } else if (theSeedPacket->mPacketType == SeedType::Of<Plants::TallNut>() &&
             !mPurcasedUpgrade[static_cast<int>(BeghouledUpgrade::BEGHOULED_UPGRADE_TALLNUT)]) {
    mPurcasedUpgrade[static_cast<int>(BeghouledUpgrade::BEGHOULED_UPGRADE_TALLNUT)] = true;

    for (Plant *aPlant : mBoard->Plants()) {
      if (aPlant->Is<Plants::Wallnut>()) {
        aPlant->Die();
        mBoard->AddPlant(aPlant->mPlantCol, aPlant->mRow, SeedType::Of<Plants::TallNut>(), SeedType());
      }
    }
    theSeedPacket->Deactivate();
  } else if (theSeedPacket->mPacketType == SeedType::Of<Packets::BeghouledShuffle>()) {
    if (mChallenge->mChallengeState == ChallengeState::STATECHALLENGE_BEGHOULED_FALLING || mChallenge->mChallengeState == ChallengeState::STATECHALLENGE_BEGHOULED_MOVING) {
      return;
    }

    Shuffle();
  } else if (theSeedPacket->mPacketType == SeedType::Of<Packets::BeghouledCrater>()) {
    if (!CanClearCrater() || mChallenge->mChallengeState == ChallengeState::STATECHALLENGE_BEGHOULED_FALLING ||
        mChallenge->mChallengeState == ChallengeState::STATECHALLENGE_BEGHOULED_MOVING) {
      return;
    }

    ClearCrater(1);
    StartFalling(ChallengeState::STATECHALLENGE_BEGHOULED_FALLING);
  }

  mBoard->mBank.TakeSunMoney(aPacketCost);
}

void Beghouled::Shuffle() {
  mBoard->mTutorial.ClearAdvice(AdviceType::ADVICE_NONE);

  for (Plant *aPlant : mBoard->Plants()) {
    aPlant->Die();
  }

  StartFalling(ChallengeState::STATECHALLENGE_BEGHOULED_FALLING);
}

bool Beghouled::CanClearCrater() {
  for (int aRow = 0; aRow < 5; aRow++) {
    for (int aCol = 0; aCol < 8; aCol++) {
      if (mEated[aCol][aRow]) {
        return true;
      }
    }
  }

  return false;
}

void Beghouled::StartLevel() {
  mChallenge->mChallengeStateCounter = 1500;
  MakeStartBoard();
  UpdateCraters();

  mBoard->mTutorial.DisplayAdvice(IsTwist() ? "[ADVICE_BEGHOULED_TWIST_TO_MATCH_3]" : "[ADVICE_BEGHOULED_DRAG_TO_MATCH_3]",
                                  MessageStyle::MESSAGE_STYLE_HINT_FAST, AdviceType::ADVICE_NONE);
}

bool Beghouled::IsTwist() {
  return mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_BEGHOULED_TWIST;
}

void Beghouled::InitLevel() {
  if (IsTwist()) {
    mSelectedGridX = -1;
    mSelectedGridY = -1;
  }
}

void Beghouled::UpdatePaused() {
  if (IsTwist()) {
    mSelectedGridX = -1;
    mSelectedGridY = -1;
  }
}

bool Beghouled::MouseMove(int x, int y) {
  if (IsTwist() || mBoard->mCompletion.HasLevelAwardDropped()) {
    return false;
  }

  if (mMouseCapture) {
    DragUpdate(x, y);
    return true;
  }

  HitResult aHitResult;
  mBoard->mHitTest.MouseHitTest(x, y, &aHitResult);
  return aHitResult.mObjectType == GameObjectType::OBJECT_TYPE_PLANT;
}

bool Beghouled::MouseDown(int x, int y, int /*theClickCount*/, HitResult *theHitResult) {
  if (mChallenge->mChallengeState != ChallengeState::STATECHALLENGE_NORMAL) {
    return false;
  }

  if (IsTwist()) {
    TwistMouseDown(x, y);
    return false;
  }

  if (theHitResult->mObjectType == GameObjectType::OBJECT_TYPE_PLANT) {
    DragStart(x, y);
    return true;
  }
  return false;
}

void Beghouled::MouseUp(int /*x*/, int /*y*/) {
  if (IsTwist()) {
    return;
  }

  if (mMouseCapture && !mBoard->mTutorial.mAdvice->IsBeingDisplayed() && mChallenge->mChallengeScore == 0) {
    mBoard->mTutorial.DisplayAdvice("[ADVICE_BEGHOULED_DRAG_TO_MATCH_3]", MessageStyle::MESSAGE_STYLE_HINT_FAST,
                                    AdviceType::ADVICE_BEGHOULED_DRAG_TO_MATCH_3);
  }
  DragCancel();
}

void Beghouled::ClearCursor() {
  if (!IsTwist()) {
    DragCancel();
  }
}

void Beghouled::ZombieAtePlant(Zombie * /*theZombie*/, Plant *thePlant) {
  if (thePlant->mPlantCol < 0 || thePlant->mPlantCol >= MAX_GRID_SIZE_X || thePlant->mRow < 0 ||
      thePlant->mRow >= MAX_GRID_SIZE_Y) {
    return;
  }

  mEated[thePlant->mPlantCol][thePlant->mRow] = true;
  if (mBoard->mSeedBank->mNumPackets == 4) {
    mBoard->mSeedBank->mSeedPackets[4].SetPacketType(SeedType::Of<Packets::BeghouledCrater>());
    mBoard->mSeedBank->mNumPackets = 5;

    mBoard->mTutorial.DisplayAdvice("[ADVICE_BEGHOULED_USE_CRATER_1]", MessageStyle::MESSAGE_STYLE_HINT_FAST,
                                    AdviceType::ADVICE_BEGHOULED_USE_CRATER_1);
  }

  CheckStuckState();
  UpdateCraters();
}

std::string Beghouled::GetProgressText() {
  return std::format("{} / {} {}", mChallenge->mChallengeScore, BEGHOULED_WINNING_SCORE, TodStringTranslate("[MATCHES]"));
}
