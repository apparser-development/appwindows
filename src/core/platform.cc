#include "platform.h"
#ifdef WINDOWS_USED
#include "../windows/displays.h"
#elif X_SERVER_USED
#include "../x_server/displays.h"
#elif MACOS_USED
#include "../macos/displays.h"
#endif

#ifdef WINDOWS_USED
#include "../windows/windows_process.h"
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
std::shared_ptr<core::Displays> get_displays() {
#ifdef WINDOWS_USED
  return std::make_shared<windows::DisplaysWindows>();
#elif X_SERVER_USED
  return std::make_shared<x_server::DisplaysXServer>();
#elif MACOS_USED
  return std::make_shared<macos::DisplaysMacOS>();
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

}  // namespace appwindows
