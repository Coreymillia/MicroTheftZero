// Micro Theft on CardputerZero. This is the original single-file Arduino
// sketch converted to a cooperative tick loop. The game rules, views, menus
// and world renderer are the same headers from the ESP32 project; only the
// board, display presentation and input are platform-specific.
#include <Preferences.h>

#include "config.h"
#include "board.h"
#include "gfxutil.h"
#include "sprite.h"
#include "sprites.h"
#include "intro.h"
#include "game.h"
#include "loading.h"
#include "view3d.h"
#include "menu.h"
#include "mode.h"
#include "world/goals.h"
#include "world/stats.h"
#include "radio.h"
#if HAS_WORLD
#include "world/world.h"
#include "world/settings.h"
#include "venues.h"
#endif
#include "platform/mtz_input.h"
#include "platform/mtz_audio.h"
#include "platform/mtz_stream.h"
#include "platform/mtz_radio_browser.h"

Arduino_GFX *gfx = board::canvas;

namespace {

Mode mode = Mode::Intro;
float modeT = 0;
bool paused = false;
Mode afterSiren = Mode::Wanted;
Preferences prefs;
const Ride FIRST_RIDE = HAS_WORLD ? FREE_CITY : ROAD_3D;
constexpr int kRideCount = HAS_WORLD ? (int)RIDES : (int)RIDES - 1;
int ride = FIRST_RIDE;
Mode settingsFrom = Mode::Menu;
int howPage = 1;   // 0 = Street Mode, 1 = Free City, 2 = Driving
int goalsPage = 0;   // 0 = basic goals, 1 = advanced goals, 2 = stats
bool snipePage = false;   // stats page: snipes sub-page open
bool quitRequested = false;
bool cityNeedsRender = true;
bool mapFromCity = false;
char volumeToast[48];
float volumeToastT = 0;
bool saveAvailable = false;
float autoSaveT = 0;
float statsSaveT = 0;
int lastDistrict = 0;

float streamRetry = 0;
bool streamLostNotified = false;

enum RadioView : uint8_t { RADIO_MAIN, RADIO_SEARCH_INPUT, RADIO_SEARCHING, RADIO_RESULTS };
RadioView radioView = RADIO_MAIN;
int radioSel = 0, radioSlotSel = 0, radioTargetSlot = 0, radioResultSel = 0, radioResultCount = 0;
char radioQuery[61] = {};
char radioMessage[48] = {};
float radioMessageT = 0;
mtz_radio_browser::SearchResult radioSearch;

constexpr int kMainW = SCREEN_W;
constexpr int kMainH = SCREEN_H;
constexpr int kWorldW = SCREEN_W;
constexpr int kWorldH = SCREEN_H;

void useMainScreen() {
    screen::w = kMainW;
    screen::h = kMainH;
    screen::cx = kMainW / 2;
    screen::cy = kMainH / 2;
    screen::isRound = false;
    screen::lying = false;
}

void useWorldScreen() {
    screen::w = kWorldW;
    screen::h = kWorldH;
    screen::cx = kWorldW / 2;
    screen::cy = kWorldH / 2;
    screen::isRound = false;
    screen::lying = false;
}

// ---------- The free city ----------------------------------------------------
#if HAS_WORLD
void fullFrame() {
    useMainScreen();
    gfx = board::canvas;
}

void beginCity() { world::init(); }

void drawCity(bool hud, bool allowReuse = false) {
    useWorldScreen();
    uint8_t *frame = board::smallFrame();
    if (!(allowReuse && !cityNeedsRender)) {
        world::render(frame, hud);
        cityNeedsRender = false;
    }
    board::presentCity(frame, world::rgb);
    fullFrame();
}

void updateCity(float dt, int clicks, int turn = 0, int move = 0, int holdTurn = 0, int holdMove = 0, bool boost = false) {
    cityNeedsRender = true;
    world::update(dt, clicks, turn, move, holdTurn, holdMove, boost);
}

void useCityAction() { world::useVehicle(); }
void useShoveAction() { world::shoveNearby(); }

void drawCityPrompt() {
    if (world::outFor > 0) return;
    const char *msg = world::servicePadPrompt();
    if (!msg) msg = world::jobPrompt();
    if (!msg) {
        if (world::onFoot) {
            const int venue = world::venueAtDoorKind();
            if (world::grabTarget >= 0) msg = "HOLD ON!";
            else if (venue >= 0) msg = world::venuePrompt(venue);
            else if (world::canEnter()) msg = "E ENTER CAR";
            else if (world::canGrab()) msg = "E GRAB CAR";
            else if (world::canTalk()) msg = "E TALK  CTRL SHOVE";
        } else if (ride == STREET_MODE) {
            msg = "E GET OUT";
        }
    }
    if (!msg) return;
    gfx->setTextSize(1);
    const int w = (int)strlen(msg) * 6 + 10, x = screen::cx - w / 2;
    const int y = world::jobActive() ? (world::showClock ? 36 : 20) : (world::showClock ? 22 : 4);
    gfx->fillRoundRect(x, y, w, 12, 6, C(0x0a0014));
    gfx->drawRoundRect(x, y, w, 12, 6, C(0xff3ea5));
    gfx->setTextColor(C(0xffffff));
    gfx->setCursor(x + 5, y + 3);
    gfx->print(msg);
}

void drawSpeech() {
    if (!world::speechText || world::speechLeft <= 0) return;
    const char *msg = world::speechText;
    gfx->setTextSize(2);
    const int tw = (int)strlen(msg) * 12;
    const int w = min(screen::w - 8, tw + 16);
    const int x = screen::cx - w / 2, y = screen::h - 46;
    gfx->fillRoundRect(x, y, w, 20, 10, C(0x0a0014));
    gfx->drawRoundRect(x, y, w, 20, 10, C(0xff3ea5));
    gfx->setTextColor(C(0xffffff));
    gfx->setCursor(screen::cx - tw / 2, y + 3);
    gfx->print(msg);
}

void showToast(const char *text) {
    snprintf(volumeToast, sizeof volumeToast, "%s", text);
    volumeToastT = 1.4f;
}

void showVolumeToast() {
    char buf[24];
    if (mtz_audio::muted()) showToast("MUTED");
    else {
        snprintf(buf, sizeof buf, "VOLUME %d%%", mtz_audio::volume());
        showToast(buf);
    }
}

void showStationToast() {
    if (!radio::stationValid(radio::stations[radio::current])) {
        showToast("NO STATION");
        return;
    }
    char buf[48];
    snprintf(buf, sizeof buf, "%s", radio::stations[radio::current].name);
    showToast(buf);
}

void drawVolumeToast() {
    if (volumeToastT <= 0) return;
    gfx->setTextSize(1);
    const int w = (int)strlen(volumeToast) * 6 + 10;
    const int x = screen::cx - w / 2, y = 36;
    gfx->fillRoundRect(x, y, w, 12, 6, C(0x0a0014));
    gfx->drawRoundRect(x, y, w, 12, 6, C(0xff3ea5));
    gfx->setTextColor(C(0xffffff));
    gfx->setCursor(x + 5, y + 3);
    gfx->print(volumeToast);
}

void drawHealth() {
    if (ride != STREET_MODE && world::health >= world::MAX_HEALTH) return;
    const int pipW = 6, gap = 2, x = 5, y = 22;
    const int w = world::MAX_HEALTH * (pipW + gap) - gap;
    gfx->fillRoundRect(x - 2, y - 2, w + 4, pipW + 4, 5, C(0x0a0014));
    for (int i = 0; i < world::MAX_HEALTH; i++)
        gfx->fillRect(x + i * (pipW + gap), y, pipW, pipW, i < world::health ? C(0x50ff90) : C(0x2a1240));
}

void drawHeroHealth() {
    if (world::onFoot || !world::meHero) return;
    const int labelW = 3 * 6, barW = 40, w = labelW + 4 + barW + 10, h = 12;
    const int x = screen::w - w - 4, y = 22;
    gfx->setTextSize(1);
    gfx->fillRoundRect(x, y, w, h, 6, C(0x0a0014));
    gfx->drawRoundRect(x, y, w, h, 6, C(0xff3ea5));
    gfx->setTextColor(C(0xffffff));
    gfx->setCursor(x + 5, y + 3);
    gfx->print("CAR");
    const int bx = x + 5 + labelW + 4, by = y + 3, bh = 6;
    gfx->fillRect(bx, by, barW, bh, C(0x2a1240));
    const float hp = max(0.0f, min(1.0f, world::heroHealth / HERO_HEALTH_MAX));
    const uint16_t col = hp > 0.55f ? C(0x50ff90) : hp > 0.28f ? C(0xffd84a) : C(0xff4a4a);
    const int fw = (int)(barW * hp + 0.5f);
    if (fw > 0) gfx->fillRect(bx, by, fw, bh, col);
}

void drawJobHud() {
    if (!world::jobActive()) return;
    char buf[48];
    const float px = world::onFoot ? world::foot.x : world::me.x;
    const float py = world::onFoot ? world::foot.y : world::me.y;
    const float dist = hypotf(world::jobTargetX() - px, world::jobTargetY() - py);
    const int sec = max(0, (int)ceilf(world::job.timeLeft));
    const bool delivery = world::job.type == world::JOB_DELIVERY;
    snprintf(buf, sizeof buf, "%s %s %dS %dC", delivery ? "DELIVERY" : "TAXI",
             world::job.stage == world::JOB_STAGE_PICKUP ? "PICKUP" : "DROP", sec, (int)ceilf(dist));
    gfx->setTextSize(1);
    const int w = (int)strlen(buf) * 6 + 10, x = screen::cx - w / 2;
    const int y = world::showClock ? 22 : 4;
    const bool urgent = world::job.timeLeft < 10.0f && ((int)(world::me.t * 6.0f) & 1);
    gfx->fillRoundRect(x, y, w, 12, 6, C(0x0a0014));
    gfx->drawRoundRect(x, y, w, 12, 6, urgent ? C(0xff4a4a) : (delivery ? C(0x3ef0ff) : C(0xffd84a)));
    gfx->setTextColor(C(0xffffff));
    gfx->setCursor(x + 5, y + 3);
    gfx->print(buf);
}

void drawOut() {
    if (world::outFor <= 0) return;
    const int x = 54, y = 58, w = 212, h = 46;
    gfx->fillRoundRect(x, y, w, h, 8, C(0x0a0014));
    gfx->drawRoundRect(x, y, w, h, 8, C(0xff3ea5));
    gfx->setTextSize(2);
    const char *title = "KNOCKED OUT!";
    gfx->setTextColor(C(0xffffff));
    gfx->setCursor(screen::cx - (int)strlen(title) * 6, y + 8);
    gfx->print(title);
    gfx->setTextSize(1);
    const char *sub = "WAKING UP AT THE SAFE HOUSE";
    gfx->setTextColor(C(0xffb8e0));
    gfx->setCursor(screen::cx - (int)strlen(sub) * 3, y + 30);
    gfx->print(sub);
}

void drawBoostMeter() {
    if (world::onFoot) return;
    const bool active = world::boostLeft > 0;
    const bool ready = world::boostCool <= 0;
    const float bsec = world::boostSecondsNow();
    const float bcd = world::boostCooldownNow();
    const float fill = active ? world::boostLeft / bsec
                              : ready ? 1.0f
                                      : max(0.0f, 1.0f - world::boostCool / bcd);
    const int labelW = 5 * 6, barW = 44, w = labelW + 4 + barW + 12, h = 12;
    const int x = screen::cx - w / 2, y = screen::h - h - 3;
    gfx->setTextSize(1);
    gfx->fillRoundRect(x, y, w, h, 6, C(0x0a0014));
    gfx->drawRoundRect(x, y, w, h, 6, C(0xff3ea5));
    gfx->setTextColor(C(0xffffff));
    gfx->setCursor(x + 6, y + 3);
    gfx->print("BOOST");
    const int bx = x + 6 + labelW + 4, by = y + 3, bh = 6;
    gfx->fillRect(bx, by, barW, bh, C(0x2a1240));
    const uint16_t col = active ? C(0xff3ea5) : ready ? C(0x3ef0ff) : C(0x8a6aa8);
    const int fw = (int)(barW * max(0.0f, min(1.0f, fill)) + 0.5f);
    if (fw > 0) gfx->fillRect(bx, by, fw, bh, col);
}

void cruiseCity(float dt) {
    cityNeedsRender = true;
    world::byItself = true;
    world::update(dt);
}

void startCity(bool walk = false) {
    goals::resetRun();
    stats::setCoinsHeld(0);
    world::reset();
    world::byItself = false;
    world::manualDrive = walk;
    if (walk) world::startOnFoot();
    cityNeedsRender = true;
    uint8_t dummy = 0;
    prefs.putBytes("save", &dummy, 0);
    saveAvailable = false;
    autoSaveT = 0;
    lastDistrict = 0;
}

void saveStats() {
    if (!stats::dirty) return;
    uint8_t buf[stats::SAVE_BYTES];
    const int n = stats::writeState(buf, sizeof buf);
    if (n > 0) prefs.putBytes("stats", buf, n);
    stats::dirty = false;
}

void saveGame() {
    saveStats();
    if (world::outFor > 0 || world::grabTarget >= 0 || world::caughtFor > 0) return;
    uint8_t buf[world::SAVE_BYTES];
    const uint8_t r = ride == STREET_MODE ? 1 : 0;
    if (world::writePlayerSave(buf, sizeof buf, r)) {
        prefs.putBytes("save", buf, world::SAVE_BYTES);
        saveAvailable = true;
    }
}

void leaveCity() {
    world::reset();
    cityNeedsRender = true;
}
void openCityMap() { world::openMap(); }

void drawCityMap(float dt, int clicks) {
    world::zoomMap(clicks, dt);
    useWorldScreen();
    uint8_t *frame = board::smallFrame();
    world::renderMap(frame);
    board::presentCity(frame, world::rgb);
    fullFrame();
}

void wakeCity() { world::startSky(); }

void drawStart(float dt) {
    if (world::stillStart) {
        fullFrame();
        intro::renderScene(dt);
        return;
    }
    cruiseCity(dt);
    world::sunsetSky();
    drawCity(false);
}
#else
void fullFrame() { useMainScreen(); gfx = board::canvas; }
void beginCity() {}
void drawCity(bool) {}
void updateCity(float, int, int = 0, int = 0, int = 0, int = 0, bool = false) {}
void useCityAction() {}
void useShoveAction() {}
void drawCityPrompt() {}
void drawSpeech() {}
void showToast(const char *text) {
    snprintf(volumeToast, sizeof volumeToast, "%s", text);
    volumeToastT = 1.4f;
}

void showVolumeToast() {
    char buf[24];
    if (mtz_audio::muted()) showToast("MUTED");
    else {
        snprintf(buf, sizeof buf, "VOLUME %d%%", mtz_audio::volume());
        showToast(buf);
    }
}

void showStationToast() {
    if (!radio::stationValid(radio::stations[radio::current])) {
        showToast("NO STATION");
        return;
    }
    char buf[48];
    snprintf(buf, sizeof buf, "%s", radio::stations[radio::current].name);
    showToast(buf);
}

void drawVolumeToast() {
    if (volumeToastT <= 0) return;
    gfx->setTextSize(1);
    const int w = (int)strlen(volumeToast) * 6 + 10;
    const int x = screen::cx - w / 2, y = 36;
    gfx->fillRoundRect(x, y, w, 12, 6, C(0x0a0014));
    gfx->drawRoundRect(x, y, w, 12, 6, C(0xff3ea5));
    gfx->setTextColor(C(0xffffff));
    gfx->setCursor(x + 5, y + 3);
    gfx->print(volumeToast);
}

void drawHealth() {}
void drawOut() {}
void drawBoostMeter() {}
void cruiseCity(float) {}
void startCity(bool = false) {}
void leaveCity() {}
void openCityMap() {}
void drawCityMap(float, int) {}
void wakeCity() {}
void drawStart(float dt) {
    fullFrame();
    intro::renderScene(dt);
}
#endif

// ---------- The road -----------------------------------------------------------
void drawGame(uint32_t ms, bool hud) {
    fullFrame();
    if (game::view3d) view3d::render(ms, hud);
    else game::render(ms, hud);
}

void pickRide(int r) {
    ride = r;
    game::setView3d(ride != ROAD_2D);
}

void drawRide(float dt, uint32_t ms) {
    if (ride == FREE_CITY || ride == STREET_MODE) {
        cruiseCity(dt);
        drawCity(false);
    } else {
        fullFrame();
        game::cruise(dt);
        drawGame(ms, false);
    }
}

const Sprite &rideName() {
    if (ride == FREE_CITY) return SPR_FREE_CITY;
    if (ride == STREET_MODE) return SPR_STREET_MODE;
    if (HAS_WORLD) return ride == ROAD_3D ? SPR_DRIVE_3D : SPR_DRIVE_2D;
    return ride == ROAD_3D ? SPR_MODE_3D : SPR_MODE_2D;
}

const Sprite &rideHint() {
    if (HAS_WORLD) return SPR_TURN_CHANGE;
    if (SCREEN_TURNS) return ride == ROAD_3D ? SPR_ROTATE_2D : SPR_ROTATE_3D;
    return ride == ROAD_3D ? SPR_TURN_2D : SPR_TURN_3D;
}

void keep(const char *key, bool value) {
    if (!prefs.isKey(key) || prefs.getBool(key) != value) prefs.putBool(key, value);
}

void keepRide() {
    if (SCREEN_TURNS) return;
    if (HAS_WORLD) {
        keep("free", ride == FREE_CITY);
        keep("foot", ride == STREET_MODE);
    }
    if (ride != FREE_CITY && ride != STREET_MODE) keep("view3d", ride == ROAD_3D);
}

int keptRide() {
    if (HAS_WORLD && prefs.getBool("foot", false)) return STREET_MODE;
    if (HAS_WORLD && prefs.getBool("free", WORLD_DEFAULT)) return FREE_CITY;
    return prefs.getBool("view3d", VIEW_3D_DEFAULT) ? ROAD_3D : ROAD_2D;
}

// ---------- Changing the screen -----------------------------------------------
void setMode(Mode m) {
    mode = m;
    modeT = 0;
    paused = false;
    game::endChoice = 0;
    if (m == Mode::Intro) intro::reset();
    if (m == Mode::View || (m == Mode::Settings && settingsFrom == Mode::Menu)) wakeCity();
    if (m == Mode::HowTo) howPage = 1;
    if (m == Mode::Goals) { goalsPage = 0; snipePage = false; }
    if (m == Mode::Loading) loading::next();
    if (m == Mode::Play || m == Mode::View || m == Mode::Settings) game::reset();
}

void startRide() {
    if (ride == FREE_CITY || ride == STREET_MODE) startCity(ride == STREET_MODE);
    setMode((ride == FREE_CITY || ride == STREET_MODE) ? Mode::City : Mode::Play);
}

bool continueGame() {
#if HAS_WORLD
    uint8_t buf[world::SAVE_BYTES];
    const int len = (int)prefs.getBytes("save", buf, sizeof buf);
    uint8_t savedRide = 0;
    if (!world::validSave(buf, len, &savedRide)) return false;
    world::reset();
    if (!world::applyPlayerSave(buf, len)) return false;
    world::byItself = false;
    pickRide(savedRide == 1 ? STREET_MODE : FREE_CITY);
    cityNeedsRender = true;
    autoSaveT = 0;
    lastDistrict = 0;
    setMode(Mode::City);
    return true;
#else
    return false;
#endif
}

// ---------- Pause menus ---------------------------------------------------------
const Sprite *const ROAD_PAUSE[] = {&SPR_PAUSE_RESUME, &SPR_PAUSE_RESTART, &SPR_PAUSE_EXIT};
enum { ROAD_RESUME, ROAD_RESTART, ROAD_EXIT, ROAD_CHOICES };
const Sprite *const CITY_PAUSE[] = {&SPR_PAUSE_RESUME, &SPR_PAUSE_MAP, &SPR_PAUSE_SETTINGS, &SPR_PAUSE_EXIT};
enum { CITY_RESUME, CITY_MAP, CITY_SETTINGS, CITY_EXIT, CITY_CHOICES };

// ---------- Settings -------------------------------------------------------------
#if HAS_WORLD
void openSettings(Mode from) {
    settingsFrom = from;
    if (from == Mode::Menu) menu::openSettings(world::SETTINGS);
    else menu::openSettings(world::PAUSE_SETTINGS);
    setMode(Mode::Settings);
}

void loadSettings() {
    uint8_t stored[world::KEPT_COUNT];
    world::loadSettings(stored, prefs.getBytes("city", stored, sizeof stored));
}

void applySettings() {
    world::applySettings();
    prefs.putBool("radioon", world::radioOn != 0);
    cityNeedsRender = true;
    uint8_t stored[world::KEPT_COUNT];
    world::storeSettings(stored);
    prefs.putBytes("city", stored, sizeof stored);
}

void drawCitySettings(float dt) {
    const bool waiting = settingsFrom == Mode::CityPaused;
    if (!waiting) cruiseCity(dt);
    drawCity(waiting || world::showClock, waiting);
}
#else
void openSettings(Mode from) {
    settingsFrom = from;
    menu::openSettings(menu::ROAD_SETTINGS);
    setMode(Mode::Settings);
}
void loadSettings() { city::timeOfDay = min<int>(prefs.getUChar("time", TIME_DEFAULT), city::TIMES - 1); }
void applySettings() { prefs.putUChar("time", city::timeOfDay); }
void drawCitySettings(float) {}
#endif

void drawSettings(float dt, uint32_t ms) {
    if (HAS_WORLD && menu::lines[menu::setting].value != &city::place) {
        drawCitySettings(dt);
    } else {
        fullFrame();
        game::cruise(dt);
        view3d::render(ms, false);
    }
    menu::renderSettings();
}

// ---------- Frame counter ---------------------------------------------------
int fps = 0;
void drawFps() {
    static uint32_t t0 = millis();
    static int frames = 0;
    frames++;
    uint32_t now = millis();
    if (now - t0 >= 500) {
        fps = frames * 1000 / (now - t0);
        frames = 0;
        t0 = now;
    }
    char buf[12];
    snprintf(buf, sizeof buf, "%d FPS", fps);
    gfx->setTextSize(1);
    gfx->setTextColor(C(0xffffff));
    gfx->setCursor(screen::cx - (int)strlen(buf) * 3, screen::h - 14);
    gfx->print(buf);
}

void drawGoals(int page) {
    page = page == 1 ? 1 : 0;
    fullFrame();
    gfx->fillScreen(C(0x14002e));
    gfx->setTextSize(2);
    gfx->setTextColor(C(0xff3ea5));
    const char *title = "GOALS";
    gfx->setCursor(screen::cx - (int)strlen(title) * 6, 8);
    gfx->print(title);
    char head[48];
    snprintf(head, sizeof head, "PAGE %d OF 2  %d OF %d DONE", page + 1, goals::pageDone(page), goals::pageCount(page));
    gfx->setTextSize(1);
    gfx->setTextColor(C(0xffffff));
    gfx->setCursor(screen::cx - (int)strlen(head) * 3, 28);
    gfx->print(head);
    static const int colX[2] = {8, 164};
    const int rowY = 46, rowH = 18;
    const int start = page == 0 ? 0 : goals::PAGE1_COUNT;
    const int count = goals::pageCount(page);
    const int leftCount = (count + 1) / 2;
    for (int j = 0; j < count; j++) {
        const int id = start + j;
        const int col = j < leftCount ? 0 : 1;
        const int row = j < leftCount ? j : j - leftCount;
        const int x = colX[col], y = rowY + row * rowH;
        const bool done = goals::isDone(id);
        gfx->fillRect(x, y, 10, 10, done ? C(0x50ff90) : C(0x0a0014));
        gfx->drawRect(x, y, 10, 10, done ? C(0xffffff) : C(0x8a7ab0));
        if (done) {
            gfx->drawLine(x + 2, y + 5, x + 4, y + 7, C(0x0a0014));
            gfx->drawLine(x + 4, y + 7, x + 8, y + 2, C(0x0a0014));
        }
        char label[48];
        const char *base = goals::LABELS[id];
        const int held = max(0, stats::state.coinsHeld);
        int coinTarget = 0;
        if (id == goals::COINS10) coinTarget = 10;
        else if (id == goals::COINS50) coinTarget = 50;
        else if (id == goals::COINS100) coinTarget = 100;
        else if (id == goals::COINS250) coinTarget = 250;
        else if (id == goals::COINS500) coinTarget = 500;
        if (coinTarget > 0) snprintf(label, sizeof label, "%s (%d/%d)", base, min(held, coinTarget), coinTarget);
        else if (id == goals::DRIVERS) snprintf(label, sizeof label, "%s (%d/3)", base, goals::driverCount());
        else if (id == goals::VENUES) snprintf(label, sizeof label, "%s (%d/5)", base, goals::venueCount());
        else if (id == goals::ARCADE3) snprintf(label, sizeof label, "%s (%d/3)", base, min(goals::state.arcadeWins, 3));
        else if (id == goals::CARS25) snprintf(label, sizeof label, "%s (%d/25)", base, min(goals::state.carsTaken, 25));
        else if (id == goals::POLICE3) snprintf(label, sizeof label, "%s (%d/3)", base, min(goals::state.policeCarsTaken, 3));
        else if (id == goals::SAFE3) snprintf(label, sizeof label, "%s (%d/3)", base, min(goals::state.safeEscapes, 3));
        else if (id == goals::WANTED5X3) snprintf(label, sizeof label, "%s (%d/3)", base, min(goals::state.wanted5Count, 3));
        else snprintf(label, sizeof label, "%s", base);
        gfx->setTextColor(done ? C(0x50ff90) : C(0xffffff));
        gfx->setCursor(x + 16, y + 2);
        gfx->print(label);
    }
    char line[40];
    snprintf(line, sizeof line, "COINS HELD %d", max(0, stats::state.coinsHeld));
    gfx->setTextColor(C(0xffd84a));
    gfx->setCursor(screen::cx - (int)strlen(line) * 3, 140);
    gfx->print(line);
    const char *back = "LEFT/RIGHT: PAGE  ENTER/ESC: BACK";
    gfx->setTextColor(C(0xffb8e0));
    gfx->setCursor(screen::cx - (int)strlen(back) * 3, 154);
    gfx->print(back);
}

void drawCenteredText(const char *s, int y, uint16_t col) {
    gfx->setTextSize(1);
    gfx->setTextColor(col);
    gfx->setCursor(screen::cx - (int)strlen(s) * 3, y);
    gfx->print(s);
}

uint16_t heatColour(float heat) {
    if (heat < 15.0f) return C(0x50ff90);
    if (heat < 35.0f) return C(0x3ef0ff);
    if (heat < 55.0f) return C(0xffd84a);
    if (heat < 78.0f) return C(0xff9a3e);
    return C(0xff4a4a);
}

void formatPlayTime(char *buf, int n, float seconds) {
    int t = seconds > 0.0f ? (int)seconds : 0;
    const int h = t / 3600, m = (t / 60) % 60;
    if (h > 0) snprintf(buf, n, "%dH %02dM", h, m);
    else snprintf(buf, n, "%02d:%02d", m, t % 60);
}

void drawStats() {
    fullFrame();
    gfx->fillScreen(C(0x14002e));
    gfx->setTextSize(2);
    gfx->setTextColor(C(0xff3ea5));
    const char *title = "STATS";
    gfx->setCursor(screen::cx - (int)strlen(title) * 6, 4);
    gfx->print(title);
    char buf[48];
    snprintf(buf, sizeof buf, "STYLE: %s", stats::ratingName());
    drawCenteredText(buf, 24, heatColour(stats::state.heat));
    const int bx = 76, by = 36, bw = 168, bh = 5;
    gfx->fillRect(bx, by, bw, bh, C(0x2a1240));
    const int fw = (int)(bw * stats::state.heat / STATS_HEAT_MAX + 0.5f);
    if (fw > 0) gfx->fillRect(bx, by, fw, bh, heatColour(stats::state.heat));
    gfx->drawRect(bx - 1, by - 1, bw + 2, bh + 2, C(0x8a3ab0));

    static const char *const labels[15] = {
        "TIME", "HELD", "COLLECTED", "SPENT", "LOST", "SNIPES", "JOBS", "SHOVED",
        "PEOPLE HIT", "COP FIGHTS", "COP CARS BURNED", "CAUGHT", "EVADED", "STREET FIGHTS", "STARS EARNED"
    };
    char vals[15][20];
    formatPlayTime(vals[0], sizeof vals[0], stats::state.playTime);
    snprintf(vals[1], sizeof vals[1], "%d", max(0, stats::state.coinsHeld));
    snprintf(vals[2], sizeof vals[2], "%d", stats::state.coinsCollected);
    snprintf(vals[3], sizeof vals[3], "%d", stats::state.coinsSpent);
    snprintf(vals[4], sizeof vals[4], "%d", stats::state.coinsLost);
    snprintf(vals[5], sizeof vals[5], "%d", stats::state.snipesTotal);
    snprintf(vals[6], sizeof vals[6], "%d", stats::state.jobsDone);
    snprintf(vals[7], sizeof vals[7], "%d", stats::state.peopleShoved);
    snprintf(vals[8], sizeof vals[8], "%d", stats::state.peopleHitCar);
    snprintf(vals[9], sizeof vals[9], "%d", stats::state.policeFights);
    snprintf(vals[10], sizeof vals[10], "%d", stats::state.policeCarsBurned);
    snprintf(vals[11], sizeof vals[11], "%d", stats::state.caught);
    snprintf(vals[12], sizeof vals[12], "%d", stats::state.evaded);
    snprintf(vals[13], sizeof vals[13], "%d", stats::state.fightsWon);
    snprintf(vals[14], sizeof vals[14], "%d", stats::state.starsEarned);
    for (int i = 0; i < 15; i++) {
        const int col = i < 8 ? 0 : 1;
        const int row = i < 8 ? i : i - 8;
        const int x = col == 0 ? 8 : 164;
        const int y = 50 + row * 10;
        if (i == 5) {
            gfx->fillRoundRect(x - 2, y - 1, 152, 10, 3, C(0x3a145a));
            gfx->drawRoundRect(x - 2, y - 1, 152, 10, 3, C(0xffd84a));
        }
        gfx->setTextSize(1);
        gfx->setTextColor(i == 5 ? C(0xffd84a) : C(0xffffff));
        gfx->setCursor(x, y);
        gfx->print(labels[i]);
        const int vw = (int)strlen(vals[i]) * 6;
        gfx->setTextColor(i == 5 ? C(0xffffff) : C(0xffd84a));
        gfx->setCursor(x + 148 - vw, y);
        gfx->print(vals[i]);
    }
    drawCenteredText("LEFT/RIGHT: PAGE  ENTER: SNIPES", 138, C(0xffb8e0));
    drawCenteredText("ESC: BACK", 150, C(0xffb8e0));
}

void drawSnipeCollection() {
    fullFrame();
    gfx->fillScreen(C(0x14002e));
    gfx->setTextSize(2);
    gfx->setTextColor(C(0xff3ea5));
    const char *title = "SNIPE COLLECTION";
    gfx->setCursor(screen::cx - (int)strlen(title) * 6, 4);
    gfx->print(title);
    char buf[40];
    snprintf(buf, sizeof buf, "TOTAL %d", stats::state.snipesTotal);
    drawCenteredText(buf, 23, C(0xffd84a));
    static const uint16_t cols[SNIPE_VARIANTS] = {C(0xff3ea5), C(0x2a7aff), C(0xffd84a), C(0x8fe3c0), C(0xb7a6ff), C(0xffffff)};
    for (int i = 0; i < SNIPE_VARIANTS; i++) {
        const int col = i % 3, row = i / 3;
        const int x = 14 + col * 100, y = 36 + row * 52, w = 92, h = 48;
        const int count = stats::state.snipes[i];
        const bool owned = count > 0;
        gfx->fillRoundRect(x, y, w, h, 6, C(0x1c0a34));
        gfx->drawRoundRect(x, y, w, h, 6, owned ? cols[i] : C(0x3a2060));
        const int cx = x + w / 2, sy = y + 16;
        const uint16_t fc = owned ? cols[i] : C(0x3a2060);
        gfx->fillRoundRect(cx - 9, sy - 8, 18, 14, 6, fc);
        gfx->fillRoundRect(cx + 3, sy - 12, 9, 9, 4, fc);
        gfx->fillRect(cx + 12, sy - 8, 4, 3, C(0xffd84a));
        gfx->fillRect(cx + 6, sy - 10, 2, 2, C(0x0a0014));
        gfx->setTextSize(1);
        gfx->setTextColor(owned ? C(0xffffff) : C(0x8a7aa8));
        gfx->setCursor(cx - (int)strlen(stats::SNIPE_NAMES[i]) * 3, y + 26);
        gfx->print(stats::SNIPE_NAMES[i]);
        snprintf(buf, sizeof buf, "COUNT %d", count);
        gfx->setTextColor(owned ? C(0xffd84a) : C(0x8a7aa8));
        gfx->setCursor(cx - (int)strlen(buf) * 3, y + 36);
        gfx->print(buf);
    }
    drawCenteredText("ENTER/ESC: BACK", 150, C(0xffb8e0));
}

// ---------- SET RADIO submenu -------------------------------------------------
void saveRadioStations() {
    uint8_t buf[radio::STORE_BYTES];
    if (radio::save(buf, sizeof buf) > 0) prefs.putBytes("radio", buf, radio::STORE_BYTES);
    prefs.putUChar("station", (uint8_t)(radio::current < 0 ? 0 : radio::current));
}

void loadRadioStations() {
    uint8_t buf[radio::STORE_BYTES];
    const int len = (int)prefs.getBytes("radio", buf, sizeof buf);
    if (!radio::load(buf, len)) {
        radio::setDefaults();
        const int old = prefs.getUChar("station", 0);
        if (old >= 0 && old < radio::SLOTS) radio::current = old;
    }
    radio::normalizeCurrent();
}

bool radioEnabled() {
#if HAS_WORLD
    return world::radioOn != 0;
#else
    return true;
#endif
}
void setRadioEnabled(bool on) {
#if HAS_WORLD
    world::radioOn = on ? 1 : 0;
    applySettings();
#else
    (void)on;
#endif
}

void radioSetMessage(const char *text) {
    snprintf(radioMessage, sizeof radioMessage, "%s", text ? text : "");
    radioMessageT = 2.2f;
}

void openRadio() {
    mtz_input::endTextInput();
    radio::normalizeCurrent();
    radioView = RADIO_MAIN;
    radioSlotSel = radio::current;
    radioSel = radioSlotSel + 1;
    radioMessage[0] = 0;
    radioMessageT = 0;
    setMode(Mode::Radio);
}

void radioBack() {
    if (radioView == RADIO_SEARCH_INPUT) {
        mtz_input::endTextInput();
        radioView = RADIO_MAIN;
        return;
    }
    if (radioView == RADIO_SEARCHING) {
        mtz_radio_browser::cancel();
        radioView = RADIO_SEARCH_INPUT;
        mtz_input::beginTextInput(radioQuery);
        return;
    }
    if (radioView == RADIO_RESULTS) {
        radioView = RADIO_SEARCH_INPUT;
        mtz_input::beginTextInput(radioQuery);
        return;
    }
    mtz_input::endTextInput();
    radioView = RADIO_MAIN;
    setMode(Mode::Settings);
}

void radioAssign(int slot, const radio::Station &src) {
    radio::Station st = src;
    radio::sanitizeDisplay(st.name, st.name, sizeof st.name);
    if (!radio::stationValid(st)) return;
    radio::stations[slot] = st;
    radio::current = slot;
    saveRadioStations();
    mtz_stream::stop();
    streamRetry = 0;
    streamLostNotified = false;
    radioSlotSel = slot;
    radioSel = slot + 1;
    radioSetMessage("STATION SAVED");
    mtz_audio::play(mtz_audio::Sfx::SELECT);
}

void radioStartSearch() {
    snprintf(radioQuery, sizeof radioQuery, "%s", mtz_input::textInput());
    mtz_input::endTextInput();
    radioSetMessage("");
    mtz_radio_browser::startSearch(radioQuery);
    radioView = RADIO_SEARCHING;
}

void radioUpdate(float dt, int turn, int move, bool press) {
    if (radioMessageT > 0.0f) radioMessageT -= dt;
    if (radioView == RADIO_SEARCH_INPUT) {
        if (mtz_input::takeTextSubmit()) {
            radioStartSearch();
        } else if (mtz_input::takeTextCancel()) {
            mtz_input::endTextInput();
            radioView = RADIO_MAIN;
        }
        return;
    }
    if (radioView == RADIO_SEARCHING) {
        mtz_radio_browser::SearchResult res;
        if (mtz_radio_browser::takeResult(res)) {
            if (!res.cancelled && res.success && res.count > 0) {
                radioSearch = res;
                radioResultCount = res.count;
                radioResultSel = 0;
                radioTargetSlot = radioSlotSel;
                radioView = RADIO_RESULTS;
            } else {
                radioSetMessage(res.error[0] ? res.error : "NO STATIONS FOUND");
                radioView = RADIO_SEARCH_INPUT;
                mtz_input::beginTextInput(radioQuery);
            }
        }
        return;
    }
    if (radioView == RADIO_RESULTS) {
        if (radioResultCount > 0) {
            if (move != 0) radioResultSel = wrapIndex(radioResultSel - move, radioResultCount);
            if (turn != 0) radioTargetSlot = wrapIndex(radioTargetSlot + turn, radio::SLOTS);
            if (press) {
                radioAssign(radioTargetSlot, radioSearch.items[radioResultSel]);
                radioView = RADIO_MAIN;
            }
        } else if (press) {
            radioView = RADIO_SEARCH_INPUT;
            mtz_input::beginTextInput(radioQuery);
        }
        return;
    }
    const int rows = 8;
    if (move != 0) radioSel = wrapIndex(radioSel - move, rows);
    if (turn != 0 && radioSel >= 4 && radioSel <= 5)
        radioSlotSel = wrapIndex(radioSlotSel + turn, radio::SLOTS);
    if (!press) return;
    switch (radioSel) {
        case 0:
            setRadioEnabled(!radioEnabled());
            mtz_stream::stop();
            streamRetry = 0;
            streamLostNotified = false;
            radioSetMessage(radioEnabled() ? "RADIO ON" : "RADIO OFF");
            mtz_audio::play(mtz_audio::Sfx::SELECT);
            break;
        case 1:
        case 2:
        case 3: {
            const int slot = radioSel - 1;
            radioSlotSel = slot;
            if (!radio::stationValid(radio::stations[slot])) {
                radioSetMessage("SLOT EMPTY");
                mtz_audio::play(mtz_audio::Sfx::SELECT);
                break;
            }
            radio::current = slot;
            saveRadioStations();
            mtz_stream::stop();
            streamRetry = 0;
            streamLostNotified = false;
            radioSetMessage("TUNED");
            mtz_audio::play(mtz_audio::Sfx::SELECT);
            break;
        }
        case 4:
            radioTargetSlot = radioSlotSel;
            radioMessageT = 0;
            mtz_input::beginTextInput(radioQuery);
            radioView = RADIO_SEARCH_INPUT;
            mtz_audio::play(mtz_audio::Sfx::SELECT);
            break;
        case 5: {
            const int slot = radioSlotSel;
            if (!radio::stationValid(radio::stations[slot])) {
                radioSetMessage("SLOT EMPTY");
                mtz_audio::play(mtz_audio::Sfx::SELECT);
                break;
            }
            radio::clearStation(radio::stations[slot]);
            if (radio::current == slot) {
                radio::normalizeCurrent();
                mtz_stream::stop();
                streamRetry = 0;
                streamLostNotified = false;
            }
            saveRadioStations();
            radioSetMessage("SLOT CLEARED");
            mtz_audio::play(mtz_audio::Sfx::SELECT);
            break;
        }
        case 6:
            radio::setDefaults();
            radio::current = 0;
            radioSlotSel = 0;
            radioSel = 1;
            saveRadioStations();
            mtz_stream::stop();
            streamRetry = 0;
            streamLostNotified = false;
            radioSetMessage("DEFAULTS RESTORED");
            mtz_audio::play(mtz_audio::Sfx::SELECT);
            break;
        case 7:
            mtz_input::endTextInput();
            radioView = RADIO_MAIN;
            setMode(Mode::Settings);
            break;
    }
}

void drawRadioTitle(const char *title) {
    gfx->setTextSize(2);
    gfx->setTextColor(C(0xff3ea5));
    gfx->setCursor(screen::cx - (int)strlen(title) * 6, 4);
    gfx->print(title);
}

void drawRadio() {
    fullFrame();
    gfx->fillScreen(C(0x14002e));
    if (radioView == RADIO_SEARCH_INPUT) {
        drawRadioTitle("FIND STATIONS");
        drawCenteredText("TYPE A STATION NAME OR LEAVE BLANK", 26, C(0x8a7aa8));
        gfx->fillRoundRect(16, 40, 288, 24, 6, C(0x0a0014));
        gfx->drawRoundRect(16, 40, 288, 24, 6, C(0xff3ea5));
        const char *q = mtz_input::textInput();
        const int len = (int)strlen(q);
        char shown[64];
        const int start = len > 40 ? len - 40 : 0;
        snprintf(shown, sizeof shown, "%s%s", q + start, ((int)(modeT * 2.0f) & 1) ? "_" : " ");
        gfx->setTextSize(1);
        gfx->setTextColor(len > 0 ? C(0xffffff) : C(0x8a7aa8));
        gfx->setCursor(24, 48);
        gfx->print(len > 0 ? shown : (((int)(modeT * 2.0f) & 1) ? "_" : " "));
        drawCenteredText("ENTER: SEARCH  ESC: CANCEL", 82, C(0xffb8e0));
        if (radioMessageT > 0.0f && radioMessage[0]) drawCenteredText(radioMessage, 100, C(0xffd84a));
        else drawCenteredText("LEAVE BLANK FOR POPULAR STATIONS", 100, C(0x8a7aa8));
        return;
    }
    if (radioView == RADIO_SEARCHING) {
        drawRadioTitle("FIND STATIONS");
        drawCenteredText("SEARCHING...", 60, C(0xffffff));
        drawCenteredText(radioQuery[0] ? radioQuery : "POPULAR STATIONS", 82, C(0x3ef0ff));
        drawCenteredText("ESC: CANCEL", 112, C(0xffb8e0));
        return;
    }
    if (radioView == RADIO_RESULTS) {
        drawRadioTitle("RESULTS");
        char head[48];
        snprintf(head, sizeof head, "ADD TO SLOT %d  A/D CHANGE", radioTargetSlot + 1);
        drawCenteredText(head, 24, C(0xffd84a));
        if (radioResultCount <= 0) {
            drawCenteredText("NO STATIONS FOUND", 72, C(0xffffff));
            drawCenteredText("ESC: BACK", 152, C(0xffb8e0));
            return;
        }
        const int visible = 7, rowH = 15, startY = 38;
        const int maxStart = max(0, radioResultCount - visible);
        const int start = constrain(radioResultSel - 3, 0, maxStart);
        for (int row = 0; row < visible; row++) {
            const int i = start + row;
            if (i >= radioResultCount) break;
            const int y = startY + row * rowH;
            const bool sel = i == radioResultSel;
            if (sel) gfx->fillRoundRect(10, y - 2, 300, 12, 5, C(0xff3ea5));
            gfx->setTextSize(1);
            gfx->setTextColor(sel ? C(0xffffff) : C(0xffb8e0));
            gfx->setCursor(20, y);
            gfx->print(radioSearch.items[i].name);
        }
        drawCenteredText("W/S CHOOSE  A/D SLOT  ENTER ADD", 146, C(0xffb8e0));
        drawCenteredText("ESC: BACK", 158, C(0xffb8e0));
        return;
    }
    drawRadioTitle("SET RADIO");
    const int startY = 30, rowH = 15;
    for (int i = 0; i < 8; i++) {
        char buf[64];
        bool currentSlot = false;
        if (i == 0) snprintf(buf, sizeof buf, "RADIO  %s", radioEnabled() ? "ON" : "OFF");
        else if (i >= 1 && i <= 3) {
            const int slot = i - 1;
            if (radio::stationValid(radio::stations[slot])) {
                snprintf(buf, sizeof buf, "SLOT %d  %s", i, radio::stations[slot].name);
                currentSlot = slot == radio::current;
            } else {
                snprintf(buf, sizeof buf, "SLOT %d  EMPTY", i);
            }
        } else if (i == 4) snprintf(buf, sizeof buf, "SEARCH + ADD TO SLOT %d", radioSlotSel + 1);
        else if (i == 5) snprintf(buf, sizeof buf, "DELETE SLOT %d", radioSlotSel + 1);
        else if (i == 6) snprintf(buf, sizeof buf, "RESET DEFAULTS");
        else snprintf(buf, sizeof buf, "BACK");
        const int y = startY + i * rowH;
        const bool sel = i == radioSel;
        if (sel) gfx->fillRoundRect(10, y - 2, 300, 12, 5, C(0xff3ea5));
        gfx->setTextSize(1);
        gfx->setTextColor(sel ? C(0xffffff) : (currentSlot ? C(0x3ef0ff) : C(0xffb8e0)));
        gfx->setCursor(20, y);
        gfx->print(buf);
    }
    if (radioMessageT > 0.0f && radioMessage[0]) drawCenteredText(radioMessage, 155, C(0xffd84a));
    else drawCenteredText("W/S CHOOSE  A/D SLOT  ENTER  ESC: BACK", 155, C(0xffb8e0));
}

}  // namespace

