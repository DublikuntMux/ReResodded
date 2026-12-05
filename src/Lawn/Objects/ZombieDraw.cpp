#include <algorithm>
#include <array>

#include "Common/ConstEnums.hpp"
#include "Common/GameConstants.hpp"
#include "Common/Resources.hpp"
#include "Gameplay/Board.hpp"
#include "Gameplay/Cutscene.hpp"
#include "LawnApp.hpp"
#include "Objects/Zombie.hpp"
#include "Objects/ZombieDefinition.hpp"
#include "Objects/ZombieRenderer.hpp"
#include "Objects/ZombieStatus.hpp"
#include "Save/SaveContext.hpp"
#include "SexyAppFramework/Point.hpp"
#include "TodLib/Attachment.hpp"
#include "TodLib/Reanimator.hpp"
#include "TodLib/TodCommon.hpp"
#include "TodLib/TodDebug.hpp"

using namespace Sexy;

void ZombieRenderer::ReanimColors::ApplyTo(Reanimation *theReanim) const {
  theReanim->mColorOverride = mOverride;
  theReanim->mExtraAdditiveColor = mExtraAdditive;
  theReanim->mEnableExtraAdditiveDraw = mEnableExtraAdditive;
}

void ZombieRenderer::DrawReanim(Zombie &theZombie, Graphics *theGraphics, const ZombieDrawPosition &theDrawPos, int theBaseRenderGroup) const {
  Reanimation *aBodyReanim = theZombie.mApp->ReanimationGet(theZombie.mBodyReanimID);
  if (aBodyReanim == nullptr) {
    TodTrace("[LawnProject] - Missing zombie reanimation");
    return;
  }

  if (theDrawPos.mClipHeight > CLIP_HEIGHT_LIMIT) {
    float const aDrawHeight = 120.0f - theDrawPos.mClipHeight + 71.0f;
    theGraphics->SetClipRect(static_cast<int>(theDrawPos.mImageOffsetX - 200.0f), static_cast<int>(theDrawPos.mImageOffsetY + theDrawPos.mBodyY - 78.0f), 520, static_cast<int>(aDrawHeight));
  }

  int aFadeAlpha = 255;
  if (mZombieFade >= 0) {
    aFadeAlpha = ClampInt(255 * mZombieFade / 10, 0, 255);
  }

  ReanimColors const aBodyColors = GetBodyColors(theZombie, aFadeAlpha);
  aBodyColors.ApplyTo(aBodyReanim);

  theZombie.DrawBody(theGraphics, theDrawPos, aBodyReanim, theBaseRenderGroup);

  if (theZombie.mArmor.mShieldType != ShieldType::SHIELDTYPE_NONE) {
    GetShieldColors(theZombie, aFadeAlpha).ApplyTo(aBodyReanim);

    float const aShieldHitOffset = theZombie.mArmor.GetShieldHitOffset();

    theGraphics->mTransX += aShieldHitOffset;
    aBodyReanim->DrawRenderGroup(theGraphics, RENDER_GROUP_SHIELD);
    theGraphics->mTransX -= aShieldHitOffset;
  }

  if (theZombie.mArmor.mShieldType == ShieldType::SHIELDTYPE_NEWSPAPER || theZombie.mArmor.mShieldType == ShieldType::SHIELDTYPE_DOOR ||
      theZombie.mArmor.mShieldType == ShieldType::SHIELDTYPE_LADDER) {
    aBodyColors.ApplyTo(aBodyReanim);
    aBodyReanim->DrawRenderGroup(theGraphics, RENDER_GROUP_OVER_SHIELD);
  }

  theGraphics->ClearClipRect();
}

