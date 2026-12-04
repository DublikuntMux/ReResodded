#include "Objects/ZombieZombatar.hpp"

#include <array>
#include <format>
#include <string>

#include "Common/ConstEnums.hpp"
#include "Common/Resources.hpp"
#include "LawnApp.hpp"
#include "Objects/Zombie.hpp"
#include "Objects/ZombieRenderer.hpp"
#include "Save/PlayerInfo.hpp"
#include "Save/SaveContext.hpp"
#include "TodLib/Attachment.hpp"
#include "TodLib/Reanimator.hpp"
#include "TodLib/TodCommon.hpp"
#include "Widget/ZombatarWidget.hpp"

using namespace Sexy;

namespace {
void HideZombatarCosmetics(Reanimation &theReanim) {
  constexpr std::array COSMETIC_PREFIXES{"hats_", "hair_", "facialHair_", "accessories_", "eyeWear_", "tidBits_"};
  for (const char *aPrefix : COSMETIC_PREFIXES) {
    theReanim.AssignRenderGroupToPrefix(aPrefix, RENDER_GROUP_HIDDEN);
  }
}
} // namespace

void ZombieZombatar::SetupZombatar(Zombie &theZombie) {
  Reanimation *aBodyReanim = theZombie.mApp->ReanimationGet(theZombie.mBodyReanimID);
  if (aBodyReanim == nullptr || mHasSetupZombatar) {
    return;
  }
  theZombie.ReanimShowPrefix("anim_head", RENDER_GROUP_HIDDEN);

  ReanimatorTrackInstance *aTrackInstance = aBodyReanim->GetTrackInstanceByName("anim_head1");
  aBodyReanim->AssignRenderGroupToPrefix("anim_hair", RENDER_GROUP_HIDDEN);
  aTrackInstance->mImageOverride = IMAGE_BLANK;
  aBodyReanim->AssignRenderGroupToPrefix("anim_head1", RENDER_GROUP_ZOMBATAR_COSMETICS);

  Reanimation *aHeadReanim = theZombie.mApp->AddReanimation(0.0f, 0.0f, 0, ReanimationType::REANIM_ZOMBATAR_HEAD);
  aHeadReanim->PlayReanim("anim_head1", ReanimLoopType::REANIM_LOOP, 0, 15.0f);

  AttachEffect *aAttachEffect = AttachReanim(aTrackInstance->mAttachmentID, aHeadReanim, 0.0f, 0.0f);
  aHeadReanim->mFrameBasePose = 0;
  aAttachEffect->mOffset = TodScaleRotateTransformMatrix(-20.0f, -0.0f, 0.2f, 1.0f, 1.0f);
  mBaseHeadReanimID = theZombie.mApp->ReanimationGetID(aHeadReanim);

  HideZombatarCosmetics(*aHeadReanim);
  aHeadReanim->AssignRenderGroupToPrefix("anim_hair", RENDER_GROUP_HIDDEN);
  aHeadReanim->AssignRenderGroupToPrefix("anim_head1", RENDER_GROUP_NORMAL);
  aHeadReanim->AssignRenderGroupToPrefix("anim_head2", RENDER_GROUP_NORMAL);

  for (ReanimationID *aReanimID : std::array{
           &mTidbitsReanimID,
           &mAccessoriesReanimID,
           &mFacialHairReanimID,
           &mHairReanimID,
           &mEyewearReanimID,
           &mHatReanimID,
       }) {
    Reanimation *aItemReanim = theZombie.mApp->AddReanimation(0.0f, 0.0f, 0, ReanimationType::REANIM_ZOMBATAR_HEAD);
    aItemReanim->PlayReanim("anim_head1", ReanimLoopType::REANIM_LOOP, 0, 15.0f);
    AttachEffect *aCosmeticsAttachment = AttachReanim(aTrackInstance->mAttachmentID, aItemReanim, 0.0f, 0.0f);
    aItemReanim->mFrameBasePose = 0;
    aCosmeticsAttachment->mOffset = TodScaleRotateTransformMatrix(-20.0f, -0.0f, 0.2f, 1.0f, 1.0f);
    *aReanimID = theZombie.mApp->ReanimationGetID(aItemReanim);
    HideZombatarCosmetics(*aItemReanim);
    aItemReanim->AssignRenderGroupToPrefix("anim_hair", RENDER_GROUP_HIDDEN);
    aItemReanim->AssignRenderGroupToPrefix("anim_head1", RENDER_GROUP_HIDDEN);
    aItemReanim->AssignRenderGroupToPrefix("anim_head2", RENDER_GROUP_HIDDEN);
  }

  mHasSetupZombatar = true;
  ResetZombatar(theZombie);
}

