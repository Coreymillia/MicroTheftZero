#pragma once
// Beach props: umbrellas, chairs, towels and balls are put on the dry sand
// from the map seed. Walking into them on foot pushes them around (the ball
// gets kicked). They are kept in a few live slots near the player.
#include "island.h"

namespace world {

enum BeachKind : uint8_t { B_UMBRELLA, B_CHAIR, B_TOWEL, B_BALL };

struct BeachProp {
  float x, y, vx, vy, rot, spin;
  uint8_t kind;
  int key;
  bool active;
};
const int BEACH_MAX = 24;
BeachProp beachProps[BEACH_MAX];
uint8_t beachGone[MAP * MAP / 8];

void placeBeach() {
  memset(beachGone, 0, sizeof beachGone);
  for (auto &p : beachProps) p = {};
}

void clearBeachProp(int i) {
  if (i < 0 || i >= BEACH_MAX) return;
  if (beachProps[i].active && beachProps[i].key >= 0) setBit(beachGone, beachProps[i].key, false);
  beachProps[i] = {};
}

bool trySpawnBeachProp(int cx, int cy) {
  const int ck = cellAt(cx, cy);
  if (ck != SANDY && ck != COAST) return false;
  const int key = cy * MAP + cx;
  if (isSet(beachGone, key)) return false;
  const uint32_t h = hash(key + 8080);
  if ((h % 100) >= 55) return false;   // just over half of the beach cells have something
  const float x = cx + 0.18f + ((h >> 8) & 255) / 255.0f * 0.64f;
  const float y = cy + 0.18f + ((h >> 16) & 255) / 255.0f * 0.64f;
  if (closed(x, y) || wet(x, y) || greenAt(x, y) >= 0 || shoreAt(x, y) < 0.45f) return false;
  int slot = -1;
  float far = -1;
  for (int i = 0; i < BEACH_MAX; i++) {
    if (!beachProps[i].active) { slot = i; break; }
    const float d = fabsf(beachProps[i].x - me.x) + fabsf(beachProps[i].y - me.y);
    if (d > far) { far = d; slot = i; }
  }
  if (slot < 0) return false;
  if (beachProps[slot].active) clearBeachProp(slot);
  const int r = (h >> 24) % 100;
  const uint8_t kind = r < 28 ? B_UMBRELLA : r < 62 ? B_CHAIR : r < 87 ? B_TOWEL : B_BALL;
  BeachProp &p = beachProps[slot];
  p = {};
  p.x = x; p.y = y;
  p.kind = kind;
  p.key = key;
  p.rot = ((h >> 4) & 255) * FULL_TURN / 256;
  p.active = true;
  setBit(beachGone, key, true);
  return true;
}

// Move spawned props, push them with the walker, and keep the nearby beach
// populated.
void moveBeach(float dt) {
  const int px = (int)floorf(me.x), py = (int)floorf(me.y);
  for (int cy = py - 5; cy <= py + 5; cy++) for (int cx = px - 5; cx <= px + 5; cx++) {
    if (!onMap(cx, cy)) continue;
    trySpawnBeachProp(cx, cy);
  }
  for (int i = 0; i < BEACH_MAX; i++) {
    BeachProp &p = beachProps[i];
    if (!p.active) continue;
    const float speed = hypotf(p.vx, p.vy);
    if (speed > 0.001f) {
      const float k = p.kind == B_BALL ? max(0.0f, 1 - 1.3f * dt) : max(0.0f, 1 - 4.5f * dt);
      p.vx *= k;
      p.vy *= k;
      const float nx = p.x + p.vx * dt, ny = p.y + p.vy * dt;
      if (!closed(nx, ny) && !wet(nx, ny) && greenAt(nx, ny) < 0) {
        p.x = nx;
        p.y = ny;
      } else {
        p.vx = -p.vx * 0.35f;
        p.vy = -p.vy * 0.35f;
      }
      p.rot += p.spin * dt;
      p.spin *= max(0.0f, 1 - 2.5f * dt);
    }
    if (onFoot && grabTarget < 0 && !foot.down) {
      const float dx = p.x - foot.x, dy = p.y - foot.y;
      const float d = hypotf(dx, dy);
      const float reach = p.kind == B_TOWEL ? 0.22f : p.kind == B_BALL ? 0.12f : 0.17f;
      if (d < reach && p.kind != B_TOWEL) {
        const float nx = d > 1e-4f ? dx / d : cosf(foot.h);
        const float ny = d > 1e-4f ? dy / d : sinf(foot.h);
        p.x = foot.x + nx * reach;
        p.y = foot.y + ny * reach;
        const float push = p.kind == B_BALL ? 1.8f : 0.9f;
        p.vx += nx * (0.35f + fabsf(foot.v)) * push + cosf(foot.h) * foot.v * 0.6f;
        p.vy += ny * (0.35f + fabsf(foot.v)) * push + sinf(foot.h) * foot.v * 0.6f;
        p.spin += (p.kind == B_BALL ? 5.0f : 1.4f) * (nx * sinf(foot.h) - ny * cosf(foot.h));
      }
    }
  }
}

}  // namespace world
