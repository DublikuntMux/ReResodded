#pragma once

#include <memory>

#include "Common/ConstEnums.hpp"
#include "SexyAppFramework/ButtonListenerWidget.hpp"
#include "SexyAppFramework/Common.hpp"
#include "SexyAppFramework/Graphics.hpp"
#include "SexyAppFramework/Image.hpp"
#include "SexyAppFramework/KeyCodes.hpp"
#include "SexyAppFramework/PerfTimer.hpp"
#include "SexyAppFramework/Widget.hpp"

enum class CreditsPhase : int {
  CREDITS_MAIN1,
  CREDITS_MAIN2,
  CREDITS_MAIN3,
  CREDITS_END,
};

enum class CreditLayer : int {
  CREDIT_LAYER_BACKGROUND,
  CREDIT_LAYER_ZOMBIE,
  CREDIT_LAYER_TOP,
};

enum class CreditWordType : int {
  WORD_AA,
  WORD_EE,
  WORD_AW,
  WORD_OH,
  WORD_OFF,
};

enum class CreditBrainType : int {
  BRAIN_FLY_ON,
  BRAIN_FAST_ON,
  BRAIN_NEXT_WORD,
  BRAIN_FAST_OFF,
  BRAIN_FLY_OFF,
  BRAIN_OFF,
};

class CreditsTiming {
public:
  float mFrame;
  CreditWordType mWordType;
  int mWordX;
  CreditBrainType mBrainType;
};

class GameButton;
class LawnApp;
class LawnStoneButton;
class NewLawnButton;
class Reanimation;
class ReanimatorTransform;

class CreditScreen : public Sexy::ButtonListenerWidget {
protected:
  static constexpr int CREDITS_BUTTON_REPLAY = 0;
  static constexpr int CREDITS_BUTTON_MAIN_MENU = 1;

public:
  GameButton *mCloseButton = nullptr;
  LawnApp *mApp;
  CreditsPhase mCreditsPhase = CreditsPhase::CREDITS_MAIN1;
  int mCreditsPhaseCounter = 0;
  ReanimationID mCreditsReanimID = ReanimationID::REANIMATIONID_NULL;
  ParticleSystemID mFogParticleID = ParticleSystemID::PARTICLESYSTEMID_NULL;
  int mBlinkCountdown = 700;
  std::unique_ptr<LawnStoneButton> mMainMenuButton;
  std::unique_ptr<NewLawnButton> mReplayButton;
  std::unique_ptr<Sexy::Widget> mOverlayWidget;
  bool mDrawBrain = false;
  float mBrainPosX = 0.0f;
  float mBrainPosY = 0.0f;
  int mUpdateCount = 0;
  int mDrawCount = 0;
  Sexy::PerfTimer mTimerSinceStart;
  bool mDontSync = false;
  bool mCreditsPaused = false;
  double mOriginalMusicVolume;
  bool mPreloaded = false;
  int mLastDrawCount = 0;
  float mFinalScrollProgress = 0.0f;

  explicit CreditScreen(LawnApp *theApp);
  ~CreditScreen() override;

  void Update() override;
  void Draw(Sexy::Graphics *g) override;
  void KeyChar(SexyChar theChar) override;
  void KeyDown(Sexy::KeyCode theKey) override;
  void MouseUp(int x, int y, int theClickCount) override;
  void AddedToManager(Sexy::WidgetManager *theWidgetManager) override;
  void RemovedFromManager(Sexy::WidgetManager *theWidgetManager) override;
  void ButtonPress(int theId) override;
  void ButtonDepress(int theId) override;
  Reanimation *PlayReanim(int theIndex);
  void JumpToFrame(CreditsPhase thePhase, float theFrame);
  void GetTiming(CreditsTiming **theBeforeTiming, CreditsTiming **theAfterTiming, float *theFraction) const;
  static Reanimation *FindSubReanim(Reanimation *theReanim, ReanimationType theReanimType);
  void DrawFogEffect(Sexy::Graphics *g, float theTime) const;
  void UpdateBlink();
  void TurnOffTongues(Reanimation *theReanim, int theParentTrack);
  void DrawFinalCredits(Sexy::Graphics *g) const;
  void DrawOverlay(Sexy::Graphics *g) override;
  void UpdateMovie();
  void PauseCredits();
  void PreLoadCredits();

private:
  struct StageEffects {
    bool mPool = false;
    bool mNightPool = false;
    bool mDoorBottom = false;
    bool mChimney = false;
    bool mDiscoLights = false;
    bool mFog = false;
    bool mCircle = false;
  };

  Reanimation *AdvancePhase(Reanimation *theCreditsReanim);
  void UpdateMain1Effects(Reanimation &theCreditsReanim, float theFrameFactor);
  void UpdateMain2Effects(Reanimation &theCreditsReanim, float theFrameFactor);
  void UpdateMain3Effects(Reanimation &theCreditsReanim, float theFrameFactor);
  void UpdateUndeadWords(Reanimation &theCreditsReanim, float theFrameFactor) const;
  void UpdateMelonSplash(Reanimation &theCreditsReanim, float theFrameFactor) const;
  void UpdateFogParticle(Reanimation &theCreditsReanim, float theFrameFactor);
  void UpdateBrain(const CreditsTiming &theBeforeTiming, const CreditsTiming &theAfterTiming, float theFraction);
  void UpdateSunflower(Reanimation &theCreditsReanim, float theFrameFactor, Sexy::Image *theSingingHead) const;
  void AddStrobe() const;

  StageEffects GetStageEffects(const Reanimation &theCreditsReanim,
                               float theFrameFactor,
                               const ReanimatorTransform &theBackground1,
                               const ReanimatorTransform &theBackground2) const;
  static void DrawWarmUp(Sexy::Graphics *g);
  void DrawStage(Sexy::Graphics *g, Reanimation &theCreditsReanim);
  static void DrawMain2Backgrounds(Sexy::Graphics *g,
                                   Sexy::Graphics &theBackground2G,
                                   Reanimation &theCreditsReanim,
                                   const ReanimatorTransform &theBackground2);
  static void DrawMain3Backgrounds(Sexy::Graphics *g, Reanimation &theCreditsReanim, const ReanimatorTransform &theBackground1);
  void DrawActors(Sexy::Graphics *g, Sexy::Graphics &theBackground2G, Reanimation &theCreditsReanim, const StageEffects &theEffects);
  void DrawAroundCircle(Sexy::Graphics *g, Reanimation &theCreditsReanim) const;
  void DrawParticles(Sexy::Graphics *g) const;
};

void DrawReanimToPreload(Sexy::Graphics *g, ReanimationType theReanimType);

class CreditsOverlay : public Sexy::Widget {
public:
  CreditScreen *mParent;

  explicit CreditsOverlay(CreditScreen *theCreditScreen);

  void Draw(Sexy::Graphics *g) override;
};
