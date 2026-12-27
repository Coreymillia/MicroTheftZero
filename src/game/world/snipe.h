#pragma once
// Active snipe-hunt targets, shared by gameplay and the renderer.
#include <stdint.h>

namespace world {

struct Snipe {
  float x, y;
  uint8_t variant;
  bool active;
};
Snipe snipes[SNIPE_ACTIVE];

}  // namespace world
