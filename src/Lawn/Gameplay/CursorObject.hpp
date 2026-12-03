#pragma once

#include "Common/ConstEnums.hpp"
#include "Objects/GameObject.hpp"
#include "Objects/PlantType.hpp"
#include "SexyAppFramework/Graphics.hpp"

class PottedPlant;
class SaveContext;

class CursorObject : public GameObject {
public:
  int mSeedBankIndex = -1;
  SeedType mType;
  SeedType mImitaterType;
  CursorType mCursorType = CursorType::CURSOR_TYPE_NORMAL;
  CoinID mCoinID = CoinID::COINID_NULL;
  PlantID mGlovePlantID = PlantID::PLANTID_NULL;
  PlantID mDuplicatorPlantID = PlantID::PLANTID_NULL;
  PlantID mCobCannonPlantID = PlantID::PLANTID_NULL;
  int mHammerDownCounter = 0;
  ReanimationID mReanimCursorID = ReanimationID::REANIMATIONID_NULL;

  CursorObject();

  /// @brief Update the object
  void Update();
  /// @brief Draw the object
  void Draw(Sexy::Graphics *g);
  /// @brief Destroy the object, it can't be used after this
  void Die();

  void Sync(SaveContext &theContext);

private:
  void DrawWheelbarrow(Sexy::Graphics *g);
  void DrawPottedPlant(Sexy::Graphics *g, PottedPlant *thePottedPlant);
  void DrawSeed(Sexy::Graphics *g);
};

class CursorPreview : public GameObject {
public:
  int mGridX = 0;
  int mGridY = 0;

  CursorPreview();

  /// @brief Update the preview
  void Update();
  /// @brief Draw the preview
  void Draw(Sexy::Graphics *g);

  void Sync(SaveContext &theContext);
};
