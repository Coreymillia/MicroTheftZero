#pragma once
// Career goals/milestones, persisted separately from the player-state save so
// they survive both Continue and New Game.
#include <stdint.h>
#include <stdio.h>
#include <string.h>

namespace goals {

enum Id : uint8_t { COINS10, COINS50, COINS100, DRIVERS, VENUES, ARCADE, POLICE, SAFE, WANTED5, COUNT };
const uint32_t MAGIC = 0x4D54474Cu;   // "MTGL"
const uint16_t VERSION = 1;

struct State {
  uint32_t magic;
  uint16_t version;
  uint16_t doneMask;
  int32_t totalCoins;
  uint8_t driverMask;
  uint8_t venueMask;
  uint8_t reserved[2];
};
State state = {MAGIC, VERSION, 0, 0, 0, 0, {0, 0}};
bool dirty = false;
const char *announce = nullptr;

const char *const LABELS[COUNT] = {
  "COLLECT 10 COINS", "COLLECT 50 COINS", "COLLECT 100 COINS", "ALL DRIVER TYPES", "ALL 5 VENUES",
  "WIN THE ARCADE", "STEAL A POLICE CAR", "SAFE HOUSE ESCAPE", "REACH 5 STARS",
};

bool isDone(int id) { return id >= 0 && id < COUNT && ((state.doneMask >> id) & 1); }
int doneCount() {
  int n = 0;
  for (int i = 0; i < COUNT; i++) n += isDone(i) ? 1 : 0;
  return n;
}
int driverCount() { return (state.driverMask & 1) + ((state.driverMask >> 1) & 1) + ((state.driverMask >> 2) & 1); }
int venueCount() { return (state.venueMask & 1) + ((state.venueMask >> 1) & 1) + ((state.venueMask >> 2) & 1) + ((state.venueMask >> 3) & 1) + ((state.venueMask >> 4) & 1); }

bool unlock(Id id) {
  const uint16_t bit = (uint16_t)(1u << id);
  if (state.doneMask & bit) return false;
  state.doneMask |= bit;
  announce = LABELS[id];
  dirty = true;
  return true;
}

void onCoins(int n) {
  if (n <= 0) return;
  state.totalCoins += n;
  dirty = true;
  if (state.totalCoins >= 10) unlock(COINS10);
  if (state.totalCoins >= 50) unlock(COINS50);
  if (state.totalCoins >= 100) unlock(COINS100);
}
void onDriverTaken(int driver) {
  if (driver < 0 || driver > 2) return;
  state.driverMask |= (uint8_t)(1u << driver);
  dirty = true;
  if (driverCount() >= 3) unlock(DRIVERS);
}
void onVenueVisited(int kind) {
  if (kind < 0 || kind >= 5) return;
  state.venueMask |= (uint8_t)(1u << kind);
  dirty = true;
  if (venueCount() >= 5) unlock(VENUES);
}
void onArcadeWin() { unlock(ARCADE); }
void onPoliceCarTaken() { unlock(POLICE); }
void onSafeHouseCleared() { unlock(SAFE); }
void onWantedMax() { unlock(WANTED5); }

const char *takeAnnouncement() {
  const char *r = announce;
  announce = nullptr;
  return r;
}

const int SAVE_BYTES = (int)sizeof(State);
int writeState(uint8_t *buf, int maxLen) {
  if (!buf || maxLen < SAVE_BYTES) return 0;
  state.magic = MAGIC;
  state.version = VERSION;
  memcpy(buf, &state, sizeof state);
  return SAVE_BYTES;
}
bool readState(const uint8_t *buf, int len) {
  if (!buf || len < SAVE_BYTES) return false;
  State s;
  memcpy(&s, buf, sizeof s);
  if (s.magic != MAGIC || s.version != VERSION) return false;
  state = s;
  state.magic = MAGIC;
  state.version = VERSION;
  dirty = false;
  announce = nullptr;
  return true;
}

}  // namespace goals
