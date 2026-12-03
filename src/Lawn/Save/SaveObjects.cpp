// What each game object stores in a saved game. Anything not listed keeps the value its constructor gave it.
#include "Gameplay/Board.hpp"
#include "Gameplay/Challenge.hpp"
#include "Gameplay/CursorObject.hpp"
#include "Gameplay/MessageWidget.hpp"
#include "Gameplay/Minigames/Beghouled.hpp"
#include "Gameplay/Minigames/ConveyorBelt.hpp"
#include "Gameplay/Minigames/ScaryPotter.hpp"
#include "Gameplay/Minigames/SlotMachine.hpp"
#include "Gameplay/Minigames/TreeOfWisdom.hpp"
#include "Gameplay/Minigames/WallnutBowling.hpp"
#include "Gameplay/Minigames/Weather.hpp"
#include "LawnApp.hpp"
#include "Objects/Coin.hpp"
#include "Objects/GameObject.hpp"
#include "Objects/GridItem.hpp"
#include "Objects/LawnMower.hpp"
#include "Objects/Plant.hpp"
#include "Objects/Projectile.hpp"
#include "Objects/SeedPacket.hpp"
#include "Objects/Zombie.hpp"
#include "Save/PlayerInfo.hpp"
#include "Save/SaveContext.hpp"
#include "System/Music.hpp"
#include "TodLib/EffectSystem.hpp"
#include "TodLib/TodCommon.hpp"

using namespace Sexy;

void TodSmoothArray::Sync(SaveContext &theContext) {
  SYNC(mItem);
  SYNC(mWeight);
  SYNC(mLastPicked);
  SYNC(mSecondLastPicked);
}

void GameObject::SyncBase(SaveContext &theContext) {
  SYNC(mX);
  SYNC(mY);
  SYNC(mWidth);
  SYNC(mHeight);
  SYNC(mVisible);
  SYNC(mRow);
  SYNC(mRenderOrder);
}

void Zombie::Sync(SaveContext &theContext) {
  GameObject::SyncBase(theContext);
  SYNC(mZombiePhase);
  SYNC(mPosX);
  SYNC(mPosY);
  SYNC(mVelX);
  SYNC(mAnimCounter);
  SYNC(mGroanCounter);
  SYNC(mAnimTicksPerFrame);
  SYNC(mAnimFrames);
  SYNC(mFrame);
  SYNC(mPrevFrame);
  SYNC(mVariant);
  SYNC(mIsEating);
  SYNC(mJustGotShotCounter);
  SYNC(mArmor);
  SYNC(mZombieAge);
  SYNC(mZombieHeight);
  SYNC(mPhaseCounter);
  SYNC(mFromWave);
  SYNC(mDroppedLoot);
  SYNC(mRenderer);
  SYNC(mUseLadderCol);
  SYNC(mAltitude);
  SYNC(mZombieRect);
  SYNC(mZombieAttackRect);
  SYNC(mStatus);
  SYNC(mBlowingAway);
  SYNC(mHasHead);
  SYNC(mHasArm);
  SYNC(mHasObject);
  SYNC(mInPool);
  SYNC(mOnHighGround);
  SYNC(mYuckyFace);
  SYNC(mYuckyFaceCounter);
  SYNC(mBodyHealth);
  SYNC(mBodyMaxHealth);
  SYNC(mDead);
  SYNC(mRelatedZombieID);
  SYNC(mPlayingSong);
  SYNC(mParticleOffsetX);
  SYNC(mParticleOffsetY);
  SYNC(mAttachmentID);
  SYNC(mSummonCounter);
  SYNC(mBodyReanimID);
  SYNC(mScaleZombie);
  SYNC(mVelZ);
  SYNC(mOriginalAnimRate);
  SYNC(mSpecialHeadReanimID);
  SYNC(mLastPortalX);
  SYNC(mCosmetics);
}

