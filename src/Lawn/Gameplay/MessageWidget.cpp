#include "Gameplay/MessageWidget.hpp"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>

#include "Common/ConstEnums.hpp"
#include "Common/GameConstants.hpp"
#include "Common/Resources.hpp"
#include "Gameplay/Board.hpp"
#include "Gameplay/Challenge.hpp"
#include "LawnApp.hpp"
#include "SexyAppFramework/Font.hpp"
#include "SexyAppFramework/SexyMatrix.hpp"
#include "TodLib/Reanimator.hpp"
#include "TodLib/TodCommon.hpp"
#include "TodLib/TodDebug.hpp"
#include "TodLib/TodStringFile.hpp"

using namespace Sexy;

MessageWidget::MessageWidget(LawnApp *theApp) : mApp(theApp) {
}

void MessageWidget::ClearReanim() {
  for (auto &aTextReanimID : mTextReanimID) {
    if (aTextReanimID == ReanimationID::REANIMATIONID_NULL) {
      continue;
    }
    Reanimation *aReanim = mApp->ReanimationTryToGet(aTextReanimID);
    if (aReanim) {
      aReanim->ReanimationDie();
    }
    aTextReanimID = ReanimationID::REANIMATIONID_NULL;
  }
}

void MessageWidget::ClearLabel() {
  if (mReanimType != ReanimationType::REANIM_NONE) {
    mDuration = std::min(mDuration, 100 + mSlideOffTime + 1);
  } else {
    mDuration = 0;
  }
}

namespace {

// copy theInput to theTarget (both UTF-8 encoded), truncating at the final codepoint boundary that fits
void CopyTruncatedToLabel(std::array<char, MAX_MESSAGE_BYTES> &theTarget, const std::string &theInput) {
  auto it = theInput.begin();
  const auto end = theInput.end();
  size_t aByteLen = 0;
  while (it != end) {
    auto const aItStart = it;
    utf8::next(it, end);
    auto const aCodepointByteSize = it - aItStart;
    if (aByteLen + aCodepointByteSize >= theTarget.size()) {
      it = aItStart; // backtrack the last codepoint we saw which doesn't fit
      break;
    }
    aByteLen += aCodepointByteSize;
  }
  std::copy(theInput.begin(), it, theTarget.begin());
  theTarget[aByteLen] = '\0';
}

} // namespace

void MessageWidget::SetLabel(const std::string &theNewLabel, MessageStyle theMessageStyle) {
  std::string const aLabel = TodStringTranslate(theNewLabel);
  TOD_ASSERT(utf8::is_valid(aLabel));

  if (mReanimType != ReanimationType::REANIM_NONE && mDuration > 0) {
    mMessageStyleNext = theMessageStyle;
    CopyTruncatedToLabel(mLabelNext, aLabel);
    ClearLabel();
  } else {
    ClearReanim();
    CopyTruncatedToLabel(mLabel, aLabel);
    mMessageStyle = theMessageStyle;
    mReanimType = ReanimationType::REANIM_NONE;

    switch (theMessageStyle) {
    case MessageStyle::MESSAGE_STYLE_HINT_LONG:
    case MessageStyle::MESSAGE_STYLE_BIG_MIDDLE:
    case MessageStyle::MESSAGE_STYLE_ZEN_GARDEN_LONG:
    case MessageStyle::MESSAGE_STYLE_HINT_TALL_LONG:
      mDuration = 1500;
      break;

    case MessageStyle::MESSAGE_STYLE_HINT_TALL_UNLOCKMESSAGE:
    case MessageStyle::MESSAGE_STYLE_HINT_FAST:
    case MessageStyle::MESSAGE_STYLE_HINT_TALL_FAST:
    case MessageStyle::MESSAGE_STYLE_BIG_MIDDLE_FAST:
    case MessageStyle::MESSAGE_STYLE_TUTORIAL_LEVEL1:
    case MessageStyle::MESSAGE_STYLE_TUTORIAL_LEVEL2:
    case MessageStyle::MESSAGE_STYLE_TUTORIAL_LATER:
      mDuration = 500;
      break;

    case MessageStyle::MESSAGE_STYLE_HINT_STAY:
    case MessageStyle::MESSAGE_STYLE_TUTORIAL_LEVEL1_STAY:
    case MessageStyle::MESSAGE_STYLE_TUTORIAL_LATER_STAY:
      mDuration = 10000;
      break;

    case MessageStyle::MESSAGE_STYLE_HOUSE_NAME:
      mDuration = 250;
      break;

    case MessageStyle::MESSAGE_STYLE_HUGE_WAVE:
      mDuration = 750;
      // The original per-letter animation would split joined or reordered glyphs.
      if (!GetFont()->NeedsUnicodeLayout(mLabel.data())) {
        mReanimType = ReanimationType::REANIM_TEXT_FADE_ON;
      }
      break;

    case MessageStyle::MESSAGE_STYLE_SLOT_MACHINE:
      mDuration = 750;
      break;

    case MessageStyle::MESSAGE_STYLE_ACHIEVEMENT:
      mDuration = 250;
      break;

    default:
      TOD_ASSERT(false);
      break;
    }

    if (mReanimType != ReanimationType::REANIM_NONE) {
      LayoutReanimText();
    }
    mDisplayTime = mDuration;
  }
}

