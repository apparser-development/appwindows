#include "window.h"

#ifndef PW_RENDERFULLCONTENT
#define PW_RENDERFULLCONTENT 0x00000002
#endif

#include <windows.h>
#include <limits>

#include "../core/core.h"

namespace appwindows::windows {

bool WindowWindows::is_same_window(const core::Window& other) const noexcept {
  const auto* windows_window = dynamic_cast<const WindowWindows*>(&other);
  return windows_window && get_hwnd() != nullptr &&
         get_hwnd() == windows_window->get_hwnd();
}

std::optional<bool> WindowWindows::is_minimized() const {
  const HWND hwnd = get_hwnd();
  if (!hwnd || !IsWindow(hwnd)) return std::nullopt;
  return IsIconic(hwnd) == TRUE;
}

std::unique_ptr<bool> WindowWindows::is_valid() const {
  return std::make_unique<bool>(IsWindow(*window_) != FALSE);
}

std::unique_ptr<std::string> WindowWindows::get_title() const {
  if (!*is_valid()) throw core::exceptions::WindowDoesNotValidException();
  const int length = GetWindowTextLengthW(*window_);
  if (length == 0) return std::make_unique<std::string>("");
  std::wstring wide_title(length + 1, L'\0');
  GetWindowTextW(*window_, &wide_title[0], length + 1);
  const int utf8_size = WideCharToMultiByte(CP_UTF8, 0, wide_title.c_str(), -1,
                                            nullptr, 0, nullptr, nullptr);
  if (utf8_size == 0) return std::make_unique<std::string>("");
  std::string utf8_title(utf8_size, '\0');
  WideCharToMultiByte(CP_UTF8, 0, wide_title.c_str(), -1, &utf8_title[0],
                      utf8_size, nullptr, nullptr);
  utf8_title.resize(utf8_size - 1);
  return std::make_unique<std::string>(std::move(utf8_title));
}

std::unique_ptr<core::QuadPoints> WindowWindows::get_points() {
  if (!*is_valid()) throw core::exceptions::WindowDoesNotValidException();
  RECT rect{};
  if (!GetWindowRect(*window_, &rect)) return nullptr;
  auto points = std::make_unique<core::QuadPoints>(
      core::AbsolutePoint{static_cast<int>(rect.left), static_cast<int>(rect.top)},
      core::AbsolutePoint{static_cast<int>(rect.right), static_cast<int>(rect.top)},
      core::AbsolutePoint{static_cast<int>(rect.right), static_cast<int>(rect.bottom)},
      core::AbsolutePoint{static_cast<int>(rect.left), static_cast<int>(rect.bottom)});
  return points;
}

std::unique_ptr<core::AbsoluteSize> WindowWindows::get_size() const {
  if (!*is_valid()) throw core::exceptions::WindowDoesNotValidException();
  RECT rect{};
  if (!GetWindowRect(*window_, &rect)) return nullptr;
  return std::make_unique<core::AbsoluteSize>(rect.right - rect.left,
                                      rect.bottom - rect.top);
}

std::unique_ptr<core::AbsoluteSize> WindowWindows::get_min_size() {
    if (!*is_valid()) throw core::exceptions::WindowDoesNotValidException();
    MINMAXINFO mmi = {0};
    SendMessage(*window_, WM_GETMINMAXINFO, 0, reinterpret_cast<LPARAM>(&mmi));
    return std::make_unique<core::AbsoluteSize>(
        mmi.ptMinTrackSize.x  > 0 ? mmi.ptMinTrackSize.x : 1, 
        mmi.ptMinTrackSize.y  > 0 ? mmi.ptMinTrackSize.y : 1
    );
}

std::unique_ptr<core::AbsoluteSize> WindowWindows::get_max_size() {
    if (!*is_valid()) throw core::exceptions::WindowDoesNotValidException();
    MINMAXINFO mmi = {0};
    SendMessage(*window_, WM_GETMINMAXINFO, 0, reinterpret_cast<LPARAM>(&mmi));
    const int max_width = (mmi.ptMaxTrackSize.x > 0) ? mmi.ptMaxTrackSize.x : std::numeric_limits<int>::max();
    const int max_height = (mmi.ptMaxTrackSize.y > 0) ? mmi.ptMaxTrackSize.y : std::numeric_limits<int>::max();
    return std::make_unique<core::AbsoluteSize>(max_width, max_height);
}

py::array_t<unsigned char> WindowWindows::get_screenshot() {
  if (!*is_valid()) throw core::exceptions::WindowDoesNotValidException();
  const auto is_minimize = IsIconic(*window_) == TRUE;
  if (is_minimize) {
    ShowWindow(*window_, SW_SHOWNOACTIVATE);
    Sleep(50);
  }
  const auto window_size = get_size();
  const auto width = window_size->get_width();
  const auto height = window_size->get_height();
  const auto window_dc = GetWindowDC(*window_);
  const auto memory_dc = CreateCompatibleDC(window_dc);
  const auto bitmap = CreateCompatibleBitmap(window_dc, width, height);
  const auto old_bitmap = SelectObject(memory_dc, bitmap);
  PrintWindow(*window_, memory_dc, PW_RENDERFULLCONTENT);
  BITMAPINFOHEADER bitmap_info = {};
  bitmap_info.biSize = sizeof(BITMAPINFOHEADER);
  bitmap_info.biWidth = width;
  bitmap_info.biHeight = -height;
  bitmap_info.biPlanes = 1;
  bitmap_info.biBitCount = 32;
  bitmap_info.biCompression = BI_RGB;
  const auto pixel_buffer =
      std::make_unique<unsigned char[]>(width * height * 4);
  GetDIBits(memory_dc, bitmap, 0, height, pixel_buffer.get(),
            reinterpret_cast<BITMAPINFO*>(&bitmap_info), DIB_RGB_COLORS);
  SelectObject(memory_dc, old_bitmap);
  DeleteObject(bitmap);
  DeleteDC(memory_dc);
  ReleaseDC(*window_, window_dc);
  if (is_minimize) set_minimize(true);
  auto result_array = py::array_t<unsigned char>({height, width, 3});
  auto array_data = result_array.mutable_unchecked<3>();
  for (int y = 0; y < height; ++y)
    for (int x = 0; x < width; ++x) {
      const size_t buffer_index = (y * width + x) * 4;
      array_data(y, x, 0) = pixel_buffer[buffer_index + 2];
      array_data(y, x, 1) = pixel_buffer[buffer_index + 1];
      array_data(y, x, 2) = pixel_buffer[buffer_index];
    }
  return result_array;
}

std::unique_ptr<int> WindowWindows::get_process_id() const {
  if (!*is_valid()) throw core::exceptions::WindowDoesNotValidException();
  DWORD process_id = 0;
  GetWindowThreadProcessId(*window_, &process_id);
  return std::make_unique<int>(static_cast<int>(process_id));
}

}  // namespace appwindows::windows
