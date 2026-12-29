#pragma once
// Player-state save (Option A): position, on-foot/car state, health, coins,
// wanted stars, impound, last parked car and the owned hero car. Traffic and
// people regenerate.
#include <string.h>

namespace world {

const uint32_t SAVE_MAGIC = 0x4D545331u;   // "MTS1"
const uint16_t SAVE_VERSION = 4;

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
  // Version 2: owned hero car.
  uint8_t meHero;
  uint8_t hasHero;
  uint8_t heroPaint;
  uint8_t impoundedHero;
  float heroX, heroY, heroH;
  // Version 3: hero durability, upgrades and fire/regeneration state.
  uint8_t heroArmor, heroEngine, heroTurbo;
  uint8_t heroBurning, heroColor;
  float heroHealth, heroBurnT;
  // Version 4: active city job.
  uint8_t jobType, jobStage;
  int16_t jobReward;
  float jobPickupX, jobPickupY, jobDropX, jobDropY, jobTimeLeft;
};

// Layout of version 3 saves (migrated to v4 defaults).
struct SavedGameV3 {
  uint32_t magic;
  uint16_t version;
  uint8_t ride;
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
  uint8_t meHero;
  uint8_t hasHero;
  uint8_t heroPaint;
  uint8_t impoundedHero;
  float heroX, heroY, heroH;
  uint8_t heroArmor, heroEngine, heroTurbo;
  uint8_t heroBurning, heroColor;
  float heroHealth, heroBurnT;
};

// Layout of version 2 saves (accepted and migrated to v3 defaults).
struct SavedGameV2 {
  uint32_t magic;
  uint16_t version;
  uint8_t ride;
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
  uint8_t meHero;
  uint8_t hasHero;
  uint8_t heroPaint;
  uint8_t impoundedHero;
  float heroX, heroY, heroH;
};

// Layout of version 1 saves (still accepted so old progress survives).
struct OldSavedGame {
  uint32_t magic;
  uint16_t version;
  uint8_t ride;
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

bool parseSave(const uint8_t *buf, int len, SavedGame &s) {
  s = {};
  if (!buf || len < 8) return false;
  uint32_t magic;
  uint16_t version;
  memcpy(&magic, buf, 4);
  memcpy(&version, buf + 4, 2);
  if (magic != SAVE_MAGIC) return false;
  if (version == SAVE_VERSION) {
    if (len < SAVE_BYTES) return false;
    memcpy(&s, buf, sizeof s);
  } else if (version == 3) {
    if (len < (int)sizeof(SavedGameV3)) return false;
    memcpy(&s, buf, sizeof(SavedGameV3));
  } else if (version == 2) {
    if (len < (int)sizeof(SavedGameV2)) return false;
    memcpy(&s, buf, sizeof(SavedGameV2));
    s.heroHealth = HERO_HEALTH_MAX;
    s.heroColor = s.hasHero ? s.heroPaint : (s.meHero ? s.paint : HERO_PAINT);
  } else if (version == 1) {
    if (len < (int)sizeof(OldSavedGame)) return false;
    memcpy(&s, buf, sizeof(OldSavedGame));
    s.heroHealth = HERO_HEALTH_MAX;
    s.heroColor = HERO_PAINT;
  } else {
    return false;
  }
  return true;
}

bool validSave(const uint8_t *buf, int len, uint8_t *rideOut = nullptr) {
  SavedGame s;
  if (!parseSave(buf, len, s)) return false;
  if (s.ride > 1 || s.onFoot > 1) return false;
  if (s.paint > 6 || s.impoundedPaint > 6 || s.parkedPaint > 6 || s.heroPaint > 6 || s.heroColor > 6) return false;
  if (s.heroArmor > HERO_UPGRADE_MAX || s.heroEngine > HERO_UPGRADE_MAX || s.heroTurbo > HERO_UPGRADE_MAX) return false;
  if (s.heroBurning > 1) return false;
  if (s.heroHealth < 0.0f || s.heroHealth > HERO_HEALTH_MAX + 0.01f) return false;
  if (s.jobType > 2 || s.jobStage > 1) return false;
  if (s.jobReward < 0 || s.jobReward > 1000) return false;
  if (s.jobTimeLeft < 0.0f || s.jobTimeLeft > 600.0f) return false;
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
  s.meHero = meHero ? 1 : 0;
  s.impoundedHero = impoundedHero ? 1 : 0;
  s.heroArmor = heroArmor;
  s.heroEngine = heroEngine;
  s.heroTurbo = heroTurbo;
  s.heroBurning = heroBurning ? 1 : 0;
  s.heroColor = heroColor;
  s.heroHealth = heroHealth;
  s.heroBurnT = heroBurnT;
  s.jobType = job.type;
  s.jobStage = job.stage;
  s.jobReward = job.reward;
  s.jobPickupX = job.pickupX;
  s.jobPickupY = job.pickupY;
  s.jobDropX = job.dropX;
  s.jobDropY = job.dropY;
  s.jobTimeLeft = job.timeLeft;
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
    if (!b.mode || !b.fromPlayer) continue;
    if (b.hero) {
      s.hasHero = 1;
      s.heroPaint = b.paint;
      s.heroX = b.x;
      s.heroY = b.y;
      s.heroH = b.h;
    } else if (!s.hasParked) {
      s.hasParked = 1;
      s.parkedPaint = b.paint;
      s.parkedX = b.x;
      s.parkedY = b.y;
      s.parkedH = b.h;
    }
  }
  memcpy(buf, &s, sizeof s);
  return true;
}

