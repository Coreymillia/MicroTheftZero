#pragma once
// Random repair-kit pickups that restore a chunk of hero-car durability.
#include <stdint.h>

namespace world {

struct RepairKit {
  float x, y;
  bool active;
};
RepairKit repairKits[REPAIR_KITS];

}  // namespace world
