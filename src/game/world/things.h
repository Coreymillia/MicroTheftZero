#pragma once
// Everything that stands or moves in the scene, drawn from far to near.
#include "shapes.h"
#include "traffic.h"
#include "people.h"
#include "coins.h"

namespace world {

// ---------- People ----------------------------------------------------------------------
// A flat picture, seen from the front, the back or the side. Lying people are the
// same picture turned by 90 degrees. k: px per cell, 24.8.
HOT void drawPerson(const Person &p, int32_t x, int32_t z, int32_t k) {
  const int base = HORIZON + (CAMH16 / 16 - (int)(p.up * 4096)) * F / z + 1, ground = groundRowAt(z) + 1, z8 = z >> 4;
  const int high = max<int>(2, (k * 121 / 1000 + 128) >> 8), wide = max<int>(2, high * P_W / P_H);   // 0.121 cells high
  const int sx = W / 2 + x * F / z;
  const bool lies = p.mood == LIES;
  int frame, flip = 0;
  if (lies) {
    frame = P_OUT;
    flip = p.vx * eye.s - p.vy * eye.c > 0;
  } else {   // where the person walks to, as the camera sees it
    const P2 d = unit(p.dir);
    const int32_t c = (int)d.x, s = (int)d.y, fz = c * eye.C + s * eye.S, fx = s * eye.C - c * eye.S;
    const int32_t along = (fx >> 6) * (x >> 4) + (fz >> 6) * (z >> 4), across = (fx >> 6) * (z >> 4) - (fz >> 6) * (x >> 4);
    const int step = p.mood == JUMPS ? 1 : (int)(p.walked * 40) & 3;   // a step is 1/40 cell
    if (abs(along) >= abs(across)) {
      frame = (along > 0 ? P_BACK : P_FRONT) + (step == 1 ? 1 : step == 3 ? 2 : 0);
    } else {
      frame = P_SIDE + (step & 1);
      flip = across < 0;
    }
  }
  const uint8_t *art = P_ART[p.who][frame], *pal = P_PAL[p.who];
  const int w = lies ? high : wide, h = lies ? wide : high, x0 = sx - w / 2, y0 = base - h + (lies ? h / 6 : 0);
  const int ya = max(0, y0), yb = min(H, y0 + h);
  if (high > 7) {   // shadow
    const int r = max(1, w * 3 / 8);
    rect(sx - r, max(0, ground - 1), sx + r, ground + high / 14, C_BLACK, z8);
  }
  const int columns = lies ? P_H : P_W, rows = lies ? P_W : P_H;
  const uint32_t stepU = (columns << 16) / w, stepV = (rows << 16) / h;
  for (int i = 0; i < w; i++) {
    const int X = x0 + i;
    if (X < 0 || X >= W || wallZ[X] <= z8) continue;
    int u = (i * stepU + stepU / 2) >> 16;
    if (flip) u = columns - 1 - u;
    uint32_t v = (ya - y0) * stepV + stepV / 2;
    uint8_t *q = fb + ya * W + X;
    for (int y = ya; y < yb; y++, q += W, v += stepV) {
      const int a = lies ? v >> 16 : u, b = lies ? u : v >> 16;   // column and row in the picture
      const int c = art[b * (P_W / 2) + a / 2] >> (a & 1) * 4 & 15;
      if (c) *q = pal[c];
    }
  }
  if (lies && p.up == 0 && high > 8) {   // stars turn around the head
    static const int8_t OFF[9] = {-4, -3, -1, 2, 4, 4, 2, -1, -3};
    const int hx = flip ? sx + w / 4 : sx - w / 4, phase = (int)(p.t * 9);
    for (int s = 0; s < 3; s++) {
      const int a = (phase + s * 3) % 9, px = hx + OFF[a] * high / 14, py = y0 - 3 + (a > 4 ? 1 : 0);
      rect(px, py, px + 2, py + 2, C_YEL, z8);
    }
  }
}

// The player on foot: the same picture as the people, with its own character.
HOT void drawFoot(int32_t x, int32_t z, int32_t k) {
  Person p = {};
  p.x = foot.x;
  p.y = foot.y;
  p.up = foot.up;
  p.vx = foot.vx;
  p.vy = foot.vy;
  p.mood = foot.down ? LIES : WALKS;
  p.who = foot.who;
  p.dir = foot.dir;
  p.walked = foot.walked;
  p.t = foot.downT;
  drawPerson(p, x, z, k);
}

// ---------- Coins -----------------------------------------------------------------------
// One coin, standing and spinning; r: its radius in px, turn: 0..255, how far it is
// turned (255 = facing you).
HOT void drawSpinning(int cx, int cy, int r, int turn, int z8) {
  const int rx = max(1, r * (70 + turn * 186 / 255) >> 8);
  if (r < 3) {
    rect(cx - rx, cy - r, cx + rx, cy + r, C_YEL, z8);
    return;
  }
  disc(cx, cy, rx + 1, r + 1, C_BLACK, z8);
  disc(cx, cy, rx, r, C_GOLD, z8);
  const int b = max(1, r / 5), line = max(1, rx / 8);
  if (rx <= b + 1) return;
  disc(cx, cy, rx - b, r - b, C_YEL, z8);
  rect(cx - line, cy - r / 2, cx + line, cy + r / 2 + 1, C_GOLD, z8);
  if (r > 5) rect(cx - rx / 2 - 1, cy - r / 2, cx - rx / 2 + 1, cy, C_GOLDL, z8);
}
int coinTurn(int phase) { return abs((int)(cosf(me.t * 5 + phase) * 255)); }

HOT void drawStack(int cx, int base, int r, int n, int z8) {   // coins lying on top of each other
  static const int8_t OFF[5] = {0, 1, -1, 1, 0};               // not perfectly straight
  const int ry = max(1, r * 90 >> 8), high = max(1, r * 100 >> 8);
  if (r < 3) {
    rect(cx - r, base - 1 - n * high, cx + r, base, C_YEL, z8);
    return;
  }
  for (int i = 0; i < n; i++) disc(cx + OFF[i] * r / 8, base - ry - i * high, r + 1, ry + 1, C_BLACK, z8);
  disc(cx + OFF[n - 1] * r / 8, base - ry - n * high, r + 1, ry + 1, C_BLACK, z8);
  for (int i = 0; i < n; i++) {
    const int x = cx + OFF[i] * r / 8, y = base - ry - i * high;
    for (int k = 0; k < high; k++) disc(x, y - k, r, ry, i && !k && high > 2 ? C_BLACK : C_GOLD, z8);   // a line between two coins
    disc(x, y - high, r, ry, C_YEL, z8);
    if (i < n - 1 || r <= 4) continue;
    disc(x, y - high, r * 5 / 8, max(1, ry * 5 / 8), C_GOLD, z8);
    disc(x, y - high, r * 4 / 8, max(1, ry * 4 / 8), C_YEL, z8);
  }
}

// ---------- From far to near -------------------------------------------------------------
enum Kind : uint8_t { T_PALM, T_LAMP, T_CAR, T_BODY, T_FALLEN, T_PERSON, T_COIN, T_DROP, T_ME, T_FOOT, T_DOOR, T_BEACH };
struct Thing {
  int32_t z, x, wx, wy;    // as the camera sees it, and its place in 1/4096 cell
  Kind kind;
  uint8_t idx;
  int16_t c, s;            // where it points to, 2.14
};
const int MOST_THINGS = 110;
Thing things[MOST_THINGS];
uint8_t farFirst[MOST_THINGS];
int thingCount = 0;

// Adds a thing if the camera can see it. `spare`: how much larger it is than others.
void addThing(int32_t wx, int32_t wy, Kind kind, uint8_t idx = 0, int c = 0, int s = 0, int32_t spare = 0) {
  if (abs(wx - eye.X) > 40000 || abs(wy - eye.Y) > 40000) return;   // too far for the whole-number math
  int32_t x, z;
  toView(wx, wy, x, z);
  const int halfWidth = (int)((int64_t)z * W / (2 * F));
  if (z < 820 - spare || z > 26600 || thingCount >= MOST_THINGS || abs(x) > halfWidth + 1430 + spare) return;
  int i = thingCount;
  for (; i > 0 && things[farFirst[i - 1]].z < z; i--) farFirst[i] = farFirst[i - 1];
  farFirst[i] = thingCount;
  things[thingCount++] = {z, x, wx, wy, kind, idx, (int16_t)c, (int16_t)s};
}
inline void addAt(float x, float y, Kind kind, uint8_t idx) { addThing((int32_t)(x * 4096), (int32_t)(y * 4096), kind, idx); }

void addRoadside() {   // what stands and lies around a point ahead of the camera
  const int R = 5, ex = (int)floorf(eye.x + eye.c * 3.5f), ey = (int)floorf(eye.y + eye.s * 3.5f);
  for (int cy = ey - R; cy <= ey + R; cy++) for (int cx = ex - R; cx <= ex + R; cx++) {
    if (!hasThings(cx, cy)) continue;
    int32_t x, z;
    toView(cx * 4096 + 2048, cy * 4096 + 2048, x, z);
    const int roadsideHalf = (int)((int64_t)max<int32_t>(z, 0) * W / (2 * F));
    if (z < -2048 || z > 28800 || abs(x) > roadsideHalf + 4600) continue;
    int32_t coinX, coinY;
    int key;
    if (coinAt(cx, cy, coinX, coinY, key)) addThing(coinX, coinY, T_COIN, key & 7);
    for (int k = 0; k < 2; k++) {   // both sides of the street
      const Roadside r = roadside(cx, cy, k);
      if (r.post) addThing(r.postX, r.postY, r.lamp ? T_LAMP : T_PALM);
      if (r.car) addThing(r.carX, r.carY, T_CAR, r.paint, r.c * 16384, r.s * 16384);
    }
  }
}

// Beach props: umbrella, chair, towel or ball.
HOT void drawBeachProp(const BeachProp &p, int32_t k, int sx, int base, int z8) {
  if (!p.active) return;
  const int up = max<int>(2, (k * 150 / 1000 + 128) >> 8);
  switch (p.kind) {
    case B_UMBRELLA: {
      const int h = max<int>(4, (k * 230 / 1000 + 128) >> 8);
      const int pw = max<int>(1, h / 18);
      rect(sx - pw, base - h, sx + pw, base, C_POLE, z8);
      const int rx = max<int>(2, h * 7 / 10), ry = max<int>(1, h / 5);
      const uint8_t col1 = (p.key & 1) ? C_TAIL : C_YEL;
      const uint8_t col2 = (p.key & 1) ? C_YEL : C_WHITE;
      disc(sx, base - h, rx, ry, col1, z8);
      disc(sx, base - h - 1, rx * 2 / 3, ry, col2, z8);
      disc(sx, base - h - 2, rx / 3, max<int>(1, ry / 2), col1, z8);
      break;
    }
    case B_CHAIR: {
      const int h = max<int>(3, up / 2), w = max<int>(2, up * 2 / 3);
      const uint8_t col = (p.key & 2) ? C_MINT : C_BLUE;
      rect(sx - w, base - h, sx + w, base - h / 3, col, z8);
      rect(sx - w, base - h - h / 2, sx - w + max<int>(1, w / 3), base - h / 2, C_WHITE, z8);
      rect(sx - w, base - h / 3, sx - w + 1, base, C_POLE, z8);
      rect(sx + w - 1, base - h / 3, sx + w, base, C_POLE, z8);
      break;
    }
    case B_TOWEL: {
      const int w = max<int>(3, (k * 90 / 1000 + 128) >> 8);
      const int h = max<int>(1, (k * 20 / 1000 + 128) >> 8);
      const uint8_t col = (p.key & 2) ? C_PINK : C_LILAC;
      disc(sx, base - h, w, h, col, z8);
      disc(sx, base - h, w * 2 / 3, max<int>(1, h / 2), C_WHITE, z8);
      break;
    }
    case B_BALL: {
      const int r = max<int>(2, (k * 38 / 1000 + 128) >> 8);
      disc(sx, base - r, r, r, C_YEL, z8);
      disc(sx - r / 3, base - r - r / 4, max<int>(1, r / 3), max<int>(1, r / 3), C_TAIL, z8);
      disc(sx + r / 3, base - r + r / 4, max<int>(1, r / 3), max<int>(1, r / 3), C_BLUE, z8);
      break;
    }
  }
}

// A standing sign at a venue doorway, so the door is easy to spot from the street.
void drawDoorSign(const Thing &t, int32_t k, int sx, int base, int z8) {
  const int hh = max<int>(7, (k * 200 / 1000 + 128) >> 8);
  const int ww = max<int>(5, hh * 2 / 3);
  const int x0 = sx - ww / 2, y0 = base - hh;
  rect(x0 - 1, y0 - 1, x0 + ww + 1, base + 1, C_BLACK, z8);
  if (t.idx == V_ARCADE) {
    rect(x0, y0, x0 + ww, base, C_GLASS, z8);
    const int q = max<int>(2, ww / 2);
    rect(x0 + 1, y0 + 1, x0 + q, y0 + q, C_SIREN, z8);
    rect(x0 + q, y0 + 1, x0 + ww - 1, y0 + q, C_YEL, z8);
    rect(x0 + 1, y0 + q, x0 + q, base - 1, C_PINK, z8);
    rect(x0 + q, y0 + q, x0 + ww - 1, base - 1, C_MINT, z8);
  } else if (t.idx == V_PAINT) {
    const int third = max<int>(1, ww / 3);
    rect(x0, y0, x0 + third, base, C_PINK, z8);
    rect(x0 + third, y0, x0 + 2 * third, base, C_BLUE, z8);
    rect(x0 + 2 * third, y0, x0 + ww, base, C_YEL, z8);
  } else if (t.idx == V_DINER) {
    rect(x0, y0, x0 + ww, base, C_YEL, z8);
    rect(x0, y0, x0 + ww, y0 + max<int>(2, hh / 3), C_TAIL, z8);
    rect(x0 + ww / 4, y0 + hh / 2, x0 + ww * 3 / 4, base - 1, C_WHITE, z8);
  } else if (t.idx == V_IMPOUND) {
    rect(x0, y0, x0 + ww, base, C_BLUE, z8);
    rect(x0 + 1, y0 + hh / 2, x0 + ww - 1, y0 + hh * 3 / 4, C_WHITE, z8);
    rect(x0 + 1, y0 + hh * 3 / 4, x0 + 2, base, C_BLACK, z8);
    rect(x0 + ww - 2, y0 + hh * 3 / 4, x0 + ww - 1, base, C_BLACK, z8);
  } else if (t.idx == V_SAFE) {
    rect(x0, y0, x0 + ww, base, C_WHITE, z8);
    rect(x0, y0, x0 + ww, y0 + max<int>(2, hh / 3), C_MINT, z8);
    rect(x0 + ww / 2 - 1, y0 + hh / 2, x0 + ww / 2 + 1, base, C_GLASS, z8);
  }
}

// A small mark over a driver who has noticed the walker: one yellow bar for
// nervous, two red bars for aggressive.
void drawDriverMark(const Body *b, int sx, int base, int32_t k, int z8) {
  if (!b || !onFoot || !b->alert || b->driver == POLITE) return;
  const int high = max<int>(3, (k * 170 / 1000 + 128) >> 8);
  const int y = base - high;
  const uint8_t col = b->driver == AGGRESSIVE ? C_TAIL : C_YEL;
  const int n = b->driver == AGGRESSIVE ? 2 : 1, w = n * 4 - 1;
  rect(sx - w / 2 - 1, y - 1, sx + w / 2 + 2, y + 11, C_BLACK, z8);
  for (int i = 0; i < n; i++) {
    const int x = sx - w / 2 + i * 4;
    rect(x, y, x + 2, y + 6, col, z8);
    rect(x, y + 8, x + 2, y + 10, col, z8);
  }
}

// A car that is not the player's. Far away it is a colored box.
void drawOther(const Thing &t, int32_t k, int sx, int base, int z8) {
  const Body *b = t.kind == T_BODY ? &bodies[t.idx] : nullptr;
  const Paint &paint = PAINTS[b ? b->paint : t.idx];
  const bool police = b && b->paint == COPCAR, siren = police && b->mode == CHASES;
  if (k >= 8500) {
    drawCar(t.wx, t.wy, t.c, t.s, paint, {b && b->mode == DRIVES && b->brake, police, siren});
    drawDriverMark(b, sx, base, k, z8);
    return;
  }
  const int half = max<int>(1, k * 18 >> 16), top = base - (k * 26 >> 16) - 1;
  rect(sx - half, top, sx + half + 1, base, paint.body, z8);
  if (siren) {
    const bool left = blink();
    rect(left ? sx - half : sx, top - 2, left ? sx + 1 : sx + half + 1, top, left ? C_TAIL : C_SIREN, z8);
  }
  drawDriverMark(b, sx, base, k, z8);
}

HOT void drawThing(const Thing &t) {
  if (t.kind == T_FALLEN) {
    drawFallen(fallen[t.idx]);
    return;
  }
  const int32_t k = (F << 20) / t.z;   // px per cell, 24.8
  const int sx = W / 2 + t.x * F / t.z, base = groundRowAt(t.z) + 1, z8 = t.z >> 4;
  const int coinR = max<int>(1, k * 11 >> 16);   // 0.086 cells wide
  switch (t.kind) {
    case T_PALM: drawPalm(sx, base, k, z8, t.z > 8192 ? C_PALMF : C_PALM); break;
    case T_LAMP: drawLamp(sx, base, k, z8); break;
    case T_PERSON: drawPerson(people[t.idx], t.x, t.z, k); break;
    case T_FOOT: drawFoot(t.x, t.z, k); break;
    case T_DOOR: drawDoorSign(t, k, sx, base, z8); break;
    case T_BEACH: drawBeachProp(beachProps[t.idx], k, sx, base, z8); break;
    case T_COIN:
      disc(sx, base - 1, max(1, coinR * 3 / 4), max(1, coinR / 5), C_BLACK, z8);
      drawSpinning(sx, base - (k * 15 >> 16) - coinR / 2, coinR, coinTurn(t.idx), z8);
      break;
    case T_DROP: {
      const Drop &d = drops[t.idx];   // blinks before it goes
      if (d.t < DROP_SECONDS - 4 || (int)(d.t * 6) & 1) drawStack(sx, base - (int)(d.up * 4096) * F / t.z, coinR, d.n, z8);
      break;
    }
    case T_ME: drawCar(t.wx, t.wy, t.c, t.s, PAINTS[mePaint], {braking}); break;
    default: drawOther(t, k, sx, base, z8);
  }
}

void drawThings() {
  thingCount = 0;
  addRoadside();
  for (int i = 0; i < BODIES; i++) {
    const Body &b = bodies[i];
    if (b.mode) addThing((int32_t)(b.x * 4096), (int32_t)(b.y * 4096), T_BODY, i, (int)(b.c * 16384), (int)(b.s * 16384));
  }
  for (int i = 0; i < FALLEN; i++) if (fallen[i].used) {
    const Fallen &f = fallen[i];
    const float mid = f.a > 0.5f ? 0.25f : 0;   // lying: its middle
    addThing((int32_t)((f.x + f.dx * mid) * 4096), (int32_t)((f.y + f.dy * mid) * 4096), T_FALLEN, i, 0, 0, 1000);
  }
  for (int i = 0; i < WALKERS; i++) if (people[i].mood) addAt(people[i].x, people[i].y, T_PERSON, i);
  for (int i = 0; i < DROPS; i++) if (drops[i].n) addAt(drops[i].x, drops[i].y, T_DROP, i);
  for (int i = 0; i < venueCount; i++)
    addThing((int32_t)(venues[i].x * 4096), (int32_t)(venues[i].y * 4096), T_DOOR, venues[i].kind, 0, 0, 700);
  for (int i = 0; i < BEACH_MAX; i++)
    if (beachProps[i].active)
      addThing((int32_t)(beachProps[i].x * 4096), (int32_t)(beachProps[i].y * 4096), T_BEACH, i, 0, 0, 250);
  if (onFoot)
    addThing((int32_t)(foot.x * 4096), (int32_t)(foot.y * 4096), T_FOOT, 0, 0, 0, 400);
  else
    addThing((int32_t)(me.x * 4096), (int32_t)(me.y * 4096), T_ME, 0, (int)(cosf(me.h) * 16384), (int)(sinf(me.h) * 16384), 400);
  for (int i = 0; i < thingCount; i++) drawThing(things[farFirst[i]]);
}

// ---------- Rain ----------------------------------------------------------------------------
void drawRain() {   // slanted lines that fall, and drops that splash on the ground
  const int n = (int)rainNow * 80 / 255, slant = (int)(me.turn * 2);
  if (!n) return;
  const uint32_t ms = (uint32_t)(me.t * 1000);
  auto dot = [](int x, int y) { if ((unsigned)x < (unsigned)W && (unsigned)y < (unsigned)H) fb[y * W + x] = C_RAIN; };
  for (int i = 0; i < n; i++) {
    const uint32_t h = hash(i * 7 + 3), y0 = (h >> 8) + ms * (330 + (h & 127)) / 1000;
    const int len = 7 + (h >> 20 & 7), x = (int)(hash(i + y0 / 260 * 97) % (W - 8)), top = (int)(y0 % (H + 20)) - 14;
    for (int k = 0; k < len; k++) dot(x - k * (3 + slant) / 8, top + k);
  }
  for (int i = 0; i < n / 2; i++) {
    const uint32_t h = hash(i * 31 + ms / 110 * 977);
    const int y = HORIZON + 14 + (int)((h >> 8) % max(1, H - HORIZON - 16)), x = 3 + (int)(h % max(1, W - 8));
    if (y <= wallEnd[x] || y >= H - 1) continue;
    dot(x - 2, y);
    dot(x + 2, y);
    if (y <= HORIZON + 50) continue;
    dot(x - 3, y - 1);
    dot(x + 3, y - 1);
  }
}

}  // namespace world
