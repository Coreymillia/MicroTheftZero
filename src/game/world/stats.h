#pragma once
// Lifetime profile statistics and the smoothed play-style rating. Stored
// separately from the run save so it survives both New Game and Continue.
#include <stdint.h>
#include <string.h>

#include "../config.h"

namespace stats {

const uint32_t MAGIC = 0x4D545354u;   // "MTST"
const uint16_t VERSION = 2;

struct State {
  uint32_t magic;
  uint16_t version;
  uint16_t pad;
  float playTime;
  float heat;
  int32_t coinsCollected;
  int32_t peopleHitCar;
  int32_t peopleShoved;
  int32_t fightsWon;
  int32_t policeFights;
  int32_t policeCarsBurned;
  int32_t caught;
  int32_t evaded;
  int32_t starsEarned;
  int32_t jobsDone;
  int32_t deliveries;
  int32_t taxis;
  int32_t snipesTotal;
  int32_t snipes[SNIPE_VARIANTS];
  // Version 2: wallet tracking (held is current run; the rest are lifetime).
  int32_t coinsHeld;
  int32_t coinsSpent;
  int32_t coinsLost;
};
struct OldStateV1 {
  uint32_t magic;
  uint16_t version;
  uint16_t pad;
  float playTime;
  float heat;
  int32_t coinsCollected;
  int32_t peopleHitCar;
  int32_t peopleShoved;
  int32_t fightsWon;
  int32_t policeFights;
  int32_t policeCarsBurned;
  int32_t caught;
  int32_t evaded;
  int32_t starsEarned;
  int32_t jobsDone;
  int32_t deliveries;
  int32_t taxis;
  int32_t snipesTotal;
  int32_t snipes[SNIPE_VARIANTS];
};

State state = {MAGIC, VERSION, 0, 0.0f, 0.0f, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, {0}, 0, 0, 0};
bool dirty = false;

const char *const SNIPE_NAMES[SNIPE_VARIANTS] = {"ROSE", "SKY", "GOLD", "MINT", "LILAC", "PEARL"};

const int SAVE_BYTES = (int)sizeof(State);

void clampHeat() {
  if (state.heat < 0.0f) state.heat = 0.0f;
  if (state.heat > STATS_HEAT_MAX) state.heat = STATS_HEAT_MAX;
}
void addHeat(float v) {
  state.heat += v;
  clampHeat();
  dirty = true;
}
void calm(float v) {
  state.heat -= v;
  clampHeat();
  dirty = true;
}
const char *ratingName() {
  if (state.heat < 15.0f) return "CHILL CRUISER";
  if (state.heat < 35.0f) return "CITY REGULAR";
  if (state.heat < 55.0f) return "TROUBLEMAKER";
  if (state.heat < 78.0f) return "MENACE";
  return "MANIAC";
}
void tick(float dt) {
  state.playTime += dt;
  if (state.heat > 0.0f) {
    state.heat -= dt * STATS_HEAT_COOL_PER_SEC;
    if (state.heat < 0.0f) state.heat = 0.0f;
  }
  dirty = true;
}

void onCoins(int n) {
  if (n <= 0) return;
  state.coinsCollected += n;
  state.coinsHeld += n;
  dirty = true;
  calm(n * STATS_HEAT_COIN);
}
void onCoinsSpent(int n) {
  if (n <= 0) return;
  state.coinsSpent += n;
  state.coinsHeld = state.coinsHeld > n ? state.coinsHeld - n : 0;
  dirty = true;
}
void onCoinsLost(int n) {
  if (n <= 0) return;
  state.coinsLost += n;
  state.coinsHeld = state.coinsHeld > n ? state.coinsHeld - n : 0;
  dirty = true;
}
void setCoinsHeld(int n) {
  state.coinsHeld = n > 0 ? n : 0;
  dirty = true;
}
void onPeopleHitCar() {
  state.peopleHitCar++;
  addHeat(STATS_HEAT_CAR_HIT);
}
void onShove(bool police) {
  state.peopleShoved++;
  addHeat(STATS_HEAT_SHOVE * (police ? 2.0f : 1.0f));
}
void onFightWon() {
  state.fightsWon++;
  addHeat(STATS_HEAT_FIGHT_WIN);
}
void onPoliceFight() {
  state.policeFights++;
  addHeat(STATS_HEAT_POLICE_FIGHT);
}
void onPoliceCarBurned() {
  state.policeCarsBurned++;
  addHeat(STATS_HEAT_COP_BURN);
}
void onCaught() {
  state.caught++;
  addHeat(STATS_HEAT_CAUGHT);
}
void onEvaded() {
  state.evaded++;
  calm(STATS_HEAT_EVADE);
}
void onStarsEarned(int n) {
  if (n > 0) {
    state.starsEarned += n;
    dirty = true;
  }
}
void onJobDone(bool delivery) {
  state.jobsDone++;
  if (delivery) state.deliveries++;
  else state.taxis++;
  calm(STATS_HEAT_JOB);
}
void onSnipe(int variant) {
  if (variant < 0 || variant >= SNIPE_VARIANTS) return;
  state.snipesTotal++;
  state.snipes[variant]++;
  calm(STATS_HEAT_SNIPE);
}

int writeState(uint8_t *buf, int maxLen) {
  if (!buf || maxLen < SAVE_BYTES) return 0;
  state.magic = MAGIC;
  state.version = VERSION;
  memcpy(buf, &state, sizeof state);
  return SAVE_BYTES;
}
bool readState(const uint8_t *buf, int len) {
  if (!buf) return false;
  if (len >= SAVE_BYTES) {
    State s;
    memcpy(&s, buf, sizeof s);
    if (s.magic == MAGIC && s.version == VERSION) {
      state = s;
      state.magic = MAGIC;
      state.version = VERSION;
      if (state.playTime < 0.0f) state.playTime = 0.0f;
      if (state.coinsHeld < 0) state.coinsHeld = 0;
      clampHeat();
      dirty = false;
      return true;
    }
  }
  if (len >= (int)sizeof(OldStateV1)) {
    OldStateV1 o;
    memcpy(&o, buf, sizeof o);
    if (o.magic == MAGIC && o.version == 1) {
      state = {};
      state.magic = MAGIC;
      state.version = VERSION;
      state.pad = o.pad;
      state.playTime = o.playTime;
      state.heat = o.heat;
      state.coinsCollected = o.coinsCollected;
      state.peopleHitCar = o.peopleHitCar;
      state.peopleShoved = o.peopleShoved;
      state.fightsWon = o.fightsWon;
      state.policeFights = o.policeFights;
      state.policeCarsBurned = o.policeCarsBurned;
      state.caught = o.caught;
      state.evaded = o.evaded;
      state.starsEarned = o.starsEarned;
      state.jobsDone = o.jobsDone;
      state.deliveries = o.deliveries;
      state.taxis = o.taxis;
      state.snipesTotal = o.snipesTotal;
      for (int i = 0; i < SNIPE_VARIANTS; i++) state.snipes[i] = o.snipes[i];
      state.coinsHeld = 0;
      state.coinsSpent = 0;
      state.coinsLost = 0;
      if (state.playTime < 0.0f) state.playTime = 0.0f;
      clampHeat();
      dirty = true;
      return true;
    }
  }
  return false;
}

}  // namespace stats