void MessageWidget::LayoutReanimText() {
  Font *aFont = GetFont();
  if (aFont == nullptr) {
    return;
  }
  size_t const aLabelByteLen = strlen(mLabel.data());

  // calculate line widths and codepoint count
  size_t aCodepointCount = 0;
  std::array<float, MAX_REANIM_LINES> aLineWidth = {0.};
  {
    int aCurLine = 0;
    std::string aLine;

    auto it = mLabel.begin();
    const auto end = mLabel.begin() + aLabelByteLen;
    while (it != end) {
      uint32_t const aCodepoint = utf8::next(it, end);
      aCodepointCount++;
      if (aCodepoint == '\n') {
        TOD_ASSERT(aCurLine < MAX_REANIM_LINES);
        if (aCurLine < MAX_REANIM_LINES) {
          aLineWidth[aCurLine] = aFont->StringWidth(aLine);
        }
        aCurLine++;
        aLine.clear();
        continue;
      }
      utf8::append(aCodepoint, aLine);
    }
    if (!aLine.empty()) {
      TOD_ASSERT(aCurLine < MAX_REANIM_LINES);
      if (aCurLine < MAX_REANIM_LINES) {
        aLineWidth[aCurLine] = aFont->StringWidth(aLine);
      }
    }
  }

  mSlideOffTime = static_cast<int>(aCodepointCount) + 100;

  int aCurLine = 0;
  float aCurPosY = 0.0f;
  float aCurPosX = -aLineWidth[0] * 0.5f;
  auto it = mLabel.begin();
  const auto end = mLabel.begin() + aLabelByteLen;
  size_t aReanimIdx = 0;
  while (it != end && aReanimIdx < mTextReanimID.size()) {
    Reanimation *aReanimText = mApp->AddReanimation(aCurPosX, aCurPosY, 0, mReanimType);
    if (aReanimText == nullptr) {
      break;
    }
    aReanimText->mIsAttachment = true;
    aReanimText->PlayReanim("anim_enter", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 0.0f, 0.0f);
    mTextReanimID[aReanimIdx++] = mApp->ReanimationGetID(aReanimText);

    uint32_t const aCodepoint = utf8::next(it, end);
    if (aCodepoint == '\n') {
      aCurLine++;
      TOD_ASSERT(aCurLine < MAX_REANIM_LINES);
      aCurPosX = aCurLine < MAX_REANIM_LINES ? -aLineWidth[aCurLine] * 0.5f : 0.0f;
      aCurPosY += aFont->GetLineSpacing();
    } else {
      aCurPosX += aFont->CharWidth(aCodepoint);
    }
  }
}

