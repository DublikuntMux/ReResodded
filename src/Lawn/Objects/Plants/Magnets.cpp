#include "Objects/Plants/Magnets.hpp"

#include <algorithm>
#include <cstdlib>

#include <glm/geometric.hpp>

#include "Common/ConstEnums.hpp"
#include "Common/GameConstants.hpp"
#include "Common/Resources.hpp"
#include "Gameplay/Board.hpp"
#include "LawnApp.hpp"
#include "Objects/Coin.hpp"
#include "Objects/CoinType.hpp"
#include "Objects/GridItem.hpp"
#include "Objects/Plant.hpp"
#include "Objects/PlantDefinition.hpp"
#include "Objects/PlantType.hpp"
#include "Objects/Zombies/AllZombies.hpp"
#include "Save/PlayerInfo.hpp"
#include "Save/SaveContext.hpp"
#include "SexyAppFramework/Common.hpp"
#include "SexyAppFramework/Rect.hpp"
#include "TodLib/Reanimator.hpp"
#include "TodLib/TodCommon.hpp"
#include "TodLib/TodDebug.hpp"
#include "TodLib/TodFoley.hpp"

using namespace Sexy;

void MagnetItem::Sync(SaveContext &theContext) {
  SYNC(mPosX);
  SYNC(mPosY);
  SYNC(mDestOffsetX);
  SYNC(mDestOffsetY);
  SYNC(mItemType);
}

