#pragma once

#include <memory>

#include "base_finder.h"
#include "base_display.h"
#include "../triggers/base_process.h"

namespace appwindows {

std::shared_ptr<core::Finder> get_finder();
std::shared_ptr<core::Displays> get_displays();
std::shared_ptr<triggers::Process> get_process();

}  // namespace appwindows
