#include "point.h"

#include <stdexcept>

namespace appwindows::core {

AbsolutePoint::AbsolutePoint(const int x, const int y) : x_(x), y_(y) {}

AbsolutePoint AbsolutePoint::operator+(const AbsolutePoint& other) const {
  return AbsolutePoint{x_ + other.get_x(), y_ + other.get_y()};
}

AbsolutePoint AbsolutePoint::operator-(const AbsolutePoint& other) const {
  return AbsolutePoint{x_ - other.get_x(), y_ - other.get_y()};
}

AbsolutePoint AbsolutePoint::operator/(const AbsolutePoint& other) const {
  if (other.get_x() == 0 || other.get_y() == 0) {
    throw std::invalid_argument("Division by zero in Point coordinates");
  }
  return AbsolutePoint{x_ / other.get_x(), y_ / other.get_y()};
}

AbsolutePoint AbsolutePoint::operator*(const AbsolutePoint& other) const {
  return AbsolutePoint{x_ * other.get_x(), y_ * other.get_y()};
}

int AbsolutePoint::get_x() const noexcept { return x_; }

int AbsolutePoint::get_y() const noexcept { return y_; }

}  // namespace appwindows::core
