#pragma once
// Simple city jobs: delivery and taxi fares. Accepted at the Job Board venue,
// tracked by a map marker, a world beacon and a HUD timer.
#include "job.h"
#include "platform/mtz_audio.h"

namespace world {

char jobSpeech[40];

// Pick a valid road intersection in the city, usually at a distance from (fx, fy).
bool pickJobPoint(float fx, float fy, float minD, float maxD, float &ox, float &oy) {
  for (int tries = 0; tries < 240; tries++) {
    const int ax = 4 * (1 + (int)((rnd() >> 8) % 14));
    const int ay = 4 * (1 + (int)((rnd() >> 8) % 14));
    if (!isNode(ax, ay)) continue;
    int links = 0;
    for (int d = 0; d < 4; d++) links += street(ax, ay, d) ? 1 : 0;
    if (links < 2) continue;
    const float x = ax + 0.5f, y = ay + 0.5f;
    const float dist = hypotf(x - fx, y - fy);
    if (dist < minD || dist > maxD) continue;
    ox = x;
    oy = y;
    return true;
  }
  // Fallback: scan the grid, relaxing the distance first.
  for (int pass = 0; pass < 2; pass++) {
    const float lo = pass == 0 ? minD : 0.0f;
    const float hi = pass == 0 ? maxD : 999.0f;
    for (int ay = 4; ay < MAP; ay += 4) for (int ax = 4; ax < MAP; ax += 4) {
      if (!isNode(ax, ay)) continue;
      int links = 0;
      for (int d = 0; d < 4; d++) links += street(ax, ay, d) ? 1 : 0;
      if (links < 2) continue;
      const float x = ax + 0.5f, y = ay + 0.5f;
      const float dist = hypotf(x - fx, y - fy);
      if (dist < lo || dist > hi) continue;
      ox = x;
      oy = y;
      return true;
    }
  }
  return false;
}

void startDelivery() {
  const float px = onFoot ? foot.x : me.x, py = onFoot ? foot.y : me.y;
  float pickX = 28.5f, pickY = 40.5f, dropX = 20.5f, dropY = 32.5f;
  if (!pickJobPoint(px, py, 2.5f, 8.0f, pickX, pickY)) {
    pickX = 28.5f;
    pickY = 40.5f;
  }
  if (!pickJobPoint(pickX, pickY, 6.0f, 15.0f, dropX, dropY)) {
    dropX = 20.5f;
    dropY = 32.5f;
  }
  job = {};
  job.type = JOB_DELIVERY;
  job.stage = JOB_STAGE_PICKUP;
  job.pickupX = pickX;
  job.pickupY = pickY;
  job.dropX = dropX;
  job.dropY = dropY;
  job.timeLeft = JOB_DELIVERY_TIME;
  job.reward = JOB_DELIVERY_REWARD;
  say("DELIVERY JOB STARTED!", 2.4f);
}

void startTaxi() {
  const float px = onFoot ? foot.x : me.x, py = onFoot ? foot.y : me.y;
  float pickX = 28.5f, pickY = 40.5f, dropX = 20.5f, dropY = 32.5f;
  if (!pickJobPoint(px, py, 2.5f, 8.0f, pickX, pickY)) {
    pickX = 28.5f;
    pickY = 40.5f;
  }
  if (!pickJobPoint(pickX, pickY, 6.0f, 15.0f, dropX, dropY)) {
    dropX = 20.5f;
    dropY = 32.5f;
  }
  job = {};
  job.type = JOB_TAXI;
  job.stage = JOB_STAGE_PICKUP;
  job.pickupX = pickX;
  job.pickupY = pickY;
  job.dropX = dropX;
  job.dropY = dropY;
  job.timeLeft = JOB_TAXI_TIME;
  job.reward = JOB_TAXI_REWARD;
  say("TAXI JOB STARTED!", 2.4f);
}

void cancelJob() {
  job = {};
  say("JOB ABANDONED", 2.0f);
}

const char *jobPrompt() {
  if (!jobActive() || job.type != JOB_TAXI) return nullptr;
  const float px = onFoot ? foot.x : me.x, py = onFoot ? foot.y : me.y;
  const float dx = jobTargetX() - px, dy = jobTargetY() - py;
  if (dx * dx + dy * dy > JOB_TAXI_RADIUS * JOB_TAXI_RADIUS) return nullptr;
  if (onFoot) return "TAXI NEEDS A CAR";
  if (fabsf(me.v) >= JOB_TAXI_STOP_SPEED) return job.stage == JOB_STAGE_PICKUP ? "STOP TO PICK UP" : "STOP TO DROP OFF";
  return nullptr;
}

void updateJob(float dt) {
  if (!jobActive()) return;
  job.timeLeft -= dt;
  if (job.timeLeft <= 0) {
    job = {};
    say("JOB EXPIRED!", 2.4f);
    mtz_audio::play(mtz_audio::Sfx::HIT);
    return;
  }
  const float px = onFoot ? foot.x : me.x, py = onFoot ? foot.y : me.y;
  const float dx = jobTargetX() - px, dy = jobTargetY() - py;
  const float d2 = dx * dx + dy * dy;
  if (job.type == JOB_TAXI) {
    if (onFoot || fabsf(me.v) >= JOB_TAXI_STOP_SPEED || d2 > JOB_TAXI_RADIUS * JOB_TAXI_RADIUS) return;
  } else {
    if (d2 > JOB_DELIVERY_RADIUS * JOB_DELIVERY_RADIUS) return;
  }
  if (job.stage == JOB_STAGE_PICKUP) {
    job.stage = JOB_STAGE_DROPOFF;
    mtz_audio::play(mtz_audio::Sfx::DOOR);
    say(job.type == JOB_DELIVERY ? "PACKAGE LOADED!" : "PASSENGER ABOARD!", 2.2f);
    return;
  }
  const int reward = job.reward;
  const uint8_t type = job.type;
  job = {};
  addCoins(reward);
  stats::onJobDone(type == JOB_DELIVERY);
  snprintf(jobSpeech, sizeof jobSpeech, type == JOB_DELIVERY ? "DELIVERED! +%d" : "FARE PAID! +%d", reward);
  say(jobSpeech, 2.6f);
}

}  // namespace world
