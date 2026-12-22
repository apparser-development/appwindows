#include "base_window.h"

#include "base_display.h"
#include "exceptions/window_does_not_valid.h"
#include "platform.h"

namespace appwindows::core {

void Window::move(const RelativePoint& point) {
  const auto valid = is_valid();
  if (!valid || !*valid) throw exceptions::WindowDoesNotValidException();
  const auto display = appwindows::get_displays()->get_display(*this);
  move(point.to_absolute(display.work_size, display.work_origin));
}

void Window::resize(const RelativeSize& size) {
  const auto valid = is_valid();
  if (!valid || !*valid) throw exceptions::WindowDoesNotValidException();
  const auto display = appwindows::get_displays()->get_display(*this);
  resize(size.to_absolute(display.work_size));
}

}  // namespace appwindows::core
