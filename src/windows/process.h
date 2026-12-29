#pragma once

#include <condition_variable>
#include <exception>
#include <memory>
#include <mutex>
#include <thread>
#include <vector>

#include "../triggers/base_process.h"

namespace appwindows::windows {

class WindowsProcess final : public triggers::Process {
 public:
  WindowsProcess() = default;
  ~WindowsProcess() override;

  WindowsProcess(const WindowsProcess&) = delete;
  WindowsProcess& operator=(const WindowsProcess&) = delete;

  void add_handlers(std::shared_ptr<triggers::Handlers> handlers) override;
  void start(triggers::Context context) override;
  void start_hidden(triggers::Context context) override;
  void stop() override;

 private:
  struct Geometry {
    int x;
    int y;
    int width;
    int height;
  };

  static Geometry read_geometry(const triggers::Context& context);
  void run(triggers::Context context, Geometry previous) noexcept;
  void dispatch(const triggers::Context& context,
                std::shared_ptr<const triggers::Event> event);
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
  std::vector<std::shared_ptr<triggers::Handlers>> handlers_;
};

}  // namespace appwindows::windows