void Plant::Sync(SaveContext &theContext) {
  GameObject::SyncBase(theContext);
  SYNC(mPlantCol);
  SYNC(mAnimCounter);
  SYNC(mFrame);
  SYNC(mFrameLength);
  SYNC(mNumFrames);
  SYNC(mState);
  SYNC(mPlantHealth);
  SYNC(mPlantMaxHealth);
  SYNC(mDisappearCountdown);
  SYNC(mDoSpecialCountdown);
  SYNC(mStateCountdown);
  SYNC(mLaunchCounter);
  SYNC(mLaunchRate);
  SYNC(mPlantRect);
  SYNC(mPlantAttackRect);
  SYNC(mTargetX);
  SYNC(mTargetY);
  SYNC(mStartRow);
  SYNC(mParticleID);
  SYNC(mShootingCounter);
  SYNC(mBodyReanimID);
  SYNC(mHeadReanimID);
  SYNC(mHeadReanimID2);
  SYNC(mHeadReanimID3);
  SYNC(mBlinkReanimID);
  SYNC(mLightReanimID);
  SYNC(mSleepingReanimID);
  SYNC(mBlinkCountdown);
  SYNC(mRecentlyEatenCountdown);
  SYNC(mEatenFlashCountdown);
  SYNC(mBeghouledFlashCountdown);
  SYNC(mShakeOffsetX);
  SYNC(mShakeOffsetY);
  SYNC(mTargetZombieID);
  SYNC(mWakeUpCounter);
  SYNC(mOnBungeeState);
  SYNC(mImitaterType);
  SYNC(mPottedPlantIndex);
  SYNC(mAnimPing);
  SYNC(mDead);
  SYNC(mSquished);
  SYNC(mIsAsleep);
  SYNC(mIsOnBoard);
  SYNC(mHighlighted);
  SYNC(mBowlingHits);
}

void Projectile::Sync(SaveContext &theContext) {
  GameObject::SyncBase(theContext);
  SYNC(mFrame);
  SYNC(mNumFrames);
  SYNC(mAnimCounter);
  SYNC(mPosX);
  SYNC(mPosY);
  SYNC(mPosZ);
  SYNC(mVelX);
  SYNC(mVelY);
  SYNC(mVelZ);
  SYNC(mAccZ);
  SYNC(mShadowY);
  SYNC(mDead);
  SYNC(mAnimTicksPerFrame);
  SYNC(mMotionType);
  SYNC(mProjectileAge);
  SYNC(mClickBackoffCounter);
  SYNC(mRotation);
  SYNC(mRotationSpeed);
  SYNC(mOnHighGround);
  SYNC(mDamageRangeFlags);
  SYNC(mHitTorchwoodGridX);
  SYNC(mAttachmentID);
  SYNC(mTargetZombieID);
  SYNC(mLastPortalX);
}

void PottedPlant::Sync(SaveContext &theContext) {
  SYNC(mSeedType);
  SYNC(mWhichZenGarden);
  SYNC(mX);
  SYNC(mY);
  SYNC(mFacing);
  SYNC(mLastWateredTime);
  SYNC(mDrawVariation);
  SYNC(mPlantAge);
  SYNC(mTimesFed);
  SYNC(mFeedingsPerGrow);
  SYNC(mPlantNeed);
  SYNC(mLastNeedFulfilledTime);
  SYNC(mLastFertilizedTime);
  SYNC(mLastChocolateTime);
}

void Zombatar::Sync(SaveContext &theContext) {
  SYNC(mSkinColor);
  SYNC(mClothes);
  SYNC(mClothesColor);
  SYNC(mTidbits);
  SYNC(mTidbitsColor);
  SYNC(mAccessories);
  SYNC(mAccessoriesColor);
  SYNC(mFacialHair);
  SYNC(mFacialHairColor);
  SYNC(mHair);
  SYNC(mHairColor);
  SYNC(mEyewear);
  SYNC(mEyewearColor);
  SYNC(mHat);
  SYNC(mHatColor);
  SYNC(mBackdrop);
  SYNC(mBackdropColor);
}

