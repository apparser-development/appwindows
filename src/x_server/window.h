#pragma once

#include <X11/Xlib.h>

#include <memory>

#include "../core/core.h"

using WindowX = Window;

namespace appwindows::x_server {

class WindowXServer final : public core::Window {
 public:
  explicit WindowXServer(WindowX window);
  [[nodiscard]] WindowX get_native_window() const { return window_; }
  [[nodiscard]] std::unique_ptr<core::QuadPoints> get_points() override;
  [[nodiscard]] std::unique_ptr<core::AbsoluteSize> get_size() const override;
  [[nodiscard]] std::unique_ptr<std::string> get_title() const override;
  [[nodiscard]] std::unique_ptr<int> get_process_id() const override;
  [[nodiscard]] py::array_t<unsigned char> get_screenshot() override;
  [[nodiscard]] std::unique_ptr<bool> is_valid() const override;
  [[nodiscard]] bool is_same_window(const core::Window& other) const noexcept override;
  [[nodiscard]] std::optional<bool> is_minimized() const override;

  [[nodiscard]] std::unique_ptr<core::AbsoluteSize> get_min_size() override;
  [[nodiscard]] std::unique_ptr<core::AbsoluteSize> get_max_size() override;

  void set_minimize(bool is_minimize) override;
  void set_active(bool is_active) override;
  void set_fullscreen(bool is_fullscreen) override;
  void resize(core::AbsoluteSize size) override;
  void move(core::AbsolutePoint point) override;
  void close() override;
  void to_foreground() override;
  void to_background() override;

 private:
  void to_background(bool is_background);
  void to_foreground(bool is_foreground);
  WindowX window_;
};

}  // namespace appwindows::x_server
