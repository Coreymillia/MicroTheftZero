#pragma once
// The map of the island: a small round one while driving, and one that fills the
// screen. Every pixel looks up its place on the island, so no picture is stored.
#include "shapes.h"
#include "coins.h"

namespace world {

const int MAP_X = 39, MAP_Y = 131, MAP_R = 27;   // small map: middle and radius on the screen
const float MAP_PX = 4;                          // px per cell

struct MapView {
  int cx, cy, r;                                 // where it is on the screen; r = 0: everywhere
  float px;                                      // px per cell
  float midX, midY;                              // the place in its middle
  float heading;                                 // the direction that is up
};

HOT void drawMapGround(const MapView &m, float c, float s) {
  static const uint8_t NATURE[G_N] = {0, 0, 0, 0, 0, M_GREEN, M_GREEN, M_SEA, M_SEA, M_SHALLOW, C_WHITE, M_SAND, M_SAND};
  static const uint8_t BLOCK_COLORS[5] = {M_GREEN, C_LILAC, C_LILACD, C_MINT, C_YEL};
  uint8_t blockCol[16][16];
  for (int y = 0; y < 16; y++) for (int x = 0; x < 16; x++) blockCol[y][x] = BLOCK_COLORS[blockKind(x, y)];
  const float ONE = 33554432.0f, k = ONE / m.px;   // 25 bits below the cell, like the ground of the city
  const int32_t upX = (int32_t)(c * k), upY = (int32_t)(s * k), u0 = (int32_t)(m.midX * ONE), v0 = (int32_t)(m.midY * ONE);
  const int foam = -(int)(300 / m.px);
  for (int y = m.r ? m.cy - m.r : 0; y < (m.r ? m.cy + m.r + 1 : H); y++) {
    const int half = m.r ? halfDisc[28 + (y - m.cy) * 28 / m.r] * m.r / 28 : 0;
    const int x0 = m.r ? m.cx - half : 0, x1 = m.r ? m.cx + half + 1 : W;
    uint32_t u = (uint32_t)u0 + upX * (m.cy - y) - upY * (x0 - m.cx), v = (uint32_t)v0 + upY * (m.cy - y) + upX * (x0 - m.cx);
    for (uint8_t *p = fb + y * W + x0, *e = fb + y * W + x1; p < e; p++, u -= upY, v += upX) {
      const int kind = (u | v) >> 31 ? DEEP : cells[(v >> 25) << 6 | u >> 25];
      *p = kind < PLOT ? C_BUMP : kind == PLOT ? blockCol[v >> 27][u >> 27] : NATURE[natural(kind, u, v, foam, 0)];
    }
  }
}

HOT void drawMap(const MapView &m) {
  const float c = cosf(m.heading), s = sinf(m.heading);
  drawMapGround(m, c, s);
  const int reach = m.r ? m.r - 3 : min(W, H) / 2 - 5;
  auto dot = [&](float x, float y, int size, uint8_t col, uint8_t edge) {
    x -= m.midX;
    y -= m.midY;
    const int a = (int)lroundf((y * c - x * s) * m.px), b = (int)lroundf(-(x * c + y * s) * m.px);
    if (a * a + b * b >= reach * reach) return;
    const int px = m.cx + a, py = m.cy + b, rim = size + (size > 3 ? 2 : 1);
    if (size < 2) {
      rect(px - 1, py - 1, px + 1 + size, py + 1 + size, col, -1);
      return;
    }
    disc(px, py, rim, rim, edge, -1);
    disc(px, py, size, size, col, -1);
  };
  if (m.px >= 4) {   // the whole island would be full of coins
    const int n = (int)(reach / m.px) + 1, ex = (int)floorf(m.midX), ey = (int)floorf(m.midY);
    for (int y = max(0, ey - n); y <= min(MAP - 1, ey + n); y++) for (int x = max(0, ex - n); x <= min(MAP - 1, ex + n); x++) {
      int32_t a, b;
      int key;
      if (coinAt(x, y, a, b, key)) dot(a / 4096.0f, b / 4096.0f, m.px >= 7, C_YEL, 0);
    }
  }
  for (auto &d : drops) if (d.n) dot(d.x, d.y, 1, C_YEL, 0);
  const int copSize = m.r || m.px < 5 ? 2 : m.px < 9 ? 3 : 4;
  for (int i = COP0; i < BODIES; i++) if (bodies[i].mode == CHASES) dot(bodies[i].x, bodies[i].y, copSize, blink() ? C_TAIL : C_SIREN, C_BLACK);
  // Venues: colored dots, and letters on the zoomed-in big map (A/G/S/D/I/J).
  static const uint8_t VENUE_COL[6] = {C_PINK, C_YEL, C_MINT, C_TAIL, C_BLUE, C_WHITE};
  static const char VENUE_LETTER[7] = "AGSDIJ";
  for (int i = 0; i < venueCount; i++) {
    const float vx = venues[i].x - m.midX, vy = venues[i].y - m.midY;
    const int a = (int)lroundf((vy * c - vx * s) * m.px), b = (int)lroundf(-(vx * c + vy * s) * m.px);
    if (a * a + b * b >= reach * reach) continue;
    const int px = m.cx + a, py = m.cy + b;
    if (m.r) {
      rect(px - 2, py - 2, px + 2, py + 2, C_BLACK, -1);
      rect(px - 1, py - 1, px + 1, py + 1, VENUE_COL[venues[i].kind], -1);
    } else {
      const int size = m.px >= 3.4f ? 3 : 2;
      disc(px, py, size + 1, size + 1, C_BLACK, -1);
      disc(px, py, size, size, VENUE_COL[venues[i].kind], -1);
      if (m.px >= 3.4f) {   // tiny 3x5 letters above the dot
        static const uint8_t GLY[6][5] = {
          {2, 5, 7, 5, 5},   // A
          {7, 4, 5, 5, 7},   // G
          {3, 4, 2, 1, 6},   // S
          {6, 5, 5, 5, 6},   // D
          {7, 2, 2, 2, 7},   // I
          {1, 1, 1, 5, 2},   // J
        };
        const uint8_t *g = GLY[venues[i].kind < 6 ? venues[i].kind : 0];
        const int lx = px - 1, ly = py - 9;
        for (int r = 0; r < 5; r++) for (int c = 0; c < 3; c++) {
          if (!(g[r] >> (2 - c) & 1)) continue;
          rect(lx + c + 1, ly + r + 1, lx + c + 2, ly + r + 2, C_BLACK, -1);
          rect(lx + c, ly + r, lx + c + 1, ly + r + 1, C_WHITE, -1);
        }
      }
    }
  }
  // Service pads stand out as yellow rings with a blue centre.
  for (int i = 0; i < SERVICE_PAD_COUNT; i++) {
    const float px0 = servicePads[i].x - m.midX, py0 = servicePads[i].y - m.midY;
    const int a = (int)lroundf((py0 * c - px0 * s) * m.px), b = (int)lroundf(-(px0 * c + py0 * s) * m.px);
    if (a * a + b * b >= reach * reach) continue;
    const int px = m.cx + a, py = m.cy + b;
    const int size = m.r ? 3 : (m.px >= 5 ? 5 : 4);
    disc(px, py, size + 1, size + 1, C_BLACK, -1);
    disc(px, py, size, size, C_YEL, -1);
    disc(px, py, max(1, size / 2), max(1, size / 2), C_BLUE, -1);
  }
  // Random repair kits.
  for (auto &k : repairKits) if (k.active) {
    const float kx = k.x - m.midX, ky = k.y - m.midY;
    const int a = (int)lroundf((ky * c - kx * s) * m.px), b = (int)lroundf(-(kx * c + ky * s) * m.px);
    if (a * a + b * b >= reach * reach) continue;
    const int px = m.cx + a, py = m.cy + b;
    const int size = m.r ? 2 : (m.px >= 5 ? 4 : 3);
    disc(px, py, size + 1, size + 1, C_BLACK, -1);
    disc(px, py, size, size, ((int)(me.t * 5) & 1) ? C_WHITE : C_BLUE, -1);
  }
  if (jobActive()) {
    const float jx = jobTargetX() - m.midX, jy = jobTargetY() - m.midY;
    const int a = (int)lroundf((jy * c - jx * s) * m.px), b = (int)lroundf(-(jx * c + jy * s) * m.px);
    if (a * a + b * b < reach * reach) {
      const int px = m.cx + a, py = m.cy + b;
      const int size = m.r ? 3 : (m.px >= 5 ? 5 : 4);
      const uint8_t col = jobOnDropoff() ? C_MINT : C_YEL;
      disc(px, py, size + 1, size + 1, C_BLACK, -1);
      disc(px, py, size, size, ((int)(me.t * 5) & 1) ? C_WHITE : col, -1);
    }
  }
  if (m.r) {
    dot(me.x, me.y, 4, C_PINK, C_WHITE);   // the player
  } else {
    // Full-screen map: the player is an arrow pointing in the facing direction.
    auto put = [&](int x, int y, uint8_t col) {
      if ((unsigned)x < (unsigned)W && (unsigned)y < (unsigned)H) fb[y * W + x] = col;
    };
    auto tri = [&](float cx, float cy, float ux, float uy, float len, float wid, uint8_t col) {
      const float tipX = cx + ux * len, tipY = cy + uy * len;
      const float baseX = cx - ux * len * 0.55f, baseY = cy - uy * len * 0.55f;
      const float pxv = -uy, pyv = ux;
      const float aX = baseX + pxv * wid, aY = baseY + pyv * wid;
      const float bX = baseX - pxv * wid, bY = baseY - pyv * wid;
      const int x0 = max(0, (int)floorf(min(tipX, min(aX, bX))));
      const int x1 = min(W - 1, (int)ceilf(max(tipX, max(aX, bX))));
      const int y0 = max(0, (int)floorf(min(tipY, min(aY, bY))));
      const int y1 = min(H - 1, (int)ceilf(max(tipY, max(aY, bY))));
      auto edge = [](float ax, float ay, float bx, float by, float px, float py) {
        return (px - ax) * (by - ay) - (py - ay) * (bx - ax);
      };
      const float area = edge(aX, aY, bX, bY, tipX, tipY);
      if (fabsf(area) < 1e-4f) return;
      for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) {
        const float xf = x + 0.5f, yf = y + 0.5f;
        const float w0 = edge(aX, aY, bX, bY, xf, yf) / area;
        const float w1 = edge(bX, bY, tipX, tipY, xf, yf) / area;
        const float w2 = edge(tipX, tipY, aX, aY, xf, yf) / area;
        if (w0 >= 0 && w1 >= 0 && w2 >= 0) put(x, y, col);
      }
    };
    const float dx = me.x - m.midX, dy = me.y - m.midY;
    const float px = m.cx + (dy * c - dx * s) * m.px;
    const float py = m.cy - (dx * c + dy * s) * m.px;
    const float fwx = cosf(me.h), fwy = sinf(me.h);
    float ux = fwy * c - fwx * s;
    float uy = -(fwx * c + fwy * s);
    const float ul = sqrtf(ux * ux + uy * uy);
    if (ul > 1e-4f) { ux /= ul; uy /= ul; }
    tri(px, py, ux, uy, 11.0f, 7.0f, C_BLACK);
    tri(px, py, ux, uy, 9.2f, 5.2f, C_WHITE);
    tri(px, py, ux, uy, 7.4f, 3.4f, C_PINK);
  }
}

