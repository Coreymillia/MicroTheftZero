#pragma once
// Venue overlays opened from the marked doorways in the city: the arcade
// (Tetris vs CPU), the paint shop and the safe house. They draw straight into
// the main 320x170 framebuffer while the city simulation stays frozen.
#include <stdio.h>
#include <string.h>

#include "gfxutil.h"
#include "world/world.h"
#include "platform/mtz_audio.h"

namespace venues {

enum Kind : uint8_t { ARCADE, PAINT, SAFE, DINER, IMPOUND, COUNT };

int current = ARCADE;

// ---------- Small text helpers -------------------------------------------------
void txt(const char *s, int x, int y, uint16_t col, uint8_t size = 1) {
  gfx->setTextSize(size);
  gfx->setTextColor(col);
  gfx->setCursor(x, y);
  gfx->print(s);
}
void txtc(const char *s, int cx, int y, uint16_t col, uint8_t size = 1) {
  txt(s, cx - (int)strlen(s) * 3 * size, y, col, size);
}

// ---------- Arcade: Tetris vs CPU -----------------------------------------------
const int AC = 10, AR = 20, CELL = 6, BW = AC * CELL, BH = AR * CELL;
const int BY = 22, HX = 72, CX = 188;
const uint16_t PIECE_COLS[7] = {C(0x3ef0ff), C(0xffd84a), C(0xb7a6ff), C(0x8fe3c0), C(0xff3ea5), C(0xff9a3e), C(0x2a7aff)};
const int8_t BASE[7][4][2] = {
  {{0,0},{1,0},{2,0},{3,0}}, {{1,0},{2,0},{1,1},{2,1}}, {{1,0},{0,1},{1,1},{2,1}},
  {{0,0},{0,1},{1,1},{2,1}}, {{2,0},{0,1},{1,1},{2,1}}, {{1,0},{2,0},{0,1},{1,1}},
  {{0,0},{1,0},{1,1},{2,1}},
};

struct TP {
  uint8_t board[AC * AR];
  int type, next, x, y, rot;
  int bag[7], bagIdx;
  uint32_t rng;
  int lines, level;
  bool over;
  float fall, aiTimer;
  int targetX, targetRot;
};

TP human, cpu;
int arcadeResult = 0;   // 0 = playing, 1 = you win, 2 = CPU wins
int hLastDir = 0;
float hRepeat = 0;

uint32_t nextRand(uint32_t &s) {
  if (!s) s = 1;
  s ^= s << 13;
  s ^= s >> 17;
  s ^= s << 5;
  return s;
}
int bagTake(TP &p) {
  if (p.bagIdx >= 7) {
    for (int i = 0; i < 7; i++) p.bag[i] = i;
    for (int i = 6; i > 0; i--) {
      const int j = (int)(nextRand(p.rng) % (uint32_t)(i + 1));
      const int t = p.bag[i];
      p.bag[i] = p.bag[j];
      p.bag[j] = t;
    }
    p.bagIdx = 0;
  }
  return p.bag[p.bagIdx++];
}
void pieceCell(int type, int rot, int i, int &x, int &y) {
  int cx = BASE[type][i][0], cy = BASE[type][i][1];
  for (int r = 0; r < (rot & 3); r++) {
    const int nx = 3 - cy;
    cy = cx;
    cx = nx;
  }
  x = cx;
  y = cy;
}
bool fits(const TP &p, int type, int rot, int x, int y) {
  if (type < 0 || type >= 7) return false;
  for (int i = 0; i < 4; i++) {
    int px, py;
    pieceCell(type, rot, i, px, py);
    const int bx = x + px, by = y + py;
    if (bx < 0 || bx >= AC || by >= AR) return false;
    if (by >= 0 && p.board[by * AC + bx]) return false;
  }
  return true;
}
bool movePiece(TP &p, int dx, int dy) {
  if (p.type < 0 || !fits(p, p.type, p.rot, p.x + dx, p.y + dy)) return false;
  p.x += dx;
  p.y += dy;
  return true;
}
bool rotatePiece(TP &p, int dir) {
  if (p.type < 0 || p.type == 1) return false;
  static const int8_t KICKS[8][2] = {{0,0},{-1,0},{1,0},{0,-1},{-1,-1},{1,-1},{-2,0},{2,0}};
  const int nr = (p.rot + (dir > 0 ? 1 : 3)) & 3;
  for (auto &k : KICKS)
    if (fits(p, p.type, nr, p.x + k[0], p.y + k[1])) {
      p.x += k[0];
      p.y += k[1];
      p.rot = nr;
      return true;
    }
  return false;
}
int landingY(const TP &p, int type, int rot, int x) {
  int y = 0;
  while (fits(p, type, rot, x, y + 1)) y++;
  return y;
}
float evaluate(const TP &p, int type, int rot, int x, int y) {
  uint8_t b[AC * AR];
  memcpy(b, p.board, sizeof b);
  for (int i = 0; i < 4; i++) {
    int px, py;
    pieceCell(type, rot, i, px, py);
    const int bx = x + px, by = y + py;
    if (bx >= 0 && bx < AC && by >= 0 && by < AR) b[by * AC + bx] = 1;
  }
  int heights[AC] = {0}, holes = 0;
  for (int c = 0; c < AC; c++) {
    bool found = false;
    for (int r = 0; r < AR; r++) {
      if (b[r * AC + c]) {
        if (!found) { heights[c] = AR - r; found = true; }
      } else if (found) holes++;
    }
  }
  int agg = 0, bump = 0, high = 0;
  for (int c = 0; c < AC; c++) {
    agg += heights[c];
    if (heights[c] > high) high = heights[c];
    if (c) bump += abs(heights[c] - heights[c - 1]);
  }
  int cleared = 0;
  for (int r = 0; r < AR; r++) {
    bool full = true;
    for (int c = 0; c < AC; c++) if (!b[r * AC + c]) { full = false; break; }
    if (full) cleared++;
  }
  return cleared * 760.0f - agg * 5.0f - holes * 34.0f - bump * 8.0f - high * 4.0f;
}
void chooseTarget(TP &p) {
  if (p.type < 0) return;
  float best = -1e9f;
  int bx = p.x, br = p.rot;
  for (int rot = 0; rot < 4; rot++) for (int x = -3; x < AC; x++) {
    if (!fits(p, p.type, rot, x, 0)) continue;
    bool in = false;
    for (int i = 0; i < 4; i++) {
      int px, py;
      pieceCell(p.type, rot, i, px, py);
      if (x + px >= 0 && x + px < AC) in = true;
    }
    if (!in) continue;
    const float s = evaluate(p, p.type, rot, x, landingY(p, p.type, rot, x));
    if (s > best) { best = s; bx = x; br = rot; }
  }
  p.targetX = bx;
  p.targetRot = br;
}
void spawn(TP &p) {
  if (p.next < 0) p.next = bagTake(p);
  p.type = p.next;
  p.next = bagTake(p);
  p.x = 3; p.y = 0; p.rot = 0; p.fall = 0; p.aiTimer = 0;
  if (!fits(p, p.type, 0, 3, 0)) {
    p.over = true;
    p.type = -1;
  }
}
void lockPiece(TP &p, bool ai) {
  if (p.type < 0) return;
  for (int i = 0; i < 4; i++) {
    int px, py;
    pieceCell(p.type, p.rot, i, px, py);
    const int bx = p.x + px, by = p.y + py;
    if (bx >= 0 && bx < AC && by >= 0 && by < AR) p.board[by * AC + bx] = (uint8_t)(p.type + 1);
  }
  int cleared = 0;
  for (int r = AR - 1; r >= 0; r--) {
    bool full = true;
    for (int c = 0; c < AC; c++) if (!p.board[r * AC + c]) { full = false; break; }
    if (!full) continue;
    cleared++;
    for (int rr = r; rr > 0; rr--)
      for (int c = 0; c < AC; c++) p.board[rr * AC + c] = p.board[(rr - 1) * AC + c];
    for (int c = 0; c < AC; c++) p.board[c] = 0;
    r++;   // check this row again after pulling the rows above down
  }
  p.lines += cleared;
  p.level = 1 + p.lines / 10;
  if (p.level > 15) p.level = 15;
  spawn(p);
  if (ai && !p.over) chooseTarget(p);
}
void gravity(TP &p, float dt, bool soft, bool ai = false) {
  if (p.over || p.type < 0) return;
  p.fall += dt * (soft ? 14.0f : 1.0f);
  const float interval = max(0.06f, 0.78f - (p.level - 1) * 0.045f);
  while (p.fall >= interval) {
    p.fall -= interval;
    if (!movePiece(p, 0, 1)) {
      lockPiece(p, ai);
      break;
    }
  }
}
void hardDrop(TP &p) {
  if (p.over || p.type < 0) return;
  while (movePiece(p, 0, 1)) {}
  lockPiece(p, false);
}
void resetArcade() {
  human = TP{};
  cpu = TP{};
  human.rng = esp_random() | 1;
  cpu.rng = esp_random() | 1;
  human.bagIdx = cpu.bagIdx = 7;
  human.next = cpu.next = -1;
  human.level = cpu.level = 1;
  spawn(human);
  spawn(cpu);
  chooseTarget(cpu);
  arcadeResult = 0;
  hLastDir = 0;
  hRepeat = 0;
}
void updateCpu(float dt) {
  if (cpu.over || cpu.type < 0) return;
  cpu.aiTimer -= dt;
  if (cpu.aiTimer <= 0) {
    cpu.aiTimer = 0.055f;
    if (cpu.rot != cpu.targetRot) {
      if (!rotatePiece(cpu, 1)) cpu.targetRot = cpu.rot;
    } else if (cpu.x < cpu.targetX) {
      if (!movePiece(cpu, 1, 0)) cpu.targetX = cpu.x;
    } else if (cpu.x > cpu.targetX) {
      if (!movePiece(cpu, -1, 0)) cpu.targetX = cpu.x;
    }
  }
  gravity(cpu, dt, false, true);
}
void updateArcade(float dt, int turn, int holdTurn, int move, int holdMove, bool press) {
  if (arcadeResult != 0) {
    if (press) resetArcade();
    return;
  }
  if (holdTurn != 0) {
    if (holdTurn != hLastDir) {
      movePiece(human, holdTurn > 0 ? 1 : -1, 0);
      hLastDir = holdTurn;
      hRepeat = 0.20f;
    } else if ((hRepeat -= dt) <= 0) {
      movePiece(human, holdTurn > 0 ? 1 : -1, 0);
      hRepeat = 0.07f;
    }
  } else {
    hLastDir = 0;
    if (turn != 0) movePiece(human, turn > 0 ? 1 : -1, 0);
  }
  if (move > 0) hardDrop(human);
  if (press) rotatePiece(human, 1);
  gravity(human, dt, holdMove < 0 || move < 0);
  updateCpu(dt);
  if (human.over && arcadeResult == 0) arcadeResult = 2;
  if (cpu.over && arcadeResult == 0) {
    arcadeResult = 1;
    goals::onArcadeWin();
  }
}
void drawTile(int x, int y, int color) {
  gfx->fillRect(x, y, CELL, CELL, PIECE_COLS[color]);
  gfx->fillRect(x + 1, y + 1, CELL - 2, 1, C(0xffffff));
}
void drawBoard(const TP &p, int bx, bool ghost = false) {
  gfx->fillRect(bx, BY, BW, BH, C(0x14082a));
  for (int r = 1; r < AR; r++) gfx->fillRect(bx, BY + r * CELL, BW, 1, C(0x2a1240));
  for (int c = 1; c < AC; c++) gfx->fillRect(bx + c * CELL, BY, 1, BH, C(0x2a1240));
  for (int r = 0; r < AR; r++) for (int c = 0; c < AC; c++) {
    const int v = p.board[r * AC + c];
    if (v) drawTile(bx + c * CELL, BY + r * CELL, v - 1);
  }
  if (ghost && !p.over && p.type >= 0) {
    const int gy = landingY(p, p.type, p.rot, p.x);
    for (int i = 0; i < 4; i++) {
      int px, py;
      pieceCell(p.type, p.rot, i, px, py);
      const int x = p.x + px, y = gy + py;
      if (x >= 0 && x < AC && y >= 0 && y < AR)
        gfx->drawRect(bx + x * CELL, BY + y * CELL, CELL, CELL, PIECE_COLS[p.type]);
    }
  }
  if (!p.over && p.type >= 0)
    for (int i = 0; i < 4; i++) {
      int px, py;
      pieceCell(p.type, p.rot, i, px, py);
      const int x = p.x + px, y = p.y + py;
      if (x >= 0 && x < AC && y >= 0 && y < AR) drawTile(bx + x * CELL, BY + y * CELL, p.type);
    }
}
void renderArcade() {
  gfx->fillScreen(C(0x0a0014));
  txtc("ARCADE  TETRIS VS CPU", 160, 3, C(0xff3ea5));
  txtc("YOU", HX + BW / 2, 13, C(0xffffff));
  txtc("CPU", CX + BW / 2, 13, C(0xffffff));
  drawBoard(human, HX, true);
  drawBoard(cpu, CX, false);
  for (int side = 0; side < 2; side++) {
    const TP &p = side ? cpu : human;
    const int x = side ? 260 : 4;
    gfx->fillRoundRect(x, BY, 56, BH, 4, C(0x14082a));
    gfx->drawRoundRect(x, BY, 56, BH, 4, C(0x8a3ab0));
    char buf[20];
    snprintf(buf, sizeof buf, "LINES %d", p.lines);
    txt(buf, x + 5, BY + 10, C(0xffffff));
    snprintf(buf, sizeof buf, "LEVEL %d", p.level);
    txt(buf, x + 5, BY + 24, C(0xffffff));
  }
  txtc("VS", HX + BW + (CX - HX - BW) / 2, 72, C(0xffd84a), 2);
  txtc("A/D MOVE  S DOWN  W DROP", 160, 146, C(0xffb8e0));
  txtc("ENTER ROTATE  ESC LEAVE", 160, 156, C(0xffb8e0));
  if (arcadeResult) {
    const int x = 48, y = 56, w = 224, h = 46;
    gfx->fillRoundRect(x, y, w, h, 8, C(0x0a0014));
    gfx->drawRoundRect(x, y, w, h, 8, C(0xff3ea5));
    txtc(arcadeResult == 1 ? "YOU WIN!" : "CPU WINS!", 160, y + 8, C(0xffffff), 2);
    txtc("ENTER AGAIN  ESC LEAVE", 160, y + 30, C(0xffb8e0));
  }
}

// ---------- Paint shop -----------------------------------------------------------
const uint16_t PAINT_COLS[5] = {C(0xff3ea5), C(0x2a7aff), C(0xb7a6ff), C(0x8fe3c0), C(0xffd84a)};
const char *const PAINT_NAMES[5] = {"PINK", "BLUE", "LILAC", "MINT", "YELLOW"};
int paintSel = 0, menuLastDir = 0;
float menuRepeat = 0;
const char *paintMsg = nullptr;

void menuStep(int &sel, int count, int dir) {
  sel = (sel + dir + count) % count;
  paintMsg = nullptr;
}
void updatePaint(float dt, int turn, int holdTurn, bool press) {
  if (holdTurn != 0) {
    if (holdTurn != menuLastDir) {
      menuStep(paintSel, 5, holdTurn > 0 ? 1 : -1);
      menuLastDir = holdTurn;
      menuRepeat = 0.22f;
    } else if ((menuRepeat -= dt) <= 0) {
      menuStep(paintSel, 5, holdTurn > 0 ? 1 : -1);
      menuRepeat = 0.09f;
    }
  } else {
    menuLastDir = 0;
    if (turn != 0) menuStep(paintSel, 5, turn > 0 ? 1 : -1);
  }
  if (!press) return;
  if (paintSel == world::mePaint) paintMsg = "SAME COLOR";
  else if (world::coins < 5) paintMsg = "NEED 5 COINS";
  else {
    world::coins -= 5;
    world::paintPlayerCar(paintSel);
    mtz_audio::play(mtz_audio::Sfx::PAINT);
    paintMsg = "PAINTED!";
  }
}
void renderPaint() {
  gfx->fillScreen(C(0x14002e));
  txtc("PAINT SHOP", 160, 12, C(0xff3ea5), 2);
  char buf[24];
  snprintf(buf, sizeof buf, "COINS %d", world::coins);
  txtc(buf, 160, 34, C(0xffd84a));
  const int sw = 36, gap = 10, total = 5 * sw + 4 * gap, x0 = (320 - total) / 2;
  for (int i = 0; i < 5; i++) {
    const int x = x0 + i * (sw + gap), y = 58;
    gfx->fillRoundRect(x, y, sw, 34, 5, PAINT_COLS[i]);
    gfx->drawRoundRect(x, y, sw, 34, 5, i == paintSel ? C(0xffffff) : C(0x0a0014));
    if (i == paintSel) gfx->drawRoundRect(x - 2, y - 2, sw + 4, 38, 6, C(0xffd84a));
    txtc(PAINT_NAMES[i], x + sw / 2, y + 40, i == paintSel ? C(0xffffff) : C(0x8a7aa8));
  }
  txtc("A/D CHOOSE  ENTER PAINT 5 COINS", 160, 126, C(0xffb8e0));
  txtc("ESC LEAVE", 160, 138, C(0xffb8e0));
  if (paintMsg) txtc(paintMsg, 160, 152, C(0xffffff));
}

// ---------- Safe house -----------------------------------------------------------
void openSafe() {
  if (world::stars > 0) goals::onSafeHouseCleared();
  world::stars = 0;
  world::copHits = 0;
  world::starLeft = 0;
  world::starNew = 0;
  world::seen = false;
  world::held = 0;
  world::boostLeft = 0;
  world::boostCool = 0;
}
void renderSafe() {
  gfx->fillScreen(C(0x0a0014));
  txtc("SAFE HOUSE", 160, 30, C(0x8fe3c0), 2);
  txtc("WANTED CLEARED", 160, 66, C(0xffffff));
  txtc("BOOST REFILLED", 160, 82, C(0x3ef0ff));
  txtc("PRESS ENTER OR ESC TO LEAVE", 160, 116, C(0xffb8e0));
}

// ---------- Diner ------------------------------------------------------------------
const char *dinerMsg = nullptr;
void updateDiner(bool press) {
  if (!press) return;
  if (world::health >= world::MAX_HEALTH) dinerMsg = "FULL!";
  else if (world::coins < 3) dinerMsg = "NEED 3 COINS";
  else {
    world::coins -= 3;
    world::health = world::MAX_HEALTH;
    dinerMsg = "TASTY!";
    mtz_audio::play(mtz_audio::Sfx::TALK);
  }
}
void renderDiner() {
  gfx->fillScreen(C(0x14002e));
  txtc("DINER", 160, 22, C(0xffd84a), 2);
  char buf[24];
  snprintf(buf, sizeof buf, "HEALTH %d/%d", world::health, world::MAX_HEALTH);
  txtc(buf, 160, 56, C(0x50ff90));
  snprintf(buf, sizeof buf, "COINS %d", world::coins);
  txtc(buf, 160, 72, C(0xffd84a));
  txtc("A HOT MEAL RESTORES HEALTH", 160, 96, C(0xffffff));
  txtc("ENTER EAT 3 COINS  ESC LEAVE", 160, 122, C(0xffb8e0));
  if (dinerMsg) txtc(dinerMsg, 160, 144, C(0xffffff));
}

// ---------- Impound ----------------------------------------------------------------
const char *impoundMsg = nullptr;
void updateImpound(bool press) {
  if (!press) return;
  if (!world::carImpounded) impoundMsg = "NOTHING HERE";
  else if (world::coins < 10) impoundMsg = "NEED 10 COINS";
  else {
    world::coins -= 10;
    if (world::releaseImpoundedCar()) {
      impoundMsg = "CAR RELEASED!";
      mtz_audio::play(mtz_audio::Sfx::DOOR);
    }
  }
}
void renderImpound() {
  gfx->fillScreen(C(0x0a0014));
  txtc("IMPOUND", 160, 22, C(0x3ef0ff), 2);
  char buf[28];
  if (world::carImpounded) txtc("YOUR CAR IS HERE", 160, 56, C(0xffffff));
  else txtc("NOTHING HERE", 160, 56, C(0x8a7aa8));
  snprintf(buf, sizeof buf, "COINS %d", world::coins);
  txtc(buf, 160, 76, C(0xffd84a));
  txtc("RELEASE FEE 10 COINS", 160, 100, C(0xffffff));
  txtc("ENTER RELEASE  ESC LEAVE", 160, 122, C(0xffb8e0));
  if (impoundMsg) txtc(impoundMsg, 160, 144, C(0xffffff));
}

void open(int kind) {
  current = kind;
  goals::onVenueVisited(kind);
  if (kind == ARCADE) resetArcade();
  else if (kind == PAINT) {
    paintSel = world::mePaint < 5 ? world::mePaint : 0;
    paintMsg = nullptr;
    menuLastDir = 0;
    menuRepeat = 0;
  } else if (kind == SAFE) openSafe();
  else if (kind == DINER) dinerMsg = nullptr;
  else if (kind == IMPOUND) impoundMsg = nullptr;
}

bool update(float dt, int turn, int holdTurn, int move, int holdMove, bool press) {
  if (current == ARCADE) { updateArcade(dt, turn, holdTurn, move, holdMove, press); return false; }
  if (current == PAINT) { updatePaint(dt, turn, holdTurn, press); return false; }
  if (current == SAFE) return press;
  if (current == DINER) { updateDiner(press); return false; }
  if (current == IMPOUND) { updateImpound(press); return false; }
  return false;
}

void render() {
  if (current == ARCADE) renderArcade();
  else if (current == PAINT) renderPaint();
  else if (current == DINER) renderDiner();
  else if (current == IMPOUND) renderImpound();
  else renderSafe();
}

}  // namespace venues
