#pragma once

#include "ButtonWidget.hpp"
#include "Graphics.hpp"

namespace Sexy {

class DialogButton : public ButtonWidget {
public:
  Image *mComponentImage;
  int mTranslateX, mTranslateY;
  int mTextOffsetX, mTextOffsetY;

  DialogButton(Image *theComponentImage, int theId, ButtonListener *theListener);

  void Draw(Graphics *g) override;
};

} // namespace Sexy
