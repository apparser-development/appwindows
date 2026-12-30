#include "base_process.h"

#include <chrono>
#include <stdexcept>
#include <utility>

#include "../core/exceptions/window_does_not_valid.h"
#include "events/closed.h"
#include "events/focus_gained.h"
#include "events/focus_lost.h"
#include "events/minimized.h"
#include "events/moved.h"
#include "events/resized.h"
#include "events/restored.h"
#include "events/title_changed.h"

namespace appwindows::triggers {
namespace {

thread_local const Process* active_process = nullptr;

class ActiveProcessScope final {
 public:
  explicit ActiveProcessScope(const Process* process) : previous_(active_process) {
    active_process = process;
  }
  ~ActiveProcessScope() { active_process = previous_; }

 private:
  const Process* previous_;
};

void reject_active_process_call(const Process* process) {
  if (active_process == process) {
    throw std::logic_error("cannot call process lifecycle methods from its callback thread");
  }
}

}  // namespace

Process::~Process() {
  try {
    stop();
  } catch (...) {
  }
}

void Process::add_handlers(std::shared_ptr<Handlers> handlers) {
  if (!handlers) throw std::invalid_argument("handlers must not be null");
  std::lock_guard<std::mutex> lock(handlers_mutex_);
  handlers_.push_back(std::move(handlers));
}

void Process::start(Context context) {
  reject_active_process_call(this);
  if (!context.window) throw std::invalid_argument("context window must not be null");
  const auto valid = context.window->is_valid();
  if (!valid || !*valid) throw core::exceptions::WindowDoesNotValidException();
  const auto initial_geometry = read_geometry(context);
  if (!initial_geometry) throw std::runtime_error("Unable to read window geometry");
  const auto initial_snapshot = read_snapshot(context);

  std::unique_lock<std::mutex> lifecycle_lock(lifecycle_mutex_);
  if (blocking_start_active_) {
    throw std::logic_error("Process already has a blocking start in progress");
  }
  lifecycle_changed_.wait(lifecycle_lock,
                          [this] { return blocking_stop_waiters_ == 0; });
  if (blocking_start_active_) {
    throw std::logic_error("Process already has a blocking start in progress");
  }
  stop_locked();
  {
    std::lock_guard<std::mutex> lock(state_mutex_);
    stop_requested_ = false;
    worker_error_ = nullptr;
  }
  blocking_start_active_ = true;
  blocking_start_thread_ = std::this_thread::get_id();
  lifecycle_lock.unlock();
  run(std::move(context), *initial_geometry, initial_snapshot);
  lifecycle_lock.lock();
  blocking_start_active_ = false;
  blocking_start_thread_ = {};
  lifecycle_changed_.notify_all();
  std::exception_ptr error;
  {
    std::lock_guard<std::mutex> lock(state_mutex_);
    error = std::exchange(worker_error_, nullptr);
  }
  lifecycle_lock.unlock();
  if (error) std::rethrow_exception(error);
}

void Process::start_hidden(Context context) {
  reject_active_process_call(this);
  if (!context.window) throw std::invalid_argument("context window must not be null");
  const auto valid = context.window->is_valid();
  if (!valid || !*valid) throw core::exceptions::WindowDoesNotValidException();
  const auto initial_geometry = read_geometry(context);
  if (!initial_geometry) throw std::runtime_error("Unable to read window geometry");
  const auto initial_snapshot = read_snapshot(context);

  std::unique_lock<std::mutex> lifecycle_lock(lifecycle_mutex_);
  if (blocking_start_active_) {
    throw std::logic_error("Process already has a blocking start in progress");
  }
  lifecycle_changed_.wait(lifecycle_lock,
                          [this] { return blocking_stop_waiters_ == 0; });
  if (blocking_start_active_) {
    throw std::logic_error("Process already has a blocking start in progress");
  }
  stop_locked();
  {
    std::lock_guard<std::mutex> lock(state_mutex_);
    stop_requested_ = false;
    worker_error_ = nullptr;
  }
  try {
    worker_ = std::thread(&Process::run, this, std::move(context), *initial_geometry,
                          initial_snapshot);
  } catch (...) {
    std::lock_guard<std::mutex> lock(state_mutex_);
    stop_requested_ = true;
    throw;
  }
}

void Process::stop() {
  reject_active_process_call(this);
  std::unique_lock<std::mutex> lifecycle_lock(lifecycle_mutex_);
  if (blocking_start_active_) {
    if (blocking_start_thread_ == std::this_thread::get_id()) {
      throw std::logic_error("Process cannot stop itself from its callback");
    }
    ++blocking_stop_waiters_;
    {
      std::lock_guard<std::mutex> lock(state_mutex_);
      stop_requested_ = true;
    }
    state_changed_.notify_all();
    lifecycle_changed_.wait(lifecycle_lock, [this] { return !blocking_start_active_; });
    --blocking_stop_waiters_;
    lifecycle_changed_.notify_all();
  } else {
    stop_locked();
  }

  std::exception_ptr error;
  {
    std::lock_guard<std::mutex> lock(state_mutex_);
    error = std::exchange(worker_error_, nullptr);
  }
  if (error) std::rethrow_exception(error);
}

void Process::stop_locked() {
  {
    std::lock_guard<std::mutex> lock(state_mutex_);
    stop_requested_ = true;
  }
  state_changed_.notify_all();
  if (worker_.joinable()) {
    if (worker_.get_id() == std::this_thread::get_id()) {
      throw std::logic_error("Process cannot stop itself from its callback");
    }
    worker_.join();
  }
}

std::optional<Process::Geometry> Process::read_geometry(const Context& context) {
  const auto points = context.window->get_points();
  if (!points) return std::nullopt;
  const auto origin = points->get_left_top();
  const auto opposite = points->get_right_bottom();
  return Geometry{origin.get_x(), origin.get_y(),
                  opposite.get_x() - origin.get_x(),
                  opposite.get_y() - origin.get_y()};
}

bool Process::wait_for_stop() {
  std::unique_lock<std::mutex> lock(state_mutex_);
  return state_changed_.wait_for(lock, std::chrono::milliseconds(50),
                                 [this] { return stop_requested_; });
}

Process::Snapshot Process::read_snapshot(const Context& context) noexcept {
  Snapshot snapshot;
  try {
    if (const auto title = context.window->get_title()) snapshot.title = *title;
  } catch (...) {
  }
  try {
    // is_active treats a missing active window as unfocused, so a change from
    // focused to no reported focus becomes EventFocusLost.
    snapshot.focused = context.window->is_active();
  } catch (...) {
  }
  try {
    snapshot.minimized = context.window->is_minimized();
  } catch (...) {
  }
  return snapshot;
}

void Process::dispatch(const Context& context, std::shared_ptr<const Event> event) {
  std::vector<std::shared_ptr<Handlers>> snapshot;
  {
    std::lock_guard<std::mutex> lock(handlers_mutex_);
    snapshot = handlers_;
  }
  for (const auto& handlers : snapshot) {
    auto invocation = handlers->make_call(context, event);
    if (invocation) invocation();
  }
}

void Process::run(Context context, Geometry previous, Snapshot snapshot) noexcept {
  const ActiveProcessScope active_scope(this);
  try {
    while (!wait_for_stop()) {
      std::optional<Geometry> current;
      bool valid_window = false;
      try {
        const auto valid = context.window->is_valid();
        valid_window = valid && *valid;
        if (valid_window) current = read_geometry(context);
      } catch (const core::exceptions::WindowDoesNotValidException&) {
        valid_window = false;
      }
      if (!valid_window) {
        dispatch(context, std::make_shared<EventClosed>());
        return;
      }

      // These states are sampled independently: geometry can be unavailable
      // while a window is minimized, and must not suppress other events.
      const auto current_snapshot = read_snapshot(context);
      if (current_snapshot.title) {
        if (snapshot.title && *snapshot.title != *current_snapshot.title) {
          dispatch(context, std::make_shared<EventTitleChanged>());
        }
        snapshot.title = current_snapshot.title;
      }
      if (current_snapshot.focused) {
        if (snapshot.focused && *snapshot.focused != *current_snapshot.focused) {
          if (*current_snapshot.focused) {
            dispatch(context, std::make_shared<EventFocusGained>());
          } else {
            dispatch(context, std::make_shared<EventFocusLost>());
          }
        }
        snapshot.focused = current_snapshot.focused;
      }
      if (current_snapshot.minimized) {
        if (snapshot.minimized && *snapshot.minimized != *current_snapshot.minimized) {
          if (*current_snapshot.minimized) {
            dispatch(context, std::make_shared<EventMinimized>());
          } else {
            dispatch(context, std::make_shared<EventRestored>());
          }
        }
        snapshot.minimized = current_snapshot.minimized;
      }

      // Some backends can temporarily fail to read a still-live window.
      // Keep the last good snapshot and retry on the next polling interval.
      if (current) {
        if (current->x != previous.x || current->y != previous.y) {
          dispatch(context, std::make_shared<EventMoved>());
        }
        if (current->width != previous.width || current->height != previous.height) {
          dispatch(context, std::make_shared<EventResized>());
        }
        previous = *current;
      }
    }
  } catch (...) {
    std::lock_guard<std::mutex> lock(state_mutex_);
    worker_error_ = std::current_exception();
  }
}

}  // namespace appwindows::triggers