void drawSmallMap() {   // turns with the car
  drawMap({MAP_X, MAP_Y, MAP_R, MAP_PX, me.x, me.y, me.camH});
  static int8_t ring[128][2];
  static bool made = false;
  for (int i = 0; !made && i < 128; i++) {
    ring[i][0] = (int8_t)lroundf(cosf(i * FULL_TURN / 128) * (MAP_R + 0.6f));
    ring[i][1] = (int8_t)lroundf(sinf(i * FULL_TURN / 128) * (MAP_R + 0.6f));
  }
  made = true;
  for (auto &at : ring) {
    uint8_t *p = fb + (MAP_Y + at[1]) * W + MAP_X + at[0];
    p[0] = p[1] = p[W] = p[W + 1] = C_WHITE;
  }
  // Rotating cardinal compass around the minimap bubble.
  static const uint8_t GLY[4][5] = {
    {5, 7, 7, 5, 5},   // N
    {7, 4, 6, 4, 7},   // E
    {3, 4, 2, 1, 6},   // S
    {5, 5, 7, 7, 5},   // W
  };
  static const float VX[4] = {0.0f, 1.0f, 0.0f, -1.0f};
  static const float VY[4] = {-1.0f, 0.0f, 1.0f, 0.0f};
  const float c = cosf(me.camH), s = sinf(me.camH);
  const float R = MAP_R + 5.0f;
  auto put = [&](int x, int y, uint8_t col) {
    if ((unsigned)x < (unsigned)W && (unsigned)y < (unsigned)H) fb[y * W + x] = col;
  };
  for (int d = 0; d < 4; d++) {
    const float a = VY[d] * c - VX[d] * s;
    const float b = -(VX[d] * c + VY[d] * s);
    const int cx = MAP_X + (int)lroundf(a * R), cy = MAP_Y + (int)lroundf(b * R);
    for (int r = 0; r < 5; r++) for (int col = 0; col < 3; col++)
      if (GLY[d][r] >> (2 - col) & 1) put(cx - 1 + col + 1, cy - 2 + r + 1, C_BLACK);
    for (int r = 0; r < 5; r++) for (int col = 0; col < 3; col++)
      if (GLY[d][r] >> (2 - col) & 1) put(cx - 1 + col, cy - 2 + r, d == 0 ? C_YEL : C_WHITE);
  }
}

// The big one always has north at the top. Far out the island is in the middle,
// close up the player is.
const int ZOOM_MAX = 8;   // every step is a quarter closer
int zoom = 0;             // 0 = the whole island
float zoomNow = 0;        // follows it smoothly
void openMap() { zoom = zoomNow = 0; }
void zoomMap(int clicks, float dt) {
  zoom = constrain(zoom + clicks, 0, ZOOM_MAX);
  zoomNow += (zoom - zoomNow) * min(1.0f, dt * 9);
}
void drawBigMap() {
  memset(wallZ, 0xff, sizeof wallZ);   // no walls here
  const float toPlayer = min(1.0f, zoomNow / 3);
  drawMap({W / 2, H / 2, 0, (min(W, H) / 2 - 4) / LAND_R * powf(1.25f, zoomNow),
           LAND_X + (me.x - LAND_X) * toPlayer, LAND_Y + (me.y - LAND_Y) * toPlayer, -QUARTER_TURN});
}

}  // namespace world
