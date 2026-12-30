#pragma once

#include <memory>

#include "../core/core.h"

namespace appwindows::windows {

class FinderWindows final : public core::Finder {
 public:
  FinderWindows();
  [[nodiscard]]
  std::vector<std::shared_ptr<core::Window>> get_all_windows() const override;
  std::shared_ptr<core::Window> get_active_window() const override;
  std::shared_ptr<core::Window> get_window_at(const core::AbsolutePoint& point) const override;
  [[nodiscard]]
  std::unique_ptr<std::string> get_os() const override;
};

}  // namespace appwindows::windows
