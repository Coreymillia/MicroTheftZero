#pragma once
// Run goals/milestones. Coin goals track current wallet holdings and unlock
// once per run; all goals reset when a New Game starts and survive Continue.
// Two pages: basics and advanced.
#include <stdint.h>
#include <stdio.h>
#include <string.h>

namespace goals {

enum Id : uint8_t {
  COINS10, COINS50, COINS100, DRIVERS, VENUES, ARCADE, POLICE, SAFE, WANTED5,
  COINS250, COINS500, ARCADE3, CARS25, POLICE3, SAFE3, WANTED5X3, ALL_PAGE1, COUNT
};
const int PAGE1_COUNT = 9;
const int PAGE2_COUNT = 8;
const uint32_t PAGE1_MASK = (1u << PAGE1_COUNT) - 1u;
const uint32_t MAGIC = 0x4D54474Cu;   // "MTGL"
const uint16_t VERSION = 3;

struct State {
  uint32_t magic;
  uint16_t version;
  uint16_t pad;
  uint32_t doneMask;
  int32_t totalCoins;
  uint8_t driverMask;
  uint8_t venueMask;
  uint8_t reserved[2];
  int32_t arcadeWins;
  int32_t carsTaken;
  int32_t policeCarsTaken;
  int32_t safeEscapes;
  int32_t wanted5Count;
};
struct OldState {
  uint32_t magic;
  uint16_t version;
  uint16_t doneMask;
  int32_t totalCoins;
  uint8_t driverMask;
  uint8_t venueMask;
  uint8_t reserved[2];
};
State state = {MAGIC, VERSION, 0, 0, 0, 0, 0, {0, 0}, 0, 0, 0, 0, 0};
bool dirty = false;
const char *announce = nullptr;

const char *const LABELS[COUNT] = {
  "HOLD 10 COINS", "HOLD 50 COINS", "HOLD 100 COINS", "ALL DRIVER TYPES", "ALL 5 VENUES",
  "WIN THE ARCADE", "STEAL A POLICE CAR", "SAFE HOUSE ESCAPE", "REACH 5 STARS",
  "HOLD 250 COINS", "HOLD 500 COINS", "ARCADE WINS 3", "CARS TAKEN 25", "POLICE CARS 3", "SAFE ESCAPES 3",
  "5 STAR RUNS 3", "FINISH PAGE 1",
};

bool isDone(int id) { return id >= 0 && id < COUNT && ((state.doneMask >> id) & 1u); }
int doneCount() {
  int n = 0;
  for (int i = 0; i < COUNT; i++) n += isDone(i) ? 1 : 0;
  return n;
}
int pageCount(int page) { return page == 0 ? PAGE1_COUNT : PAGE2_COUNT; }
int pageDone(int page) {
  const int start = page == 0 ? 0 : PAGE1_COUNT, count = pageCount(page);
  int n = 0;
  for (int i = 0; i < count; i++) n += isDone(start + i) ? 1 : 0;
  return n;
}
int driverCount() { return (state.driverMask & 1) + ((state.driverMask >> 1) & 1) + ((state.driverMask >> 2) & 1); }
int venueCount() { return (state.venueMask & 1) + ((state.venueMask >> 1) & 1) + ((state.venueMask >> 2) & 1) + ((state.venueMask >> 3) & 1) + ((state.venueMask >> 4) & 1); }

bool unlock(Id id) {
  const uint32_t bit = 1u << id;
  if (state.doneMask & bit) return false;
  state.doneMask |= bit;
  announce = LABELS[id];
  dirty = true;
  if (id < PAGE1_COUNT && (state.doneMask & PAGE1_MASK) == PAGE1_MASK && !(state.doneMask & (1u << ALL_PAGE1))) {
    state.doneMask |= 1u << ALL_PAGE1;
    announce = LABELS[ALL_PAGE1];
  }
  return true;
}

void onWallet(int wallet) {
  if (wallet <= 0) return;
  if (wallet >= 10) unlock(COINS10);
  if (wallet >= 50) unlock(COINS50);
  if (wallet >= 100) unlock(COINS100);
  if (wallet >= 250) unlock(COINS250);
  if (wallet >= 500) unlock(COINS500);
}
void resetRun() {
  state.magic = MAGIC;
  state.version = VERSION;
  state.doneMask = 0;
  state.totalCoins = 0;
  state.driverMask = 0;
  state.venueMask = 0;
  state.arcadeWins = 0;
  state.carsTaken = 0;
  state.policeCarsTaken = 0;
  state.safeEscapes = 0;
  state.wanted5Count = 0;
  announce = nullptr;
  dirty = true;
}
void onDriverTaken(int driver) {
  if (driver < 0 || driver > 2) return;
  state.driverMask |= (uint8_t)(1u << driver);
  state.carsTaken++;
  dirty = true;
  if (driverCount() >= 3) unlock(DRIVERS);
  if (state.carsTaken >= 25) unlock(CARS25);
}
void onVenueVisited(int kind) {
  if (kind < 0 || kind >= 5) return;
  state.venueMask |= (uint8_t)(1u << kind);
  dirty = true;
  if (venueCount() >= 5) unlock(VENUES);
}
void onArcadeWin() {
  state.arcadeWins++;
  dirty = true;
  unlock(ARCADE);
  if (state.arcadeWins >= 3) unlock(ARCADE3);
}
void onPoliceCarTaken() {
  state.policeCarsTaken++;
  dirty = true;
  unlock(POLICE);
  if (state.policeCarsTaken >= 3) unlock(POLICE3);
}
void onSafeHouseCleared() {
  state.safeEscapes++;
  dirty = true;
  unlock(SAFE);
  if (state.safeEscapes >= 3) unlock(SAFE3);
}
void onWantedMax() {
  state.wanted5Count++;
  dirty = true;
  unlock(WANTED5);
  if (state.wanted5Count >= 3) unlock(WANTED5X3);
}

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
  if (!buf) return false;
  const uint32_t coinBits = (1u << COINS10) | (1u << COINS50) | (1u << COINS100) |
                            (1u << COINS250) | (1u << COINS500) | (1u << ALL_PAGE1);
  if (len >= SAVE_BYTES) {
    State s;
    memcpy(&s, buf, sizeof s);
    if (s.magic == MAGIC && (s.version == VERSION || s.version == 2)) {
      state = s;
      state.magic = MAGIC;
      state.version = VERSION;
      if (s.version == 2) {   // old lifetime coin goals -> wallet holdings from now on
        state.doneMask &= ~coinBits;
        state.totalCoins = 0;
        dirty = true;
      } else {
        dirty = false;
      }
      announce = nullptr;
      return true;
    }
  }
  if (len >= (int)sizeof(OldState)) {   // migrate version 1 goals
    OldState o;
    memcpy(&o, buf, sizeof o);
    if (o.magic == MAGIC && o.version == 1) {
      state = {};
      state.magic = MAGIC;
      state.version = VERSION;
      state.doneMask = o.doneMask & ~coinBits;
      state.driverMask = o.driverMask;
      state.venueMask = o.venueMask;
      dirty = true;
      announce = nullptr;
      return true;
    }
  }
  return false;
}

}  // namespace goals
