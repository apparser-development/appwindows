#include "window.h"

#include <windows.h>
#include <stdexcept>
#include <string>

#include "../core/core.h"

namespace appwindows::windows {

void WindowWindows::set_active(const bool is_active) {
  if (!*is_valid()) throw core::exceptions::WindowDoesNotValidException();
  if (is_active == this->is_active()) return;

  if (is_active) {
    // Windows may deny foreground activation to a process that did not receive
    // user input recently. Keep this as a best-effort request.
    to_foreground();
    return;
  }

  struct Candidate { HWND target; HWND alternate; } candidate{*window_, nullptr};
  EnumWindows([](HWND hwnd, LPARAM data) -> BOOL {
    auto& candidate = *reinterpret_cast<Candidate*>(data);
    if (hwnd == candidate.target || !IsWindowVisible(hwnd) || IsIconic(hwnd) ||
        hwnd == GetShellWindow() || hwnd == GetDesktopWindow() ||
        GetWindow(hwnd, GW_OWNER) != nullptr || !IsWindowEnabled(hwnd)) return TRUE;
    candidate.alternate = hwnd;
    return FALSE;
  }, reinterpret_cast<LPARAM>(&candidate));
  if (candidate.alternate) SetForegroundWindow(candidate.alternate);
}

WindowWindows::WindowWindows(const std::shared_ptr<HWND>& window)
    : window_(window) {}

void WindowWindows::set_fullscreen(const bool is_fullscreen) {
  if (!*is_valid()) throw core::exceptions::WindowDoesNotValidException();
  ShowWindow(*window_, is_fullscreen ? SW_MAXIMIZE : SW_RESTORE);
}

void WindowWindows::resize(const core::AbsoluteSize size) {
  if (!*is_valid()) throw core::exceptions::WindowDoesNotValidException();
  SetWindowPos(*window_, nullptr, 0, 0, size.get_width(),
               size.get_height(),
               SWP_NOZORDER | SWP_NOACTIVATE | SWP_NOMOVE);
}

void WindowWindows::move(const core::AbsolutePoint point) {
  if (!*is_valid()) throw core::exceptions::WindowDoesNotValidException();
  SetWindowPos(*window_, nullptr, point.get_x(), point.get_y(), 0, 0,
               SWP_NOZORDER | SWP_NOACTIVATE | SWP_NOSIZE);
}

void WindowWindows::close() {
  if (!*is_valid()) throw core::exceptions::WindowDoesNotValidException();
  if (!PostMessage(*window_, WM_CLOSE, 0, 0)) {
    const DWORD error = GetLastError();
    if (error == ERROR_ACCESS_DENIED)
      throw core::exceptions::PermissionDeniedException();
    if (error == ERROR_INVALID_WINDOW_HANDLE)
      throw core::exceptions::WindowDoesNotValidException();
    throw std::runtime_error("Failed to request window close: " +
                             std::to_string(error));
  }
}

void WindowWindows::to_background() {
  if (!*is_valid()) throw core::exceptions::WindowDoesNotValidException();
  SetWindowPos(*window_, HWND_BOTTOM, 0, 0, 0, 0,
               SWP_NOSIZE | SWP_NOMOVE | SWP_NOACTIVATE);
}

void WindowWindows::to_foreground() {
  if (!*is_valid()) throw core::exceptions::WindowDoesNotValidException();
  SetForegroundWindow(*window_);
  SetActiveWindow(*window_);
  SetWindowPos(*window_, HWND_TOP, 0, 0, 0, 0,
               SWP_NOSIZE | SWP_NOMOVE | SWP_SHOWWINDOW);
}

void WindowWindows::set_minimize(const bool is_minimize) {
  if (!*is_valid()) throw core::exceptions::WindowDoesNotValidException();
  ShowWindow(*window_, is_minimize ? SW_MINIMIZE : SW_RESTORE);
}

}  // namespace appwindows::windows
