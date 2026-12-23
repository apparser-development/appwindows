#pragma once

#include <string>

namespace appwindows::triggers {

class Event {
 public:
  virtual ~Event() = default;
  [[nodiscard]] virtual std::string to_string() const = 0;
};

}  // namespace appwindows::triggers
