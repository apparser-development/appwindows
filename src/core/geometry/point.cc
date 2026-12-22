#include "point.h"

#include <stdexcept>

namespace appwindows::core {

Point Point::operator+(const Point& other) const {
  return Point{get_x() + other.get_x(), get_y() + other.get_y()};
}

Point Point::operator-(const Point& other) const {
  return Point{get_x() - other.get_x(), get_y() - other.get_y()};
}

Point Point::operator/(const Point& other) const {
  if (other.get_x() == 0 || other.get_y() == 0) {
    throw std::invalid_argument("Division by zero in Point coordinates");
  }
  return Point{get_x() / other.get_x(), get_y() / other.get_y()};
}

Point Point::operator*(const Point& other) const {
  return Point{get_x() * other.get_x(), get_y() * other.get_y()};
}

bool Point::operator==(const Point& other) const {
  return get_x() == other.get_x() && get_y() == other.get_y();
}

bool Point::operator!=(const Point& other) const {
  return get_x() != other.get_x() || get_y() != other.get_y();
}

}  // namespace appwindows::core