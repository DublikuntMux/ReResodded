#pragma once

#include <array>
#include <string>

#include "Common/ConstEnums.hpp"
#include "Gameplay/Minigames/Minigame.hpp"
#include "Objects/PlantType.hpp"
#include "SexyAppFramework/EnumUtils.hpp"

class SeedPacket;

inline constexpr int BEGHOULED_MAX_GRIDSIZEX = 8;
inline constexpr int BEGHOULED_MAX_GRIDSIZEY = 5;
inline constexpr int BEGHOULED_WINNING_SCORE = 75;

enum class BeghouledUpgrade : int {
  BEGHOULED_UPGRADE_REPEATER,
  BEGHOULED_UPGRADE_FUMESHROOM,
  BEGHOULED_UPGRADE_TALLNUT,
  NUM_BEGHOULED_UPGRADES,
};

struct BeghouledBoardState {
  std::array<std::array<SeedType, 6>, 9> mSeedType;
};

// Match three plants in a row to score, by swapping two or, in Beghouled Twist, by turning four
class Beghouled : public Minigame {
public:
  bool mMouseCapture = false;
  int mMouseDownX = 0;
  int mMouseDownY = 0;
  std::array<std::array<bool, 6>, 9> mEated{};
  Sexy::EnumArray<bool, BeghouledUpgrade::NUM_BEGHOULED_UPGRADES> mPurcasedUpgrade{};
  int mMatchesThisMove = 0;
  int mSelectedGridX = 0;
  int mSelectedGridY = 0;

  using Minigame::Minigame;

  void InitLevel() override;
  void StartLevel() override;
  void Update() override;
  void UpdatePaused() override;
  void DrawBackdrop(Sexy::Graphics *g) override;
  bool MouseMove(int x, int y) override;
  bool MouseDown(int x, int y, int theClickCount, HitResult *theHitResult) override;
  void MouseUp(int x, int y) override;
  void ClearCursor() override;
  std::string GetProgressText() override;
  void ZombieAtePlant(Zombie *theZombie, Plant *thePlant) override;

  /// @brief Copy the current board plant layout into a Beghouled board state buffer
  /// @param theBoardState Pointer to the Beghouled board state to populate
  void LoadBoardState(BeghouledBoardState *theBoardState);

  /// @brief Check if a 2x2 grid twist move at the given position is valid
  /// @param theGridX The X grid coordinate of the top-left cell
  /// @param theGridY The Y grid coordinate of the top-left cell
  /// @param theBoardState The current Beghouled board state
  /// @return True if the move is within bounds and all four cells contain plants, false otherwise
  static bool TwistValidMove(int theGridX, int theGridY, BeghouledBoardState *theBoardState);

  /// @brief Check if twisting the 2x2 grid at the given position produces a match
  /// @param theGridX The X grid coordinate of the top-left cell
  /// @param theGridY The Y grid coordinate of the top-left cell
  /// @param theBoardState The current Beghouled board state
  /// @return True if the twist would result in a valid match, false otherwise
  static bool TwistMoveCausesMatch(int theGridX, int theGridY, BeghouledBoardState *theBoardState);

  /// @brief Convert screen coordinates to a Beghouled twist grid square
  /// @param theX The screen X coordinate
  /// @param theY The screen Y coordinate
  /// @param theGridX Output grid X coordinate
  /// @param theGridY Output grid Y coordinate
  /// @return True if the coordinates map to a valid grid square, false otherwise
  bool TwistSquareFromMouse(int theX, int theY, int &theGridX, int &theGridY);

  /// @brief Handle mouse down for Beghouled Twist mode
  /// @param x The screen X coordinate of the mouse
  /// @param y The screen Y coordinate of the mouse
  void TwistMouseDown(int x, int y);

  /// @brief Validate a Beghouled drag move between two grid cells
  /// @param theFromX The source grid X coordinate
  /// @param theFromY The source grid Y coordinate
  /// @param theToX The destination grid X coordinate
  /// @param theToY The destination grid Y coordinate
  /// @param theBoardState The current Beghouled board state
  /// @return True if the move is valid and produces a match, false otherwise
  bool IsValidMove(int theFromX, int theFromY, int theToX, int theToY, BeghouledBoardState *theBoardState) const;

  /// @brief Process Beghouled drag input and update plant positions
  /// @param x The current screen X coordinate
  /// @param y The current screen Y coordinate
  void DragUpdate(int x, int y);

  /// @brief Get the seed type at a given Beghouled grid position
  /// @param theGridX The grid X coordinate
  /// @param theGridY The grid Y coordinate
  /// @param theBoardState The current Beghouled board state
  /// @return The seed type at the position, or SEED_NONE if out of bounds
  static SeedType GetPlantAt(int theGridX, int theGridY, BeghouledBoardState *theBoardState);

  /// @brief Remove a horizontal match starting from the given grid position
  /// @param theGridX The starting grid X coordinate
  /// @param theGridY The starting grid Y coordinate
  /// @param theBoardState The current Beghouled board state
  void RemoveHorizontalMatch(int theGridX, int theGridY, BeghouledBoardState *theBoardState);

  /// @brief Remove a vertical match starting from the given grid position
  /// @param theGridX The starting grid X coordinate
  /// @param theGridY The starting grid Y coordinate
  /// @param theBoardState The current Beghouled board state
  void RemoveVerticalMatch(int theGridX, int theGridY, BeghouledBoardState *theBoardState);

  /// @brief Make plants fall into empty squares in the Beghouled grid
  /// @param theGridX The target grid X coordinate
  /// @param theGridY The target grid Y coordinate
  /// @param theBoardState The current Beghouled board state
  void FallIntoSquare(int theGridX, int theGridY, BeghouledBoardState *theBoardState);

