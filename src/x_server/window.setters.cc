#include "window.h"

#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/Xatom.h>

#include <algorithm>
#include <climits>
#include <stdexcept>
#include <cstring>
#include <memory>

#include "../core/core.h"

#include "finder.h"
#include "x_error_handler.h"

using WindowX = Window;

namespace appwindows::x_server {

WindowXServer::WindowXServer(const WindowX window) : window_(window) {}

void WindowXServer::to_foreground(const bool is_foreground) {
  if (!*is_valid()) throw core::exceptions::WindowDoesNotValidException();
  auto display = FinderXServer::open_display();
  ScopedXErrorHandler errors(display);
  Atom wm_state = XInternAtom(display, "_NET_WM_STATE", False);
  Atom to_foreground = XInternAtom(display, "_NET_WM_STATE_ABOVE", False);
  XEvent event;
  memset(&event, 0, sizeof(event));
  event.type = ClientMessage;
  event.xclient.window = window_;
  event.xclient.message_type = wm_state;
  event.xclient.format = 32;
  event.xclient.data.l[0] = is_foreground ? 1 : 0;
  event.xclient.data.l[1] = to_foreground;
  XSendEvent(display, DefaultRootWindow(display), False,
             SubstructureRedirectMask | SubstructureNotifyMask, &event);
  XFlush(display);
  XCloseDisplay(display);
}

void WindowXServer::to_background(const bool is_background) {
  if (!*is_valid()) throw core::exceptions::WindowDoesNotValidException();
  auto display = FinderXServer::open_display();
  Atom wm_state = XInternAtom(display, "_NET_WM_STATE", False);
  Atom to_background = XInternAtom(display, "_NET_WM_STATE_BELOW", False);
  XEvent event;
  memset(&event, 0, sizeof(event));
  event.type = ClientMessage;
  event.xclient.window = window_;
  event.xclient.message_type = wm_state;
  event.xclient.format = 32;
  event.xclient.data.l[0] = is_background ? 1 : 0;
  event.xclient.data.l[1] = to_background;
  XSendEvent(display, DefaultRootWindow(display), False,
             SubstructureRedirectMask | SubstructureNotifyMask, &event);
  XFlush(display);
  XCloseDisplay(display);
}

void WindowXServer::set_fullscreen(const bool is_fullscreen) {
  if (!*is_valid()) throw core::exceptions::WindowDoesNotValidException();
  auto display = FinderXServer::open_display();
  Atom wm_state = XInternAtom(display, "_NET_WM_STATE", False);
  Atom fullscreen_atom =
      XInternAtom(display, "_NET_WM_STATE_FULLSCREEN", False);
  XEvent event;
  memset(&event, 0, sizeof(event));
  event.type = ClientMessage;
  event.xclient.window = window_;
  event.xclient.message_type = wm_state;
  event.xclient.format = 32;
  event.xclient.data.l[0] = is_fullscreen ? 1 : 0;
  event.xclient.data.l[1] = fullscreen_atom;
  XSendEvent(display, DefaultRootWindow(display), False,
             SubstructureRedirectMask | SubstructureNotifyMask, &event);
  XFlush(display);
  XCloseDisplay(display);
}

void WindowXServer::set_minimize(const bool is_minimize) {
  if (!*is_valid()) throw core::exceptions::WindowDoesNotValidException();
  auto display = FinderXServer::open_display();
  Atom wm_state = XInternAtom(display, "_NET_WM_STATE", False);
  Atom hidden = XInternAtom(display, "_NET_WM_STATE_HIDDEN", False);
  XEvent event;
  std::memset(&event, 0, sizeof(event));
  event.type = ClientMessage;
  event.xclient.window = window_;
  event.xclient.message_type = wm_state;
  event.xclient.format = 32;
  event.xclient.data.l[0] = is_minimize ? 1 : 0;
  event.xclient.data.l[1] = hidden;
  XSendEvent(display, DefaultRootWindow(display), False,
             SubstructureRedirectMask | SubstructureNotifyMask, &event);
  XFlush(display);
  XCloseDisplay(display);
}

void WindowXServer::set_active(const bool is_active) {
  if (!*is_valid()) throw core::exceptions::WindowDoesNotValidException();
  if (is_active == this->is_active()) return;

  auto display = FinderXServer::open_display();
  std::unique_ptr<Display, decltype(&XCloseDisplay)> display_guard(display, &XCloseDisplay);
  const WindowX root = DefaultRootWindow(display);
  const Atom supported = XInternAtom(display, "_NET_SUPPORTING_WM_CHECK", True);
  bool has_window_manager = false;
  if (supported != None) {
    Atom type = None;
    int format = 0;
    unsigned long count = 0, remaining = 0;
    unsigned char* data = nullptr;
    if (XGetWindowProperty(display, root, supported, 0, 1, False, XA_WINDOW,
                           &type, &format, &count, &remaining, &data) == Success &&
        type == XA_WINDOW && format == 32 && count == 1 && data)
      has_window_manager = true;
    if (data) XFree(data);
  }

  WindowX destination = window_;
  if (!is_active) {
    destination = None;
    const auto windows = appwindows::get_finder()->get_all_windows();
    for (const auto& candidate : windows) {
      const auto native = std::dynamic_pointer_cast<WindowXServer>(candidate);
      if (native && native->get_native_window() != window_ && *candidate->is_valid() &&
          !candidate->is_minimized().value_or(false)) {
        XWindowAttributes attrs{};
        ScopedXErrorHandler errors(display);
        const bool viewable = XGetWindowAttributes(display, native->get_native_window(), &attrs) &&
                              attrs.map_state == IsViewable;
        errors.sync();
        if (viewable && errors.error_code() == 0) {
          destination = native->get_native_window();
          break;
        }
      }
    }
    if (destination == None) return;
  }

  ScopedXErrorHandler errors(display);
  if (has_window_manager) {
    const Atom active = XInternAtom(display, "_NET_ACTIVE_WINDOW", False);
    XEvent event{};
    event.xclient.type = ClientMessage;
    event.xclient.window = destination;
    event.xclient.message_type = active;
    event.xclient.format = 32;
    event.xclient.data.l[0] = 1;  // normal application request
    event.xclient.data.l[1] = CurrentTime;
    XSendEvent(display, root, False,
               SubstructureRedirectMask | SubstructureNotifyMask, &event);
  } else {
    // Without a window manager there is no EWMH activation service to request.
    XWindowAttributes attrs{};
    if (!XGetWindowAttributes(display, destination, &attrs) ||
        attrs.map_state != IsViewable) return;
    XSetInputFocus(display, destination, RevertToPointerRoot, CurrentTime);
  }
  errors.sync();
  XFlush(display);
}

void WindowXServer::resize(const core::AbsoluteSize size) {
  if (!*is_valid()) throw core::exceptions::WindowDoesNotValidException();
  auto display = FinderXServer::open_display();

  XSizeHints *size_hints = XAllocSizeHints();
  if (size_hints) {
    size_hints->flags = PMinSize | PMaxSize;
    size_hints->min_width = size_hints->max_width = size.get_width();
    size_hints->min_height = size_hints->max_height = size.get_height();
    XSetWMNormalHints(display, window_, size_hints);
    size_hints->min_width = 1;
    size_hints->min_height = 1;
    size_hints->max_width = INT_MAX;
    size_hints->max_height = INT_MAX;
    XSetWMNormalHints(display, window_, size_hints);
    XFree(size_hints);
  }
  XResizeWindow(display, window_, size.get_width(), size.get_height());
  XFlush(display);
  XCloseDisplay(display);
}

void WindowXServer::move(const core::AbsolutePoint point) {
  if (!*is_valid()) throw core::exceptions::WindowDoesNotValidException();
  auto display = FinderXServer::open_display();
  XMoveWindow(display, window_, point.get_x(), point.get_y());
  XFlush(display);
  XCloseDisplay(display);
}

void WindowXServer::close() {
  if (!*is_valid()) throw core::exceptions::WindowDoesNotValidException();
  std::unique_ptr<Display, decltype(&XCloseDisplay)> display(
      FinderXServer::open_display(), &XCloseDisplay);
  const auto raw_display = display.get();
  ScopedXErrorHandler errors(raw_display);
  const Atom protocols_atom = XInternAtom(raw_display, "WM_PROTOCOLS", False);
  const Atom delete_atom = XInternAtom(raw_display, "WM_DELETE_WINDOW", False);
  Atom* protocols = nullptr;
  int count = 0;
  bool supported = false;
  if (XGetWMProtocols(raw_display, window_, &protocols, &count) && protocols) {
    supported = std::find(protocols, protocols + count, delete_atom) !=
                protocols + count;
  }
  errors.sync();
  const int protocol_error = errors.error_code();
  if (protocols) XFree(protocols);
  if (protocol_error == BadWindow)
    throw core::exceptions::WindowDoesNotValidException();
  if (protocol_error != 0)
    throw std::runtime_error("Failed to inspect window protocols");
  if (!supported)
    throw std::runtime_error("Window does not support WM_DELETE_WINDOW");

  XEvent event{};
  event.xclient.type = ClientMessage;
  event.xclient.window = window_;
  event.xclient.message_type = protocols_atom;
  event.xclient.format = 32;
  event.xclient.data.l[0] = delete_atom;
  event.xclient.data.l[1] = CurrentTime;
  const Status sent = XSendEvent(raw_display, window_, False, NoEventMask, &event);
  errors.sync();
  const int x_error = errors.error_code();
  if (x_error == BadWindow)
    throw core::exceptions::WindowDoesNotValidException();
  if (x_error != 0 || !sent)
    throw std::runtime_error("Failed to request window close");
}

void WindowXServer::to_foreground() {
  to_foreground(true);
  to_background(false);
}

void WindowXServer::to_background() {
  to_background(true);
  to_foreground(false);
}

}  // namespace appwindows::x_server
