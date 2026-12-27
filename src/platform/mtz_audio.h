#pragma once

namespace mtz_audio {

enum class Sfx : unsigned char {
    COIN,
    CRASH,
    BOOST,
    DOOR,
    STEP,
    SHOVE,
    HIT,
    TALK,
    PAINT,
    SELECT,
    STAR_UP,
    STAR_DOWN,
    SNIPE,
    REPAIR,
    COUNT
};

void init();
void shutdown();
void play(Sfx sfx);
void set_sound(bool on);
void set_radio(bool on);
void set_radio_active(bool active);
void set_siren_active(bool active);
void set_volume(int percent);
int volume();
void set_muted(bool muted);
bool muted();

}  // namespace mtz_audio
