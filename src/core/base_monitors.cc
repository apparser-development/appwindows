#include "base_monitors.h"

#include <algorithm>
#include <cstdint>
#include <stdexcept>
#include <tuple>

#include "base_window.h"
#include "exceptions/window_does_not_valid.h"

namespace appwindows::core {

Monitor Monitors::get_monitor(Window& window) const {
  const auto valid = window.is_valid();
  if (!valid || !*valid) throw exceptions::WindowDoesNotValidException();
  auto points = window.get_points();
  if (!points) throw exceptions::WindowDoesNotValidException();
  const auto left = points->get_left_top().get_x();
  const auto top = points->get_left_top().get_y();
  const auto right = points->get_right_bottom().get_x();
  const auto bottom = points->get_right_bottom().get_y();

  const auto monitors = get_all_monitors();
  if (monitors.empty()) throw std::runtime_error("No monitors are available");
  std::size_t best = 0;
  std::int64_t best_area = -1;
  for (std::size_t i = 0; i < monitors.size(); ++i) {
    const auto& m = monitors[i];
    const std::int64_t l = std::max<std::int64_t>(left, m.origin.get_x());
    const std::int64_t t = std::max<std::int64_t>(top, m.origin.get_y());
    const std::int64_t r = std::min<std::int64_t>(
        right, std::int64_t(m.origin.get_x()) + m.size.get_width());
    const std::int64_t b = std::min<std::int64_t>(
        bottom, std::int64_t(m.origin.get_y()) + m.size.get_height());
    const std::int64_t area = std::max<std::int64_t>(0, r - l) * std::max<std::int64_t>(0, b - t);
    const auto key = [](const Monitor& value) {
      return std::tuple(value.origin.get_y(), value.origin.get_x(),
                        value.size.get_width(), value.size.get_height());
    };
    if (area > best_area || (area == best_area && key(m) < key(monitors[best]))) {
      best = i;
      best_area = area;
    }
  }
  return monitors[best];
}

}  // namespace appwindows::core
