#pragma once
// Drive-in service pads where the hero car can be repaired, painted and upgraded
// from a small inline prompt without opening a full venue screen.
#include <stdint.h>

namespace world {

struct ServicePad {
  float x, y;
};
const int SERVICE_PAD_COUNT = 4;
// Park / plaza centres, off the main road and away from the beach.
ServicePad servicePads[SERVICE_PAD_COUNT] = {
  {18.5f, 38.5f},   // central park
  {38.5f, 50.5f},   // Harbor plaza
  {42.5f, 14.5f},   // north-east park
  {22.5f, 14.5f},   // north-west park
};
uint8_t serviceOption = 0;

}  // namespace world
