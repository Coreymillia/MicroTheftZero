#pragma once
// The free city mode: begin, one step, one picture. The rest of the game only
// uses this file.
#include "stats.h"
#include "goals.h"
#include "crashes.h"
#include "people.h"
#include "doors.h"
#include "beach.h"
#include "hud.h"
#include "foot.h"
#include "jobs.h"
#include "snipes.h"
#include "repairs.h"
#include "services.h"
#include "save.h"

namespace world {

bool byItself = true;   // nobody plays: the car drives by itself

void reset() {          // a new game
  onFoot = false;
  foot = {};
  manualDrive = false;
  driveOn = false;
  health = MAX_HEALTH;
  outFor = 0;
  grabTarget = -1;
  grabLeft = grabTotal = 0;
  carImpounded = false;
  impoundedHero = false;
  impoundedPaint = 0;
  heroHealth = HERO_HEALTH_MAX;
  heroCrashCool = 0;
  heroBurning = false;
  heroCatchFirePending = false;
  heroBurnT = 0;
  hurtSafe = 0;
  carFireCool = 0;
  carFirePending = false;
  heroArmor = heroEngine = heroTurbo = 0;
  heroColor = HERO_PAINT;
  job = {};
  speechText = nullptr;
  speechLeft = 0;
  reversing = false;
  backHeldPrev = false;
  setCameraHeight(CAR_CAMH);
  startSky();
  placeRoadside();
  placeBeach();
  placeCar();
  placeTraffic();
  placePolice();
  placeCoins();
  placePeople();
  placeSnipes();
  placeRepairKits();
  serviceOption = SVC_REPAIR;
}

void init() {           // once, after the start
  rndState = esp_random() | 1;
  buildMap();
  placeVenues();
  makeTables();
  makePalm();
  makeClouds();
  makeNearest();
  reset();
}

void update(float dt, int clicks = 0, int turn = 0, int move = 0, int holdTurn = 0, int holdMove = 0, bool boost = false) {
  me.t += dt;
  if (speechLeft > 0) {
    speechLeft -= dt;
    if (speechLeft <= 0) speechText = nullptr;
  }
  if (heroCrashCool > 0) heroCrashCool = max(0.0f, heroCrashCool - dt);
  if (hurtSafe > 0) hurtSafe = max(0.0f, hurtSafe - dt);
  if (carFireCool > 0) carFireCool = max(0.0f, carFireCool - dt);
  if (heroBurning) {
    heroBurnT -= dt;
    if (heroBurnT <= 0) respawnHero();
  }
  if (caughtFor > 0) {  // everything stands still, only the message and the sky move
    me.v = 0;
    moveSky(dt, rnd());
    if ((caughtFor -= dt) <= 0) {
      const bool wasDriving = !onFoot;
      letGo();
      if (wasDriving) impoundPlayerCar();
    }
    return;
  }
  if (outFor > 0) {     // knocked out by a car: wake up at the safe house
    me.v = 0;
    moveSky(dt, rnd());
    if ((outFor -= dt) <= 0) wakeFromHit();
    return;
  }
  if (boostLeft > 0) boostLeft = max(0.0f, boostLeft - dt);
  if (boostCool > 0) boostCool = max(0.0f, boostCool - dt);
  if (manualDrive && !onFoot) {
    const bool fwd = holdMove > 0 || move > 0;
    const bool backHeld = holdMove < 0;
    const bool backTap = move < 0;
    if (fwd) {
      driveOn = true;
      reversing = false;
    }
    if (driveOn && (backHeld || backTap)) {
      driveOn = false;          // back first stops the auto driving
      reversing = false;
    } else if (!driveOn && backHeld && !backHeldPrev && me.v <= 0.08f) {
      reversing = true;         // a fresh hold while stopped backs up
    }
    if (!backHeld) reversing = false;   // letting go stops the reverse
    backHeldPrev = backHeld;
  }
  if (onFoot) {
    moveFoot(dt, turn, move, holdTurn, holdMove);
  } else {
    if (byItself) driveItself(dt);
    else drivePlayer(dt, manualDrive ? turn : clicks, boost);
    me.x += cosf(me.h) * me.v * dt;
    me.y += sinf(me.h) * me.v * dt;
  }
  movePolice(dt);
  moveBodies(dt);
  moveFallen(dt);
  moveBeach(dt);
  bumps();
  if (heroCatchFirePending) {
    heroCatchFirePending = false;
    heroCatchFire();
  }
  if (carFirePending) {
    carFirePending = false;
    carCatchFire();
  }
  if (onFoot) {
    updateGrab(dt);
    if (onFoot && grabTarget < 0) collideFoot(dt);
  }
  coolDown(dt);
  moveCoins(dt);
  movePeople(dt);
  updateJob(dt);
  updateSnipes(dt);
  updateRepairKits(dt);
  moveSky(dt, rnd());
  moveCamera(dt);
}

// Draws into a frame with one byte per pixel; `rgb` holds the colors. After that
// menus can draw on top through `gfx`.
void begin(uint8_t *frame) {
  fb = frame;
  gfx = &canvas;
  colors();
}
void render(uint8_t *frame, bool hud) {
  begin(frame);
  placeEye();
  drawColumns((uint32_t)(eye.x * 65536), (uint32_t)(eye.y * 65536), eye.C, eye.S, (int)lroundf(me.camH * 1024 / FULL_TURN) & 1023);
  drawGround(eye.x, eye.y, eye.c, eye.s);
  drawThings();
  drawRain();
  if (hud) drawHud();
}
void renderMap(uint8_t *frame) {
  begin(frame);
  drawBigMap();
}

}  // namespace world
