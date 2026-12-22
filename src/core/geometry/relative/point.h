#pragma once

#include "../absolute/point.h"
#include "../absolute/size.h"
#include "../point.h"

namespace appwindows::core {

class RelativePoint final : public Point<double> {
 public:
  RelativePoint(double x, double y);
  [[nodiscard]] double get_x() const noexcept override { return x_; }
  [[nodiscard]] double get_y() const noexcept override { return y_; }
  [[nodiscard]] std::string to_string() const noexcept override;
  [[nodiscard]] AbsolutePoint to_absolute(
      const AbsoluteSize& reference_size,
      const AbsolutePoint& origin = AbsolutePoint(0, 0)) const;

 private:
  double x_;
  double y_;
};

}  // namespace appwindows::core
