#pragma once

#include "Color.hpp"
#include "Graphics.hpp"
#include "Rect.hpp"
#include "Widget.hpp"

namespace Sexy {

class CheckboxListener;
class Image;

class Checkbox : public Widget {
protected:
  CheckboxListener *mListener;

public:
  int mId;

  bool mChecked = false;

  Image *mUncheckedImage;
  Image *mCheckedImage;

  Rect mCheckedRect;
  Rect mUncheckedRect;

  Color mOutlineColor; // These are only used if no image is specified
  Color mBkgColor{80, 80, 80};
  Color mCheckColor{255, 255, 0};

  virtual void SetChecked(bool theChecked, bool theTellListener);
  virtual bool IsChecked();

  void MouseDown(int x, int y, int theClickCount) override {
    Widget::MouseDown(x, y, theClickCount);
  }
  void MouseDown(int x, int y, int theBtnNum, int theClickCount) override;
  void Draw(Graphics *g) override;

  Checkbox(Image *theUncheckedImage, Image *theCheckedImage, int theId, CheckboxListener *theCheckboxListener);
};

} // namespace Sexy
