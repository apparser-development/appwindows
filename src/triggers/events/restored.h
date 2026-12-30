#pragma once

#include "event.h"

namespace appwindows::triggers {

class EventRestored final : public Event {
 public:
  [[nodiscard]] std::string to_string() const override {
    return "EventRestored";
  }
};

}  // namespace appwindows::triggers
