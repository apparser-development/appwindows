#pragma once

#include "event.h"

namespace appwindows::triggers {

class EventFocusLost final : public Event {
 public:
  [[nodiscard]] std::string to_string() const override {
    return "EventFocusLost";
  }
};

}  // namespace appwindows::triggers