void game_setup() {
    Serial.begin(115200);
    useMainScreen();
    board::begin();

    prefs.begin("mtesp32", false);
    {
        uint8_t gbuf[goals::SAVE_BYTES];
        goals::readState(gbuf, (int)prefs.getBytes("goals", gbuf, sizeof gbuf));
    }
    {
        uint8_t sbuf[stats::SAVE_BYTES];
        stats::readState(sbuf, (int)prefs.getBytes("stats", sbuf, sizeof sbuf));
    }
    city::place = min<int>(prefs.getUChar("place", PLACE_DEFAULT), city::PLACES - 1);
#if HAS_WORLD
    world::radioOn = prefs.getBool("radioon", true);
#endif
    loadSettings();
#if HAS_WORLD
    {
        uint8_t saveBuf[world::SAVE_BYTES];
        saveAvailable = world::validSave(saveBuf, (int)prefs.getBytes("save", saveBuf, sizeof saveBuf));
    }
#endif
    mtz_audio::set_volume(prefs.getUChar("vol", 70));
    mtz_audio::set_muted(prefs.getBool("mute", false));
#if HAS_WORLD
    world::sirenSoundOn = prefs.getBool("siren", true);
#endif
    loadRadioStations();
    mtz_audio::init();
    intro::init();
    view3d::init();
    beginCity();
    pickRide(keptRide());
    setMode(HAS_WORLD ? Mode::Menu : Mode::Intro);
}

