#pragma once

#include <memory>
#include <string>

#include "Common/ConstEnums.hpp"
#include "Objects/PlantType.hpp"
#include "SexyAppFramework/EnumUtils.hpp"

class Board;
class SaveContext;
class MessageWidget;
void BoardInitForPlayer();

class BoardTutorial {
public:
  explicit BoardTutorial(Board &theBoard);
  ~BoardTutorial();

  std::unique_ptr<MessageWidget> mAdvice;
  TutorialState mTutorialState = TutorialState::TUTORIAL_OFF;
  ParticleSystemID mTutorialParticleID = ParticleSystemID::PARTICLESYSTEMID_NULL;
  int mTutorialTimer = -1;
  Sexy::EnumArray<bool, AdviceType::NUM_ADVICE_TYPES> mHelpDisplayed{};
  AdviceType mHelpIndex = AdviceType::ADVICE_NONE;

  /// @brief Display an advice if it wasn't displayed before
  void DisplayAdvice(const std::string &theAdvice, MessageStyle theMessageStyle, AdviceType theHelpIndex);
  /// @brief Clear the specified advice
  /// @param theHelpIndex The advice type (see AdviceType enum)
  void ClearAdvice(AdviceType theHelpIndex);
  /// @brief Set the tutorial state
  /// @return theTutorialState The current state (see TutorialState enum)
  void SetTutorialState(TutorialState theTutorialState);
  /// @brief Update the tutorial state
  void UpdateTutorial();
  void UpdateFirstFrameTutorial();
  /// @brief Displays the tutorial arrow
  void TutorialArrowShow(float theX, float theY);
  /// @brief Remove the tutorial arrow
  void TutorialArrowRemove();
  void ClearAdviceImmediately();
  /// @brief Force the display of an advice
  /// @param theAdvice The advice string
  /// @param theMessageStyle The Style of the Message (see MessageStyle enum)
  /// @param theHelpIndex The index of the advice (see AdviceType enum)
  void DisplayAdviceAgain(const std::string &theAdvice,
                          MessageStyle theMessageStyle,
                          AdviceType theHelpIndex);
  void AdvanceTutorialAfterPlanting(SeedType theSeedType);
  void Sync(SaveContext &theContext);

private:
  Board &mBoard;
};
