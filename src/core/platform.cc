#include "platform.h"
#include <utility>
#ifdef WINDOWS_USED
#include "../windows/desktops.h"
#elif X_SERVER_USED
#include "../x_server/desktops.h"
#elif MACOS_USED
#include "../macos/desktops.h"
#endif

#ifdef WINDOWS_USED
#include "../windows/process.h"
#elif X_SERVER_USED
#include "../x_server/process.h"
#elif MACOS_USED
#include "../macos/process.h"
#endif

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
#ifdef WINDOWS_USED
  return std::make_shared<windows::WindowsProcess>();
#elif X_SERVER_USED
  return std::make_shared<x_server::XServerProcess>();
#elif MACOS_USED
  return std::make_shared<macos::MacOSProcess>();
#else
#error "Unsupported platform"
#endif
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

}  // namespace appwindows
