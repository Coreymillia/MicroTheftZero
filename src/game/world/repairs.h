#pragma once
// Spawn and collect random repair kits on walkable/drivable land.
#include "repair.h"
#include "platform/mtz_audio.h"

namespace world {

char repairSpeech[40];

bool repairKitSpotOk(float x, float y, const RepairKit *self) {
  if (!onMap((int)floorf(x), (int)floorf(y))) return false;
  if (closed(x, y) || wet(x, y)) return false;
  const float m = 0.10f;
  if (closed(x - m, y) || closed(x + m, y) || closed(x, y - m) || closed(x, y + m)) return false;
  if (wet(x - m, y) || wet(x + m, y) || wet(x, y - m) || wet(x, y + m)) return false;
  if (hypotf(x - me.x, y - me.y) < REPAIR_KIT_MIN_PLAYER_DIST) return false;
  for (int i = 0; i < SERVICE_PAD_COUNT; i++)
    if (hypotf(x - servicePads[i].x, y - servicePads[i].y) < 1.2f) return false;
  for (auto &o : repairKits) {
    if (!o.active || &o == self) continue;
    if (hypotf(o.x - x, o.y - y) < REPAIR_KIT_MIN_GAP) return false;
  }
  return true;
}

void spawnRepairKit(RepairKit &k) {
  k.active = false;
  for (int tries = 0; tries < 500; tries++) {
    const float x = 4.0f + ((rnd() >> 8) % 5600) / 100.0f;
    const float y = 4.0f + ((rnd() >> 8) % 5600) / 100.0f;
    if (!repairKitSpotOk(x, y, &k)) continue;
    k.x = x;
    k.y = y;
    k.active = true;
    return;
  }
  for (int pass = 0; pass < 2; pass++) {
    const float minD = pass == 0 ? REPAIR_KIT_MIN_PLAYER_DIST : 0.7f;
    for (int gy = 4; gy < 60; gy += 2) for (int gx = 4; gx < 60; gx += 2) {
      const float x = gx + 0.5f, y = gy + 0.5f;
      if (!repairKitSpotOk(x, y, &k)) continue;
      if (pass > 0 && hypotf(x - me.x, y - me.y) < minD) continue;
      k.x = x;
      k.y = y;
      k.active = true;
      return;
    }
  }
  k.x = 30.5f;
  k.y = 43.5f;
  k.active = true;
}

void placeRepairKits() {
  for (auto &k : repairKits) k = {};
  for (auto &k : repairKits) spawnRepairKit(k);
}

void updateRepairKits(float dt) {
  (void)dt;
  if (heroHealth >= HERO_HEALTH_MAX - 0.01f) return;
  Body car = {};
  car.x = me.x;
  car.y = me.y;
  car.c = cosf(me.h);
  car.s = sinf(me.h);
  for (auto &k : repairKits) {
    if (!k.active) continue;
    bool found = false;
    if (!onFoot && meHero) found = touches(car, k.x, k.y, SNIPE_PICKUP_CAR);
    else if (onFoot) found = hypotf(foot.x - k.x, foot.y - k.y) < SNIPE_PICKUP_FOOT;
    if (!found) continue;
    heroHealth = min(HERO_HEALTH_MAX, heroHealth + HERO_REPAIR_PICKUP);
    mtz_audio::play(mtz_audio::Sfx::REPAIR);
    snprintf(repairSpeech, sizeof repairSpeech, "CAR REPAIRED +%d", (int)HERO_REPAIR_PICKUP);
    say(repairSpeech, 2.2f);
    spawnRepairKit(k);
  }
}

}  // namespace world
