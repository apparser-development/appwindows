#pragma once

#include <memory>

#include "base_finder.h"
#include "base_display.h"

namespace appwindows {

std::shared_ptr<core::Finder> get_finder();
std::shared_ptr<core::Displays> get_displays();

}  // namespace appwindows
