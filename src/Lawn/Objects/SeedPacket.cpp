#include "Objects/SeedPacket.hpp"

#include <algorithm>
#include <array>
#include <format>
#include <span>
#include <string>
#include <vector>

#include "Common/ConstEnums.hpp"
#include "Common/GameConstants.hpp"
#include "Common/Resources.hpp"
#include "Gameplay/Board.hpp"
#include "Gameplay/Challenge.hpp"
#include "Gameplay/CursorObject.hpp"
#include "Gameplay/Cutscene.hpp"
#include "Gameplay/GameModes.hpp"
#include "Gameplay/MessageWidget.hpp"
#include "LawnApp.hpp"
#include "Objects/PlantDefinition.hpp"
#include "Objects/PlantType.hpp"
#include "Objects/ZombieDefinition.hpp"
#include "SexyAppFramework/Font.hpp"
#include "SexyAppFramework/Rect.hpp"
#include "SexyAppFramework/SexyMatrix.hpp"
#include "TodLib/FilterEffect.hpp"
#include "TodLib/TodCommon.hpp"
#include "TodLib/TodDebug.hpp"

using namespace Sexy;

namespace {
bool gIgnorePacketSpriteScale = false;

PacketLayout GetPacketLayout(SeedType theSeedType) {
  PacketLayout aLayout = theSeedType->mZombieType ? theSeedType->mZombieType->mPacketLayout : theSeedType->mPacketLayout;

  if (gLawnApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_BIG_TIME &&
      Plant::HasTrait(theSeedType, PlantTraits::BIG_TIME_GROWTH)) {
    aLayout.mOffsetX = 16.0f;
    aLayout.mOffsetY = 34.0f;
  }
  return aLayout;
}

bool IsImitaterOfPlant(SeedType theSeedType, SeedType theImitaterType) {
  return theSeedType == SeedType::Of<Plants::Imitater>() && Plant::IsValidImitaterType(theImitaterType);
}
} // namespace

SeedPacket::SeedPacket() {
  mWidth = 50;
  mHeight = 70;
}

void SeedPacket::PickNextSlotMachineSeed() {
  int const aPeasCount = mBoard->CountPlantByType(SeedType::Of<Plants::Peashooter>());

  static constexpr auto SLOT_SEED_TYPES = std::to_array<SeedType>({
      SeedType::Of<Plants::Sunflower>(),
      SeedType::Of<Plants::Peashooter>(),
      SeedType::Of<Plants::SnowPea>(),
      SeedType::Of<Plants::Wallnut>(),
      SeedType::Of<Packets::SlotMachineSun>(),
      SeedType::Of<Packets::SlotMachineDiamond>(),
  });

  std::vector<TodWeightedItem<SeedType>> aPicks;
  for (auto const aSeedType : SLOT_SEED_TYPES) {
    int aWeight = 100;
    if (aSeedType == SeedType::Of<Plants::Peashooter>()) {
      aWeight = TodAnimateCurve(0, 5, aPeasCount, 200, 100, TodCurves::CURVE_LINEAR);
    } else if (aSeedType == SeedType::Of<Packets::SlotMachineDiamond>()) {
      aWeight = 30;
    }

    if ((mIndex == 2 && aSeedType != SeedType::Of<Packets::SlotMachineDiamond>()) && (aSeedType == mBoard->mSeedBank->mSeedPackets[0].mSlotMachiningNextSeed ||
                                                                                      aSeedType == mBoard->mSeedBank->mSeedPackets[1].mSlotMachiningNextSeed)) {
      aWeight += aWeight / 2;
    }

    aPicks.push_back({aSeedType, aWeight});
  }

  mSlotMachiningNextSeed = TodPickFromWeightedArray(std::span(aPicks));
}

void SeedPacket::SlotMachineStart() {
  mSlotMachineCountDown = 300;
  mSlotMachiningPosition = 0.0f;
  PickNextSlotMachineSeed();
}

