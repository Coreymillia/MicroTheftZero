#pragma once

namespace mtz_input {

enum class Action { Left, Right, Up, Down, Press, Back, Use };

void init();
void shutdown();
void poll();
void post(Action action, bool repeat = false);

int take_clicks();   // left/right and up/down, for menus and driving
int take_turn();     // only left/right, for walking on foot
int take_move();     // up/down, for walking on foot
bool take_press();
bool take_back();
bool take_use();     // enter or leave a vehicle

}  // namespace mtz_input
