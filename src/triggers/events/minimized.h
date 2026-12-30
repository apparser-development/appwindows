#pragma once

#include "event.h"

namespace appwindows::triggers {

class EventMinimized final : public Event {
 public:
  [[nodiscard]] std::string to_string() const override {
    return "EventMinimized";
  }
};

}  // namespace appwindows::triggers