void SeedPacket::FlashIfReady() {
  if (!CanPickUp() || mBoard->mDebug.IsEasyPlantingEnabled()) {
    return;
  }

  if (!mBoard->HasConveyorBeltSeedBank()) {
    int const aRenderPosition = Board::MakeRenderOrder(RenderLayer::RENDER_LAYER_UI_BOTTOM, 0, 2);
    mApp->AddTodParticle(mX + mBoard->mSeedBank->mX, mY + mBoard->mSeedBank->mY, aRenderPosition,
                         ParticleEffect::PARTICLE_SEED_PACKET_FLASH);
  }

  if (mBoard->mTutorial.mTutorialState == TutorialState::TUTORIAL_LEVEL_1_REFRESH_PEASHOOTER) {
    mBoard->mTutorial.SetTutorialState(TutorialState::TUTORIAL_LEVEL_1_PICK_UP_PEASHOOTER);
  } else if (mBoard->mTutorial.mTutorialState == TutorialState::TUTORIAL_LEVEL_2_REFRESH_SUNFLOWER &&
             mPacketType == SeedType::Of<Plants::Sunflower>()) {
    mBoard->mTutorial.SetTutorialState(TutorialState::TUTORIAL_LEVEL_2_PICK_UP_SUNFLOWER);
  } else if (mBoard->mTutorial.mTutorialState == TutorialState::TUTORIAL_MORESUN_REFRESH_SUNFLOWER &&
             mPacketType == SeedType::Of<Plants::Sunflower>()) {
    mBoard->mTutorial.SetTutorialState(TutorialState::TUTORIAL_MORESUN_PICK_UP_SUNFLOWER);
  }
}

void SeedPacket::Activate() {
  TOD_ASSERT(mPacketType != SeedType());
  mActive = true;
}

void SeedPacket::Deactivate() {
  mActive = false;
  mRefreshCounter = 0;
  mRefreshTime = 0;
  mRefreshing = false;
}

void SeedPacket::SetActivate(bool theActive) {
  if (theActive) {
    Activate();
  } else {
    Deactivate();
  }
}

void SeedPacket::Update() {
  if (mApp->mGameScene != GameScenes::SCENE_PLAYING || mPacketType == SeedType()) {
    return;
  }

  if (mBoard->mMainCounter == 0) {
    FlashIfReady();
  }

  if (!mActive && mRefreshing) {
    mRefreshCounter++;
    if (mRefreshCounter > mRefreshTime) {
      mRefreshCounter = 0;
      mRefreshing = false;
      Activate();
      FlashIfReady();
    }
  }

  if (mSlotMachineCountDown > 0) {
    mSlotMachineCountDown--;
    float const aFlipsPerSecont =
        TodAnimateCurveFloat(SLOT_MACHINE_TIME, 0, mSlotMachineCountDown, 6.0f, 2.0f, TodCurves::CURVE_LINEAR);
    mSlotMachiningPosition += aFlipsPerSecont * 0.01f;

    if (mSlotMachiningPosition >= 1.0f) {
      mPacketType = mSlotMachiningNextSeed;
      if (mSlotMachineCountDown == 0) {
        Activate();
        mSlotMachiningPosition = 0.0f;
      } else {
        mSlotMachiningPosition -= 1.0f;
        PickNextSlotMachineSeed();
      }
    } else if (mSlotMachineCountDown == 0) {
      mSlotMachineCountDown = 1;
    }
  }
}

void SeedPacketDrawSeed(Graphics *g, float x, float y, SeedType theSeedType, SeedType theImitaterType, float theOffsetX,
                        float theOffsetY, float theScale) {
  Image *aImage = IMAGE_PACKET_PLANTS;
  SeedType aSeedType = theSeedType;
  if (IsImitaterOfPlant(theSeedType, theImitaterType)) {
    aSeedType = theImitaterType;
    static constexpr auto LIGHT_TINT_SEEDS = std::to_array({
        SeedType::Of<Plants::HypnoShroom>(),
        SeedType::Of<Plants::Squash>(),
        SeedType::Of<Plants::PotatoMine>(),
        SeedType::Of<Plants::Garlic>(),
        SeedType::Of<Plants::LilyPad>(),
    });
    bool const aUseLightTint = std::ranges::find(LIGHT_TINT_SEEDS, theImitaterType) != LIGHT_TINT_SEEDS.end();
    FilterEffect const aFilterEffect = aUseLightTint ? FilterEffect::FILTER_EFFECT_LESS_WASHED_OUT
                                                     : FilterEffect::FILTER_EFFECT_WASHED_OUT;
    aImage = FilterEffectGetImage(aImage, aFilterEffect);
  }

  if (aSeedType->mPacketPicture && g->mScaleX <= 1.0f) {
    TodDrawImageCelScaledF(g, aImage, x, y, *aSeedType->mPacketPicture, 0, g->mScaleX, g->mScaleY);
  } else {
    Graphics aSeedG(*g);
    aSeedG.mScaleX = theScale * g->mScaleX;
    aSeedG.mScaleY = theScale * g->mScaleY;
    Plant::DrawSeedType(&aSeedG, theSeedType, theImitaterType, DrawVariation::VARIATION_NORMAL, x + theOffsetX,
                        y + theOffsetY);
  }
}

