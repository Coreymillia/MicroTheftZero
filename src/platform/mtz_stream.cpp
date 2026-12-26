#include "mtz_stream.h"

#include <cerrno>
#include <csignal>
#include <cstring>
#include <fcntl.h>
#include <spawn.h>
#include <string>
#include <sys/wait.h>
#include <unistd.h>
#include <vector>

extern char **environ;

namespace mtz_stream {
namespace {

pid_t child = -1;
std::string currentUrl;
int currentVolume = 70;
bool muted = false;

bool spawnPlayer(const std::string &url, int volume) {
  posix_spawn_file_actions_t actions;
  if (posix_spawn_file_actions_init(&actions) != 0) return false;
  posix_spawn_file_actions_addopen(&actions, STDIN_FILENO, "/dev/null", O_RDONLY, 0);
  posix_spawn_file_actions_addopen(&actions, STDOUT_FILENO, "/dev/null", O_WRONLY, 0);
  posix_spawn_file_actions_addopen(&actions, STDERR_FILENO, "/dev/null", O_WRONLY, 0);

  const std::string vol = std::to_string(volume);
  std::vector<std::string> args = {
      "ffplay", "-nodisp", "-autoexit", "-hide_banner", "-loglevel", "error",
      "-volume", vol, "-i", url,
  };
  std::vector<char *> argv;
  argv.reserve(args.size() + 1);
  for (auto &a : args) argv.push_back(a.data());
  argv.push_back(nullptr);

  pid_t pid = -1;
  int err = posix_spawnp(&pid, argv.front(), &actions, nullptr, argv.data(), environ);
  posix_spawn_file_actions_destroy(&actions);
  if (err != 0) return false;
  child = pid;
  if (muted) ::kill(child, SIGSTOP);
  return true;
}

void stopChild() {
  if (child <= 0) return;
  ::kill(child, SIGCONT);
  ::kill(child, SIGTERM);
  int status = 0;
  ::waitpid(child, &status, 0);
  child = -1;
}

}  // namespace

bool play(const char *url, int volume_percent) {
  stopChild();
  currentVolume = volume_percent < 0 ? 0 : volume_percent > 100 ? 100 : volume_percent;
  currentUrl = url ? url : "";
  if (currentUrl.empty()) return false;
  return spawnPlayer(currentUrl, currentVolume);
}

void stop() {
  stopChild();
  currentUrl.clear();
}

void poll() {
  if (child <= 0) return;
  int status = 0;
  const pid_t r = ::waitpid(child, &status, WNOHANG);
  if (r == child || (r < 0 && errno == ECHILD)) child = -1;
}

bool playing() { return child > 0; }

void set_volume(int volume_percent) {
  if (volume_percent < 0) volume_percent = 0;
  if (volume_percent > 100) volume_percent = 100;
  if (volume_percent == currentVolume) return;
  currentVolume = volume_percent;
  if (child > 0) {
    const std::string url = currentUrl;
    stopChild();
    if (!url.empty()) spawnPlayer(url, currentVolume);
  }
}

void set_muted(bool m) {
  muted = m;
  if (child > 0) ::kill(child, m ? SIGSTOP : SIGCONT);
}

}  // namespace mtz_stream
