#include "point.h"

namespace appwindows::core {

bool Point::operator==(const Point& other) const {
  return get_x() == other.get_x() && get_y() == other.get_y();
}

bool Point::operator!=(const Point& other) const {
  return get_x() != other.get_x() || get_y() != other.get_y();
}

}  // namespace appwindows::core