// Column of the packet background in IMAGE_SEEDS.
namespace {
int GetPacketBackground(SeedType theSeedType, SeedType theUseSeedType) {
  if (theSeedType == SeedType::Of<Plants::Imitater>()) {
    return 0;
  }
  if (Plant::IsUpgrade(theUseSeedType)) {
    return 1;
  }
  return theSeedType->mPacketBackground.value_or(2);
}

void DrawPacketBackground(Graphics *g, float x, float y, int thePacketBackground) {
  if (g->mScaleX > 1 && !gIgnorePacketSpriteScale) {
    TodDrawImageCelScaledF(g, Sexy::IMAGE_SEEDPACKET_LARGER, x, y, 0, 0, g->mScaleX * 0.5f, g->mScaleY * 0.5f);
  } else {
    TodDrawImageCelScaledF(g, Sexy::IMAGE_SEEDS, x, y, thePacketBackground, 0, g->mScaleX, g->mScaleY);
  }
}

std::string GetPacketCostString(SeedType theSeedType, SeedType theImitaterType, SeedType theUseSeedType, bool theUseCurrentCost) {
  if (gLawnApp->mBoard == nullptr || !gLawnApp->mBoard->mBank.PlantUsesAcceleratedPricing(theUseSeedType)) {
    return std::format("{}", Plant::GetCost(theSeedType, theImitaterType));
  }

  if (theUseCurrentCost) {
    return std::format("{}", gLawnApp->mBoard->mBank.GetCurrentPlantCost(theSeedType, theImitaterType));
  }

  return std::format("{}+", Plant::GetCost(theSeedType, theImitaterType));
}

void DrawPacketCost(Graphics *g, float x, float y, const std::string &theCostStr) {
  Font *aTextFont = Sexy::FONT_PICO129;
  int const aTextOffsetX = 32 - aTextFont->StringWidth(theCostStr);
  int const aTextOffsetY = aTextFont->GetAscent() + 54;
  if (g->mScaleX == 1.0f && g->mScaleY == 1.0f) {
    TodDrawString(g, theCostStr, static_cast<int>(x + aTextOffsetX), static_cast<int>(y + aTextOffsetY), aTextFont, Color::BLACK, DrawStringJustification::DS_ALIGN_LEFT);
    return;
  }

  SexyMatrix3 aMatrix{};
  TodScaleTransformMatrix(aMatrix, aTextOffsetX * g->mScaleX + x + g->mTransX,
                          aTextOffsetY * g->mScaleY + y + g->mTransY, g->mScaleX, g->mScaleY);
  TodDrawStringMatrix(g, aTextFont, aMatrix, theCostStr, Color::BLACK);
}
} // namespace

void DrawSeedPacket(Graphics *g, float x, float y, SeedType theSeedType, SeedType theImitaterType, float thePercentDark,
                    int theGrayness, bool theDrawCost, bool theUseCurrentCost) {
  SeedType const aSeedType = IsImitaterOfPlant(theSeedType, theImitaterType) ? theImitaterType : theSeedType;

  if (theGrayness != 255) {
    g->SetColor(Color(theGrayness, theGrayness, theGrayness));
    g->SetColorizeImages(true);
  } else if (thePercentDark > 0) {
    g->SetColor(Color(128, 128, 128, 255));
    g->SetColorizeImages(true);
  }

  int const aPacketBackground = GetPacketBackground(theSeedType, aSeedType);
  DrawPacketBackground(g, x, y, aPacketBackground);

  PacketLayout const aLayout = GetPacketLayout(aSeedType);
  float const aOffsetX = g->mScaleX * aLayout.mOffsetX;
  float const aOffsetY = g->mScaleY * (aLayout.mOffsetY + 1.0f);
  bool const aDrawSeedInMiddle = !aSeedType->mHasPictureInBackground;
  if (aDrawSeedInMiddle) {
    SeedPacketDrawSeed(g, x, y, theSeedType, theImitaterType, aOffsetX, aOffsetY, aLayout.mScale);
  }

  if (thePercentDark > 0.0f) {
    int const aDarknessHeight = FloatRoundToInt(68.0f * thePercentDark) + 2;
    Graphics aPlantG(*g);
    aPlantG.SetColor(Color(64, 64, 64, 255));
    aPlantG.SetColorizeImages(true);
    aPlantG.ClipRect(static_cast<int>(x), static_cast<int>(y), static_cast<int>(SEED_PACKET_WIDTH * aPlantG.mScaleX), static_cast<int>(aDarknessHeight * aPlantG.mScaleY));
    TodDrawImageCelScaledF(&aPlantG, Sexy::IMAGE_SEEDS, x, y, aPacketBackground, 0, aPlantG.mScaleX,
                           aPlantG.mScaleY);
    if (aDrawSeedInMiddle) {
      SeedPacketDrawSeed(&aPlantG, x, y, theSeedType, theImitaterType, aOffsetX, aOffsetY, aLayout.mScale);
    }
  }

  if (theDrawCost) {
    DrawPacketCost(g, x, y, GetPacketCostString(theSeedType, theImitaterType, aSeedType, theUseCurrentCost));
  }

  g->SetColorizeImages(false);
}

