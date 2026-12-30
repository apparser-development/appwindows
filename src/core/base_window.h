#pragma once

#include <pybind11/numpy.h>

#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "geometry/absolute/point.h"
#include "geometry/quad_points.h"
#include "geometry/absolute/size.h"
#include "geometry/relative/point.h"
#include "geometry/relative/size.h"

namespace py = pybind11;

namespace appwindows::core {

class Window {
 public:
  virtual ~Window() = default;
  [[nodiscard]] virtual bool is_same_window(const Window& other) const noexcept = 0;
  [[nodiscard]] virtual std::optional<bool> is_minimized() const = 0;
  [[nodiscard]] bool is_active() const;
  [[nodiscard]] virtual std::unique_ptr<QuadPoints> get_points() = 0;
  [[nodiscard]] virtual std::unique_ptr<std::string> get_title() const = 0;
  [[nodiscard]] virtual std::unique_ptr<AbsoluteSize> get_size() const = 0;
  [[nodiscard]] virtual std::unique_ptr<int> get_process_id() const = 0;
  [[nodiscard]] virtual std::unique_ptr<bool> is_valid() const = 0;
  [[nodiscard]] virtual py::array_t<unsigned char> get_screenshot() = 0;

  [[nodiscard]] virtual std::unique_ptr<AbsoluteSize> get_max_size() = 0;
  [[nodiscard]] virtual std::unique_ptr<AbsoluteSize> get_min_size() = 0;

  virtual void set_minimize(bool is_minimize) = 0;
  virtual void set_active(bool is_active) = 0;
  virtual void set_fullscreen(bool is_fullscreen) = 0;
  virtual void resize(AbsoluteSize size) = 0;
  virtual void move(AbsolutePoint point) = 0;
  void resize(const RelativeSize& size, bool use_monitor = false);
  void move(const RelativePoint& point, bool use_monitor = false);
  virtual void close() = 0;
  virtual void to_foreground() = 0;
  virtual void to_background() = 0;
};

}  // namespace appwindows::core
