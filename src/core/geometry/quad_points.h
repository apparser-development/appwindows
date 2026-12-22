#pragma once

#include "absolute/point.h"

namespace appwindows::core {

class QuadPoints {
 public:
  QuadPoints(AbsolutePoint left_top, AbsolutePoint right_top, AbsolutePoint right_bottom,
             AbsolutePoint left_bottom)
      : left_top_(left_top),
        right_top_(right_top),
        right_bottom_(right_bottom),
        left_bottom_(left_bottom) {};
  AbsolutePoint get_left_top() { return left_top_; }
  AbsolutePoint get_right_top() { return right_top_; }
  AbsolutePoint get_right_bottom() { return right_bottom_; }
  AbsolutePoint get_left_bottom() { return left_bottom_; }

  [[nodiscard]] std::string to_string() const noexcept {
    return "QuadPoints(left_top = " + left_top_.to_string() +
           ", right_top = " + right_top_.to_string() +
           ", right_bottom = " + right_bottom_.to_string() +
           ", left_bottom = " + left_bottom_.to_string() + ")";
  };

 private:
  AbsolutePoint left_top_;
  AbsolutePoint right_top_;
  AbsolutePoint right_bottom_;
  AbsolutePoint left_bottom_;
};

}  // namespace appwindows::core