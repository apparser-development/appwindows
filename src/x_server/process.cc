#include "process.h"

#include <chrono>
#include <stdexcept>
#include <utility>

#include "../triggers/events/closed.h"
#include "../triggers/events/moved.h"
#include "../triggers/events/resized.h"

namespace appwindows::x_server {
namespace {

thread_local const XServerProcess* active_process = nullptr;

class ActiveProcessScope final {
 public:
  explicit ActiveProcessScope(const XServerProcess* process)
      : previous_(active_process) {
    active_process = process;
  }
  ~ActiveProcessScope() { active_process = previous_; }

 private:
  const XServerProcess* previous_;
};

}  // namespace

XServerProcess::~XServerProcess() {
  try {
    stop_worker(false);
  } catch (...) {
  }
}

void XServerProcess::add_handlers(
    std::shared_ptr<triggers::Handlers> handlers) {
  if (!handlers) {
    throw std::invalid_argument("handlers must not be null");
  }

  std::lock_guard<std::mutex> lock(handlers_mutex_);
  handlers_.push_back(std::move(handlers));
}

void XServerProcess::start(triggers::Context context) {
  if (active_process == this) {
    throw std::logic_error("cannot restart a process from its callback thread");
  }
  std::unique_lock<std::mutex> lifecycle_lock(lifecycle_mutex_);
  if (blocking_start_active_) {
    throw std::logic_error("Process already has a blocking start in progress");
  }
  lifecycle_changed_.wait(lifecycle_lock,
                          [this] { return blocking_stop_waiters_ == 0; });
  if (blocking_start_active_) {
    throw std::logic_error("Process already has a blocking start in progress");
  }
  stop_requested_.store(true, std::memory_order_release);
  if (worker_.joinable()) {
    worker_.join();
  }
  worker_error_ = nullptr;

  if (!context.window) {
    throw std::invalid_argument("process context has no window");
  }
  const auto initial_validity = context.window->is_valid();
  if (!initial_validity || !*initial_validity) {
    throw std::invalid_argument("process window is not valid");
  }

  auto points = context.window->get_points();
  auto size = context.window->get_size();
  if (!points || !size) {
    throw std::runtime_error("could not read initial window geometry");
  }

  const auto initial_position = points->get_left_top();
  const auto initial_size = *size;
  stop_requested_.store(false, std::memory_order_release);
  blocking_start_active_ = true;
  blocking_start_thread_ = std::this_thread::get_id();
  lifecycle_lock.unlock();
  watch(std::move(context), initial_position, initial_size);
  lifecycle_lock.lock();
  blocking_start_active_ = false;
  blocking_start_thread_ = {};
  lifecycle_changed_.notify_all();
  const auto error = std::exchange(worker_error_, nullptr);
  lifecycle_lock.unlock();
  if (error) std::rethrow_exception(error);
}

void XServerProcess::start_hidden(triggers::Context context) {
  if (active_process == this) {
    throw std::logic_error("cannot restart a process from its callback thread");
  }
  std::unique_lock<std::mutex> lifecycle_lock(lifecycle_mutex_);
  if (blocking_start_active_) {
    throw std::logic_error("Process already has a blocking start in progress");
  }
  lifecycle_changed_.wait(lifecycle_lock,
                          [this] { return blocking_stop_waiters_ == 0; });
  if (blocking_start_active_) {
    throw std::logic_error("Process already has a blocking start in progress");
  }
  stop_requested_.store(true, std::memory_order_release);
  if (worker_.joinable()) {
    worker_.join();
  }
  worker_error_ = nullptr;

  if (!context.window) {
    throw std::invalid_argument("process context has no window");
  }
  const auto initial_validity = context.window->is_valid();
  if (!initial_validity || !*initial_validity) {
    throw std::invalid_argument("process window is not valid");
  }

  auto points = context.window->get_points();
  auto size = context.window->get_size();
  if (!points || !size) {
    throw std::runtime_error("could not read initial window geometry");
  }

  const auto initial_position = points->get_left_top();
  const auto initial_size = *size;
  stop_requested_.store(false, std::memory_order_release);
  worker_ = std::thread([this, context = std::move(context), initial_position,
                         initial_size]() mutable {
    watch(std::move(context), initial_position, initial_size);
  });
}

void XServerProcess::stop_worker(bool propagate_error) {
  if (active_process == this) {
    throw std::logic_error("cannot stop a process from its callback thread");
  }

  std::exception_ptr error;
  {
    std::unique_lock<std::mutex> lifecycle_lock(lifecycle_mutex_);
    if (blocking_start_active_) {
      if (blocking_start_thread_ == std::this_thread::get_id()) {
        throw std::logic_error("cannot stop a process from its callback thread");
      }
      ++blocking_stop_waiters_;
      stop_requested_.store(true, std::memory_order_release);
      lifecycle_changed_.wait(lifecycle_lock,
                              [this] { return !blocking_start_active_; });
      --blocking_stop_waiters_;
      lifecycle_changed_.notify_all();
    }
    stop_requested_.store(true, std::memory_order_release);
    if (worker_.joinable()) {
      worker_.join();
    }
    error = std::exchange(worker_error_, nullptr);
  }

  if (propagate_error && error) {
    std::rethrow_exception(error);
  }
}

void XServerProcess::stop() { stop_worker(true); }

void XServerProcess::dispatch(
    const triggers::Context& context,
    std::shared_ptr<const triggers::Event> event) {
  std::vector<std::shared_ptr<triggers::Handlers>> handlers;
  {
    std::lock_guard<std::mutex> lock(handlers_mutex_);
    handlers = handlers_;
  }

  for (const auto& current : handlers) {
    auto invocation = current->make_call(context, event);
    if (invocation) {
      invocation();
    }
  }
}

void XServerProcess::watch(triggers::Context context,
                           core::AbsolutePoint position,
                           core::AbsoluteSize size) {
  const ActiveProcessScope active_scope(this);
  try {
    while (!stop_requested_.load(std::memory_order_acquire)) {
      std::this_thread::sleep_for(std::chrono::milliseconds(50));
      if (stop_requested_.load(std::memory_order_acquire)) {
        break;
      }

      const auto validity = context.window->is_valid();
      if (!validity || !*validity) {
        dispatch(context, std::make_shared<triggers::EventClosed>());
        break;
      }

      auto points = context.window->get_points();
      auto size_now = context.window->get_size();
      if (!points || !size_now) {
        continue;
      }

      const auto position_now = points->get_left_top();
      if (position_now != position) {
        position = position_now;
        dispatch(context, std::make_shared<triggers::EventMoved>());
      }
      if (*size_now != size) {
        size = *size_now;
        dispatch(context, std::make_shared<triggers::EventResized>());
      }
    }
  } catch (...) {
    worker_error_ = std::current_exception();
    stop_requested_.store(true, std::memory_order_release);
  }
}

}  // namespace appwindows::x_server
