#pragma once

#include "event.h"

namespace appwindows::triggers {

class EventFocusGained final : public Event {
 public:
  [[nodiscard]] std::string to_string() const override {
    return "EventFocusGained";
  }
};

}  // namespace appwindows::triggers