void Coin::Sync(SaveContext &theContext) {
  GameObject::SyncBase(theContext);
  SYNC(mPosX);
  SYNC(mPosY);
  SYNC(mVelX);
  SYNC(mVelY);
  SYNC(mScale);
  SYNC(mDead);
  SYNC(mFadeCount);
  SYNC(mCollectX);
  SYNC(mCollectY);
  SYNC(mGroundY);
  SYNC(mCoinAge);
  SYNC(mIsBeingCollected);
  SYNC(mDisappearCounter);
  SYNC(mCoinMotion);
  SYNC(mAttachmentID);
  SYNC(mCollectionDistance);
  SYNC(mNeedsBouncyArrow);
  SYNC(mHasBouncyArrow);
  SYNC(mHitGround);
}

void LawnMower::Sync(SaveContext &theContext) {
  mApp = &theContext.GetApp();
  mBoard = mApp->mBoard;
  SYNC(mPosX);
  SYNC(mPosY);
  SYNC(mRenderOrder);
  SYNC(mRow);
  SYNC(mAnimTicksPerFrame);
  SYNC(mReanimID);
  SYNC(mChompCounter);
  SYNC(mRollingInCounter);
  SYNC(mSquishedCounter);
  SYNC(mMowerState);
  SYNC(mDead);
  SYNC(mVisible);
  SYNC(mMowerType);
  SYNC(mAltitude);
  SYNC(mMowerHeight);
  SYNC(mLastPortalX);
}

void MotionTrailFrame::Sync(SaveContext &theContext) {
  SYNC(mPosX);
  SYNC(mPosY);
  SYNC(mAnimTime);
}

void GridItem::Sync(SaveContext &theContext) {
  SYNC(mGridItemType);
  SYNC(mGridItemState);
  SYNC(mGridX);
  SYNC(mGridY);
  SYNC(mGridItemCounter);
  SYNC(mRenderOrder);
  SYNC(mDead);
  SYNC(mPosX);
  SYNC(mPosY);
  SYNC(mGoalX);
  SYNC(mGoalY);
  SYNC(mGridItemReanimID);
  SYNC(mGridItemParticleID);
  SYNC(mZombieType);
  SYNC(mSeedType);
  SYNC(mScaryPotType);
  SYNC(mHighlighted);
  SYNC(mTransparentCounter);
  SYNC(mSunCount);
  SYNC(mMotionTrailFrames);
  SYNC(mMotionTrailCount);
}

void SeedPacket::Sync(SaveContext &theContext) {
  GameObject::SyncBase(theContext);
  SYNC(mRefreshCounter);
  SYNC(mRefreshTime);
  SYNC(mIndex);
  SYNC(mOffsetX);
  SYNC(mPacketType);
  SYNC(mImitaterType);
  SYNC(mSlotMachineCountDown);
  SYNC(mSlotMachiningNextSeed);
  SYNC(mSlotMachiningPosition);
  SYNC(mActive);
  SYNC(mRefreshing);
  SYNC(mTimesUsed);
}

void SeedBank::Sync(SaveContext &theContext) {
  GameObject::SyncBase(theContext);
  SYNC(mNumPackets);
  SYNC(mCutSceneDarken);
  SYNC(mSeedPackets);
}

void Challenge::Sync(SaveContext &theContext) {
  SYNC(mChallengeState);
  SYNC(mChallengeStateCounter);
  SYNC(mChallengeScore);
  SYNC(mSurvivalStage);

  SYNC(mBeghouled);
  SYNC(mScaryPotter);
  SYNC(mTreeOfWisdom);
  SYNC(mSlotMachine);
  SYNC(mWeather);
  SYNC(mConveyorBelt);
  SYNC(mWallnutBowling);
}

void Beghouled::Sync(SaveContext &theContext) {
  SYNC(mMouseCapture);
  SYNC(mMouseDownX);
  SYNC(mMouseDownY);
  SYNC(mEated);
  SYNC(mPurcasedUpgrade);
  SYNC(mMatchesThisMove);
  SYNC(mSelectedGridX);
  SYNC(mSelectedGridY);
}

void ScaryPotter::Sync(SaveContext &theContext) {
  SYNC(mPots);
  SYNC(mMalletGridX);
  SYNC(mMalletGridY);
  SYNC(mMalletReanimID);
}

