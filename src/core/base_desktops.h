#pragma once

#include <optional>
#include <string>
#include <vector>

#include "geometry/absolute/point.h"
#include "geometry/absolute/size.h"

namespace appwindows::core {

class Window;

struct Desktop {
  std::optional<std::string> desktop_id;
  AbsolutePoint work_origin;
  AbsoluteSize work_size;
};

class Desktops {
 public:
  virtual ~Desktops() = default;
  virtual Desktop get_desktop(const Window& window) const = 0;
  virtual std::vector<std::string> get_desktop_ids() const = 0;
  virtual void move_window_to_desktop(const Window&, const std::string& desktop_id) const = 0;
};

}  // namespace appwindows::core
