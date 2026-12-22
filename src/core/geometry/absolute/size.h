#pragma once

#include "../size.h"

namespace appwindows::core {

class AbsoluteSize final : public Size<int> {
 public:
  AbsoluteSize(int width, int height);

  [[nodiscard]] int get_width() const noexcept override { return width_; };
  [[nodiscard]] int get_height() const noexcept override { return height_; };
  [[nodiscard]] std::string to_string() const noexcept override {
    return "Size(width = " + std::to_string(width_) +
           ", height = " + std::to_string(height_) + ")";
  };

 private:
  int width_;
  int height_;
};

}  // namespace appwindows::core