void TreeOfWisdom::Sync(SaveContext &theContext) {
  SYNC(mTalkIndex);
  SYNC(mTreeReanimID);
  SYNC(mReanimClouds);
  SYNC(mCloudsCounter);
}

void SlotMachine::Sync(SaveContext &theContext) {
  SYNC(mRollCount);
  SYNC(mHandleReanimID);
}

void Weather::Sync(SaveContext &theContext) {
  SYNC(mRainCounter);
}

void ConveyorBelt::Sync(SaveContext &theContext) {
  SYNC(mCounter);
  SYNC(mLastSeedType);
}

void WallnutBowling::Sync(SaveContext &theContext) {
  SYNC(mShowLine);
}

void Music::Sync(SaveContext &theContext) {
  SYNC(mCurMusicTune);
  SYNC(mCurMusicFileMain);
  SYNC(mCurMusicFileDrums);
  SYNC(mCurMusicFileHihats);
  SYNC(mBurstOverride);
  SYNC(mBaseBPM);
  SYNC(mBaseModSpeed);
  SYNC(mMusicBurstState);
  SYNC(mBurstStateCounter);
  SYNC(mMusicDrumsState);
  SYNC(mQueuedDrumTrackPackedOrder);
  SYNC(mDrumsStateCounter);
  SYNC(mPauseOffset);
  SYNC(mPauseOffsetDrums);
  SYNC(mPaused);
  SYNC(mMusicDisabled);
  SYNC(mFadeOutCounter);
  SYNC(mFadeOutDuration);
  SYNC(mQueuedDrumTrackPosition);
}

void MessageWidget::Sync(SaveContext &theContext) {
  SYNC(mLabel);
  SYNC(mDisplayTime);
  SYNC(mDuration);
  SYNC(mMessageStyle);
  SYNC(mTextReanimID);
  SYNC(mReanimType);
  SYNC(mSlideOffTime);
  SYNC(mLabelNext);
  SYNC(mMessageStyleNext);
}

void CursorObject::Sync(SaveContext &theContext) {
  SYNC(mSeedBankIndex);
  SYNC(mType);
  SYNC(mImitaterType);
  SYNC(mCursorType);
  SYNC(mCoinID);
  SYNC(mGlovePlantID);
  SYNC(mDuplicatorPlantID);
  SYNC(mCobCannonPlantID);
  SYNC(mHammerDownCounter);
  SYNC(mReanimCursorID);
}

void CursorPreview::Sync(SaveContext &theContext) {
  SYNC(mGridX);
  SYNC(mGridY);
}

void Board::Sync(SaveContext &theContext) {
  SYNC(mGrid);
  SYNC(mFog);
  SYNC(mWaves);
  SYNC(mCompletion);
  SYNC(mIce);
  SYNC(mBank);
  SYNC(mShakeCounter);
  SYNC(mShakeAmountX);
  SYNC(mShakeAmountY);
  SYNC(mScenery);
  SYNC(mLevel);
  SYNC(mTools);
  SYNC(mMainCounter);
  SYNC(mEffectCounter);
  SYNC(mDrawCount);
  SYNC(mTutorial);
  SYNC(mDebug);
  SYNC(mBoardRandSeed);
  SYNC(mFwooshID);
  SYNC(mFwooshCountDown);
  SYNC(mTimeStopCounter);
  SYNC(mStats);
  SYNC(mGameID);
  theContext.Sync("challenge", *mChallenge);
  theContext.Sync("music", *mApp->mMusic);
  theContext.Sync("seedBank", *mSeedBank);

  theContext.SyncPool("zombies", mZombies);
  theContext.SyncPool("plants", mPlants);
  theContext.SyncPool("projectiles", mProjectiles);
  theContext.SyncPool("coins", mCoins);
  theContext.SyncPool("lawnMowers", mLawnMowers);
  theContext.SyncPool("gridItems", mGridItems);
  theContext.Sync("effects", *mApp->mEffectSystem);

  if (theContext.IsReading()) {
    mGrid.InvalidatePlantGrid();
  }
}
