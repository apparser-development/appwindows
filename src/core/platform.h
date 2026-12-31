#pragma once

#include <memory>

#include "base_finder.h"
#include "base_desktops.h"
#include "base_monitors.h"
#include "../triggers/base_process.h"
#include "app.h"

namespace appwindows {

std::shared_ptr<core::Finder> get_finder();
std::shared_ptr<core::Desktops> get_desktops();
std::shared_ptr<core::Monitors> get_monitors();
std::shared_ptr<triggers::Process> get_process();
std::shared_ptr<core::App> create_app(std::string path);
std::shared_ptr<core::App> create_app(int pid);

}  // namespace appwindows
