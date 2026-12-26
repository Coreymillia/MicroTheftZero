#pragma once
// Minimal Arduino compatibility layer for the CardputerZero Linux port.
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <type_traits>

#define IRAM_ATTR
#define DRAM_ATTR
#define PROGMEM

#ifndef PI
constexpr float PI = 3.14159265358979323846f;
#endif
#ifndef TWO_PI
constexpr float TWO_PI = 6.28318530717958647692f;
#endif

// Arduino-style helpers. The game uses unqualified min/max/constrain with
// explicit template arguments in a few places (min<int>, max<int>).
template <typename T, typename U>
constexpr std::common_type_t<T, U> min(T a, U b) {
    using R = std::common_type_t<T, U>;
    return static_cast<R>(a) < static_cast<R>(b) ? static_cast<R>(a) : static_cast<R>(b);
}

template <typename T, typename U>
constexpr std::common_type_t<T, U> max(T a, U b) {
    using R = std::common_type_t<T, U>;
    return static_cast<R>(a) > static_cast<R>(b) ? static_cast<R>(a) : static_cast<R>(b);
}

template <typename T, typename L, typename H>
constexpr std::common_type_t<T, L, H> constrain(T x, L lo, H hi) {
    using R = std::common_type_t<T, L, H>;
    const R v = static_cast<R>(x);
    const R l = static_cast<R>(lo);
    const R h = static_cast<R>(hi);
    return v < l ? l : (v > h ? h : v);
}

uint32_t millis();
uint32_t micros();
void delay(uint32_t ms);
uint32_t esp_random();

class SerialStub {
public:
    void begin(unsigned long) {}
    template <typename... Args>
    void printf(const char* fmt, Args... args) {
        std::fprintf(stderr, fmt, args...);
    }
    void println(const char* text) { std::fprintf(stderr, "%s\n", text ? text : ""); }
    void print(const char* text) { std::fprintf(stderr, "%s", text ? text : ""); }
};

inline SerialStub Serial;
