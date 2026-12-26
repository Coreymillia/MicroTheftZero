#pragma once

namespace mtz_stream {

// Start (or restart) a live audio stream with ffplay. Returns false when the
// player could not be started (for example when ffplay is not installed).
bool play(const char *url, int volume_percent);
void stop();
void poll();
bool playing();
void set_volume(int volume_percent);
void set_muted(bool muted);

}  // namespace mtz_stream
