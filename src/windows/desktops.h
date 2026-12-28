#pragma once

#include "../core/base_desktops.h"
#include <string>
#include <vector>

namespace appwindows::windows {

class DesktopsWindows final : public core::Desktops {
 public:
  [[nodiscard]] core::Desktop get_desktop(const core::Window& window) const override;
  [[nodiscard]] std::vector<std::string> get_desktop_ids() const override;
  void move_window_to_desktop(const core::Window& window,
                              const std::string& desktop_id) const override;
};

}  // namespace appwindows::windows
