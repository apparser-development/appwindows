#include "size.h"

#include <cmath>
#include <limits>
#include <stdexcept>

namespace appwindows::core {
namespace {

void validate(double dimension) {
  if (!std::isfinite(dimension))
    throw std::invalid_argument("Relative size must be finite");
}

int absolute_dimension(double relative_size, int extent) {
  const double scaled = relative_size * static_cast<double>(extent);
  const double rounded = std::round(scaled);
  if (!std::isfinite(scaled) || !std::isfinite(rounded) ||
      rounded < std::numeric_limits<int>::min() || rounded > std::numeric_limits<int>::max())
    throw std::overflow_error("Relative size exceeds integer dimension range");
  return static_cast<int>(rounded);
}
}  // namespace

RelativeSize::RelativeSize(double width, double height)
    : width_(width), height_(height) {
  validate(width);
  validate(height);
}

std::string RelativeSize::to_string() const noexcept {
  return "RelativeSize(width = " + std::to_string(width_) +
         ", height = " + std::to_string(height_) + ")";
}

AbsoluteSize RelativeSize::to_absolute(const AbsoluteSize& reference_size) const {
  const int width = absolute_dimension(width_, reference_size.get_width());
  const int height = absolute_dimension(height_, reference_size.get_height());
  return AbsoluteSize(width, height);
}

}  // namespace appwindows::core
