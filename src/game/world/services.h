#pragma once
// Inline drive-in service prompt logic for the service pads.
#include <stdio.h>
#include "service.h"
#include "platform/mtz_audio.h"

namespace world {

enum ServiceOption : uint8_t {
  SVC_REPAIR = 0,
  SVC_PAINT0, SVC_PAINT1, SVC_PAINT2, SVC_PAINT3, SVC_PAINT4,
  SVC_ARMOR, SVC_ENGINE, SVC_TURBO, SVC_COUNT
};
const char *const SERVICE_PAINT_NAMES[5] = {"PINK", "BLUE", "LILAC", "MINT", "YELLOW"};
char serviceSpeech[40];

bool onServicePad() {
  if (onFoot || !meHero) return false;
  for (int i = 0; i < SERVICE_PAD_COUNT; i++)
    if (hypotf(me.x - servicePads[i].x, me.y - servicePads[i].y) <= SERVICE_PAD_RADIUS) return true;
  return false;
}
bool servicePadActive() {
  return onServicePad() && fabsf(me.v) < SERVICE_PAD_STOP_SPEED;
}
int serviceRepairCost() {
  if (heroHealth >= HERO_HEALTH_MAX - 0.01f) return 0;
  const float missing = HERO_HEALTH_MAX - heroHealth;
  const int steps = (int)ceilf(missing / SERVICE_REPAIR_COST_HEALTH);
  return max(1, steps * SERVICE_REPAIR_COST_STEP);
}
uint8_t *serviceUpgradeLevel(int i) {
  return i == 0 ? &heroArmor : i == 1 ? &heroEngine : &heroTurbo;
}

void servicePadNext() {
  if (!servicePadActive()) return;
  for (int i = 1; i <= SVC_COUNT; i++) {
    const uint8_t next = (uint8_t)((serviceOption + i) % SVC_COUNT);
    if (next == SVC_REPAIR && heroHealth >= HERO_HEALTH_MAX - 0.01f) continue;
    serviceOption = next;
    return;
  }
}

const char *servicePadPrompt() {
  if (!servicePadActive()) return nullptr;
  static char buf[48];
  if (serviceOption == SVC_REPAIR) {
    const int cost = serviceRepairCost();
    if (cost <= 0) snprintf(buf, sizeof buf, "E CAR FULL  H NEXT");
    else snprintf(buf, sizeof buf, "E REPAIR %dC  H NEXT", cost);
  } else if (serviceOption >= SVC_PAINT0 && serviceOption < SVC_ARMOR) {
    snprintf(buf, sizeof buf, "E PAINT %s 5C  H NEXT", SERVICE_PAINT_NAMES[serviceOption - SVC_PAINT0]);
  } else {
    const int idx = serviceOption - SVC_ARMOR;
    static const char *const NAMES[3] = {"ARMOR", "ENGINE", "TURBO"};
    const uint8_t lv = *serviceUpgradeLevel(idx);
    if (lv >= HERO_UPGRADE_MAX) snprintf(buf, sizeof buf, "E %s MAX  H NEXT", NAMES[idx]);
    else {
      const int cost = lv == 0 ? HERO_UPGRADE_COST1 : HERO_UPGRADE_COST2;
      snprintf(buf, sizeof buf, "E %s %dC  H NEXT", NAMES[idx], cost);
    }
  }
  return buf;
}

bool servicePadUse() {
  if (!servicePadActive()) return false;
  if (serviceOption == SVC_REPAIR) {
    const int cost = serviceRepairCost();
    if (cost <= 0) {
      say("CAR ALREADY HEALTHY", 2.0f);
      return true;
    }
    if (coins < cost) {
      snprintf(serviceSpeech, sizeof serviceSpeech, "NEED %d COINS", cost);
      say(serviceSpeech, 2.2f);
      return true;
    }
    coins -= cost;
    stats::onCoinsSpent(cost);
    heroHealth = HERO_HEALTH_MAX;
    mtz_audio::play(mtz_audio::Sfx::PAINT);
    say("CAR REPAIRED!", 2.2f);
    return true;
  }
  if (serviceOption >= SVC_PAINT0 && serviceOption < SVC_ARMOR) {
    const int color = serviceOption - SVC_PAINT0;
    if (mePaint == (uint8_t)color) {
      say("SAME COLOR", 2.0f);
      return true;
    }
    if (coins < SERVICE_PAINT_COST) {
      snprintf(serviceSpeech, sizeof serviceSpeech, "NEED %d COINS", SERVICE_PAINT_COST);
      say(serviceSpeech, 2.2f);
      return true;
    }
    coins -= SERVICE_PAINT_COST;
    stats::onCoinsSpent(SERVICE_PAINT_COST);
    paintPlayerCar(color);
    mtz_audio::play(mtz_audio::Sfx::PAINT);
    say("PAINTED!", 2.0f);
    return true;
  }
  const int idx = serviceOption - SVC_ARMOR;
  uint8_t *lv = serviceUpgradeLevel(idx);
  if (*lv >= HERO_UPGRADE_MAX) {
    say("MAXED OUT", 2.0f);
  } else {
    const int cost = *lv == 0 ? HERO_UPGRADE_COST1 : HERO_UPGRADE_COST2;
    if (coins < cost) {
      snprintf(serviceSpeech, sizeof serviceSpeech, "NEED %d COINS", cost);
      say(serviceSpeech, 2.2f);
    } else {
      coins -= cost;
      stats::onCoinsSpent(cost);
      ++*lv;
      mtz_audio::play(mtz_audio::Sfx::SELECT);
      say("UPGRADED!", 2.0f);
    }
  }
  return true;
}

}  // namespace world