void MessageWidget::Update() {
  if (!mApp->mBoard || mApp->mBoard->mPaused) {
    return;
  }

  if (mDuration < 10000 && mDuration > 0) {
    mDuration--;
    if (mDuration == 0) {
      mMessageStyle = MessageStyle::MESSAGE_STYLE_OFF;
      if (mMessageStyleNext != MessageStyle::MESSAGE_STYLE_OFF) {
        SetLabel(mLabelNext.data(), mMessageStyleNext);
        mMessageStyleNext = MessageStyle::MESSAGE_STYLE_OFF;
      }
    }
  }

  for (size_t aPos = 0; aPos < mTextReanimID.size(); aPos++) {
    if (mTextReanimID[aPos] == ReanimationID::REANIMATIONID_NULL) {
      break;
    }
    Reanimation *aTextReanim = mApp->ReanimationTryToGet(mTextReanimID[aPos]);
    if (aTextReanim == nullptr) {
      break;
    }

    int const aTextSpeed = mReanimType == ReanimationType::REANIM_TEXT_FADE_ON ? 100 : 1;
    if (mDuration > mSlideOffTime) {
      if (mReanimType == ReanimationType::REANIM_TEXT_FADE_ON) {
        aTextReanim->mAnimRate = 60.0f;
      } else {
        aTextReanim->mAnimRate = TodAnimateCurveFloat(0, 50, (mDisplayTime - mDuration) * aTextSpeed - static_cast<int>(aPos),
                                                      0.0f, 40.0f, TodCurves::CURVE_LINEAR);
      }
    } else {
      if (mDuration == mSlideOffTime) {
        aTextReanim->PlayReanim("anim_leave", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 0, 0.0f);
      }
      aTextReanim->mAnimRate = TodAnimateCurveFloat(0, 50, (mSlideOffTime - mDuration) * aTextSpeed - static_cast<int>(aPos), 0.0f,
                                                    40.0f, TodCurves::CURVE_LINEAR);
    }

    aTextReanim->Update();
  }
}

void MessageWidget::DrawReanimatedText(Graphics *g, Font *theFont, const Color &theColor, float thePosY) {
  auto it = mLabel.begin();
  const auto end = mLabel.begin() + strlen(mLabel.data());
  for (size_t aPos = 0; it != end && aPos < mTextReanimID.size(); aPos++) {
    if (mTextReanimID[aPos] == ReanimationID::REANIMATIONID_NULL) {
      break;
    }
    Reanimation *aTextReanim = mApp->ReanimationTryToGet(mTextReanimID[aPos]);
    if (aTextReanim == nullptr) {
      break;
    }

    ReanimatorTransform aTransform;
    aTextReanim->GetCurrentTransform(2, &aTransform);

    int const anAlpha = ClampInt(FloatRoundToInt(theColor.mAlpha * aTransform.mAlpha), 0, 255);
    if (anAlpha <= 0) {
      break;
    }
    Color aFinalColor(theColor);
    aFinalColor.mAlpha = anAlpha;

    aTransform.mTransX += aTextReanim->mOverlayMatrix.m02;
    aTransform.mTransY += aTextReanim->mOverlayMatrix.m12 + thePosY - BOARD_HEIGHT / 2.0;
    if (mReanimType == ReanimationType::REANIM_TEXT_FADE_ON && mDisplayTime - mDuration < mSlideOffTime) {
      float const aStretch = 1.0f - aTextReanim->mAnimTime;
      aTransform.mTransX += aStretch * aTextReanim->mOverlayMatrix.m02;
    }

    SexyMatrix3 aMatrix{};
    Reanimation::MatrixFromTransform(aTransform, aMatrix);
    aMatrix.m02 -= mApp->mScreenBounds.mX;
    std::string aSingleCodepoint;
    utf8::append(utf8::next(it, end), aSingleCodepoint);
    TodDrawStringMatrix(g, theFont, aMatrix, aSingleCodepoint, aFinalColor);
  }
}

