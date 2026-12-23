#pragma once

#include <memory>

#include "core/base_display.h"
#include "core/base_finder.h"
#include "core/base_window.h"

namespace appwindows::triggers {

struct Context {
  std::shared_ptr<core::Window> window;
  std::shared_ptr<core::Displays> displays;
  std::shared_ptr<core::Finder> finder;
};

}  // namespace appwindows::triggers
