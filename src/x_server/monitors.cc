#include "monitors.h"
#include <X11/Xlib.h>
#include <X11/Xatom.h>
#include <algorithm>
#include <cstdint>
#ifdef HAVE_XRANDR
#include <X11/extensions/Xrandr.h>
#endif
#include <memory>
#include <stdexcept>

namespace appwindows::x_server {
std::vector<core::Monitor> MonitorsXServer::get_all_monitors() const {
  std::unique_ptr<Display, decltype(&XCloseDisplay)> d(XOpenDisplay(nullptr), &XCloseDisplay);
  if (!d) throw std::runtime_error("Cannot open X11 display");
  std::vector<core::Monitor> result;
#ifdef HAVE_XRANDR
  int event_base = 0, error_base = 0;
  int major = 1, minor = 5;
  if (XRRQueryExtension(d.get(), &event_base, &error_base) &&
      XRRQueryVersion(d.get(), &major, &minor) && (major > 1 || (major == 1 && minor >= 5))) {
    int count = 0;
    XRRMonitorInfo* monitors = XRRGetMonitors(d.get(), DefaultRootWindow(d.get()), True, &count);
    if (monitors) {
      for (int i = 0; i < count; ++i) {
        const auto& m = monitors[i];
        if (m.width > 0 && m.height > 0)
          result.push_back({core::AbsolutePoint(m.x,m.y), core::AbsoluteSize(m.width,m.height),
              core::AbsolutePoint(m.x,m.y), core::AbsoluteSize(m.width,m.height)});
      }
      XRRFreeMonitors(monitors);
    }
  }
#endif
  if (result.empty()) {
    const int screen = DefaultScreen(d.get());
    const int width = DisplayWidth(d.get(), screen);
    const int height = DisplayHeight(d.get(), screen);
    result.push_back({core::AbsolutePoint(0, 0), core::AbsoluteSize(width, height),
                      core::AbsolutePoint(0, 0), core::AbsoluteSize(width, height)});
  }
  // EWMH work areas are desktop-wide rectangles. Clip that rectangle to each
  // physical monitor so windows can target the usable portion of their display.
  // Missing hints or an empty intersection leave the full monitor as fallback.
  const Window root = DefaultRootWindow(d.get());
  const Atom current_atom = XInternAtom(d.get(), "_NET_CURRENT_DESKTOP", True);
  const Atom work_atom = XInternAtom(d.get(), "_NET_WORKAREA", True);
  unsigned long current = 0;
  unsigned char* current_data = nullptr;
  Atom type = None; int format = 0; unsigned long count = 0, after = 0;
  const bool have_current = current_atom != None && work_atom != None &&
      XGetWindowProperty(d.get(), root, current_atom, 0, 1, False, XA_CARDINAL,
                         &type, &format, &count, &after, &current_data) == Success &&
      type == XA_CARDINAL && format == 32 && count == 1 && current_data;
  if (have_current) current = *reinterpret_cast<unsigned long*>(current_data);
  if (current_data) XFree(current_data);
  unsigned char* work_data = nullptr;
  if (have_current && current <= 16383 &&
      XGetWindowProperty(d.get(), root, work_atom, static_cast<long>(current * 4), 4,
                         False, XA_CARDINAL, &type, &format, &count, &after,
                         &work_data) == Success && type == XA_CARDINAL && format == 32 &&
      count == 4 && work_data) {
    const auto* values = reinterpret_cast<unsigned long*>(work_data);
    const std::int64_t wl = static_cast<std::int32_t>(static_cast<std::uint32_t>(values[0]));
    const std::int64_t wt = static_cast<std::int32_t>(static_cast<std::uint32_t>(values[1]));
    const std::int64_t wr = wl + values[2], wb = wt + values[3];
    for (auto& monitor : result) {
      const auto l = std::max<std::int64_t>(monitor.origin.get_x(), wl);
      const auto t = std::max<std::int64_t>(monitor.origin.get_y(), wt);
      const auto r = std::min<std::int64_t>(
          std::int64_t(monitor.origin.get_x()) + monitor.size.get_width(), wr);
      const auto b = std::min<std::int64_t>(
          std::int64_t(monitor.origin.get_y()) + monitor.size.get_height(), wb);
      if (r > l && b > t) {
        monitor.work_origin = core::AbsolutePoint(static_cast<int>(l), static_cast<int>(t));
        monitor.work_size = core::AbsoluteSize(static_cast<int>(r - l), static_cast<int>(b - t));
      }
    }
  }
  if (work_data) XFree(work_data);
  return result;
}
}
