#pragma once

#include "event.h"

namespace appwindows::triggers {

class EventResized final : public Event {
 public:
  [[nodiscard]] std::string to_string() const override {
    return "EventResized";
  }
};

}  // namespace appwindows::triggers
