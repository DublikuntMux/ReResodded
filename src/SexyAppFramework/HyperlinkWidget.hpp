#pragma once

#include "ButtonWidget.hpp"
#include "Color.hpp"
#include "Graphics.hpp"

namespace Sexy {

class HyperlinkWidget : public ButtonWidget {
public:
  Color mColor;
  Color mOverColor;
  int mUnderlineSize = 1;
  int mUnderlineOffset = 3;

  HyperlinkWidget(int theId, ButtonListener *theButtonListener);

  void Draw(Graphics *g) override;
  void MouseEnter() override;
  void MouseLeave() override;
};

} // namespace Sexy
