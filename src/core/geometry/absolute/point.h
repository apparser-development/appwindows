#pragma once

#include "../point.h"

namespace appwindows::core {

class AbsolutePoint final : public Point<int> {
 public:
  AbsolutePoint(int x, int y);
  AbsolutePoint operator+(const AbsolutePoint& other) const;
  AbsolutePoint operator-(const AbsolutePoint& other) const;
  AbsolutePoint operator*(const AbsolutePoint& other) const;
  AbsolutePoint operator/(const AbsolutePoint& other) const;
  [[nodiscard]] int get_x() const noexcept override;
  [[nodiscard]] int get_y() const noexcept override;
  [[nodiscard]] std::string to_string() const noexcept override {
    return "Point(x = " + std::to_string(x_) + ", y = " + std::to_string(y_) +
           ")";
  };

 private:
  int x_;
  int y_;
};

}  // namespace appwindows::core
