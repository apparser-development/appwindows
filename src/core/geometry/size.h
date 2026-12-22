#pragma once

#include <string>

namespace appwindows::core {

template <typename T>
class Size {
 public:
  virtual ~Size() = default;

  bool operator==(const Size<T>& other) const {
    return get_width() == other.get_width() && get_height() == other.get_height();
  }
  bool operator!=(const Size<T>& other) const { return !(*this == other); }

  [[nodiscard]] virtual T get_width() const noexcept = 0;
  [[nodiscard]] virtual T get_height() const noexcept = 0;
  [[nodiscard]] virtual std::string to_string() const noexcept = 0;
};

}  // namespace appwindows::core
