#pragma once

#include "../core/base_desktops.h"

#include <string>
#include <vector>

namespace appwindows::macos {

class DesktopsMacOS final : public core::Desktops {
 public:
  [[nodiscard]] core::Desktop get_desktop(const core::Window& window) const override;
  [[nodiscard]] std::vector<std::string> get_desktop_ids() const override;
};

}  // namespace appwindows::macos