namespace Plants {
void Magnet::DrawMagnetItems(Graphics *theGraphics) {
  float const aOffsetX = 0.0f;
  float const aOffsetY = PlantDrawHeightOffset(mBoard, this, GetType(), mPlantCol, mRow);

  for (int i = 0; i < MAX_MAGNET_ITEMS; i++) {
    MagnetItem const *aMagnetItem = &mMagnetItems[i];
    if (aMagnetItem->mItemType != MagnetItemType::MAGNET_ITEM_NONE) {
      int const aCelRow = 0;
      int aCelCol = 0;
      Image *aImage = nullptr;
      float aScale = 0.8f;

      if (aMagnetItem->mItemType == MagnetItemType::MAGNET_ITEM_PAIL_1) {
        aImage = IMAGE_REANIM_ZOMBIE_BUCKET1;
      } else if (aMagnetItem->mItemType == MagnetItemType::MAGNET_ITEM_PAIL_2) {
        aImage = IMAGE_REANIM_ZOMBIE_BUCKET2;
      } else if (aMagnetItem->mItemType == MagnetItemType::MAGNET_ITEM_PAIL_3) {
        aImage = IMAGE_REANIM_ZOMBIE_BUCKET3;
      } else if (aMagnetItem->mItemType == MagnetItemType::MAGNET_ITEM_FOOTBALL_HELMET_1) {
        aImage = IMAGE_REANIM_ZOMBIE_FOOTBALL_HELMET;
      } else if (aMagnetItem->mItemType == MagnetItemType::MAGNET_ITEM_FOOTBALL_HELMET_2) {
        aImage = IMAGE_REANIM_ZOMBIE_FOOTBALL_HELMET2;
      } else if (aMagnetItem->mItemType == MagnetItemType::MAGNET_ITEM_FOOTBALL_HELMET_3) {
        aImage = IMAGE_REANIM_ZOMBIE_FOOTBALL_HELMET3;
      } else if (aMagnetItem->mItemType == MagnetItemType::MAGNET_ITEM_DOOR_1) {
        aImage = IMAGE_REANIM_ZOMBIE_SCREENDOOR1;
      } else if (aMagnetItem->mItemType == MagnetItemType::MAGNET_ITEM_DOOR_2) {
        aImage = IMAGE_REANIM_ZOMBIE_SCREENDOOR2;
      } else if (aMagnetItem->mItemType == MagnetItemType::MAGNET_ITEM_DOOR_3) {
        aImage = IMAGE_REANIM_ZOMBIE_SCREENDOOR3;
      } else if (aMagnetItem->mItemType >= MagnetItemType::MAGNET_ITEM_POGO_1 &&
                 aMagnetItem->mItemType <= MagnetItemType::MAGNET_ITEM_POGO_3) {
        aCelCol = static_cast<int>(aMagnetItem->mItemType) - static_cast<int>(MagnetItemType::MAGNET_ITEM_POGO_1);
        aImage = IMAGE_ZOMBIEPOGO;
      } else if (aMagnetItem->mItemType == MagnetItemType::MAGNET_ITEM_LADDER_1) {
        aImage = IMAGE_REANIM_ZOMBIE_LADDER_1;
      } else if (aMagnetItem->mItemType == MagnetItemType::MAGNET_ITEM_LADDER_2) {
        aImage = IMAGE_REANIM_ZOMBIE_LADDER_1_DAMAGE1;
      } else if (aMagnetItem->mItemType == MagnetItemType::MAGNET_ITEM_LADDER_3) {
        aImage = IMAGE_REANIM_ZOMBIE_LADDER_1_DAMAGE2;
      } else if (aMagnetItem->mItemType == MagnetItemType::MAGNET_ITEM_LADDER_PLACED) {
        aImage = IMAGE_REANIM_ZOMBIE_LADDER_5;
      } else if (aMagnetItem->mItemType == MagnetItemType::MAGNET_ITEM_JACK_IN_THE_BOX) {
        aImage = IMAGE_REANIM_ZOMBIE_JACKBOX_BOX;
      } else if (aMagnetItem->mItemType == MagnetItemType::MAGNET_ITEM_PICK_AXE) {
        aImage = IMAGE_REANIM_ZOMBIE_DIGGER_PICKAXE;
      } else if (aMagnetItem->mItemType == MagnetItemType::MAGNET_ITEM_SILVER_COIN) {
        aScale = 1.0f;
        aImage = IMAGE_REANIM_COIN_SILVER_DOLLAR;
      } else if (aMagnetItem->mItemType == MagnetItemType::MAGNET_ITEM_GOLD_COIN) {
        aScale = 1.0f;
        aImage = IMAGE_REANIM_COIN_GOLD_DOLLAR;
      } else if (aMagnetItem->mItemType == MagnetItemType::MAGNET_ITEM_DIAMOND) {
        aScale = 1.0f;
        aImage = IMAGE_REANIM_DIAMOND;
      } else {
        TOD_ASSERT(false);
      }
      if (aImage == nullptr) {
        continue;
      }

      if (aScale == 1.0f) {
        theGraphics->DrawImageCel(aImage, static_cast<int>(aMagnetItem->mPosX - mX + aOffsetX), static_cast<int>(aMagnetItem->mPosY - mY + aOffsetY), aCelCol,
                                  aCelRow);
      } else {
        TodDrawImageCelScaledF(theGraphics, aImage, aMagnetItem->mPosX - mX + aOffsetX,
                               aMagnetItem->mPosY - mY + aOffsetY, aCelCol, aCelRow, aScale, aScale);
      }
    }
  }
}

void Magnet::OffsetFirstItem(int theDeltaX, int theDeltaY) {
  mMagnetItems[0].mPosX += theDeltaX;
  mMagnetItems[0].mPosY += theDeltaY;
}

void Magnet::Sync(SaveContext &theContext) {
  Plant::Sync(theContext);
  SYNC(mMagnetItems);
}

constinit const PlantDefinition MagnetShroom::DEFINITION = {
    .mReanimationType = ReanimationType::REANIM_MAGNETSHROOM,
    .mPacketIndex = 35,
    .mSeedCost = 100,
    .mRefreshTime = 750,
    .mPlantName = "MAGNET_SHROOM",
    .mTraits = PlantTraits::NOCTURNAL,
    .mPotOffset = {.mScaleFix = -8.0f},
    .mPacketLayout = {0.5f, 5.0f, 12.0f},
};

namespace {
bool HasMagneticItem(const Zombie *theZombie) {
  if (theZombie->mZombiePhase == ZombiePhase::PHASE_DIGGER_TUNNELING ||
      theZombie->mZombiePhase == ZombiePhase::PHASE_DIGGER_STUNNED ||
      theZombie->mZombiePhase == ZombiePhase::PHASE_DIGGER_WALKING ||
      theZombie->Is<Zombies::Pogo>()) {
    return theZombie->mHasObject;
  }

  return theZombie->mArmor.mHelmType == HelmType::HELMTYPE_PAIL || theZombie->mArmor.mHelmType == HelmType::HELMTYPE_FOOTBALL ||
         theZombie->mArmor.mShieldType == ShieldType::SHIELDTYPE_DOOR ||
         theZombie->mArmor.mShieldType == ShieldType::SHIELDTYPE_LADDER ||
         theZombie->mZombiePhase == ZombiePhase::PHASE_JACK_IN_THE_BOX_RUNNING;
}
} // namespace

void MagnetShroom::AttractZombieItem(Zombie *theZombie) {
  mState = PlantState::STATE_MAGNETSHROOM_SUCKING;
  mStateCountdown = 1500;
  PlayBodyReanim("anim_shooting", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 20, 12.0f);
  mApp->PlayFoley(FoleyType::FOLEY_MAGNETSHROOM);

  MagnetItem *aMagnetItem = mMagnetItems.data();
  if (theZombie->mArmor.mShieldType == ShieldType::SHIELDTYPE_DOOR) {
    int const aDamageIndex = theZombie->mArmor.GetShieldDamageIndex();

    theZombie->mArmor.DetachShield(*theZombie);
    theZombie->mZombiePhase = ZombiePhase::PHASE_ZOMBIE_NORMAL;
    if (!theZombie->mIsEating) {
      TOD_ASSERT(theZombie->mZombieHeight == ZombieHeight::HEIGHT_ZOMBIE_NORMAL);
      theZombie->StartWalkAnim(0);
    }
    theZombie->GetTrackPosition("anim_screendoor", aMagnetItem->mPosX, aMagnetItem->mPosY);

    aMagnetItem->mPosX -= IMAGE_REANIM_ZOMBIE_SCREENDOOR1->GetWidth() / 2.0f;
    aMagnetItem->mPosY -= IMAGE_REANIM_ZOMBIE_SCREENDOOR1->GetHeight() / 2.0f;
    aMagnetItem->mDestOffsetX = RandRangeFloat(-10.0f, 10.0f) + 30.0f;
    aMagnetItem->mDestOffsetY = RandRangeFloat(-10.0f, 10.0f);
    aMagnetItem->mItemType = static_cast<MagnetItemType>(static_cast<int>(MagnetItemType::MAGNET_ITEM_DOOR_1) + aDamageIndex);
  } else if (theZombie->mArmor.mHelmType == HelmType::HELMTYPE_PAIL) {
    int const aDamageIndex = theZombie->mArmor.GetHelmDamageIndex();

    theZombie->mArmor.mHelmHealth = 0;
    theZombie->mArmor.mHelmType = HelmType::HELMTYPE_NONE;
    theZombie->GetTrackPosition("anim_bucket", aMagnetItem->mPosX, aMagnetItem->mPosY);
    theZombie->ReanimShowPrefix("anim_bucket", RENDER_GROUP_HIDDEN);
    theZombie->ReanimShowPrefix("anim_hair", RENDER_GROUP_NORMAL);

    aMagnetItem->mPosX -= IMAGE_REANIM_ZOMBIE_BUCKET1->GetWidth() / 2.0f;
    aMagnetItem->mPosY -= IMAGE_REANIM_ZOMBIE_BUCKET1->GetHeight() / 2.0f;
    aMagnetItem->mDestOffsetX = RandRangeFloat(-10.0f, 10.0f) + 25.0f;
    aMagnetItem->mDestOffsetY = RandRangeFloat(-10.0f, 10.0f) + 20.0f;
    aMagnetItem->mItemType = static_cast<MagnetItemType>(static_cast<int>(MagnetItemType::MAGNET_ITEM_PAIL_1) + aDamageIndex);
  } else if (theZombie->mArmor.mHelmType == HelmType::HELMTYPE_FOOTBALL) {
    int const aDamageIndex = theZombie->mArmor.GetHelmDamageIndex();

    theZombie->mArmor.mHelmHealth = 0;
    theZombie->mArmor.mHelmType = HelmType::HELMTYPE_NONE;
    theZombie->GetTrackPosition("zombie_football_helmet", aMagnetItem->mPosX, aMagnetItem->mPosY);
    theZombie->ReanimShowPrefix("zombie_football_helmet", RENDER_GROUP_HIDDEN);
    theZombie->ReanimShowPrefix("anim_hair", RENDER_GROUP_NORMAL);

    aMagnetItem->mPosX += 37.0f;
    aMagnetItem->mPosY -= 60.0f;
    aMagnetItem->mDestOffsetX = RandRangeFloat(-10.0f, 10.0f) + 20.0f;
    aMagnetItem->mDestOffsetY = RandRangeFloat(-10.0f, 10.0f) + 20.0f;
    aMagnetItem->mItemType = static_cast<MagnetItemType>(static_cast<int>(MagnetItemType::MAGNET_ITEM_FOOTBALL_HELMET_1) + aDamageIndex);
  } else if (theZombie->mArmor.mShieldType == ShieldType::SHIELDTYPE_LADDER) {
    int const aDamageIndex = theZombie->mArmor.GetShieldDamageIndex();

    theZombie->mArmor.DetachShield(*theZombie);

    aMagnetItem->mPosX = theZombie->mPosX + 31.0f;
    aMagnetItem->mPosY = theZombie->mPosY + 20.0f;
    aMagnetItem->mPosX -= IMAGE_REANIM_ZOMBIE_LADDER_5->GetWidth() / 2.0f;
    aMagnetItem->mPosY -= IMAGE_REANIM_ZOMBIE_LADDER_5->GetHeight() / 2.0f;
    aMagnetItem->mDestOffsetX = RandRangeFloat(-10.0f, 10.0f) + 30.0f;
    aMagnetItem->mDestOffsetY = RandRangeFloat(-10.0f, 10.0f);
    aMagnetItem->mItemType = static_cast<MagnetItemType>(static_cast<int>(MagnetItemType::MAGNET_ITEM_LADDER_1) + aDamageIndex);
  } else if (auto *aPogo = theZombie->As<Zombies::Pogo>()) {
    aPogo->Break(GetBit(DamageFlags::DAMAGE_DOESNT_LEAVE_BODY));
    theZombie->GetTrackPosition("Zombie_pogo_stick", aMagnetItem->mPosX, aMagnetItem->mPosY);

    aMagnetItem->mPosX += 40.0f - IMAGE_REANIM_ZOMBIE_LADDER_5->GetWidth() / 2.0f;
    aMagnetItem->mPosY += 84.0f - IMAGE_REANIM_ZOMBIE_LADDER_5->GetHeight() / 2.0f;
    aMagnetItem->mDestOffsetX = RandRangeFloat(-10.0f, 10.0f) + 30.0f;
    aMagnetItem->mDestOffsetY = RandRangeFloat(-10.0f, 10.0f);
    aMagnetItem->mItemType =
        theZombie->mHasArm ? MagnetItemType::MAGNET_ITEM_POGO_1 : MagnetItemType::MAGNET_ITEM_POGO_3;
  } else if (theZombie->mZombiePhase == ZombiePhase::PHASE_JACK_IN_THE_BOX_RUNNING) {
    theZombie->StopZombieSound();
    theZombie->PickRandomSpeed();
    theZombie->mZombiePhase = ZombiePhase::PHASE_ZOMBIE_NORMAL;
    theZombie->ReanimShowPrefix("Zombie_jackbox_box", RENDER_GROUP_HIDDEN);
    theZombie->ReanimShowPrefix("Zombie_jackbox_handle", RENDER_GROUP_HIDDEN);
    theZombie->GetTrackPosition("Zombie_jackbox_box", aMagnetItem->mPosX, aMagnetItem->mPosY);

    aMagnetItem->mPosX -= IMAGE_REANIM_ZOMBIE_JACKBOX_BOX->GetWidth() / 2.0f;
    aMagnetItem->mPosY -= IMAGE_REANIM_ZOMBIE_JACKBOX_BOX->GetHeight() / 2.0f;
    aMagnetItem->mDestOffsetX = RandRangeFloat(-10.0f, 10.0f) + 20.0f;
    aMagnetItem->mDestOffsetY = RandRangeFloat(-10.0f, 10.0f) + 15.0f;
    aMagnetItem->mItemType = MagnetItemType::MAGNET_ITEM_JACK_IN_THE_BOX;
  } else if (auto *aDigger = theZombie->As<Zombies::Digger>()) {
    aDigger->LoseAxe();
    theZombie->GetTrackPosition("Zombie_digger_pickaxe", aMagnetItem->mPosX, aMagnetItem->mPosY);

    aMagnetItem->mPosX -= IMAGE_REANIM_ZOMBIE_DIGGER_PICKAXE->GetWidth() / 2.0f;
    aMagnetItem->mPosY -= IMAGE_REANIM_ZOMBIE_DIGGER_PICKAXE->GetHeight() / 2.0f;
    aMagnetItem->mDestOffsetX = RandRangeFloat(-10.0f, 10.0f) + 45.0f;
    aMagnetItem->mDestOffsetY = RandRangeFloat(-10.0f, 10.0f) + 15.0f;
    aMagnetItem->mItemType = MagnetItemType::MAGNET_ITEM_PICK_AXE;
  }
}

void MagnetShroom::UpdateBehavior() {
  PullMagnetItems();

  if (mState == PlantState::STATE_MAGNETSHROOM_CHARGING) {
    if (mStateCountdown == 0) {
      FinishCharging();
    }
  } else if (mState == PlantState::STATE_MAGNETSHROOM_SUCKING) {
    Reanimation *aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID);
    if (aBodyReanim && aBodyReanim->mLoopCount > 0) {
      PlayBodyReanim("anim_nonactive_idle2", ReanimLoopType::REANIM_LOOP, 20, 2.0f);
      if (mApp->IsIZombieLevel()) {
        aBodyReanim->mAnimRate = 0.0f;
      }

      mState = PlantState::STATE_MAGNETSHROOM_CHARGING;
    }
  } else if (Zombie *aZombie = FindZombie()) {
    AttractZombieItem(aZombie);
  } else if (GridItem *aLadder = FindLadder()) {
    AttractLadder(aLadder);
  }
}

