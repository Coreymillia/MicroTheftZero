#include "mtz_system.h"

#include "Arduino.h"

#if !USE_DESKTOP
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <string>
#endif

namespace mtz_system {

int battery_percent() {
#if USE_DESKTOP
    return -1;
#else
    static uint32_t last_check = 0;
    static int last_value = -1;
    const uint32_t now = millis();
    if (last_check != 0 && now - last_check < 2000) return last_value;
    last_check = now;
    last_value = -1;

    std::error_code error;
    const std::filesystem::path root("/sys/class/power_supply");
    if (!std::filesystem::exists(root, error)) return last_value;
    for (const auto& entry : std::filesystem::directory_iterator(root, error)) {
        if (error) break;
        std::ifstream type(entry.path() / "type");
        std::string kind;
        std::getline(type, kind);
        if (kind != "Battery") continue;
        std::ifstream capacity(entry.path() / "capacity");
        int value = -1;
        if (capacity >> value) {
            last_value = std::clamp(value, 0, 100);
            break;
        }
    }
    return last_value;
#endif
}

}  // namespace mtz_system
