#pragma once

#include <string>

namespace appwindows::core {

template <typename T>
class Point {
 public:
  virtual ~Point() = default;

  bool operator==(const Point<T>& other) const {
    return get_x() == other.get_x() && get_y() == other.get_y();
  }
  bool operator!=(const Point<T>& other) const { return !(*this == other); }

  [[nodiscard]] virtual T get_x() const noexcept = 0;
  [[nodiscard]] virtual T get_y() const noexcept = 0;
  [[nodiscard]] virtual std::string to_string() const noexcept = 0;
};

}  // namespace appwindows::core
