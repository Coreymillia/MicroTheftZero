#pragma once
// Everything that runs into something.
#include "traffic.h"

namespace world {

void policeHit();       // police.h
void policeFight();     // police.h

// Gradual damage to the owned hero car from hard impacts.
// Random non-hero cars can catch fire when hit hard.
void igniteBody(Body &b, float seconds = WORLD_CAR_BURN_SECONDS) {
  if (b.burning) return;
  if (b.paint == COPCAR) stats::onPoliceCarBurned();
  b.burning = true;
  b.burnT = seconds;
  b.v = 0;
  b.vx = b.vy = 0;
  b.w = 0;
  b.mode = LOOSE;
}
void tryIgniteBody(Body &b) {
  if (b.hero || b.burning || b.fireCool > 0) return;
  b.fireCool = WORLD_CAR_FIRE_ROLL_COOLDOWN;
  if (((rnd() >> 8) & 255) >= (int)(WORLD_CAR_FIRE_CHANCE * 256.0f)) return;
  igniteBody(b);
}
void maybePlayerCarFire(float relSpeed) {
  if (meHero || onFoot || carFirePending || carFireCool > 0) return;
  if (relSpeed < WORLD_CAR_FIRE_MIN_SPEED) return;
  carFireCool = WORLD_CAR_FIRE_ROLL_COOLDOWN;
  if (((rnd() >> 8) & 255) >= (int)(WORLD_CAR_FIRE_CHANCE * 256.0f)) return;
  carFirePending = true;
}

void damageHero(float relSpeed) {
  if (!meHero || onFoot || heroBurning || heroCatchFirePending || heroCrashCool > 0) return;
  if (relSpeed < HERO_CRASH_MIN_SPEED) return;
  heroCrashCool = HERO_CRASH_COOLDOWN;
  const float t = constrain((relSpeed - HERO_CRASH_MIN_SPEED) / (HERO_CRASH_FULL_SPEED - HERO_CRASH_MIN_SPEED), 0.0f, 1.0f);
  const float amount = HERO_CRASH_DAMAGE * (0.28f + 0.72f * t) * heroDamageCut();
  heroHealth = max(0.0f, heroHealth - amount);
  if (heroHealth <= 0) {
    heroHealth = 0;
    heroCatchFirePending = true;
  }
}

void bumps() {
  Body p = {};   // the player's car
  const bool car = !onFoot;
  if (car) {
    p.mode = PLAYER;
    p.x = me.x;
    p.y = me.y;
    p.c = cosf(me.h);
    p.s = sinf(me.h);
    p.vx = p.c * me.v;
    p.vy = p.s * me.v;
    const float preSpeed = hypotf(p.vx, p.vy);
    const int mx = (int)floorf(me.x), my = (int)floorf(me.y);
    bool broke = false;
    for (int cy = my - 1; cy <= my + 1; cy++) for (int cx = mx - 1; cx <= mx + 1; cx++) broke |= hitRoadside(p, cx, cy);
    if (broke) {
      p.vx *= 0.7f;
      p.vy *= 0.7f;
      damageHero(preSpeed * 0.8f);
      maybePlayerCarFire(preSpeed * 0.8f);
    }
  }
  const int mex = (int)(me.x * 1024), mey = (int)(me.y * 1024), REACH = 260;
  for (int i = 0; i < BODIES; i++) {
    Body &b = bodies[i];
    if (!b.mode) continue;
    if (car && nearTo(b, mex, mey, REACH)) {
      const float rel = hypotf(p.vx - (b.vx + b.c * b.v), p.vy - (b.vy + b.s * b.v));
      const float cvx = b.vx + b.c * b.v, cvy = b.vy + b.s * b.v;
      const float pdx = p.x - b.x, pdy = p.y - b.y;
      const float pdist = max(0.01f, hypotf(pdx, pdy));
      const bool copRams = (cvx * pdx + cvy * pdy) / pdist > 0.05f;
      const bool hit = collide(p, b, 0.4f, true);
      if (hit && b.mode == CHASES && rel >= WORLD_COP_HIT_SPEED) {
        policeFight();
        if (copRams) policeHit();
      }
      if (hit) {
        damageHero(rel);
        if (rel >= WORLD_CAR_FIRE_MIN_SPEED) {
          tryIgniteBody(b);
          maybePlayerCarFire(rel);
        }
      }
    }
    for (int j = i + 1; j < BODIES; j++) {
      Body &o = bodies[j];
      if (!o.mode || !nearTo(o, b.ix, b.iy, REACH)) continue;
      const float rv = hypotf((b.vx + b.c * b.v) - (o.vx + o.c * o.v), (b.vy + b.s * b.v) - (o.vy + o.s * o.v));
      if (collide(b, o, 0.5f, true) && rv >= WORLD_CAR_FIRE_MIN_SPEED) {
        tryIgniteBody(b);
        tryIgniteBody(o);
      }
    }
    const int bx = (int)floorf(b.x), by = (int)floorf(b.y);
    if (b.vx != 0 || b.vy != 0 || b.pushy > 0 || b.mode == CHASES || cellAt(bx, by) >= PLOT) {
      hitRoadside(b, bx, by);
      outOfHouses(b);
      outOfWater(b);
    }
  }
  if (!car) return;
  for (auto &b : bodies) if (b.mode && nearTo(b, mex, mey, REACH)) collide(p, b, 1, false);   // what still overlaps cannot give way
  me.v = p.vx * p.c + p.vy * p.s;
  const float wallV = hypotf(p.vx, p.vy);
  float cap = 9;
  outOfHouses(p, &cap);
  outOfWater(p, &cap);
  if (cap < wallV * 0.75f) {
    damageHero(wallV);
    maybePlayerCarFire(wallV);
  }
  if (!closed(p.x, p.y)) {
    good = {p.x, p.y};
  } else if (fabsf(good.x - p.x) + fabsf(good.y - p.y) < 1) {   // never inside a house or in the water, however many cars push
    p.x = good.x;
    p.y = good.y;
  } else {
    p.x = floorf(p.x / PERIOD + 0.375f) * PERIOD + 0.5f;        // cannot happen; the middle of the next street
  }
  // At a wall the police car has to give way.
  for (int i = COP0; i < BODIES; i++) if (bodies[i].mode && nearTo(bodies[i], mex, mey, REACH)) collide(p, bodies[i], 0, false);
  me.x = p.x;
  me.y = p.y;
  me.v = constrain(me.v, -cap, cap);
}

}  // namespace world