Font *MessageWidget::GetFont() const {
  switch (mMessageStyle) {
  case MessageStyle::MESSAGE_STYLE_TUTORIAL_LEVEL1:
  case MessageStyle::MESSAGE_STYLE_TUTORIAL_LEVEL1_STAY:
  case MessageStyle::MESSAGE_STYLE_TUTORIAL_LEVEL2:
  case MessageStyle::MESSAGE_STYLE_TUTORIAL_LATER:
  case MessageStyle::MESSAGE_STYLE_TUTORIAL_LATER_STAY:
  case MessageStyle::MESSAGE_STYLE_HINT_LONG:
  case MessageStyle::MESSAGE_STYLE_HINT_FAST:
  case MessageStyle::MESSAGE_STYLE_HINT_STAY:
  case MessageStyle::MESSAGE_STYLE_HINT_TALL_FAST:
  case MessageStyle::MESSAGE_STYLE_HINT_TALL_UNLOCKMESSAGE:
  case MessageStyle::MESSAGE_STYLE_HINT_TALL_LONG:
  case MessageStyle::MESSAGE_STYLE_BIG_MIDDLE:
  case MessageStyle::MESSAGE_STYLE_BIG_MIDDLE_FAST:
  case MessageStyle::MESSAGE_STYLE_HOUSE_NAME:
  case MessageStyle::MESSAGE_STYLE_HUGE_WAVE:
  case MessageStyle::MESSAGE_STYLE_ZEN_GARDEN_LONG:
  case MessageStyle::MESSAGE_STYLE_ACHIEVEMENT:
    return Sexy::FONT_HOUSEOFTERROR28;

  case MessageStyle::MESSAGE_STYLE_SLOT_MACHINE:
    return Sexy::FONT_HOUSEOFTERROR16;
  default:
    break;
  }

  TOD_ASSERT(false);
  return Sexy::FONT_HOUSEOFTERROR16;
}

namespace {
struct MessageLayout {
  int mPosX = BOARD_WIDTH / 2;
  int mPosY = 596;
  int mTextOffsetY = 0;
  int mRectHeight = 0; // of the dark band behind the text, if any
  int mMinAlpha = 255; // below 255 the text pulses
  Color mColor = Color(250, 250, 0, 255);
  bool mFadeOut = false;
};

MessageLayout GetMessageLayout(MessageStyle theMessageStyle) {
  const Color aHintColor(253, 245, 173);
  switch (theMessageStyle) {
  case MessageStyle::MESSAGE_STYLE_TUTORIAL_LEVEL1:
  case MessageStyle::MESSAGE_STYLE_TUTORIAL_LEVEL1_STAY:
    return {.mPosY = 400, .mTextOffsetY = -4, .mRectHeight = 110, .mMinAlpha = 192, .mColor = aHintColor};

  case MessageStyle::MESSAGE_STYLE_TUTORIAL_LEVEL2:
  case MessageStyle::MESSAGE_STYLE_TUTORIAL_LATER:
  case MessageStyle::MESSAGE_STYLE_TUTORIAL_LATER_STAY:
  case MessageStyle::MESSAGE_STYLE_HINT_TALL_FAST:
  case MessageStyle::MESSAGE_STYLE_HINT_TALL_UNLOCKMESSAGE:
  case MessageStyle::MESSAGE_STYLE_HINT_TALL_LONG:
  case MessageStyle::MESSAGE_STYLE_ACHIEVEMENT:
    return {.mPosY = 476, .mTextOffsetY = -4, .mRectHeight = 100, .mMinAlpha = 192, .mColor = aHintColor};

  case MessageStyle::MESSAGE_STYLE_HINT_LONG:
  case MessageStyle::MESSAGE_STYLE_HINT_FAST:
  case MessageStyle::MESSAGE_STYLE_HINT_STAY:
    return {.mPosY = 527, .mTextOffsetY = -4, .mRectHeight = 55, .mMinAlpha = 192, .mColor = aHintColor};

  case MessageStyle::MESSAGE_STYLE_BIG_MIDDLE:
  case MessageStyle::MESSAGE_STYLE_BIG_MIDDLE_FAST:
    return {.mPosY = 300, .mRectHeight = 110, .mMinAlpha = 192, .mColor = aHintColor};

  case MessageStyle::MESSAGE_STYLE_HOUSE_NAME:
    return {.mPosY = 550, .mColor = Color(255, 255, 255, 255), .mFadeOut = true};

  case MessageStyle::MESSAGE_STYLE_HUGE_WAVE:
    return {.mPosY = 330, .mColor = Color(255, 0, 0), .mFadeOut = true};

  case MessageStyle::MESSAGE_STYLE_SLOT_MACHINE:
    return {.mPosX = 340, .mPosY = 93, .mMinAlpha = 64};

  case MessageStyle::MESSAGE_STYLE_ZEN_GARDEN_LONG:
    return {.mPosY = 514, .mTextOffsetY = -4, .mRectHeight = 55, .mMinAlpha = 192, .mColor = aHintColor};

  default:
    TOD_ASSERT(false);
    return {};
  }
}
} // namespace