void MagnetShroom::PullMagnetItems() {
  for (MagnetItem &aMagnetItem : mMagnetItems) {
    if (aMagnetItem.mItemType == MagnetItemType::MAGNET_ITEM_NONE) {
      continue;
    }

    glm::vec2 const aVectorToPlant(mX + aMagnetItem.mDestOffsetX - aMagnetItem.mPosX,
                                   mY + aMagnetItem.mDestOffsetY - aMagnetItem.mPosY);
    if (glm::length(aVectorToPlant) > 20.0f) {
      aMagnetItem.mPosX += aVectorToPlant.x * 0.05f;
      aMagnetItem.mPosY += aVectorToPlant.y * 0.05f;
    }
  }
}

void MagnetShroom::FinishCharging() {
  mState = PlantState::STATE_READY;

  float const aAnimRate = RandRangeFloat(10.0f, 15.0f);
  PlayBodyReanim("anim_idle", ReanimLoopType::REANIM_LOOP, 30, aAnimRate);
  if (mApp->IsIZombieLevel()) {
    Reanimation *aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID);
    if (aBodyReanim) {
      aBodyReanim->mAnimRate = 0.0f;
    }
  }

  mMagnetItems[0].mItemType = MagnetItemType::MAGNET_ITEM_NONE;
}

