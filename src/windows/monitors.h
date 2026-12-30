#pragma once
#include "../core/base_monitors.h"
namespace appwindows::windows {
class MonitorsWindows final : public core::Monitors {
 public:
  [[nodiscard]] std::vector<core::Monitor> get_all_monitors() const override;
};
}