void MessageWidget::Draw(Graphics *g) {
  if (mDuration <= 0) {
    return;
  }

  Font *aFont = GetFont();
  MessageLayout const aLayout = GetMessageLayout(mMessageStyle);
  if (mReanimType != ReanimationType::REANIM_NONE) {
    DrawReanimatedText(g, aFont, aLayout.mColor, aLayout.mPosY);
    return;
  }

  Color aColor = aLayout.mColor;
  if (aLayout.mMinAlpha != 255) {
    aColor.mAlpha =
        TodAnimateCurve(75, 0, mApp->mAppCounter % 75, aLayout.mMinAlpha, 255, TodCurves::CURVE_BOUNCE_SLOW_MIDDLE);
  }
  if (aLayout.mFadeOut) {
    aColor.mAlpha = ClampInt(mDuration * 15, 0, 255);
  }

  if (aLayout.mRectHeight > 0) {
    Rect aRect(0, aLayout.mPosY, BOARD_WIDTH, aLayout.mRectHeight);
    g->SetColor(Color(0, 0, 0, 128));
    g->FillRect(mApp->mScreenBounds.mX - mApp->mBoard->mX, aRect.mY, mApp->mScreenBounds.mWidth, aRect.mHeight);

    aRect.mY += aLayout.mTextOffsetY;
    TodDrawStringWrapped(g, mLabel.data(), aRect, aFont, aColor,
                         DrawStringJustification::DS_ALIGN_CENTER_VERTICAL_MIDDLE);
  } else {
    Rect const aRect(aLayout.mPosX - mApp->mBoard->mX - BOARD_WIDTH / 2, aLayout.mPosY - aFont->mAscent, BOARD_WIDTH, BOARD_HEIGHT);
    TodDrawStringWrapped(g, mLabel.data(), aRect, aFont, aColor, DrawStringJustification::DS_ALIGN_CENTER);
  }

  if (mMessageStyle == MessageStyle::MESSAGE_STYLE_HOUSE_NAME && mApp->IsSurvivalMode() &&
      mApp->mBoard->mChallenge->mSurvivalStage > 0) {
    DrawFlagsCompleted(g, aLayout.mPosY + 26, aColor.mAlpha);
  }
}

void MessageWidget::DrawFlagsCompleted(Graphics *g, int thePosY, int theAlpha) const {
  int const aFlags = mApp->mBoard->mWaves.GetNumWavesPerSurvivalStage() * mApp->mBoard->mChallenge->mSurvivalStage /
                     mApp->mBoard->mWaves.GetNumWavesPerFlag();
  std::string const aFlagStr = LawnApp::Pluralize(aFlags, "[ONE_FLAG]", "[COUNT_FLAGS]");
  std::string const aSubStr = TodReplaceString("[FLAGS_COMPLETED]", "{FLAGS}", aFlagStr);
  TodDrawString(g, aSubStr, BOARD_WIDTH / 2 - mApp->mBoard->mX, thePosY, Sexy::FONT_HOUSEOFTERROR16,
                Color(224, 187, 62, theAlpha), DrawStringJustification::DS_ALIGN_CENTER);
}
