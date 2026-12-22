#pragma once

#include <optional>
#include <string>
#include <vector>

#include "geometry/absolute/point.h"
#include "geometry/absolute/size.h"

namespace appwindows::core {

class Window;

struct Display {
  std::optional<std::string> desktop_id;
  AbsolutePoint work_origin;
  AbsoluteSize work_size;
};

class Displays {
 public:
  virtual ~Displays() = default;
  virtual Display get_display(const Window& window) const = 0;
  virtual std::vector<std::string> get_desktop_ids() const = 0;
  virtual void move_window_to_desktop(const Window&, const std::string& desktop_id) const = 0;
};

}  // namespace appwindows::core