Zombie *MagnetShroom::FindZombie() {
  float aClosestDistance = 0.0f;
  Zombie *aClosestZombie = nullptr;
  float aClosestNonBucketDistance = 0.0f;
  Zombie *aClosestNonBucketZombie = nullptr;
  bool aScreenDoorInRange = false;

  for (Zombie *aZombie : mBoard->Zombies()) {
    int const aDiffY = aZombie->mRow - mRow;
    Rect const aZombieRect = aZombie->GetZombieRect();

    if (aZombie->mStatus.mMindControlled) {
      continue;
    }

    if (!aZombie->mHasHead) {
      continue;
    }

    if (aZombie->mZombieHeight != ZombieHeight::HEIGHT_ZOMBIE_NORMAL ||
        aZombie->mZombiePhase == ZombiePhase::PHASE_RISING_FROM_GRAVE) {
      continue;
    }

    if (aZombie->IsDeadOrDying()) {
      continue;
    }

    if (aZombieRect.mX > BOARD_WIDTH || aDiffY > 2 || aDiffY < -2) {
      continue;
    }

    if (!HasMagneticItem(aZombie)) {
      continue;
    }

    int const aRadius = aZombie->mIsEating ? 320 : 270;
    if (!GetCircleRectOverlap(mX, mY + 20, aRadius, aZombieRect)) {
      continue;
    }

    float aDistance = Distance2D(mX, mY, aZombieRect.mX, aZombieRect.mY);
    aDistance += abs(aDiffY) * 80.0f;
    if (aClosestZombie == nullptr || aDistance < aClosestDistance) {
      aClosestZombie = aZombie;
      aClosestDistance = aDistance;
    }
    bool const aHasScreenDoor = aZombie->mArmor.mShieldType == ShieldType::SHIELDTYPE_DOOR;
    aScreenDoorInRange |= aHasScreenDoor;
    if ((aHasScreenDoor || aZombie->mArmor.mHelmType != HelmType::HELMTYPE_PAIL) &&
        (aClosestNonBucketZombie == nullptr || aDistance < aClosestNonBucketDistance)) {
      aClosestNonBucketZombie = aZombie;
      aClosestNonBucketDistance = aDistance;
    }
  }

  return aScreenDoorInRange ? aClosestNonBucketZombie : aClosestZombie;
}

