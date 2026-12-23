#pragma once

#include "event.h"

namespace appwindows::triggers {

class EventClosed final : public Event {
 public:
  [[nodiscard]] std::string to_string() const override {
    return "EventClosed";
  }
};

}  // namespace appwindows::triggers
