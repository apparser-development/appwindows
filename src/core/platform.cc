#include "platform.h"
#include <utility>
#ifdef WINDOWS_USED
#include "../windows/desktops.h"
#include "../windows/monitors.h"
#elif X_SERVER_USED
#include "../x_server/desktops.h"
#include "../x_server/monitors.h"
#elif MACOS_USED
#include "../macos/desktops.h"
#include "../macos/monitors.h"
#endif

#include "../triggers/base_process.h"

#ifdef WINDOWS_USED
#include "../windows/finder.h"
#elif X_SERVER_USED
#include "../x_server/finder.h"
#elif MACOS_USED
#include "../macos/finder.h"
#endif

namespace appwindows {
namespace windows { std::shared_ptr<core::App> create_app(std::string path); }
namespace posix { std::shared_ptr<core::App> create_app(std::string path); }
namespace windows { std::shared_ptr<core::App> create_app(int pid); }
namespace posix { std::shared_ptr<core::App> create_app(int pid); }
std::shared_ptr<core::Desktops> get_desktops() {
#ifdef WINDOWS_USED
  return std::make_shared<windows::DesktopsWindows>();
#elif X_SERVER_USED
  return std::make_shared<x_server::DesktopsXServer>();
#elif MACOS_USED
  return std::make_shared<macos::DesktopsMacOS>();
#else
#error "Unsupported platform"
#endif
}

std::shared_ptr<core::Monitors> get_monitors() {
#ifdef WINDOWS_USED
  return std::make_shared<windows::MonitorsWindows>();
#elif X_SERVER_USED
  return std::make_shared<x_server::MonitorsXServer>();
#elif MACOS_USED
  return std::make_shared<macos::MonitorsMacOS>();
#else
#error "Unsupported platform"
#endif
}

std::shared_ptr<core::Finder> get_finder() {
#ifdef WINDOWS_USED
  return std::make_shared<windows::FinderWindows>();
#elif X_SERVER_USED
  return std::make_shared<x_server::FinderXServer>();
#elif MACOS_USED
  return std::make_shared<macos::FinderMacOS>();
#else
#error "Unsoported platform"
#endif
}

std::shared_ptr<triggers::Process> get_process() {
  return std::make_shared<triggers::Process>();
}

std::shared_ptr<core::App> create_app(std::string path) {
#ifdef WINDOWS_USED
  return windows::create_app(std::move(path));
#elif X_SERVER_USED || MACOS_USED
  return posix::create_app(std::move(path));
#else
#error "Unsupported platform"
#endif
}

std::shared_ptr<core::App> create_app(int pid) {
#ifdef WINDOWS_USED
  return windows::create_app(pid);
#elif X_SERVER_USED || MACOS_USED
  return posix::create_app(pid);
#else
#error "Unsupported platform"
#endif
}

}  // namespace appwindows