ZombieRenderer::ReanimColors ZombieRenderer::GetBodyColors(Zombie &theZombie, int theFadeAlpha) {
  int const aFlashHealthFraction = theZombie.GetDefinition().mFlashHealthFraction;
  ReanimColors aColors{Color(255, 255, 255, theFadeAlpha), Color::BLACK, false};
  if (theZombie.mZombiePhase == ZombiePhase::PHASE_ZOMBIE_BURNED) {
    aColors.mOverride = Color(0, 0, 0, theFadeAlpha);
  } else if (aFlashHealthFraction != 0 && theZombie.mZombiePhase != ZombiePhase::PHASE_ZOMBIE_DYING &&
             theZombie.mBodyHealth < theZombie.mBodyMaxHealth / aFlashHealthFraction) {
    int const aGrayness = TodAnimateCurve(0, 39, theZombie.mBoard->mMainCounter % 40, 155, 255, TodCurves::CURVE_BOUNCE);
    if (theZombie.mStatus.mChilledCounter > 0 || theZombie.mStatus.mIceTrapCounter > 0) {
      int const aColdColor = TodAnimateCurve(0, 39, theZombie.mBoard->mMainCounter % 40, 65, 75, TodCurves::CURVE_BOUNCE);
      aColors.mOverride = Color(aColdColor, aColdColor, aGrayness, theFadeAlpha);
    } else {
      aColors.mOverride = Color(aGrayness, aGrayness, aGrayness, theFadeAlpha);
    }
  } else if (theZombie.mStatus.mMindControlled) {
    Color aColor = ZOMBIE_MINDCONTROLLED_COLOR;
    aColor.mAlpha = theFadeAlpha;
    aColors = {aColor, aColor, true};
  } else if (theZombie.mStatus.mChilledCounter > 0 || theZombie.mStatus.mIceTrapCounter > 0) {
    Color const aColor(75, 75, 255, theFadeAlpha);
    aColors = {aColor, aColor, true};
  } else if (theZombie.mZombieHeight == ZombieHeight::HEIGHT_ZOMBIQUARIUM && theZombie.mBodyHealth < 100) {
    Color const aColor(100, 150, 25, theFadeAlpha);
    aColors = {aColor, aColor, true};
  }

  if (theZombie.mJustGotShotCounter > 0 && !theZombie.IsBobsledTeamWithSled()) {
    int const aGrayness = theZombie.mJustGotShotCounter * 10;
    Color const aHighlightColor(aGrayness, aGrayness, aGrayness, 255);
    aColors.mExtraAdditive = ColorAdd(aHighlightColor, aColors.mExtraAdditive);
    aColors.mEnableExtraAdditive = true;
  }
  return aColors;
}

ZombieRenderer::ReanimColors ZombieRenderer::GetShieldColors(Zombie &theZombie, int theFadeAlpha) {
  if (theZombie.mZombiePhase == ZombiePhase::PHASE_ZOMBIE_BURNED) {
    return {Color(0, 0, 0, theFadeAlpha), Color::BLACK, false};
  }
  if (theZombie.mArmor.mShieldJustGotShotCounter > 0) {
    int const aGrayness = theZombie.mArmor.mShieldJustGotShotCounter * 10;
    return {Color(aGrayness, aGrayness, aGrayness, theFadeAlpha), Color::WHITE, true};
  }
  return {Color(255, 255, 255, theFadeAlpha), Color::BLACK, false};
}

Point ZombieRenderer::GetHeadOffset(const Zombie &theZombie) {
  // Follows the frames of the walk cycle.
  static constexpr auto WALK_HEAD_OFFSETS = std::to_array<std::array<int, 2>>({
      {50, 2},
      {49, 1},
      {49, 2},
      {48, 4},
      {48, 5},
      {48, 4},
      {48, 2},
      {49, 1},
      {49, 2},
      {50, 4},
      {50, 5},
      {50, 4},
  });

  if (theZombie.mIsEating) {
    return {47, 4};
  }

  bool const aIsInWalkCycle = theZombie.mFrame >= 0 && theZombie.mFrame < static_cast<int>(WALK_HEAD_OFFSETS.size());
  const auto &aOffset = aIsInWalkCycle ? WALK_HEAD_OFFSETS[theZombie.mFrame] : WALK_HEAD_OFFSETS.back();
  return {aOffset[0], aOffset[1]};
}

