#pragma once
// Player-state save (Option A): position, on-foot/car state, health, coins,
// wanted stars, impound and last parked car. Traffic and people regenerate.
#include <string.h>

namespace world {

const uint32_t SAVE_MAGIC = 0x4D545331u;   // "MTS1"
const uint16_t SAVE_VERSION = 1;

struct SavedGame {
  uint32_t magic;
  uint16_t version;
  uint8_t ride;              // 0 = Free City, 1 = Street Mode
  uint8_t onFoot;
  uint8_t paint;
  uint8_t copSiren;
  uint8_t carImpounded;
  uint8_t impoundedPaint;
  uint8_t hasParked;
  uint8_t parkedPaint;
  uint8_t driveOn;
  uint8_t reserved;
  int16_t health;
  int32_t coins;
  int32_t stars;
  int32_t copHits;
  float x, y, h;
  float starLeft, starNew, hitLeft;
  float parkedX, parkedY, parkedH;
};
const int SAVE_BYTES = (int)sizeof(SavedGame);

bool validSave(const uint8_t *buf, int len, uint8_t *rideOut = nullptr) {
  if (!buf || len < SAVE_BYTES) return false;
  SavedGame s;
  memcpy(&s, buf, sizeof s);
  if (s.magic != SAVE_MAGIC || s.version != SAVE_VERSION || s.ride > 1 || s.onFoot > 1) return false;
  if (s.paint > 5 || s.impoundedPaint > 5 || s.parkedPaint > 5) return false;
  if (rideOut) *rideOut = s.ride;
  return true;
}

bool writePlayerSave(uint8_t *buf, int maxLen, uint8_t ride) {
  if (!buf || maxLen < SAVE_BYTES || ride > 1) return false;
  SavedGame s = {};
  s.magic = SAVE_MAGIC;
  s.version = SAVE_VERSION;
  s.ride = ride;
  s.onFoot = onFoot ? 1 : 0;
  s.paint = mePaint;
  s.copSiren = (copSiren && mePaint == COPCAR) ? 1 : 0;
  s.carImpounded = carImpounded ? 1 : 0;
  s.impoundedPaint = impoundedPaint;
  s.health = (int16_t)health;
  s.coins = coins;
  s.stars = stars;
  s.copHits = copHits;
  s.starLeft = starLeft;
  s.starNew = starNew;
  s.hitLeft = hitLeft;
  s.driveOn = driveOn ? 1 : 0;
  if (onFoot) {
    s.x = foot.x;
    s.y = foot.y;
    s.h = foot.h;
  } else {
    s.x = me.x;
    s.y = me.y;
    s.h = me.h;
  }
  for (auto &b : bodies) {
    if (b.mode && b.fromPlayer) {
      s.hasParked = 1;
      s.parkedPaint = b.paint;
      s.parkedX = b.x;
      s.parkedY = b.y;
      s.parkedH = b.h;
      break;
    }
  }
  memcpy(buf, &s, sizeof s);
  return true;
}

bool applyPlayerSave(const uint8_t *buf, int len) {
  if (!validSave(buf, len)) return false;
  SavedGame s;
  memcpy(&s, buf, sizeof s);
  onFoot = s.onFoot != 0;
  mePaint = s.paint;
  copSiren = (s.copSiren != 0) && mePaint == COPCAR && !onFoot;
  carImpounded = s.carImpounded != 0;
  impoundedPaint = s.impoundedPaint;
  health = constrain((int)s.health, 1, MAX_HEALTH);
  coins = max(0, s.coins);
  stars = constrain(s.stars, 0, MAX_STARS);
  copHits = max(0, s.copHits);
  starLeft = s.starLeft;
  starNew = s.starNew;
  hitLeft = s.hitLeft;
  held = 0;
  outFor = 0;
  caughtFor = 0;
  seen = false;
  boostLeft = boostCool = 0;
  grabTarget = -1;
  grabLeft = grabTotal = 0;
  speechText = nullptr;
  speechLeft = 0;
  manualDrive = s.ride == 1;
  if (onFoot) {
    foot = {};
    foot.x = s.x;
    foot.y = s.y;
    foot.h = wrapAngle(s.h);
    foot.who = FOOT_WHO;
    foot.dir = (uint8_t)((int)lroundf(foot.h / QUARTER_TURN) & 3);
    foot.safe = 1.0f;
    setCameraHeight(FOOT_CAMH);
    me.v = 0;
    driveOn = false;
    reversing = false;
    backHeldPrev = false;
    toTurn = 0;
    footStep = 0;
    me.camH = foot.h;
    footCamDist = FOOT_CAMDIST;
    syncMeToFoot();
    moveCamera(1.0f);
    if (s.hasParked) placeParkedBody(s.parkedX, s.parkedY, s.parkedH, s.parkedPaint);
  } else {
    foot = {};
    onFoot = false;
    me.x = s.x;
    me.y = s.y;
    me.h = wrapAngle(s.h);
    me.v = 0;
    me.turn = 0;
    toTurn = 0;
    driveOn = s.driveOn != 0;
    reversing = false;
    backHeldPrev = false;
    setCameraHeight(CAR_CAMH);
    camDist = CAR_CAMDIST;
    me.camH = me.h;
    moveCamera(1.0f);
    good = {me.x, me.y};
  }
  return true;
}

}  // namespace world
