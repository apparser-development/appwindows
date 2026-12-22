#include "displays.h"

#include <windows.h>
#include <shobjidl.h>
#include <objbase.h>

#include <algorithm>
#include <cstdint>
#include <cstring>
#include <iterator>
#include <limits>
#include <stdexcept>
#include <string>
#include <tuple>
#include <utility>
#include "../core/exceptions/permission_denied.h"
#include "../core/exceptions/window_does_not_valid.h"

#include "window.h"

namespace appwindows::windows {
namespace {

std::string format_guid(const GUID& id) {
  wchar_t text[40]{};
  if (!StringFromGUID2(id, text, static_cast<int>(std::size(text))))
    throw std::runtime_error("Unable to format virtual desktop ID");
  const int count = WideCharToMultiByte(CP_UTF8, 0, text, -1, nullptr, 0, nullptr, nullptr);
  if (count <= 1) throw std::runtime_error("Unable to convert virtual desktop ID");
  std::string result(static_cast<std::size_t>(count), '\0');
  if (!WideCharToMultiByte(CP_UTF8, 0, text, -1, result.data(), count, nullptr, nullptr))
    throw std::runtime_error("Unable to convert virtual desktop ID");
  result.resize(static_cast<std::size_t>(count - 1));
  return result;
}

struct Manager {
  IVirtualDesktopManager* p = nullptr;
  Manager() = default;
  Manager(const Manager&) = delete;
  Manager& operator=(const Manager&) = delete;
  Manager(Manager&& other) noexcept : p(other.p) { other.p = nullptr; }
  ~Manager() { if (p) p->Release(); }
};
Manager create_manager() {
  Manager m;
  const HRESULT hr = CoCreateInstance(CLSID_VirtualDesktopManager, nullptr, CLSCTX_ALL,
                                      IID_PPV_ARGS(&m.p));
  if (FAILED(hr) || !m.p) throw std::runtime_error("Unable to create virtual desktop manager");
  return m;
}

class ComInitialization {
 public:
  ComInitialization() {
    const HRESULT hr = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    if (hr == S_OK || hr == S_FALSE) initialized_ = true;
    else if (hr != RPC_E_CHANGED_MODE) throw std::runtime_error("COM initialization failed");
  }
  ~ComInitialization() { if (initialized_) CoUninitialize(); }
  ComInitialization(const ComInitialization&) = delete;
  ComInitialization& operator=(const ComInitialization&) = delete;
 private:
  bool initialized_ = false;
};

struct WorkBounds {
  bool found = false;
  bool failed = false;
  std::int64_t left = 0, top = 0, right = 0, bottom = 0;
};

BOOL CALLBACK collect_work_area(HMONITOR monitor, HDC, LPRECT, LPARAM param) noexcept {
  auto& b = *reinterpret_cast<WorkBounds*>(param);
  MONITORINFO info{};
  info.cbSize = sizeof(info);
  if (!GetMonitorInfoW(monitor, &info)) { b.failed = true; return FALSE; }
  const auto& r = info.rcWork;
  if (r.right <= r.left || r.bottom <= r.top) { b.failed = true; return FALSE; }
  if (!b.found) {
    b.left = r.left; b.top = r.top; b.right = r.right; b.bottom = r.bottom;
    b.found = true;
  } else {
    b.left = std::min(b.left, std::int64_t(r.left));
    b.top = std::min(b.top, std::int64_t(r.top));
    b.right = std::max(b.right, std::int64_t(r.right));
    b.bottom = std::max(b.bottom, std::int64_t(r.bottom));
  }
  return TRUE;
}

}  // namespace

core::Display DisplaysWindows::get_display(const core::Window& window) const {
  const auto* windows_window = dynamic_cast<const WindowWindows*>(&window);
  if (!windows_window)
    throw std::invalid_argument("window is not a valid Windows window");
  if (!windows_window->get_hwnd() || !IsWindow(windows_window->get_hwnd()))
    throw core::exceptions::WindowDoesNotValidException();

  ComInitialization com;
  auto manager = create_manager();
  GUID id{};
  const HRESULT hr = manager.p->GetWindowDesktopId(windows_window->get_hwnd(), &id);
  if (FAILED(hr)) throw std::runtime_error("Unable to identify window virtual desktop");

  std::string desktop_id = format_guid(id);

  WorkBounds bounds;
  if (!EnumDisplayMonitors(nullptr, nullptr, collect_work_area,
                           reinterpret_cast<LPARAM>(&bounds)) || bounds.failed || !bounds.found)
    throw std::runtime_error("Unable to enumerate monitor work areas");
  const auto width = bounds.right - bounds.left, height = bounds.bottom - bounds.top;
  if (width <= 0 || height <= 0 || width > std::numeric_limits<int>::max() ||
      height > std::numeric_limits<int>::max() || bounds.left < std::numeric_limits<int>::min() ||
      bounds.left > std::numeric_limits<int>::max() || bounds.top < std::numeric_limits<int>::min() ||
      bounds.top > std::numeric_limits<int>::max())
    throw std::overflow_error("Virtual desktop work area is outside supported range");
  return {std::move(desktop_id), core::AbsolutePoint(static_cast<int>(bounds.left), static_cast<int>(bounds.top)),
          core::AbsoluteSize(static_cast<int>(width), static_cast<int>(height))};
}

std::vector<std::string> DisplaysWindows::get_desktop_ids() const {
  constexpr DWORD max_size = 64 * 1024;
  const auto read_ids = [](const std::wstring& subkey) -> std::pair<LONG, std::vector<BYTE>> {
    DWORD size = 0, type = 0;
    LONG rc = RegGetValueW(HKEY_CURRENT_USER, subkey.c_str(), L"VirtualDesktopIDs",
                           RRF_RT_REG_BINARY, &type, nullptr, &size);
    if (rc != ERROR_SUCCESS) return {rc, {}};
    if (type != REG_BINARY || size == 0 || size > max_size || size % sizeof(GUID))
      throw std::runtime_error("Invalid virtual desktop ID data");
    for (int attempt = 0; attempt < 3; ++attempt) {
      std::vector<BYTE> bytes(size);
      DWORD actual_size = size;
      type = 0;
      rc = RegGetValueW(HKEY_CURRENT_USER, subkey.c_str(), L"VirtualDesktopIDs",
                        RRF_RT_REG_BINARY, &type, bytes.data(), &actual_size);
      if (rc == ERROR_MORE_DATA) {
        if (actual_size == 0 || actual_size > max_size || actual_size % sizeof(GUID))
          throw std::runtime_error("Invalid virtual desktop ID data");
        size = actual_size;
        continue;
      }
      if (rc != ERROR_SUCCESS) return {rc, {}};
      if (type != REG_BINARY || actual_size == 0 || actual_size > max_size ||
          actual_size % sizeof(GUID)) throw std::runtime_error("Invalid virtual desktop ID data");
      bytes.resize(actual_size);
      return {ERROR_SUCCESS, std::move(bytes)};
    }
    throw std::runtime_error("Virtual desktop IDs changed while being read");
  };
  const std::wstring primary = L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\VirtualDesktops";
  auto [rc, bytes] = read_ids(primary);
  if (rc == ERROR_FILE_NOT_FOUND || rc == ERROR_PATH_NOT_FOUND) {
    DWORD session_id = 0;
    if (!ProcessIdToSessionId(GetCurrentProcessId(), &session_id))
      throw std::runtime_error("Unable to identify Windows session");
    const std::wstring legacy = L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\SessionInfo\\" +
                                std::to_wstring(session_id) + L"\\VirtualDesktops";
    std::tie(rc, bytes) = read_ids(legacy);
    if (rc == ERROR_FILE_NOT_FOUND || rc == ERROR_PATH_NOT_FOUND) {
      ComInitialization com;
      auto manager = create_manager();
      const HWND foreground = GetForegroundWindow();
      GUID id{};
      BOOL current = FALSE;
      if (!foreground || FAILED(manager.p->GetWindowDesktopId(foreground, &id)) ||
          FAILED(manager.p->IsWindowOnCurrentVirtualDesktop(foreground, &current)) || !current ||
          IsEqualGUID(id, GUID_NULL))
        throw std::runtime_error("Virtual desktop IDs are unavailable");
      return {format_guid(id)};
    }
  }
  if (rc != ERROR_SUCCESS) throw std::runtime_error("Unable to read virtual desktop IDs");
  std::vector<std::string> ids;
  for (size_t i = 0; i < bytes.size(); i += sizeof(GUID)) {
    GUID id{}; std::memcpy(&id, bytes.data() + i, sizeof(id));
    if (IsEqualGUID(id, GUID_NULL)) throw std::runtime_error("Invalid virtual desktop ID data");
    ids.push_back(format_guid(id));
  }
  return ids;
}

void DisplaysWindows::move_window_to_desktop(const core::Window& window,
                                              const std::string& desktop_id) const {
  const auto* w = dynamic_cast<const WindowWindows*>(&window);
  if (!w) throw std::invalid_argument("Window is not a Windows window");
  if (!w->get_hwnd() || !IsWindow(w->get_hwnd()))
    throw core::exceptions::WindowDoesNotValidException();
  if (desktop_id.size() != 38 || desktop_id.front() != '{' || desktop_id.back() != '}')
    throw std::invalid_argument("Invalid virtual desktop ID");
  std::wstring wide(desktop_id.begin(), desktop_id.end());
  GUID id{};
  if (FAILED(IIDFromString(wide.c_str(), &id)) || IsEqualGUID(id, GUID_NULL))
    throw std::invalid_argument("Invalid virtual desktop ID");
  ComInitialization com;
  auto manager = create_manager();
  HRESULT hr = manager.p->MoveWindowToDesktop(w->get_hwnd(), id);
  if (hr == E_ACCESSDENIED) throw core::exceptions::PermissionDeniedException();
  if (FAILED(hr)) throw std::runtime_error("Unable to move window to virtual desktop");
  GUID actual{};
  hr = manager.p->GetWindowDesktopId(w->get_hwnd(), &actual);
  if (FAILED(hr)) throw std::runtime_error("Unable to verify virtual desktop move");
  if (!IsEqualGUID(id, actual))
    throw std::runtime_error("Window did not move to the requested virtual desktop");
}

}  // namespace appwindows::windows
