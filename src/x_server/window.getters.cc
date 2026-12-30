#include "window.h"

#include <X11/Xatom.h>
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <pybind11/numpy.h>

using XWindow = Window;

#include <memory>
#include <climits>
#include <string>
#include <vector>

#include "../core/core.h"

#include "finder.h"
#include "x_error_handler.h"

namespace py = pybind11;

namespace appwindows::x_server {

bool WindowXServer::is_same_window(const core::Window& other) const noexcept {
  const auto* x_window = dynamic_cast<const WindowXServer*>(&other);
  return x_window && window_ != None && window_ == x_window->window_;
}

std::optional<bool> WindowXServer::is_minimized() const {
  std::unique_ptr<Display, decltype(&XCloseDisplay)> display(
      FinderXServer::open_display(), &XCloseDisplay);
  ScopedXErrorHandler errors(display.get());

  // ICCCM WM_STATE is authoritative when present.
  const Atom wm_state = XInternAtom(display.get(), "WM_STATE", True);
  if (wm_state != None) {
    Atom actual_type = None;
    int actual_format = 0;
    unsigned long nitems = 0, bytes_after = 0;
    unsigned char* data = nullptr;
    const int status = XGetWindowProperty(
        display.get(), window_, wm_state, 0, 2, False, wm_state,
        &actual_type, &actual_format, &nitems, &bytes_after, &data);
    bool has_wm_state = false;
    long state = WithdrawnState;
    if (status == Success && actual_type == wm_state && actual_format == 32 &&
        nitems >= 1 && data) {
      state = *reinterpret_cast<long*>(data);
      has_wm_state = true;
    }
    if (data) XFree(data);
    errors.sync();
    if (errors.error_code() != 0) return std::nullopt;
    if (has_wm_state && state == IconicState) return true;
    if (has_wm_state && state == NormalState) return false;
  }

  // Some window managers only expose the EWMH hidden state.
  const Atom net_wm_state = XInternAtom(display.get(), "_NET_WM_STATE", True);
  const Atom hidden = XInternAtom(display.get(), "_NET_WM_STATE_HIDDEN", True);
  if (net_wm_state == None || hidden == None) {
    errors.sync();
    return std::nullopt;
  }
  Atom actual_type = None;
  int actual_format = 0;
  unsigned long nitems = 0, bytes_after = 0;
  unsigned char* data = nullptr;
  const int status = XGetWindowProperty(
      display.get(), window_, net_wm_state, 0, 1024, False, XA_ATOM,
      &actual_type, &actual_format, &nitems, &bytes_after, &data);
  errors.sync();
  if (status != Success || errors.error_code() != 0 ||
      !((actual_type == XA_ATOM && actual_format == 32 &&
         (nitems == 0 || data)) ||
        (actual_type == None && nitems == 0))) {
    if (data) XFree(data);
    return std::nullopt;
  }

  // _NET_WM_STATE_HIDDEN can also describe a window on another desktop.
  // Only treat it as minimized when the window is on the current desktop (or
  // on all desktops). If either desktop property is unavailable, the fallback
  // result is ambiguous.
  const Atom net_wm_desktop = XInternAtom(display.get(), "_NET_WM_DESKTOP", True);
  const Atom current_desktop = XInternAtom(display.get(), "_NET_CURRENT_DESKTOP", True);
  const XWindow root = XDefaultRootWindow(display.get());
  auto read_desktop = [&](XWindow target, Atom property) -> std::optional<unsigned long> {
    if (property == None) return std::nullopt;
    Atom desktop_type = None;
    int desktop_format = 0;
    unsigned long desktop_count = 0, desktop_bytes_after = 0;
    unsigned char* desktop_data = nullptr;
    const int desktop_status = XGetWindowProperty(
        display.get(), target, property, 0, 1, False, XA_CARDINAL,
        &desktop_type, &desktop_format, &desktop_count, &desktop_bytes_after,
        &desktop_data);
    if (desktop_status != Success || desktop_type != XA_CARDINAL ||
        desktop_format != 32 || desktop_count != 1 || !desktop_data) {
      if (desktop_data) XFree(desktop_data);
      return std::nullopt;
    }
    const auto value = *reinterpret_cast<unsigned long*>(desktop_data);
    XFree(desktop_data);
    return value;
  };
  const auto window_desktop = read_desktop(window_, net_wm_desktop);
  const auto active_desktop = read_desktop(root, current_desktop);
  errors.sync();
  if (errors.error_code() != 0) {
    XFree(data);
    return std::nullopt;
  }
  if (!window_desktop || !active_desktop) {
    XFree(data);
    return std::nullopt;
  }
  constexpr unsigned long all_desktops = 0xFFFFFFFFUL;
  if (*window_desktop != all_desktops && *window_desktop != *active_desktop) {
    XFree(data);
    return std::nullopt;
  }

  const auto* atoms = reinterpret_cast<const Atom*>(data);
  bool is_hidden = false;
  for (unsigned long i = 0; i < nitems; ++i)
    if (atoms[i] == hidden) { is_hidden = true; break; }
  XFree(data);
  return is_hidden;
}

std::unique_ptr<bool> WindowXServer::is_valid() const {
  std::unique_ptr<Display, decltype(&XCloseDisplay)> display(
      FinderXServer::open_display(), &XCloseDisplay);
  XWindowAttributes attrs;
  ScopedXErrorHandler errors(display.get());
  const bool valid = XGetWindowAttributes(display.get(), window_, &attrs) != 0;
  errors.sync();
  return std::make_unique<bool>(valid && errors.error_code() == 0);
}

std::unique_ptr<core::QuadPoints> WindowXServer::get_points() {
  if (!*is_valid()) throw core::exceptions::WindowDoesNotValidException();
  std::unique_ptr<Display, decltype(&XCloseDisplay)> display(
      FinderXServer::open_display(), &XCloseDisplay);
  ScopedXErrorHandler errors(display.get());
  XWindowAttributes attrs;
  const bool valid = XGetWindowAttributes(display.get(), window_, &attrs) != 0;
  errors.sync();
  if (!valid || errors.error_code() != 0) return nullptr;
  XWindow root = XDefaultRootWindow(display.get());
  XWindow tmp;
  int x, y;
  const bool translated = XTranslateCoordinates(display.get(), window_, root,
                                                 0, 0, &x, &y, &tmp) != 0;
  errors.sync();
  if (!translated || errors.error_code() != 0) return nullptr;
  auto points = std::make_unique<core::QuadPoints>(
      core::AbsolutePoint{x, y},
      core::AbsolutePoint{x + attrs.width, y},
      core::AbsolutePoint{x + attrs.width, y + attrs.height},
      core::AbsolutePoint{x, y + attrs.height});
  return points;
}

std::unique_ptr<core::AbsoluteSize> WindowXServer::get_size() const {
  if (!*is_valid()) throw core::exceptions::WindowDoesNotValidException();
  auto display = FinderXServer::open_display();
  XWindowAttributes attrs;
  if (!XGetWindowAttributes(display, window_, &attrs)) return nullptr;
  XCloseDisplay(display);
  return std::make_unique<core::AbsoluteSize>(attrs.width, attrs.height);
}

std::unique_ptr<core::AbsoluteSize> WindowXServer::get_min_size() {
  if (!*is_valid()) throw core::exceptions::WindowDoesNotValidException();
  Display* display = FinderXServer::open_display();
  XSizeHints hints;
  long supplied;
  Status status = XGetWMNormalHints(display, window_, &hints, &supplied);
  XCloseDisplay(display);
  if (status == 0 || !(hints.flags & PMinSize)) {
    return std::make_unique<core::AbsoluteSize>(1, 1);
  }
  return std::make_unique<core::AbsoluteSize>(hints.min_width, hints.min_height);
}

std::unique_ptr<core::AbsoluteSize> WindowXServer::get_max_size() {
  if (!*is_valid()) throw core::exceptions::WindowDoesNotValidException();
  Display* display = FinderXServer::open_display();
  XSizeHints hints;
  long supplied;
  Status status = XGetWMNormalHints(display, window_, &hints, &supplied);
  XCloseDisplay(display);
  if (status == 0 || !(hints.flags & PMaxSize)) {
    return std::make_unique<core::AbsoluteSize>(INT_MAX, INT_MAX);
  }
  return std::make_unique<core::AbsoluteSize>(hints.max_width, hints.max_height);
}

std::unique_ptr<std::string> WindowXServer::get_title() const {
  if (!*is_valid()) throw core::exceptions::WindowDoesNotValidException();
  auto display = FinderXServer::open_display();
  Atom utf8_string = XInternAtom(display, "UTF8_STRING", False);
  Atom net_wm_name = XInternAtom(display, "_NET_WM_NAME", False);
  Atom actual_type;
  int actual_format;
  unsigned long nitems, bytes_after;
  unsigned char* data = nullptr;
  XGetWindowProperty(display, window_, net_wm_name, 0, (~0L), False,
                     utf8_string, &actual_type, &actual_format, &nitems,
                     &bytes_after, &data) == Success&& data;
  std::string title(reinterpret_cast<char*>(data), nitems);
  XFree(data);
  XCloseDisplay(display);
  return std::make_unique<std::string>(title);
}

py::array_t<unsigned char> WindowXServer::get_screenshot() {
  if (!*is_valid()) throw core::exceptions::WindowDoesNotValidException();
  auto display = FinderXServer::open_display();
  auto size = get_size();
  auto image = XGetImage(display, window_, 0, 0, size->get_width(),
                         size->get_height(), AllPlanes, ZPixmap);
  std::vector<size_t> shape = {static_cast<size_t>(size->get_height()),
                               static_cast<size_t>(size->get_width()), 3};
  py::array_t<unsigned char> result(shape);
  auto buf = result.mutable_unchecked<3>();
  for (int y = 0; y < size->get_height(); ++y)
    for (int x = 0; x < size->get_width(); ++x) {
      unsigned long pixel = XGetPixel(image, x, y);
      buf(y, x, 0) = (pixel >> 16) & 0xff;
      buf(y, x, 1) = (pixel >> 8) & 0xff;
      buf(y, x, 2) = pixel & 0xff;
    }
  XDestroyImage(image);
  XCloseDisplay(display);
  return result;
}

std::unique_ptr<int> WindowXServer::get_process_id() const {
  if (!*is_valid()) throw core::exceptions::WindowDoesNotValidException();
  auto display = FinderXServer::open_display();
  Atom net_wm_pid = XInternAtom(display, "_NET_WM_PID", False);
  Atom actual_type;
  int actual_format;
  unsigned long nitems, bytes_after;
  unsigned long* pid = nullptr;
  int status =
      XGetWindowProperty(display, window_, net_wm_pid, 0, 1, False, XA_CARDINAL,
                         &actual_type, &actual_format, &nitems, &bytes_after,
                         reinterpret_cast<unsigned char**>(&pid));

  std::unique_ptr<int> result = nullptr;
  if (status == Success && actual_type == XA_CARDINAL && actual_format == 32 &&
      nitems == 1 && pid)
    result = std::make_unique<int>(static_cast<int>(*pid));
  if (pid) XFree(pid);
  XCloseDisplay(display);
  return result;
}

}  // namespace appwindows::x_server