void SeedPacket::Draw(Graphics *g) {
  float aPercentDark = 0.0f;
  if (!mActive) {
    if (mRefreshTime == 0) {
      aPercentDark = 1.0f;
    } else {
      aPercentDark = static_cast<float>(mRefreshTime - mRefreshCounter) / static_cast<float>(mRefreshTime);
    }
  }

  if (mSlotMachineCountDown > 0) {
    int const aOffsetY = FloatRoundToInt(-mHeight * mSlotMachiningPosition);

    Graphics aClipG(*g);
    aClipG.ClipRect(0, 0, mWidth, mHeight);

    DrawSeedPacket(&aClipG, 0.0f, aOffsetY, mPacketType, SeedType(), 0.0f, 128, false, false);
    DrawSeedPacket(&aClipG, 0.0f, mHeight + aOffsetY, mSlotMachiningNextSeed, SeedType(), 0.0f, 128, false,
                   false);
  } else {
    SeedType const aUseSeedType = GetUseSeedType();

    bool aDrawCost = true;
    if (mBoard->HasConveyorBeltSeedBank() || mApp->IsSlotMachineLevel()) {
      aDrawCost = false;
    }
    int const aCost = mBoard->mBank.GetCurrentPlantCost(mPacketType, mImitaterType);

    TutorialState const aTutorialState = mBoard->mTutorial.mTutorialState;
    bool const aTutorialHighlightsPacket =
        (aTutorialState == TutorialState::TUTORIAL_LEVEL_1_PICK_UP_PEASHOOTER && mBoard->mTutorial.mTutorialTimer == -1 &&
         mPacketType == SeedType::Of<Plants::Peashooter>()) ||
        ((aTutorialState == TutorialState::TUTORIAL_LEVEL_2_PICK_UP_SUNFLOWER ||
          aTutorialState == TutorialState::TUTORIAL_MORESUN_PICK_UP_SUNFLOWER) &&
         mPacketType == SeedType::Of<Plants::Sunflower>()) ||
        aTutorialState == TutorialState::TUTORIAL_WHACK_A_ZOMBIE_PICK_SEED;
    int aGrayness = 255;
    if (mApp->HasTrait(GameModeTraits::BEGHOULED) && !mActive) {
      aGrayness = 64;
    } else if (mApp->mGameScene != GameScenes::SCENE_PLAYING) {
      aGrayness = mBoard->mSeedBank->mCutSceneDarken;
      aPercentDark = 0.0f;
    } else if (aTutorialHighlightsPacket) {
      aGrayness = GetFlashingColor(mBoard->mMainCounter, 75).mRed;
    } else if (mBoard->mDebug.IsEasyPlantingEnabled()) {
      aPercentDark = 0.0f;
    } else if ((!mBoard->mBank.CanTakeSunMoney(aCost) && aDrawCost) || aPercentDark > 1.0f ||
               !mBoard->mGrid.PlantingRequirementsMet(aUseSeedType)) {
      aGrayness = 128;
    }

    DrawSeedPacket(g, mOffsetX, 0.0f, mPacketType, mImitaterType, aPercentDark, aGrayness, aDrawCost, true);
  }
}

SeedType SeedPacket::GetUseSeedType() const {
  return IsImitaterOfPlant(mPacketType, mImitaterType) ? mImitaterType : mPacketType;
}

