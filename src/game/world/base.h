#pragma once
// The free city mode: an island with streets to drive through freely, seen from
// behind the car. This file holds what all its parts share.
//
// The city is a grid of cells. For every column of the screen a ray walks
// through the grid and draws only the walls it can see; the ground is looked up
// per pixel. The picture has one byte per pixel and a table of 256 colors, and
// the math of the drawing is in whole numbers, because the small chips have no
// float unit.
//
// Unit: 1 cell = the width of a street, from house front to house front. That is
// 164 px of the driving game, so everything has the same size in both.
#include "../config.h"
#include "../gfxutil.h"

namespace world {

#ifndef MTZ_CARDPUTERZERO
static_assert(SCREEN_W == 240 && SCREEN_H == 240, "the city mode is made for 240 x 240 px");
#endif
#define HOT IRAM_ATTR   // runs from the fast memory

#ifdef MTZ_CARDPUTERZERO
// Native 320x170 city viewport. The horizon sits above the middle so the
// ground and player car stay readable on the wide, low display.
const int W = SCREEN_W, H = SCREEN_H, HORIZON = 52;
#else
const int W = 240, H = 240, HORIZON = 96;
#endif
const int F = 110;             // focal length in px
const float U = 1 / 164.0f;    // one px of the driving game in cells
const float CAR_CAMH = 60 * U, CAR_CAMDIST = 78 * U;   // the camera behind the car: height and distance
const float FOOT_CAMH = 0.17f, FOOT_CAMDIST = 0.34f;   // the same on foot: lower and closer
float camH = CAR_CAMH;         // the camera height the scene uses now
const int MAP = 64;            // cells per side
const int PERIOD = 4;          // a street every 4 cells
const uint32_t ZMAX = 12 << 16;   // how far houses are drawn, in cells (16.16)

// ---------- Colors ------------------------------------------------------------
// Places in the color table. Names with M_ are only used on the map. The
// characters use the free places (see tools/make_characters.py). Walls and
// ground have one color for each of the FADES distances.
enum {
  SKY = 0,
  SUN = 48,
  C_CLOUD = 56, C_CLOUDD, C_STAR, C_RAIN, C_SIREN, C_ICE, C_GOLD, C_GOLDL,
  SUNLINE = 64, SKYLINE, M_SEA,
  WALL = 68,
  LIT = 132,
  DARK = 144,
  TRIM = 152,
  AWN = 164,
  SHOP = 168,
  GROUND = 172,
  M_SHALLOW = 224, M_SAND,
  C_PINK = 230, C_PINKD, C_ROOF, C_GLASS, C_TAIL, C_PLATE, C_BLACK, C_BLUE, C_BLUED, C_LILAC, C_LILACD, C_MINT,
  C_MINTD, C_YEL, C_YELD, C_BUMP, M_GREEN, C_PALM, C_PALMF, C_POLE, C_LAMP, C_WHITE, C_END,
  C_HEAD = C_PLATE,
};
const int FADES = 4;
const uint8_t COPCAR = 5;      // paint slot of police cars
const uint8_t HERO_PAINT = 6;  // paint slot of the player's owned starter car
// Kinds of ground, each with FADES colors from GROUND on.
enum { G_ROAD, G_WALK, G_EDGE, G_DASH, G_STRIPE, G_PLOT, G_PLOT2, G_SEA, G_SEA2, G_SHALLOW, G_FOAM, G_SAND, G_SAND2, G_N };
uint32_t rgb[256];             // the color table, 0xRRGGBB

// ---------- Small helpers -------------------------------------------------------
const float HALF_TURN = 3.14159265f, FULL_TURN = 6.2831853f, QUARTER_TURN = 1.5707963f;   // as float: double is slow here
struct P2 { float x, y; };
// Directions are 0..3 = east, south, west, north.
inline P2 unit(int d) {
  static const P2 u[4] = {{1, 0}, {0, 1}, {-1, 0}, {0, -1}};
  return u[d & 3];
}
inline float wrapAngle(float a) {
  while (a > HALF_TURN) a -= FULL_TURN;
  while (a < -HALF_TURN) a += FULL_TURN;
  return a;
}

// The same number always gives the same result: for everything that looks
// random but has to be there again when the player comes back.
inline uint32_t hash(uint32_t n) {
  n *= 2654435761u;
  n ^= n >> 15;
  n *= 2246822519u;
  return n ^ (n >> 13);
}
uint32_t rndState = 12345;
inline uint32_t rnd() {
  rndState ^= rndState << 13;
  rndState ^= rndState >> 17;
  rndState ^= rndState << 5;
  const uint32_t r = rndState * 0x9E3779B1u;
  return r ^ r >> 15;
}

// What somebody last said, and how long the bubble stays on screen.
const char *speechText = nullptr;
float speechLeft = 0;
inline void say(const char *text, float t = 2.2f) {
  speechText = text;
  speechLeft = t;
}

inline bool isSet(const uint8_t *bits, int key) { return bits[key >> 3] >> (key & 7) & 1; }
inline void setBit(uint8_t *bits, int key, bool on) {
  if (on) bits[key >> 3] |= 1 << (key & 7);
  else bits[key >> 3] &= ~(1 << (key & 7));
}

}  // namespace world
