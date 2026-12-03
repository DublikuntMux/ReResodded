#pragma once

#include "Graphics.hpp"
#include "Image.hpp"
#include "Widget.hpp"

namespace Sexy {

class SliderListener;

class Slider : public Widget {
public:
  SliderListener *mListener;
  double mVal = 0.0;
  int mId;
  Image *mTrackImage;
  Image *mThumbImage;

  bool mDragging = false;
  int mRelX;
  int mRelY;

  bool mHorizontal = true;

  Slider(Image *theTrackImage, Image *theThumbImage, int theId, SliderListener *theListener);

  virtual void SetValue(double theValue);

  virtual bool HasTransparencies();
  void Draw(Graphics *g) override;

  void MouseMove(int x, int y) override;
  void MouseDown(int x, int y, int theClickCount) override;
  void MouseDrag(int x, int y) override;
  void MouseUp(int x, int y) override;
  void MouseLeave() override;
};

} // namespace Sexy