bool game_should_quit() { return quitRequested; }

int game_target_fps() {
    if (mode == Mode::City || mode == Mode::CityPaused || mode == Mode::CityMap) return 30;
#if HAS_WORLD
    if (mode == Mode::Menu && !world::stillStart) return 30;
    if (mode == Mode::View && (ride == FREE_CITY || ride == STREET_MODE)) return 30;
    if (mode == Mode::Settings && menu::lines[menu::setting].value != &city::place) return 30;
#endif
    return 60;
}

void game_loop() {
    static uint32_t last = micros();
    uint32_t now = micros();
    float dt = min(0.05f, (now - last) / 1e6f);
    last = now;
    modeT += dt;

    bool mayTurn = mode == Mode::Intro || mode == Mode::Menu || mode == Mode::HowTo ||
                   mode == Mode::Settings || mode == Mode::View;
    if (board::update(mayTurn)) {
        intro::layout();
        view3d::layout();
    }
    int clicks = board::takeClicks();
    int turn = mtz_input::take_turn();
    int move = mtz_input::take_move();
    int holdTurn = mtz_input::held_turn();
    int holdMove = mtz_input::held_move();
    bool boost = mtz_input::take_boost();
    bool mapKey = mtz_input::take_map();
    bool use = mtz_input::take_use();
    bool shove = mtz_input::take_shove();
    bool radioKey = mtz_input::take_radio();
    int volKey = mtz_input::take_volume();
    bool muteKey = mtz_input::take_mute();
    bool stationKey = mtz_input::take_station();
    bool sirenKey = mtz_input::take_siren();
    bool sirenAudioKey = mtz_input::take_siren_audio();
    bool serviceKey = mtz_input::take_service();
    bool press = board::takePress();
    bool back = mtz_input::take_back();
    uint32_t ms = millis();

#if HAS_WORLD
    if (radioKey) {
#if HAS_WORLD
        world::radioOn = world::radioOn ? 0 : 1;
        applySettings();
        mtz_stream::stop();
        streamRetry = 0;
        streamLostNotified = false;
        mtz_audio::play(mtz_audio::Sfx::SELECT);
        world::say(world::radioOn ? "RADIO ON" : "RADIO OFF", 1.4f);
#endif
    }
#else
    (void)radioKey;
#endif
    if (stationKey) {
        const int next = radio::nextActive(radio::current, 1);
        if (next >= 0) {
            radio::current = next;
            prefs.putUChar("station", (uint8_t)radio::current);
            mtz_stream::stop();
            streamRetry = 0;
            streamLostNotified = false;
            showStationToast();
        } else {
            showToast("NO STATIONS");
        }
        mtz_audio::play(mtz_audio::Sfx::SELECT);
    }
    if (sirenKey) {
#if HAS_WORLD
        if (!world::onFoot && world::mePaint == world::COPCAR) {
            world::copSiren = !world::copSiren;
            showToast(world::copSiren ? "SIREN ON" : "SIREN OFF");
            mtz_audio::play(mtz_audio::Sfx::SELECT);
        }
#endif
    }
    if (sirenAudioKey) {
#if HAS_WORLD
        world::sirenSoundOn = !world::sirenSoundOn;
        prefs.putBool("siren", world::sirenSoundOn);
        showToast(world::sirenSoundOn ? "SIREN AUDIO ON" : "SIREN AUDIO OFF");
        mtz_audio::play(mtz_audio::Sfx::SELECT);
#endif
    }
    if (muteKey) {
        mtz_audio::set_muted(!mtz_audio::muted());
        mtz_stream::set_muted(mtz_audio::muted());
        prefs.putBool("mute", mtz_audio::muted());
        showVolumeToast();
        mtz_audio::play(mtz_audio::Sfx::SELECT);
    }
    if (volKey != 0) {
        if (mtz_audio::muted()) {
            mtz_audio::set_muted(false);
            prefs.putBool("mute", false);
        }
        const int steps = volKey > 0 ? volKey : -volKey;
        mtz_audio::set_volume(mtz_audio::volume() + (volKey > 0 ? 10 : -10) * steps);
        mtz_stream::set_muted(mtz_audio::muted());
        mtz_stream::set_volume(mtz_audio::volume());
        prefs.putUChar("vol", mtz_audio::volume());
        showVolumeToast();
        mtz_audio::play(mtz_audio::Sfx::SELECT);
    }

    if (back) {
        switch (mode) {
            case Mode::Intro:
            case Mode::Menu:
#if HAS_WORLD
                saveStats();
#endif
                quitRequested = true;
                return;
            case Mode::HowTo:
                setMode(Mode::Menu);
                return;
            case Mode::Goals:
                if (goalsPage == 2 && snipePage) {
                    snipePage = false;
                    return;
                }
                setMode(Mode::Menu);
                return;
            case Mode::Settings:
                setMode(settingsFrom);
                return;
            case Mode::Radio:
                radioBack();
                return;
            case Mode::View:
                setMode(Mode::Menu);
                return;
            case Mode::Loading:
                setMode(Mode::View);
                return;
            case Mode::Play:
                if (paused) {
                    paused = false;
                    return;
                }
                press = true;
                break;
            case Mode::Siren:
                break;
            case Mode::Caught:
            case Mode::Wanted:
                menu::reset();
                setMode(Mode::Menu);
                return;
            case Mode::City:
                press = true;
                break;
            case Mode::CityPaused:
                setMode(Mode::City);
                return;
            case Mode::CityMap:
                setMode(mapFromCity ? Mode::City : Mode::CityPaused);
                return;
            case Mode::Venue:
                setMode(Mode::City);
                return;
        }
    }

    switch (mode) {
        case Mode::Intro:
            fullFrame();
            intro::render(dt);
            if (press) {
                menu::reset();
                setMode(Mode::Menu);
            }
            break;
        case Mode::Menu: {
            drawStart(dt);
            const bool canContinue = HAS_WORLD && saveAvailable;
            menu::render(board::batteryPercent(), true, canContinue);
            switch (menu::update(clicks, press, canContinue)) {
                case menu::RESUME: continueGame(); break;
                case menu::START: setMode(Mode::View); break;
                case menu::SHOW_HOW_TO: setMode(Mode::HowTo); break;
                case menu::SHOW_GOALS: setMode(Mode::Goals); break;
                case menu::SHOW_SETTINGS: openSettings(Mode::Menu); break;
                default: break;
            }
            break;
        }
        case Mode::HowTo:
            fullFrame();
            if (HAS_WORLD && clicks) howPage = wrapIndex(howPage + clicks, 3);
            menu::renderHowTo(howPage);
            if (press) setMode(Mode::Menu);
            break;
        case Mode::Goals:
            if (turn) {
                goalsPage = wrapIndex(goalsPage + turn, 3);
                snipePage = false;
            }
            if (goalsPage == 2) {
                if (snipePage) {
                    drawSnipeCollection();
                    if (press) snipePage = false;
                } else {
                    drawStats();
                    if (press) {
                        snipePage = true;
                        mtz_audio::play(mtz_audio::Sfx::SELECT);
                    }
                }
            } else {
                drawGoals(goalsPage);
                if (press) setMode(Mode::Menu);
            }
            break;
        case Mode::Settings: {
            menu::Change change = menu::updateSettings(clicks, press);
            if (change == menu::OPEN_RADIO) {
                openRadio();
                break;
            }
            if (change == menu::DONE) {
                setMode(settingsFrom);
                break;
            }
            if (change == menu::CHANGED) {
                applySettings();
                prefs.putUChar("place", city::place);
                view3d::layout();
            }
            drawSettings(dt, ms);
            break;
        }
        case Mode::Radio:
            radioUpdate(dt, turn, move, press);
            if (mode == Mode::Radio) drawRadio();
            break;
        case Mode::View:
            if (SCREEN_TURNS) pickRide(screen::lying ? ROAD_3D : ROAD_2D);
            else if (clicks) pickRide(FIRST_RIDE + wrapIndex(ride - FIRST_RIDE + clicks, kRideCount - FIRST_RIDE));
            drawRide(dt, ms);
            menu::renderView(rideName(), rideHint(), modeT);
            if (press) {
                keepRide();
                setMode(Mode::Loading);
            }
            break;
        case Mode::Loading:
            fullFrame();
            loading::render(modeT);
            if (press || modeT > LOADING_SECONDS) startRide();
            break;
        case Mode::Play:
            if (paused) {
                menu::choice = wrapIndex(menu::choice + clicks, ROAD_CHOICES);
                if (press && menu::choice == ROAD_EXIT) {
                    menu::reset();
                    setMode(Mode::Menu);
                    break;
                }
                if (press && menu::choice == ROAD_RESTART) setMode(Mode::Play);
                else if (press) paused = false;
                if (paused) {
                    drawGame(ms, true);
                    menu::renderPause(ROAD_PAUSE, ROAD_CHOICES);
                    break;
                }
                clicks = 0;
            } else if (press) {
                paused = true;
                menu::choice = ROAD_RESUME;
                drawGame(ms, true);
                menu::renderPause(ROAD_PAUSE, ROAD_CHOICES);
                break;
            }
            if (int lane = board::wantedLane(); lane >= 0) clicks = lane - game::lane;
            switch (game::update(dt, clicks)) {
                case game::CAUGHT: afterSiren = Mode::Caught; setMode(Mode::Siren); break;
                case game::WANTED: afterSiren = Mode::Wanted; setMode(Mode::Siren); break;
                default: break;
            }
            drawGame(ms, true);
            break;
        case Mode::Siren:
            drawGame(ms, true);
            game::drawSirenRing(ms);
            if (modeT > (afterSiren == Mode::Caught ? CAUGHT_SECONDS : SIREN_SECONDS)) setMode(afterSiren);
            break;
        case Mode::Caught:
        case Mode::Wanted:
            game::endChoice = wrapIndex(game::endChoice + clicks, 2);
            if (mode == Mode::Caught) game::renderCaught(modeT);
            else game::renderWanted(modeT);
            if (press && modeT > 0.6f) {
                if (game::endChoice == 0) setMode(Mode::Play);
                else {
                    menu::reset();
                    setMode(Mode::Menu);
                }
            }
            break;
        case Mode::City: {
#if HAS_WORLD
            const bool busy = world::outFor > 0 || world::grabTarget >= 0;
#else
            const bool busy = false;
#endif
            if (mapKey && !busy) {
                openCityMap();
                mapFromCity = true;
                setMode(Mode::CityMap);
                break;
            }
            if (press) {
                saveGame();
                menu::choice = CITY_RESUME;
                setMode(Mode::CityPaused);
                clicks = 0;
            }
#if HAS_WORLD
            if (serviceKey && world::servicePadActive()) {
                world::servicePadNext();
                mtz_audio::play(mtz_audio::Sfx::SELECT);
            }
#endif
            if (use && !busy) {
#if HAS_WORLD
                if (world::servicePadUse()) {
                    // handled by the inline service pad prompt
                } else {
                    const int venue = world::venueAtDoorKind();
                    if (venue >= 0) {
                        venues::open(venue);
                        mtz_audio::play(mtz_audio::Sfx::SELECT);
                        setMode(Mode::Venue);
                        break;
                    }
                    useCityAction();
                }
#else
                useCityAction();
#endif
            }
            if (shove && !busy) useShoveAction();
            updateCity(dt, clicks, turn, move, holdTurn, holdMove, boost);
            {
                const float dx = world::onFoot ? world::foot.x : world::me.x;
                const float dy = world::onFoot ? world::foot.y : world::me.y;
                const int district = world::districtAt(dx, dy);
                if (district != lastDistrict) {
                    lastDistrict = district;
                    if (const char *name = world::districtName(district)) showToast(name);
                }
            }
            drawCity(true);
            drawCityPrompt();
            drawHealth();
            drawHeroHealth();
            drawJobHud();
            drawSpeech();
            drawOut();
            drawBoostMeter();
            autoSaveT += dt;
            if (autoSaveT >= 15.0f) {
                autoSaveT = 0;
                saveGame();
            }
            break;
        }
        case Mode::CityPaused:
            menu::choice = wrapIndex(menu::choice + clicks, CITY_CHOICES);
            drawCity(true, true);
            menu::renderPause(CITY_PAUSE, CITY_CHOICES);
            if (!press) break;
            switch (menu::choice) {
                case CITY_RESUME: setMode(Mode::City); break;
                case CITY_MAP: openCityMap(); mapFromCity = false; setMode(Mode::CityMap); break;
                case CITY_SETTINGS: openSettings(Mode::CityPaused); break;
                case CITY_EXIT:
                    saveGame();
                    leaveCity();
                    menu::reset();
                    setMode(Mode::Menu);
                    break;
            }
            break;
        case Mode::CityMap:
            drawCityMap(dt, clicks);
            if (press || mapKey) setMode(mapFromCity ? Mode::City : Mode::CityPaused);
            break;
        case Mode::Venue:
#if HAS_WORLD
            if (venues::update(dt, turn, holdTurn, move, holdMove, press)) {
                setMode(Mode::City);
                break;
            }
            fullFrame();
            venues::render();
#else
            setMode(Mode::City);
#endif
            break;
    }
    bool inCar = true;
#if HAS_WORLD
    if (mode == Mode::City) inCar = !world::onFoot;
    const bool stationOn = world::radioOn != 0;
#else
    const bool stationOn = true;
#endif
    const bool radioNow = !paused && inCar &&
                          (mode == Mode::City || mode == Mode::Play || mode == Mode::Siren ||
                           mode == Mode::Caught || mode == Mode::Wanted);
    const bool hasStation = radio::stationValid(radio::stations[radio::current]);
    const bool prevStreamPlaying = mtz_stream::playing();
    mtz_stream::poll();
    if (prevStreamPlaying && !mtz_stream::playing()) {
        streamRetry = 5.0f;
        if (!streamLostNotified) {
            showToast("STREAM OFFLINE");
            streamLostNotified = true;
        }
    }
    if (!radioNow || !stationOn || !hasStation) {
        if (mtz_stream::playing()) mtz_stream::stop();
        streamRetry = 0;
        streamLostNotified = false;
    } else if (!mtz_stream::playing()) {
        if (streamRetry > 0) {
            streamRetry -= dt;
        } else if (mtz_stream::play(radio::stations[radio::current].url, mtz_audio::volume())) {
            mtz_stream::set_muted(mtz_audio::muted());
            streamLostNotified = false;
        } else {
            streamRetry = 5.0f;
            if (!streamLostNotified) {
                showToast("STREAM OFFLINE");
                streamLostNotified = true;
            }
        }
    }
    mtz_audio::set_radio_active(radioNow && stationOn && !mtz_stream::playing());
#if HAS_WORLD
    // Wanted stars chirp on gain/loss; only a stolen police car loops its siren.
    mtz_audio::set_siren_active(mode == Mode::City && world::sirenSoundOn &&
                                !world::onFoot && world::copSiren);
#else
    mtz_audio::set_siren_active(false);
#endif
#if HAS_WORLD
    if (mode == Mode::City || (mode == Mode::Play && !paused)) stats::tick(dt);
    if (statsSaveT > 0) statsSaveT -= dt;
    if (stats::dirty && statsSaveT <= 0) {
        saveStats();
        statsSaveT = 10.0f;
    }
#endif
    if (goals::dirty) {
        uint8_t gbuf[goals::SAVE_BYTES];
        const int n = goals::writeState(gbuf, sizeof gbuf);
        if (n > 0) prefs.putBytes("goals", gbuf, n);
        goals::dirty = false;
    }
    if (const char *goalDone = goals::takeAnnouncement()) {
        char buf[48];
        snprintf(buf, sizeof buf, "GOAL: %s", goalDone);
        showToast(buf);
        mtz_audio::play(mtz_audio::Sfx::TALK);
    }
    if (volumeToastT > 0) {
        volumeToastT -= dt;
        drawVolumeToast();
    }
    if (SHOW_FPS) drawFps();
    board::show();
}
