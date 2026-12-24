#include "windows_process.h"

#include <chrono>
#include <stdexcept>
#include <utility>

#include "../core/exceptions/window_does_not_valid.h"
#include "../triggers/events/closed.h"
#include "../triggers/events/moved.h"
#include "../triggers/events/resized.h"

namespace appwindows::windows {

WindowsProcess::~WindowsProcess() {
  try {
    stop();
  } catch (...) {
  }
}

void WindowsProcess::add_handlers(
    std::shared_ptr<triggers::Handlers> handlers) {
  if (!handlers) throw std::invalid_argument("handlers must not be null");
  std::lock_guard<std::mutex> lock(handlers_mutex_);
  handlers_.push_back(std::move(handlers));
}

void WindowsProcess::start(triggers::Context context) {
  if (!context.window) throw std::invalid_argument("context window must not be null");

  std::lock_guard<std::mutex> lifecycle_lock(lifecycle_mutex_);
  stop_locked();
  {
    std::lock_guard<std::mutex> lock(state_mutex_);
    stop_requested_ = false;
    worker_error_ = nullptr;
  }
  try {
    worker_ = std::thread(&WindowsProcess::run, this, std::move(context));
  } catch (...) {
    std::lock_guard<std::mutex> lock(state_mutex_);
    stop_requested_ = true;
    throw;
  }
}

void WindowsProcess::stop() {
  std::lock_guard<std::mutex> lifecycle_lock(lifecycle_mutex_);
  stop_locked();

  std::exception_ptr error;
  {
    std::lock_guard<std::mutex> lock(state_mutex_);
    error = std::exchange(worker_error_, nullptr);
  }
  if (error) std::rethrow_exception(error);
}

void WindowsProcess::stop_locked() {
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

WindowsProcess::Geometry WindowsProcess::read_geometry(
    const triggers::Context& context) {
  const auto points = context.window->get_points();
  const auto size = context.window->get_size();
  if (!points || !size) {
    throw std::runtime_error("Unable to read window geometry");
  }
  const auto origin = points->get_left_top();
  return {origin.get_x(), origin.get_y(), size->get_width(), size->get_height()};
}

bool WindowsProcess::wait_for_stop() {
  std::unique_lock<std::mutex> lock(state_mutex_);
  return state_changed_.wait_for(lock, std::chrono::milliseconds(50),
                                 [this] { return stop_requested_; });
}

void WindowsProcess::dispatch(
    const triggers::Context& context,
    std::shared_ptr<const triggers::Event> event) {
  std::vector<std::shared_ptr<triggers::Handlers>> snapshot;
  {
    std::lock_guard<std::mutex> lock(handlers_mutex_);
    snapshot = handlers_;
  }
  for (const auto& handlers : snapshot) {
    auto invocation = handlers->make_call(context, event);
    if (invocation) invocation();
  }
}

void WindowsProcess::run(triggers::Context context) noexcept {
  try {
    auto previous = read_geometry(context);
    while (!wait_for_stop()) {
      if (!*context.window->is_valid()) {
        dispatch(context, std::make_shared<triggers::EventClosed>());
        return;
      }

      const auto current = read_geometry(context);
      if (current.x != previous.x || current.y != previous.y) {
        dispatch(context, std::make_shared<triggers::EventMoved>());
      }
      if (current.width != previous.width || current.height != previous.height) {
        dispatch(context, std::make_shared<triggers::EventResized>());
      }
      previous = current;
    }
  } catch (const core::exceptions::WindowDoesNotValidException&) {
    try {
      dispatch(context, std::make_shared<triggers::EventClosed>());
    } catch (...) {
      std::lock_guard<std::mutex> lock(state_mutex_);
      worker_error_ = std::current_exception();
    }
  } catch (...) {
    std::lock_guard<std::mutex> lock(state_mutex_);
    worker_error_ = std::current_exception();
  }
}

}  // namespace appwindows::windows
