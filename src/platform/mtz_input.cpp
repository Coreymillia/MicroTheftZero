#include "mtz_input.h"

#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

#if !USE_DESKTOP
#include <cerrno>
#include <dirent.h>
#include <fcntl.h>
#include <linux/input.h>
#include <sys/ioctl.h>
#include <unistd.h>
#endif

namespace mtz_input {
namespace {

std::atomic<int> pending_clicks{0};
std::atomic<int> pending_turn{0};
std::atomic<int> pending_move{0};
std::atomic<int> held_left{0};
std::atomic<int> held_right{0};
std::atomic<int> held_up{0};
std::atomic<int> held_down{0};
std::atomic<bool> pending_press{false};
std::atomic<bool> pending_back{false};
std::atomic<bool> pending_use{false};
std::atomic<bool> pending_boost{false};
std::atomic<bool> pending_map{false};
std::atomic<bool> pending_shove{false};
std::atomic<bool> pending_radio{false};
std::atomic<int> pending_volume{0};
std::atomic<bool> pending_mute{false};
std::atomic<bool> pending_station{false};
std::atomic<bool> pending_siren{false};
std::atomic<bool> pending_siren_audio{false};
std::atomic<bool> pending_service{false};
bool textActive = false;
bool textSubmitFlag = false;
bool textCancelFlag = false;
char textBuf[61] = {};
int textLen = 0;

char textCharForCode(uint16_t code) {
#if !USE_DESKTOP
    switch (code) {
        case KEY_A: return 'A';
        case KEY_B: return 'B';
        case KEY_C: return 'C';
        case KEY_D: return 'D';
        case KEY_E: return 'E';
        case KEY_F: return 'F';
        case KEY_G: return 'G';
        case KEY_H: return 'H';
        case KEY_I: return 'I';
        case KEY_J: return 'J';
        case KEY_K: return 'K';
        case KEY_L: return 'L';
        case KEY_M: return 'M';
        case KEY_N: return 'N';
        case KEY_O: return 'O';
        case KEY_P: return 'P';
        case KEY_Q: return 'Q';
        case KEY_R: return 'R';
        case KEY_S: return 'S';
        case KEY_T: return 'T';
        case KEY_U: return 'U';
        case KEY_V: return 'V';
        case KEY_W: return 'W';
        case KEY_X: return 'X';
        case KEY_Y: return 'Y';
        case KEY_Z: return 'Z';
        case KEY_0: return '0';
        case KEY_1: return '1';
        case KEY_2: return '2';
        case KEY_3: return '3';
        case KEY_4: return '4';
        case KEY_5: return '5';
        case KEY_6: return '6';
        case KEY_7: return '7';
        case KEY_8: return '8';
        case KEY_9: return '9';
        case KEY_SPACE: return ' ';
        case KEY_MINUS: return '-';
        case KEY_EQUAL: return '=';
        case KEY_APOSTROPHE: return '\'';
        case KEY_DOT: return '.';
        case KEY_COMMA: return ',';
        case KEY_SLASH: return '/';
        case KEY_KPPLUS: return '+';
        default: return 0;
    }
#else
    (void)code;
    return 0;
#endif
}

void release_held(std::atomic<int>& count) {
    int now = count.load();
    while (now > 0 && !count.compare_exchange_weak(now, now - 1)) {}
}

#if !USE_DESKTOP
int input_fd = -1;
std::string input_path;

bool test_input_device(const char* path) {
    if (!path || !path[0]) return false;
    const int fd = ::open(path, O_RDONLY | O_NONBLOCK);
    if (fd < 0) return false;
    unsigned long evbits[((EV_MAX + 8 * sizeof(long) - 1) / (8 * sizeof(long)))] = {0};
    if (::ioctl(fd, EVIOCGBIT(0, sizeof(evbits)), evbits) < 0) {
        ::close(fd);
        return false;
    }
    const bool has_key = (evbits[EV_KEY / (8 * sizeof(long))] &
                          (1UL << (EV_KEY % (8 * sizeof(long))))) != 0;
    ::close(fd);
    return has_key;
}

std::string discover_input_device() {
    if (const char* env = std::getenv("INPUT_DEV")) {
        if (test_input_device(env)) return env;
    }
    const char* stable = "/dev/input/by-path/platform-3f804000.i2c-event";
    if (::access(stable, R_OK) == 0 && test_input_device(stable)) {
        return stable;
    }
    DIR* dir = ::opendir("/dev/input");
    if (!dir) return {};
    std::string selected;
    while (dirent* entry = ::readdir(dir)) {
        if (std::strncmp(entry->d_name, "event", 5) != 0) continue;
        const std::string path = std::string("/dev/input/") + entry->d_name;
        if (test_input_device(path.c_str())) {
            selected = path;
            break;
        }
    }
    ::closedir(dir);
    return selected;
}

void ensure_input_device() {
    if (input_fd >= 0) return;
    if (input_path.empty()) {
        input_path = discover_input_device();
        if (input_path.empty()) return;
        std::fprintf(stderr, "Micro Theft: using evdev keypad %s\n", input_path.c_str());
    }
    input_fd = ::open(input_path.c_str(), O_RDONLY | O_NONBLOCK);
    if (input_fd < 0) {
        std::fprintf(stderr, "Micro Theft: failed to open %s: %s\n",
                     input_path.c_str(), std::strerror(errno));
        input_path.clear();
    }
}

int action_for_code(uint16_t code) {
    switch (code) {
        case KEY_LEFT:
        case KEY_A:
        case KEY_Z:
            return static_cast<int>(Action::Left);
        case KEY_RIGHT:
        case KEY_D:
        case KEY_C:
            return static_cast<int>(Action::Right);
        case KEY_UP:
        case KEY_W:
        case KEY_F:
            return static_cast<int>(Action::Up);
        case KEY_DOWN:
        case KEY_S:
        case KEY_X:
            return static_cast<int>(Action::Down);
        case KEY_LEFTSHIFT:
        case KEY_RIGHTSHIFT:
            return static_cast<int>(Action::Boost);
        case KEY_M:
            return static_cast<int>(Action::Map);
        case KEY_LEFTCTRL:
        case KEY_RIGHTCTRL:
            return static_cast<int>(Action::Shove);
        case KEY_R:
            return static_cast<int>(Action::Radio);
        case KEY_MUTE:
            return static_cast<int>(Action::Mute);
        case KEY_VOLUMEDOWN:
            return static_cast<int>(Action::VolumeDown);
        case KEY_VOLUMEUP:
            return static_cast<int>(Action::VolumeUp);
        case KEY_T:
            return static_cast<int>(Action::Station);
        case KEY_G:
            return static_cast<int>(Action::Siren);
        case KEY_P:
            return static_cast<int>(Action::SirenAudio);
        case KEY_H:
            return static_cast<int>(Action::Service);
        case KEY_E:
            return static_cast<int>(Action::Use);
        case KEY_ENTER:
        case KEY_KPENTER:
        case KEY_SPACE:
            return static_cast<int>(Action::Press);
        case KEY_ESC:
        case KEY_BACKSPACE:
            return static_cast<int>(Action::Back);
        default:
            return -1;
    }
}

void dispatch_key(uint16_t code, bool repeat) {
    const int action = action_for_code(code);
    if (action < 0) return;
    const Action a = static_cast<Action>(action);
    if (repeat && (a == Action::Press || a == Action::Back || a == Action::Use || a == Action::Boost || a == Action::Map || a == Action::Shove || a == Action::Radio || a == Action::Mute || a == Action::Station || a == Action::Siren || a == Action::SirenAudio || a == Action::Service)) return;
    post(a, repeat);
}

void release_key(uint16_t code) {
    const int action = action_for_code(code);
    if (action >= 0) release(static_cast<Action>(action));
}
#endif

}  // namespace

void init() {
#if !USE_DESKTOP
    ensure_input_device();
#endif
}

void shutdown() {
    release_all();
#if !USE_DESKTOP
    if (input_fd >= 0) {
        ::close(input_fd);
        input_fd = -1;
    }
    input_path.clear();
#endif
}

void post(Action action, bool repeat) {
    if (repeat && (action == Action::Press || action == Action::Back || action == Action::Use || action == Action::Boost || action == Action::Map || action == Action::Shove || action == Action::Radio || action == Action::Mute || action == Action::Station || action == Action::Siren || action == Action::SirenAudio || action == Action::Service)) return;
    switch (action) {
        case Action::Left:
            pending_clicks.fetch_add(-1);
            pending_turn.fetch_add(-1);
            if (!repeat) held_left.fetch_add(1);
            break;
        case Action::Right:
            pending_clicks.fetch_add(1);
            pending_turn.fetch_add(1);
            if (!repeat) held_right.fetch_add(1);
            break;
        case Action::Up:
            pending_clicks.fetch_add(-1);
            pending_move.fetch_add(1);
            if (!repeat) held_up.fetch_add(1);
            break;
        case Action::Down:
            pending_clicks.fetch_add(1);
            pending_move.fetch_add(-1);
            if (!repeat) held_down.fetch_add(1);
            break;
        case Action::Press:
            pending_press.store(true);
            break;
        case Action::Back:
            pending_back.store(true);
            break;
        case Action::Use:
            pending_use.store(true);
            break;
        case Action::Boost:
            pending_boost.store(true);
            break;
        case Action::Map:
            pending_map.store(true);
            break;
        case Action::Shove:
            pending_shove.store(true);
            break;
        case Action::Radio:
            pending_radio.store(true);
            break;
        case Action::Mute:
            pending_mute.store(true);
            break;
        case Action::VolumeDown:
            pending_volume.fetch_sub(1);
            break;
        case Action::VolumeUp:
            pending_volume.fetch_add(1);
            break;
        case Action::Station:
            pending_station.store(true);
            break;
        case Action::Siren:
            pending_siren.store(true);
            break;
        case Action::SirenAudio:
            pending_siren_audio.store(true);
            break;
        case Action::Service:
            pending_service.store(true);
            break;
    }
}

void release(Action action) {
    switch (action) {
        case Action::Left:
            release_held(held_left);
            break;
        case Action::Right:
            release_held(held_right);
            break;
        case Action::Up:
            release_held(held_up);
            break;
        case Action::Down:
            release_held(held_down);
            break;
        default:
            break;
    }
}

void release_all() {
    held_left.store(0);
    held_right.store(0);
    held_up.store(0);
    held_down.store(0);
}

void poll() {
#if !USE_DESKTOP
    ensure_input_device();
    if (input_fd < 0) return;
    input_event ev;
    while (true) {
        const ssize_t n = ::read(input_fd, &ev, sizeof(ev));
        if (n == static_cast<ssize_t>(sizeof(ev))) {
            if (ev.type == EV_KEY) {
                if (textActive) {
                    if (ev.code == KEY_LEFTSHIFT || ev.code == KEY_RIGHTSHIFT) continue;
                    if (ev.value == 1) {
                        if (ev.code == KEY_BACKSPACE) textInputBackspace();
                        else if (ev.code == KEY_ESC) textInputCancel();
                        else if (ev.code == KEY_ENTER || ev.code == KEY_KPENTER) textInputSubmit();
                        else {
                            const char c = textCharForCode(ev.code);
                            if (c) textInputAppend(c);
                        }
                    }
                    continue;
                }
                if (ev.value == 0) release_key(ev.code);
                else if (ev.value == 1 || ev.value == 2) dispatch_key(ev.code, ev.value == 2);
            }
            continue;
        }
        if (n < 0 && (errno == EAGAIN || errno == EWOULDBLOCK)) return;
        if (n < 0 && errno == EINTR) continue;
        if (n != 0) {
            std::fprintf(stderr, "Micro Theft: evdev keypad disconnected\n");
        }
        ::close(input_fd);
        input_fd = -1;
        input_path.clear();
        release_all();
        return;
    }
#endif
}

int take_clicks() { return pending_clicks.exchange(0); }
int take_turn() { return pending_turn.exchange(0); }
int take_move() { return pending_move.exchange(0); }
int held_turn() {
    const int left = held_left.load(), right = held_right.load();
    return left > 0 && right == 0 ? -1 : right > 0 && left == 0 ? 1 : 0;
}
int held_move() {
    const int up = held_up.load(), down = held_down.load();
    return up > 0 && down == 0 ? 1 : down > 0 && up == 0 ? -1 : 0;
}
bool take_press() { return pending_press.exchange(false); }
bool take_back() { return pending_back.exchange(false); }
bool take_use() { return pending_use.exchange(false); }
bool take_boost() { return pending_boost.exchange(false); }
bool take_map() { return pending_map.exchange(false); }
bool take_shove() { return pending_shove.exchange(false); }
bool take_radio() { return pending_radio.exchange(false); }
int take_volume() { return pending_volume.exchange(0); }
bool take_mute() { return pending_mute.exchange(false); }
bool take_station() { return pending_station.exchange(false); }
bool take_siren() { return pending_siren.exchange(false); }
bool take_siren_audio() { return pending_siren_audio.exchange(false); }
bool take_service() { return pending_service.exchange(false); }

void beginTextInput(const char *initial) {
    textLen = 0;
    textBuf[0] = 0;
    textSubmitFlag = false;
    textCancelFlag = false;
    if (initial) {
        for (int i = 0; initial[i] && textLen < 60; i++) textInputAppend(initial[i]);
    }
    textActive = true;
}
void endTextInput() { textActive = false; }
bool textInputActive() { return textActive; }
const char *textInput() { return textBuf; }
void textInputAppend(char c) {
    if (!textActive || textLen >= 60) return;
    char up = c;
    if (up >= 'a' && up <= 'z') up = static_cast<char>(up - 'a' + 'A');
    if (up == '&') up = '+';
    const bool ok = (up >= 'A' && up <= 'Z') || (up >= '0' && up <= '9') ||
                    up == ' ' || up == '-' || up == '\'' || up == '.' || up == '+' ||
                    up == '=' || up == ',' || up == '/';
    if (!ok) return;
    textBuf[textLen++] = up;
    textBuf[textLen] = 0;
}
void textInputBackspace() {
    if (!textActive || textLen <= 0) return;
    textBuf[--textLen] = 0;
}
void textInputSubmit() { if (textActive) textSubmitFlag = true; }
void textInputCancel() { if (textActive) textCancelFlag = true; }
bool takeTextSubmit() {
    const bool r = textSubmitFlag;
    textSubmitFlag = false;
    return r;
}
bool takeTextCancel() {
    const bool r = textCancelFlag;
    textCancelFlag = false;
    return r;
}

}  // namespace mtz_input