GridItem *MagnetShroom::FindLadder() {
  float aClosestDistance = 0.0f;
  GridItem *aClosestLadder = nullptr;

  for (GridItem *aGridItem : mBoard->GridItems()) {
    if (aGridItem->mGridItemType != GridItemType::GRIDITEM_LADDER) {
      continue;
    }

    int const aDiffX = abs(aGridItem->mGridX - mPlantCol);
    int const aDiffY = abs(aGridItem->mGridY - mRow);
    int const aSquareDistance = std::max(aDiffX, aDiffY);
    if (aSquareDistance > 2) {
      continue;
    }

    float const aDistance = aSquareDistance + aDiffY * 0.05f;
    if (aClosestLadder == nullptr || aDistance < aClosestDistance) {
      aClosestLadder = aGridItem;
      aClosestDistance = aDistance;
    }
  }

  return aClosestLadder;
}

void MagnetShroom::AttractLadder(GridItem *theLadder) {
  mState = PlantState::STATE_MAGNETSHROOM_SUCKING;
  mStateCountdown = 1500;
  PlayBodyReanim("anim_shooting", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 20, 12.0f);
  mApp->PlayFoley(FoleyType::FOLEY_MAGNETSHROOM);

  theLadder->GridItemDie();

  MagnetItem *aMagnetItem = mMagnetItems.data();
  aMagnetItem->mPosX = mBoard->mGrid.GridToPixelX(theLadder->mGridX, theLadder->mGridY) + 40;
  aMagnetItem->mPosY = mBoard->mGrid.GridToPixelY(theLadder->mGridX, theLadder->mGridY);
  aMagnetItem->mDestOffsetX = RandRangeFloat(-10.0f, 10.0f) + 10.0f;
  aMagnetItem->mDestOffsetY = RandRangeFloat(-10.0f, 10.0f);
  aMagnetItem->mItemType = MagnetItemType::MAGNET_ITEM_LADDER_PLACED;
}

