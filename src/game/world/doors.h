#pragma once
// Venue doors: a few marked doorways near the start of the city. Walking up to
// one on foot and pressing E opens a venue overlay (the venue code itself lives
// in game/venues.h).
// Assumes the city, bodies and foot state are already defined (see world.h).
#include "island.h"

namespace world {

enum VenueKind : uint8_t { V_ARCADE, V_PAINT, V_SAFE, V_COUNT };

struct VenueSpot {
  float x, y;                  // where the player stands to use the door
  int8_t cx, cy, side;         // the building cell and which side the door is on
  uint8_t kind;
};

const int MAX_VENUES = 3;
VenueSpot venues[MAX_VENUES];
int venueCount = 0;

void placeVenues() {
  venueCount = 0;
  VenueSpot best[MAX_VENUES] = {};
  float bestD[MAX_VENUES] = {1e9f, 1e9f, 1e9f};
  const float startX = 28.5f, startY = 43.5f;
  for (int cy = 34; cy <= 52; cy++) for (int cx = 20; cx <= 36; cx++) {
    if (!houseAt(cx, cy)) continue;
    int side = -1;
    float dx = 0, dy = 0;
    if (isRoad(cellAt(cx - 1, cy))) { side = 0; dx = cx - 0.20f; dy = cy + 0.5f; }
    else if (isRoad(cellAt(cx + 1, cy))) { side = 1; dx = cx + 1.20f; dy = cy + 0.5f; }
    else if (isRoad(cellAt(cx, cy - 1))) { side = 2; dx = cx + 0.5f; dy = cy - 0.20f; }
    else if (isRoad(cellAt(cx, cy + 1))) { side = 3; dx = cx + 0.5f; dy = cy + 1.20f; }
    if (side < 0) continue;
    const float d = hypotf(dx - startX, dy - startY);
    if (d < 0.8f) continue;   // not right on top of the starting spot
    int pos = MAX_VENUES;
    for (int i = 0; i < MAX_VENUES; i++) if (d < bestD[i]) { pos = i; break; }
    if (pos >= MAX_VENUES) continue;
    for (int i = MAX_VENUES - 1; i > pos; i--) {
      best[i] = best[i - 1];
      bestD[i] = bestD[i - 1];
    }
    best[pos] = {dx, dy, (int8_t)cx, (int8_t)cy, (int8_t)side, 0};
    bestD[pos] = d;
  }
  for (int i = 0; i < MAX_VENUES; i++)
    if (bestD[i] < 1e8f) {
      VenueSpot v = best[i];
      v.kind = (uint8_t)venueCount;
      venues[venueCount++] = v;
    }
}

// The kind of venue whose door the walker is standing at, or -1.
int venueAtDoorKind() {
  if (!onFoot) return -1;
  for (int i = 0; i < venueCount; i++)
    if (hypotf(foot.x - venues[i].x, foot.y - venues[i].y) < 0.38f) return venues[i].kind;
  return -1;
}

inline const char *venuePrompt(int kind) {
  return kind == V_ARCADE ? "E ENTER ARCADE" : kind == V_PAINT ? "E ENTER PAINT SHOP" : "E ENTER SAFE HOUSE";
}

// Paint the car the player last left, and remember the color for the next one.
void paintPlayerCar(int paint) {
  mePaint = (uint8_t)paint;
  for (auto &b : bodies) if (b.mode && b.fromPlayer) b.paint = (uint8_t)paint;
}

}  // namespace world
