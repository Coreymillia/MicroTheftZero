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
std::atomic<bool> pending_press{false};
std::atomic<bool> pending_back{false};
std::atomic<bool> pending_use{false};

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

void dispatch_key(uint16_t code, bool repeat) {
    switch (code) {
        case KEY_LEFT:
        case KEY_A:
        case KEY_Z:
            post(Action::Left, repeat);
            break;
        case KEY_RIGHT:
        case KEY_D:
        case KEY_C:
            post(Action::Right, repeat);
            break;
        case KEY_UP:
        case KEY_W:
        case KEY_F:
            post(Action::Up, repeat);
            break;
        case KEY_DOWN:
        case KEY_S:
        case KEY_X:
            post(Action::Down, repeat);
            break;
        case KEY_E:
            if (!repeat) post(Action::Use);
            break;
        case KEY_ENTER:
        case KEY_KPENTER:
        case KEY_SPACE:
            if (!repeat) post(Action::Press);
            break;
        case KEY_ESC:
        case KEY_BACKSPACE:
            if (!repeat) post(Action::Back);
            break;
        default:
            break;
    }
}
#endif

}  // namespace

void init() {
#if !USE_DESKTOP
    ensure_input_device();
#endif
}

void shutdown() {
#if !USE_DESKTOP
    if (input_fd >= 0) {
        ::close(input_fd);
        input_fd = -1;
    }
    input_path.clear();
#endif
}

void post(Action action, bool repeat) {
    if (repeat && (action == Action::Press || action == Action::Back || action == Action::Use)) return;
    switch (action) {
        case Action::Left:
            pending_clicks.fetch_add(-1);
            pending_turn.fetch_add(-1);
            break;
        case Action::Right:
            pending_clicks.fetch_add(1);
            pending_turn.fetch_add(1);
            break;
        case Action::Up:
            pending_clicks.fetch_add(-1);
            pending_move.fetch_add(1);
            break;
        case Action::Down:
            pending_clicks.fetch_add(1);
            pending_move.fetch_add(-1);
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
    }
}

void poll() {
#if !USE_DESKTOP
    ensure_input_device();
    if (input_fd < 0) return;
    input_event ev;
    while (true) {
        const ssize_t n = ::read(input_fd, &ev, sizeof(ev));
        if (n == static_cast<ssize_t>(sizeof(ev))) {
            if (ev.type == EV_KEY && (ev.value == 1 || ev.value == 2)) {
                dispatch_key(ev.code, ev.value == 2);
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
        return;
    }
#endif
}

int take_clicks() { return pending_clicks.exchange(0); }
int take_turn() { return pending_turn.exchange(0); }
int take_move() { return pending_move.exchange(0); }
bool take_press() { return pending_press.exchange(false); }
bool take_back() { return pending_back.exchange(false); }
bool take_use() { return pending_use.exchange(false); }

}  // namespace mtz_input
