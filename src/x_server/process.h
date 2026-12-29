#pragma once

#include <atomic>
#include <exception>
#include <condition_variable>
#include <memory>
#include <mutex>
#include <thread>
#include <vector>

#include "../triggers/base_process.h"

namespace appwindows::x_server {

class XServerProcess final : public triggers::Process {
 public:
  XServerProcess() = default;
  ~XServerProcess() override;

  XServerProcess(const XServerProcess&) = delete;
  XServerProcess& operator=(const XServerProcess&) = delete;

  void add_handlers(std::shared_ptr<triggers::Handlers> handlers) override;
  void start(triggers::Context context) override;
  void start_hidden(triggers::Context context) override;
  void stop() override;

 private:
  void watch(triggers::Context context,
             core::AbsolutePoint initial_position,
             core::AbsoluteSize initial_size);
  void dispatch(const triggers::Context& context,
                std::shared_ptr<const triggers::Event> event);
  void stop_worker(bool propagate_error);

  std::mutex lifecycle_mutex_;
  std::condition_variable lifecycle_changed_;
  bool blocking_start_active_ = false;
  unsigned int blocking_stop_waiters_ = 0;
  std::thread::id blocking_start_thread_;
  std::mutex handlers_mutex_;
  std::vector<std::shared_ptr<triggers::Handlers>> handlers_;
  std::atomic<bool> stop_requested_{true};
  std::thread worker_;
  std::exception_ptr worker_error_;
};

}  // namespace appwindows::x_server
