#pragma once
// Snipe hunt: three hidden collectibles placed on walkable/drivable land,
// collected on foot or by car. Collection totals live in the profile stats.
#include "snipe.h"
#include "stats.h"
#include "platform/mtz_audio.h"

namespace world {

bool snipeSpotOk(float x, float y, float minPlayer, const Snipe *self) {
  if (!onMap((int)floorf(x), (int)floorf(y))) return false;
  if (closed(x, y) || wet(x, y)) return false;
  const float m = 0.10f;
  if (closed(x - m, y) || closed(x + m, y) || closed(x, y - m) || closed(x, y + m)) return false;
  if (wet(x - m, y) || wet(x + m, y) || wet(x, y - m) || wet(x, y + m)) return false;
  if (hypotf(x - me.x, y - me.y) < minPlayer) return false;
  for (auto &o : snipes) {
    if (!o.active || &o == self) continue;
    if (hypotf(o.x - x, o.y - y) < SNIPE_MIN_GAP) return false;
  }
  return true;
}

void spawnSnipe(Snipe &s) {
  s.active = false;
  for (int tries = 0; tries < 500; tries++) {
    const float x = 4.0f + ((rnd() >> 8) % 5600) / 100.0f;
    const float y = 4.0f + ((rnd() >> 8) % 5600) / 100.0f;
    if (!snipeSpotOk(x, y, SNIPE_MIN_PLAYER_DIST, &s)) continue;
    s.x = x;
    s.y = y;
    s.variant = (uint8_t)((rnd() >> 8) % SNIPE_VARIANTS);
    s.active = true;
    return;
  }
  for (int pass = 0; pass < 2; pass++) {
    const float minD = pass == 0 ? SNIPE_MIN_PLAYER_DIST : 0.7f;
    for (int gy = 4; gy < 60; gy += 2) for (int gx = 4; gx < 60; gx += 2) {
      const float x = gx + 0.5f, y = gy + 0.5f;
      if (!snipeSpotOk(x, y, minD, &s)) continue;
      s.x = x;
      s.y = y;
      s.variant = (uint8_t)((rnd() >> 8) % SNIPE_VARIANTS);
      s.active = true;
      return;
    }
  }
  s.x = 28.5f;
  s.y = 43.5f;
  s.variant = 0;
  s.active = true;
}

void placeSnipes() {
  for (auto &s : snipes) s = {};
  for (auto &s : snipes) spawnSnipe(s);
}

void updateSnipes(float dt) {
  (void)dt;
  Body car = {};
  car.x = me.x;
  car.y = me.y;
  car.c = cosf(me.h);
  car.s = sinf(me.h);
  for (auto &s : snipes) {
    if (!s.active) continue;
    const bool found = onFoot ? hypotf(foot.x - s.x, foot.y - s.y) < SNIPE_PICKUP_FOOT
                              : touches(car, s.x, s.y, SNIPE_PICKUP_CAR);
    if (!found) continue;
    stats::onSnipe(s.variant);
    mtz_audio::play(mtz_audio::Sfx::SNIPE);
    say("SNIPE FOUND!", 2.0f);
    spawnSnipe(s);
  }
}

}  // namespace world
