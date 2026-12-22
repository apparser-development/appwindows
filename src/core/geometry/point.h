#pragma once

#include <string>

namespace appwindows::core {

class Point {
 public:
  Point operator+(const Point& other) const;
  Point operator-(const Point& other) const;
  Point operator*(const Point& other) const;
  Point operator/(const Point& other) const;
  bool operator==(const Point& other) const;
  bool operator!=(const Point& other) const;
  [[nodiscard]] virtual int get_x() const noexcept = 0;
  [[nodiscard]] virtual int get_y() const noexcept = 0;
  [[nodiscard]] virtual std::string to_string() const noexcept = 0;
};

}  // namespace appwindows::core