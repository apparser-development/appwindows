#include "displays.h"

#include <X11/Xatom.h>
#include <X11/Xlib.h>

#include <array>
#include <charconv>
#include <chrono>
#include <cstdint>
#include <limits>
#include <memory>
#include <optional>
#include <stdexcept>
#include <thread>

#include "window.h"
#include "../core/exceptions/not_implemented.h"
#include "x_error_handler.h"

namespace appwindows::x_server {
namespace {

struct XFreeDeleter {
  void operator()(unsigned char* value) const {
    if (value) XFree(value);
  }
};

template <std::size_t N>
std::optional<std::array<std::uint32_t, N>> read_cardinals(
    ::Display* display, Window target, Atom atom, long offset = 0,
    bool require_complete = false) {
  if (atom == None) return std::nullopt;
  Atom type = None;
  int format = 0;
  unsigned long count = 0, after = 0;
  unsigned char* raw = nullptr;
  const int status = XGetWindowProperty(display, target, atom, offset, N, False,
      XA_CARDINAL, &type, &format, &count, &after, &raw);
  std::unique_ptr<unsigned char, XFreeDeleter> data(raw);
  if (status != Success || type != XA_CARDINAL || format != 32 || count != N ||
      (require_complete && after != 0) || !data)
    return std::nullopt;

  const auto* values = reinterpret_cast<const unsigned long*>(data.get());
  std::array<std::uint32_t, N> result{};
  for (std::size_t i = 0; i < N; ++i)
    result[i] = static_cast<std::uint32_t>(values[i]);
  return result;
}

int coordinate(std::uint32_t value) {
  const std::int64_t signed_value = value <= std::numeric_limits<std::int32_t>::max()
      ? static_cast<std::int64_t>(value)
      : static_cast<std::int64_t>(value) - (std::int64_t{1} << 32);
  return static_cast<int>(signed_value);
}

}  // namespace

core::Display DisplaysXServer::get_display(const core::Window& window) const {
  const auto* native = dynamic_cast<const WindowXServer*>(&window);
  if (!native) throw std::invalid_argument("Window is not an X11 window");
  std::unique_ptr<::Display, decltype(&XCloseDisplay)> display(
      XOpenDisplay(nullptr), &XCloseDisplay);
  if (!display) throw std::runtime_error("Cannot open X11 display");

  ScopedXErrorHandler errors(display.get());
  XWindowAttributes attrs{};
  const auto status = XGetWindowAttributes(
      display.get(), native->get_native_window(), &attrs);
  errors.sync();
  if (!status || errors.error_code() != 0)
    throw core::exceptions::WindowDoesNotValidException();

  const auto desktop_atom = XInternAtom(display.get(), "_NET_WM_DESKTOP", True);
  auto desktop = read_cardinals<1>(display.get(), native->get_native_window(),
                                   desktop_atom, 0, true);
  errors.sync();
  if (errors.error_code() != 0)
    throw core::exceptions::WindowDoesNotValidException();

  // Sticky windows and clients without a desktop hint use the current desktop.
  constexpr auto all_desktops = std::numeric_limits<std::uint32_t>::max();
  if (!desktop || (*desktop)[0] == all_desktops) {
    const auto current_atom = XInternAtom(display.get(), "_NET_CURRENT_DESKTOP", True);
    desktop = read_cardinals<1>(display.get(), attrs.root, current_atom, 0, true);
  }
  if (desktop && (*desktop)[0] == all_desktops) desktop.reset();

  std::optional<std::string> desktop_id;
  if (desktop) {
    desktop_id = std::to_string((*desktop)[0]);
    const std::uint64_t offset = std::uint64_t((*desktop)[0]) * 4;
    if (offset <= std::numeric_limits<std::int32_t>::max()) {
      const auto work_atom = XInternAtom(display.get(), "_NET_WORKAREA", True);
      const auto work = read_cardinals<4>(display.get(), attrs.root, work_atom,
                                          static_cast<long>(offset));
      errors.sync();
      constexpr auto max_dimension = std::numeric_limits<int>::max();
      if (work && (*work)[2] > 0 && (*work)[3] > 0 &&
          (*work)[2] <= max_dimension && (*work)[3] <= max_dimension &&
          errors.error_code() == 0) {
        return {desktop_id,
                core::AbsolutePoint(coordinate((*work)[0]), coordinate((*work)[1])),
                core::AbsoluteSize(static_cast<int>((*work)[2]),
                                   static_cast<int>((*work)[3]))};
      }
    }
  }

  // Window managers without EWMH work-area hints expose the root screen geometry.
  errors.sync();
  const int screen = XScreenNumberOfScreen(attrs.screen);
  return {desktop_id, core::AbsolutePoint(0, 0),
          core::AbsoluteSize(DisplayWidth(display.get(), screen),
                             DisplayHeight(display.get(), screen))};
}

std::vector<std::string> DisplaysXServer::get_desktop_ids() const {
  std::unique_ptr<::Display, decltype(&XCloseDisplay)> display(XOpenDisplay(nullptr), &XCloseDisplay);
  if (!display) throw std::runtime_error("Cannot open X11 display");
  ScopedXErrorHandler errors(display.get());
  const Window root = DefaultRootWindow(display.get());
  const Atom count_atom = XInternAtom(display.get(), "_NET_NUMBER_OF_DESKTOPS", True);
  const auto count = read_cardinals<1>(display.get(), root, count_atom, 0, true);
  errors.sync();
  if (errors.error_code() || !count || (*count)[0] == 0)
    throw core::exceptions::NotImplementedException("X11 window manager does not expose desktop count");
  if ((*count)[0] > 65536) throw std::runtime_error("Invalid X11 desktop count");
  std::vector<std::string> ids;
  ids.reserve((*count)[0]);
  for (std::uint32_t i = 0; i < (*count)[0]; ++i) ids.push_back(std::to_string(i));
  return ids;
}

void DisplaysXServer::move_window_to_desktop(const core::Window& window,
                                              const std::string& desktop_id) const {
  std::uint32_t target = 0;
  const auto [end, parse_error] = std::from_chars(desktop_id.data(), desktop_id.data() + desktop_id.size(), target);
  if (parse_error != std::errc{} || end != desktop_id.data() + desktop_id.size())
    throw std::invalid_argument("Invalid desktop ID");
  const auto* native = dynamic_cast<const WindowXServer*>(&window);
  if (!native) throw std::invalid_argument("Window is not an X11 window");
  std::unique_ptr<::Display, decltype(&XCloseDisplay)> display(XOpenDisplay(nullptr), &XCloseDisplay);
  if (!display) throw std::runtime_error("Cannot open X11 display");
  ScopedXErrorHandler errors(display.get());
  XWindowAttributes attrs{};
  const Status attrs_status = XGetWindowAttributes(display.get(), native->get_native_window(), &attrs);
  errors.sync();
  if (!attrs_status || errors.error_code()) {
    throw core::exceptions::WindowDoesNotValidException();
  }
  const Atom count_atom = XInternAtom(display.get(), "_NET_NUMBER_OF_DESKTOPS", True);
  const auto count = read_cardinals<1>(display.get(), attrs.root, count_atom, 0, true);
  const Atom desktop_atom = XInternAtom(display.get(), "_NET_WM_DESKTOP", True);
  errors.sync();
  if (errors.error_code()) throw core::exceptions::WindowDoesNotValidException();
  if (!count || desktop_atom == None)
    throw core::exceptions::NotImplementedException("X11 window manager does not support desktop moves");
  if (target >= (*count)[0]) throw std::invalid_argument("Desktop ID is out of range");
  XEvent event{};
  event.xclient.type = ClientMessage;
  event.xclient.window = native->get_native_window();
  event.xclient.message_type = desktop_atom;
  event.xclient.format = 32;
  event.xclient.data.l[0] = target;
  event.xclient.data.l[1] = 2;
  const Status sent = XSendEvent(display.get(), attrs.root, False, SubstructureRedirectMask | SubstructureNotifyMask, &event);
  errors.sync();
  if (!sent) throw std::runtime_error("Failed to request X11 desktop move");
  if (errors.error_code()) throw core::exceptions::WindowDoesNotValidException();
  const auto deadline = std::chrono::steady_clock::now() + std::chrono::milliseconds(750);
  while (std::chrono::steady_clock::now() < deadline) {
    const auto current = read_cardinals<1>(display.get(), native->get_native_window(),
                                            desktop_atom, 0, true);
    errors.sync();
    if (errors.error_code()) throw core::exceptions::WindowDoesNotValidException();
    if (current && (*current)[0] == target) return;
    std::this_thread::sleep_for(std::chrono::milliseconds(20));
  }
  throw std::runtime_error("Window manager did not apply desktop move");
}

}  // namespace appwindows::x_server
