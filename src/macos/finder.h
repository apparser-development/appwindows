#pragma once

#include <memory>
#include <vector>

#include "../core/core.h"

namespace appwindows::macos {

class FinderMacOS final : public core::Finder {
public:
  FinderMacOS();
  [[nodiscard]] std::vector<std::shared_ptr<core::Window>> get_all_windows() const override;
  [[nodiscard]] std::shared_ptr<core::Window> get_active_window() const override;
  [[nodiscard]] std::shared_ptr<core::Window> get_window_at(const core::AbsolutePoint& point) const override;
  [[nodiscard]] std::unique_ptr<std::string> get_os() const override;
};

}  // namespace appwindows::macos
