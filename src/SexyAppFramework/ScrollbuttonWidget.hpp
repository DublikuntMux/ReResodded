#pragma once

#include "ButtonWidget.hpp"
#include "Graphics.hpp"

namespace Sexy {

class ButtonListener;

class ScrollbuttonWidget : public ButtonWidget {
public:
  bool mHorizontal = false;

  // mType is a new way of doing things (1 = up, 2 = down, 3 = left, 4 = right).
  // This overrides mHorizontal and mId.
  int mType;

  ScrollbuttonWidget(int theId, ButtonListener *theButtonListener, int theType = 0);

  void Draw(Graphics *g) override;
};

} // namespace Sexy
