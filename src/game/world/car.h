#pragma once
// The player's car, the camera behind it, and the driver who takes over when
// nobody plays.
#include "island.h"
#include "job.h"
#include "snipe.h"
#include "service.h"
#include "repair.h"
#include "platform/mtz_audio.h"

namespace world {

struct State {
  float x, y, h, v, turn;     // place, heading, speed
  float camX, camY, camH, t;
} me;
uint8_t mePaint = 0;          // the paint of the car the player drives now
bool meHero = true;           // the player is driving their owned starter car
uint8_t heroColor = HERO_PAINT;   // remembered paint of the owned car
uint8_t heroArmor = 0, heroEngine = 0, heroTurbo = 0;   // purchased upgrade levels
float heroHealth = HERO_HEALTH_MAX;   // the owned car's durability
float heroCrashCool = 0;      // brief cooldown between damaging crashes
bool heroBurning = false;     // hero car burst into flames and is waiting to regenerate
bool heroCatchFirePending = false;   // set by a crash, handled after the collision pass
float heroBurnT = 0;          // seconds until the hero car is back at the safe house
float hurtSafe = 0;           // brief grace after a pedestrian lands a hit
float carFireCool = 0;        // cooldown between fire rolls for the driven car
bool carFirePending = false;  // non-hero driven car caught fire during the collision pass
inline float heroSpeedMul() { return 1.0f + (float)heroEngine * HERO_ENGINE_BONUS; }
inline float heroBoostSeconds() { return WORLD_BOOST_SECONDS + (float)heroTurbo * HERO_TURBO_BONUS; }
inline float heroBoostCooldown() { return max(2.0f, WORLD_BOOST_COOLDOWN * (1.0f - (float)heroTurbo * HERO_TURBO_COOLDOWN_CUT)); }
inline float heroDamageCut() { return max(0.2f, 1.0f - (float)heroArmor * HERO_ARMOR_CUT); }
inline float boostSecondsNow() { return meHero ? heroBoostSeconds() : WORLD_BOOST_SECONDS; }
inline float boostCooldownNow() { return meHero ? heroBoostCooldown() : WORLD_BOOST_COOLDOWN; }
void heroCatchFire();          // foot.h
void carCatchFire();           // foot.h
void respawnHero();            // foot.h
float boostLeft = 0;          // seconds of burst speed still left
float boostCool = 0;          // seconds until the next boost is ready
bool copSiren = false;        // stolen police car: flashing lights and siren on
bool manualDrive = false;     // Street Mode: forward starts and back stops the car
bool driveOn = false;         // manual drive: forward was pressed and back has not stopped it
bool reversing = false;       // manual drive: backing up while back is held
bool backHeldPrev = false;    // back was held last frame, to tell a new press from braking
float footStep = 0;           // walked distance at which the next step sounds
int grabTarget = -1;          // body the walker is holding onto while trying a moving trade
float grabLeft = 0, grabTotal = 0;
const int MAX_HEALTH = 5;     // hearts shown in Street Mode
int health = MAX_HEALTH;      // run over by a car this often = knocked out
float outFor = 0;             // seconds still knocked out, then wake at the safe house
P2 good = {0, 0};             // the last place outside of all houses
bool braking = false;

// ---------- On foot -------------------------------------------------------------
// The player outside of a car. Walking uses the same grid, walls, water and
// pictures of people as the rest of the city.
struct Foot {
  float x, y, h, v;             // place, heading, forward speed
  float go, spin;               // smoothed forward/back and turn input
  float walked;                 // distance walked, for the step pictures
  float vx, vy, up, vup;        // knocked back and thrown into the air
  float downT, safe;            // time left lying down; time until a car can hit again
  uint8_t who, dir;             // character picture, facing
  bool down;                    // knocked down: no control until standing up
  bool autoWalk;                // double-tap forward toggles this on
  float tapTime;                // how long the next tap counts as a double tap
  bool fwdPrev;                 // forward was pressed last frame
};
Foot foot = {};
bool onFoot = false;          // the player is walking, not driving
const uint8_t FOOT_WHO = 0;   // character picture of the player on foot

// ---------- The player drives ---------------------------------------------------
// Every click asks for a bit more turn; the car takes it as fast as its steering
// allows.
const float CLICK = 18 * HALF_TURN / 180;   // 20 clicks are a full turn of the knob and of the car
const float BEND = 5.5f;             // 1 / smallest radius
float toTurn = 0;                    // what is left of the turn the player asked for

void drivePlayer(float dt, int clicks, bool boost = false) {
  const bool reversingNow = manualDrive && reversing;
  const bool stopped = manualDrive && !driveOn && !reversingNow;
  const bool canBoost = !manualDrive || driveOn;
  if (boost && boostCool <= 0 && boostLeft <= 0 && canBoost) {
    boostLeft = boostSecondsNow();
    boostCool = boostCooldownNow();
    mtz_audio::play(mtz_audio::Sfx::BOOST);
  }
  toTurn = constrain(toTurn + clicks * CLICK, -3.6f, 3.6f);
  const float mul = meHero ? heroSpeedMul() : 1.0f;
  const float speed = WORLD_SPEED + (WORLD_SPEED_TURN - WORLD_SPEED) * min(1.0f, fabsf(toTurn) / 0.7f);
  float target = (boostLeft > 0 ? WORLD_BOOST_SPEED : speed) * mul;
  if (manualDrive) {
    if (reversingNow) target = -WORLD_REVERSE_SPEED;
    else if (!driveOn) target = 0.0f;
  }
  const float change = target - me.v;
  float rate;
  if (change > 0) rate = me.v < 0 ? 2.2f : (boostLeft > 0 && canBoost ? 3.2f : 0.7f);
  else rate = reversingNow ? 1.0f : (stopped ? 2.2f : 1.4f);
  me.v += constrain(change, -rate * dt, rate * dt);
  braking = stopped && me.v > 0.02f;
  const bool steerable = !(manualDrive && !driveOn && !reversingNow);
  const float most = steerable ? max(fabsf(me.v), 0.3f) * BEND * dt : 0.0f;
  const float step = most > 0 ? constrain(toTurn * min(1.0f, dt * 8), -most, most) : 0.0f;
  me.h = wrapAngle(me.h + step);
  toTurn -= step;
}

// ---------- The car drives by itself ----------------------------------------------
// It aims at a point a little ahead on its path, like a person would.
const float LANE = 0.105f;           // lane next to the middle of the street
const char PLAN[] = "RLSRULRSLU";    // right, left, straight, U-turn
P2 path[96];
int pathN = 0;
int atX, atY, dir, plan = 0;         // the next intersection, the heading, and what to do there

void addPoint(float x, float y) { if (pathN < 96) path[pathN++] = {x, y}; }
void addLine(P2 a, P2 b) {
  const float d = hypotf(b.x - a.x, b.y - a.y);
  const int n = max(1, (int)(d / 0.1f));
  for (int i = 1; i <= n; i++) addPoint(a.x + (b.x - a.x) * i / n, a.y + (b.y - a.y) * i / n);
}

void addTurn(char what) {   // through the intersection, then up to shortly before the next one
  const P2 A = {atX + 0.5f, atY + 0.5f}, e = unit(dir), r = unit(dir + 1);
  auto to = [&](char w) { return (w == 'R' ? dir + 1 : w == 'L' ? dir + 3 : w == 'U' ? dir + 2 : dir) & 3; };
  for (const char *other = "SRL"; !street(atX, atY, to(what));) what = *other++;   // no street there: another way
  const int nd = to(what);
  const P2 e2 = unit(nd), r2 = unit(nd + 1), last = path[pathN - 1];
  auto at = [&](float along, float side) { return P2{A.x + e.x * along + r.x * side, A.y + e.y * along + r.y * side}; };
  if (what == 'S') addLine(last, at(0.6f, LANE));
  else if (what == 'U') {
    const P2 p[] = {at(-0.35f, 0.2f), at(-0.05f, 0.22f), at(0.17f, 0.08f), at(0.17f, -0.1f), at(-0.03f, -0.22f), at(-0.3f, -0.2f), at(-0.6f, -LANE)};
    for (P2 q : p) addLine(path[pathN - 1], q);
  } else {
    const P2 a = at(-0.5f, LANE), c = {A.x + (r.x + r2.x) * LANE, A.y + (r.y + r2.y) * LANE};
    const P2 b = {A.x + r2.x * LANE + e2.x * 0.5f, A.y + r2.y * LANE + e2.y * 0.5f};
    addLine(last, a);
    for (int i = 1; i <= 10; i++) {
      const float t = i / 10.0f, u = 1 - t;
      addPoint(u * u * a.x + 2 * u * t * c.x + t * t * b.x, u * u * a.y + 2 * u * t * c.y + t * t * b.y);
    }
  }
  dir = nd;
  atX += (int)e2.x * PERIOD;
  atY += (int)e2.y * PERIOD;
  addLine(path[pathN - 1], {atX + 0.5f + r2.x * LANE - e2.x * 0.62f, atY + 0.5f + r2.y * LANE - e2.y * 0.62f});
}

// The speed that keeps a distance to whatever is ahead (traffic.h). `self` is
// not set for the player's car. `by`: the car that is in the way.
struct Body;
float clearAhead(float x, float y, float c, float s, const Body *self, const Body **by, bool ignorePlayer = false);

void driveItself(float dt) {
  const float LOOK = 0.3f;
  int near = 0;
  float best = 1e9f;
  for (int i = 0; i < min(pathN, 12); i++) {
    const float d = hypotf(path[i].x - me.x, path[i].y - me.y);
    if (d < best) { best = d; near = i; }
  }
  if (near > 0) {
    memmove(path, path + near, (pathN - near) * sizeof(P2));
    pathN -= near;
  }
  if (pathN < 25) {
    addTurn(PLAN[plan]);
    plan = (plan + 1) % (sizeof PLAN - 1);
  }
  P2 aim = path[min(pathN - 1, 3)];
  for (int i = 0; i < pathN; i++) if (hypotf(path[i].x - me.x, path[i].y - me.y) >= LOOK) { aim = path[i]; break; }
  const float want = 2 * sinf(wrapAngle(atan2f(aim.y - me.y, aim.x - me.x) - me.h)) / LOOK;   // 1 / radius
  me.turn += (constrain(want, -BEND, BEND) - me.turn) * min(1.0f, dt * 12);
  float speed = fabsf(me.turn) > 1.2f ? WORLD_SPEED_TURN : WORLD_SPEED;
  speed = min(speed, clearAhead(me.x, me.y, cosf(me.h), sinf(me.h), nullptr, nullptr));
  static float waits = 0;   // stuck face to face with another car: creep on after a while
  waits = speed < 0.03f ? min(4.0f, waits + dt) : max(0.0f, waits - 2 * dt);
  if (waits > 2.5f) speed = 0.15f;
  braking = speed < me.v - 0.03f;
  me.v += constrain(speed - me.v, -1.4f * dt, 0.6f * dt);
  me.h = wrapAngle(me.h + me.v * me.turn * dt);
}

// ---------- The camera ------------------------------------------------------------
// It follows a bit later than the car turns, and comes closer when there is a
// house behind the car. If that is not enough it goes into the house, and the
// house is not drawn.
float camDist = CAR_CAMDIST;
float footCamDist = FOOT_CAMDIST;
void moveCamera(float dt) {
  if (onFoot) {
    me.camH = wrapAngle(me.camH + wrapAngle(foot.h - me.camH) * min(1.0f, dt * 4.5f));
    const float cx = cosf(me.camH), cy = sinf(me.camH);
    auto isFree = [&](float d) {
      const float m = 0.05f, x = foot.x - cx * d, y = foot.y - cy * d;
      return !solid(x - m, y - m) && !solid(x + m, y - m) && !solid(x - m, y + m) && !solid(x + m, y + m);
    };
    float dist = FOOT_CAMDIST;
    while (dist > 0.18f && !isFree(dist)) dist -= 0.02f;
    footCamDist += (dist - footCamDist) * min(1.0f, dt * 8);
    me.camX = foot.x - cx * footCamDist;
    me.camY = foot.y - cy * footCamDist;
    return;
  }
  me.camH = wrapAngle(me.camH + wrapAngle(me.h - me.camH) * min(1.0f, dt * 3.2f));
  const float cx = cosf(me.camH), cy = sinf(me.camH);
  auto isFree = [&](float d) {
    const float m = 0.06f, x = me.x - cx * d, y = me.y - cy * d;
    return !solid(x - m, y - m) && !solid(x + m, y - m) && !solid(x - m, y + m) && !solid(x + m, y + m);
  };
  float dist = CAR_CAMDIST;
  while (dist > 0.36f && !isFree(dist)) dist -= 0.02f;
  camDist += (dist - camDist) * min(1.0f, dt * 6);
  me.camX = me.x - cx * camDist;
  me.camY = me.y - cy * camDist;
}

// On the road along the bay, to the north.
void placeCar() {
  atX = 28;
  atY = 40;
  dir = 3;
  plan = 0;
  me = {atX + 0.5f + LANE, atY + 3.4f, -QUARTER_TURN, 0, 0, 0, 0, 0, 0};
  mePaint = HERO_PAINT;
  meHero = true;
  heroColor = HERO_PAINT;
  copSiren = false;
  boostLeft = 0;
  boostCool = 0;
  driveOn = false;
  reversing = false;
  backHeldPrev = false;
  footStep = 0;
  grabTarget = -1;
  grabLeft = grabTotal = 0;
  me.camH = me.h;
  toTurn = 0;
  pathN = 0;
  addPoint(me.x, me.y);
  addLine({me.x, me.y}, {me.x, atY + 1.1f});
  camDist = CAR_CAMDIST;
  footCamDist = FOOT_CAMDIST;
  moveCamera(0);
}

}  // namespace world
