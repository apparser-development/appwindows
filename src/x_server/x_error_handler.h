#pragma once

#include <X11/Xlib.h>

#include <atomic>
#include <mutex>

namespace appwindows::x_server {

class ScopedXErrorHandler {
 public:
  explicit ScopedXErrorHandler(Display* display)
      : lock_(handler_mutex()), display_(display) {
    previous_.store(XSetErrorHandler(handle));
    current_ = this;
  }

  ScopedXErrorHandler(const ScopedXErrorHandler&) = delete;
  ScopedXErrorHandler& operator=(const ScopedXErrorHandler&) = delete;

  ~ScopedXErrorHandler() {
    XSetErrorHandler(previous_.load());
    current_ = nullptr;
  }

  void sync() { XSync(display_, False); }
  int error_code() const { return error_code_; }

 private:
  static std::mutex& handler_mutex() {
    static std::mutex mutex;
    return mutex;
  }

  static int handle(Display* display, XErrorEvent* error) {
    if (current_ && current_->display_ == display) {
      current_->error_code_ = error->error_code;
      return 0;
    }
    const auto previous = previous_.load();
    return previous ? previous(display, error) : 0;
  }

  inline static thread_local ScopedXErrorHandler* current_ = nullptr;
  std::unique_lock<std::mutex> lock_;
  Display* display_;
  inline static std::atomic<XErrorHandler> previous_{nullptr};
  int error_code_ = 0;
};

}  // namespace appwindows::x_server
