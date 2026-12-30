#include "base_window.h"

#include "base_finder.h"
#include "exceptions/window_does_not_valid.h"
#include "platform.h"
#include "base_desktops.h"
#include "base_monitors.h"

namespace appwindows::core {

bool Window::is_active() const {
  const auto valid = is_valid();
  if (!valid || !*valid) throw exceptions::WindowDoesNotValidException();
  const auto active_window = appwindows::get_finder()->get_active_window();
  return active_window && is_same_window(*active_window);
}

void Window::move(const RelativePoint& point, bool use_monitor) {
  const auto valid = is_valid();
  if (!valid || !*valid) throw exceptions::WindowDoesNotValidException();
  if (use_monitor) {
    const auto monitor = appwindows::get_monitors()->get_monitor(*this);
    move(point.to_absolute(monitor.size, monitor.origin));
  } else {
    const auto desktop = appwindows::get_desktops()->get_desktop(*this);
    move(point.to_absolute(desktop.work_size, desktop.work_origin));
  }
}

void Window::resize(const RelativeSize& size, bool use_monitor) {
  const auto valid = is_valid();
  if (!valid || !*valid) throw exceptions::WindowDoesNotValidException();
  if (use_monitor) {
    const auto monitor = appwindows::get_monitors()->get_monitor(*this);
    resize(size.to_absolute(monitor.size));
  } else {
    const auto desktop = appwindows::get_desktops()->get_desktop(*this);
    resize(size.to_absolute(desktop.work_size));
  }
}

}  // namespace appwindows::core
