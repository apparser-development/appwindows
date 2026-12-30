#pragma once
#include "event.h"
namespace appwindows::triggers {
class EventAppWindowDisappeared final : public Event {
 public: [[nodiscard]] std::string to_string() const override { return "EventAppWindowDisappeared"; }
};
}
