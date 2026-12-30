#pragma once
#include "event.h"
namespace appwindows::triggers {
class EventAppStarted final : public Event {
 public: [[nodiscard]] std::string to_string() const override { return "EventAppStarted"; }
};
}