void ZombieZombatar::UpdateZombatar(Zombie &theZombie, Zombatar &theZombatar) {
  mZombatar = theZombatar;
  Reanimation *aTidbitsReanim = theZombie.mApp->ReanimationGet(mTidbitsReanimID);
  Reanimation *aAccessoriesReanim = theZombie.mApp->ReanimationGet(mAccessoriesReanimID);
  Reanimation *aFacialHairReanim = theZombie.mApp->ReanimationGet(mFacialHairReanimID);
  Reanimation *aHairReanim = theZombie.mApp->ReanimationGet(mHairReanimID);
  Reanimation *aEyewearReanim = theZombie.mApp->ReanimationGet(mEyewearReanimID);
  Reanimation *aHatReanim = theZombie.mApp->ReanimationGet(mHatReanimID);

  ResetZombatar(theZombie);
  if (theZombatar.mHat != -1) {
    std::string const aNum = std::format("{}", theZombatar.mHat);
    aHatReanim->AssignRenderGroupToPrefix(
        std::format("{}_{}", "hats", theZombatar.mHat < 10 ? "0" + aNum : aNum).c_str(),
        RENDER_GROUP_NORMAL);
  };
  if (theZombatar.mHair != -1) {
    std::string const aNum = std::format("{}", theZombatar.mHair);
    aHairReanim->AssignRenderGroupToPrefix(
        std::format("{}_{}", "hair", theZombatar.mHair < 10 ? "0" + aNum : aNum).c_str(),
        RENDER_GROUP_NORMAL);
  };
  if (theZombatar.mTidbits != -1) {
    std::string const aNum = std::format("{}", theZombatar.mTidbits);
    aTidbitsReanim->AssignRenderGroupToPrefix(
        std::format("{}_{}", "tidBits", theZombatar.mTidbits < 10 ? "0" + aNum : aNum).c_str(),
        RENDER_GROUP_NORMAL);
  };
  if (theZombatar.mEyewear != -1) {
    std::string const aNum = std::format("{}", theZombatar.mEyewear);
    aEyewearReanim->AssignRenderGroupToPrefix(
        std::format("{}_{}", "eyeWear", theZombatar.mEyewear < 10 ? "0" + aNum : aNum).c_str(),
        RENDER_GROUP_NORMAL);
  };
  if (theZombatar.mAccessories != -1) {
    int aCorrectAccessory = theZombatar.mAccessories;
    if (aCorrectAccessory == 5) {
      aCorrectAccessory = 14;
    } else if (aCorrectAccessory == 6) {
      aCorrectAccessory = 5;
    } else if (aCorrectAccessory == 7) {
      aCorrectAccessory = 6;
    } else if (aCorrectAccessory == 8) {
      aCorrectAccessory = 12;
    } else if (aCorrectAccessory == 9) {
      aCorrectAccessory = 7;
    } else if (aCorrectAccessory == 10) {
      aCorrectAccessory = 9;
    } else if (aCorrectAccessory == 11) {
      aCorrectAccessory = 10;
    } else if (aCorrectAccessory == 12) {
      aCorrectAccessory = 11;
    } else if (aCorrectAccessory == 14) {
      aCorrectAccessory = 8;
    }

    std::string const aNum = std::format("{}", aCorrectAccessory);
    aAccessoriesReanim->AssignRenderGroupToPrefix(
        std::format("{}_{}", "accessories", aCorrectAccessory < 10 ? "0" + aNum : aNum).c_str(),
        RENDER_GROUP_NORMAL);
  };
  if (theZombatar.mFacialHair != -1) {
    std::string const aNum = std::format("{}", theZombatar.mFacialHair);
    aFacialHairReanim->AssignRenderGroupToPrefix(
        std::format("{}_{}", "facialHair", theZombatar.mFacialHair < 10 ? "0" + aNum : aNum).c_str(),
        RENDER_GROUP_NORMAL);
  };
}