bool SeedPacket::CanPickUp() {
  if (mBoard->mPaused || mApp->mGameScene != GameScenes::SCENE_PLAYING || mPacketType == SeedType()) {
    return false;
  }

  SeedType const aUseSeedType = GetUseSeedType();

  if (mApp->IsSlotMachineLevel()) {
    return false;
  }

  if (!mBoard->mDebug.IsEasyPlantingEnabled()) {
    if (!mActive) {
      return false;
    }

    int const aCost = mBoard->mBank.GetCurrentPlantCost(mPacketType, mImitaterType);
    if (!mBoard->mBank.CanTakeSunMoney(aCost) && !mBoard->HasConveyorBeltSeedBank()) {
      return false;
    }

    if (!mBoard->mGrid.PlantingRequirementsMet(aUseSeedType)) {
      return false;
    }
  }

  return true;
}

void SeedPacket::MouseDown(int /*x*/, int /*y*/, int /*theClickCount*/) {
  if (mBoard->mPaused || mApp->mGameScene != GameScenes::SCENE_PLAYING || mPacketType == SeedType()) {
    return;
  }

  if (mApp->IsSlotMachineLevel()) {
    if (!mBoard->mTutorial.mAdvice->IsBeingDisplayed()) {
      mBoard->mTutorial.DisplayAdvice("[ADVICE_SLOT_MACHINE_PULL]", MessageStyle::MESSAGE_STYLE_HINT_TALL_FAST,
                                      AdviceType::ADVICE_NONE);
    }
    mBoard->mChallenge->mSlotMachine.mRollCount = std::min(mBoard->mChallenge->mSlotMachine.mRollCount, 2);
    return;
  }

  if (!mBoard->mDebug.IsEasyPlantingEnabled() && RefuseIfUnusable()) {
    return;
  }

  mBoard->mTutorial.ClearAdvice(AdviceType::ADVICE_CANT_AFFORD_PLANT);
  for (SeedType const aSeedType : AllPlants()) {
    if (aSeedType->mUpgrade) {
      mBoard->mTutorial.ClearAdvice(aSeedType->mUpgrade->mNeedsAdvice);
    }
  }

  if (mApp->HasTrait(GameModeTraits::BEGHOULED)) {
    mBoard->mChallenge->mBeghouled.PacketClicked(this);
  } else if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_ZOMBIQUARIUM) {
    mBoard->mChallenge->mZombiquarium.PacketClicked(this);
  } else {
    PickUp();
  }
}

bool SeedPacket::RefuseIfUnusable() {
  bool const aIsSunTutorial = mApp->IsFirstTimeAdventureMode() && mBoard->mLevel == 1 &&
                              mBoard->mTutorial.mHelpDisplayed[static_cast<int>(AdviceType::ADVICE_CLICK_ON_SUN)];
  if (!mActive) {
    mApp->PlaySample(SOUND_BUZZER);
    if (aIsSunTutorial) {
      mBoard->mTutorial.DisplayAdvice("[ADVICE_SEED_REFRESH]", MessageStyle::MESSAGE_STYLE_TUTORIAL_LEVEL1,
                                      AdviceType::ADVICE_SEED_REFRESH);
    }
    return true;
  }

  int const aCost = mBoard->mBank.GetCurrentPlantCost(mPacketType, mImitaterType);
  if (!mBoard->mBank.CanTakeSunMoney(aCost) && !mBoard->HasConveyorBeltSeedBank()) {
    mApp->PlaySample(SOUND_BUZZER);
    mBoard->mBank.mOutOfMoneyCounter = 70;
    if (aIsSunTutorial) {
      mBoard->mTutorial.DisplayAdvice("[ADVICE_CANT_AFFORD_PLANT]", MessageStyle::MESSAGE_STYLE_TUTORIAL_LEVEL1,
                                      AdviceType::ADVICE_CANT_AFFORD_PLANT);
    }
    return true;
  }

  SeedType const aUseSeedType = GetUseSeedType();
  if (!mBoard->mGrid.PlantingRequirementsMet(aUseSeedType)) {
    mApp->PlaySample(SOUND_BUZZER);
    TOD_ASSERT(aUseSeedType->mUpgrade);
    if (const auto &anUpgrade = aUseSeedType->mUpgrade) {
      mBoard->mTutorial.DisplayAdvice(anUpgrade->mNeedsText, MessageStyle::MESSAGE_STYLE_HINT_LONG, anUpgrade->mNeedsAdvice);
    }
    return true;
  }

  return false;
}