bool applyPlayerSave(const uint8_t *buf, int len) {
  SavedGame s;
  if (!parseSave(buf, len, s) || !validSave(buf, len)) return false;
  onFoot = s.onFoot != 0;
  mePaint = s.paint;
  copSiren = (s.copSiren != 0) && mePaint == COPCAR && !onFoot;
  carImpounded = s.carImpounded != 0;
  impoundedPaint = s.impoundedPaint;
  impoundedHero = s.impoundedHero != 0;
  heroArmor = min<uint8_t>(s.heroArmor, HERO_UPGRADE_MAX);
  heroEngine = min<uint8_t>(s.heroEngine, HERO_UPGRADE_MAX);
  heroTurbo = min<uint8_t>(s.heroTurbo, HERO_UPGRADE_MAX);
  heroHealth = constrain(s.heroHealth, 0.0f, HERO_HEALTH_MAX);
  heroCrashCool = 0;
  heroCatchFirePending = false;
  hurtSafe = 0;
  footStarCool = 0;
  carFireCool = 0;
  carFirePending = false;
  heroBurning = s.heroBurning != 0;
  heroBurnT = heroBurning ? max(0.1f, s.heroBurnT) : 0.0f;
  heroColor = s.heroColor <= 6 ? s.heroColor : HERO_PAINT;
  if (!heroBurning && heroHealth <= 0.0f) heroHealth = HERO_HEALTH_MAX;
  job = {};
  if (s.jobType >= JOB_DELIVERY && s.jobType <= JOB_TAXI) {
    job.type = s.jobType;
    job.stage = s.jobStage;
    job.reward = s.jobReward;
    job.pickupX = s.jobPickupX;
    job.pickupY = s.jobPickupY;
    job.dropX = s.jobDropX;
    job.dropY = s.jobDropY;
    job.timeLeft = s.jobTimeLeft;
  }
  health = constrain((int)s.health, 1, MAX_HEALTH);
  coins = max(0, s.coins);
  stats::setCoinsHeld(coins);
  goals::onWallet(coins);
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
  meHero = false;
  auto restoreParked = [&]() {
    Body *hb = nullptr;
    if (s.hasHero && !meHero) hb = placeParkedBody(s.heroX, s.heroY, s.heroH, s.heroPaint, true);
    if (hb && heroBurning) hb->burning = true;
    if (s.hasParked) placeParkedBody(s.parkedX, s.parkedY, s.parkedH, s.parkedPaint);
  };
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
    restoreParked();
  } else {
    foot = {};
    onFoot = false;
    meHero = s.meHero != 0;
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
    restoreParked();
  }
  return true;
}

}  // namespace world