constinit const PlantDefinition GoldMagnet::DEFINITION = {
    .mReanimationType = ReanimationType::REANIM_GOLD_MAGNET,
    .mPacketIndex = 27,
    .mSeedCost = 50,
    .mRefreshTime = 5000,
    .mPlantName = "GOLD_MAGNET",
    .mTraits = PlantTraits::UPGRADE | PlantTraits::COLLECTS_MULTIPLE_MAGNET_ITEMS,
    .mUpgrade = PlantUpgrade{
        .mBase = SeedType::Of<MagnetShroom>(),
        .mWarning = "[REQUIRES_MAGNETSHROOM]",
        .mNeedsAdvice = AdviceType::ADVICE_PLANT_NEEDS_MAGNETSHROOM,
        .mNeedsText = "[ADVICE_PLANT_NEEDS_MAGNETSHROOM]",
        .mOnlyOnAdvice = AdviceType::ADVICE_PLANT_ONLY_ON_MAGNETSHROOM,
        .mOnlyOnText = "[ADVICE_ONLY_ON_MAGNETSHROOM]",
    },
};

MagnetItem *GoldMagnet::GetFreeMagnetItem() {
  const auto anItem = std::ranges::find(mMagnetItems, MagnetItemType::MAGNET_ITEM_NONE, &MagnetItem::mItemType);
  return anItem != mMagnetItems.end() ? &*anItem : nullptr;
}

