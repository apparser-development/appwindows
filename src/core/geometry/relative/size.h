#pragma once

#include "../absolute/size.h"
#include "../size.h"

namespace appwindows::core {

class RelativeSize final : public Size<double> {
 public:
  RelativeSize(double width, double height);
  [[nodiscard]] double get_width() const noexcept override { return width_; }
  [[nodiscard]] double get_height() const noexcept override { return height_; }
  [[nodiscard]] std::string to_string() const noexcept override;
  [[nodiscard]] AbsoluteSize to_absolute(const AbsoluteSize& reference_size) const;

 private:
  double width_;
  double height_;
};

}  // namespace appwindows::core
