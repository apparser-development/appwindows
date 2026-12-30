#include "finder.h"

#include <windows.h>
#include <dwmapi.h>

#include <memory>

#include "../core/core.h"

#include "window.h"

namespace appwindows::windows {

FinderWindows::FinderWindows() = default;

std::unique_ptr<std::string> FinderWindows::get_os() const {
  return std::make_unique<std::string>("Windows::Windows");
};

std::vector<std::shared_ptr<core::Window>> FinderWindows::get_all_windows()
    const {
  std::vector<std::shared_ptr<core::Window>> result;
  EnumWindows(
      [](const HWND hwnd, const LPARAM lparam) {
        auto& windows =
            *reinterpret_cast<std::vector<std::shared_ptr<core::Window>>*>(
                lparam);
        if (IsWindowVisible(hwnd))
          windows.push_back(
              std::make_shared<WindowWindows>(std::make_shared<HWND>(hwnd)));
        return TRUE;
      },
      reinterpret_cast<LPARAM>(&result));
  return result;
}

std::shared_ptr<core::Window> FinderWindows::get_active_window() const {
  HWND hwnd = GetForegroundWindow();
  if (!hwnd || !IsWindowVisible(hwnd) || IsIconic(hwnd) ||
      hwnd == GetShellWindow() || hwnd == GetDesktopWindow()) return nullptr;
  DWORD cloaked = 0;
  if (SUCCEEDED(DwmGetWindowAttribute(hwnd, DWMWA_CLOAKED, &cloaked, sizeof(cloaked))) && cloaked)
    return nullptr;
  return std::make_shared<WindowWindows>(std::make_shared<HWND>(hwnd));
}

std::shared_ptr<core::Window> FinderWindows::get_window_at(
    const core::AbsolutePoint& point) const {
  struct Search { POINT point; std::shared_ptr<core::Window> result; } search{
      {point.get_x(), point.get_y()}, nullptr};
  EnumWindows([](HWND hwnd, LPARAM data) {
    auto& search = *reinterpret_cast<Search*>(data);
    if (!IsWindowVisible(hwnd) || IsIconic(hwnd) ||
        hwnd == GetShellWindow() || hwnd == GetDesktopWindow()) return TRUE;
    DWORD cloaked = 0;
    if (SUCCEEDED(DwmGetWindowAttribute(hwnd, DWMWA_CLOAKED, &cloaked, sizeof(cloaked))) && cloaked)
      return TRUE;
    RECT rect{};
    if (GetWindowRect(hwnd, &rect) && PtInRect(&rect, search.point)) {
      search.result = std::make_shared<WindowWindows>(std::make_shared<HWND>(hwnd));
      return FALSE;
    }
    return TRUE;
  }, reinterpret_cast<LPARAM>(&search));
  return search.result;
}

}  // namespace appwindows::windows
