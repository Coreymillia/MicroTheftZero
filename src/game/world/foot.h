#pragma once
// The player on foot: walking, getting run over, leaving a car and taking
// another one. A stopped or parked car can be entered; moving drivers react
// according to their personality.
#include "hud.h"
#include "platform/mtz_audio.h"

namespace world {

const float FOOT_WALK = WORLD_WALK_SPEED;   // cells per second
const float FOOT_BACK = WORLD_WALK_BACK;    // backwards is slower
const float FOOT_TURN = WORLD_WALK_TURN;    // radians per second at full turn
const float FOOT_R = 0.045f;                // collision radius of the walker, in cells

inline void syncMeToFoot() {
  me.x = foot.x;
  me.y = foot.y;
  me.h = foot.h;
  me.v = 0;
  me.turn = 0;
}

// Keeps the walker out of houses and out of the water.
inline void offFoot(float &x, float &y) {
  const float m = 0.035f;
  if (solid(x + m, y)) x = floorf(x + m) - m;
  else if (solid(x - m, y)) x = floorf(x - m) + 1 + m;
  if (solid(x, y + m)) y = floorf(y + m) - m;
  else if (solid(x, y - m)) y = floorf(y - m) + 1 + m;
  if (wet(x, y) && cellAt((int)floorf(x), (int)floorf(y)) >= PLOT) {
    float nx, ny;
    const float d = DRY - shoreAt(x, y, &nx, &ny);
    x += nx * d;
    y += ny * d;
  }
}

inline bool footSpotFree(float x, float y) {
  if (closed(x, y)) return false;
  for (auto &b : bodies)
    if (b.mode && touches(b, x, y, FOOT_R)) return false;
  return true;
}

inline void knockFoot(float vx, float vy) {
  foot.down = true;
  foot.downT = 1.5f;
  foot.vx = vx * 0.9f;
  foot.vy = vy * 0.9f;
  foot.vup = 0.35f + 0.35f * min(1.5f, hypotf(vx, vy));
  foot.up = max(foot.up, 0.01f);
  foot.v = 0;
  foot.go = foot.spin = 0;
  foot.autoWalk = false;
  foot.tapTime = 0;
}

// One step of the walker. `turn`/`move`: click counts; `holdTurn`/`holdMove`:
// direction the keys are still held down in (-1, 0, 1).
void moveFoot(float dt, int turn, int move, int holdTurn = 0, int holdMove = 0) {
  foot.safe = max(0.0f, foot.safe - dt);
  if (grabTarget >= 0) {   // holding onto a moving car: no walking control
    syncMeToFoot();
    return;
  }
  const bool fwdNow = holdMove > 0 || move > 0;
  const bool backNow = holdMove < 0 || move < 0;
  foot.tapTime = max(0.0f, foot.tapTime - dt);
  if (fwdNow && !foot.fwdPrev) {
    if (foot.tapTime > 0) {
      foot.autoWalk = !foot.autoWalk;
      foot.tapTime = 0.0f;
    } else {
      foot.tapTime = 0.34f;
    }
  }
  foot.fwdPrev = fwdNow;
  if (backNow || foot.down) foot.autoWalk = false;

  if (holdTurn != 0) {
    foot.spin += constrain((float)holdTurn - foot.spin, -12.0f * dt, 12.0f * dt);
  } else {
    foot.spin = constrain(foot.spin + turn * 0.6f, -1.0f, 1.0f);
    foot.spin -= foot.spin * min(1.0f, dt * 6.0f);
  }
  if (foot.autoWalk) {
    foot.go += constrain(1.0f - foot.go, -12.0f * dt, 12.0f * dt);
  } else if (holdMove != 0) {
    foot.go += constrain((float)holdMove - foot.go, -12.0f * dt, 12.0f * dt);
  } else {
    foot.go = constrain(foot.go + move * 0.6f, -1.0f, 1.0f);
    foot.go -= foot.go * min(1.0f, dt * 6.0f);
  }

  if (foot.down) {
    foot.downT -= dt;
    const float nx = foot.x + foot.vx * dt, ny = foot.y + foot.vy * dt;
    if (!closed(nx, ny)) {
      foot.x = nx;
      foot.y = ny;
    } else {
      foot.vx = foot.vy = 0;
    }
    offFoot(foot.x, foot.y);
    if (foot.up <= 0) {
      const float v = hypotf(foot.vx, foot.vy);
      if (v > 0) {
        const float k = max(0.0f, 1 - 2.2f * dt / v);
        foot.vx *= k;
        foot.vy *= k;
      }
    }
    if (foot.up > 0 || foot.vup > 0) {
      foot.vup -= 2.6f * dt;
      foot.up += foot.vup * dt;
      if (foot.up <= 0) {
        foot.up = 0;
        foot.vup = foot.vup < -0.3f ? -foot.vup * 0.3f : 0;
      }
    }
    if (foot.downT <= 0 && foot.up <= 0) {   // gets up and walks away
      foot.down = false;
      foot.vx = foot.vy = 0;
      foot.safe = 1.0f;
      foot.go = foot.spin = 0;
    }
    syncMeToFoot();
    return;
  }

  foot.h = wrapAngle(foot.h + foot.spin * FOOT_TURN * dt);
  const float want = foot.go >= 0 ? foot.go * FOOT_WALK : foot.go * FOOT_BACK;
  foot.v += constrain(want - foot.v, -2.4f * dt, 2.2f * dt);
  foot.x += cosf(foot.h) * foot.v * dt;
  foot.y += sinf(foot.h) * foot.v * dt;
  offFoot(foot.x, foot.y);
  foot.walked += fabsf(foot.v) * dt;
  if (fabsf(foot.v) > 0.04f && foot.walked >= footStep) {
    footStep = foot.walked + 0.28f;
    mtz_audio::play(mtz_audio::Sfx::STEP);
  }
  foot.dir = (uint8_t)((int)lroundf(foot.h / QUARTER_TURN) & 3);
  syncMeToFoot();
}

// A car hit costs one health; at zero the player wakes at the safe house.
void hurtPlayer(int n) {
  if (outFor > 0) return;
  health = max(0, health - n);
  if (health > 0) return;
  health = MAX_HEALTH;
  outFor = 2.5f;
  const int lostCoins = min(coins, WORLD_COIN_LOSS_KNOCKED_OUT);
  coins -= lostCoins;
  stats::onCoinsLost(lostCoins);
  stars = copHits = 0;
  starLeft = starNew = 0;
  held = 0;
  boostLeft = 0;
  boostCool = 0;
  driveOn = false;
  reversing = false;
}

// Cars and roadside cars against the walker: stationary ones block, moving
// ones knock the walker down. Called after the cars have moved.
void collideFoot(float dt) {
  (void)dt;
  if (!onFoot || grabTarget >= 0) return;
  for (int i = 0; i < BODIES; i++) {
    Body &b = bodies[i];
    if (!b.mode) continue;
    if (max(fabsf(b.x - foot.x), fabsf(b.y - foot.y)) > 0.35f) continue;
    if (!touches(b, foot.x, foot.y, FOOT_R)) continue;
    const float bvx = b.vx + b.c * b.v, bvy = b.vy + b.s * b.v;
    const float speed = hypotf(bvx, bvy);
    if (!foot.down && foot.safe <= 0 && speed > 0.12f) {
      knockFoot(bvx, bvy);
      hurtPlayer(1);
      if (b.mode == CHASES && speed >= WORLD_COP_HIT_SPEED) policeHit();
      b.v *= 0.7f;
      b.vx *= 0.6f;
      b.vy *= 0.6f;
      continue;
    }
    if (!foot.down) {
      float dx = foot.x - b.x, dy = foot.y - b.y;
      float d = hypotf(dx, dy);
      if (d < 1e-4f) {
        dx = b.s;
        dy = -b.c;
        d = 1;
      }
      dx /= d;
      dy /= d;
      for (int k = 0; k < 5 && touches(b, foot.x, foot.y, FOOT_R); k++) {
        foot.x += dx * 0.03f;
        foot.y += dy * 0.03f;
      }
      offFoot(foot.x, foot.y);
    }
  }
  // Parked cars along the street are solid too.
  const int cx0 = (int)floorf(foot.x), cy0 = (int)floorf(foot.y);
  for (int cy = cy0 - 1; cy <= cy0 + 1; cy++) for (int cx = cx0 - 1; cx <= cx0 + 1; cx++) {
    if (!onMap(cx, cy) || !hasThings(cx, cy)) continue;
    for (int k = 0; k < 2; k++) {
      const Roadside r = roadside(cx, cy, k);
      if (!r.car) continue;
      Body b = {};
      b.x = r.carX / 4096.0f;
      b.y = r.carY / 4096.0f;
      b.c = r.c;
      b.s = r.s;
      if (fabsf(b.x - foot.x) > 0.3f || fabsf(b.y - foot.y) > 0.3f) continue;
      if (foot.down || !touches(b, foot.x, foot.y, FOOT_R)) continue;
      float dx = foot.x - b.x, dy = foot.y - b.y;
      float d = hypotf(dx, dy);
      if (d < 1e-4f) {
        dx = b.s;
        dy = -b.c;
        d = 1;
      }
      dx /= d;
      dy /= d;
      for (int n = 0; n < 5 && touches(b, foot.x, foot.y, FOOT_R); n++) {
        foot.x += dx * 0.03f;
        foot.y += dy * 0.03f;
      }
      offFoot(foot.x, foot.y);
    }
  }
  syncMeToFoot();
}

// ---------- Getting in and out of cars --------------------------------------------
struct CarTarget {
  bool found;
  bool roadside;
  int index, cx, cy, k;
  float x, y, speed;
};

// The nearest body or parked car within reach.
CarTarget findCar() {
  CarTarget best = {};
  float bestD = 0.42f;
  for (int i = 0; i < BODIES; i++) {
    const Body &b = bodies[i];
    if (!b.mode || b.burning || fabsf(b.w) > 0.3f) continue;
    const float speed = hypotf(b.vx + b.c * b.v, b.vy + b.s * b.v);
    const float d = hypotf(b.x - foot.x, b.y - foot.y);
    if (d >= bestD) continue;
    bestD = d;
    best.found = true;
    best.roadside = false;
    best.index = i;
    best.x = b.x;
    best.y = b.y;
    best.speed = speed;
  }
  const int cx0 = (int)floorf(foot.x), cy0 = (int)floorf(foot.y);
  for (int cy = cy0 - 1; cy <= cy0 + 1; cy++) for (int cx = cx0 - 1; cx <= cx0 + 1; cx++) {
    if (!onMap(cx, cy) || !hasThings(cx, cy)) continue;
    for (int k = 0; k < 2; k++) {
      const Roadside r = roadside(cx, cy, k);
      if (!r.car) continue;
      const float x = r.carX / 4096.0f, y = r.carY / 4096.0f;
      const float d = hypotf(x - foot.x, y - foot.y);
      if (d >= bestD) continue;
      bestD = d;
      best.found = true;
      best.roadside = true;
      best.cx = cx;
      best.cy = cy;
      best.k = k;
      best.x = x;
      best.y = y;
      best.speed = 0;
    }
  }
  return best;
}

bool canEnter() {
  const CarTarget t = findCar();
  return onFoot && t.found && t.speed <= 0.10f;
}
bool canGrab() {
  const CarTarget t = findCar();
  return onFoot && t.found && t.speed > 0.10f;
}

// ---------- Talking and shoving -------------------------------------------------
const char *const TALK_LINES[] = {"HEY THERE!", "NICE DAY!", "WATCH WHERE YOU WALK!", "LOVELY CITY!", "NICE CAR!",
                                  "I'M WALKING HERE!", "WHAT A DAY!", "SEE YOU AROUND.", "STAY OUT OF TROUBLE."};
const char *const POLICE_LINES[] = {"MOVE ALONG.", "STAY OUT OF TROUBLE.", "I'M WATCHING YOU."};
const char *const EJECTED_LINES[] = {"THAT WAS MY CAR!", "GIVE IT BACK!", "YOU'LL PAY FOR THAT!", "I'M CALLING THE COPS!"};
const char *const SHOVE_LINES[] = {"OW! HELP!", "HEY! STOP THAT!", "POLICE!", "WHAT IS WRONG WITH YOU?", "HELP!"};
const char *const JACKED_LINES[] = {"THAT WAS MY CAR!", "HEY! COME BACK!", "I'M CALLING THE COPS!", "STOP! THIEF!"};

const char *pickLine(const char *const *lines, int count) { return lines[(rnd() >> 8) % count]; }

inline Person *nearPerson(float reach = 0.42f) {
  if (!onFoot) return nullptr;
  Person *best = nullptr;
  float bestD = reach;
  for (auto &p : people) {
    if (!p.mood || p.mood == LIES) continue;
    const float d = hypotf(p.x - foot.x, p.y - foot.y);
    if (d >= bestD) continue;
    bestD = d;
    best = &p;
  }
  return best;
}

bool canTalk() { return onFoot && nearPerson() != nullptr; }

void talkNearby() {
  if (!onFoot) return;
  foot.autoWalk = false;
  Person *p = nearPerson();
  if (!p) return;
  mtz_audio::play(mtz_audio::Sfx::TALK);
  if (isPolice(p->who)) say(pickLine(POLICE_LINES, sizeof POLICE_LINES / sizeof *POLICE_LINES));
  else if (p->ejected) say(pickLine(EJECTED_LINES, sizeof EJECTED_LINES / sizeof *EJECTED_LINES));
  else say(pickLine(TALK_LINES, sizeof TALK_LINES / sizeof *TALK_LINES));
}

void shoveNearby() {
  if (!onFoot || foot.down) return;
  foot.autoWalk = false;
  Person *p = nearPerson();
  if (!p) return;
  const float dx = p->x - foot.x, dy = p->y - foot.y;
  const float d = max(0.01f, hypotf(dx, dy));
  const float ux = dx / d, uy = dy / d;
  stats::onShove(isPolice(p->who));
  const bool fightKo = p->brave && p->fighting && p->fightHp <= 1;
  if (p->brave && p->fighting && p->fightHp > 1) {
    p->fightHp--;
    p->anger = max(p->anger, 5.0f);
    p->attack = max(p->attack, 0.55f);
    const float nx = p->x + ux * 0.14f, ny = p->y + uy * 0.14f;
    if (!closed(nx, ny)) { p->x = nx; p->y = ny; }
    mark(*p);
    mtz_audio::play(mtz_audio::Sfx::SHOVE);
    say(fightLine(*p));
    addFootStars(isPolice(p->who) ? 2 : 1);
    for (auto &o : people) {
      if (!o.mood || &o == p) continue;
      if (hypotf(o.x - p->x, o.y - p->y) < 1.4f) o.scared = max(o.scared, 2.2f);
    }
    return;
  }
  if (p->brave) {
    if (p->fightHp > 1) p->fightHp--;
    else { p->fightHp = 0; p->fighting = false; p->anger = 0; }
  }
  knock(*p, ux * 0.65f, uy * 0.65f);
  if (fightKo) stats::onFightWon();
  mtz_audio::play(mtz_audio::Sfx::SHOVE);
  if (p->brave && p->fightHp > 0) say(fightLine(*p));
  else say(pickLine(SHOVE_LINES, sizeof SHOVE_LINES / sizeof *SHOVE_LINES));
  addFootStars(isPolice(p->who) ? 2 : 1);
  for (auto &o : people) {
    if (!o.mood || &o == p) continue;
    if (hypotf(o.x - p->x, o.y - p->y) < 1.4f) o.scared = max(o.scared, 2.2f);
  }
}

// A driver who is taken out of a car becomes a pedestrian walking away.
void ejectDriver(const Body &b) {
  Person *slot = nullptr;
  float far = -1;
  for (auto &p : people) {
    if (!p.mood) {
      slot = &p;
      break;
    }
    const float d = fabsf(p.x - b.x) + fabsf(p.y - b.y);
    if (d > far) {
      far = d;
      slot = &p;
    }
  }
  if (!slot) return;
  uint32_t used = 1;
  for (auto &p : people)
    if (p.mood && &p != slot) used |= 1u << p.who;
  int who = 1 + (rnd() >> 8) % (PEOPLE - 1);
  while (used >> who & 1) who = who % (PEOPLE - 1) + 1;
  float x = b.x + b.s * 0.17f, y = b.y - b.c * 0.17f;
  if (closed(x, y)) {
    x = b.x - b.s * 0.17f;
    y = b.y + b.c * 0.17f;
  }
  if (closed(x, y)) {
    x = b.x;
    y = b.y;
  }
  Person p = {};
  p.x = x;
  p.y = y;
  p.mood = WALKS;
  p.who = (uint8_t)who;
  p.off = 0.385f;
  p.speed = 0.13f + (rnd() >> 8 & 31) / 1000.0f;
  p.dir = 0;
  mark(p);
  findWay(p);
  p.scared = 1.5f;
  p.ejected = true;
  p.brave = true;
  p.fightHp = WORLD_FIGHT_HITS;
  *slot = p;
  for (auto &o : people) {
    if (!o.mood || &o == slot) continue;
    if (hypotf(o.x - b.x, o.y - b.y) < 1.2f) o.scared = max(o.scared, 2.2f);
  }
  if ((rnd() & 3) != 0) say(pickLine(JACKED_LINES, sizeof JACKED_LINES / sizeof *JACKED_LINES));
}

// The car the player is driving turns into a parked body, and the walker
// appears next to its door.
Body *exitCar() {
  if (onFoot) return nullptr;
  if (meHero) heroColor = mePaint;
  int slot = TRAFFIC;
  float far = -1;
  for (int i = TRAFFIC; i < TRAFFIC + PUSHED; i++) {
    Body &c = bodies[i];
    if (!c.hero) c.fromPlayer = false;
    if (c.hero) continue;   // never overwrite the parked hero car
    const float d = c.mode ? fabsf(c.x - me.x) + fabsf(c.y - me.y) : 1e9f;
    if (d > far) {
      far = d;
      slot = i;
    }
  }
  if (bodies[slot].mode && bodies[slot].fromRoadside) setBit(taken, bodies[slot].key, false);
  Body &b = bodies[slot];
  b = {};
  b.mode = LOOSE;
  b.x = me.x;
  b.y = me.y;
  b.h = wrapAngle(me.h);
  b.c = cosf(b.h);
  b.s = sinf(b.h);
  b.paint = mePaint;
  b.fromPlayer = true;
  b.hero = meHero;
  mark(b);

  const float c = cosf(me.h), s = sinf(me.h);
  float fx = me.x, fy = me.y;
  const float spots[4][2] = {{me.x + s * 0.18f, me.y - c * 0.18f},
                             {me.x - s * 0.18f, me.y + c * 0.18f},
                             {me.x - c * 0.24f, me.y - s * 0.24f},
                             {me.x + c * 0.24f, me.y + s * 0.24f}};
  for (auto &p : spots)
    if (footSpotFree(p[0], p[1])) {
      fx = p[0];
      fy = p[1];
      break;
    }

  foot = {};
  foot.x = fx;
  foot.y = fy;
  foot.h = me.h;
  foot.who = FOOT_WHO;
  foot.dir = (uint8_t)((int)lroundf(foot.h / QUARTER_TURN) & 3);
  onFoot = true;
  copSiren = false;
  mtz_audio::play(mtz_audio::Sfx::DOOR);
  setCameraHeight(FOOT_CAMH);
  me.v = 0;
  boostLeft = 0;
  driveOn = false;
  reversing = false;
  backHeldPrev = false;
  grabTarget = -1;
  grabLeft = grabTotal = 0;
  toTurn = 0;
  me.camH = foot.h;
  footCamDist = FOOT_CAMDIST;
  meHero = false;
  syncMeToFoot();
  moveCamera(1.0f);
  return &b;
}

// The hero car bursts into flames: the player is thrown out and the wreck sits
// burning for a few seconds before regenerating at the safe house.
void heroCatchFire() {
  if (heroBurning) return;
  heroBurning = true;
  heroBurnT = HERO_BURN_SECONDS;
  heroHealth = 0;
  heroCrashCool = 0;
  if (!onFoot) {
    if (meHero) heroColor = mePaint;
    if (Body *b = exitCar()) {
      b->hero = true;
      b->burning = true;
      b->burnT = HERO_BURN_SECONDS;
    }
  }
  if (health > 1) health -= 1;
}

// A stolen or ordinary car can catch fire and simply burn away.
void carCatchFire() {
  if (onFoot || meHero) return;
  if (mePaint == COPCAR) stats::onPoliceCarBurned();
  if (Body *b = exitCar()) {
    b->hero = false;
    b->burning = true;
    b->burnT = WORLD_CAR_BURN_SECONDS;
  }
  if (health > 1) health -= 1;
}

// Regenerate the hero car right next to the player after its wreck burns out.
void respawnHero() {
  heroBurning = false;
  heroBurnT = 0;
  heroHealth = HERO_HEALTH_MAX;
  heroCrashCool = 0;
  heroCatchFirePending = false;
  for (auto &b : bodies) if (b.mode && b.hero) b = {};
  const float h = onFoot ? foot.h : me.h;
  const float px = onFoot ? foot.x : me.x, py = onFoot ? foot.y : me.y;
  const float c = cosf(h), s = sinf(h);
  const float spots[4][2] = {{px + s * 0.38f, py - c * 0.38f},
                             {px - s * 0.38f, py + c * 0.38f},
                             {px - c * 0.45f, py - s * 0.45f},
                             {px + c * 0.45f, py + s * 0.45f}};
  auto spotFree = [&](float x, float y) {
    if (closed(x, y) || wet(x, y)) return false;
    for (auto &b : bodies)
      if (b.mode && fabsf(b.x - x) < 0.28f && fabsf(b.y - y) < 0.28f) return false;
    return true;
  };
  float x = px, y = py;
  for (auto &q : spots)
    if (spotFree(q[0], q[1])) { x = q[0]; y = q[1]; break; }
  placeParkedBody(x, y, h, heroColor, true);
  say("HERO CAR REGENERATED!", 2.6f);
}

void enterBody(int idx, bool moving = false) {
  Body b = bodies[idx];
  if (!b.mode || b.burning) return;
  if (b.mode == DRIVES || b.mode == CHASES) {
    goals::onDriverTaken(b.driver);
    ejectDriver(b);
  }
  if (b.paint == COPCAR) goals::onPoliceCarTaken();
  me.x = b.x;
  me.y = b.y;
  me.h = wrapAngle(b.h);
  me.v = moving ? b.v : 0;
  me.turn = 0;
  mePaint = b.paint;
  meHero = b.hero;
  if (b.hero) heroColor = b.paint;
  copSiren = mePaint == COPCAR;
  toTurn = 0;
  bodies[idx] = {};
  foot = {};
  onFoot = false;
  footStep = 0;
  grabTarget = -1;
  grabLeft = grabTotal = 0;
  mtz_audio::play(mtz_audio::Sfx::DOOR);
  driveOn = moving && b.v > 0.05f;
  reversing = false;
  backHeldPrev = false;
  setCameraHeight(CAR_CAMH);
  camDist = CAR_CAMDIST;
  me.camH = me.h;
  moveCamera(1.0f);
  good = {me.x, me.y};
}

void enterRoadside(int cx, int cy, int k) {
  const Roadside r = roadside(cx, cy, k);
  if (!r.car) return;
  Body *p = wake(r);
  if (!p) return;
  enterBody((int)(p - bodies));
}

// ---------- Moving-car trade --------------------------------------------------------
void beginGrab(int idx) {
  const Body &b = bodies[idx];
  if (!b.mode) return;
  foot.autoWalk = false;
  grabTarget = idx;
  grabTotal = b.driver == POLITE ? 0.25f : b.driver == NERVOUS ? 0.42f : 0.45f;
  grabLeft = grabTotal;
  foot.go = foot.spin = foot.v = 0;
  foot.down = false;
  mtz_audio::play(mtz_audio::Sfx::DOOR);
}

void updateGrab(float dt) {
  if (grabTarget < 0) return;
  if (grabTarget >= BODIES || !bodies[grabTarget].mode) {
    grabTarget = -1;
    grabLeft = 0;
    return;
  }
  Body &b = bodies[grabTarget];
  const float side = 0.18f;
  float fx = b.x + b.s * side, fy = b.y - b.c * side;
  if (closed(fx, fy)) {
    fx = b.x - b.s * side;
    fy = b.y + b.c * side;
  }
  if (closed(fx, fy)) {
    fx = b.x;
    fy = b.y;
  }
  foot.x = fx;
  foot.y = fy;
  foot.h = wrapAngle(b.h);
  foot.dir = (uint8_t)((int)lroundf(foot.h / QUARTER_TURN) & 3);
  foot.v = 0;
  foot.go = foot.spin = 0;
  syncMeToFoot();
  const float breakSpeed = b.driver == AGGRESSIVE ? 0.52f : b.driver == NERVOUS ? 0.60f : 0.80f;
  if (b.v > breakSpeed) {   // the driver shook the walker off
    const float vx = b.vx + b.c * b.v, vy = b.vy + b.s * b.v;
    grabTarget = -1;
    grabLeft = 0;
    knockFoot(vx, vy);
    hurtPlayer(1);
    foot.safe = 1.2f;
    return;
  }
  grabLeft -= dt;
  if (grabLeft <= 0) {
    const int idx = grabTarget;
    grabTarget = -1;
    grabLeft = grabTotal = 0;
    enterBody(idx, true);
  }
}

// E while driving: get out. E while walking: take a stopped car, grab a moving
// one, or talk to a nearby pedestrian.
void useVehicle() {
  if (!onFoot) {
    exitCar();
    return;
  }
  if (grabTarget >= 0) return;
  foot.autoWalk = false;
  const CarTarget t = findCar();
  if (!t.found) {
    talkNearby();
    return;
  }
  if (t.roadside) {
    enterRoadside(t.cx, t.cy, t.k);
    return;
  }
  if (t.speed <= 0.10f) enterBody(t.index);
  else beginGrab(t.index);
}

// Put the walker at the safe-house door (or the starting corner).
void moveFootToSafeHouse() {
  float x = 28.43f, y = 43.4f;
  for (int i = 0; i < venueCount; i++)
    if (venues[i].kind == V_SAFE) { x = venues[i].x; y = venues[i].y; break; }
  foot = {};
  foot.x = x;
  foot.y = y;
  foot.h = -QUARTER_TURN;
  foot.who = FOOT_WHO;
  foot.dir = (uint8_t)((int)lroundf(foot.h / QUARTER_TURN) & 3);
  foot.safe = 1.5f;
  onFoot = true;
  setCameraHeight(FOOT_CAMH);
  me.v = 0;
  driveOn = false;
  reversing = false;
  backHeldPrev = false;
  boostLeft = 0;
  toTurn = 0;
  footStep = 0;
  meHero = false;
  me.camH = foot.h;
  footCamDist = FOOT_CAMDIST;
  syncMeToFoot();
  moveCamera(1.0f);
}

void wakeFromHit() {
  outFor = 0;
  health = MAX_HEALTH;
  moveFootToSafeHouse();
  say("BACK ON YOUR FEET.", 2.0f);
}

// Caught while driving: the car goes to the impound lot and the player wakes at
// the safe house on foot.
void impoundPlayerCar() {
  if (!onFoot) {
    if (meHero) heroColor = mePaint;
    impoundedPaint = mePaint;
    impoundedHero = meHero;
    carImpounded = true;
    if (Body *b = exitCar()) *b = {};
  }
  moveFootToSafeHouse();
  say("CAR IMPOUNDED.", 2.4f);
}

void startOnFoot() {
  if (!onFoot) exitCar();
}

}  // namespace world
