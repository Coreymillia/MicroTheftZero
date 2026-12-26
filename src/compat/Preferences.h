#pragma once
// Small file-backed replacement for the Arduino Preferences NVS store.
#include <cstddef>
#include <cstdint>
#include <map>
#include <string>
#include <vector>

class Preferences {
public:
    bool begin(const char* name, bool read_only = false);
    void end();

    bool isKey(const char* key) const;
    uint8_t getUChar(const char* key, uint8_t default_value = 0) const;
    bool getBool(const char* key, bool default_value = false) const;
    size_t getBytes(const char* key, void* buf, size_t max_len) const;

    size_t putUChar(const char* key, uint8_t value);
    size_t putBool(const char* key, bool value);
    size_t putBytes(const char* key, const void* value, size_t len);

private:
    std::string path_;
    std::map<std::string, std::vector<uint8_t>> values_;
    bool loaded_ = false;

    void load();
    bool save() const;
};