void SeedPacket::PickUp() {
  mBoard->mTools.mCursorObject->mType = mPacketType;
  mBoard->mTools.mCursorObject->mImitaterType = mImitaterType;
  mBoard->mTools.mCursorObject->mCursorType = CursorType::CURSOR_TYPE_PLANT_FROM_BANK;
  mBoard->mTools.mCursorObject->mSeedBankIndex = mIndex;
  mApp->PlaySample(SOUND_SEEDLIFT);

  bool const aIsSunflower = mPacketType == SeedType::Of<Plants::Sunflower>();
  switch (mBoard->mTutorial.mTutorialState) {
  case TutorialState::TUTORIAL_LEVEL_1_PICK_UP_PEASHOOTER:
    mBoard->mTutorial.SetTutorialState(TutorialState::TUTORIAL_LEVEL_1_PLANT_PEASHOOTER);
    break;
  case TutorialState::TUTORIAL_LEVEL_2_PICK_UP_SUNFLOWER:
    mBoard->mTutorial.SetTutorialState(aIsSunflower ? TutorialState::TUTORIAL_LEVEL_2_PLANT_SUNFLOWER
                                                    : TutorialState::TUTORIAL_LEVEL_2_REFRESH_SUNFLOWER);
    break;
  case TutorialState::TUTORIAL_MORESUN_PICK_UP_SUNFLOWER:
    mBoard->mTutorial.SetTutorialState(aIsSunflower ? TutorialState::TUTORIAL_MORESUN_PLANT_SUNFLOWER
                                                    : TutorialState::TUTORIAL_MORESUN_REFRESH_SUNFLOWER);
    break;
  case TutorialState::TUTORIAL_WHACK_A_ZOMBIE_PICK_SEED:
  case TutorialState::TUTORIAL_WHACK_A_ZOMBIE_BEFORE_PICK_SEED:
    mBoard->mTutorial.SetTutorialState(TutorialState::TUTORIAL_WHACK_A_ZOMBIE_COMPLETED);
    break;
  default:
    break;
  }

  Deactivate();
}

void SeedPacket::WasPlanted() {
  TOD_ASSERT(mPacketType != SeedType());

  if (mBoard->HasConveyorBeltSeedBank()) {
    mBoard->mSeedBank->RemoveSeed(mIndex);
  } else if (mApp->IsSlotMachineLevel()) {
    Deactivate();
  } else if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_LAST_STAND &&
             mBoard->mChallenge->mChallengeState != ChallengeState::STATECHALLENGE_LAST_STAND_ONSLAUGHT) {
    mTimesUsed++;
    mActive = true;
    FlashIfReady();
  } else {
    mTimesUsed++;
    mRefreshing = true;
    mRefreshTime = Plant::GetRefreshTime(mPacketType, mImitaterType);
  }
}

bool SeedPacket::MouseHitTest(int theX, int theY, HitResult *theHitResult) {
  if (mSlotMachineCountDown > 0 || mPacketType == SeedType()) {
    theHitResult->mObject = nullptr;
    theHitResult->mObjectType = GameObjectType::OBJECT_TYPE_NONE;
    return false;
  }

  if (theX >= mX + mOffsetX && theX < mX + mOffsetX + mWidth && theY >= mY && theY < mY + mHeight) {
    theHitResult->mObject = this;
    theHitResult->mObjectType = GameObjectType::OBJECT_TYPE_SEEDPACKET;
    return true;
  }

  theHitResult->mObject = nullptr;
  theHitResult->mObjectType = GameObjectType::OBJECT_TYPE_NONE;
  return false;
}

SeedBank::SeedBank() {
  mWidth = IMAGE_SEEDBANK->GetWidth();
  mHeight = IMAGE_SEEDBANK->GetHeight();
}

