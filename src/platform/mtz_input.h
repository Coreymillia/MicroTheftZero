#pragma once

namespace mtz_input {

enum class Action { Left, Right, Up, Down, Press, Back, Use, Boost, Map, Shove, Radio };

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

}  // namespace mtz_input
