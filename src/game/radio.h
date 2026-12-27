#pragma once
// Three persistent radio station slots, replacing or extending the defaults.
#include <ctype.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

namespace radio {

const int SLOTS = 3;
const int MAX_NAME = 40;
const int MAX_URL = 220;
const int MAX_CODEC = 12;
const int MAX_COUNTRY = 8;
const uint32_t STORE_MAGIC = 0x4D545231u;   // "MTR1"
const uint16_t STORE_VERSION = 1;

struct Station {
  char name[MAX_NAME + 1];
  char url[MAX_URL + 1];
  char codec[MAX_CODEC + 1];
  char country[MAX_COUNTRY + 1];
  int16_t bitrate;
};

struct Store {
  uint32_t magic;
  uint16_t version;
  uint8_t current;
  uint8_t reserved[3];
  Station slots[SLOTS];
};

const int STORE_BYTES = (int)sizeof(Store);
inline Station stations[SLOTS];
inline int current = 0;

inline void copyText(char *dst, int cap, const char *src) {
  if (!dst || cap <= 0) return;
  if (!src) src = "";
  int n = 0;
  while (src[n] && n < cap - 1) {
    dst[n] = src[n];
    ++n;
  }
  dst[n] = 0;
}

inline bool displayCharAllowed(char c) {
  if (c >= 'A' && c <= 'Z') return true;
  if (c >= '0' && c <= '9') return true;
  if (c == ' ' || c == '.' || c == ',' || c == '\'' || c == '!' || c == '?' ||
      c == '%' || c == '(' || c == ')' || c == '/' || c == '-' || c == '+' || c == ':')
    return true;
  return false;
}

// Uppercase and keep only glyphs the tiny bitmap font can draw.
inline void sanitizeDisplay(const char *src, char *dst, int cap) {
  if (!dst || cap <= 0) return;
  if (!src) src = "";
  int n = 0;
  bool space = false;
  for (int i = 0; src[i] && n < cap - 1; i++) {
    unsigned char ch = (unsigned char)src[i];
    char c = 0;
    if (ch >= 'a' && ch <= 'z') c = (char)(ch - 'a' + 'A');
    else if (ch >= 'A' && ch <= 'Z') c = (char)ch;
    else if (ch == '&') c = '+';
    else if (ch >= 32 && ch < 127) c = (char)ch;
    else c = ' ';
    if (c == ' ' || c == '_' || c == '|' || c == '*') {
      space = n > 0;
      continue;
    }
    if (!displayCharAllowed(c)) continue;
    if (space && n < cap - 2) dst[n++] = ' ';
    space = false;
    dst[n++] = c;
  }
  while (n > 0 && dst[n - 1] == ' ') --n;
  dst[n] = 0;
  if (n == 0) copyText(dst, cap, "STATION");
}

inline void clearStation(Station &s) { memset(&s, 0, sizeof s); }

inline bool stationValid(const Station &s) {
  if (!s.name[0] || !s.url[0]) return false;
  return strncmp(s.url, "http://", 7) == 0 || strncmp(s.url, "https://", 8) == 0;
}

inline void setDefaults() {
  for (auto &s : stations) clearStation(s);
  copyText(stations[0].name, sizeof stations[0].name, "RADIO PARADISE ROCK");
  copyText(stations[0].url, sizeof stations[0].url, "https://stream.radioparadise.com/rock-128");
  copyText(stations[1].name, sizeof stations[1].name, "RPR1 HIP HOP");
  copyText(stations[1].url, sizeof stations[1].url, "https://streams.rpr1.de/rpr-hiphop-128-mp3");
  copyText(stations[2].name, sizeof stations[2].name, "181.FM KICKIN COUNTRY");
  copyText(stations[2].url, sizeof stations[2].url, "https://listen.181fm.com/181-kickincountry_128k.mp3");
  copyText(stations[0].codec, sizeof stations[0].codec, "MP3");
  copyText(stations[1].codec, sizeof stations[1].codec, "MP3");
  copyText(stations[2].codec, sizeof stations[2].codec, "MP3");
  current = 0;
}

inline int activeCount() {
  int n = 0;
  for (auto &s : stations) if (stationValid(s)) ++n;
  return n;
}

inline int nextActive(int from, int dir) {
  if (activeCount() == 0) return -1;
  const int step = dir < 0 ? -1 : 1;
  for (int i = 1; i <= SLOTS; i++) {
    const int idx = (from + step * i + SLOTS * 4) % SLOTS;
    if (stationValid(stations[idx])) return idx;
  }
  return -1;
}

inline void normalizeCurrent() {
  if (current < 0 || current >= SLOTS) current = 0;
  if (stationValid(stations[current])) return;
  for (int i = 0; i < SLOTS; i++) {
    if (stationValid(stations[i])) {
      current = i;
      return;
    }
  }
  current = 0;
}

inline int save(uint8_t *buf, int maxLen) {
  if (!buf || maxLen < STORE_BYTES) return 0;
  Store st = {};
  st.magic = STORE_MAGIC;
  st.version = STORE_VERSION;
  st.current = (uint8_t)current;
  for (int i = 0; i < SLOTS; i++) st.slots[i] = stations[i];
  memcpy(buf, &st, sizeof st);
  return STORE_BYTES;
}

inline bool load(const uint8_t *buf, int len) {
  if (!buf || len < STORE_BYTES) return false;
  Store st;
  memcpy(&st, buf, sizeof st);
  if (st.magic != STORE_MAGIC || st.version != STORE_VERSION) return false;
  for (int i = 0; i < SLOTS; i++) {
    stations[i] = st.slots[i];
    stations[i].name[MAX_NAME] = 0;
    stations[i].url[MAX_URL] = 0;
    stations[i].codec[MAX_CODEC] = 0;
    stations[i].country[MAX_COUNTRY] = 0;
    if (!stationValid(stations[i])) clearStation(stations[i]);
  }
  current = st.current;
  normalizeCurrent();
  return true;
}

}  // namespace radio
