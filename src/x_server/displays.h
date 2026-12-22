#pragma once

#include "../core/base_display.h"

namespace appwindows::x_server {

class DisplaysXServer final : public core::Displays {
 public:
  [[nodiscard]] core::Display get_display(const core::Window& window) const override;
  [[nodiscard]] std::vector<std::string> get_desktop_ids() const override;
  void move_window_to_desktop(const core::Window& window,
                              const std::string& desktop_id) const override;
};

}  // namespace appwindows::x_server
