#pragma once

#include "Graphics.hpp"
#include "Point.hpp"
#include "Widget.hpp"

namespace Sexy {

class Image;

class CursorWidget : public Widget {
public:
  Image *mImage = nullptr;

  CursorWidget();

  void Draw(Graphics *g) override;
  void SetImage(Image *theImage);
  Point GetHotspot() const;
};

} // namespace Sexy