Coin *GoldMagnet::FindTarget() {
  Coin *aClosestCoin = nullptr;
  float aClosestDistance = 0.0f;

  for (Coin *aCoin : mBoard->Coins()) {
    if (aCoin->IsMoney() && aCoin->mCoinMotion != CoinMotion::COIN_MOTION_FROM_PRESENT &&
        !aCoin->mIsBeingCollected && aCoin->mCoinAge >= 50) {
      float const aDistance = Distance2D(mX + mWidth / 2, mY + mHeight / 2, aCoin->mPosX + aCoin->mWidth / 2,
                                         aCoin->mPosY + aCoin->mHeight / 2);
      if (aClosestCoin == nullptr || aDistance < aClosestDistance) {
        aClosestCoin = aCoin;
        aClosestDistance = aDistance;
      }
    }
  }

  return aClosestCoin;
}

void GoldMagnet::FindTargets() {
  if (GetFreeMagnetItem() == nullptr) {
    TOD_ASSERT(false);
    return;
  }

  for (;;) {
    MagnetItem *aMagnetItem = GetFreeMagnetItem();
    if (aMagnetItem == nullptr) {
      break;
    }

    Coin *aCoin = FindTarget();
    if (aCoin == nullptr) {
      break;
    }

    aMagnetItem->mPosX = aCoin->mPosX + 15.0f;
    aMagnetItem->mPosY = aCoin->mPosY + 15.0f;
    aMagnetItem->mDestOffsetX = RandRangeFloat(20.0f, 40.0f);
    aMagnetItem->mDestOffsetY = RandRangeFloat(-20.0f, 0.0f) + 20.0f;

    const CoinType aType = aCoin->GetType();
    if (aType == CoinType::Of<Coins::Silver>()) {
      aMagnetItem->mItemType = MagnetItemType::MAGNET_ITEM_SILVER_COIN;
    } else if (aType == CoinType::Of<Coins::Gold>()) {
      aMagnetItem->mItemType = MagnetItemType::MAGNET_ITEM_GOLD_COIN;
    } else if (aType == CoinType::Of<Coins::Diamond>()) {
      aMagnetItem->mItemType = MagnetItemType::MAGNET_ITEM_DIAMOND;
    } else {
      TOD_ASSERT(false);
      return;
    }

    aCoin->Die();
  }
}

bool GoldMagnet::IsAGoldMagnetAboutToSuck() {
  return std::ranges::any_of(mBoard->Plants(), [this](Plant *thePlant) {
    if (thePlant->NotOnGround() || !thePlant->HasTrait(PlantTraits::COLLECTS_MULTIPLE_MAGNET_ITEMS) ||
        thePlant->mState != PlantState::STATE_MAGNETSHROOM_SUCKING) {
      return false;
    }
    const auto *aBodyReanim = mApp->ReanimationGet(thePlant->mBodyReanimID);
    return aBodyReanim->mAnimTime < 0.5f;
  });
}

