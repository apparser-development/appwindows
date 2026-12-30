#pragma once

#include <memory>
#include <cstdint>
#include <string>
#include <vector>

#include "base_window.h"

namespace appwindows::core {

class App {
 public:
  struct LaunchState { std::uint64_t generation; bool running; };
  virtual ~App() = default;
  virtual void start() = 0;
  virtual void stop() = 0;
  [[nodiscard]] virtual std::vector<std::shared_ptr<Window>> get_windows() const = 0;
  // A generation changes for every successful launch, including launches that
  // exit before a trigger poll can observe them.
  [[nodiscard]] virtual LaunchState get_launch_state() const = 0;
};

}  // namespace appwindows::core
