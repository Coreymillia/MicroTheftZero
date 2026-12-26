#include "Arduino.h"
#include "Preferences.h"

#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <random>
#include <sstream>
#include <string>
#include <thread>
#include <vector>

namespace {

const auto kStart = std::chrono::steady_clock::now();

uint32_t random32() {
    static std::mt19937 rng[] = {
        std::mt19937(std::random_device{}()),
    };
    return rng[0]();
}

std::string preferences_path() {
    std::filesystem::path root;
    if (const char* xdg = std::getenv("XDG_CONFIG_HOME")) {
        if (xdg[0] != '\0') {
            root = xdg;
        }
    }
    if (root.empty()) {
        if (const char* home = std::getenv("HOME")) {
            if (home[0] != '\0') {
                root = std::filesystem::path(home) / ".config";
            }
        }
    }
    if (root.empty()) {
        root = std::filesystem::current_path();
    }
    return (root / "microtheft" / "prefs.txt").string();
}

std::string hex_encode(const std::vector<uint8_t>& bytes) {
    static const char digits[] = "0123456789abcdef";
    std::string out;
    out.reserve(bytes.size() * 2);
    for (uint8_t b : bytes) {
        out.push_back(digits[b >> 4]);
        out.push_back(digits[b & 0x0F]);
    }
    return out;
}

std::vector<uint8_t> hex_decode(const std::string& text) {
    std::vector<uint8_t> out;
    auto nibble = [](char c) -> int {
        if (c >= '0' && c <= '9') return c - '0';
        if (c >= 'a' && c <= 'f') return c - 'a' + 10;
        if (c >= 'A' && c <= 'F') return c - 'A' + 10;
        return -1;
    };
    for (size_t i = 0; i + 1 < text.size(); i += 2) {
        int hi = nibble(text[i]);
        int lo = nibble(text[i + 1]);
        if (hi < 0 || lo < 0) break;
        out.push_back(static_cast<uint8_t>((hi << 4) | lo));
    }
    return out;
}

}  // namespace

uint32_t millis() {
    const auto elapsed = std::chrono::steady_clock::now() - kStart;
    return static_cast<uint32_t>(
        std::chrono::duration_cast<std::chrono::milliseconds>(elapsed).count());
}

uint32_t micros() {
    const auto elapsed = std::chrono::steady_clock::now() - kStart;
    return static_cast<uint32_t>(
        std::chrono::duration_cast<std::chrono::microseconds>(elapsed).count());
}

void delay(uint32_t ms) {
    std::this_thread::sleep_for(std::chrono::milliseconds(ms));
}

uint32_t esp_random() { return random32(); }

bool Preferences::begin(const char*, bool) {
    path_ = preferences_path();
    values_.clear();
    loaded_ = false;
    load();
    return true;
}

void Preferences::end() {
    values_.clear();
    loaded_ = false;
}

void Preferences::load() {
    if (loaded_) return;
    loaded_ = true;
    std::ifstream in(path_);
    if (!in) return;
    std::string line;
    while (std::getline(in, line)) {
        const auto eq = line.find('=');
        if (eq == std::string::npos) continue;
        values_[line.substr(0, eq)] = hex_decode(line.substr(eq + 1));
    }
}

bool Preferences::save() const {
    std::error_code error;
    const auto path = std::filesystem::path(path_);
    if (path.has_parent_path()) {
        std::filesystem::create_directories(path.parent_path(), error);
    }
    std::ofstream out(path_, std::ios::trunc);
    if (!out) return false;
    for (const auto& [key, value] : values_) {
        out << key << '=' << hex_encode(value) << '\n';
    }
    return static_cast<bool>(out);
}

bool Preferences::isKey(const char* key) const {
    if (!key) return false;
    return values_.find(key) != values_.end();
}

uint8_t Preferences::getUChar(const char* key, uint8_t default_value) const {
    if (!key) return default_value;
    const auto it = values_.find(key);
    if (it == values_.end() || it->second.empty()) return default_value;
    return it->second[0];
}

bool Preferences::getBool(const char* key, bool default_value) const {
    if (!key) return default_value;
    const auto it = values_.find(key);
    if (it == values_.end() || it->second.empty()) return default_value;
    return it->second[0] != 0;
}

size_t Preferences::getBytes(const char* key, void* buf, size_t max_len) const {
    if (!key || !buf) return 0;
    const auto it = values_.find(key);
    if (it == values_.end()) return 0;
    const size_t n = std::min(max_len, it->second.size());
    std::memcpy(buf, it->second.data(), n);
    return n;
}

size_t Preferences::putUChar(const char* key, uint8_t value) {
    if (!key) return 0;
    values_[key] = {value};
    return save() ? 1 : 0;
}

size_t Preferences::putBool(const char* key, bool value) {
    return putUChar(key, value ? 1 : 0);
}

size_t Preferences::putBytes(const char* key, const void* value, size_t len) {
    if (!key) return 0;
    const auto* bytes = static_cast<const uint8_t*>(value);
    values_[key] = std::vector<uint8_t>(bytes, bytes + len);
    return save() ? len : 0;
}
