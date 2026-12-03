#pragma once

#include "Common/ConstEnums.hpp"

class Zombie;

// What a class can see and change while its zombie is initialized.
struct ZombieSetup {
  Zombie *mParentZombie = nullptr;
  RenderLayer mRenderLayer = RenderLayer::RENDER_LAYER_ZOMBIE;
  int mRenderOffset = 4;
  // The zombie died during setup and must not be initialized further.
  bool mCancelled = false;
};
