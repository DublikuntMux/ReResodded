#pragma once

#include <optional>

#include "Common/ConstEnums.hpp"
#include "Objects/CoinType.hpp"
#include "Objects/GameObject.hpp"
#include "SexyAppFramework/Color.hpp"
#include "SexyAppFramework/Point.hpp"
#include "TodLib/TodFoley.hpp"

class SaveContext;
class HitResult;
class Reanimation;
namespace Sexy {
class Graphics;
class Image;
} // namespace Sexy

// What the coins of a class have in common.
struct CoinDefinition {
  // Image whose cel gives the coin its size.
  Sexy::Image *const *mSizeImage = nullptr;
  Sexy::Image *const *mDrawImage = nullptr;
  float mDrawOffsetX = 0.0f;
  float mDrawOffsetY = 0.0f;
  float mDrawScale = 1.0f;
  int mDrawCelCol = 0;
  // Shift the draw position by half of the coin's size, for images drawn from high resolution art.
  bool mDrawCentered = false;
  bool mAboveUI = false;
  // Tossed coins of this type come to rest a bit above the ground.
  bool mLandsHigher = false;
  int mSunValue = 0;
  float mSunScale = 1.0f;
  int mMoneyValue = 0;
  bool mLevelAward = false;
  float mBossDropY = 245.0f;
  int mDisappearTime = 750;
  int mClickOffsetY = 0;
  int mMinimumClickMargin = 0;
  float mArrowX = 0.0f;
  float mArrowY = 0.0f;
  ParticleEffect mArrowEffect = ParticleEffect::PARTICLE_AWARD_PICKUP_ARROW;
  float mGlowX = 0.0f;
  float mGlowY = 0.0f;
  bool mGlowOnlyWhenCollected = false;
  bool mChimesOnLaunch = false;
  std::optional<FoleyType> mGroundSound = std::nullopt;
  std::optional<FoleyType> mCollectFoley = std::nullopt;
  const int *mCollectSample = nullptr;
};

// What all coins, suns, presents, and awards do. The classes in Objects/Coins derive from it.
class Coin : public GameObject {
public:
  float mPosX = 0.0f;
  float mPosY = 0.0f;
  float mVelX = 0.0f;
  float mVelY = 0.0f;
  float mScale = 1.0f;
  bool mDead = false;
  int mFadeCount = 0;
  float mCollectX = 0.0f;
  float mCollectY = 0.0f;
  int mGroundY = 0;
  int mCoinAge = 0;
  bool mIsBeingCollected = false;
  int mDisappearCounter = 0;
  CoinMotion mCoinMotion{};
  AttachmentID mAttachmentID = AttachmentID::ATTACHMENTID_NULL;
  float mCollectionDistance = 0.0f;
  bool mNeedsBouncyArrow = false;
  bool mHasBouncyArrow = false;
  bool mHitGround = false;

  Coin() = default;
  Coin(const Coin &) = delete;
  Coin &operator=(const Coin &) = delete;
  ~Coin() override;

  virtual CoinType GetType() const = 0;
  const CoinDefinition &GetDefinition() const;