void SeedBank::Draw(Graphics *g) {
  if (mBoard->mCutScene && mBoard->mCutScene->IsBeforePreloading()) {
    return;
  }

  if (mApp->mGameScene != GameScenes::SCENE_PLAYING) {
    g->mTransX -= mBoard->mX;
    g->mTransY -= mBoard->mY;
  }

  if (mApp->IsSlotMachineLevel()) {
    g->DrawImage(IMAGE_SUNBANK, 0, 0);
  } else if (mBoard->HasConveyorBeltSeedBank()) {
    g->DrawImage(IMAGE_CONVEYORBELT_BACKDROP, 83, 0);
    g->DrawImageCel(IMAGE_CONVEYORBELT, 90, 63, mConveyorBeltCounter / 4 % 6);
    g->SetClipRect(90, 0, 501, BOARD_HEIGHT);
  } else {
    int const aExtraWidth = mBoard->GetSeedBankExtraWidth();
    Rect const aSrcRect(IMAGE_SEEDBANK->mWidth - aExtraWidth - 12, 0, aExtraWidth + 12, IMAGE_SEEDBANK->mHeight);
    g->DrawImage(IMAGE_SEEDBANK, 0, 0);
    g->DrawImage(IMAGE_SEEDBANK, IMAGE_SEEDBANK->mWidth - 12, 0, aSrcRect);
  }

  gIgnorePacketSpriteScale = true;
  int const aNumPackets = ClampInt(mNumPackets, 0, SEEDBANK_MAX);
  for (int i = 0; i < aNumPackets; i++) {
    SeedPacket *aSeedPacket = &mSeedPackets[i];
    if (aSeedPacket->mPacketType != SeedType() && aSeedPacket->BeginDraw(g)) {
      aSeedPacket->Draw(g);
      aSeedPacket->EndDraw(g);
    }
  }
  gIgnorePacketSpriteScale = false;

  g->ClearClipRect();
  if (mApp->IsSlotMachineLevel() && mY > -IMAGE_SEEDBANK->GetHeight()) {
    g->DrawImage(IMAGE_SLOTMACHINE_OVERLAY, 189, -2);
  }

  if (!mBoard->HasConveyorBeltSeedBank()) {
    std::string const aMoneyLabel = std::format("{}", std::max(mBoard->mBank.mSunMoney, 0));
    Color aMoneyColor(0, 0, 0);
    if (mBoard->mBank.mOutOfMoneyCounter > 0 && mBoard->mBank.mOutOfMoneyCounter % 20 < 10) {
      aMoneyColor = Color(255, 0, 0);
    }

    TodDrawString(g, aMoneyLabel, 34, 78, FONT_CONTINUUMBOLD14, aMoneyColor,
                  DrawStringJustification::DS_ALIGN_CENTER);
  }

  if (mApp->mGameScene != GameScenes::SCENE_PLAYING) {
    g->mTransX += mBoard->mX;
    g->mTransY += mBoard->mY;
  }
}

bool SeedBank::MouseHitTest(int x, int y, HitResult *theHitResult) {
  if (x - mX <= mWidth - 5 && mNumPackets > 0) {
    for (SeedPacket &aSeedPacket : mSeedPackets) {
      if (aSeedPacket.MouseHitTest(x - mX, y - mY, theHitResult)) {
        return true;
      }
    }
  }

  theHitResult->mObject = nullptr;
  theHitResult->mObjectType = GameObjectType::OBJECT_TYPE_NONE;
  return false;
}

bool SeedBank::ContainsPoint(int theX, int theY) {
  return theX >= mX && theX < mX + mWidth && theY >= mY && theY < mY + mHeight;
}

void SeedBank::AddSeed(SeedType theSeedType, bool thePlaceOnLeft) {
  TOD_ASSERT(mBoard->HasConveyorBeltSeedBank());
  TOD_ASSERT(theSeedType != SeedType());

  int const aNumSeeds = GetNumSeedsOnConveyorBelt();
  int const aMaxPackets = ClampInt(mNumPackets, 0, SEEDBANK_MAX);
  if (aNumSeeds >= aMaxPackets || aNumSeeds < 0) {
    return;
  }

  SeedPacket *aSeedPacket = &mSeedPackets[aNumSeeds];
  aSeedPacket->mPacketType = theSeedType;
  aSeedPacket->mRefreshCounter = 0;
  aSeedPacket->mRefreshTime = 0;
  aSeedPacket->mRefreshing = false;
  aSeedPacket->mActive = true;
  aSeedPacket->mOffsetX = 515 - (SEED_PACKET_WIDTH + 1) * aNumSeeds;
  if (thePlaceOnLeft) {
    aSeedPacket->mOffsetX = 0;
  }
  if (aNumSeeds > 0) {
    SeedPacket const *aPrevPacket = &mSeedPackets[aNumSeeds - 1];
    if (aSeedPacket->mOffsetX < aPrevPacket->mOffsetX) {
      aSeedPacket->mOffsetX = aPrevPacket->mOffsetX + 40;
    }
  }
}