void ZombieRenderer::GetDrawPos(Zombie &theZombie, ZombieDrawPosition &theDrawPos) {
  auto [anImageOffsetX, anImageOffsetY] = theZombie.GetDefinition().mImageOffset;
  theDrawPos.mImageOffsetX = theZombie.mPosX - theZombie.mX + anImageOffsetX;
  theDrawPos.mImageOffsetY = theZombie.mPosY - theZombie.mY + anImageOffsetY;

  Point const aHeadOffset = GetHeadOffset(theZombie);
  theDrawPos.mHeadX = aHeadOffset.mX;
  theDrawPos.mHeadY = aHeadOffset.mY;
  theDrawPos.mArmY = theDrawPos.mHeadY / 2;

  theDrawPos.mBodyY = -theZombie.mAltitude;
  theDrawPos.mClipHeight = CLIP_HEIGHT_OFF;

  if (theZombie.mZombiePhase == ZombiePhase::PHASE_RISING_FROM_GRAVE) {
    theDrawPos.mClipHeight = theDrawPos.mBodyY;
    if (!theZombie.mInPool) {
      float const aHeightLimit = std::min(theZombie.mPhaseCounter, 40);
      theDrawPos.mClipHeight += aHeightLimit;
    }

    RaiseToHighGround(theZombie, theDrawPos);
  } else if (theZombie.AdjustDrawPos(theDrawPos)) {
    return;
  } else if (theZombie.mInPool) {
    theDrawPos.mClipHeight = -theZombie.mAltitude - 7.0f;
    theDrawPos.mClipHeight += 10.0f - 10.0f * theZombie.mScaleZombie;

    if (theZombie.mIsEating) {
      theDrawPos.mClipHeight += 7.0f;
    }
  } else if (theZombie.mZombiePhase == ZombiePhase::PHASE_DANCER_RISING) {
    theDrawPos.mClipHeight = -theZombie.mAltitude;
    RaiseToHighGround(theZombie, theDrawPos);
  } else if ((theZombie.mZombiePhase == ZombiePhase::PHASE_DIGGER_RISING ||
              theZombie.mZombiePhase == ZombiePhase::PHASE_DIGGER_RISE_WITHOUT_AXE) &&
             (theZombie.mPhaseCounter > 20)) {
    theDrawPos.mClipHeight = -theZombie.mAltitude;
  }
}

void ZombieRenderer::RaiseToHighGround(Zombie &theZombie, ZombieDrawPosition &theDrawPos) {
  if (theZombie.IsOnHighGround()) {
    theDrawPos.mBodyY -= HIGH_GROUND_HEIGHT;
  }
}

void ZombieRenderer::Draw(Zombie &theZombie, Graphics *theGraphics) const {
  if (theZombie.mZombieHeight == ZombieHeight::HEIGHT_GETTING_BUNGEE_DROPPED) {
    return;
  }

  ZombieDrawPosition aDrawPos;
  GetDrawPos(theZombie, aDrawPos);

  if (theZombie.mApp->mGameScene == GameScenes::SCENE_ZOMBIES_WON && !SetupDrawZombieWon(theZombie, theGraphics)) {
    return;
  }

  if (theZombie.mStatus.mIceTrapCounter > 0) {
    ZombieStatus::DrawIceTrap(theZombie, theGraphics, aDrawPos, false);
  }
  if (theZombie.mApp->mGameMode != GameMode::GAMEMODE_CHALLENGE_INVISIGHOUL || theZombie.mFromWave == Zombie::ZOMBIE_WAVE_UI) {
    DrawReanim(theZombie, theGraphics, aDrawPos, RENDER_GROUP_NORMAL);
  }
  if (theZombie.mStatus.mIceTrapCounter > 0) {
    ZombieStatus::DrawIceTrap(theZombie, theGraphics, aDrawPos, true);
  }
  if (theZombie.mStatus.mButteredCounter > 0) {
    ZombieStatus::DrawButter(theZombie, theGraphics, aDrawPos);
  }

  if (theZombie.mAttachmentID != AttachmentID::ATTACHMENTID_NULL) {
    Graphics aParticleGraphics(*theGraphics);
    theZombie.MakeParentGraphicsFrame(&aParticleGraphics);
    aParticleGraphics.mTransY += aDrawPos.mBodyY;

    if (aDrawPos.mClipHeight > CLIP_HEIGHT_LIMIT) {
      float const aDrawHeight = 120.0f - aDrawPos.mClipHeight + 21.0f;
      aParticleGraphics.ClipRect(static_cast<int>(theZombie.mX + aDrawPos.mImageOffsetX - 400.0f), static_cast<int>(theZombie.mY + aDrawPos.mImageOffsetY - 28.0f), 920, static_cast<int>(aDrawHeight));
    }

    AttachmentDraw(theZombie.mAttachmentID, &aParticleGraphics, false);
  }

  theGraphics->ClearClipRect();
}

