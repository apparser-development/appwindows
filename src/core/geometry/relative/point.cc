#include "point.h"

#include <cmath>
#include <limits>
#include <stdexcept>

namespace appwindows::core {
namespace {

void validate(double coordinate) {
  if (!std::isfinite(coordinate))
    throw std::invalid_argument("Relative coordinate must be finite");
}

int absolute_coordinate(double relative_coordinate, int extent, int origin) {
  const double scaled = relative_coordinate * static_cast<double>(extent);
  if (!std::isfinite(scaled)) throw std::overflow_error("Relative point overflow");
  const double result = static_cast<double>(origin) + std::round(scaled);
  if (!std::isfinite(result) || result < std::numeric_limits<int>::min() ||
      result > std::numeric_limits<int>::max())
    throw std::overflow_error("Relative point exceeds integer coordinate range");
  return static_cast<int>(result);
}
}  // namespace

RelativePoint::RelativePoint(double x, double y) : x_(x), y_(y) {
  validate(x);
  validate(y);
}

std::string RelativePoint::to_string() const noexcept {
  return "RelativePoint(x = " + std::to_string(x_) + ", y = " + std::to_string(y_) + ")";
}

AbsolutePoint RelativePoint::to_absolute(const AbsoluteSize& reference_size,
                                         const AbsolutePoint& origin) const {
  return AbsolutePoint(absolute_coordinate(x_, reference_size.get_width(), origin.get_x()),
                       absolute_coordinate(y_, reference_size.get_height(), origin.get_y()));
}

}  // namespace appwindows::core
