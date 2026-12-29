#pragma once

#include <memory>
#include <string>
#include <vector>

#include "base_window.h"

namespace appwindows::core {

class App {
 public:
  virtual ~App() = default;
  virtual void start() = 0;
  virtual void stop() = 0;
  [[nodiscard]] virtual std::vector<std::shared_ptr<Window>> get_windows() const = 0;
};

}  // namespace appwindows::core
