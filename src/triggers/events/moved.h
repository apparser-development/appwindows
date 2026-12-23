#pragma once

#include "event.h"

namespace appwindows::triggers {

class EventMoved final : public Event {
 public:
  [[nodiscard]] std::string to_string() const override {
    return "EventMoved";
  }
};

}  // namespace appwindows::triggers