  /// @brief Make all empty Beghouled squares fill by falling plants
  /// @param theBoardState The current Beghouled board state
  void MakePlantsFall(BeghouledBoardState *theBoardState);

  /// @brief Update the crater button activation state based on available craters
  void UpdateCraters();

  /// @brief Clear a set number of craters from the Beghouled board
  /// @param theCount The number of craters to clear
  void ClearCrater(int theCount);

  /// @brief Score a Beghouled match and award sun/upgrades
  /// @param theGridX The grid X coordinate of the match
  /// @param theGridY The grid Y coordinate of the match
  /// @param theNumPlants The number of plants in the match
  /// @param theIsHorizontal True if the match is horizontal, false if vertical
  void Score(int theGridX, int theGridY, int theNumPlants, bool theIsHorizontal);

  /// @brief Scan the board and remove all Beghouled matches
  /// @param theBoardState The current Beghouled board state
  void RemoveMatches(BeghouledBoardState *theBoardState);

  /// @brief Get the length of a horizontal match at the given position
  /// @param theGridX The starting grid X coordinate
  /// @param theGridY The starting grid Y coordinate
  /// @param theBoardState The current Beghouled board state
  /// @return The length of the horizontal match (0 if no match)
  static int HorizontalMatchLength(int theGridX, int theGridY, BeghouledBoardState *theBoardState);

  /// @brief Get the length of a vertical match at the given position
  /// @param theGridX The starting grid X coordinate
  /// @param theGridY The starting grid Y coordinate
  /// @param theBoardState The current Beghouled board state
  /// @return The length of the vertical match (0 if no match)
  static int VerticalMatchLength(int theGridX, int theGridY, BeghouledBoardState *theBoardState);

  /// @brief Check if any valid match exists on the Beghouled board
  /// @param theBoardState The current Beghouled board state
  /// @return True if at least one valid match exists on the board, false otherwise
  static bool BoardHasMatch(BeghouledBoardState *theBoardState);

  /// @brief Pick a random seed type for an empty Beghouled grid cell
  /// @param theGridX The grid X coordinate
  /// @param theGridY The grid Y coordinate
  /// @param theBoardState The current Beghouled board state
  /// @param theAllowMatches If true, allow picks that create immediate matches
  /// @return A seed type that does not create an invalid board state
  SeedType PickSeed(int theGridX, int theGridY, BeghouledBoardState *theBoardState, bool theAllowMatches) const;

  /// @brief Fill all empty holes in the Beghouled board with random seeds
  /// @param theBoardState The current Beghouled board state
  /// @param theAllowMatches If true, allow placements that create immediate matches
  void FillHoles(BeghouledBoardState *theBoardState, bool theAllowMatches) const;

  /// @brief Create plant entities from a new Beghouled board state
  /// @param theOldBoardState The previous board state
  /// @param theNewBoardState The new board state to create plants from
  void CreatePlants(BeghouledBoardState *theOldBoardState, BeghouledBoardState *theNewBoardState);

  /// @brief Initialize the starting Beghouled board with no initial matches
  void MakeStartBoard();

  /// @brief Populate the Beghouled board ensuring at least one valid move exists
  void PopulateBoard();

  /// @brief Check if there is at least one valid move available on the Beghouled board
  /// @param theBoardState The current Beghouled board state
  /// @return True if at least one valid move exists, false otherwise
  bool CheckForPossibleMoves(BeghouledBoardState *theBoardState) const;

  /// @brief Start a Beghouled drag operation
  /// @param x The screen X coordinate where the drag started
  /// @param y The screen Y coordinate where the drag started
  void DragStart(int x, int y);

  /// @brief Update a Beghouled plant position with animation
  /// @param thePlant The plant to update
  /// @return True if the plant is still moving, false otherwise
  bool UpdatePlant(Plant *thePlant);

  /// @brief Flash a Beghouled plant for visual feedback
  /// @param theFlashX The grid X to flash
  /// @param theFlashY The grid Y to flash
  /// @param theFromX The from grid X of the move
  /// @param theFromY The from grid Y of the move
  /// @param theToX The to grid X of the move
  /// @param theToY The to grid Y of the move
  void FlashPlant(int theFlashX, int theFlashY, int theFromX, int theFromY, int theToX, int theToY);

  /// @brief Flash plants when a twist move would create a match
  /// @param theBoardState The current Beghouled board state
  /// @param theGridX The grid X coordinate
  /// @param theGridY The grid Y coordinate
  /// @return True if a match would be created, false otherwise
  bool TwistFlashMatch(BeghouledBoardState *theBoardState, int theGridX, int theGridY);

  bool FlashFromBoardState(BeghouledBoardState *theBoardState, int theFromX, int theFromY, int theToX, int theToY);

  /// @brief Cancel all active match flashing on Beghouled plants
  void CancelMatchFlashing();

  /// @brief Flash a valid match on the Beghouled board for hint purposes
  void FlashAMatch();

  /// @brief Check if the Beghouled board has no possible moves and needs reshuffling
  void CheckStuckState();

  /// @brief Handle clicks on Beghouled seed packets (shuffle, crater, upgrades)
  /// @param theSeedPacket The seed packet that was clicked
  void PacketClicked(SeedPacket *theSeedPacket);

  /// @brief Shuffle all plants on the Beghouled board into new random positions
  void Shuffle();

  /// @brief Check if any craters remain on the Beghouled board
  /// @return True if at least one crater can be cleared, false otherwise
  bool CanClearCrater();

  void DragCancel() {
    mMouseCapture = false;
  }

  void Sync(SaveContext &theContext);

private:
  bool IsTwist();

  /// @brief Start the Beghouled plants falling animation
  /// @param theState The challenge state to set (falling or moving)
  void StartFalling(ChallengeState theState);
};
