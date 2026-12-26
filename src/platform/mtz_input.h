#pragma once

namespace mtz_input {

enum class Action { Left, Right, Up, Down, Press, Back };

void init();
void shutdown();
void poll();
void post(Action action, bool repeat = false);

int take_clicks();
bool take_press();
bool take_back();

}  // namespace mtz_input
