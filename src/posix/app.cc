#include "../core/app.h"

#include <cerrno>
#include <chrono>
#include <condition_variable>
#include <mutex>
#include <spawn.h>
#include <signal.h>
#include <stdexcept>
#include <system_error>
#include <thread>
#include <utility>
#include <unordered_map>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>
#ifdef __APPLE__
#include <libproc.h>
#include <sys/proc_info.h>
#else
#include <charconv>
#endif

#include "../core/platform.h"
#include "../core/exceptions/window_does_not_valid.h"
#include "../core/process_tree.h"
#ifdef __APPLE__
#include <crt_externs.h>
#else
extern char **environ;
#endif

namespace appwindows::posix {

namespace {
std::unordered_map<int, int> process_parents() {
  std::unordered_map<int, int> parents;
#ifdef __APPLE__
  int count = proc_listallpids(nullptr, 0);
  if (count <= 0) return parents;
  std::vector<pid_t> pids(static_cast<size_t>(count) + 32);
  count = proc_listallpids(pids.data(), static_cast<int>(pids.size() * sizeof(pid_t)));
  if (count <= 0) return parents;
  for (int i = 0; i < count; ++i) {
    proc_bsdinfo info{};
    if (pids[i] > 0 && proc_pidinfo(pids[i], PROC_PIDTBSDINFO, 0, &info, sizeof(info)) == sizeof(info))
      parents.emplace(static_cast<int>(pids[i]), static_cast<int>(info.pbi_ppid));
  }
#else
  std::error_code error;
  for (const auto& entry : std::filesystem::directory_iterator("/proc", error)) {
    if (error) break;
    const std::string name = entry.path().filename().string();
    int pid = 0;
    const auto parsed = std::from_chars(name.data(), name.data() + name.size(), pid);
    if (parsed.ec != std::errc{} || parsed.ptr != name.data() + name.size() || pid <= 0) continue;
    std::ifstream stat(entry.path() / "stat");
    std::string line;
    if (!std::getline(stat, line)) continue;
    const auto close = line.rfind(')');
    if (close == std::string::npos || close + 2 >= line.size()) continue;
    std::istringstream fields(line.substr(close + 2));
    char state = 0;
    int ppid = 0;
    if (fields >> state >> ppid) parents.emplace(pid, ppid);
  }
#endif
  return parents;
}
}  // namespace

class PosixApp final : public core::App {
 public:
  explicit PosixApp(std::string path) : path_(std::move(path)) {
    if (path_.empty()) throw std::invalid_argument("path must not be empty");
    if (path_.find('\0') != std::string::npos) throw std::invalid_argument("path contains NUL");
  }

  void start() override {
    std::lock_guard<std::mutex> lifecycle_lock(lifecycle_mutex_);
    std::unique_lock<std::mutex> lock(state_->mutex);
    if (state_->pid > 0 && !state_->finished)
      throw std::logic_error("App process is already running");
    state_->pid = -1;
    state_->finished = true;
    pid_t child = -1;
    char* argv[] = {const_cast<char*>(path_.c_str()), nullptr};
    char** environment =
#ifdef __APPLE__
        *_NSGetEnviron();
#else
        environ;
#endif
    const int error = posix_spawn(&child, path_.c_str(), nullptr, nullptr, argv, environment);
    if (error) throw std::system_error(error, std::generic_category(), "posix_spawn failed");
    state_->pid = child;
    state_->finished = false;
    auto state = state_;
    std::thread watcher;
    try {
      watcher = std::thread([state, child] {
        for (;;) {
          bool done = false;
          {
            std::lock_guard<std::mutex> child_lock(state->mutex);
            if (state->pid != child || state->finished) return;
            int status = 0;
            const pid_t result = waitpid(child, &status, WNOHANG);
            if (result == child || (result < 0 && errno == ECHILD)) {
              state->finished = true;
              done = true;
            }
          }
          if (done) {
            state->changed.notify_all();
            return;
          }
          std::this_thread::sleep_for(std::chrono::milliseconds(25));
        }
      });
      watcher.detach();
      ++state_->generation;
    } catch (...) {
      kill(child, SIGKILL);
      lock.unlock();
      int status = 0;
      while (waitpid(child, &status, 0) < 0 && errno == EINTR) {}
      if (watcher.joinable()) {
        watcher.join();
      }
      lock.lock();
      state_->pid = -1;
      state_->finished = true;
      throw;
    }
  }

  void stop() override {
    std::lock_guard<std::mutex> lifecycle_lock(lifecycle_mutex_);
    std::unique_lock<std::mutex> lock(state_->mutex);
    if (state_->pid <= 0 || state_->finished) return;
    const pid_t child = state_->pid;
    if (kill(child, SIGTERM) < 0 && errno != ESRCH)
      throw std::system_error(errno, std::generic_category(), "kill failed");
    if (state_->changed.wait_for(lock, std::chrono::seconds(5), [this] { return state_->finished; })) return;
    if (kill(child, SIGKILL) < 0 && errno != ESRCH)
      throw std::system_error(errno, std::generic_category(), "kill failed");
    state_->changed.wait(lock, [this] { return state_->finished; });
  }

  std::vector<std::shared_ptr<core::Window>> get_windows() const override {
    std::lock_guard<std::mutex> lifecycle_lock(lifecycle_mutex_);
    int pid;
    {
      std::lock_guard<std::mutex> lock(state_->mutex);
      if (state_->pid <= 0 || state_->finished) return {};
      pid = static_cast<int>(state_->pid);
    }
    const auto pids = core::process_descendants(pid, process_parents());
    std::vector<std::shared_ptr<core::Window>> result;
    for (auto& window : appwindows::get_finder()->get_all_windows()) {
      try {
        auto window_pid = window->get_process_id();
        if (window_pid && pids.find(*window_pid) != pids.end()) result.push_back(std::move(window));
      } catch (const core::exceptions::WindowDoesNotValidException&) {
        // The window can close between enumeration and its PID query.
      }
    }
    {
      std::lock_guard<std::mutex> lock(state_->mutex);
      if (state_->pid != pid || state_->finished) return {};
    }
    return result;
  }

  core::App::LaunchState get_launch_state() const override {
    std::lock_guard<std::mutex> lock(state_->mutex);
    return {state_->generation, state_->pid > 0 && !state_->finished};
  }

 private:
  struct State {
    std::mutex mutex;
    std::condition_variable changed;
    pid_t pid = -1;
    bool finished = true;
    std::uint64_t generation = 0;
  };
  std::string path_;
  mutable std::mutex lifecycle_mutex_;
  std::shared_ptr<State> state_ = std::make_shared<State>();
};

std::shared_ptr<core::App> create_app(std::string path) {
  return std::make_shared<PosixApp>(std::move(path));
}

}  // namespace appwindows::posix