void SeedBank::RemoveSeed(int theIndex) {
  TOD_ASSERT(mBoard->HasConveyorBeltSeedBank());
  TOD_ASSERT(theIndex >= 0 && theIndex < GetNumSeedsOnConveyorBelt());
  int const aMaxPackets = ClampInt(mNumPackets, 0, SEEDBANK_MAX);
  if (theIndex < 0 || theIndex >= aMaxPackets) {
    return;
  }

  for (int i = theIndex; i < aMaxPackets; i++) {
    SeedPacket *aSeedPacket = &mSeedPackets[i];
    if (aSeedPacket->mPacketType == SeedType()) {
      break;
    }

    if (i == aMaxPackets - 1) {
      aSeedPacket->mPacketType = SeedType();
      aSeedPacket->mOffsetX = 0;
    } else {
      SeedPacket const *aNextPacket = &mSeedPackets[i + 1];
      aSeedPacket->mPacketType = aNextPacket->mPacketType;
      aSeedPacket->mOffsetX = aNextPacket->mOffsetX + SEED_PACKET_WIDTH + 1;
    }

    aSeedPacket->mRefreshCounter = 0;
    aSeedPacket->mRefreshTime = 0;
    aSeedPacket->mRefreshing = false;
    aSeedPacket->mActive = true;
  }
}

int SeedBank::GetNumSeedsOnConveyorBelt() {
  int const aMaxPackets = ClampInt(mNumPackets, 0, SEEDBANK_MAX);
  for (int i = 0; i < aMaxPackets; i++) {
    if (mSeedPackets[i].mPacketType == SeedType()) {
      return i;
    }
  }
  return aMaxPackets;
}

int SeedBank::CountOfTypeOnConveyorBelt(SeedType theSeedType) {
  int aCount = 0;
  int const aMaxPackets = ClampInt(mNumPackets, 0, SEEDBANK_MAX);
  for (int i = 0; i < aMaxPackets; i++) {
    if (mSeedPackets[i].mPacketType == theSeedType) {
      aCount++;
    }
  }
  return aCount;
}

void SeedPacket::SetPacketType(SeedType theSeedType, SeedType theImitaterType) {
  mPacketType = theSeedType;
  mImitaterType = theImitaterType;
  mRefreshCounter = 0;
  mRefreshTime = 0;
  mRefreshing = false;
  mActive = true;

  SeedType aUseSeedType = theSeedType;
  if (IsImitaterOfPlant(theSeedType, theImitaterType)) {
    aUseSeedType = theImitaterType;
  }

  if (mApp->HasTrait(GameModeTraits::READY_SEEDS) ||
      (mApp->IsSurvivalMode() && mBoard->mChallenge->mSurvivalStage > 0)) {
    return;
  }

  if ((Plant::IsUpgrade(aUseSeedType) && !mApp->IsSurvivalMode()) ||
      Plant::GetRefreshTime(mPacketType, mImitaterType) == 5000) {
    mRefreshTime = 3500;
    mRefreshing = true;
    mActive = false;
  } else if (Plant::IsUpgrade(aUseSeedType) && mApp->IsSurvivalMode()) {
    mRefreshTime = 8000;
    mRefreshing = true;
    mActive = false;
  } else if (Plant::GetRefreshTime(mPacketType, mImitaterType) == 3000) {
    mRefreshTime = 2000;
    mRefreshing = true;
    mActive = false;
  }
}

void SeedBank::UpdateConveyorBelt() {
  mConveyorBeltCounter++;
  if (mConveyorBeltCounter % CONVEYOR_SPEED == 0) {
    int const aMaxPackets = ClampInt(mNumPackets, 0, SEEDBANK_MAX);
    for (int i = 0; i < aMaxPackets; i++) {
      SeedPacket *aSeedPacket = &mSeedPackets[i];
      if (aSeedPacket->mOffsetX > 0) {
        aSeedPacket->mOffsetX = std::max(aSeedPacket->mOffsetX - 1, 0);
      }
    }

    mBoard->mTools.UpdateToolTip();
  }
}

void SeedBank::UpdateWidth() {
  mNumPackets = std::min(mBoard->GetNumSeedsInBank(), SEEDBANK_MAX);
  mWidth = IMAGE_SEEDBANK->GetWidth() + mBoard->GetSeedBankExtraWidth();
  for (int i = 0; i < mNumPackets; i++) {
    mSeedPackets[i].mX = mBoard->GetSeedPacketPositionX(i);
  }
}

void SeedBank::RefreshAllPackets() {
  int const aMaxPackets = ClampInt(mNumPackets, 0, SEEDBANK_MAX);
  for (int i = 0; i < aMaxPackets; i++) {
    SeedPacket *aSeedPacket = &mSeedPackets[i];
    if (aSeedPacket->mPacketType == SeedType()) {
      break;
    }

    if (aSeedPacket->mRefreshing) {
      aSeedPacket->mRefreshCounter = 0;
      aSeedPacket->mRefreshing = false;
      aSeedPacket->mActive = true;
      aSeedPacket->FlashIfReady();
    }
  }
}
