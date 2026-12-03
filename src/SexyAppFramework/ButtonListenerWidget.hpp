#pragma once

#include "ButtonListener.hpp"
#include "Widget.hpp"

namespace Sexy {

class ButtonListenerWidget : public Widget, public ButtonListener {
public:
  void ButtonPress(int /*theId*/) override {
  }
  void ButtonPress(int theId, int /*theClickCount*/) override {
    ButtonPress(theId);
  }
  void ButtonDepress(int /*theId*/) override {
  }
  void ButtonDownTick(int /*theId*/) override {
  }
  void ButtonMouseEnter(int /*theId*/) override {
  }
  void ButtonMouseLeave(int /*theId*/) override {
  }
  void ButtonMouseMove(int /*theId*/, int /*theX*/, int /*theY*/) override {
  }
};

} // namespace Sexy
