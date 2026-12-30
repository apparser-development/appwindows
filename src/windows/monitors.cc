#include "monitors.h"
#include <windows.h>
#include <stdexcept>

namespace appwindows::windows {
namespace {
struct Data {
  std::vector<core::Monitor> monitors;
  bool failed = false;
};

BOOL CALLBACK collect(HMONITOR handle, HDC, LPRECT, LPARAM param) noexcept {
  auto& data = *reinterpret_cast<Data*>(param);
  try {
    MONITORINFO info{};
    info.cbSize = sizeof(info);
    if (!GetMonitorInfoW(handle, &info)) {
      data.failed = true;
      return FALSE;
    }
    const auto& r = info.rcMonitor;
    const auto& w = info.rcWork;
    if (r.right <= r.left || r.bottom <= r.top || w.right <= w.left || w.bottom <= w.top) {
      data.failed = true;
      return FALSE;
    }
    data.monitors.push_back({core::AbsolutePoint(r.left, r.top),
                             core::AbsoluteSize(r.right - r.left, r.bottom - r.top),
                             core::AbsolutePoint(w.left, w.top),
                             core::AbsoluteSize(w.right - w.left, w.bottom - w.top)});
  } catch (...) {
    data.failed = true;
    return FALSE;
  }
  return TRUE;
}
}  // namespace

std::vector<core::Monitor> MonitorsWindows::get_all_monitors() const {
  Data data;
  if (!EnumDisplayMonitors(nullptr, nullptr, collect, reinterpret_cast<LPARAM>(&data)) ||
      data.failed || data.monitors.empty())
    throw std::runtime_error("Unable to enumerate monitors");
  return data.monitors;
}
}  // namespace appwindows::windows
