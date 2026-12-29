#pragma once

#include <memory>

#include "base_finder.h"
#include "base_desktops.h"
#include "../triggers/base_process.h"
#include "app.h"

namespace appwindows {

std::shared_ptr<core::Finder> get_finder();
std::shared_ptr<core::Desktops> get_desktops();
std::shared_ptr<triggers::Process> get_process();
std::shared_ptr<core::App> create_app(std::string path);

}  // namespace appwindows
