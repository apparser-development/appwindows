#pragma once

#include "../core/base_display.h"
#include <string>
#include <vector>

namespace appwindows::windows {

class DisplaysWindows final : public core::Displays {
 public:
  [[nodiscard]] core::Display get_display(const core::Window& window) const override;
  [[nodiscard]] std::vector<std::string> get_desktop_ids() const override;
  void move_window_to_desktop(const core::Window& window,
                              const std::string& desktop_id) const override;
};

}  // namespace appwindows::windows
