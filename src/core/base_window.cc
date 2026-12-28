#include "base_window.h"

#include "base_desktops.h"
#include "exceptions/window_does_not_valid.h"
#include "platform.h"

namespace appwindows::core {

void Window::move(const RelativePoint& point) {
  const auto valid = is_valid();
  if (!valid || !*valid) throw exceptions::WindowDoesNotValidException();
  const auto desktop = appwindows::get_desktops()->get_desktop(*this);
  move(point.to_absolute(desktop.work_size, desktop.work_origin));
}

void Window::resize(const RelativeSize& size) {
  const auto valid = is_valid();
  if (!valid || !*valid) throw exceptions::WindowDoesNotValidException();
  const auto desktop = appwindows::get_desktops()->get_desktop(*this);
  resize(size.to_absolute(desktop.work_size));
}

}  // namespace appwindows::core
