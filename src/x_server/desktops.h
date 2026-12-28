#pragma once

#include "../core/base_desktops.h"

namespace appwindows::x_server {

class DesktopsXServer final : public core::Desktops {
 public:
  [[nodiscard]] core::Desktop get_desktop(const core::Window& window) const override;
  [[nodiscard]] std::vector<std::string> get_desktop_ids() const override;
  void move_window_to_desktop(const core::Window& window,
                              const std::string& desktop_id) const override;
};

}  // namespace appwindows::x_server
