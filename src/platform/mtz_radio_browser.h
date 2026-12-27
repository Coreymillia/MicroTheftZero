#pragma once

#include "game/radio.h"

namespace mtz_radio_browser {

const int MAX_RESULTS = 20;

struct SearchResult {
  bool success = false;
  bool cancelled = false;
  char error[96] = {};
  int count = 0;
  radio::Station items[MAX_RESULTS];
};

void startSearch(const char *query);
bool takeResult(SearchResult &out);
bool inProgress();
void cancel();
void shutdown();

}  // namespace mtz_radio_browser
