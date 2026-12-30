#pragma once
#include "../core/base_monitors.h"
namespace appwindows::macos {
class MonitorsMacOS final : public core::Monitors {
 public:
  [[nodiscard]] std::vector<core::Monitor> get_all_monitors() const override;
};
}