bool ZombieRenderer::HasShadow(Zombie &theZombie) {
  if (theZombie.mZombiePhase == ZombiePhase::PHASE_ZOMBIE_DYING || theZombie.mZombiePhase == ZombiePhase::PHASE_DIGGER_RISING ||
      theZombie.mZombiePhase == ZombiePhase::PHASE_DIGGER_TUNNELING_PAUSE_WITHOUT_AXE ||
      theZombie.mZombiePhase == ZombiePhase::PHASE_DIGGER_RISE_WITHOUT_AXE ||
      theZombie.mZombiePhase == ZombiePhase::PHASE_DIGGER_TUNNELING || theZombie.mZombiePhase == ZombiePhase::PHASE_RISING_FROM_GRAVE ||
      theZombie.mZombiePhase == ZombiePhase::PHASE_DANCER_RISING || theZombie.mZombiePhase == ZombiePhase::PHASE_BOBSLED_BOARDING ||
      theZombie.mZombiePhase == ZombiePhase::PHASE_POLEVAULTER_IN_VAULT ||
      theZombie.mZombiePhase == ZombiePhase::PHASE_DOLPHIN_INTO_POOL || theZombie.mZombiePhase == ZombiePhase::PHASE_SNORKEL_INTO_POOL) {
    return false;
  }

  if (!theZombie.CastsShadow()) {
    return false;
  }

  if (theZombie.mZombieHeight == ZombieHeight::HEIGHT_DRAGGED_UNDER || theZombie.mZombieHeight == ZombieHeight::HEIGHT_IN_TO_CHIMNEY ||
      theZombie.mZombieHeight == ZombieHeight::HEIGHT_GETTING_BUNGEE_DROPPED) {
    return false;
  }

  if (theZombie.mInPool) {
    return false;
  }

  if (theZombie.mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_ZOMBIQUARIUM) {
    return false;
  }

  return theZombie.mApp->mGameMode != GameMode::GAMEMODE_CHALLENGE_INVISIGHOUL || theZombie.mFromWave == Zombie::ZOMBIE_WAVE_UI;
}

bool ZombieRenderer::SetupDrawZombieWon(Zombie &theZombie, Graphics *theGraphics) {
  if (theZombie.mFromWave != Zombie::ZOMBIE_WAVE_WINNER) {
    return true;
  }

  if (!theZombie.mBoard->mCutScene->ShowZombieWalking()) {
    return false;
  }

  switch (theZombie.mBoard->mScenery.mBackground) {
  case BackgroundType::BACKGROUND_1_DAY:
  case BackgroundType::BACKGROUND_2_NIGHT:
    theGraphics->ClipRect(-123 - theZombie.mX, -theZombie.mY, BOARD_WIDTH, BOARD_HEIGHT);
    break;
  case BackgroundType::BACKGROUND_3_POOL:
  case BackgroundType::BACKGROUND_4_FOG:
    theGraphics->ClipRect(-172 - theZombie.mX, -theZombie.mY, BOARD_WIDTH, BOARD_HEIGHT);
    break;
  case BackgroundType::BACKGROUND_5_ROOF:
  case BackgroundType::BACKGROUND_6_BOSS:
    theGraphics->ClipRect(-220 - theZombie.mX, -theZombie.mY, BOARD_WIDTH, 187);
    break;
  default:
    break;
  }

  return true;
}

void ZombieRenderer::DrawShadow(Zombie &theZombie, Graphics *theGraphics) {
  ZombieDrawPosition aDrawPos;
  GetDrawPos(theZombie, aDrawPos);
  if (theZombie.mApp->mGameScene == GameScenes::SCENE_ZOMBIES_WON && !SetupDrawZombieWon(theZombie, theGraphics)) {
    return;
  }

  ZombieShadow const aShadow = theZombie.GetShadow();
  float aShadowOffsetX = aDrawPos.mImageOffsetX;
  float aShadowOffsetY = aDrawPos.mImageOffsetY + aDrawPos.mBodyY;
  float const aScale = theZombie.GetShadowScale(aShadow);
  aShadowOffsetX += theZombie.mScaleZombie * 20.0f - 20.0f;
  aShadowOffsetX += theZombie.IsWalkingBackwards() ? aShadow.mBackwardsOffsetX : aShadow.mOffsetX;
  aShadowOffsetY += aShadow.mOffsetY;

  if (theZombie.IsAboveGround()) {
    aShadowOffsetY += theZombie.mAltitude;
    if (theZombie.mOnHighGround) {
      aShadowOffsetY -= HIGH_GROUND_HEIGHT;
    }
  }

  if (theZombie.mInPool) {
    TodDrawImageCenterScaledF(theGraphics, IMAGE_WHITEWATER_SHADOW, aShadowOffsetX, aShadowOffsetY + 67.0f, aScale, aScale);
  } else {
    bool const aIsNight = theZombie.IsOnBoard() && theZombie.mBoard->mScenery.StageIsNight();
    TodDrawImageCenterScaledF(theGraphics, aIsNight ? IMAGE_PLANTSHADOW2 : IMAGE_PLANTSHADOW, aShadowOffsetX,
                              aShadowOffsetY + 92.0f, aScale, aScale);
  }

  theGraphics->ClearClipRect();
}

void ZombieRenderer::Sync(SaveContext &theContext) {
  SYNC(mZombieFade);
  SYNC(mMoweredReanimID);
}
