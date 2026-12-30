#pragma once

#include "event.h"

namespace appwindows::triggers {

class EventTitleChanged final : public Event {
 public:
  [[nodiscard]] std::string to_string() const override {
    return "EventTitleChanged";
  }
};

}  // namespace appwindows::triggers