void GoldMagnet::UpdateBehavior() {
  Reanimation const *aBodyReanim = mApp->ReanimationGet(mBodyReanimID);

  bool aIsSuckingCoin = false;
  for (int i = 0; i < MAX_MAGNET_ITEMS; i++) {
    MagnetItem *aMagnetItem = &mMagnetItems[i];
    if (aMagnetItem->mItemType != MagnetItemType::MAGNET_ITEM_NONE) {
      glm::vec2 const aVectorToPlant(mX + aMagnetItem->mDestOffsetX - aMagnetItem->mPosX,
                                     mY + aMagnetItem->mDestOffsetY - aMagnetItem->mPosY);
      float const aDistance = glm::length(aVectorToPlant);
      if (aDistance < 20.0f) {
        CoinType aCoinType;
        switch (aMagnetItem->mItemType) {
        case MagnetItemType::MAGNET_ITEM_SILVER_COIN:
          aCoinType = CoinType::Of<Coins::Silver>();
          break;
        case MagnetItemType::MAGNET_ITEM_GOLD_COIN:
          aCoinType = CoinType::Of<Coins::Gold>();
          break;
        case MagnetItemType::MAGNET_ITEM_DIAMOND:
          aCoinType = CoinType::Of<Coins::Diamond>();
          break;
        default:
          TOD_ASSERT(false);
          return;
        }

        int const aValue = Coin::GetCoinValue(aCoinType);
        mApp->mPlayerInfo->AddCoins(aValue);
        mBoard->mStats.mCoinsCollected += aValue;
        mApp->PlayFoley(FoleyType::FOLEY_COIN);

        aMagnetItem->mItemType = MagnetItemType::MAGNET_ITEM_NONE;
      } else {
        float const aSpeed = TodAnimateCurveFloatTime(30.0f, 0.0f, aDistance, 0.02f, 0.05f, TodCurves::CURVE_LINEAR);
        aMagnetItem->mPosX += aVectorToPlant.x * aSpeed;
        aMagnetItem->mPosY += aVectorToPlant.y * aSpeed;

        aIsSuckingCoin = true;
      }
    }
  }

  if (mState == PlantState::STATE_MAGNETSHROOM_CHARGING) {
    if (mStateCountdown == 0) {
      mState = PlantState::STATE_READY;
    }
  } else if (mState == PlantState::STATE_MAGNETSHROOM_SUCKING) {
    if (aBodyReanim->ShouldTriggerTimedEvent(0.4f)) {
      mApp->PlayFoley(FoleyType::FOLEY_MAGNETSHROOM);
      FindTargets();
    }

    if (aBodyReanim->mLoopCount > 0 && !aIsSuckingCoin) {
      PlayIdleAnim(14.0f);
      mState = PlantState::STATE_MAGNETSHROOM_CHARGING;
      mStateCountdown = RandRangeInt(200, 300);
    }
  } else if (!IsAGoldMagnetAboutToSuck() && Sexy::Rand(50) == 0 && FindTarget()) {
    mBoard->mBank.ShowCoinBank();
    mState = PlantState::STATE_MAGNETSHROOM_SUCKING;
    PlayBodyReanim("anim_attract", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 20, 12.0f);
  }
}

void Magnet::Setup(Reanimation *theBodyReanim) {
  theBodyReanim->SetTruncateDisappearingFrames();
}

// While an item is still on its way.
bool MagnetShroom::DrawsItemsOnTop() const {
  return std::ranges::any_of(mMagnetItems, [this](const MagnetItem &theItem) {
    const glm::vec2 aVectorToPlant(mX + theItem.mDestOffsetX - theItem.mPosX, mY + theItem.mDestOffsetY - theItem.mPosY);
    return theItem.mItemType != MagnetItemType::MAGNET_ITEM_NONE && glm::length(aVectorToPlant) > 20.0f;
  });
}

void MagnetShroom::DrawOverlay(Graphics *g) {
  if (!DrawsItemsOnTop()) {
    DrawMagnetItems(g);
  }
}

bool GoldMagnet::DrawsItemsOnTop() const {
  return std::ranges::any_of(mMagnetItems, [](const MagnetItem &theItem) { return theItem.mItemType != MagnetItemType::MAGNET_ITEM_NONE; });
}
} // namespace Plants
