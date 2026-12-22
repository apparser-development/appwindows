#pragma once

#include <stdexcept>

namespace appwindows::core::exceptions {

class NotImplementedException final : public std::runtime_error {
 public:
  using std::runtime_error::runtime_error;
};
}  // namespace appwindows::core::exceptions