void ZombieZombatar::ResetZombatar(Zombie &theZombie) const {
  Reanimation *aBodyReanim = theZombie.mApp->ReanimationGet(theZombie.mBodyReanimID);
  if (aBodyReanim == nullptr) {
    return;
  }
  theZombie.ReanimShowPrefix("anim_head", RENDER_GROUP_HIDDEN);

  ReanimatorTrackInstance *aTrackInstance = aBodyReanim->GetTrackInstanceByName("anim_head1");
  aBodyReanim->AssignRenderGroupToPrefix("anim_hair", RENDER_GROUP_HIDDEN);
  aTrackInstance->mImageOverride = IMAGE_BLANK;
  aBodyReanim->AssignRenderGroupToPrefix("anim_head1", RENDER_GROUP_ZOMBATAR_COSMETICS);

  for (ReanimationID const aReanimID : std::array{
           mBaseHeadReanimID,
           mTidbitsReanimID,
           mAccessoriesReanimID,
           mFacialHairReanimID,
           mHairReanimID,
           mEyewearReanimID,
           mHatReanimID,
       }) {
    if (Reanimation *aReanim = theZombie.mApp->ReanimationGet(aReanimID)) {
      HideZombatarCosmetics(*aReanim);
    }
  }
}

void ZombieZombatar::RemoveZombatar(Zombie &theZombie) {
  for (ReanimationID *aReanimID : {
           &mTidbitsReanimID,
           &mAccessoriesReanimID,
           &mFacialHairReanimID,
           &mHairReanimID,
           &mEyewearReanimID,
           &mHatReanimID,
           &mBaseHeadReanimID,
       }) {
    if (*aReanimID != ReanimationID::REANIMATIONID_NULL) {
      theZombie.mApp->ReanimationGet(*aReanimID)->ReanimationDie();
      *aReanimID = ReanimationID::REANIMATIONID_NULL;
    }
  }

  mHasSetupZombatar = false;
}

void ZombieZombatar::ColorZombatarCosmetics(Zombie &theZombie) const {
  auto const aColorItem = [&theZombie](ReanimationID theReanimID, int theItem, ZombatarItem theFirstItem, int theColorIndex) {
    Reanimation *aReanim = theZombie.mApp->ReanimationGet(theReanimID);
    if (theItem == -1) {
      return;
    }

    bool const aAllowsColor = ZombatarItemAllowsColor(theItem + static_cast<int>(theFirstItem));
    aReanim->mColorOverride = aAllowsColor ? GetZombatarMoreColor(theColorIndex) : Color::WHITE;
  };
  aColorItem(mHatReanimID, mZombatar.mHat, ZombatarItem::ZOMBATAR_HATS_1, mZombatar.mHatColor);
  aColorItem(mHairReanimID, mZombatar.mHair, ZombatarItem::ZOMBATAR_HAIR_1, mZombatar.mHairColor);
  aColorItem(mTidbitsReanimID, mZombatar.mTidbits, ZombatarItem::ZOMBATAR_TIDBITS_1, mZombatar.mTidbitsColor);
  aColorItem(mEyewearReanimID, mZombatar.mEyewear, ZombatarItem::ZOMBATAR_EYEWEAR_1, mZombatar.mEyewearColor);
  aColorItem(mAccessoriesReanimID, mZombatar.mAccessories, ZombatarItem::ZOMBATAR_ACCESSORY_1, mZombatar.mAccessoriesColor);
  aColorItem(mFacialHairReanimID, mZombatar.mFacialHair, ZombatarItem::ZOMBATAR_FACIALHAIR_1, mZombatar.mFacialHairColor);
}

void ZombieZombatar::Sync(SaveContext &theContext) {
  SYNC(mHasSetupZombatar);
  SYNC(mZombatar);
  SYNC(mBaseHeadReanimID);
  SYNC(mTidbitsReanimID);
  SYNC(mAccessoriesReanimID);
  SYNC(mFacialHairReanimID);
  SYNC(mHairReanimID);
  SYNC(mEyewearReanimID);
  SYNC(mHatReanimID);
}
