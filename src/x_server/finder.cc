#include "finder.h"

#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/Xatom.h>

#include <memory>
#include <stdexcept>
#include <string>

#include "../core/core.h"

#include "window.h"
#include "x_error_handler.h"

using WindowX = Window;

namespace appwindows::x_server {

FinderXServer::FinderXServer() = default;

Display* FinderXServer::open_display() {
  auto display = XOpenDisplay(nullptr);
  if (!display) throw std::runtime_error("Cannot open X11 display");
  return display;
}

std::unique_ptr<std::string> FinderXServer::get_os() const {
  return std::make_unique<std::string>("Linux::X11");
}

std::shared_ptr<core::Window> FinderXServer::get_active_window() const {
  std::unique_ptr<Display, decltype(&XCloseDisplay)> display(open_display(), &XCloseDisplay);
  WindowX root = DefaultRootWindow(display.get());
  Atom active = XInternAtom(display.get(), "_NET_ACTIVE_WINDOW", True);
  ScopedXErrorHandler errors(display.get());
  WindowX id = None;
  if (active != None) {
    Atom actual_type = None; int format = 0;
    unsigned long count = 0, remaining = 0; unsigned char* data = nullptr;
    const int status = XGetWindowProperty(display.get(), root, active, 0, 1, False,
        XA_WINDOW, &actual_type, &format, &count, &remaining, &data);
    if (status == Success && actual_type == XA_WINDOW && format == 32 && count == 1 && data)
      id = *reinterpret_cast<WindowX*>(data);
    if (data) XFree(data);
  }
  auto eligible = [&](WindowX candidate) {
    if (candidate == None) return false;
    XWindowAttributes attrs{};
    if (!XGetWindowAttributes(display.get(), candidate, &attrs) || attrs.map_state != IsViewable)
      return false;
    Atom type = XInternAtom(display.get(), "_NET_WM_WINDOW_TYPE", False);
    Atom normal = XInternAtom(display.get(), "_NET_WM_WINDOW_TYPE_NORMAL", False);
    Atom dialog = XInternAtom(display.get(), "_NET_WM_WINDOW_TYPE_DIALOG", False);
    Atom atom = XInternAtom(display.get(), "ATOM", False);
    return is_application_window(display.get(), candidate, type, normal, dialog, atom);
  };
  errors.sync();
  if (!eligible(id)) {
    id = None;
    WindowX focus = None; int revert = 0;
    XGetInputFocus(display.get(), &focus, &revert);
    WindowX current = focus;
    while (current != None && current != root && !eligible(current)) {
      WindowX parent = None, query_root = None, *children = nullptr;
      unsigned int nchildren = 0;
      if (!XQueryTree(display.get(), current, &query_root, &parent, &children, &nchildren)) {
        if (children) XFree(children);
        break;
      }
      if (children) XFree(children);
      current = parent;
    }
    if (current != root && eligible(current)) id = current;
  }
  errors.sync();
  if (id == None) return nullptr;
  return std::make_shared<WindowXServer>(id);
}

std::shared_ptr<core::Window> FinderXServer::get_window_at(
    const core::AbsolutePoint& point) const {
  auto windows = get_all_windows();
  std::unique_ptr<Display, decltype(&XCloseDisplay)> display(open_display(), &XCloseDisplay);
  const WindowX root = DefaultRootWindow(display.get());
  for (auto it = windows.rbegin(); it != windows.rend(); ++it) {
    auto native = std::dynamic_pointer_cast<WindowXServer>(*it);
    if (!native) continue;
    ScopedXErrorHandler errors(display.get());
    XWindowAttributes attrs{};
    int x = 0, y = 0;
    WindowX child = None;
    const bool got_attrs = XGetWindowAttributes(display.get(), native->get_native_window(), &attrs);
    const bool translated = got_attrs && attrs.map_state == IsViewable &&
        XTranslateCoordinates(display.get(), native->get_native_window(), root,
                              0, 0, &x, &y, &child);
    errors.sync();
    if (!translated || errors.error_code() != 0) continue;
    if (point.get_x() >= x && point.get_x() < x + attrs.width &&
        point.get_y() >= y && point.get_y() < y + attrs.height) return *it;
  }
  return nullptr;
}

std::vector<std::shared_ptr<core::Window>> FinderXServer::get_all_windows()
    const {
  Display* display = open_display();
  WindowX root = DefaultRootWindow(display);

  Atom net_wm_window_type = XInternAtom(display, "_NET_WM_WINDOW_TYPE", False);
  Atom net_wm_window_type_normal =
      XInternAtom(display, "_NET_WM_WINDOW_TYPE_NORMAL", False);
  Atom net_wm_window_type_dialog =
      XInternAtom(display, "_NET_WM_WINDOW_TYPE_DIALOG", False);
  Atom xa_atom = XInternAtom(display, "ATOM", False);

  std::vector<std::shared_ptr<core::Window>> windows;

  collect_windows(display, root, net_wm_window_type,
                 net_wm_window_type_normal, net_wm_window_type_dialog,
                 xa_atom, windows);

  XCloseDisplay(display);
  return windows;
}

bool FinderXServer::is_application_window(
    Display* display, WindowX window, Atom net_wm_window_type,
    Atom net_wm_window_type_normal, Atom net_wm_window_type_dialog,
    Atom xa_atom) const {
  Atom type;
  int format;
  unsigned long nitems, bytes_after;
  unsigned char* data = nullptr;
  if (XGetWindowProperty(display, window, net_wm_window_type, 0, ~0L,
                         False, xa_atom, &type, &format, &nitems,
                         &bytes_after, &data) != Success) return false;
  bool is_application = false;
  if (type == xa_atom && data) {
    Atom* types = reinterpret_cast<Atom*>(data);
    for (unsigned long j = 0; j < nitems; ++j) {
      if (types[j] == net_wm_window_type_normal ||
          types[j] == net_wm_window_type_dialog) {
        is_application = true;
        break;
      }
    }
  }
  if (data) XFree(data);
  return is_application;
}

void FinderXServer::collect_windows(
    Display* display, WindowX root, Atom net_wm_window_type,
    Atom net_wm_window_type_normal, Atom net_wm_window_type_dialog,
    Atom xa_atom, std::vector<std::shared_ptr<core::Window>>& out) const {
  WindowX unused_root, unused_parent;
  WindowX* children = nullptr;
  unsigned int nchildren = 0;
  if (!XQueryTree(display, root, &unused_root, &unused_parent, 
      &children, &nchildren)) return;
  for (unsigned int i = 0; i < nchildren; ++i) {
    WindowX child = children[i];
    if (is_application_window(display, child, net_wm_window_type,
                              net_wm_window_type_normal,
                              net_wm_window_type_dialog, xa_atom))
      out.push_back(std::make_shared<WindowXServer>(child));
    collect_windows(display, child, net_wm_window_type,
                    net_wm_window_type_normal, net_wm_window_type_dialog,
                    xa_atom, out);
  }
  if (children) XFree(children);
}

}  // namespace appwindows::x_server
