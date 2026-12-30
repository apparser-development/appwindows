#pragma once

#include <vector>

#include "geometry/absolute/point.h"
#include "geometry/absolute/size.h"

namespace appwindows::core {

class Window;

struct Monitor {
  AbsolutePoint origin;
  AbsoluteSize size;
  AbsolutePoint work_origin;
  AbsoluteSize work_size;
};

class Monitors {
 public:
  virtual ~Monitors() = default;
  [[nodiscard]] virtual std::vector<Monitor> get_all_monitors() const = 0;
  [[nodiscard]] Monitor get_monitor(Window& window) const;
};

}  // namespace appwindows::core
