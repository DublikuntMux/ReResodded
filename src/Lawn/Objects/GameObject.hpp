#pragma once

#include <concepts>

#include "Common/ConstEnums.hpp"
#include "Common/ObjectType.hpp"
#include "SexyAppFramework/Graphics.hpp"

class SaveContext;

class LawnApp;
class Board;

class GameObject {
public:
  LawnApp *mApp;
  Board *mBoard;
  int mX = 0;
  int mY = 0;
  int mWidth = 0;
  int mHeight = 0;
  bool mVisible = true;
  int mRow = -1;
  unsigned int mPoolId = 0;
  int mRenderOrder = static_cast<int>(RenderLayer::RENDER_LAYER_TOP);

  GameObject();
  virtual ~GameObject() = default;
  // Is it of a class or of one that derives from it?
  template <std::derived_from<GameObject> T>
  bool Is() const {
    return IsOfClass(GetClassId<T>());
  }

  // Null if it is not
  template <std::derived_from<GameObject> T>
  T *As() {
    return Is<T>() ? static_cast<T *>(this) : nullptr;
  }

  /// @brief Begin the drawing a GameObject by translating the Graphics object by it's X and Y values
  /// @return True if it began to draw it, False if it was invisible
  bool BeginDraw(Sexy::Graphics *g) const;
  /// @brief End the drawing a GameObject by translating the Graphics object by the negative of it's X and Y values
  void EndDraw(Sexy::Graphics *g) const;
  /// @brief Move the origin of the Graphics object to the GameObject
  void MakeParentGraphicsFrame(Sexy::Graphics *g) const;

protected:
  void SyncBase(SaveContext &theContext);

  // Implemented by ClassOf
  virtual bool IsOfClass(ClassId theClass) const;
};