  /// @brief Initialize the Coin
  /// @param theX The Coin X coordinate
  /// @param theY The Coin Y coordinate
  /// @param theCoinMotion The Motion to spawn with (see CoinMotion enum)
  void CoinInitialize(int theX, int theY, CoinMotion theCoinMotion);
  /// @brief Handle a mouse pressed event
  /// @param theX The mouse click X coordinate
  /// @param theY The mouse click Y coordinate
  /// @param theClickCount Flags determining the buttons pressed
  void MouseDown(int x, int y, int theClickCount);
  /// @brief Test to see if the Coin got hit
  /// @param theX The mouse click X coordinate
  /// @param theY The mouse click Y coordinate
  /// @param theHitResult Object containing HitResult data like Object type and pointer
  bool MouseHitTest(int theX, int theY, HitResult *theHitResult);
  /// @brief Destroy the Coin, can't be used after this
  void Die();
  /// @brief Start the fade out
  void StartFade();
  /// @brief Update the Coin Object
  void Update();
  /// @brief Draw the Coin
  /// @param g Graphics object
  void Draw(Sexy::Graphics *g);
  /// @brief Collect the Coin
  void Collect();
  /// @brief Get the Sun value of the Coin
  /// @return The Sun value or 0 if it's not a sun
  int GetSunValue() const;
  /// @brief Get the value of the CoinType
  /// @param theCoinType The CoinType to find
  /// @return The value of the Coin or 0
  static int GetCoinValue(CoinType theCoinType);
  /// @brief Update the fading timer
  void UpdateFade();
  /// @brief Update the falling state
  void UpdateFall();
  /// @brief Update the Coin's destination counters
  virtual void ScoreCoin();
  /// @brief Get the color of the Coin based on fade-out
  /// @return The color
  virtual Sexy::Color GetColor();
  /// @brief Is the Coin considered Money
  /// @return True if the Coin is Money, false otherwise
  bool IsMoney() const;
  /// @brief Is the Coin a Sun Type
  /// @return True if the Coin is a sun, false otherwise
  bool IsSun() const;
  /// @brief Get the scale that the Sun CoinType should be at
  /// @return The scale
  float GetSunScale() const;
  /// @brief Is the Coin the Level Award
  /// @return True if it's the Level Award, false otherwise
  bool IsLevelAward() const;
  /// @brief Should a bouncy arrow appear next to the Coin (Is Present or your first Coin)
  /// @return True if the Coin needs an arrow, false otherwise
  virtual bool CoinGetsBouncyArrow();
  /// @brief Create Coins from the current position and spread them apart in a circle and auto-collect
  /// @param theCoinType The CoinType to create
  /// @param theNumCoins The amount of coins to create
  void FanOutCoins(CoinType theCoinType, int theNumCoins);
  /// @brief Get the amount of time before the Coin disappears
  /// @return The amount of time before the Coin disappears
  virtual int GetDisappearTime() const;
  /// @brief Play the collecting sound of the Coin
  void PlayCollectSound();
  /// @brief Attempt to auto collect itself if the Level Award has been picked up
  void TryAutoCollectAfterLevelAward();
  /// @brief Is the Coin actually a present with advice
  /// @return True if the Coin is of a Present Type, false otherwise
  virtual bool IsPresentWithAdvice() const;
  /// @brief Play the sound of the Coin being created
  void PlayLaunchSound();
  /// @brief Play the sound of the Coin hitting the ground
  void PlayGroundSound();

  /// @brief Is the CoinType considered Money
  /// @return True if it's any type of Money, false otherwise
  static bool IsMoney(CoinType theType);

  virtual void Sync(SaveContext &theContext);

protected:
  virtual void SetupReanim();
  virtual void SetupSizeAndRenderOrder();
  virtual void Setup();
  virtual void SetupCoinToss();
  virtual bool CanFade() const;
  virtual void OnFadeComplete();
  virtual bool CanDisappear() const;
  virtual void UpdateCollected();
  virtual void UpdateAttachment();
  virtual void DrawContent(Sexy::Graphics *g);
  virtual bool CanAutoCollectAfterLevelAward() const;
  virtual void OnCollect();
  virtual bool CanBeClicked() const;

  Reanimation *AttachLoopingReanim(ReanimationType theReanimationType, float theOffsetX, float theOffsetY);
  void FlyTowards(Sexy::Point theDest);
  Sexy::Color GetCollectedFadeColor() const;
  void DrawCoinImage(Sexy::Graphics *g);
  bool IsEndlessAward() const;
  void FinishEndlessAward();
  void AddPickupParticle(ParticleEffect theEffect);

private:
  void SetupMotion();
  void UpdateFannedOut();
  void UpdateAirborne();
  void UpdateOnGround();
  void AddBouncyArrow();
  void DrawPickupGlow(Sexy::Graphics *g) const;
};
