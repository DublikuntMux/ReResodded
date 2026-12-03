#pragma once

#include <array>

#include "Common/ConstEnums.hpp"
#include "Gameplay/Minigames/Minigame.hpp"

class GridItem;

// A tree that grows when it is fed and then tells about the game
class TreeOfWisdom : public Minigame {
public:
  int mTalkIndex = 0;
  ReanimationID mTreeReanimID = ReanimationID::REANIMATIONID_NULL;
  std::array<ReanimationID, 6> mReanimClouds{};
  std::array<int, 6> mCloudsCounter{};

  using Minigame::Minigame;

  void InitLevel() override;
  void Update() override;
  void DrawBackdrop(Sexy::Graphics *g) override;
  void Leave() override;
  void UseTool(int x, int y, CursorType theCursorType) override;
  void GotoNextGarden() override;
  void StoreButtonClicked() override;

  /// @brief Check if the mouse cursor is hovering over the Tree of Wisdom
  /// @param theX The screen X coordinate
  /// @param theY The screen Y coordinate
  /// @return True if the cursor is over the tree, false otherwise
  bool MouseOn(int theX, int theY);

  /// @brief Get the current size of the Tree of Wisdom from player records
  /// @return The tree height/record value
  int GetSize();

  /// @brief Grow the Tree of Wisdom by one level and play grow animation
  void Grow();

  /// @brief Apply tree food fertilizer to the Tree of Wisdom
  void Fertilize();

  /// @brief Trigger tree babbling state with random dialogue
  void Babble();

  /// @brief Set the tree wisdom dialogue index based on tree size milestones
  void GiveWisdom();

  /// @brief Set a random repeat dialogue for the Tree of Wisdom
  void SayRepeat();

  /// @brief Update tree food item animation and trigger grow when complete
  /// @param theZenTool The tree food grid item
  void ToolUpdate(GridItem *theZenTool);

  /// @brief Process tree food items left on the board (grow and remove)

  /// @brief Leave Tree of Wisdom and transition to Zen Garden

  /// @brief Open the store screen from the Tree of Wisdom (buy tree food)

  /// @brief Handle mouse click on the Tree of Wisdom (apply fertilizer)
  /// @param theMouseX The screen X coordinate
  /// @param theMouseY The screen Y coordinate

  /// @brief Hit-test the Tree of Wisdom for mouse interaction
  /// @param theX The screen X coordinate
  /// @param theY The screen Y coordinate
  /// @param theHitResult Output hit result structure
  /// @return True if the tree was hit, false otherwise
  bool HitTest(int theX, int theY, HitResult *theHitResult);

  /// @brief Check if the Tree of Wisdom can be fed fertilizer
  /// @return True if the tree can currently be fed, false otherwise
  bool CanFeed();

  void Sync(SaveContext &theContext);
};
