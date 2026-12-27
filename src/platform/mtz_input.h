#pragma once

namespace mtz_input {

enum class Action { Left, Right, Up, Down, Press, Back, Use, Boost, Map, Shove, Radio, Mute, VolumeDown, VolumeUp, Station, Siren, SirenAudio, Service };

void init();
void shutdown();
void poll();
void post(Action action, bool repeat = false);
void release(Action action);
void release_all();

int take_clicks();   // left/right and up/down, for menus and driving
int take_turn();     // only left/right, for walking on foot
int take_move();     // up/down, for walking on foot
int held_turn();     // left/right still held down: -1, 0 or 1
int held_move();     // up/down still held down: 1, 0 or -1
bool take_press();
bool take_back();
bool take_use();     // enter or leave a vehicle
bool take_boost();   // start a burst of speed
bool take_map();     // open or close the city map
bool take_shove();   // shove a pedestrian
bool take_radio();   // toggle radio music
int take_volume();   // -1 volume down, +1 volume up, 0 none
bool take_mute();    // mute toggle
bool take_station(); // cycle streaming radio station
bool take_siren();   // toggle a stolen police car siren
bool take_siren_audio(); // toggle police siren audio
bool take_service();     // cycle service-pad option

// Text entry mode for search fields.
void beginTextInput(const char *initial = "");
void endTextInput();
bool textInputActive();
const char *textInput();
void textInputAppend(char c);
void textInputBackspace();
void textInputSubmit();
void textInputCancel();
bool takeTextSubmit();
bool takeTextCancel();

}  // namespace mtz_input
