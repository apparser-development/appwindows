#pragma once

#include <memory>
#include <condition_variable>
#include <exception>
#include <mutex>
#include <optional>
#include <string>
#include <thread>
#include <vector>

#include "context.h"
#include "handlers.h"

namespace appwindows::triggers {

class Process {
 public:
  Process() = default;
  virtual ~Process();

  Process(const Process&) = delete;
  Process& operator=(const Process&) = delete;

  void add_handlers(std::shared_ptr<Handlers> handlers);
  void start(Context context);
  void start_hidden(Context context);
  void start_app(Context context);
  void start_app_hidden(Context context);
  void stop();

 private:
  struct Geometry { int x; int y; int width; int height; };
  struct Snapshot {
    std::optional<std::string> title;
    std::optional<bool> focused;
    std::optional<bool> minimized;
  };

  static std::optional<Geometry> read_geometry(const Context& context);
  static Snapshot read_snapshot(const Context& context) noexcept;
  void run(Context context, Geometry previous, Snapshot snapshot) noexcept;
  void run_app(Context context, core::App::LaunchState baseline) noexcept;
  void dispatch(const Context& context, std::shared_ptr<const Event> event);
  bool wait_for_stop();
  void stop_locked();

  std::mutex lifecycle_mutex_;
  std::mutex state_mutex_;
  std::condition_variable state_changed_;
  std::condition_variable lifecycle_changed_;
  bool blocking_start_active_ = false;
  unsigned int blocking_stop_waiters_ = 0;
  std::thread::id blocking_start_thread_;
  bool stop_requested_ = true;
  std::thread worker_;
  std::exception_ptr worker_error_;
  std::mutex handlers_mutex_;
  std::vector<std::shared_ptr<Handlers>> handlers_;
};

}  // namespace appwindows::triggers
