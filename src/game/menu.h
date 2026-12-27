#pragma once
// Start menu, the How to play screen, the settings, the panel of the view screen
// and the pause menu. Turn to choose, press to confirm. Every list goes around at
// its ends. What runs behind them is drawn before, by the main file.
#include "config.h"
#include "gfxutil.h"
#include "sprites.h"
#include "intro.h"
#include "city.h"

namespace menu {

enum Item { CONTINUE, PLAY, HOW_TO, GOALS, SETTINGS, COUNT };
enum Choice { NONE, RESUME, START, SHOW_HOW_TO, SHOW_GOALS, SHOW_SETTINGS };

int selected = 0;

void reset() { selected = 0; }

Choice update(int clicks, bool press, bool canContinue) {
  const int count = canContinue ? 5 : 4;
  selected = wrapIndex(selected + clicks, count);
  if (!press) return NONE;
  const int item = selected + (canContinue ? 0 : 1);
  return item == CONTINUE ? RESUME : item == PLAY ? START : item == HOW_TO ? SHOW_HOW_TO : item == GOALS ? SHOW_GOALS : SHOW_SETTINGS;
}

// Start menu, one entry per screen shape (screen::Shape). All positions are
// measured from the middle of the screen.
struct Layout {
  int16_t listX, listY;      // middle of the first pill
  int16_t gap;               // from one pill to the next
  int16_t pillW, pillH;
  const Sprite *logo;        // small logo beside or above the list, or none
  int16_t logoX, logoY;
};
const Layout LAYOUTS[4] = {
  {0, 0, 34, 144, 30, &SPR_LOGO_XXS, 0, -57},         // BIG: logo above the list
  {0, 12, 32, 131, 28, &SPR_LOGO_S, 0, -60},         // PORTRAIT: logo above the list
  {52, -35, 35, 130, 30, &SPR_LOGO_XS, -68, 0},     // LANDSCAPE: logo left of the list
  {58, -36, 36, 142, 32, &SPR_LOGO_XS, -76, 0},     // WIDE 320x170
};

// `battery` is the level in percent, or -1 on a board that has none to show.
// `logo`: draw it too. Over the city the display adds it (see logoPlace).
void render(int battery, bool logo, bool canContinue = false) {
  // Each item sits in its own pill over the scene: black, or pink when selected.
  const uint16_t black = C(0x0a0014), pink = C(0xff3ea5);
  const Sprite *items[COUNT] = {&SPR_MENU_CONTINUE, &SPR_MENU_PLAY, &SPR_MENU_HOWTO, &SPR_MENU_GOALS, &SPR_MENU_SETTINGS};
  const int count = canContinue ? 5 : 4, first = canContinue ? 0 : 1;
  const Layout &L = LAYOUTS[screen::shape()];
  const int cx = screen::cx, cy = screen::cy;
  if (L.logo && logo) drawSprite(*L.logo, cy + L.logoY, L.logoX);
  const int gap = count >= 5 ? L.gap - 10 : L.gap;
  const int midY = cy + L.listY + L.gap;
  const int startY = midY - ((count - 1) * gap) / 2;
  for (int i = 0; i < count; i++) {
    int y = startY + i * gap;
    gfx->fillRoundRect(cx + L.listX - L.pillW / 2, y - L.pillH / 2, L.pillW, L.pillH, L.pillH / 2, i == selected ? pink : black);
    drawSprite(*items[first + i], y, L.listX);
  }
  if (battery >= 0) {   // top left corner; a round screen has none, so there it sits at the top
    if (screen::isRound) batteryIcon(cx - 11, 10, battery);
    else batteryIcon(5, 5, battery);
  }
}

// ---------- How to play -------------------------------------------------------
// The rules on one screen; press goes back to the menu. Each shape has its own
// list of lines: x from the middle of the screen, y as a screen row. A narrow
// screen gets the long line in two parts, a low one gets two columns.
struct HowLine { const Sprite *text; int16_t x, y; };
const Sprite &HOW_STEER = STEERS_BY_TILT ? SPR_HOW_TILT : SPR_HOW1;   // the board says how it steers
const HowLine HOW_BIG[] = {
  {&HOW_STEER, 0, 82}, {&SPR_HOW2, 0, 98}, {&SPR_HOW_COINS, 0, 118}, {&SPR_HOW_STARS, 0, 134},
  {&SPR_HOW3, 0, 154}, {&SPR_HOW4, 0, 170}, {&SPR_HOW5, 0, 186}, {HAS_WORLD ? &SPR_HOW_PAGES : &SPR_BACK, 0, 210}, {nullptr, 0, 0}};
const HowLine HOW_PORTRAIT[] = {
  {&HOW_STEER, 0, 60}, {&SPR_HOW2, 0, 76}, {&SPR_HOW_COINS, 0, 98}, {&SPR_HOW_STARS_A, 0, 114}, {&SPR_HOW_STARS_B, 0, 130},
  {&SPR_HOW3, 0, 152}, {&SPR_HOW4, 0, 168}, {&SPR_HOW5, 0, 184}, {&SPR_BACK, 0, 218}, {nullptr, 0, 0}};
const HowLine HOW_LANDSCAPE[] = {
  {&HOW_STEER, -61, 46}, {&SPR_HOW2, -61, 62}, {&SPR_HOW_COINS, -61, 80}, {&SPR_HOW_STARS_A, -61, 96}, {&SPR_HOW_STARS_B, -61, 112},
  {&SPR_HOW3, 57, 50}, {&SPR_HOW4, 57, 66}, {&SPR_HOW5, 57, 82}, {&SPR_BACK, 57, 112}, {nullptr, 0, 0}};
const HowLine HOW_WIDE[] = {
  {&HOW_STEER, -80, 45}, {&SPR_HOW2, -80, 64}, {&SPR_HOW_COINS, -80, 83}, {&SPR_HOW_STARS_A, -80, 102}, {&SPR_HOW_STARS_B, -80, 121},
  {&SPR_HOW3, 80, 45}, {&SPR_HOW4, 80, 64}, {&SPR_HOW5, 80, 83}, {&SPR_BACK, 80, 121}, {nullptr, 0, 0}};
const HowLine *const HOW_LINES[4] = {HOW_BIG, HOW_PORTRAIT, HOW_LANDSCAPE, HOW_WIDE};
const int16_t HOW_TITLE_Y[4] = {50, 22, 13, 13};   // the line under the title follows 18 rows below

// The free city and Street Mode have pages of their own; turning shows the next.
// CardputerZero's 320x170 screen is low, so the pages use two columns.
const HowLine HOW_WORLD[] = {
  {&SPR_HOW_DRIVE, -80, 45}, {&SPR_HOW2, -80, 64}, {&SPR_HOW_COINS, -80, 83}, {&SPR_HOW_DROP, -80, 102},
  {&SPR_HOW_PERSON, 80, 45}, {&SPR_HOW_COPS, 80, 64}, {&SPR_HOW_HITS, 80, 83},
  {&SPR_HOW_PAGES, 0, 128}, {nullptr, 0, 0}};
const HowLine HOW_STREET_BIG[] = {
  {&SPR_HOW_S_WALK, 0, 82}, {&SPR_HOW_S_USE, 0, 98}, {&SPR_HOW_S_EXTRA, 0, 114}, {&SPR_HOW_S_KEYS, 0, 130},
  {&SPR_HOW_S_DRIVERS, 0, 146}, {&SPR_HOW_S_STOP, 0, 162}, {&SPR_HOW_S_ANGRY, 0, 178}, {&SPR_HOW_S_HEAL, 0, 194},
  {&SPR_HOW_PAGES, 0, 218}, {nullptr, 0, 0}};
const HowLine HOW_STREET_PORTRAIT[] = {
  {&SPR_HOW_S_WALK, 0, 60}, {&SPR_HOW_S_USE, 0, 76}, {&SPR_HOW_S_EXTRA, 0, 92}, {&SPR_HOW_S_KEYS, 0, 108},
  {&SPR_HOW_S_DRIVERS, 0, 124}, {&SPR_HOW_S_STOP, 0, 140}, {&SPR_HOW_S_ANGRY, 0, 156}, {&SPR_HOW_S_HEAL, 0, 172},
  {&SPR_HOW_PAGES, 0, 200}, {nullptr, 0, 0}};
const HowLine HOW_STREET_LANDSCAPE[] = {
  {&SPR_HOW_S_WALK, -60, 46}, {&SPR_HOW_S_USE, -60, 62}, {&SPR_HOW_S_EXTRA, -60, 78}, {&SPR_HOW_S_KEYS, -60, 94},
  {&SPR_HOW_S_DRIVERS, 60, 46}, {&SPR_HOW_S_STOP, 60, 62}, {&SPR_HOW_S_ANGRY, 60, 78}, {&SPR_HOW_S_HEAL, 60, 94},
  {&SPR_HOW_PAGES, 0, 116}, {nullptr, 0, 0}};
const HowLine HOW_STREET_WIDE[] = {
  {&SPR_HOW_S_WALK, -80, 45}, {&SPR_HOW_S_USE, -80, 64}, {&SPR_HOW_S_EXTRA, -80, 83}, {&SPR_HOW_S_KEYS, -80, 102},
  {&SPR_HOW_S_DRIVERS, 80, 45}, {&SPR_HOW_S_STOP, 80, 64}, {&SPR_HOW_S_ANGRY, 80, 83}, {&SPR_HOW_S_HEAL, 80, 102},
  {&SPR_HOW_PAGES, 0, 128}, {nullptr, 0, 0}};
const HowLine *const HOW_STREET[4] = {HOW_STREET_BIG, HOW_STREET_PORTRAIT, HOW_STREET_LANDSCAPE, HOW_STREET_WIDE};

// page: 0 = Street Mode, 1 = Free City, 2 = Driving
void renderHowTo(int page) {
  gfx->fillScreen(C(0x14002e));
  const int titleY = HOW_TITLE_Y[screen::shape()];
  const Sprite *title = !HAS_WORLD ? &SPR_MENU_HOWTO
                       : page == 1 ? &SPR_HOW_CITY
                       : page == 2 ? &SPR_HOW_ROAD
                                   : &SPR_HOW_STREET;
  const HowLine *lines = !HAS_WORLD ? HOW_LINES[screen::shape()]
                         : page == 1 ? HOW_WORLD
                         : page == 2 ? HOW_LINES[screen::shape()]
                                     : HOW_STREET[screen::shape()];
  drawSprite(*title, titleY);
  gfx->drawFastHLine(screen::cx - 50, titleY + 18, 100, C(0xff3ea5));
  for (const HowLine *l = lines; l && l->text; l++) drawSprite(*l->text, l->y, l->x);
}

// ---------- Settings ----------------------------------------------------------
// A list of lines, each with a value that a press changes. The scene behind it
// shows every choice at once. A mode with other settings opens its own list.
struct Line {
  const Sprite *name;
  uint8_t *value;                // null: this line goes back
  const Sprite *const *names;    // one for each value
  uint8_t count;
};
enum Change { NOTHING, CHANGED, DONE, OPEN_RADIO };

const Sprite *const PLACE_NAMES[city::PLACES] = {&SPR_HIGHWAY, &SPR_BEACH, &SPR_CITY};
const Sprite *const TIME_NAMES[city::TIMES] = {&SPR_DAY, &SPR_SUNSET, &SPR_NIGHT};
const Line PLACE = {&SPR_SET_PLACE, &city::place, PLACE_NAMES, city::PLACES};
const Line GO_BACK = {&SPR_SET_BACK, nullptr, nullptr, 0};
const Line ROAD_SETTINGS[] = {PLACE, {&SPR_SET_TIME, &city::timeOfDay, TIME_NAMES, city::TIMES}, GO_BACK};

const Line *lines = ROAD_SETTINGS;
int lineCount = 0, setting = 0;

template <int N> void openSettings(const Line (&list)[N]) {
  lines = list;
  lineCount = N;
  setting = 0;
}

Change updateSettings(int clicks, bool press) {
  setting = wrapIndex(setting + clicks, lineCount);
  if (!press) return NOTHING;
  const Line &l = lines[setting];
  if (l.name == &SPR_SET_RADIO) return OPEN_RADIO;
  if (!l.value) return DONE;
  *l.value = wrapIndex(*l.value + 1, l.count);
  return CHANGED;
}

struct SettingsLayout {
  int16_t up;             // middle of the last line, above the bottom edge
  int16_t gap;            // from one line to the next
  int16_t pillW, pillH;
};
const SettingsLayout SETTINGS_LAYOUTS[4] = {
  {38, 28, 148, 24},      // BIG
  {22, 28, 127, 24},      // PORTRAIT
  {15, 26, 148, 23},      // LANDSCAPE
  {22, 28, 176, 24},      // WIDE 320x170
};
const SettingsLayout LONG_LIST_BIG = {38, 20, 166, 19};
const SettingsLayout LONG_LIST_WIDE = {30, 18, 200, 17};   // WIDE 320x170: eight lines fit with roomy pills
const SettingsLayout LONG_LIST_WIDE_TIGHT = {20, 14, 210, 14};   // more than eight lines (audio settings added)
const int LONG = 4;
const int SETTING_INSET = 11;   // from the end of a pill to its text
const int SETTING_EDGE = 4;     // the panel is this much larger than its lines

void renderSettings() {
  const SettingsLayout &L = lineCount > LONG
      ? (screen::shape() == screen::WIDE
             ? (lineCount > 8 ? LONG_LIST_WIDE_TIGHT : LONG_LIST_WIDE)
             : LONG_LIST_BIG)
      : SETTINGS_LAYOUTS[screen::shape()];
  const int panelW = L.pillW + 2 * SETTING_EDGE, panelH = (lineCount - 1) * L.gap + L.pillH + 2 * SETTING_EDGE;
  gfx->fillRoundRect(screen::cx - panelW / 2, screen::h - L.up + L.pillH / 2 + SETTING_EDGE - panelH, panelW, panelH, L.pillH / 2 + SETTING_EDGE, C(0x0a0014));
  for (int i = 0; i < lineCount; i++) {
    const Line &l = lines[i];
    const int y = screen::h - L.up - (lineCount - 1 - i) * L.gap;
    if (i == setting) gfx->fillRoundRect(screen::cx - L.pillW / 2, y - L.pillH / 2, L.pillW, L.pillH, L.pillH / 2, C(0xff3ea5));
    if (!l.value) { drawSprite(*l.name, y); continue; }
    const int end = L.pillW / 2 - SETTING_INSET;   // name on the left, value on the right
    const Sprite &value = *l.names[*l.value];
    drawSprite(*l.name, y, l.name->w / 2 - end);
    drawSprite(value, y, end - value.w / 2);
  }
}

// ---------- View screen ------------------------------------------------------
// After Play the empty road runs in the view the run will use. This draws the
// small panel over it: the name of the view and how to get the other one.
struct ViewLayout {
  int16_t panelY, panelW, panelH;   // the panel hangs below the top edge
  int16_t nameX, nameY;             // name and hint, from the middle of the panel
  int16_t hintX, hintY;
  int16_t pressUp;                  // "press to start", above the bottom edge
};
const ViewLayout VIEWS[4] = {
  {36, 108, 64, 0, -8, 0, 18, 28},     // BIG: a round screen is narrow at the top, so the panel sits lower
  {16, 108, 64, 0, -8, 0, 18, 16},     // PORTRAIT
  {5, 152, 36, -46, 1, 22, 1, 11},     // LANDSCAPE: name and hint side by side
  {8, 200, 56, 0, -10, 0, 12, 12},     // WIDE 320x170: name above hint
};

const int VIEW_EDGE = 10;   // at least this much panel on both sides of the name

void renderView(const Sprite &name, const Sprite &hint, float tm) {
  const ViewLayout &L = VIEWS[screen::shape()];
  const int w = max<int>(L.panelW, name.w + 2 * VIEW_EDGE), x = screen::cx - w / 2, mid = L.panelY + L.panelH / 2;
  gfx->fillRoundRect(x, L.panelY, w, L.panelH, 10, C(0x0a0014));
  gfx->drawRoundRect(x, L.panelY, w, L.panelH, 10, C(0xff3ea5));
  drawSprite(name, mid + L.nameY, L.nameX);
  drawSprite(hint, mid + L.hintY, L.hintX);
  if ((int)(tm * 2) % 2 == 0) drawSprite(SPR_PRESS_START, screen::h - L.pressUp);
}

// ---------- Pause menu --------------------------------------------------------
// Drawn over the frozen game: a dark band across the middle of the screen with
// the title and the choices. One entry per screen::Shape.
struct PauseLayout {
  int16_t bandW;             // 0 = across the whole screen
  int16_t titleY, firstY;    // title and first choice, below the top of the band
};
const PauseLayout PAUSES[4] = {{0, 26, 62}, {0, 26, 62}, {150, 25, 57}, {0, 26, 58}};
const int PAUSE_H = 62, PAUSE_GAP = 26;   // height of the band without its choices, and one choice

int choice = 0;

void renderPause(const Sprite *const *items, int count) {
  const uint16_t pink = C(0xff3ea5);
  const PauseLayout &L = PAUSES[screen::shape()];
  const int cx = screen::cx, bw = L.bandW ? L.bandW : screen::w, bh = PAUSE_H + count * PAUSE_GAP;
  const int x0 = cx - bw / 2, y0 = screen::cy - bh / 2;
  gfx->fillRect(x0, y0, bw, bh, C(0x0a0014));
  gfx->writeFastHLine(x0, y0, bw, pink);                        // pink lines where the band ends on the screen
  gfx->writeFastHLine(x0, y0 + bh - 1, bw, pink);
  if (L.bandW) {
    gfx->fillRect(x0, y0, 1, bh, pink);
    gfx->fillRect(x0 + bw - 1, y0, 1, bh, pink);
  }
  drawSprite(SPR_PAUSED, y0 + L.titleY);
  for (int i = 0; i < count; i++) {
    const int y = y0 + L.firstY + i * PAUSE_GAP;
    if (i == choice) gfx->fillRoundRect(cx - 50, y - 11, 100, 22, 11, pink);
    drawSprite(*items[i], y);
  }
}

}  // namespace menu
