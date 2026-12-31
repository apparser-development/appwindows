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
#include <poll.h>
#ifndef __APPLE__
#include <sys/syscall.h>
#if defined(SYS_pidfd_open) && defined(SYS_pidfd_send_signal)
#define APPWINDOWS_HAVE_PIDFD 1
#elif defined(__NR_pidfd_open) && defined(__NR_pidfd_send_signal)
#define SYS_pidfd_open __NR_pidfd_open
#define SYS_pidfd_send_signal __NR_pidfd_send_signal
#define APPWINDOWS_HAVE_PIDFD 1
#elif defined(__linux__) && defined(__x86_64__) && !defined(__ILP32__)
#define SYS_pidfd_open 434
#define SYS_pidfd_send_signal 424
#define APPWINDOWS_HAVE_PIDFD 1
#elif defined(__linux__) && defined(__aarch64__)
#define SYS_pidfd_open 434
#define SYS_pidfd_send_signal 424
#define APPWINDOWS_HAVE_PIDFD 1
#endif
#endif
#ifdef __APPLE__
#include <libproc.h>
#include <sys/proc_info.h>
#include <sys/proc.h>
#else
#include <charconv>
#endif

#include "../core/platform.h"
#include "../core/exceptions/window_does_not_valid.h"
#include "../core/exceptions/not_implemented.h"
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

// An attached process is observed but never reaped: it is not our child.
class AttachedPosixApp final : public core::App {
 public:
  explicit AttachedPosixApp(int pid) : pid_(pid) {
    if (pid <= 0) throw std::invalid_argument("pid must be positive");
#ifdef __APPLE__
    proc_bsdinfo info{};
    if (proc_pidinfo(pid_, PROC_PIDTBSDINFO, 0, &info, sizeof(info)) != sizeof(info))
      throw std::invalid_argument("process does not exist or is not accessible");
    start_sec_ = info.pbi_start_tvsec;
    start_usec_ = info.pbi_start_tvusec;
#else
#ifdef APPWINDOWS_HAVE_PIDFD
    fd_ = static_cast<int>(syscall(SYS_pidfd_open, pid_, 0));
    if (fd_ < 0) throw std::system_error(errno, std::generic_category(), "pidfd_open failed");
#else
    throw core::exceptions::NotImplementedException("attached process control requires Linux pidfd support");
#endif
#endif
    try {
      if (!running()) throw std::invalid_argument("process is not running");
    } catch (...) {
#ifndef __APPLE__
      close(fd_);
#endif
      throw;
    }
  }
  ~AttachedPosixApp() override {
#ifndef __APPLE__
    if (fd_ >= 0) close(fd_);
#endif
  }
  void start() override { throw std::logic_error("cannot start an attached process"); }
  void stop() override {
    std::lock_guard<std::mutex> guard(mutex_);
    if (pid_ == getpid()) throw std::logic_error("refusing to stop the current process");
    if (!running()) return;
#ifdef __APPLE__
    if (!same_process()) return;
    if (kill(pid_, SIGTERM) < 0 && errno != ESRCH)
      throw std::system_error(errno, std::generic_category(), "kill failed");
#else
#ifdef APPWINDOWS_HAVE_PIDFD
    if (syscall(SYS_pidfd_send_signal, fd_, SIGTERM, nullptr, 0) < 0 && errno != ESRCH)
      throw std::system_error(errno, std::generic_category(), "pidfd_send_signal failed");
#else
    throw core::exceptions::NotImplementedException("attached process control requires Linux pidfd support");
#endif
#endif
    const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(5);
    while (running() && std::chrono::steady_clock::now() < deadline)
      std::this_thread::sleep_for(std::chrono::milliseconds(20));
    if (!running()) return;
#ifdef __APPLE__
    // macOS has no pidfd. Recheck the process start timestamp immediately before signaling.
    if (!same_process()) return;
    if (kill(pid_, SIGKILL) < 0 && errno != ESRCH)
      throw std::system_error(errno, std::generic_category(), "kill failed");
#else
#ifdef APPWINDOWS_HAVE_PIDFD
    if (syscall(SYS_pidfd_send_signal, fd_, SIGKILL, nullptr, 0) < 0 && errno != ESRCH)
      throw std::system_error(errno, std::generic_category(), "pidfd_send_signal failed");
#else
    throw core::exceptions::NotImplementedException("attached process control requires Linux pidfd support");
#endif
#endif
    const auto kill_deadline = std::chrono::steady_clock::now() + std::chrono::seconds(5);
    while (running() && std::chrono::steady_clock::now() < kill_deadline)
      std::this_thread::sleep_for(std::chrono::milliseconds(20));
    if (running()) throw std::system_error(ETIMEDOUT, std::generic_category(), "process did not exit after SIGKILL");
  }
  std::vector<std::shared_ptr<core::Window>> get_windows() const override {
    if (!running()) return {};
    const auto pids = core::process_descendants(pid_, process_parents());
    std::vector<std::shared_ptr<core::Window>> result;
    for (auto& window : appwindows::get_finder()->get_all_windows()) {
      try {
        auto window_pid = window->get_process_id();
        if (window_pid && pids.find(*window_pid) != pids.end()) result.push_back(std::move(window));
      } catch (const core::exceptions::WindowDoesNotValidException&) {}
    }
    return running() ? result : std::vector<std::shared_ptr<core::Window>>{};
  }
  core::App::LaunchState get_launch_state() const override { return {0, running()}; }
 private:
  bool running() const {
#ifdef __APPLE__
    return same_process();
#else
#ifdef APPWINDOWS_HAVE_PIDFD
    pollfd descriptor{fd_, POLLIN, 0};
    int result;
    do { result = poll(&descriptor, 1, 0); } while (result < 0 && errno == EINTR);
    if (result < 0) throw std::system_error(errno, std::generic_category(), "poll pidfd failed");
    return result == 0;
#else
    return false;
#endif
#endif
  }
#ifdef __APPLE__
  bool same_process() const {
    proc_bsdinfo info{};
    return proc_pidinfo(pid_, PROC_PIDTBSDINFO, 0, &info, sizeof(info)) == sizeof(info) &&
           info.pbi_status != SZOMB &&
           info.pbi_start_tvsec == start_sec_ && info.pbi_start_tvusec == start_usec_;
  }
  uint64_t start_sec_ = 0;
  uint64_t start_usec_ = 0;
#else
  int fd_ = -1;
#endif
  int pid_;
  mutable std::mutex mutex_;
};

std::shared_ptr<core::App> create_app(std::string path) {
  return std::make_shared<PosixApp>(std::move(path));
}
std::shared_ptr<core::App> create_app(int pid) { return std::make_shared<AttachedPosixApp>(pid); }

}  // namespace appwindows::posix
