#pragma once
// Active city job state, shared by gameplay, HUD and the map.
#include <stdint.h>

namespace world {

enum JobType : uint8_t { JOB_NONE = 0, JOB_DELIVERY = 1, JOB_TAXI = 2 };
enum JobStage : uint8_t { JOB_STAGE_PICKUP = 0, JOB_STAGE_DROPOFF = 1 };

struct Job {
  uint8_t type;          // JobType
  uint8_t stage;         // JobStage
  float pickupX, pickupY;
  float dropX, dropY;
  float timeLeft;
  int16_t reward;
};
Job job = {};

inline bool jobActive() { return job.type != JOB_NONE; }
inline bool jobOnDropoff() { return job.stage == JOB_STAGE_DROPOFF; }
inline float jobTargetX() { return jobOnDropoff() ? job.dropX : job.pickupX; }
inline float jobTargetY() { return jobOnDropoff() ? job.dropY : job.pickupY; }

}  // namespace world
